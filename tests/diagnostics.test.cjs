const { test } = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const { execFileSync } = require('node:child_process');
const source = [
  execFileSync('python3', ['-B', 'scripts/generate_log_translations.py'], { encoding: 'utf8' }),
  fs.readFileSync('web/js/lang.js', 'utf8'),
  fs.readFileSync('web/js/km271_filter.js', 'utf8'),
  fs.readFileSync('web/js/information.js', 'utf8'),
].join('\n');

function element(tag) {
  const classes = new Set();
  return {
    tag, children: [], dataset: {}, setAttribute() {},
    classList: { add: name => classes.add(name), contains: name => classes.has(name) },
    replaceChildren(...items) { this.children = items; },
    append(...items) { this.children.push(...items); },
    querySelector(tag) { return this.children.find(item => item.tag === tag) || this.children[0]?.querySelector?.(tag); },
    get lastElementChild() { return this.children.at(-1); },
    get textContent() { return this.children.map(item => item.textContent ?? item).join(''); },
    set textContent(value) { this.children = [value]; },
  };
}

function browser() {
  const elements = {}, events = {}, sent = [];
  const root = { lang: 'de' };
  const get = id => elements[id] ||= {
    hidden: id === 'p12_crash_panel', children: [], classList: { contains: () => true },
    addEventListener(name, fn) { this[name] = fn; },
    closest: () => get('scroll'), getBoundingClientRect: () => ({ top: 0 }),
    replaceChildren() { this.children = []; }, prepend(row) { this.children.unshift(row); },
    appendChild(row) { this.children.push(row); },
  };
  const tabs = ['system', 'km271', 'crash'].map(diagnostic => Object.assign(get(diagnostic), {
    dataset: { diagnostic }, pressed: String(diagnostic === 'system'),
    getAttribute() { return this.pressed; }, setAttribute(key, value) { this.pressed = value; },
  }));
  get('tab10').querySelectorAll = () => tabs;
  const listen = (name, fn) => { events[name] = fn; };
  vm.runInNewContext(source + '\ninitKmLogFilter = () => ({refresh() {}, filterRows() {}}); initDiagnostics();', {
    document: { documentElement: root, getElementById: get, addEventListener: listen, createElement: element },
    window: { addEventListener: listen }, MutationObserver: class {
      constructor(callback) { this.callback = callback; }
      observe(target) { if (target === root) root.changed = this.callback; }
    },
    isGitHubPages: () => false, initCrashDiagnostics: () => () => {},
    ws: { readyState: 1 }, WebSocket: { OPEN: 1 }, setTimeout() {}, clearTimeout() {},
    createLogLine: text => text.startsWith('[') ? element('div') : text,
    sendData: (id, value) => sent.push([id, JSON.parse(value)]),
  });
  const receive = detail => events['webui:message']({ detail });
  const rows = () => get('p10_log_output').children;
  get('p10_log_output').querySelectorAll = () => rows().filter(row => row.className === 'log-value');
  return { get, sent, receive, rows, setLanguage(lang) { root.lang = lang; root.changed(); },
    reply: (req, row, more = false) => receive({ ...req, type: 'loggerEntries', order: 1, limit: 150,
      cursor: req.source * 2 ** 31 + 1, reset: req.cursor === null, entries: [row], more }) };
}

test('two browsers select independently, ignore stale batches and clear only the requested source', () => {
  const a = browser(), b = browser();
  const old = b.sent[0][1];
  b.get('km271').click();
  assert.equal(a.sent.at(-1)[1].source, 0);
  assert.equal(b.sent.at(-1)[1].source, 1);
  assert.ok(b.sent.every(([id]) => id === 'logger_read'));
  b.reply(old, 'stale');
  b.reply(b.sent.at(-1)[1], 'km', true);
  assert.equal(b.sent.at(-1)[1].cursor, 2147483649);
  b.reply(b.sent.at(-1)[1], 'next');
  assert.deepEqual(b.rows(), ['next', 'km']);
  a.reply(a.sent[0][1], 'sys');
  assert.deepEqual(a.rows(), ['sys']);
  for (const [client, id] of [[a, 0], [b, 1]]) {
    client.get('p10_log_clr_btn').click();
    assert.deepEqual(client.sent.at(-1), ['p10_log_clr_btn', id]);
  }
});

test('only active log changes request data, sorting resets cursor and crashes suspend reads', () => {
  const b = browser();
  b.reply(b.sent[0][1], 'sys');
  const notify = (revision, order) => b.receive({ type: 'loggerChanged', revision, order });
  notify(2147483652, 1);
  notify(1, 1);
  assert.equal(b.sent.length, 1);
  notify(2, 1);
  assert.equal(b.sent.at(-1)[1].cursor, 1);
  notify(2, 0);
  assert.equal(b.sent.at(-1)[1].cursor, null);
  const count = b.sent.length;
  b.get('crash').click();
  notify(4, 0);
  b.reply(b.sent.at(-1)[1], 'late');
  assert.equal(b.sent.length, count);
  assert.deepEqual(b.rows(), []);
});

test('compact timestamps are separate from messages, values and timer strings', () => {
  const b = browser();
  b.reply(b.sent[0][1], '--.-- --:--:--  W  WIFI: reconnecting');
  assert.equal(b.rows()[0].querySelector('time').textContent, '--.-- --:--:--');
  assert.equal(b.rows()[0].textContent, '--.-- --:--:--  W  WIFI: reconnecting');
  b.get('km271').click();
  b.reply(b.sent.at(-1)[1], '31.12 23:59:59  Status: HK1_Vorlaufisttemperatur = 0', true);
  assert.equal(b.rows()[0].textContent, '31.12 23:59:59\tHK1\tVorlaufisttemperatur\t0 °C');
  b.reply(b.sent.at(-1)[1], '01.01 00:00:00  Config: hc1_T01=SP01:--|SP02:--|SP03:--');
  assert.equal(b.rows()[0].lastElementChild.textContent, 'SP01:--|SP02:--|SP03:--');
});

test('KM271 values retain units and add missing units for known measurements in both languages', () => {
  const b = browser();
  b.get('km271').click();
  for (const [field, expected] of [
    ['Status: HK1_Vorlaufisttemperatur = 0', '0 °C'],
    ['Status: hc2_room_temp = 19.5 °C', '19.5 °C'],
    ['Status: WW_Isttemperatur = 53', '53 °C'],
    ['Status: boiler_temp = 48', '48 °C'],
    ['Status: Aussentemperatur_gedaempft = -2', '-2 °C'],
    ['Status: solar_collector = -1', '-1 °C'],
    ['Status: HK2_Mischerstellung = 20', '20 %'],
    ['Status: hc1_pump = 0', '0 %'],
    ['Status: HK1_Vorlaufsolltemperatur = 45', '45 °C'],
    ['Status: ww_setpoint = 55', '55 °C'],
    ['Status: boiler_switch_on_temp = 50', '50 °C'],
    ['Status: Brenner_Ausschalttemperatur = 70', '70 °C'],
    ['Status: boiler_failure_boiler_sensor = 0', '0'],
    ['Config: solar_temp_max = 75 °C', '75 °C'],
    ['Config: solar_operation_mode = auto', 'Automatik'],
  ]) {
    b.reply(b.sent.at(-1)[1], '01.01 11:49:15  ' + field, true);
    const result = b.rows()[0].lastElementChild;
    assert.equal(result.textContent, expected, field);
    assert.equal(result.tag, 'strong', field);
  }
});

test('a language switch relabels mixed MQTT history locally, preserving ambiguous values, timers and original text', () => {
  const b = browser();
  b.get('km271').click();
  const cases = [
    ['Status: hc2_flow_temp = 32', 'HK2\tVorlaufisttemperatur\t32 °C', 'hc2\tflow temp\t32 °C'],
    ['Config: HK1_Betriebsart = Automatik', 'Konfig.\tHK1 Betriebsart\tAutomatik', 'Config\thc1 operation mode\tauto'],
    ['Config: hc1_reduction_mode = off', 'Konfig.\tHK1 Absenkungsart\tAbschalt', 'Config\thc1 reduction mode\toff'],
    ['Config: exhaust_gas_temperature_threshold = off', 'Konfig.\tAbgastemperaturschwelle\tAus', 'Config\texhaust gas temperature threshold\toff'],
    ['Config: hc1_holiday_days = 4 days', 'Konfig.\tHK1 Ferien Tage\t4 Tage', 'Config\thc1 holiday days\t4 days'],
    ['Config: Uhrzeit_Offset = -3 s/Tag', 'Konfig.\tUhrzeit Offset\t-3 s/Tag', 'Config\ttime offset\t-3 s/day'],
    ['Config: hc1_T01=SP01:Mon06:00(On)|SP02:--|SP03:Sun22:00(Off)', 'Konfig.\tHK1 T01\tSP01:Mo06:00(An)|SP02:--|SP03:So22:00(Aus)', 'Config\thc1 T01\tSP01:Mon06:00(On)|SP02:--|SP03:Sun22:00(Off)'],
    ['Config: unknown = off', 'Konfig.\tunknown\toff', 'Config\tunknown\toff'],
  ];
  for (const [field] of cases) b.reply(b.sent.at(-1)[1], '01.01 00:00:00  ' + field, true);
  const requests = b.sent.length;
  for (const lang of ['de', 'en', 'de']) {
    b.setLanguage(lang);
    cases.forEach(([original, de, en], index) => {
      const row = b.rows().at(-1 - index);
      assert.equal(row.title, original);
      assert.equal(row.textContent, '01.01 00:00:00\t' + (lang === 'de' ? de : en));
    });
    assert.equal(b.sent.length, requests);
  }
});

test('Logamatic filters follow a field across readings and languages, keeping circuits and configuration separate', () => {
  const { kmFilterRows } = vm.runInNewContext(source + '\n({kmFilterRows})');
  const b = browser();
  b.get('km271').click();
  for (const entry of [
    'Status: HK1_Vorlaufisttemperatur = 0', 'Status: hc1_flow_temp = 45',
    'Status: hc2_flow_temp = 45', 'Config: HK1_Vorlaufisttemperatur = 45',
    'Config: hc1_T01=SP01:--', 'Config: HK1_T01=SP01:Mo06:00(An)',
  ]) b.reply(b.sent.at(-1)[1], '01.01 00:00:00  ' + entry, true);
  const rows = b.rows();
  const selected = new Set([rows[5].dataset.point, rows[1].dataset.point]);
  b.setLanguage('en');
  assert.equal(kmFilterRows(rows, selected, 'show', 'point').shown, 4);
  assert.deepEqual(rows.map(row => row.hidden), [false, false, true, true, false, false]);
  assert.equal(kmFilterRows(rows, selected, 'hide', 'point').shown, 2);
});

test('register filters match unescaped addresses, keep continuations together and leave errors visible', () => {
  const { kmWireRegister, kmFilterRows, registers } = vm.runInNewContext(source + '\n({kmWireRegister, kmFilterRows, registers:km271LogText.registers})');
  assert.ok(Number.isInteger(registers['8002']));
  assert.equal(kmWireRegister(['10','10','03']).id, '1003');
  assert.equal(kmWireRegister(['80','10','10']).id, '8010');
  assert.equal(kmWireRegister(['80','10','03']), null);
  const rows = ['RX+', 'RX', 'RX+', 'RX+', 'TX', 'RX', 'RX!', 'RX!+'].map((wire, i) =>
    ({ dataset: {wire, register: ({1:'0400', 4:'8002', 5:'8003'})[i]} }));
  const selected = new Set(['0400', '8002']);
  const result = kmFilterRows(rows, selected, 'hide');
  assert.equal(result.shown, 4);
  assert.deepEqual(rows.map(row => row.hidden), [false,true,true,true,true,false,false,false]);
  assert.equal(kmFilterRows(rows, selected, 'show').shown, 7);
  assert.equal(rows[5].hidden, true);
  assert.equal(kmFilterRows(rows, new Set(), 'show').shown, rows.length);
});

test('raw counts refresh existing rows in either order, even alongside a newer telegram', () => {
  for (const order of [0, 1]) {
    const b = browser();
    b.get('km271').click();
    Object.assign(b.get('scroll'), { scrollTop: 0, scrollHeight: 100, clientHeight: 100 });
    const update = (entries, cursor, replace = 0) => {
      const req = b.sent.at(-1)[1];
      b.receive({ ...req, type: 'loggerEntries', order, limit: 150, cursor,
        reset: req.cursor === null, entries, replace });
    };
    const cursor = 2 ** 31 + 2;
    update(['older', '31.12 23:59:59  RX 04 00'], cursor);
    const first = b.rows()[order ? 0 : 1];
    b.receive({ type: 'loggerChanged', revision: cursor + 1, order });
    update(['01.01 00:00:00  RX 04 00 × 2'], cursor, 1);
    assert.equal(first.textContent, '01.01 00:00:00  RX 04 00 × 2');
    const counter = first.lastElementChild;
    assert.equal(counter.textContent, '× 2');
    assert.equal(b.rows().length, 2);
    b.receive({ type: 'loggerChanged', revision: cursor + 3, order });
    update(['01.01 00:00:01  RX 04 00 × 3', 'TX EE'], cursor + 1, 1);
    assert.equal(first.textContent, '01.01 00:00:01  RX 04 00 × 3');
    assert.equal(counter.textContent, '× 3');
    assert.deepEqual(b.rows(), order ? ['TX EE', first, 'older'] : ['older', first, 'TX EE']);
  }
});
