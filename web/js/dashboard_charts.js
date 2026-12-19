// Temperatures and states are sampled by the ESP, once per minute.
// Browser timestamps are derived from ESP uptime, so NTP corrections on the ESP
// cannot move historical points. No sessionStorage or browser-side sampling.
const DASHBOARD_SAMPLE_MS = 60000;

class DashboardHistory {
  constructor() { this.rows = []; }
  prune(now) {
    const cutoff = now - 3600000;
    this.rows = this.rows.filter(row => row[0] >= cutoff && row[0] <= now);
  }
}

// Validate a page before touching the displayed history.
function dashboardHistoryRows(message, offset, seconds) {
  if (!Array.isArray(message.rows) || message.rows.length > 4 || !Number.isInteger(message.now)) return null;
  let previous = -Infinity;
  for (const row of message.rows) {
    if (!Array.isArray(row) || row.length !== 15 || !row.every(Number.isInteger) ||
        row[0] <= previous || row[0] > message.now || message.now - row[0] > seconds ||
        row[1] < 0 || row[1] > 4095 || row[2] < 0 || row[2] > 63 ||
        row.slice(3).some(v => v < -32768 || v > 32767)) return null;
    previous = row[0];
  }
  return message.rows.map(row => [offset + row[0] * 1000, ...row.slice(1)]);
}

// Bounded cubic interpolation: tangents flatten at extrema and cannot overshoot.
function dashboardSmoothPath(points) {
  if (!points.length) return "";
  const point = p => p.map(v => v.toFixed(2)).join(",");
  let path = `M${point(points[0])}`;
  if (points.length === 2) return path + `L${point(points[1])}`;
  const slopes = points.slice(1).map((p, i) => (p[1] - points[i][1]) / (p[0] - points[i][0]));
  const tangent = i => i === 0 ? slopes[0] : i === slopes.length ? slopes.at(-1) :
    slopes[i - 1] * slopes[i] > 0 ? Math.sign(slopes[i]) * Math.min(Math.abs(slopes[i - 1]), Math.abs(slopes[i])) : 0;
  for (let i = 1; i < points.length; ++i) {
    const a = points[i - 1], b = points[i], h = (b[0] - a[0]) / 3;
    path += `C${point([a[0] + h, a[1] + h * tangent(i - 1)])} ${point([b[0] - h, b[1] - h * tangent(i)])} ${point(b)}`;
  }
  return path;
}

// Separate measured paths from straight visual bridges; never add samples.
function dashboardChartPaths(rows, column, step, x, y) {
  let line = "", gaps = "", previous = null, missing = false, segment = [];
  const point = row => `${x(row[0]).toFixed(2)},${y(row[column]).toFixed(2)}`;
  const flush = () => { line += dashboardSmoothPath(segment); segment = []; };
  for (const row of rows) {
    if (row[column] === null) { missing = true; continue; }
    const gap = previous && (missing || row[0] - previous[0] > DASHBOARD_SAMPLE_MS * 1.5);
    if (gap) {
      gaps += `M${point(previous)}L${point(row)}`;
      if (!step) flush();
    }
    if (step) line += !previous || gap ? `M${point(row)}` : `H${x(row[0]).toFixed(2)}V${y(row[column]).toFixed(2)}`;
    else segment.push([x(row[0]), y(row[column])]);
    previous = row;
    missing = false;
  }
  if (!step) flush();
  return { line, gaps };
}

// Read real samples only. Every interval touching a gap remains unknown.
function dashboardChartSample(rows, time, sampleMs = DASHBOARD_SAMPLE_MS) {
  const before = rows.findLast(row => row[0] <= time);
  const after = rows.find(row => row[0] >= time);
  if (!before || before[1] === null) return null;
  if (!after) return time - before[0] <= sampleMs ? before : null;
  if (after[1] === null || after[0] - before[0] > sampleMs * 1.5) return null;
  return time - before[0] <= after[0] - time ? before : after;
}

function initDashboardCharts() {
  const get = id => document.getElementById(id);
  const ready = get("p01_chart_valid"), lost = get("connectionLostBar"), tab = get("tab1");
  const historyTab = get("tab15"), range = get("history_range");
  const dashboardSeconds = 3600;
  const view = () => tab.classList.contains("active") ? dashboardSeconds :
    historyTab.classList.contains("active") ? Number(range.value) : 0;
  const sampleMs = DASHBOARD_SAMPLE_MS, timeoutMs = 15000;
  const language = () => get("cfg_lang").value === "1" ? "en" : "de";
  const text = key => user_translations[key][language()];
  const number = element => element.textContent.trim() === "" ? NaN : Number(element.textContent.trim());
  const connected = () => typeof ws !== "undefined" && ws && ws.readyState === WebSocket.OPEN;
  let mask = 0, lastStatus = 0;
  const states = Object.fromEntries(["burner", "priority"].map((name, i) => [name, {
    label: () => text(i === 0 ? "chart_burner" : "chart_priority"), bit: 6 + i, valid: false, history: new DashboardHistory()
  }]));
  const charts = Array.from(document.querySelectorAll("[data-chart]"), card => {
    const state = states[card.dataset.chartState];
    let legend;
    if (state) {
      legend = document.createElement("div");
      legend.className = "dash-chart-legend";
      legend.innerHTML = `<span class="dash-chart-state-name"><i class="svg ${card.dataset.chartState === "burner" ? "i_flame" : "i_water"}" aria-hidden="true"></i><span></span></span><span class="dash-chart-key-on"></span><span class="dash-chart-key-off"></span>`;
      card.querySelector(".dash-history-plot").prepend(legend);
    }
    return { card, chart: card.querySelector(".dash-chart"), status: card.querySelector(".dash-chart-status"),
      fields: card.dataset.chart.split(",").map(get), bit: Number(card.dataset.chartBit),
      history: new DashboardHistory(), primary: Number(card.dataset.chartPrimary ?? 1), state, legend };
  });
  const ns = "http://www.w3.org/2000/svg";
  function node(tag, attrs, content) {
    const element = document.createElementNS(ns, tag);
    for (const [key, value] of Object.entries(attrs)) element.setAttribute(key, value);
    if (content !== undefined) element.textContent = content;
    return element;
  }
  function draw(c) {
    if (document.hidden || !tab.classList.contains("active") || !c.card.getClientRects().length) return;
    const now = Date.now();
    c.history.prune(now);
    const rows = c.history.rows, values = rows.flatMap(row => row.slice(1)).filter(Number.isFinite);
    const width = Math.floor(c.chart.clientWidth), height = Math.floor(c.chart.clientHeight);
    if (width < 90 || height < 60) return;
    const left = 29, right = width - 8, top = 9, bottom = height - 23;
    const min = values.length ? Math.floor((Math.min(...values) - 2) / 5) * 5 : 0;
    const max = values.length ? Math.max(min + 5, Math.ceil((Math.max(...values) + 2) / 5) * 5) : 100;
    const x = t => left + (t - (now - 3600000)) / 3600000 * (right - left);
    const y = v => bottom - (v - min) / (max - min) * (bottom - top);
    const time = t => new Date(t).toLocaleTimeString(language(), { hour: "2-digit", minute: "2-digit", hour12: false });
    const labels = c.fields.map(field => field.closest(".dash-reading").querySelector(".dash-reading-label").textContent.trim());
    const title = c.card.querySelector(".dash-header").textContent;
    const svg = node("svg", { viewBox: `0 0 ${width} ${height}`, role: "img", "aria-label": title });
    svg.append(node("title", {}, `${title}: ${labels.join(" / ")}`));
    const summary = () => {
      c.status.textContent = rows.some(row => row[1] !== null) ? "" : text("chart_wait");
    };
    summary();
    if (c.state) {
      c.legend.querySelector(".dash-chart-state-name span").textContent = c.state.label();
      c.legend.querySelector(".dash-chart-key-on").textContent = text("on");
      c.legend.querySelector(".dash-chart-key-off").textContent = text("chart_off");
      c.state.history.prune(now);
      const events = c.state.history.rows;
      for (let i = 0; i < events.length; ++i) {
        const [start, state] = events[i], end = events[i + 1]?.[0] ?? (c.state.valid ? Math.min(now, start + sampleMs) : start);
        if (state !== 1 || end <= start) continue;
        const rect = node("rect", { x: x(start), y: top, width: x(end) - x(start), height: bottom - top,
          class: "dash-chart-state" });
        rect.append(node("title", {}, `${c.state.label()}: ${text("on")} · ${time(start)}`));
        svg.append(rect);
      }
    }
    for (let i = 0; i <= 2; ++i) {
      const value = min + (max - min) * i / 2;
      svg.append(node("line", { x1: left, x2: right, y1: y(value), y2: y(value), class: "dash-chart-grid" }));
      svg.append(node("text", { x: left - 5, y: y(value) + 4, "text-anchor": "end" }, value));
      const t = now - 3600000 + 1800000 * i;
      svg.append(node("text", { x: x(t), y: height - 5, "text-anchor": i === 0 ? "start" : i === 2 ? "end" : "middle" }, time(t)));
    }
    for (const column of [1, 2]) {
      const step = column === 1 && c.fields[0].id.endsWith("_set");
      const paths = dashboardChartPaths(rows, column, step, x, y);
      const cls = column === c.primary + 1 ? "dash-chart-actual" : "dash-chart-target";
      svg.append(node("path", { d: paths.line, class: cls }));
      svg.append(node("path", { d: paths.gaps, class: `${cls} dash-chart-gap` }));
      const last = rows.at(-1);
      if (last && last[column] !== null) svg.append(node("circle", { cx: x(last[0]), cy: y(last[column]), r: 3, class: cls }));
    }
    const guide = node("line", { x1: 0, x2: 0, y1: top, y2: bottom, class: "dash-chart-guide", visibility: "hidden" });
    const overlay = node("rect", { x: left, y: top, width: right - left, height: bottom - top, fill: "transparent" });
    const inspect = event => {
      if (!rows.length) return;
      const bounds = svg.getBoundingClientRect();
      const t = now - 3600000 + ((event.clientX - bounds.left) / bounds.width * width - left) / (right - left) * 3600000;
      const row = dashboardChartSample(rows, t, sampleMs);
      const position = row ? x(row[0]) : Math.max(left, Math.min(right, x(t)));
      guide.setAttribute("x1", position); guide.setAttribute("x2", position); guide.setAttribute("visibility", "visible");
      c.status.textContent = !row ? `${time(t)} · ${text("chart_gap")}` :
        `${time(row[0])} · ${labels[0]} ${row[1].toLocaleString(language())} / ${labels[1]} ${row[2].toLocaleString(language())} °C`;
    };
    overlay.addEventListener("pointermove", inspect);
    overlay.addEventListener("pointerdown", inspect);
    overlay.addEventListener("pointerleave", () => { guide.setAttribute("visibility", "hidden"); summary(); });
    svg.append(guide, overlay); c.chart.replaceChildren(svg);
  }
  const analysis = initOperatingHistory(charts, language);
  const drawAnalysis = () => {
    if (document.hidden || !historyTab.classList.contains("active")) return;
    const seconds = Number(range.value);
    const loading = cachedSeconds < seconds && connected();
    if (!loading) {
      analysis.render(remoteRows, seconds, false, cachedSeconds === seconds ? cachedBounds : null);
      return;
    }
    if (!pending?.backwards || !pending.limit || pending.seconds < seconds) {
      analysis.render([], seconds, true, null);
      return;
    }

    const preview = pending.reuse ? pending.rows.concat(remoteRows) : pending.rows;
    analysis.render(preview, seconds, true, pending.seconds === seconds ? pending.bounds : null);
  };
  let analysisQueued = false;
  function queueAnalysis() {
    if (analysisQueued || document.hidden || !historyTab.classList.contains("active")) return;
    analysisQueued = true;
    requestAnimationFrame(() => {
      analysisQueued = false;
      drawAnalysis();
    });
  }
  let remoteRows = [], cachedSeconds = 0, cachedBounds = null, sequence = 0, boot = null, clockOffset = 0;
  let requestId = 0, pending = null, timer;
  function clearHistory() {
    remoteRows = [];
    cachedSeconds = 0;
    cachedBounds = null;
    sequence = 0;
    boot = null;
    clockOffset = 0;
  }
  function cancelTimer() {
    clearTimeout(timer);
    timer = undefined;
  }
  function schedule(callback, delay) {
    cancelTimer();
    timer = setTimeout(() => {
      timer = undefined;
      callback();
    }, delay);
  }
  function retry() {
    pending = null;
    queueAnalysis();
    schedule(() => sync(true), 5000);
  }
  function requestPage() {
    if (!connected() || !pending) return;
    const suffix = pending.backwards ? ":back" : "";
    const value = `${pending.id}:${pending.cursor}:${pending.limit}:${pending.seconds}${suffix}`;
    ws.send(JSON.stringify({ elementId: "dashboard_history", value }));
    schedule(retry, 10000); // A full queue/lost response must not leave a half-loaded chart.
  }
  function sync(forceFull = false) {
    const requested = view();
    if (!connected() || !requested || document.hidden) return;
    // Keep the larger snapshot while the dashboard only displays its last hour.
    const seconds = Math.max(requested, cachedSeconds);
    if (!forceFull && pending && pending.seconds >= seconds) return;
    const backwards = forceFull || seconds > cachedSeconds;
    const reuse = backwards && seconds > cachedSeconds && remoteRows.length > 0;
    // Cached rows are consecutive ring entries, even if some minutes were missed.
    const cursor = backwards ? (reuse ? sequence - remoteRows.length + 1 : 0) : sequence + 1;
    pending = { id: ++requestId, cursor, limit: 0, seconds, backwards, reuse,
      rows: [], bounds: null, snapshotEnd: 0, boot, offset: clockOffset };
    requestPage();
  }
  function applyHistory(rows = remoteRows) {
    const cutoff = Date.now() - dashboardSeconds * 1000;
    const recent = rows.filter(row => row[0] >= cutoff);
    for (const c of charts) {
      c.history.rows = recent.map(row => [row[0], ...(row[1] & (1 << c.bit) ?
        row.slice(3 + 2 * c.bit, 5 + 2 * c.bit).map(v => v / 10) : [null, null])]);
    }
    for (const [i, state] of Object.values(states).entries()) {
      state.history.rows = recent.map(row => [row[0], row[1] & (1 << state.bit) ? (row[2] >> i) & 1 : null]);
      // Never extend an overlay across an interval the ESP did not sample.
      state.history.rows = state.history.rows.flatMap((row, i, rows) =>
        i && row[0] - rows[i - 1][0] > sampleMs * 1.5 ? [[rows[i - 1][0] + sampleMs, null], row] : [row]);
    }
    charts.forEach(draw);
  }
  window.addEventListener("webui:message", event => {
    const data = event.detail;
    if (data.type !== "dashboardHistory" || !pending || data.request !== pending.id) return;
    if (![data.boot, data.end, data.next, data.nextIn].every(v => Number.isInteger(v) && v >= 0) ||
        typeof data.reset !== "boolean" || data.nextIn > 60 || (data.next && data.next > data.end)) { retry(); return; }
    if (pending.backwards && (data.reset !== !pending.limit || !Number.isInteger(data.first) ||
        data.first < Math.max(1, pending.limit) || data.first > data.end + 1 ||
        (data.next && (data.next <= data.first || (pending.cursor && data.next >= pending.cursor))))) {
      retry();
      return;
    }
    if ((!pending.backwards && data.reset) || (!data.reset && pending.boot !== data.boot) ||
        (pending.reuse && (data.boot !== boot || data.first > sequence || data.end < sequence))) {
      if (data.boot !== boot || pending.reuse) clearHistory();
      sync(true);
      queueAnalysis();
      return;
    }

    const offset = data.reset && !pending.reuse ? Date.now() - data.now * 1000 : pending.offset;
    const rows = dashboardHistoryRows(data, offset, pending.seconds);
    if (!rows) { retry(); return; }
    const adjacent = pending.backwards ? pending.rows[0] ?? (pending.reuse ? remoteRows[0] : undefined) :
      pending.rows.at(-1) ?? remoteRows.at(-1);
    if (adjacent && rows.length && (pending.backwards ? rows.at(-1)[0] >= adjacent[0] : rows[0][0] <= adjacent[0])) {
      retry();
      return;
    }
    if (data.reset) {
      if (boot !== null && boot !== data.boot) clearHistory();
      pending.boot = data.boot;
      pending.offset = offset;
      pending.snapshotEnd = data.end;
      pending.bounds = Array.isArray(data.bounds) && data.bounds.length === 12 &&
        data.bounds.every(value => value === null || (Number.isInteger(value) && value >= -1280 && value <= 2550)) ?
        data.bounds : null;
    }
    if (pending.backwards) pending.rows.unshift(...rows);
    else pending.rows.push(...rows);
    if (data.next) {
      if (!cachedSeconds && tab.classList.contains("active")) applyHistory(pending.rows);
      pending.cursor = data.next;
      pending.limit = pending.backwards ? data.first : data.end;
      if (cachedSeconds < Number(range.value)) queueAnalysis();
      requestPage();
      return;
    }
    if (pending.backwards) {
      remoteRows = pending.reuse ? pending.rows.concat(remoteRows) : pending.rows;
      cachedBounds = pending.bounds;
      if (!pending.reuse) sequence = pending.snapshotEnd;
    } else {
      if (pending.rows.length) {
        remoteRows.push(...pending.rows);
        cachedBounds = null;
      }
      sequence = data.end;
    }
    cachedSeconds = pending.seconds;
    const cutoff = Date.now() - cachedSeconds * 1000;
    remoteRows = remoteRows.filter(row => row[0] >= cutoff).slice(-(cachedSeconds / 60 + 1));
    boot = data.boot;
    clockOffset = pending.offset;
    pending = null;
    if (tab.classList.contains("active")) applyHistory();
    drawAnalysis();
    schedule(sync, data.end > sequence ? 0 : Math.max(1000, data.nextIn * 1000 + 250));
  });
  window.addEventListener("webui:connected", () => {
    mask = 0;
    clearHistory();
    pending = null;
    cancelTimer();
    refresh();
  });
  function updateLive() {
    const online = connected() && Date.now() - lastStatus <= timeoutMs;
    let changed = false;
    for (const state of Object.values(states)) {
      const valid = online && !!(mask & (1 << state.bit));
      changed ||= state.valid !== valid;
      state.valid = valid;
    }
    if (changed) charts.forEach(draw);
  }
  const observer = new MutationObserver(mutations => {
    if (mutations.some(m => m.target === ready || ready.contains(m.target))) {
      mask = number(ready) || 0; lastStatus = Date.now();
    }
    if (!connected()) {
      mask = 0;
      pending = null;
      cancelTimer();
      drawAnalysis();
    }
    updateLive();
  });
  observer.observe(ready, { childList: true, characterData: true, subtree: true });
  observer.observe(lost, { attributes: true, attributeFilter: ["style", "class"] });
  const resize = new ResizeObserver(() => charts.forEach(draw));
  charts.forEach(c => resize.observe(c.chart));
  new ResizeObserver(drawAnalysis).observe(get("history_plot"));
  let previousView = view();
  const refresh = () => {
    const seconds = view();
    if (previousView !== seconds) {
      previousView = seconds;
      analysis.resetCursor();
    }
    if (tab.classList.contains("active")) applyHistory();
    drawAnalysis();
    if (seconds > (pending?.seconds ?? cachedSeconds) || timer === undefined) sync();
  };
  const pageObserver = new MutationObserver(refresh);
  for (const page of [tab, historyTab]) pageObserver.observe(page, { attributes: true, attributeFilter: ["class"] });
  range.addEventListener("change", refresh);
  const equipmentObserver = new MutationObserver(drawAnalysis);
  charts.forEach(c => equipmentObserver.observe(c.card, { attributes: true, attributeFilter: ["style", "hidden"] }));
  const localeObserver = new MutationObserver(() => { charts.forEach(draw); drawAnalysis(); });
  charts.forEach(c => localeObserver.observe(c.card.querySelector(".dash-header"), { childList: true, characterData: true, subtree: true }));
  get("cfg_lang").addEventListener("change", () => { charts.forEach(draw); drawAnalysis(); });
  document.addEventListener("visibilitychange", () => {
    if (!document.hidden) {
      updateLive();
      refresh();
    }
  });
  setInterval(() => { updateLive(); charts.forEach(draw); }, sampleMs);
  refresh(); // The socket may already be open when the page initializes.
}
