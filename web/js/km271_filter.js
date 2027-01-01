// The first two payload bytes are the register. Keep doubled DLEs in the
// visible wire trace, but count them only once when looking up the address.
function kmWireRegister(bytes) {
  let id = '', i = 0;
  while (id.length < 4) {
    const byte = bytes[i++];
    if (!byte || (byte === '10' && bytes[i++] !== '10')) return null;
    id += byte;
  }
  return { id, width: i * 3 - 1 };
}

function kmWireLine(row, time, message) {
  const match = /^(RX!?|TX)(\+?) ((?:[0-9A-F]{2} )*[0-9A-F]{2})(?: (× \d+))?$/.exec(message);
  if (!match) return false;
  const [, dir, continuation, bytes, count] = match;
  if (!row.dataset.wire) {
    row.dataset.wire = dir + continuation;
    const reg = !continuation && dir !== 'RX!' && kmWireRegister(bytes.split(' '));
    const body = document.createElement('span'), direction = document.createElement('span');
    direction.textContent = dir + continuation;
    direction.className = dir === 'RX!' ? 'log-error' : 'km-direction';
    body.append(time, '  ', direction, ' ');
    if (reg) {
      row.dataset.register = reg.id;
      row.tabIndex = 0;
      row.setAttribute('role', 'button');
      row.setAttribute('aria-haspopup', 'dialog');
      row.setAttribute('aria-controls', 'km_context');
      const address = document.createElement('b');
      address.textContent = bytes.slice(0, reg.width);
      body.append(address, bytes.slice(reg.width));
    } else body.append(bytes);
    row.replaceChildren(body);
  }
  if (count) {
    if (!row.classList.contains('log-counted')) {
      row.classList.add('log-counted');
      row.children[0].append(' ');
      row.append(document.createElement('strong'));
    }
    row.lastElementChild.textContent = count;
  }
  return true;
}

// Walk in wire order, even when the newest rows are displayed on top.
// Never suppress a checksum error or an orphaned continuation at ring wrap.
function kmFilterRows(rows, selected, operation) {
  let register, direction, shown = 0;
  const choices = new Set(selected);
  for (const row of rows) {
    const { wire, register: id } = row.dataset;
    if (!wire || wire !== direction + '+') {
      direction = wire;
      register = id;
    }
    if (id) choices.add(id);
    const hide = Boolean(register && selected.size && selected.has(register) === (operation === 'hide'));
    if (row.hidden !== hide) row.hidden = hide;
    if (!hide) ++shown;
  }
  return { choices, shown };
}

function initKmRegisterFilter(output) {
  const get = name => document.getElementById('km_' + name);
  const t = key => user_translations[key][document.documentElement.lang === 'en' ? 'en' : 'de'];
  const mode = document.getElementById('cfg_logger_filter');
  const rawMode = () => !document.getElementById('log_filter_field').hidden && mode.value === '6';
  const descending = () => document.getElementById('cfg_logger_km_order').value === '1';
  const context = get('context'), picker = get('picker');
  const storageKey = 'km271-register-filter';
  let selected = new Set(), known = new Set(), operation = 'hide', draft, current;
  try {
    const saved = JSON.parse(sessionStorage.getItem(storageKey));
    if (saved && Array.isArray(saved.ids) && ['hide', 'show'].includes(saved.mode)) {
      operation = saved.mode;
      selected = new Set(saved.ids.filter(id => typeof id === 'string' && /^[0-9A-F]{4}$/.test(id)));
    }
  } catch { /* The filter also works without browser storage. */ }

  function name(id) {
    const lang = document.documentElement.lang === 'en' ? 1 : 0;
    const label = km271LogText.Status[km271LogText.registers[id]];
    if (label) return label[lang].replace(/_/g, ' ');
    if (/^(800[01]|811[23]|842[45])$/.test(id)) {
      const area = id[1] === '4' ? (lang ? 'DHW' : 'WW') : (lang ? 'HC' : 'HK') + (id[1] === '0' ? '1' : '2');
      return area + ' · ' + (Number(id[3]) % 2 ? t('km_raw_status2') : t('km_raw_status1'));
    }
    if (id === 'EE00') return t('km_raw_logmode');
    if (id === '882E') return t('km_raw_integral_high');
    if (id === '882F') return t('km_raw_integral_low');
    return t('km_raw_unknown');
  }

  function filterRows() {
    const raw = rawMode();
    if (!raw) {
      if (!get('filtered').hidden || selected.size)
        for (const row of output.querySelectorAll('[data-wire][hidden]')) row.hidden = false;
      get('filtered').hidden = true;
      return;
    }
    const rows = Array.from(output.children);
    const { choices, shown } = kmFilterRows(descending() ? rows.reverse() : rows, selected, operation);
    known = choices;
    get('filtered').hidden = !rows.length || shown > 0;
    get('count').textContent = (selected.size ? shown + ' ' + t('km_raw_of') + ' ' : '') +
      rows.length + ' ' + (rows.length === 1 ? t('km_raw_single') : selected.size ? t('km_raw_filtered_entries') : t('km_raw_entries'));
  }

  function apply(action, ids) {
    selected = new Set(ids);
    operation = action;
    try { sessionStorage.setItem(storageKey, JSON.stringify({ mode: action, ids: [...selected] })); } catch {}
    refresh();
  }

  function choose(action, ids) {
    context.close();
    picker.close();
    apply(action, ids);
    get('filter').focus({ preventScroll: true });
  }

  function refresh() {
    const raw = rawMode();
    if (!raw) { context.close(); picker.close(); }
    get('filter').hidden = get('summary').hidden = !raw;
    get('filter').setAttribute('aria-pressed', String(selected.size > 0));
    get('active').hidden = !raw || !selected.size;
    get('operation').setAttribute('aria-label', t('km_raw_operation'));
    get('operation').value = operation;
    get('items').replaceChildren();
    for (const id of selected) {
      const button = document.createElement('button');
      button.type = 'button';
      button.dataset.uiLocal = '';
      button.className = 'km-flat';
      const remove = document.createElement('span');
      remove.textContent = '×';
      button.append('0x' + id + ' ', remove);
      button.setAttribute('aria-label', '0x' + id + ' · ' + t('km_raw_remove'));
      button.title = name(id);
      button.onclick = () => {
        selected.delete(id);
        apply(operation, selected);
        (get('items').firstElementChild || get('filter')).focus({ preventScroll: true });
      };
      get('items').append(button);
    }
    for (const dialog of [context, picker]) dialog.querySelector('.km-close').setAttribute('aria-label', t('km_raw_close'));
    get('search').placeholder = t('km_raw_search');
    get('search').setAttribute('aria-label', t('km_raw_search'));
    filterRows();
  }

  function openContext(event) {
    const row = event.target.closest('[data-register]');
    if (!row || !rawMode() || (event.type === 'click' && !window.getSelection().isCollapsed)) return;
    if (event.type === 'keydown') {
      if (!['Enter', ' '].includes(event.key) || event.repeat) return;
      event.preventDefault();
    }
    current = row.dataset.register;
    get('register').textContent = t('km_raw_register') + ' 0x' + current;
    get('description').textContent = name(current);
    const rect = row.getBoundingClientRect();
    const x = event.clientX || row.querySelector('b').getBoundingClientRect().left;
    context.showModal();
    const below = rect.bottom + 3;
    const top = below + context.offsetHeight <= innerHeight - 12 ? below : rect.top - context.offsetHeight - 3;
    context.style.left = Math.max(12, Math.min(x - 22, innerWidth - context.offsetWidth - 12)) + 'px';
    context.style.top = Math.max(12, Math.min(top, innerHeight - context.offsetHeight - 12)) + 'px';
    get('only').focus({ preventScroll: true });
  }

  function updateDraft() {
    get('total').textContent = draft.size + ' ' + t('km_raw_selected');
    get('show').disabled = get('hide').disabled = !draft.size;
  }
  function listChoices() {
    const needle = get('search').value.toLowerCase().replace(/\s/g, '');
    const list = get('choices');
    list.replaceChildren();
    for (const id of [...known].sort()) {
      const text = name(id);
      if (!('0x' + id + text).toLowerCase().replace(/\s/g, '').includes(needle)) continue;
      const label = document.createElement('label'), box = document.createElement('input'), code = document.createElement('code');
      box.type = 'checkbox';
      box.checked = draft.has(id);
      box.onchange = () => { box.checked ? draft.add(id) : draft.delete(id); updateDraft(); };
      code.textContent = '0x' + id;
      label.append(box, code, text);
      list.append(label);
    }
    if (!list.childElementCount) {
      const empty = document.createElement('p');
      empty.textContent = t('km_raw_no_match');
      list.append(empty);
    }
    list.scrollTop = 0;
  }
  function openPicker(ids) {
    draft = new Set(ids);
    get('search').value = '';
    listChoices();
    updateDraft();
    picker.showModal();
  }
  output.addEventListener('click', openContext);
  output.addEventListener('keydown', openContext);
  get('only').onclick = () => choose('show', [current]);
  get('exclude').onclick = () => {
    if (operation === 'show' && selected.size > 1) choose('show', [...selected].filter(id => id !== current));
    else choose('hide', operation === 'hide' ? [...selected, current] : [current]);
  };
  get('more').onclick = () => { context.close(); openPicker([...selected, current]); };
  get('filter').onclick = () => openPicker(selected);
  get('search').oninput = listChoices;
  for (const action of ['hide', 'show']) get(action).onclick = () => choose(action, draft);
  for (const dialog of [context, picker]) {
    dialog.querySelector('.km-close').onclick = () => dialog.close();
    dialog.onclick = event => {
      if (event.target !== dialog) return;
      const rect = dialog.getBoundingClientRect();
      if (event.clientX < rect.left || event.clientX > rect.right || event.clientY < rect.top || event.clientY > rect.bottom) dialog.close();
    };
  }
  window.addEventListener('resize', () => { if (context.open) context.close(); });
  get('operation').onchange = () => apply(get('operation').value, selected);
  get('reset').onclick = () => choose('hide', []);
  mode.addEventListener('change', refresh);
  mode.addEventListener('km-mode', refresh);
  window.addEventListener('webui:message', ({ detail }) => {
    if (detail.type === 'kmLogMode') {
      mode.value = detail.mode;
      refresh();
    }
  });
  refresh();
  return { refresh, filterRows };
}
