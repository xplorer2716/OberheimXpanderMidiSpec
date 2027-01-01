// THE DIAGRAMS. ELK finds the places of the boxes and the ways of the lines, then
// they are drawn in SVG.

const ELK_ENGINE = new ELK();

const textWidth = (() => {
  const context = document.createElement("canvas").getContext("2d");
  return (text, font) => {
    context.font = font + " system-ui, -apple-system, 'Segoe UI', sans-serif";
    return context.measureText(text).width;
  };
})();

// A way made of straight lines, with round corners
function roundedPath(points) {
  let path = `M${points[0].x} ${points[0].y}`;
  for (let i = 1; i < points.length - 1; i++) {
    const [before, corner, after] = [points[i - 1], points[i], points[i + 1]];
    const towards = (from, to) => {
      const length = Math.hypot(to.x - from.x, to.y - from.y) || 1;
      const step = Math.min(7, length / 2);
      return {x: from.x + (to.x - from.x) * step / length, y: from.y + (to.y - from.y) * step / length};
    };
    const start = towards(corner, before);
    const end = towards(corner, after);
    path += ` L${start.x} ${start.y} Q${corner.x} ${corner.y} ${end.x} ${end.y}`;
  }
  const last = points[points.length - 1];
  return path + ` L${last.x} ${last.y}`;
}

// nodes: {id, title, lines, audio, link, tip}
// edges: {from, to, label, colour, width, tip, main}
async function drawGraph(container, nodes, edges, label) {
  const graph = {
    id: "root",
    layoutOptions: {
      "elk.algorithm": "layered",
      "elk.direction": "RIGHT",
      "elk.edgeRouting": "ORTHOGONAL",
      "elk.layered.spacing.nodeNodeBetweenLayers": "44",
      "elk.layered.spacing.edgeNodeBetweenLayers": "18",
      "elk.layered.spacing.edgeEdgeBetweenLayers": "11",
      "elk.spacing.nodeNode": "18",
      "elk.spacing.edgeNode": "14",
      "elk.spacing.edgeEdge": "11",
      "elk.spacing.edgeLabel": "3",
      "elk.layered.nodePlacement.strategy": "NETWORK_SIMPLEX",
      "elk.layered.edgeLabels.sideSelection": "ALWAYS_UP",
      "elk.padding": "[top=6,left=6,bottom=6,right=6]",
    },
    children: nodes.map(node => ({
      id: node.id,
      width: Math.ceil(Math.max(textWidth(node.title, "600 13px"), ...node.lines.map(line => textWidth(line, "11px")))) + 24,
      height: 26 + 15 * node.lines.length + (node.lines.length ? 4 : 2),
    })),
    edges: edges.map((edge, i) => ({
      id: "edge" + i,
      sources: [edge.from],
      targets: [edge.to],
      labels: edge.label ? [{text: edge.label, width: Math.ceil(textWidth(edge.label, "11px")) + 4, height: 14}] : [],
      layoutOptions: edge.main ? {"elk.layered.priority.straightness": "20", "elk.layered.priority.direction": "20"} : {},
    })),
  };
  const layout = await ELK_ENGINE.layout(graph);

  const places = new Map(layout.children.map(child => [child.id, child]));
  const colours = [...new Set(edges.map(edge => edge.colour))];
  const svg = s("svg", {
    width: layout.width, height: layout.height, viewBox: `0 0 ${layout.width} ${layout.height}`, role: "img", "aria-label": label,
  }, s("defs", {}, colours.map(name => s("marker", {
    id: "arrow-" + name, viewBox: "0 0 8 8", refX: 7, refY: 4, markerWidth: 8, markerHeight: 8,
    markerUnits: "userSpaceOnUse", orient: "auto",
  }, s("path", {d: "M0 0.5 L8 4 L0 7.5 Z", fill: `var(--${name})`})))));

  const edgeElements = edges.map((edge, i) => {
    const section = layout.edges[i].sections[0];
    const points = [section.startPoint, ...(section.bendPoints || []), section.endPoint];
    const path = roundedPath(points);
    const text = (layout.edges[i].labels || [])[0];
    return s("g", {class: "edge", tip: edge.tip},
      s("path", {d: path, stroke: "transparent", "stroke-width": 12}),
      s("path", {d: path, stroke: `var(--${edge.colour})`, "stroke-width": edge.width, "marker-end": `url(#arrow-${edge.colour})`}),
      text && s("text", {x: text.x + 2, y: text.y + 11, "font-size": 11, class: "soft"}, edge.label));
  });
  const nodeElements = nodes.map(node => {
    const place = places.get(node.id);
    return s("g", {
      class: "node" + (node.audio ? " audio" : "") + (node.link ? " link" : ""), transform: `translate(${place.x} ${place.y})`,
      tip: node.tip, onclick: node.link && (() => { location.hash = node.link; }),
      tabindex: node.link && 0, role: node.link && "link",
      onkeydown: node.link && (event => { if (event.key === "Enter") location.hash = node.link; }),
    },
    s("rect", {width: place.width, height: place.height, rx: 6}),
    s("text", {x: 12, y: 19, "font-size": 13, "font-weight": 600, "xml:space": "preserve"}, node.title),
    node.lines.map((line, i) => s("text", {x: 12, y: 35 + 15 * i, "font-size": 11, class: "soft", "xml:space": "preserve"}, line)));
  });

  // The box under the pointer keeps its lines and its neighbours, the rest fades
  nodeElements.forEach((element, i) => {
    const near = new Set([nodes[i].id]);
    edges.forEach(edge => {
      if (edge.from === nodes[i].id) near.add(edge.to);
      if (edge.to === nodes[i].id) near.add(edge.from);
    });
    const fade = isOn => {
      nodeElements.forEach((other, j) => other.classList.toggle("faded", isOn && !near.has(nodes[j].id)));
      edgeElements.forEach((other, j) =>
        other.classList.toggle("faded", isOn && edges[j].from !== nodes[i].id && edges[j].to !== nodes[i].id));
    };
    element.addEventListener("pointerenter", () => fade(true));
    element.addEventListener("pointerleave", () => fade(false));
  });

  svg.append(...edgeElements, ...nodeElements);
  // Fits the card, but never so small that the texts cannot be read
  const scale = Math.max(0.72, Math.min(1, container.clientWidth / layout.width));
  svg.setAttribute("width", layout.width * scale);
  svg.setAttribute("height", layout.height * scale);
  container.replaceChildren(svg);
}

// One single patch: the audio from the oscillators to the output, and what moves it
function singleGraph(single) {
  const used = usedModules(single);
  const nodes = new Map();
  const edges = [];
  const follows = list => list.length ? ["follows " + list.join(" ")] : [];

  // The modulators: only those that are used
  const describe = name => {
    const number = Number(name.slice(-1)) - 1;
    if (name.startsWith("ENV")) {
      const envelope = single.envelopes[number];
      return [`A ${envelope.attack}  D ${envelope.decay}  S ${envelope.sustain}  R ${envelope.release}`];
    }
    if (name.startsWith("LFO")) return [`${single.lfos[number].wave.toLowerCase()}, speed ${single.lfos[number].speed}`];
    if (name.startsWith("TRK")) return [single.tracks[number].points.join(" ")];
    if (name.startsWith("RMP")) return ["rate " + single.ramps[number].rate];
    if (name === "LAG") return ["rate " + single.lag.rate];
    return ({KBD: ["keyboard"], VEL: ["velocity"], RVEL: ["release velocity"], PRES: ["pressure"], VIB: ["vibrato of the multi"],
      LEV1: ["lever 1"], LEV2: ["lever 2"], PED1: ["pedal 1"], PED2: ["pedal 2"]})[name] || [];
  };
  const addModulator = name => {
    if (!nodes.has(name)) nodes.set(name, {id: name, title: name, lines: describe(name)});
  };

  const audio = (id, title, lines) => nodes.set(id, {id, title, lines, audio: true});
  single.vcos.forEach((vco, i) => audio("VCO" + (i + 1), "VCO " + (i + 1),
    [`${vco.waves.join(" ") || "no wave"}`, `frq ${vco.frequency}  vol ${vco.volume}`, ...follows(vco.follows)]));
  audio("VCF", "VCF", [single.vcf.mode, `frq ${single.vcf.frequency}  res ${single.vcf.resonance}`, ...follows(single.vcf.follows)]);
  audio("VCA1", "VCA 1", ["vol " + single.vcf.vca1]);
  audio("VCA2", "VCA 2", ["vol " + single.vcf.vca2]);
  const wire = (from, to) => edges.push({from, to, colour: "ink", width: 2.5, main: true});
  wire("VCO1", "VCF");
  wire("VCO2", "VCF");
  wire("VCF", "VCA1");
  wire("VCA1", "VCA2");

  const isFmUsed = single.fm.amplitude > 0 || single.modulations.some(modulation => modulation.destination === "FM_AMP");
  if (isFmUsed) {
    audio("FM", "FM", ["amp " + single.fm.amplitude]);
    wire("VCO2", "FM");
    wire("FM", nodes.has(single.fm.destination) ? single.fm.destination : "VCF");
  }

  for (const modulation of single.modulations) {
    const target = moduleOf(modulation.destination);
    addModulator(modulation.source);
    if (!nodes.has(target)) addModulator(target);
    edges.push({
      from: modulation.source, to: target,
      label: `${signed(modulation.amount)} ${settingOf(modulation.destination)}${modulation.quantized ? " Q" : ""}`,
      colour: modulation.amount < 0 ? "negative" : "series-1",
      width: 1 + 2 * Math.abs(modulation.amount) / 63,
      tip: `${modulation.source} \u2192 ${modulation.destination}\nAmount ${signed(modulation.amount)}${modulation.quantized ? ", quantized" : ""}`,
    });
  }
  // What feeds a modulator
  const feed = (from, to, label) => {
    addModulator(from);
    edges.push({from, to, label, colour: "ink-2", width: 1, tip: `${to}: ${label} ${from}`});
  };
  single.tracks.forEach((track, i) => { if (nodes.has("TRK" + (i + 1))) feed(track.input, "TRK" + (i + 1), "input"); });
  if (used.has("LAG")) { addModulator("LAG"); feed(single.lag.input, "LAG", "input"); }
  single.lfos.forEach((lfo, i) => {
    if (nodes.has("LFO" + (i + 1)) && lfo.wave === "SAMPLE") feed(lfo.sampledSource, "LFO" + (i + 1), "sampled");
  });
  return {nodes: [...nodes.values()], edges};
}

// One multi patch: what comes in, the zones, the voices, their single patches.
// The voices that share a source and a single patch make one box.
function multiGraph(multi) {
  const nodes = new Map();
  const edges = [];
  const add = node => { if (!nodes.has(node.id)) nodes.set(node.id, node); };
  const wire = (from, to) => edges.push({from, to, colour: "ink-2", width: 1.5});

  multi.parts.forEach(part => {
    const name = sourceName(part.source);
    const input = part.channel === -1 ? name : part.channel === 0 ? "Any channel" : "MIDI ch " + part.channel;
    add({id: "in" + input, title: input, lines: [part.channel === -1 ? "control voltage" : "notes in"]});
    let from = "in" + input;
    if (part.source.kind === "zone") {
      from = "zone" + name;
      add({id: from, title: name, lines: [noteRange(part.low, part.high), multi.zones[part.source.number - 1].mode]});
      wire("in" + input, from);
    }
    const groups = new Map();
    for (const number of part.voices) {
      const program = multi.voices[number - 1].single;
      groups.set(program, [...(groups.get(program) || []), number]);
    }
    for (const [program, numbers] of groups) {
      const id = from + "voices" + program;
      const transposes = [...new Set(numbers.map(number => multi.voices[number - 1].transpose))];
      add({id, title: (numbers.length > 1 ? "Voices " : "Voice ") + numbers.join(" "),
        lines: [transposes.every(value => value === 0) ? "no transpose" : "transpose " + transposes.map(signed).join(" ")]});
      wire(from, id);
      const single = SINGLES.get(program);
      add({id: "single" + program, title: twoDigits(program) + " " + (single ? single.name : "?"), audio: true,
        lines: [single ? single.vcf.mode : "not in this file"], link: single && singleLink(program)});
      wire(id, "single" + program);
    }
  });
  return {nodes: [...nodes.values()], edges};
}
