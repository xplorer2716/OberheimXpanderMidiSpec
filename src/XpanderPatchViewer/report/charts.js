// THE CHARTS: ECharts for the whole memory, small SVG drawings for one patch.

const charts = [];	// those of the view on the screen

function makeChart(container, option) {
  const chart = echarts.init(container, null, {renderer: "svg"});
  chart.setOption({
    animation: false,
    textStyle: {fontFamily: "system-ui, -apple-system, 'Segoe UI', sans-serif", color: colour("ink-2")},
    ...option,
  });
  charts.push(chart);
  return chart;
}
function clearCharts() {
  charts.splice(0).forEach(chart => chart.dispose());
}
addEventListener("resize", () => charts.forEach(chart => chart.resize()));

const axisStyle = () => ({
  axisLine: {lineStyle: {color: colour("axis")}},
  axisTick: {show: false},
  axisLabel: {color: colour("ink-2"), fontSize: 11},
  splitLine: {lineStyle: {color: colour("grid")}},
  nameTextStyle: {color: colour("ink-2"), fontSize: 11},
});
// ECharts reads a text as HTML: escape the names, which come from the file
const escaped = text => echarts.format.encodeHTML(String(text));
const tooltipStyle = () => ({
  backgroundColor: colour("surface"), borderColor: colour("axis"), borderWidth: 1, padding: [6, 10],
  textStyle: {color: colour("ink"), fontSize: 12}, confine: true,
});

// Every routing of the memory: how many patches send a source to a destination
function countRoutings() {
  const routings = new Map();
  for (const single of SINGLES.values()) {
    for (const modulation of single.modulations) {
      const key = modulation.source + ">" + modulation.destination;
      if (!routings.has(key)) routings.set(key, {source: modulation.source, destination: modulation.destination, singles: new Set()});
      routings.get(key).singles.add(single);
    }
  }
  return [...routings.values()].sort((a, b) => b.singles.size - a.singles.size);
}

function routingChart(container, routings, onChoice) {
  const highest = Math.max(2, ...routings.map(routing => routing.singles.size));
  const destinations = DATA.modulationDestinations;
  const sources = DATA.modulationSources;
  const chart = makeChart(container, {
    grid: {left: 52, right: 12, top: 8, bottom: 112},
    xAxis: {...axisStyle(), type: "category", data: destinations, splitLine: {show: true, lineStyle: {color: colour("grid")}},
      axisLabel: {color: colour("ink-2"), fontSize: 10, rotate: 90, interval: 0}},
    yAxis: {...axisStyle(), type: "category", data: sources, inverse: true, splitLine: {show: true, lineStyle: {color: colour("grid")}},
      axisLabel: {color: colour("ink-2"), fontSize: 10, interval: 0}},
    visualMap: {min: 1, max: highest, calculable: false, orient: "horizontal",
      left: 52, bottom: 0, itemWidth: 10, itemHeight: 120, text: [highest + " patches", "1"], textStyle: {color: colour("ink-2"), fontSize: 11},
      formatter: value => String(Math.round(value)),
      inRange: {color: [colour("seq-low"), colour("seq-mid"), colour("seq-high")]}},
    tooltip: {...tooltipStyle(), formatter: point => {
      const routing = routings[point.dataIndex];
      return `<b>${plural(routing.singles.size, "patch").replace("patchs", "patches")}</b><br>${routing.source} \u2192 ${routing.destination}`;
    }},
    series: [{type: "heatmap", cursor: "pointer",
      itemStyle: {borderColor: colour("surface"), borderWidth: 1.5, borderRadius: 3},
      emphasis: {itemStyle: {borderColor: colour("ink"), borderWidth: 1.5}},
      data: routings.map(routing => [destinations.indexOf(routing.destination), sources.indexOf(routing.source), routing.singles.size])}],
  });
  chart.on("click", event => onChoice(routings[event.dataIndex]));
}

function filterModeChart(container) {
  const counts = DATA.filterModes.map(mode => ({mode, count: byProgram(SINGLES).filter(single => single.vcf.mode === mode).length}))
    .filter(item => item.count > 0).sort((a, b) => a.count - b.count);
  container.style.height = 30 + 27 * counts.length + "px";
  makeChart(container, {
    grid: {left: 116, right: 36, top: 4, bottom: 22},
    xAxis: {...axisStyle(), type: "value", minInterval: 1, axisLine: {show: false}},
    yAxis: {...axisStyle(), type: "category", data: counts.map(item => item.mode), axisLabel: {color: colour("ink"), fontSize: 11}},
    tooltip: {...tooltipStyle(), formatter: point => `<b>${point.value}</b> ${escaped(point.name)}`},
    series: [{type: "bar", barWidth: 14, data: counts.map(item => item.count),
      itemStyle: {color: colour("series-1"), borderRadius: [0, 4, 4, 0]},
      label: {show: true, position: "right", color: colour("ink"), fontSize: 11}}],
  });
}

function filterScatter(container) {
  const singles = byProgram(SINGLES);
  const chart = makeChart(container, {
    grid: {left: 46, right: 20, top: 14, bottom: 40},
    xAxis: {...axisStyle(), type: "value", name: "Frequency", nameLocation: "middle", nameGap: 26, min: 0, max: 128, interval: 32},
    yAxis: {...axisStyle(), type: "value", name: "Resonance", nameLocation: "middle", nameGap: 30, min: 0, max: 64, interval: 16, axisLine: {show: false}},
    tooltip: {...tooltipStyle(), formatter: point => {
      const single = point.data.single;
      return `<b>${twoDigits(single.program)} ${escaped(single.name)}</b><br>frequency ${single.vcf.frequency}, resonance ${single.vcf.resonance}<br>${escaped(single.vcf.mode)}`;
    }},
    series: [{type: "scatter", symbolSize: 10, cursor: "pointer", clip: false,
      itemStyle: {color: colour("series-1"), opacity: 0.75, borderColor: colour("surface"), borderWidth: 1.5},
      emphasis: {itemStyle: {opacity: 1, borderColor: colour("ink")}},
      data: singles.map(single => ({value: [single.vcf.frequency, single.vcf.resonance], single}))}],
  });
  chart.on("click", event => { location.hash = singleLink(event.data.single.program); });
}

// ONE ENVELOPE. The widths are the settings, not seconds. A note is held during
// HOLD; in DADR mode there is no hold.
const HOLD = 32;
const holdOf = envelope => envelope.modes.includes("DADR") ? 0 : HOLD;
// The longest of several envelopes: drawn together, they have the same scale
const longest = envelopes => Math.max(HOLD, ...envelopes.map(envelope =>
  envelope.delay + envelope.attack + envelope.decay + holdOf(envelope) + envelope.release));
function envelopePoints(envelope, span, width, height) {
  const top = envelope.amplitude / 63;
  const steps = [[0, 0], [envelope.delay, 0], [envelope.attack, top], [envelope.decay, top * envelope.sustain / 63],
    [holdOf(envelope), top * envelope.sustain / 63], [envelope.release, 0]];
  let time = 0;
  return steps.map(([duration, level]) => {
    time += duration;
    return [time * width / span, height * (1 - level)];
  });
}
const pathOf = points => points.map(([x, y], i) => (i ? "L" : "M") + x.toFixed(1) + " " + y.toFixed(1)).join(" ");

function envelopeDrawing(envelope, span) {
  const [width, height] = [220, 72];
  const points = envelopePoints(envelope, span, width - 8, height);
  const line = pathOf(points);
  return s("svg", {viewBox: `-4 -4 ${width} ${height + 8}`, width: "100%", "aria-hidden": true},
    s("line", {x1: 0, x2: width - 8, y1: height, y2: height, stroke: "var(--axis)"}),
    s("path", {d: line + " Z", fill: "var(--series-1)", "fill-opacity": 0.1}),
    s("path", {d: line, fill: "none", stroke: "var(--series-1)", "stroke-width": 2, "stroke-linejoin": "round", "stroke-linecap": "round"}));
}

const WAVE_SHAPES = {
  "TRIANGLE": [[0, 0], [0.25, 1], [0.75, -1], [1, 0]],
  "UP SAW": [[0, -1], [1, 1], [1, -1]],
  "DOWN SAW": [[0, 1], [1, -1], [1, 1]],
  "SQUARE": [[0, 1], [0.5, 1], [0.5, -1], [1, -1], [1, 1]],
  "RANDOM": [[0, 0.3], [0.33, 0.3], [0.33, -0.7], [0.66, -0.7], [0.66, 0.9], [1, 0.9], [1, 0.3]],
  "SAMPLE": [[0, -0.8], [0.25, -0.8], [0.25, -0.2], [0.5, -0.2], [0.5, 0.4], [0.75, 0.4], [0.75, 0.9], [1, 0.9], [1, -0.8]],
  "NOISE": [[0, 0.1], [0.1, 0.8], [0.2, -0.6], [0.3, 0.4], [0.4, -0.9], [0.5, 0.9], [0.6, -0.2], [0.7, 0.6], [0.8, -0.8], [0.9, 0.3], [1, 0.1]],
};
function waveDrawing(lfo) {
  const shape = WAVE_SHAPES[lfo.wave];
  if (!shape) return null;
  const points = [0, 1].flatMap(cycle => shape.map(([x, y]) => [(cycle + x) * 78, 20 - y * 18 * lfo.amplitude / 63]));
  return s("svg", {viewBox: "-2 0 160 40", width: "100%", "aria-hidden": true},
    s("line", {x1: 0, x2: 156, y1: 20, y2: 20, stroke: "var(--grid)"}),
    s("path", {d: pathOf(points), fill: "none", stroke: "var(--series-1)", "stroke-width": 2, "stroke-linejoin": "round"}));
}

function trackDrawing(track) {
  const points = track.points.map((point, i) => [i * 50, 64 * (1 - point / 63)]);
  return s("svg", {viewBox: "-8 -8 216 80", width: "100%", "aria-hidden": true},
    s("line", {x1: 0, x2: 200, y1: 64, y2: 64, stroke: "var(--axis)"}),
    s("path", {d: pathOf(points), fill: "none", stroke: "var(--series-1)", "stroke-width": 2}),
    points.map(([x, y]) => s("circle", {cx: x, cy: y, r: 4.5, fill: "var(--series-1)", stroke: "var(--surface)", "stroke-width": 2})));
}

// THE KEYBOARD of a multi patch: one bar for each part that plays notes
function keyboardDrawing(multi) {
  const parts = multi.parts.filter(part => part.channel !== -1);
  if (!parts.length) return null;
  const [left, key, row] = [150, 7, 30];
  const width = left + 128 * key + 12;
  const top = parts.length * row + 8;
  const isBlack = note => NOTE_NAMES[note % 12].includes("#");
  const notes = [...Array(128).keys()];
  return s("svg", {viewBox: `0 0 ${width} ${top + 58}`, width: "100%", role: "img", "aria-label": "Notes played by each part"},
    notes.filter(note => note % 12 === 0).map(note => s("line", {
      x1: left + note * key, x2: left + note * key, y1: 0, y2: top, stroke: "var(--grid)"})),
    parts.map((part, i) => {
      const range = noteRange(part.low, part.high);
      const length = (part.high - part.low + 1) * key;
      const text = range;
      const fits = textWidth(text, "12px") + 20 < length;
      const y = i * row + 5;
      return s("g", {tip: `${sourceName(part.source)}: ${range}\nVoices ${part.voices.join(" ")}\n${part.channel ? "MIDI channel " + part.channel : "Any MIDI channel"}`},
        s("text", {x: 0, y: y + 15, "font-size": 12}, sourceName(part.source),
          s("tspan", {class: "soft", fill: "var(--ink-2)", dx: 8}, part.channel ? "ch " + part.channel : "any ch")),
        s("rect", {x: left + part.low * key, y, width: length, height: 20, rx: 4, fill: "var(--series-1)", "fill-opacity": 0.22}),
        s("rect", {x: left + part.low * key, y, width: 4, height: 20, rx: 2, fill: "var(--series-1)"}),
        s("text", {x: fits ? left + part.low * key + 12 : left + part.low * key + length + 6, y: y + 15, "font-size": 12}, text));
    }),
    notes.map(note => s("rect", {x: left + note * key, y: top, width: key - 1, height: isBlack(note) ? 24 : 36, rx: 1,
      fill: isBlack(note) ? "var(--key-black)" : "var(--key-white)", tip: `${noteName(note)}, note ${note}`})),
    notes.filter(note => note % 12 === 0).map(note => s("text", {
      x: left + note * key, y: top + 52, "font-size": 11, class: "soft"}, noteName(note))));
}

// THE ATLAS: two envelopes of every single patch, on one sheet
function atlasDrawing(first, second) {
  const singles = byProgram(SINGLES);
  const [cellWidth, cellHeight] = [140, 86];
  const rows = Math.ceil(singles.length / 10);
  const span = longest(singles.flatMap(single => [single.envelopes[first], single.envelopes[second]]));
  return s("svg", {class: "atlas", viewBox: `0 0 ${cellWidth * 10} ${cellHeight * rows}`, role: "group", "aria-label": "Envelopes of the single patches"},
    singles.map((single, i) => {
      const draw = (number, name) => s("path", {d: pathOf(envelopePoints(single.envelopes[number], span, cellWidth - 20, 40)),
        transform: "translate(10 32)", fill: "none", stroke: `var(--${name})`, "stroke-width": 2, "stroke-linejoin": "round"});
      const stages = number => {
        const envelope = single.envelopes[number];
        return `ENV${number + 1}  D ${envelope.delay}  A ${envelope.attack}  D ${envelope.decay}  S ${envelope.sustain}  R ${envelope.release}`;
      };
      return s("a", {href: singleLink(single.program), transform: `translate(${i % 10 * cellWidth} ${Math.floor(i / 10) * cellHeight})`,
        "aria-label": single.name, tip: `${twoDigits(single.program)} ${single.name}\n${stages(first)}\n${stages(second)}`},
      s("rect", {x: 2, y: 2, width: cellWidth - 4, height: cellHeight - 4, rx: 5}),
      s("text", {x: 10, y: 21, "font-size": 12, "xml:space": "preserve"}, s("tspan", {fill: "var(--ink-2)"}, twoDigits(single.program)), " " + single.name),
      s("line", {x1: 10, x2: cellWidth - 10, y1: 72, y2: 72, stroke: "var(--grid)"}),
      draw(first, "series-1"), draw(second, "series-2"));
    }));
}
