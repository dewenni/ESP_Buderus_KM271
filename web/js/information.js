// Presentation only: reuse the existing received values; no polling or commands.
function initInformationPages() {
  const updates = new Map();
  const observer = new MutationObserver(mutations => {
    const changed = new Set();
    mutations.forEach(mutation => {
      let target = mutation.target.nodeType === 3 ? mutation.target.parentElement : mutation.target;
      while (target && !updates.has(target)) target = target.parentElement;
      if (target) changed.add(updates.get(target));
    });
    changed.forEach(update => update());
  });
  const watch = (source, update) => {
    const previous = updates.get(source);
    updates.set(source, previous ? () => { previous(); update(); } : update);
    observer.observe(source, { childList: true, characterData: true, subtree: true });
    update();
  };
  document.querySelectorAll('[data-info-state]').forEach(cell => {
    const enabled = cell.dataset.infoEnabled && document.getElementById(cell.dataset.infoEnabled);
    const disabledSource = cell.dataset.infoDisabledSource && document.getElementById(cell.dataset.infoDisabledSource);
    const update = () => {
      const value = cell.textContent.trim().toLowerCase();
      const type = cell.dataset.infoState;
      const connected = /^(verbunden|connected)$/.test(value);
      const disabled = (enabled && !enabled.checked) || (disabledSource && /^(inaktiv|inactive)$/.test(disabledSource.textContent.trim().toLowerCase()));
      cell.classList.toggle('is-active', type === 'number' ? value !== '' && Number(value) > 0 : type === 'on' && /^(ein|on)$/.test(value));
      cell.classList.toggle('is-error', (type === 'error' && /^(fehler|error)$/.test(value)) || (type === 'alarm' && value.includes('>>') && !value.includes('<<')));
      cell.classList.toggle('is-connected', type === 'connection' && connected);
      cell.classList.toggle('is-disconnected', type === 'connection' && !disabled && /^(nicht verbunden|not connected)$/.test(value));
    };
    watch(cell, update);
    if (enabled) enabled.addEventListener('change', update);
    if (disabledSource) watch(disabledSource, update);
  });
  // Reuse the System page values, including the KM271 log-mode handshake.
  document.querySelectorAll('[data-km271-value]').forEach(field => {
    const source = document.getElementById(field.dataset.km271Value);
    watch(source, () => { field.textContent = source.textContent || '—'; });
    window.addEventListener('webui:disconnected', () => { field.textContent = '—'; });
  });
  document.querySelectorAll('[data-info-meter]').forEach(meter => {
    const source = document.getElementById(meter.dataset.infoMeter);
    watch(source, () => {
      const raw = source.textContent.trim();
      const value = Number(raw.replace(',', '.'));
      meter.hidden = raw === '' || !Number.isFinite(value) || value < 0 || value > 100;
      if (!meter.hidden) meter.value = value;
    });
  });
  document.querySelectorAll('[data-selected-file]').forEach(label => {
    const input = document.getElementById(label.dataset.selectedFile);
    input.addEventListener('change', () => {
      if (input.files.length) {
        label.removeAttribute('data-i18n');
        label.textContent = input.files[0].name;
      } else {
        label.dataset.i18n = 'info_no_file';
        const lang = document.getElementById('cfg_lang').value === '1' ? 'en' : 'de';
        label.textContent = user_translations.info_no_file[lang];
      }
      // The existing file-selection handlers enable submission; keep empty selections disabled.
      document.getElementById(input.id === 'ota_file_input' ? 'ota_update_btn' : 'file_upload_btn').disabled = !input.files.length;
      if (!input.files.length) {
        document.getElementById(input.id === 'ota_file_input' ? 'ota_status_txt' : 'upload_status_txt').style.display = 'none';
        if (input.id === 'ota_file_input') document.getElementById('ota_progress_bar').style.display = 'none';
      }
    });
  });
}

// Config backups keep the last mode and recording state separately.
function updateUIcallbackSelect(id, value) {
  const get = name => document.getElementById(name);
  if (id === 'cfg_logger_level') {
    get(id).value = get('cfg_logger_system').value === 'false' ? '0' : String(value || 4);
  }
  if (id === 'cfg_logger_filter' && (!get(id).value || get('cfg_logger_enable').value === 'false')) {
    get(id).value = '-1';
  }
  if (id === 'cfg_logger_filter') get(id).dispatchEvent(new Event('km-mode'));
}

function initDiagnostics() {
  const get = id => document.getElementById(id);
  const page = get('tab10'), log = get('p10_log_view'), crash = get('p12_crash_panel');
  const buttons = page.querySelectorAll('[data-diagnostic]');
  const refreshCrash = initCrashDiagnostics();
  const output = get('p10_log_output'), empty = get('p10_log_empty');
  const filter = initKmLogFilter(output);
  const scroller = page.closest('.home-section');
  const orders = [get('cfg_logger_order'), get('cfg_logger_km_order')];
  let source = 0, cursor = null, sequence = 0, pending, retry, dirty, order;
  let demoLogs = [[], [], []], demoMode = 1;
  const visible = () => page.classList.contains('active') && !document.hidden;
  function cancel() {
    clearTimeout(retry);
    pending = null;
    dirty = false;
  }

  const fieldPattern = /^(Status|Config): ([^=]+?) *= *(.*)$/s;
  let language = document.documentElement.lang === 'en' ? 1 : 0;
  function translated(pairs, text) {
    const pair = pairs.find(([de, en]) => text === de || text === en);
    return pair ? pair[language] : text;
  }

  // The buffer can contain both languages after a settings change. Look up
  // each original key separately, including the field-specific meaning of "off".
  function valueLine(row, time, [, kind, originalKey, originalValue]) {
    const pair = km271LogText[kind].find(([de, en]) => originalKey === de || originalKey === en);
    // Both MQTT spellings identify the same field, independent of its reading.
    kmFilterTarget(row, 'point', kind + ':' + (pair?.[0] ?? originalKey));
    const key = pair ? pair[language] : originalKey;
    const timer = kind === 'Config' && /^(?:HK|hc)[12]_T\d\d$/.test(key);
    let value = originalValue;
    if (timer) value = value.replace(/[a-z]+/gi, word => translated(km271LogText.timer, word));
    else if (pair?.[2]) value = translated(km271LogText.values[pair[2]], value);
    else if (pair && kind === 'Config') value = value.replace(/\S+$/, unit => translated(km271LogText.units, unit));
    const area = document.createElement('span'), name = document.createElement('span');
    const result = document.createElement('strong');
    const group = kind === 'Status' && /^(HK[12]|hc[12]|WW|ww|Kessel|boiler|Brenner|burner|Solar|solar)_(.+)$/.exec(key);
    area.textContent = group ? group[1] : kind === 'Config' ? user_translations.km_log_config[language ? 'en' : 'de'] : kind;
    name.textContent = (group ? group[2] : key).replace(/_/g, ' ');
    row.className = 'log-value';
    if (timer) {
      // Keep each switching point together and preserve the original text on copy.
      row.classList.add('log-timer');
      value.split('|').forEach((point, index) => {
        if (index) result.append('|', document.createElement('wbr'));
        result.append(point);
      });
    } else {
      result.textContent = value;
    }
    if (kind === 'Status' && /^-?\d+(?:[.,]\d+)?$/.test(value)) {
      if (/^(?:HK[12]_(?:Pumpe|Mischerstellung)|hc[12]_(?:pump|mixer))$/.test(key)) result.textContent += ' %';
      else if (/(?:temperatur|_temp)(?:_gedaempft|_damped)?$|_setpoint$|^solar_(?:Warmwasser|Kollektor|ww|collector)$/i.test(key))
        result.textContent += ' °C';
    }
    row.replaceChildren(time, '\t', area, '\t', name, '\t', result);
  }

  function logLine(entry, row) {
    const match = /^(\d\d\.\d\d \d\d:\d\d:\d\d|--\.-- --:--:--)  (.*)$/s.exec(entry);
    if (!match) return createLogLine(entry);
    const [, stamp, message] = match;
    // EspWebUI's severity parser expects a bracket before the level.
    if (!row) row = source ? document.createElement('div') : createLogLine('[' + stamp + ']  ' + message);
    const time = row.querySelector('time') || document.createElement('time');
    time.textContent = stamp;
    const field = source && fieldPattern.exec(message);
    if (field) {
      row.title = message; // Original MQTT spelling for inspection and language changes.
      valueLine(row, time, field);
      return row;
    }
    if (!source || !kmWireLine(row, time, message)) row.replaceChildren(time, '  ' + message);
    return row;
  }

  // EspWebUI 0.0.17's single-source reader cannot include the selected source.
  // Keep the same bounded batches, cursor and retry semantics, scoped to this tab.
  function read(full = false) {
    if (!visible() || log.hidden) return;
    if (full) { cancel(); cursor = null; order = undefined; }
    if (isGitHubPages()) {
      const rows = demoLogs[source ? demoMode : 0].map(entry => logLine(entry));
      output.replaceChildren(...(orders[source].value === '1' ? rows.reverse() : rows));
      empty.hidden = rows.length > 0;
      filter.filterRows();
      return;
    }
    if (typeof ws === 'undefined' || ws?.readyState !== WebSocket.OPEN) return;
    if (pending) { dirty = true; return; }
    pending = ++sequence;
    sendData('logger_read', JSON.stringify({ request: pending, cursor, source }));
    retry = setTimeout(() => { cancel(); read(); }, 2000);
  }

  function show() {
    cancel();
    if (!visible()) return;
    if (crash.hidden) read(true);
    else refreshCrash();
  }
  for (const button of buttons) {
    button.addEventListener('click', () => {
      if (button.getAttribute('aria-pressed') === 'true') return;
      const key = button.dataset.diagnostic;
      for (const tab of buttons) tab.setAttribute('aria-pressed', String(tab === button));
      log.hidden = key === 'crash';
      crash.hidden = !log.hidden;
      const km = key === 'km271';
      source = km ? 1 : 0;
      get('p10_km271').hidden = get('log_filter_field').hidden = get('km_order_field').hidden = !km;
      get('log_level_field').hidden = get('log_order_field').hidden = km;
      output.replaceChildren();
      empty.hidden = true;
      filter.refresh();
      show();
    });
  }
  new MutationObserver(show).observe(page, { attributes: true, attributeFilter: ['class'] });
  new MutationObserver(() => {
    const next = document.documentElement.lang === 'en' ? 1 : 0;
    if (next === language) return;
    language = next;
    filter.refresh();
    for (const row of output.querySelectorAll('.log-value')) {
      valueLine(row, row.querySelector('time'), fieldPattern.exec(row.title));
    }
  }).observe(document.documentElement, { attributes: true, attributeFilter: ['lang'] });
  document.addEventListener('visibilitychange', show);
  window.addEventListener('pagehide', cancel);
  window.addEventListener('pageshow', show);
  window.addEventListener('webui:connected', () => read(true));
  window.addEventListener('webui:disconnected', cancel);
  get('p10_log_refresh_btn').addEventListener('click', () => read(true));
  get('p10_log_clr_btn').addEventListener('click', () => {
    if (isGitHubPages()) { demoLogs[source ? demoMode : 0] = []; read(true); }
    else sendData('p10_log_clr_btn', String(source));
  });
  if (isGitHubPages()) {
    window.addEventListener('demo-logs', ({ detail }) => { demoLogs = detail; read(true); });
    get('cfg_logger_filter').addEventListener('change', event => {
      if (event.target.value === '-1') return;
      demoMode = event.target.value === '6' ? 2 : 1;
      read(true);
    });
    for (const select of orders) select.addEventListener('change', () => read(true));
  }
  window.addEventListener('webui:message', ({ detail: data }) => {
    if (data.type === 'loggerChanged') {
      const changed = data.revision >>> 31;
      orders[changed].value = data.order;
      if (source !== changed) return;
      const changedOrder = order !== undefined && order !== data.order;
      // KM271 notifications also signal counter changes at the same row cursor.
      if (changedOrder || source === 1 || cursor !== data.revision) read(changedOrder);
      return;
    }
    if (data.type !== 'loggerEntries' || data.source !== source || data.request !== pending ||
        !visible() || log.hidden) return;
    const again = dirty;
    cancel();
    if (order !== undefined && data.order !== order && !data.reset) { read(true); return; }
    orders[source].value = data.order;
    const descending = data.order === 1;
    const top = scroller.getBoundingClientRect().top;
    const follow = descending ? output.getBoundingClientRect().top >= top - 8 :
      scroller.scrollTop + scroller.clientHeight >= scroller.scrollHeight - 48;
    const anchor = !data.reset && !follow && Array.from(output.children).find(row => row.getBoundingClientRect().bottom > top);
    const before = anchor && anchor.getBoundingClientRect().top;
    if (data.reset) output.replaceChildren();
    const replace = data.replace || 0;
    for (let i = 0; i < replace; ++i) {
      const row = output.children[descending ? replace - 1 - i : output.children.length - replace + i];
      if (!row) { read(true); return; }
      if (row.textContent !== data.entries[i]) logLine(data.entries[i], row);
    }
    for (let i = replace; i < data.entries.length; ++i) {
      const row = logLine(data.entries[i]);
      if (descending) output.prepend(row);
      else output.appendChild(row);
    }
    while (output.children.length > data.limit) {
      (descending ? output.lastElementChild : output.firstElementChild).remove();
    }
    empty.hidden = output.childElementCount > 0;
    filter.filterRows();
    if (anchor?.isConnected) scroller.scrollTop += anchor.getBoundingClientRect().top - before;
    else if (!data.reset && !descending && follow && data.entries.length > replace && !output.lastElementChild?.hidden)
      output.lastElementChild?.scrollIntoView({ block: 'nearest' });
    cursor = data.cursor;
    order = data.order;
    if (again || data.more) read();
  });
  show();
}

function initRestartActions() {
  const settings = document.getElementById('tab12');
  const shortcut = document.getElementById('settings_restart');
  settings.addEventListener('change', event => {
    if (event.target.matches('[id^="cfg_gpio_"], [id^="cfg_alarm_"], [id^="cfg_wifi_"], [id^="cfg_eth_"]')) shortcut.hidden = false;
  });
  for (const id of ['p12_gpio_apply', 'p12_wifi_ssid_apply_btn', 'p12_wifi_ap_apply_btn']) {
    document.getElementById(id).addEventListener('click', () => { shortcut.hidden = false; });
  }
  const setup = document.querySelector('.setupModeBar');
  new MutationObserver(() => {
    if (setup.style.display === 'inline-flex') shortcut.hidden = false;
  }).observe(setup, { attributes: true, attributeFilter: ['style'] });
  const actions = document.querySelectorAll('.restart-actions button');
  window.addEventListener('webui:connected', () => {
    for (const action of actions) action.disabled = false;
    shortcut.hidden = true;
  });
  for (const button of actions) {
    button.addEventListener('click', () => {
      const lang = document.getElementById('cfg_lang').value === '1' ? 'en' : 'de';
      if (isGitHubPages() || !confirm(user_translations.restart_confirm[lang])) return;
      for (const action of actions) action.disabled = true;
      restartFunction();
    });
  }
}
