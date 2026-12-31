// Approximation from the heating-curve discussion. This models design temperature
// only. The Logamatic's three reported points are a separate series.
function modelFlow(design, outside) {
  if (outside === 20) return 20;
  const distance = Math.log((20 - outside) / 30);
  const scale = (Math.max(design, 40) - 60) / 30;
  const exponent = .76183 + .06652 * scale - .06308 * scale * scale;
  return 20 + (design - 20) * Math.exp(exponent * distance - .02371 * distance * distance);
}

function suggestDesign(outside, target) {
  if (outside >= 20 || !Number.isFinite(target) || target < modelFlow(30, outside) || target > modelFlow(90, outside)) return null;
  let best = 30;
  for (let d = 31; d <= 90; d++) {
    if (Math.abs(modelFlow(d, outside) - target) < Math.abs(modelFlow(best, outside) - target)) best = d;
  }
  return best;
}

function heatingChanges(current, draft, hc) {
  const { heatsys, interp, max_temp } = draft;
  // The controller validates the limit against the currently installed system.
  // Lower it before selecting underfloor heating. Raise it only after a new
  // radiator configuration has been reported.
  const ceiling = heatsys === 3 || current.heatsys === 3 ? 60 : 90;
  if (![heatsys, interp, max_temp].every(Number.isInteger) ||
      !(heatsys === 0 || heatsys === 1 || (hc === 2 && heatsys === 3)) ||
      interp < 30 || interp > 90 || max_temp < 20 || max_temp > ceiling) return [];
  return ['max_temp', 'heatsys', 'interp'].filter(key => current[key] !== draft[key]);
}

function initHeatingCircuits() {
  const el = id => document.getElementById(id);
  const lang = () => document.documentElement.lang === 'en' ? 'en' : 'de';
  const text = key => user_translations[key][lang()];
  const temp = n => n == null ? '—' : Number(n.toFixed(1)).toLocaleString(lang()) + ' °C';
  const number = node => {
    const raw = node.textContent.trim().replace(',', '.');
    return raw && Number.isFinite(Number(raw)) ? Number(raw) : null;
  };
  // The KM271 snapshot reports the setback type in the device language.
  // The editable dropdown may already contain an unconfirmed change.
  const reductionLabel = raw => {
    switch (raw.trim().toLowerCase()) {
      case 'abschalt': case 'off': return text('reduct_mode_off');
      case 'reduziert': case 'fixed': return text('reduct_mode_fixed');
      case 'raumhalt': case 'room': return text('reduct_mode_room');
      case 'aussenhalt': case 'außenhalt': case 'outdoors': return text('reduct_mode_outdoors');
    }
  };
  const demo = isGitHubPages();
  const online = () => demo || (ws?.readyState === WebSocket.OPEN && /^(verbunden|connected)$/i.test(el('p09_km271_logmode').textContent.trim()));

  for (const hc of [1, 2]) {
    const page = el('tab' + (hc + 2));
    const find = selector => page.querySelector(selector);
    const key = name => 'p02_hc' + hc + '_' + name;
    const source = name => el('p0' + (hc + 2) + '_hc' + hc + '_' + name);
    const field = name => el('draft_hc' + hc + '_' + name);
    const value = name => number(el(key(name)));
    const state = name => {
      const raw = source(name).textContent.trim();
      return /^(ein|an|on)$/i.test(raw) ? true : /^(aus|off)$/i.test(raw) ? false : null;
    };
    const metric = (name, val) => {
      const node = find('[data-hc="' + name + '"]');
      if (node.textContent !== (val || '—')) node.textContent = val || '—';
    };
    const slider = (name, n) => {
      field(name).value = n;
      el(key(name + '_txt')).textContent = field(name).value;
    };
    const editor = find('.hc-editor'), feedback = find('.hc-feedback');
    const season = find('.hc-season'), threshold = field('summer_th');
    const keys = ['heatsys', 'interp', 'max_temp'];
    const settings = () => Object.fromEntries(keys.map(name => [name, value(name)]));
    const draft = () => Object.fromEntries(keys.map(name => [name, Number(field(name).value)]));
    const ready = current => keys.every(k => Number.isInteger(current[k])) &&
      (hc === 1 || value('max_limit') === (current.heatsys === 3 ? 60 : 90)) &&
      current.interp >= 30 && current.interp <= 90 && current.max_temp >= 20 && current.max_temp <= 90 &&
      [...field('heatsys').options].some(opt => Number(opt.value) === current.heatsys);
    let original = null, lastSeason, selected = 0, position = null;

    // EspWebUI automatically sends every range change and number blur. Keep the
    // comparison and the season selector local until their own Apply action.
    page.addEventListener('change', event => {
      if (event.target.matches('input[data-ui-local]')) event.stopPropagation();
    }, true);
    editor.addEventListener('blur', event => {
      if (event.target.type === 'number') event.stopPropagation();
    }, true);

    function send(changes) {
      if (!online()) return;
      if (demo) {
        if (hc === 2 && key('heatsys') in changes) changes[key('max_limit')] = changes[key('heatsys')] === '3' ? '60' : '90';
        updateJSON(changes);
      } else {
        for (const [id, n] of Object.entries(changes)) sendData(id, String(n));
      }
    }

    function syncEditor() {
      const current = settings();
      const valid = ready(current);
      const system = field('heatsys');
      metric('system', [...system.options].find(opt => Number(opt.value) === current.heatsys)?.textContent);
      metric('design', temp(current.interp));
      metric('limit', temp(current.max_temp));
      find('.hc-edit').disabled = !valid || !online();
      if (original && (!valid || !online() || keys.some(k => original[k] !== current[k]))) {
        original = null;
        feedback.textContent = text('hc_stale');
      }
      find('.hc-view').hidden = !!original;
      editor.hidden = !original;
      if (original) {
        const limit = current.heatsys === 3 || system.value === '3' ? 60 : 90;
        feedback.textContent = current.max_temp > limit ? text('hc_lower_limit') : '';
        field('max_temp').max = limit;
        if (hc === 2) find('.hc-ceiling').textContent = limit;
        slider('max_temp', field('max_temp').value);
        find('.hc-apply').disabled = !heatingChanges(current, draft(), hc).length;
      }
      find('.hc-draft').hidden = !original || (draft().interp === current.interp && draft().max_temp === current.max_temp);
      drawPreview();
    }

    find('.hc-edit').onclick = () => {
      const current = settings();
      if (!online() || !ready(current)) return;
      original = current;
      feedback.textContent = find('.hc-editor small').textContent = '';
      field('heatsys').value = current.heatsys;
      field('max_temp').max = 90;
      slider('interp', current.interp);
      slider('max_temp', current.max_temp);
      find('.hc-editor input[type=number]').value = '';
      syncEditor();
      field('heatsys').focus({ preventScroll: true });
    };
    editor.addEventListener('input', () => {
      find('.hc-editor small').textContent = '';
      syncEditor();
    });
    find('.hc-suggest').onclick = () => {
      const target = find('.hc-editor input[type=number]');
      const suggestion = target.validity.valid ? suggestDesign(selected, target.valueAsNumber) : null;
      find('.hc-editor small').textContent = suggestion === null ? text('hc_unreachable') : text('control_design_temp') + ' ' + temp(suggestion);
      if (suggestion !== null) slider('interp', suggestion);
      syncEditor();
    };
    find('.hc-cancel').onclick = () => {
      original = null;
      feedback.textContent = '';
      syncEditor();
      find('.hc-edit').focus({ preventScroll: true });
    };
    find('.hc-apply').onclick = () => {
      syncEditor();
      if (!original) return;
      const next = draft(), changed = heatingChanges(original, next, hc);
      if (!changed.length) return;
      send(Object.fromEntries(changed.map(k => [key(k), String(next[k])])));
      original = null;
      feedback.textContent = demo ? '' : text('hc_sent');
      syncEditor();
      find('.hc-edit').focus({ preventScroll: true });
    };

    function syncSeason() {
      const current = value('summer_th');
      const valid = Number.isInteger(current) && current >= 9 && current <= 31;
      if (current !== lastSeason || !online()) {
        season.value = current === 9 || current === 31 ? current : 'auto';
        slider('summer_th', season.value === 'auto' && valid ? current : 17);
        lastSeason = current;
        find('.hc-season-feedback').textContent = '';
      }
      season.disabled = threshold.disabled = !valid || !online();
      find('.hc-threshold').hidden = !valid || season.value !== 'auto';
      if (!valid) season.selectedIndex = -1;
      find('.hc-season-apply').disabled = season.disabled || current === Number(season.value === 'auto' ? threshold.value : season.value);
    }
    season.addEventListener('change', syncSeason);
    threshold.addEventListener('input', syncSeason);
    find('.hc-season-apply').onclick = () => {
      if (!online() || lastSeason !== value('summer_th')) return syncSeason();
      send({ [key('summer_th')]: season.value === 'auto' ? threshold.value : season.value });
      find('.hc-season-feedback').textContent = demo ? '' : text('hc_sent');
      find('.hc-season-apply').disabled = true;
    };

    const [preview, actual] = page.querySelectorAll('.hc-plot');
    const outside = () => number(el('p07_out_temp_damped'));
    const points = () => [-10, 0, 10].map(x => [x, number(source('heat_curve_' + x + 'C'))]);
    const fault = name => /^(fehler|error)$/i.test(source('ov2_' + name).textContent.trim());
    const flow = () => [number(source('flow_set')), fault('fail_flow_sens') ? null : number(source('flow_act'))];
    const stops = () => [...new Set([-10, 0, 10, outside()])].filter(x => x !== null).sort((a,b) => a-b);

    function drawPreview() {
      if (!preview.clientWidth) return;
      const current = settings();
      const lines = [], markers = [];
      let baseline = '—', proposed = '';
      if (ready(current)) {
        const add = (cfg, color, dash) => {
          const y = modelFlow(cfg.interp, selected);
          const curve = Array.from({ length: 71 }, (_, i) => [i/2-15, modelFlow(cfg.interp, i/2-15)]);
          lines.push([curve, color, dash]);
          lines.push([[[-15, cfg.max_temp], [20, cfg.max_temp]], color, '2 5']);
          markers.push([selected, y, dash ? color : 'accent']);
          return temp(y) + (y > cfg.max_temp ? ' > ' + text('hc_limit') : '');
        };
        const compare = !find('.hc-draft').hidden;
        baseline = add(current, 'target', compare ? '5 4' : '');
        if (compare) proposed = add(draft(), 'accent', '');
      }
      find('.hc-probe').textContent = temp(selected);
      find('.hc-result').textContent = baseline;
      find('.hc-change').hidden = !proposed;
      find('.hc-change strong').textContent = proposed;
      const reading = text('hc_model') + ' ' + baseline + (proposed ? ' · ' + text('hc_draft') + ' ' + proposed : '');
      plot(preview, -15, 20, selected, lines, markers, reading);
    }

    const operating = find('.hc-operating');
    function showCurveStatus(active, summer, connected) {
      const phase = operating.querySelector('.hc-phase');
      const context = operating.querySelector('.hc-context');
      const note = el('hc' + hc + '_points');
      const day = active === 'day', night = active === 'night';
      phase.hidden = !connected || !active;
      const icon = phase.querySelector('i');
      icon.hidden = !day && !night;
      icon.className = day ? 'i_day' : night ? 'i_night' : '';
      metric('curvePhase', day ? text('hc_day_mode') : night ? text('hc_night_mode') :
        active === 'holiday' ? text('hc_holiday_mode') : null);

      const parts = [];
      if (summer !== null) parts.push(summer ? text('hc_summer_mode') : text('hc_winter_mode'));
      const room = number(source('room_set')), pump = number(source('pump'));
      // The room target may be zero when outdoor hold has stopped heating.
      const reduction = night && summer === false && reductionLabel(source('red_mode').textContent);
      if (reduction) parts.push(reduction);
      else if (active && !summer && room > 0) {
        parts.push(text('hc_room_target') + ' ' + temp(room));
      }
      if (pump !== null && pump >= 0 && pump <= 100) parts.push(text('hc_pump_output') + ' ' + pump + ' %');
      context.hidden = !connected || !parts.length;
      const status = parts.join(' · ');
      if (context.textContent !== status) context.textContent = status;

      const hint = summer ? text('hc_summer_note') : active === 'holiday' ? text('hc_holiday_note') :
        night ? text('hc_night_note') : text('hc_point_note');
      const description = connected ? hint + ' ' + text('hc_marker_note') : text('hc_offline');
      if (note.textContent !== description) note.textContent = description;
    }

    function drawActual() {
      if (!actual.clientWidth) return;
      const x = outside(), values = flow(), data = points();
      const lines = [], markers = [];
      // Follow the current outside temperature until a reference point is chosen.
      const cursor = position ?? x ?? 0;
      const reading = [];
      function readout(selector, visible, n, label) {
        const field = operating.querySelector(selector);
        field.parentElement.hidden = !visible;
        if (!visible) return;
        field.textContent = temp(n);
        if (label) reading.push(label + ' ' + temp(n));
      }
      readout('.hc-probe', true, cursor);
      const point = data.find(([a]) => a === cursor);
      readout('.hc-point', !!point, point?.[1], text('hc_point'));
      readout('.hc-target', cursor === x, values[0], text('hc_flow_target'));
      readout('.hc-measured', cursor === x, values[1], text('hc_flow_actual'));
      data.forEach(([a,b], i) => {
        if (b === null) return;
        markers.push([a,b,'target']);
        if (!i || data[i-1][1] === null) return;
        const previous = data[i-1];
        lines.push([[previous,[a,b]], 'target', '6 4']);
        const edge = i === 1 ? previous : [a,b], sign = i === 1 ? -1 : 1;
        lines.push([[edge,[edge[0]+5*sign, edge[1]+sign*(b-previous[1])/2]], 'muted', '2 5']);
      });
      if (x !== null) {
        values.forEach((v,i) => { if (v !== null) markers.push([x,v,i ? 'accent' : 'text']); });
      }
      plot(actual, Math.min(-15,x), Math.max(15,x), cursor, lines, markers, reading.join(' · '));
    }

    function plot(node, low, high, cursor, lines, markers, reading) {
      const w = node.clientWidth;
      if (!w) return;
      const h = node.clientHeight - 26, left = 32, right = w - 18;
      const peak = Math.max(100, ...markers.map(m => m[1]), ...lines.flatMap(([p]) => p.map(point => point[1])));
      const ceiling = Math.ceil(peak / 20) * 20;
      const X = v => left + (v-low)/(high-low)*(right-left);
      const Y = v => h - Math.max(0,v)/ceiling*(h-12);
      let svg = '';
      const line = (p,c,d='') => {
        svg += '<polyline fill="none" stroke="var(--ui-'+c+')" stroke-width="'+(c==='border'?1:2)+'" stroke-dasharray="'+(d||'none')+'" points="'+p.map(([a,b]) => X(a)+','+Y(b)).join(' ')+'"/>';
      };
      for (let y=0; y<=ceiling; y+=20) {
        line([[low,y],[high,y]],'border');
        svg += '<text x="24" y="'+(Y(y)+4)+'" text-anchor="end">'+y+'</text>';
      }
      for (let x=Math.ceil(low/5)*5; x<=high; x+=5) {
        if (x%10 && (right-left)*5/(high-low)<29) continue;
        svg += '<text x="'+X(x)+'" y="'+(h+20)+'" text-anchor="middle">'+x+'</text>';
      }
      lines.forEach(args => line(...args));
      line([[cursor,0],[cursor,ceiling]],'muted','1 4');
      for (const [x,y,c] of markers) {
        svg += '<circle cx="'+X(x)+'" cy="'+Y(y)+'" r="'+(c==='text'?6:4)+'" fill="var(--ui-'+c+')" stroke="var(--ui-surface)"/>';
      }
      node.innerHTML = '<svg width="100%" height="100%" aria-hidden="true">'+svg+'</svg>';
      const label = text('outside_temp') + ' ' + temp(cursor) + ' · ' + (reading || '—');
      node.setAttribute('aria-valuetext', label);
      node.setAttribute('aria-valuenow', cursor);
      node.setAttribute('aria-valuemin', node === preview ? low : stops()[0]);
      node.setAttribute('aria-valuemax', node === preview ? high : stops().at(-1));
      node.dataset.low = low;
      node.dataset.high = high;
    }

    for (const node of [preview, actual]) {
      const model = node === preview;
      const draw = model ? drawPreview : drawActual;
      const select = x => {
        if (model) {
          selected = Math.min(20, Math.max(-15, Math.round(x*2)/2));
          find('.hc-editor small').textContent = '';
        }
        else {
          const nearest = stops().reduce((a,b) => Math.abs(x-b)<Math.abs(x-a)?b:a);
          position = nearest === outside() ? null : nearest;
        }
        draw();
      };
      const inspect = e => {
        const ratio = (e.clientX-node.getBoundingClientRect().left-32)/(node.clientWidth-50);
        select(Number(node.dataset.low)+ratio*(node.dataset.high-node.dataset.low));
      };
      node.onpointerdown = e => { node.setPointerCapture(e.pointerId); inspect(e); };
      node.onpointermove = e => { if (e.buttons || e.pointerType === 'mouse') inspect(e); };
      node.onkeydown = e => {
        const delta = {ArrowLeft:-1, ArrowDown:-1, ArrowRight:1, ArrowUp:1}[e.key];
        if (!delta && e.key !== 'Home' && e.key !== 'End') return;
        e.preventDefault();
        const list = stops();
        if (!delta) select(Number(node.getAttribute(e.key === 'Home' ? 'aria-valuemin' : 'aria-valuemax')));
        else if (model) select(selected + delta/2);
        else {
          const cursor = Number(node.getAttribute('aria-valuenow'));
          select(list[list.indexOf(cursor) + delta] ?? cursor);
        }
      };
      new ResizeObserver(draw).observe(node);
    }

    // A status snapshot can repeat unchanged inputs. Don't touch the editor,
    // season controls or charts when only unrelated telemetry was received.
    let previousConfig, previousFlow;
    function refresh() {
      const connected = online();
      find('.hc-offline').hidden = connected;
      const day = state('ov2_day'), holiday = state('ov1_holiday'), summer = state('ov2_summer');
      const active = holiday ? 'holiday' : day == null || holiday == null ? null : day ? 'day' : 'night';
      for (const k of ['day','night','holiday']) {
        el(key(k+'_temp')).closest('.control-card').classList.toggle('hc-active', k === active);
      }
      const mode = source('op_mode').textContent;
      metric('mode', /^auto/i.test(mode) ? text('hc_auto') : mode);
      metric('phase', active === 'holiday' ? text('ov1_holiday') : day === null ? null : day ? text('day') : text('night'));
      showCurveStatus(active, summer, connected);
      metric('season', summer === null ? null : summer ? text('summer') : text('winter'));
      metric('outside', temp(number(el('p07_out_temp'))));
      metric('damped', temp(outside()));
      metric('roomSet', temp(number(source('room_set'))));
      const remote = state('remotecontrol');
      const remoteText = remote === null ? '—' : remote ? text('hc_on') : text('off');
      metric('remote', remoteText);
      if (demo) {
        const system = [...field('heatsys').options].find(o => Number(o.value) === value('heatsys'));
        source('heatsys').textContent = system?.textContent || '—';
        source('max_temp').textContent = temp(value('max_temp'));
        if (source('remotecontrol').textContent !== remoteText) source('remotecontrol').textContent = remoteText;
      }
      const room = remote && !fault('no_con_remote') && !fault('remote_err') ? number(source('room_temp')) : null;
      metric('room', temp(room));
      for (const [name,missing] of [['room_temp',room===null],['flow_act',flow()[1]===null]]) {
        source(name).parentElement.classList.toggle('hc-missing', missing);
      }
      const config = [connected, lang(), ...keys.map(value), hc === 2 ? value('max_limit') : null, value('summer_th')].join('|');
      if (config !== previousConfig) {
        previousConfig = config;
        syncSeason();
        syncEditor();
      }
      const series = [lang(), outside(), ...flow(), ...points().map(p => p[1])].join('|');
      if (series !== previousFlow) {
        previousFlow = series;
        drawActual();
      }
    }
    const observer = new MutationObserver(refresh);
    const watch = node => observer.observe(node, {childList:true, characterData:true, subtree:true});
    if (hc === 2) watch(el(key('max_limit')));
    for (const k of [...keys,'summer_th']) watch(el(key(k)));
    for (const k of ['op_mode','ov2_day','ov1_holiday','ov2_summer','remotecontrol','room_set','room_temp','ov2_no_con_remote',
      'ov2_remote_err','ov2_fail_flow_sens','pump','red_mode','flow_set','flow_act','heat_curve_-10C','heat_curve_0C','heat_curve_10C']) watch(source(k));
    for (const id of ['p07_out_temp','p07_out_temp_damped','p09_km271_logmode']) watch(el(id));
    // Localisation also runs on initial configuration and language messages.
    watch(find('[data-i18n=hc_model]'));
    window.addEventListener('webui:disconnected', refresh);
    refresh();
  }
}
