// THE DATA OF THE PAGE, and the small tools that build its elements.
// Nothing here knows the format of the dumps: the program has decoded everything.

const DATA = JSON.parse(document.getElementById("patch-data").textContent);

// By program number. If the file has several patches with the same number, the
// last one wins, as in the synthesizer.
const SINGLES = new Map(DATA.singles.map(single => [single.program, single]));
const MULTIS = new Map(DATA.multis.map(multi => [multi.program, multi]));

const byProgram = map => [...map.values()].sort((a, b) => a.program - b.program);
const twoDigits = program => String(program).padStart(2, "0");
const signed = value => (value > 0 ? "+" : value < 0 ? "\u2212" : "") + Math.abs(value);
const isValid = multi => multi.problems.length === 0;
const plural = (count, word) => `${count} ${word}${count === 1 ? "" : "s"}`;

// The numbers of an invalid multi patch cannot be trusted: it uses nothing
const usersOf = new Map();
for (const multi of byProgram(MULTIS).filter(isValid)) {
  for (const program of new Set(multi.voices.map(voice => voice.single))) {
    usersOf.set(program, [...(usersOf.get(program) || []), multi]);
  }
}

const NOTE_NAMES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"];
const noteName = note => NOTE_NAMES[note % 12] + (Math.floor(note / 12) - 1);	// 60 is C4
const noteRange = (low, high) => low === 0 && high === 127 ? "all notes" : `${noteName(low)} to ${noteName(high)}`;

function sourceName(source) {
  return ({zone: "Zone ", cv: "CV ", midi: "MIDI ch ", invalid: "?"})[source.kind] + source.number;
}
const inputName = input => input === 16 ? "OMNI" : input > 16 ? "?" + input : "MIDI ch " + (input + 1);

const PAN_NAMES = ["Left", "Left 2", "Left 1", "Middle", "Right 1", "Right 2", "Right"];

// A modulation destination is a module and one of its settings: VCO1_FRQ, LFO4_SPD
const moduleOf = destination => destination.split("_")[0];
const settingOf = destination => destination.split("_")[1];

// The modulators that do something in this patch: the sources of its modulations,
// those that feed them, and the sources that are wired to the oscillators
function usedModules(single) {
  const used = new Set(single.modulations.map(modulation => modulation.source));
  for (const module of [...single.vcos, single.vcf]) {
    module.follows.forEach(source => used.add(source));
  }
  for (let round = 0; round < 4; round++) {	// three tracks and the lag can be in a chain
    single.tracks.forEach((track, i) => { if (used.has("TRK" + (i + 1))) used.add(track.input); });
    if (used.has("LAG")) used.add(single.lag.input);
    single.lfos.forEach((lfo, i) => { if (used.has("LFO" + (i + 1)) && lfo.wave === "SAMPLE") used.add(lfo.sampledSource); });
    single.envelopes.forEach((envelope, i) => {
      if (used.has("ENV" + (i + 1)) && envelope.modes.includes("LFOTRIG")) used.add(envelope.triggerLfo);
    });
    single.ramps.forEach((ramp, i) => {
      if (used.has("RMP" + (i + 1)) && ramp.modes.includes("LFOTRIG")) used.add(ramp.triggerLfo);
    });
  }
  return used;
}

// HOW ALIKE ARE TWO SOUNDS

// A patch as a list of numbers, each from 0 to 1 (or -1 to 1). A modulator that is
// not used is left out: it cannot be heard, whatever its settings.
function featuresOf(single) {
  const features = {};
  const used = usedModules(single);
  const add = (name, value) => { if (value) features[name] = value; };
  single.vcos.forEach((vco, i) => {
    add(`vco${i}f`, vco.frequency / 63);
    add(`vco${i}d`, vco.detune / 31);
    add(`vco${i}w`, vco.pulseWidth / 63);
    add(`vco${i}v`, vco.volume / 63);
    vco.waves.forEach(wave => add(`vco${i}${wave}`, 1));
    vco.follows.forEach(source => add(`vco${i}${source}`, 0.5));
  });
  add("vcff", single.vcf.frequency / 127);
  add("vcfr", single.vcf.resonance / 63);
  add("vcfm" + single.vcf.mode, 0.7);
  add("vca1", single.vcf.vca1 / 63);
  add("vca2", single.vcf.vca2 / 63);
  single.vcf.follows.forEach(source => add("vcf" + source, 0.5));
  add("fm" + single.fm.destination, single.fm.amplitude / 63);
  single.lfos.forEach((lfo, i) => {
    if (!used.has("LFO" + (i + 1))) return;
    add(`lfo${i}s`, lfo.speed / 63);
    add(`lfo${i}a`, lfo.amplitude / 63);
    add(`lfo${i}${lfo.wave}`, 0.5);
  });
  single.envelopes.forEach((envelope, i) => {
    if (!used.has("ENV" + (i + 1))) return;
    for (const stage of ["delay", "attack", "decay", "sustain", "release", "amplitude"]) {
      add(`env${i}${stage}`, envelope[stage] / 63);
    }
  });
  single.tracks.forEach((track, i) => {
    if (!used.has("TRK" + (i + 1))) return;
    track.points.forEach((point, place) => add(`trk${i}${place}`, point / 63));
  });
  single.ramps.forEach((ramp, i) => { if (used.has("RMP" + (i + 1))) add(`rmp${i}`, ramp.rate / 63); });
  for (const modulation of single.modulations) {
    const name = modulation.source + ">" + modulation.destination;
    features[name] = (features[name] || 0) + modulation.amount / 63;
  }
  return features;
}

const isSame = pair => pair.distance < 1e-9;
const SIMILARITY = (() => {
  const singles = byProgram(SINGLES);
  const names = new Map();
  const rows = singles.map(single => {
    const row = [];
    for (const [name, value] of Object.entries(featuresOf(single))) {
      if (!names.has(name)) names.set(name, names.size);
      row[names.get(name)] = value;
    }
    return row;
  });
  const matrix = rows.map(row => Float64Array.from({length: names.size}, (_, i) => row[i] || 0));
  const distance = (a, b) => Math.sqrt(matrix[a].reduce((sum, value, i) => sum + (value - matrix[b][i]) ** 2, 0));
  const pairs = [];
  for (let a = 0; a < singles.length; a++) {
    for (let b = a + 1; b < singles.length; b++) pairs.push({a: singles[a], b: singles[b], distance: distance(a, b)});
  }
  pairs.sort((first, second) => first.distance - second.distance);

  // The patches with the same settings, in groups
  const groups = [];
  for (const pair of pairs.filter(isSame)) {
    const group = groups.find(members => members.has(pair.a) || members.has(pair.b));
    if (group) group.add(pair.a).add(pair.b);
    else groups.push(new Set([pair.a, pair.b]));
  }
  return {singles, matrix, pairs, groups: groups.map(group => [...group].sort((a, b) => a.program - b.program))};
})();

function neighboursOf(single, count) {
  return SIMILARITY.pairs.filter(pair => pair.a === single || pair.b === single).slice(0, count)
    .map(pair => ({single: pair.a === single ? pair.b : pair.a, distance: pair.distance}));
}

// The three directions in which the sounds differ the most (principal component
// analysis, by power iteration on the products between patches)
function principalAxes() {
  const {singles, matrix} = SIMILARITY;
  const count = singles.length;
  if (count < 4) return null;
  const width = matrix[0].length;
  const means = Array.from({length: width}, (_, i) => matrix.reduce((sum, row) => sum + row[i], 0) / count);
  const centred = matrix.map(row => row.map((value, i) => value - means[i]));
  const products = centred.map(a => centred.map(b => a.reduce((sum, value, i) => sum + value * b[i], 0)));
  const total = products.reduce((sum, row, i) => sum + row[i], 0);
  const axes = [];
  for (let axis = 0; axis < 3; axis++) {
    let vector = products.map((_, i) => Math.sin(1 + i * (axis + 1)));
    let power = 0;
    for (let round = 0; round < 300; round++) {
      const next = products.map(row => row.reduce((sum, value, i) => sum + value * vector[i], 0));
      power = Math.hypot(...next);
      if (power < 1e-9) return null;	// all the patches are the same
      vector = next.map(value => value / power);
    }
    axes.push({share: power / total, values: vector.map(value => value * Math.sqrt(power))});
    products.forEach((row, i) => row.forEach((_, j) => { row[j] -= power * vector[i] * vector[j]; }));
  }
  return axes;
}

// ELEMENTS. The texts are always set as text, never as HTML: names come from the file.

function fill(element, attributes, children) {
  for (const [name, value] of Object.entries(attributes || {})) {
    if (value === undefined || value === null || value === false) continue;
    if (name.startsWith("on")) element.addEventListener(name.slice(2), value);
    else if (name === "tip") addTip(element, value);
    else element.setAttribute(name, value === true ? "" : value);
  }
  for (const child of children.flat(Infinity)) {
    if (child !== null && child !== undefined && child !== false) element.append(child);
  }
  return element;
}
const h = (tag, attributes, ...children) => fill(document.createElement(tag), attributes, children);
const s = (tag, attributes, ...children) =>
  fill(document.createElementNS("http://www.w3.org/2000/svg", tag), attributes, children);

function addTip(element, text) {
  const tip = document.getElementById("tip");
  const show = (x, y) => {
    tip.textContent = text;
    tip.hidden = false;
    const box = tip.getBoundingClientRect();
    tip.style.left = Math.max(8, Math.min(x + 14, innerWidth - box.width - 8)) + "px";
    tip.style.top = (y + 18 + box.height > innerHeight ? y - box.height - 10 : y + 18) + "px";
  };
  element.addEventListener("pointermove", event => show(event.clientX, event.clientY));
  element.addEventListener("pointerleave", () => { tip.hidden = true; });
  element.addEventListener("focus", () => {
    const box = element.getBoundingClientRect();
    show(box.left, box.bottom - 12);
  });
  element.addEventListener("blur", () => { tip.hidden = true; });
}

const colour = name => getComputedStyle(document.documentElement).getPropertyValue("--" + name).trim();
const singleLink = program => "#/single/" + program;
const multiLink = program => "#/multi/" + program;
