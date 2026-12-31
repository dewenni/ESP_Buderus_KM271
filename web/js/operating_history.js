function initOperatingHistory(charts, language) {
  const text = key => user_translations[key][language()];
  const get = id => document.getElementById(id);
  const plot = get("history_plot"), states = get("history_states"), bands = get("history_bands");
  const timeline = get("history_timeline"), highlight = get("history_highlight");
  const circulationOff = get("history_circulation_off");
  const status = get("history_status"), seriesMask = get("history_series_mask");
  const colors = [
    "light-dark(#9b560c, #f2a65a)", "light-dark(#aa365f, #f078a0)", "light-dark(#796b00, #e4da63)",
    "light-dark(#2869b1, #63a9ff)", "light-dark(#7350b7, #b59aff)", "light-dark(#097e75, #53d5ca)"
  ];
  const ns = "http://www.w3.org/2000/svg";
  const make = (tag, className) => {
    const el = document.createElement(tag);
    if (className) el.className = className;
    return el;
  };
  const svgNode = (parent, tag, attrs, value) => {
    const el = document.createElementNS(ns, tag);
    for (const [name, attr] of Object.entries(attrs)) el.setAttribute(name, attr);
    if (value !== undefined) el.textContent = value;
    parent.append(el);
    return el;
  };
  const swatch = () => make("i", "swatch");
  const outsideBit = 5;
  const series = [0, 1, 3, 4, outsideBit, 2].map(bit => {
    const chart = charts.find(c => c.bit === bit);
    const choice = make("label"), input = make("input"), name = make("span");
    input.type = "checkbox";
    input.checked = [0, 3, 5].includes(bit);
    input.dataset.uiLocal = "";
    choice.style.setProperty("--series", colors[bit]);
    choice.append(input, swatch(), name);
    get("history_series").append(choice);
    const reading = make("div"), readingName = make("div", "reading-name");
    reading.style.setProperty("--series", colors[bit]);
    const labels = [chart.primary, 1 - chart.primary].map(i =>
      chart.fields[i].closest(".dash-reading").querySelector(".dash-reading-label"));
    const values = labels.map(() => {
      const line = make("div", "reading-values"), caption = make("span"), value = make("strong");
      line.append(caption, value);
      return { line, caption, value };
    });
    reading.append(readingName, ...values.map(v => v.line));
    get("history_readings").append(reading);
    input.addEventListener("change", () => {
      if (typeof ws !== "undefined" && ws?.readyState === WebSocket.OPEN) {
        sendData(seriesMask.id, `${bit}:${Number(input.checked)}`);
      }
      redraw();
    });
    return { bit, chart, color: colors[bit], choice, input, name, reading, readingName, labels, values, markers: [] };
  });
  new MutationObserver(() => {
    const value = seriesMask.textContent;
    const mask = Number(value);
    if (value === "" || !Number.isInteger(mask) || mask < 0 || mask >= (1 << series.length)) return;
    for (const { bit, input } of series) input.checked = !!(mask & (1 << bit));
    redraw();
  }).observe(seriesMask, { childList: true });
  const devices = [
    [() => text("chart_burner"), 0],
    [() => text("chart_priority"), 1, 3],
    [() => text("history_charge"), 4, 1],
    [() => text("history_hc1_pump"), 2, 3],
    [() => text("history_hc2_pump"), 3, 4],
    [() => text("history_circulation"), 5, 1]
  ].map(([label, bit, group]) => {
    const row = make("div", "state-row"), heading = make("div", "state-name");
    const name = make("span"), status = make("small"), container = make("div", "state-plot");
    heading.append(name, status);
    const svg = svgNode(container, "svg", { "aria-hidden": "true" });
    row.append(heading, container);
    states.append(row);
    bindPointer(svg);
    return { label, bit, group, row, name, status, svg };
  });
  const chartSvg = svgNode(plot, "svg", { "aria-hidden": "true" });
  const timeSvg = svgNode(timeline, "svg", { "aria-hidden": "true" });
  bindPointer(chartSvg);
  bindPointer(timeSvg);
  highlight.addEventListener("change", redraw);
  new MutationObserver(redraw).observe(circulationOff, { childList: true });

  let rows = [], seconds = 0, bounds = null, loading = false, cursor = null, geometry = null;
  let selected = [], lanes = [], guides = [];
  const visible = s => getComputedStyle(s.chart.card).display !== "none";
  const date = timestamp => new Date(timestamp).toLocaleTimeString(language(), { hour: "2-digit", minute: "2-digit", hourCycle: "h23" });
  const state = (row, bit) => row && (row[1] & (1 << (bit + 6))) ? Number(!!(row[2] & (1 << bit))) : null;

  function bindPointer(svg) {
    const inspect = event => {
      if (!geometry || (event.type === "pointermove" && event.pointerType !== "mouse")) return;
      const { left, right, start, end, width } = geometry;
      const rect = svg.getBoundingClientRect();
      if (!rect.width) return;
      const f = ((event.clientX - rect.left) * width / rect.width - left) / (right - left);
      updateCursor(start + Math.max(0, Math.min(1, f)) * (end - start));
    };
    svg.addEventListener("pointerdown", inspect);
    svg.addEventListener("pointermove", inspect);
  }

  plot.addEventListener("keydown", event => {
    if (!geometry) return;
    const { start, end } = geometry;
    const base = cursor ?? end, step = DASHBOARD_SAMPLE_MS * (event.shiftKey ? 15 : 1);
    const target = { ArrowLeft: base - step, ArrowRight: base + step, Home: start, End: end }[event.key];
    if (target === undefined) return;
    event.preventDefault();
    updateCursor(Math.max(start, Math.min(end, target)));
  });

  function axis(values, outside, samples) {
    if (!values.length) return outside ? { min: 0, max: 10, step: 2 } : { min: 0, max: 80, step: 20 };
    const lo = Math.min(...values), hi = Math.max(...values), span = hi - lo;
    // Anchor the right axis to the last valid actual reading, even while inspecting history.
    const latest = outside && samples.findLast(row => row[1] & (1 << outsideBit));
    if (latest) {
      const current = Math.round(latest[3 + 2 * outsideBit] / 10);
      const min = Math.min(current - 5, Math.floor(lo));
      const max = Math.max(current + 5, Math.ceil(hi));
      return { min, max, step: max - min <= 16 ? 2 : max - min <= 40 ? 5 : 10 };
    }
    const step = span <= 10 ? 2 : span <= 40 ? 10 : span <= 120 ? 20 : 50;
    return { min: Math.floor((lo - 0.5) / step) * step, max: Math.ceil((hi + 0.5) / step) * step, step };
  }

  function redraw() {
    const width = Math.floor(plot.clientWidth);
    if (!seconds || width < 80) return;
    const end = Date.now(), start = end - seconds * 1000;
    const samples = rows.filter(row => row[0] >= start && row[0] <= end);
    for (const s of series) {
      s.choice.hidden = !visible(s);
      s.name.textContent = s.readingName.textContent = s.chart.card.querySelector(".dash-header").textContent;
      s.reading.hidden = s.choice.hidden || !s.input.checked;
      s.values.forEach((v, i) => { v.caption.textContent = s.labels[i].textContent + " "; });
    }
    selected = series.filter(s => !s.reading.hidden);
    const outside = selected.some(s => s.bit === outsideBit);
    get("history_outside_axis").hidden = !outside;
    const message = loading ? text("history_loading") : !samples.some(r => r[1]) ? text("chart_wait") :
      !selected.length ? text("history_no_selection") : "";
    if (status.textContent !== message) status.textContent = message;
    status.classList.toggle("is-loading", loading);
    const left = 34, right = width - (outside ? 31 : 8);
    const height = Math.max(300, selected.length * 61 + 28), top = 20, bottom = height - 28;
    const x = ms => left + (ms - start) * (right - left) / (end - start);
    const scales = [false, true].map(isOutside => axis(selected
      .filter(s => (s.bit === outsideBit) === isOutside)
      .flatMap(s => bounds ?
        bounds.slice(2 * s.bit, 2 * s.bit + 2).filter(value => value !== null) :
        samples.filter(r => r[1] & (1 << s.bit)).flatMap(r => r.slice(3 + 2 * s.bit, 5 + 2 * s.bit)))
      .map(value => value / 10), isOutside, samples));
    const y = (bit, value) => {
      const { min, max } = scales[Number(bit === outsideBit)];
      return bottom - (value - min) * (bottom - top) / (max - min);
    };
    geometry = { start, end, left, right, width, x, y, samples };
    // Keep the rolling window intact and align all tracks to local clock time.
    const intervals = seconds === 3600 ? [15, 30, 60] : [30, 60, 120, 180, 360];
    const step = intervals[0] * 60000;
    const offset = new Date(start).getTimezoneOffset() * 60000;
    const first = Math.ceil((start - offset) / step) * step + offset;
    const tickTimes = [];
    for (let t = first; t <= end; t += step) tickTimes.push(t);
    const resetSvg = (svg, h) => {
      svg.replaceChildren();
      svg.setAttribute("viewBox", `0 0 ${width} ${h}`);
    };
    const vertical = (svg, t, from, to, className) =>
      svgNode(svg, "line", { x1: x(t), x2: x(t), y1: from, y2: to, class: className });

    resetSvg(chartSvg, height);
    guides = [];
    scales.forEach(({ min, max, step }, i) => {
      if (i === 1 && !outside) return;
      if (i === 0 && outside && selected.every(s => s.bit === outsideBit)) return;
      for (let value = min; value <= max; value += step) {
        const py = y(i ? outsideBit : 0, value);
        svgNode(chartSvg, "line", { x1: left, x2: right, y1: py, y2: py, class: "grid" });
        svgNode(chartSvg, "text", { x: i ? right + 5 : left - 6, y: py + 4, "text-anchor": i ? "start" : "end" }, value);
      }
    });
    tickTimes.forEach(t => vertical(chartSvg, t, top, bottom, "grid"));
    for (const s of selected) {
      const values = samples.map(r => [r[0], ...(r[1] & (1 << s.bit) ?
        r.slice(3 + s.bit * 2, 5 + s.bit * 2).map(v => v / 10) : [null, null])]);
      s.markers = [s.chart.primary, 1 - s.chart.primary].map((index, i) => {
        const paths = dashboardChartPaths(values, index + 1, s.chart.fields[index].id.endsWith("_set"), x, v => y(s.bit, v));
        const attrs = { class: i ? "curve target" : "curve", stroke: s.color };
        svgNode(chartSvg, "path", { d: paths.line, ...attrs });
        if (!loading && paths.gaps) svgNode(chartSvg, "path", { d: paths.gaps, ...attrs, class: "curve gap" });
        return svgNode(chartSvg, "circle", { r: i ? 2.5 : 3.2, stroke: s.color, "stroke-width": 1.5,
          fill: i ? "var(--ui-surface)" : s.color });
      });
    }
    guides.push(vertical(chartSvg, end, top - 4, bottom + 6, "cursor"));

    lanes = devices.filter(d => {
      d.row.hidden = (d.group !== undefined && !visible(series.find(s => s.bit === d.group))) ||
        (d.bit === 5 && circulationOff.textContent === "true");
      return !d.row.hidden;
    });
    const burnerSpans = [];
    for (const d of lanes) {
      d.name.textContent = d.label();
      resetSvg(d.svg, 40);
      svgNode(d.svg, "line", { x1: left, x2: right, y1: 20, y2: 20, class: "state-unknown" });
      let run = null;
      const flush = () => {
        if (!run) return;
        svgNode(d.svg, "rect", { x: x(run.start), y: 11, width: x(run.end) - x(run.start), height: 18, rx: 2,
          fill: run.on ? d.bit ? "var(--ui-band)" : "var(--ui-burner)" : "var(--ui-rail)" });
        if (!d.bit && run.on) burnerSpans.push(run);
        run = null;
      };
      for (const row of samples) {
        const on = state(row, d.bit);
        if (run && (run.end < row[0] || run.on !== on)) flush();
        if (on === null) continue;
        const until = Math.min(end, row[0] + DASHBOARD_SAMPLE_MS);
        if (run) run.end = until;
        else run = { start: row[0], end: until, on };
      }
      flush();
      tickTimes.forEach(t => vertical(d.svg, t, 0, 40, "grid"));
      guides.push(vertical(d.svg, end, 0, 40, "cursor"));
    }
    bands.replaceChildren();
    bands.toggleAttribute("hidden", !highlight.checked);
    if (highlight.checked) {
      const bounds = states.getBoundingClientRect(), chartBounds = lanes[0].svg.getBoundingClientRect();
      bands.setAttribute("viewBox", `0 0 ${bounds.width} ${bounds.height}`);
      const offset = chartBounds.left - bounds.left;
      for (const span of burnerSpans) svgNode(bands, "rect", { x: offset + x(span.start), y: 0,
        width: x(span.end) - x(span.start), height: bounds.height, fill: "var(--ui-burner)", opacity: 0.22 });
    }
    resetSvg(timeSvg, 27);
    const labelSpacing = Math.max(35, Math.min(50, (right - left) / 2));
    const labelMinutes = intervals.find(m => (right - left) * m * 60 / seconds >= labelSpacing) ?? intervals.at(-1);
    for (const t of tickTimes) {
      const local = new Date(t);
      if ((local.getHours() * 60 + local.getMinutes()) % labelMinutes) continue;
      svgNode(timeSvg, "text", { x: Math.min(x(t), width - 18), y: 17, "text-anchor": "middle" }, date(t));
    }
    updateCursor(cursor ?? samples.at(-1)?.[0] ?? end, cursor === null);
  }

  function updateCursor(value, follow = false) {
    const { x, y, start, end, samples } = geometry;
    const t = Math.max(start, Math.min(end, value));
    cursor = follow ? null : t;
    const row = samples.findLast(r => r[0] <= t && t - r[0] <= DASHBOARD_SAMPLE_MS);
    const stamp = row?.[0] ?? t;
    for (const guide of guides) {
      guide.setAttribute("x1", x(stamp));
      guide.setAttribute("x2", x(stamp));
    }
    for (const s of selected) {
      const valid = row && (row[1] & (1 << s.bit));
      s.values.forEach((item, i) => {
        const index = i ? 1 - s.chart.primary : s.chart.primary;
        const marker = s.markers[i];
        marker.setAttribute("visibility", valid ? "visible" : "hidden");
        const value = valid ? row[3 + 2 * s.bit + index] / 10 : null;
        item.value.textContent = valid ? value.toLocaleString(language()) + " °C" : "—";
        if (valid) {
          marker.setAttribute("cx", x(stamp));
          marker.setAttribute("cy", y(s.bit, value));
        }
      });
    }
    for (const d of lanes) {
      const on = state(row, d.bit);
      d.status.textContent = on === null ? text("history_unknown") : on ? text("on") : text("chart_off");
    }
    get("history_time").textContent = date(stamp);
  }

  return {
    render(data, range, isLoading, temperatureBounds) {
      rows = data;
      seconds = range;
      bounds = temperatureBounds;
      loading = isLoading;
      redraw();
    },
    resetCursor() { cursor = null; }
  };
}
