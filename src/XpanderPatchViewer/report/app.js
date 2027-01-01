// THE VIEWS, and the way from one to another. The address says what is shown:
// #/overview, #/map, #/atlas, #/single/47, #/multi/26

const main = document.getElementById("main");
let stopView = () => {};	// what the view on the screen must stop before the next one
let listKind = SINGLES.size ? "single" : "multi";
let atlasPair = [0, 1];

// PIECES

const card = (size, title, note, ...content) => h("section", {class: "card " + size},
  h("header", {}, h("h2", {}, title), note && (typeof note === "string" ? h("span", {class: "muted"}, note) : note)), ...content);

const legend = items => h("div", {class: "legend"},
  items.map(item => h("span", {}, h("i", {class: item.dot && "dot", style: `background: var(--${item.colour})`}), item.name)));

const notice = text => h("div", {class: "notice"},
  s("svg", {viewBox: "0 0 16 16", width: 16, height: 16, role: "img", "aria-label": "Warning"},
    s("path", {d: "M8 1 L15.5 14.5 H0.5 Z", fill: "var(--warning)"}),
    s("path", {d: "M8 6 V10 M8 12 V12.6", stroke: "#0b0b0b", "stroke-width": 1.6, "stroke-linecap": "round"})),
  h("span", {}, text));

const chip = (kind, patch) => h("a", {class: "chip", href: (kind === "single" ? singleLink : multiLink)(patch.program)},
  h("span", {class: "number"}, twoDigits(patch.program)), patch.name);

const meter = (value, highest) => h("span", {class: "meter"},
  h("b", {style: `left: 0; width: ${Math.max(0, Math.min(100, 100 * value / highest))}%`}));
const signedMeter = (value, highest) => {
  const width = Math.min(50, 50 * Math.abs(value) / highest);
  return h("span", {class: "meter signed"},
    h("b", {class: value < 0 && "negative", style: `left: ${value < 0 ? 50 - width : 50}%; width: ${width}%`}));
};
const param = (name, value, highest) => [h("span", {class: "muted"}, name), meter(value, highest), h("span", {class: "value"}, value)];
const signedParam = (name, value, highest) =>
  [h("span", {class: "muted"}, name), signedMeter(value, highest), h("span", {class: "value"}, signed(value))];

const table = (heads, rows) => h("div", {class: "scroll"}, h("table", {},
  h("thead", {}, h("tr", {}, heads.map(head => h("th", {class: head.right && "right"}, head.name)))),
  h("tbody", {}, rows.map(row => h("tr", {}, row.map((cell, i) => h("td", {class: heads[i].right && "right"}, cell)))))));

const tableView = (heads, rows) => h("details", {}, h("summary", {}, "Show as a table"), table(heads, rows));

const diagram = (getGraph, label) => {
  const container = h("div", {class: "diagram"});
  const {nodes, edges} = getGraph;
  requestAnimationFrame(() => drawGraph(container, nodes, edges, label));
  return container;
};

// Previous and next patch of the same kind
function steps(kind, program) {
  const patches = byProgram(kind === "single" ? SINGLES : MULTIS);
  const place = patches.findIndex(patch => patch.program === program);
  const link = (patch, text, name) => patch
    && h("a", {class: "button", href: (kind === "single" ? singleLink : multiLink)(patch.program), "aria-label": name, tip: `${name}: ${patch.name}`}, text);
  return h("div", {class: "step"}, link(patches[place - 1], "\u2190", "Previous"), link(patches[place + 1], "\u2192", "Next"));
}

// VIEWS

function overview() {
  const singles = byProgram(SINGLES);
  const multis = byProgram(MULTIS);
  const modulations = singles.flatMap(single => single.modulations);
  const synths = [...new Set(multis.map(multi => multi.synth))];
  const unused = singles.filter(single => !usersOf.has(single.program));
  const tile = (name, value, note) => h("div", {class: "card tile"}, h("div", {class: "muted"}, name),
    h("div", {class: "value"}, value), h("div", {class: "muted small"}, note));

  const notices = [];
  if (synths.includes("Matrix-12")) {
    notices.push("The layout of the Matrix-12 multi patches fits one file of unknown origin, but was never checked on an instrument: some of their settings may be wrong.");
  }
  const invalid = multis.filter(multi => !isValid(multi));
  if (invalid.length) {
    notices.push(`${plural(invalid.length, "multi patch").replace("patchs", "patches")} with values that no setting gives, probably never programmed: ${invalid.length > 20 ? "pale below" : invalid.map(multi => twoDigits(multi.program)).join(" ")}`);
  }
  const strange = singles.filter(single => single.problems.length);
  if (strange.length) {
    notices.push(`Single patches with codes that mean nothing: ${strange.map(single => `${twoDigits(single.program)} ${single.name.trim()}`).join(", ")}`);
  }
  if (DATA.missingEndCount) notices.push(`${DATA.missingEndCount} decoded although their last byte is missing.`);
  DATA.truncated.forEach(text => notices.push("Truncated: " + text));
  DATA.undecoded.forEach(text => notices.push("Not decoded, wrong size: " + text));

  const highestUse = Math.max(1, ...[...usersOf.values()].map(users => users.length));
  const memory = (kind, patches) => h("div", {class: "memory"}, patches.map(patch => {
    const users = usersOf.get(patch.program) || [];
    return h("a", {href: (kind === "single" ? singleLink : multiLink)(patch.program), class: kind === "multi" && !isValid(patch) && "idle",
      tip: kind === "single" ? (users.length ? `Used by ${users.map(multi => multi.name.trim()).join(", ")}` : "Used by no multi patch")
        : isValid(patch) ? `${new Set(patch.voices.map(voice => voice.single)).size} single patches, ${patch.parts.length} parts` : "Not valid"},
    h("span", {class: "number"}, twoDigits(patch.program)),
    h("span", {class: "name"}, patch.name),
    kind === "single" && multis.length > 0 && h("span", {class: "use"}, h("b", {style: `width: ${100 * users.length / highestUse}%`})));
  }));

  const routings = countRoutings();
  const choice = h("div", {class: "chips"}, h("span", {class: "muted small"}, "Click a square to see its patches."));
  const showChoice = routing => choice.replaceChildren(
    h("span", {class: "small"}, `${routing.source} \u2192 ${routing.destination}`),
    ...[...routing.singles].sort((a, b) => a.program - b.program).map(single => chip("single", single)));
  const routing = h("div", {class: "chart", style: "height: 620px"});
  const modes = h("div", {class: "chart"});
  const scatter = h("div", {class: "chart", style: "height: 340px"});
  requestAnimationFrame(() => {
    if (!singles.length) return;
    routingChart(routing, routings, showChoice);
    filterModeChart(modes);
    filterScatter(scatter);
  });

  return [
    h("div", {class: "head"}, h("div", {class: "grow"}, h("h1", {}, DATA.title),
      h("p", {class: "muted"}, `${DATA.byteCount.toLocaleString("en")} bytes, ${plural(DATA.messageCount, "message")}. `
        + (synths.length ? `From ${synths.join(" and ")}, told by the multi patches.` : "From an Xpander or a Matrix-12: single patches do not tell which.")))),
    notices.map(notice),
    h("div", {class: "tiles"},
      tile("Single patches", singles.length, multis.length ? `${unused.length} used by no multi patch` : "no multi patch in this file"),
      tile("Multi patches", multis.length, `${multis.length - invalid.length} valid`),
      tile("Modulations", modulations.length.toLocaleString("en"), singles.length ? `${(modulations.length / singles.length).toFixed(1)} for each patch, 20 at most` : ""),
      tile("Quantized", modulations.filter(modulation => modulation.quantized).length,
        `in ${singles.filter(single => single.modulations.some(modulation => modulation.quantized)).map(single => single.name.trim()).slice(0, 2).join(", ") || "no patch"}`),
      tile("Other messages", DATA.otherOberheimCount + DATA.otherMakerCount, `${DATA.otherMakerCount} from other makers, ${plural(DATA.strayByteCount, "stray byte")}`)),
    singles.length > 0 && card("", "Single patches", multis.length ? "The bar tells how many multi patches use it" : null, memory("single", singles)),
    multis.length > 0 && card("", "Multi patches", null, memory("multi", multis)),
    singles.length > 0 && card("", "What modulates what", "Number of single patches with this routing", routing, choice,
      tableView([{name: "Source"}, {name: "Destination"}, {name: "Patches", right: true}],
        routings.map(item => [item.source, item.destination, item.singles.size]))),
    singles.length > 0 && h("div", {class: "row"},
      card("w6", "Filter modes", "Number of single patches", modes),
      card("w6", "Filter settings", "One point for each single patch", scatter,
        tableView([{name: "Patch"}, {name: "Mode"}, {name: "Frequency", right: true}, {name: "Resonance", right: true}],
          singles.map(single => [h("a", {href: singleLink(single.program)}, `${twoDigits(single.program)} ${single.name}`),
            single.vcf.mode, single.vcf.frequency, single.vcf.resonance])))),
  ];
}

function singleView(single) {
  const used = usedModules(single);
  const users = usersOf.get(single.program) || [];
  const module = (name, note, isUsed, ...content) => h("div", {class: !isUsed && "idle"},
    h("h3", {}, name, h("span", {class: "muted"}, isUsed ? note : "not used")), ...content);
  const trigger = item => item.modes.map(mode => mode === "LFOTRIG" ? "LFOTRIG by " + item.triggerLfo : mode).join(", ") || "SINGLE";

  return [
    h("div", {class: "head"},
      h("div", {class: "grow"}, h("h1", {}, `${twoDigits(single.program)}  ${single.name}`),
        h("div", {class: "chips"}, h("span", {class: "muted small"}, users.length ? "Used by" : "Single patch, used by no multi patch of this file"),
          users.map(multi => chip("multi", multi)))),
      steps("single", single.program)),
    single.problems.length > 0 && notice("Codes that mean nothing, shown with a question mark: " + single.problems.join(", ")),
    card("", "Signal and modulation", legend([{name: "Audio", colour: "ink"}, {name: "Positive amount", colour: "series-1"},
      {name: "Negative amount", colour: "negative"}, {name: "Feeds a modulator", colour: "ink-2"}]),
    diagram(singleGraph(single), "Signal path and modulations of the patch")),
    h("div", {class: "row"},
      card("w6", "Oscillators", null, h("div", {class: "columns c2"}, single.vcos.map((vco, i) => h("div", {},
        h("h3", {}, "VCO " + (i + 1)),
        h("div", {class: "waves"}, (i === 0 ? ["TRI", "SAW", "PULSE", "SYNC"] : ["TRI", "SAW", "PULSE", "NOISE"])
          .concat(vco.waves.filter(wave => wave === (i === 0 ? "NOISE" : "SYNC")))
          .map(wave => h("span", {class: vco.waves.includes(wave) && "on"}, wave))),
        h("div", {class: "params"}, param("Frequency", vco.frequency, 63), signedParam("Detune", vco.detune, 31),
          param("Pulse width", vco.pulseWidth, 63), param("Volume", vco.volume, 63)))))),
      card("w3", "Filter and amplifiers", null, h("div", {class: "waves"}, h("span", {class: "on"}, single.vcf.mode)),
        h("div", {class: "params"}, param("Frequency", single.vcf.frequency, 127), param("Resonance", single.vcf.resonance, 63),
          param("VCA 1", single.vcf.vca1, 63), param("VCA 2", single.vcf.vca2, 63))),
      card("w3", "FM and lag", null,
        h("div", {class: "params"}, param("FM amplitude", single.fm.amplitude, 63), param("Lag rate", single.lag.rate, 63)),
        h("p", {class: "modes"}, "FM goes to " + single.fm.destination),
        h("p", {class: "modes"}, `Lag of ${single.lag.input}, ${single.lag.modes.join(", ") || "LINEAR"}`))),
    card("", "Envelopes", "Widths are the settings, not seconds. The level part is a held note; there is none in DADR mode.",
      h("div", {class: "columns c5"}, single.envelopes.map((envelope, i) => module("ENV " + (i + 1), "", used.has("ENV" + (i + 1)),
        envelopeDrawing(envelope, longest(single.envelopes)),
        h("dl", {class: "stages"}, [["Dly", envelope.delay], ["Atk", envelope.attack], ["Dcy", envelope.decay], ["Sus", envelope.sustain],
          ["Rel", envelope.release], ["Amp", envelope.amplitude]].map(([name, value]) => [h("dt", {}, name), h("dd", {}, value)])),
        h("p", {class: "modes"}, trigger(envelope)))))),
    card("", "LFOs", "The height is the amplitude",
      h("div", {class: "columns c5"}, single.lfos.map((lfo, i) => module("LFO " + (i + 1), lfo.wave.toLowerCase(), used.has("LFO" + (i + 1)),
        waveDrawing(lfo),
        h("div", {class: "params"}, param("Speed", lfo.speed, 63), param("Amplitude", lfo.amplitude, 63)),
        h("p", {class: "modes"}, [lfo.wave === "SAMPLE" && "samples " + lfo.sampledSource, lfo.lag && "lag on",
          lfo.retrigger !== "OFF" && `retrigger ${lfo.retrigger} at ${lfo.retriggerPoint}`].filter(Boolean).join(", ")))))),
    h("div", {class: "row"},
      card("w8", "Tracking generators", null, h("div", {class: "columns c3"}, single.tracks.map((track, i) =>
        module("TRACK " + (i + 1), "input " + track.input, used.has("TRK" + (i + 1)), trackDrawing(track),
          h("p", {class: "modes number"}, track.points.join("  ")))))),
      card("w4", "Ramps", null, h("div", {class: "params"}, single.ramps.map((ramp, i) => {
        const isUsed = used.has("RMP" + (i + 1));
        return [h("span", {class: isUsed ? "muted" : "muted idle", tip: trigger(ramp)}, `${i + 1}  ${trigger(ramp)}`),
          h("span", {class: !isUsed && "idle"}, meter(ramp.rate, 63)), h("span", {class: isUsed ? "value" : "value idle"}, ramp.rate)];
      })), h("p", {class: "modes"}, "Pale: not used"))),
    h("div", {class: "row"},
      card("w8", "Modulations", `${single.modulations.length} of 20`, table(
        [{name: "Source"}, {name: "Destination"}, {name: "Amount"}, {name: "", right: true}, {name: ""}],
        single.modulations.map(modulation => [modulation.source, modulation.destination, signedMeter(modulation.amount, 63),
          signed(modulation.amount), modulation.quantized ? "quantized" : ""]))),
      SINGLES.size > 1 && card("w4", "Closest sounds", "By their settings", table(
        [{name: "Patch"}, {name: "Distance", right: true}],
        neighboursOf(single, 10).map(item => [h("a", {href: singleLink(item.single.program)},
          `${twoDigits(item.single.program)}  ${item.single.name}`), isSame(item) ? "same" : item.distance.toFixed(2)])))),
  ];
}

function multiView(multi) {
  const isMatrix = multi.synth === "Matrix-12";
  const panCell = pan => pan < 7 ? h("span", {class: "pan", tip: PAN_NAMES[pan]}, h("b", {style: `left: ${pan * 100 / 6}%`}))
    : pan === 7 ? (isMatrix ? "Off" : "Direct output") : "?" + pan;
  const keyboard = keyboardDrawing(multi);
  const vibrato = multi.vibrato;
  const moved = (source, amount) => source === "OFF" ? "fixed" : `moved by ${source}, amount ${amount}`;
  const partName = place => sourceName(multi.parts[place].source);
  const layers = multi.relations.map(relation => relation.isLayer
    ? `${partName(relation.first)} and ${partName(relation.second)} play together on ${noteRange(relation.low, relation.high)}.`
    : `${partName(relation.first)} and ${partName(relation.second)} each have their own notes.`);

  return [
    h("div", {class: "head"},
      h("div", {class: "grow"}, h("h1", {}, `${twoDigits(multi.program)}  ${multi.name}`), h("p", {class: "muted"}, `Multi patch for ${multi.synth}`)),
      steps("multi", multi.program)),
    isMatrix && notice("Unverified layout: it fits one file of unknown origin, but was never checked on a Matrix-12."),
    !isValid(multi) && notice("Not valid, probably never programmed. Values that no setting gives: " + multi.problems.join(", ")),
    isValid(multi) && card("", "Who plays what", "Click a single patch to open it", diagram(multiGraph(multi), "From the notes to the single patches")),
    keyboard && card("", "Keyboard", "Note 60 is C4", h("div", {class: "scroll"}, keyboard),
      layers.length > 0 && h("div", {class: "modes"}, layers.map(text => h("p", {}, text)))),
    card("", "Voices", null, table(
      [{name: "Voice"}, {name: "Single patch"}, {name: "Played by"}, {name: "Transpose", right: true}, ...(isMatrix ? [{name: "Detune", right: true}] : []),
        {name: "Volume"}, {name: "", right: true}, {name: "Pan, left to right"}],
      multi.voices.map((voice, i) => {
        const single = SINGLES.get(voice.single);
        return [i + 1, single ? h("a", {href: singleLink(voice.single)}, `${twoDigits(voice.single)}  ${single.name}`) : `${twoDigits(voice.single)}  not in this file`,
          sourceName(voice.source), signed(voice.transpose), ...(isMatrix ? [signed(voice.detune)] : []),
          meter(voice.volume, 63), voice.volume, panCell(voice.pan)];
      }))),
    h("div", {class: "row"},
      card("w8", "Zones", null, table(
        [{name: "Zone"}, {name: "Input"}, {name: "Notes"}, {name: "Mode"}, ...(isMatrix ? [{name: "Options, raw", right: true}] : []), {name: "Voices"}],
        multi.zones.map((zone, i) => {
          const voices = multi.voices.flatMap((voice, place) => voice.source.kind === "zone" && voice.source.number === i + 1 ? [place + 1] : []);
          return [i + 1, inputName(zone.input), zone.low <= 127 && zone.high <= 127 ? noteRange(zone.low, zone.high) : `?${zone.low} to ?${zone.high}`,
            zone.mode, ...(isMatrix ? [zone.options] : []), voices.length ? voices.join(" ") : h("span", {class: "muted"}, "none")];
        }))),
      card("w4", "Vibrato", vibrato.wave.toLowerCase(),
        h("div", {class: "params"}, param("Speed", vibrato.speed, 63), param("Amplitude", vibrato.amplitude, 63)),
        h("p", {class: "modes"}, "Speed " + moved(vibrato.speedSource, vibrato.speedAmount)),
        h("p", {class: "modes"}, "Amplitude " + moved(vibrato.amplitudeSource, vibrato.amplitudeAmount)),
        h("p", {class: "modes"}, "Lag " + (["off", "on"][vibrato.lag] || "?" + vibrato.lag)))),
  ];
}

function mapView() {
  const axes = principalAxes();
  if (!axes) return [notice("The map needs at least four different single patches.")];
  const container = h("div", {class: "map"});
  requestAnimationFrame(() => { if (container.isConnected) stopView = drawMap(container, axes); });
  const share = Math.round(100 * axes.reduce((sum, axis) => sum + axis.share, 0));
  return [h("div", {class: "row"},
    card("w8", "Sound map", legend(FILTER_FAMILIES.map(family => ({...family, dot: true}))), container,
      h("p", {class: "modes"}, `Drag to turn, wheel to zoom, click to open. Patches with close settings are close. The three axes keep ${share}% of the differences between patches: the lists on the right use all of them.`)),
    h("div", {class: "w4 page"},
    SIMILARITY.groups.length > 0 && card("", "Same settings", "What is not used is not compared",
      SIMILARITY.groups.map(group => h("div", {class: "chips"}, group.map(single => chip("single", single))))),
    card("", "Closest pairs", "By their settings", table(
      [{name: "Patch"}, {name: "Patch"}, {name: "Distance", right: true}],
      SIMILARITY.pairs.filter(pair => !isSame(pair)).slice(0, 12).map(pair => [
        ...[pair.a, pair.b].map(single => h("a", {href: singleLink(single.program)}, `${twoDigits(single.program)} ${single.name}`)),
        pair.distance.toFixed(2)])))))];
}

function atlasView() {
  if (!SINGLES.size) return [notice("No single patch in this file.")];
  const choose = place => h("select", {class: "button", "aria-label": place ? "Second envelope" : "First envelope",
    onchange: event => { atlasPair[place] = Number(event.target.value); show(); }},
  [0, 1, 2, 3, 4].map(number => h("option", {value: number, selected: number === atlasPair[place]}, "ENV " + (number + 1))));
  return [
    h("div", {class: "head"}, h("div", {class: "grow"}, h("h1", {}, "Atlas of the envelopes"),
      h("p", {class: "muted"}, "Widths are the settings, not seconds. Click a patch to open it.")),
    h("div", {class: "step"}, choose(0), choose(1))),
    h("section", {class: "card"}, h("header", {}, legend([{name: "ENV " + (atlasPair[0] + 1), colour: "series-1"},
      {name: "ENV " + (atlasPair[1] + 1), colour: "series-2"}])), atlasDrawing(...atlasPair)),
  ];
}

// THE LIST ON THE LEFT

function showList() {
  const patches = byProgram(listKind === "single" ? SINGLES : MULTIS);
  const wanted = document.getElementById("search").value.trim().toLowerCase();
  const found = patches.filter(patch => patch.name.toLowerCase().includes(wanted) || twoDigits(patch.program).startsWith(wanted));
  const link = listKind === "single" ? singleLink : multiLink;
  document.getElementById("kinds").replaceChildren(...[["single", `Singles ${SINGLES.size}`], ["multi", `Multis ${MULTIS.size}`]]
    .map(([kind, text]) => h("button", {type: "button", "aria-pressed": String(kind === listKind),
      onclick: () => { listKind = kind; showList(); }}, text)));
  document.getElementById("list").replaceChildren(...(found.length ? found.map(patch => {
    const isCurrent = location.hash === link(patch.program);
    return h("a", {href: link(patch.program), "aria-current": isCurrent && "page"},
      h("span", {class: "number"}, twoDigits(patch.program)), h("span", {class: "name"}, patch.name),
      listKind === "multi" && !isValid(patch) && h("span", {class: "count"}, "not valid"));
  }) : [h("p", {}, patches.length ? "No patch with this name." : "None in this file.")]));
  const current = document.querySelector("#list [aria-current]");
  if (current) current.scrollIntoView({block: "nearest"});
}

// FROM THE ADDRESS TO THE VIEW

function show() {
  stopView();
  stopView = () => {};
  clearCharts();
  document.getElementById("tip").hidden = true;

  const [, name, number] = location.hash.split("/");
  const patch = name === "single" ? SINGLES.get(Number(number)) : name === "multi" ? MULTIS.get(Number(number)) : null;
  if (patch) listKind = name;
  const content = patch ? (name === "single" ? singleView(patch) : multiView(patch))
    : name === "map" ? mapView() : name === "atlas" ? atlasView() : overview();
  main.replaceChildren(h("div", {class: "page"}, content));
  document.title = (patch ? patch.name.trim() + " \u2013 " : "") + DATA.title;
  document.getElementById("tabs").replaceChildren(...[["overview", "Overview"], ["map", "Sound map"], ["atlas", "Atlas"]]
    .map(([tab, text]) => h("a", {href: "#/" + tab, "aria-current": (name || "overview") === tab && "page"}, text)));
  showList();
}

function setTheme(theme) {
  document.documentElement.dataset.theme = theme;
  document.getElementById("theme").textContent = theme === "dark" ? "Light theme" : "Dark theme";
}

document.getElementById("file-name").textContent = DATA.title;
document.getElementById("search").addEventListener("input", showList);
document.getElementById("theme").addEventListener("click", () => {
  setTheme(document.documentElement.dataset.theme === "dark" ? "light" : "dark");
  show();
});
// The arrows of the keyboard go to the previous and to the next patch
addEventListener("keydown", event => {
  if (event.target.closest("input, select, .scroll") || event.ctrlKey || event.altKey || event.metaKey) return;
  const name = {ArrowLeft: "Previous", ArrowRight: "Next"}[event.key];
  const link = name && document.querySelector(`.step [aria-label="${name}"]`);
  if (link) location.hash = link.getAttribute("href");
});
addEventListener("hashchange", () => { show(); main.scrollTop = 0; });
setTheme("dark");
show();
