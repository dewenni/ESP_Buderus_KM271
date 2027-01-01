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

function kmFilterTarget(row, field, id) {
  row.dataset[field] = id;
  row.tabIndex = 0;
  row.setAttribute('role', 'button');
  row.setAttribute('aria-haspopup', 'dialog');
  row.setAttribute('aria-controls', 'km_context');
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
      kmFilterTarget(row, 'register', reg.id);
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
function kmFilterRows(rows, selected, operation, field = 'register') {
  let key, direction, shown = 0;
  const choices = new Set(selected);
  for (const row of rows) {
    const { wire } = row.dataset, id = row.dataset[field];
    if (!wire || wire !== direction + '+') {
      direction = wire;
      key = id;
    }
    if (id) choices.add(id);
    const hide = Boolean(key && selected.size && selected.has(key) === (operation === 'hide'));
    if (row.hidden !== hide) row.hidden = hide;
    if (!hide) ++shown;
  }
  return { choices, shown };
}

function initKmLogFilter(output) {
  const get = name => document.getElementById('km_' + name);
  const t = key => user_translations[key][document.documentElement.lang === 'en' ? 'en' : 'de'];
  const mode = document.getElementById('cfg_logger_filter');
  const descending = () => document.getElementById('cfg_logger_km_order').value === '1';
  const context = get('context'), picker = get('picker');
  function load(field, pattern) {
    const storageKey = 'km271-' + field + '-filter';
    const state = { field, storageKey, selected: new Set(), operation: 'hide' };
    try {
      const saved = JSON.parse(sessionStorage.getItem(storageKey));
      if (Array.isArray(saved?.ids) && ['hide', 'show'].includes(saved.mode)) {
        state.operation = saved.mode;
        state.selected = new Set(saved.ids.filter(id => typeof id === 'string' && pattern.test(id)));
      }
    } catch { /* The filter also works without browser storage. */ }
    return state;
  }
  const registers = load('register', /^[0-9A-F]{4}$/);
  const points = load('point', /^(Status|Config):.+$/);
  let active, known = new Set(), draft, current;

  function name(id) {
    const lang = document.documentElement.lang === 'en' ? 1 : 0;
    if (active === points) {
      const [kind, key] = id.split(':');
      const pair = km271LogText[kind].find(([de]) => de === key);
      return (kind === 'Config' ? t('km_log_config') + ' · ' : '') + (pair?.[lang] ?? key).replace(/_/g, ' ');
    }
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
    if (!active) {
      if (!document.getElementById('log_filter_field').hidden)
        for (const row of output.querySelectorAll('[hidden]')) row.hidden = false;
      get('filtered').hidden = true;
      return;
    }
    const rows = Array.from(output.children);
    const { selected, operation, field } = active;
    const { choices, shown } = kmFilterRows(descending() ? rows.reverse() : rows, selected, operation, field);
    known = choices;
    get('filtered').hidden = !rows.length || shown > 0;
    get('count').textContent = (selected.size ? shown + ' ' + t('km_raw_of') + ' ' : '') +
      rows.length + ' ' + (rows.length === 1 ? t('km_raw_single') : selected.size ? t('km_raw_filtered_entries') : t('km_raw_entries'));
  }

  function apply(action, ids) {
    active.selected = new Set(ids);
    active.operation = action;
    try { sessionStorage.setItem(active.storageKey, JSON.stringify({ mode: action, ids: [...ids] })); } catch {}
    refresh();
  }

  function choose(action, ids) {
    context.close();
    picker.close();
    apply(action, ids);
    get('filter').focus({ preventScroll: true });
  }

  function refresh() {
    const next = document.getElementById('log_filter_field').hidden ? null :
      mode.value === '6' ? registers : mode.value === '2' ? points : null;
    if (active !== next) { context.close(); picker.close(); }
    active = next;
    get('filter').hidden = get('summary').hidden = !active;
    get('active').hidden = !active?.selected.size;
    if (!active) return filterRows();
    const { selected, operation } = active;
    get('picker_title').textContent = t(active === points ? 'km_point_pick' : 'km_raw_pick');
    get('filter').setAttribute('aria-pressed', String(selected.size > 0));
    get('operation').setAttribute('aria-label', t('km_raw_operation'));
    get('operation').value = operation;
    get('items').replaceChildren();
    for (const id of selected) {
      const button = document.createElement('button');
      button.type = 'button';
      button.dataset.uiLocal = '';
      if (active === registers) button.dataset.register = id;
      button.className = 'km-flat';
      const remove = document.createElement('span');
      remove.textContent = '×';
      const label = active === points ? name(id) : '0x' + id;
      button.append(label + ' ', remove);
      button.setAttribute('aria-label', label + ' · ' + t('km_raw_remove'));
      button.title = name(id);
      button.onclick = () => {
        selected.delete(id);
        apply(operation, selected);
        (get('items').firstElementChild || get('filter')).focus({ preventScroll: true });
      };
      get('items').append(button);
    }
    for (const dialog of [context, picker]) dialog.querySelector('.km-close').setAttribute('aria-label', t('km_raw_close'));
    get('search').placeholder = t(active === points ? 'km_point_search' : 'km_raw_search');
    get('search').setAttribute('aria-label', get('search').placeholder);
    filterRows();
  }

  function openContext(event) {
    const row = event.target.closest('[data-register], [data-point]');
    if (!active || !row?.dataset[active.field] || (event.type === 'click' && !window.getSelection().isCollapsed)) return;
    if (event.type === 'keydown') {
      if (!['Enter', ' '].includes(event.key) || event.repeat) return;
      event.preventDefault();
    }
    current = row.dataset[active.field];
    get('register').textContent = active === points ? name(current) : t('km_raw_register') + ' 0x' + current;
    get('description').textContent = active === points ? '' : name(current);
    const rect = row.getBoundingClientRect();
    const x = event.clientX || row.querySelector(active === points ? 'span:last-of-type' : 'b').getBoundingClientRect().left;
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
    const choices = [...known].map(id => [id, name(id)]);
    const sortBy = active === points ? 1 : 0;
    choices.sort((a, b) => a[sortBy].localeCompare(b[sortBy]));
    for (const [id, text] of choices) {
      const address = active === registers ? '0x' + id : '';
      if (!(address + text).toLowerCase().replace(/\s/g, '').includes(needle)) continue;
      const label = document.createElement('label'), box = document.createElement('input');
      box.type = 'checkbox';
      box.checked = draft.has(id);
      box.onchange = () => { box.checked ? draft.add(id) : draft.delete(id); updateDraft(); };
      label.append(box);
      if (address) {
        const code = document.createElement('code');
        code.textContent = address;
        label.append(code);
      }
      label.append(text);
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
    const { selected, operation } = active;
    if (operation === 'show' && selected.size > 1) choose('show', [...selected].filter(id => id !== current));
    else choose('hide', operation === 'hide' ? [...selected, current] : [current]);
  };
  get('more').onclick = () => { context.close(); openPicker([...active.selected, current]); };
  get('filter').onclick = () => openPicker(active.selected);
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
  get('operation').onchange = () => apply(get('operation').value, active.selected);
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
