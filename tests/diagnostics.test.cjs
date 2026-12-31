const { test } = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const source = fs.readFileSync('web/js/information.js', 'utf8');

function browser() {
  const elements = {}, events = {}, sent = [];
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
  vm.runInNewContext(source + '\ninitDiagnostics();', {
    document: { getElementById: get, addEventListener: listen },
    window: { addEventListener: listen }, MutationObserver: class { observe() {} },
    isGitHubPages: () => false, initCrashDiagnostics: () => () => {},
    ws: { readyState: 1 }, WebSocket: { OPEN: 1 }, setTimeout() {}, clearTimeout() {},
    createLogLine: text => text, sendData: (id, value) => sent.push([id, JSON.parse(value)]),
  });
  const receive = detail => events['webui:message']({ detail });
  return { get, sent, receive, rows: () => get('p10_log_output').children,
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
