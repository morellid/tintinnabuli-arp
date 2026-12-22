// The playable arpeggiator: the plug-in's window in HTML, its notes from the
// plug-in's core (arp-engine.js), its sound from Resonant Synth (assets/synth).
// Audio starts on the first press of Play, as browsers require.
import { createArp } from './arp-engine.js';
import { createResonantSynth } from '../synth/resonant-synth.js';

const root = document.getElementById('arp');
const part = (name) => root.querySelector(`[data-part="${name}"]`);
const assets = root.dataset.assets;
const INK = '#191817', BELL = '#8A5A14', EDGE = '#8D877B';
const isBlack = (note) => [1, 3, 6, 8, 10].includes(note % 12);

let arp; // the notes: also asked for the drawings
let chord = []; // keys held, ascending
let allShapes = false;
const syncs = []; // each control's "show the current value"

// --- drawing -----------------------------------------------------------------
const n = (v) => String(Math.round(v * 10) / 10);
const svg = (w, h, body) => `<svg viewBox="0 0 ${w} ${h}" aria-hidden="true">${body}</svg>`;
const dot = (x, y, r, fill = INK) => `<circle cx="${n(x)}" cy="${n(y)}" r="${n(r)}" fill="${fill}"/>`;

// Every phrase around the home note, always four notes long: the length is its own control.
function shapePicture(process, modes) {
  const w = 190, h = 56, r = 2.8, phrases = arp.shape(process, modes, 4);
  const dx = w / phrases.reduce((sum, p) => sum + p.length + 1, 0), dy = (h / 2 - r) / 3;
  let at = 0, body = `<path d="M0 ${h / 2}H${w}" stroke="${EDGE}" stroke-dasharray="2 3"/>`;
  for (const phrase of phrases) {
    const points = phrase.map((step, j) => [(at + j + 1) * dx, h / 2 - step * dy]);
    body += `<polyline points="${points.map((p) => p.map(n)).join(' ')}" fill="none" stroke="${INK}" stroke-width="1.1"/>` + points.map(([x, y]) => dot(x, y, r)).join('');
    at += phrase.length + 1;
  }
  return svg(w, h, body);
}

// Five rising notes of C major with their bells on its triad.
function bellPicture(side, position) {
  const y = (note) => 58 - (note - 51) * 2.1;
  return svg(70, 60, [0, 1, 2, 3, 4].map((j) => {
    const m = arp.scaleNote(0, 0, 35 + j), t = arp.tNote(m, 0x91, side, position, j), x = 7 + j * 14;
    return `<path d="M${x} ${n(y(m))}V${n(y(t))}" stroke="${BELL}"/>${dot(x, y(m), 2.9)}${dot(x, y(t), 2.7, BELL)}`;
  }).join(''));
}

function stepPicture(choice) {
  const flags = [0, 0, 1, 1, 2, 2, 3, 0][choice], triplet = [3, 5, 7].includes(choice), y = triplet ? 25 : 30;
  let body = `<ellipse cx="14" cy="${y}" rx="5.2" ry="3.7" transform="rotate(-20 14 ${y})" fill="${choice ? 'currentColor' : 'none'}" stroke="currentColor" stroke-width="${choice ? 0 : 1.7}"/><path d="M18.8 ${y - 1}V${y - 21}" stroke="currentColor" stroke-width="1.6"/>`;
  for (let f = 0; f < flags; ++f) body += `<path d="M18.8 ${y - 21 + f * 5}q1 5 6 9" fill="none" stroke="currentColor" stroke-width="1.7"/>`;
  if (triplet) body += '<text x="16" y="42" font-size="12" font-style="italic" text-anchor="middle" fill="currentColor">3</text>';
  return svg(32, 44, body);
}

const lengthPicture = (count) => svg(140, 56, Array.from({ length: count }, (_, i) => i - (count - 1) / 2).map((k) => dot(70 + k * 11, 28 - k * 4.2, 4)).join(''));
function breathPicture(steps) {
  const gap = steps * 9;
  return svg(140, 56, `<rect x="${70 - gap / 2}" y="14" width="${gap}" height="28" fill="#E2D5BD"/>` +
    [-1, 1].map((side) => [0, 1, 2].map((i) => dot(70 + side * (gap / 2 + 8 + i * 11), 28, 4)).join('')).join(''));
}

// One note over four seconds: a soft mallet swells in, a harder one starts at once.
function soundPicture({ decay, hardness }) {
  const attack = 0.45 * (1 - hardness) ** 2, points = Array.from({ length: 43 }, (_, i) => {
    const s = (i / 42) * 4;
    return [i * 2, 15 * Math.min(1, s / attack + 0.05) * Math.exp((-3 * s) / decay)];
  });
  return svg(84, 32, `<polygon points="${[...points.map(([x, a]) => `${x},${n(16 - a)}`), ...points.reverse().map(([x, a]) => `${x},${n(16 + a)}`)].join(' ')}" fill="${BELL}"/>`);
}

// The loop as it will sound, at the size it is shown; `places` finds the note being played.
const loopView = { places: new Map(), now: null, line: null };
function drawLoop() {
  const box = part('loop'), w = box.clientWidth, h = box.clientHeight, v = arp.values;
  if (!w) return;
  const held = chord.length ? chord : triad(0);
  const loop = arp.loop(pcsOf(held), held[0]);
  const pitches = loop.notes.flatMap((e) => (e.t >= 0 ? [e.m, e.t] : [e.m]));
  const lo = Math.min(...pitches), hi = Math.max(...pitches);
  const dx = (w - 16) / loop.steps, dy = (h - 24) / Math.max(12, hi - lo), r = Math.min(6.5, Math.max(1.6, dx * 0.34));
  const y = (note) => h / 2 - (note - (lo + hi) / 2) * dy;
  const rm = r * (0.7 + (0.5 * v.m_velocity) / 127), rt = r * (0.7 + (0.5 * v.t_velocity) / 127);
  let body = '';
  loopView.places.clear();
  for (const e of loop.notes) {
    const x = 8 + e.at * dx + r, length = e.steps * dx * v.gate - r, bell = e.t >= 0 && v.t_on;
    const voice = (note, colour, radius) => (length > 0 ? `<rect x="${n(x)}" y="${n(y(note) - radius * 0.36)}" width="${n(length)}" height="${n(radius * 0.72)}" rx="${n(radius * 0.36)}" fill="${colour}" opacity=".42"/>` : '') + dot(x, y(note), radius, colour);
    if (bell && v.m_on) body += `<path d="M${n(x)} ${n(y(e.m))}V${n(y(e.t))}" stroke="${BELL}" opacity=".45"/>`;
    if (v.m_on) body += voice(e.m, INK, rm);
    if (bell) body += voice(e.t, BELL, rt);
    loopView.places.set(`${e.phrase},${e.note}`, x);
  }
  box.innerHTML = `<svg width="${w}" height="${h}">${body}<path d="M0 0V${h}" stroke="${INK}" stroke-width="1.2" visibility="hidden"/></svg>`;
  loopView.line = box.firstChild.lastChild;
  showPlace(loopView.now);
}
function showPlace(place) {
  loopView.now = place;
  const x = loopView.places.get(place);
  loopView.line.setAttribute('visibility', x === undefined ? 'hidden' : 'visible');
  if (x !== undefined) loopView.line.setAttribute('transform', `translate(${n(x)})`);
}

// --- chord -------------------------------------------------------------------
const pcsOf = (notes) => notes.reduce((mask, note) => mask | (1 << (note % 12)), 0);
const noteName = (note) => arp.byId.scale_root.choices[note % 12];

// The triad on a degree of the scale, its root between C3 and B3.
function triad(degree) {
  const notes = [0, 2, 4].map((k) => arp.scaleNote(arp.values.scale_root, arp.values.scale_type, 28 + degree + k));
  while (notes[0] >= 60) notes.forEach((_, i) => { notes[i] -= 12; });
  return notes;
}
function triadName(notes) {
  const quality = { '4,7': '', '3,7': 'm', '3,6': '°', '4,8': '+' }[`${notes[1] - notes[0]},${notes[2] - notes[0]}`];
  return noteName(notes[0]) + (quality ?? '?');
}
const degreeOf = (notes) => [0, 1, 2, 3, 4, 5, 6].find((d) => String(triad(d)) === String(notes));

function hold(notes) {
  const next = [...notes].sort((a, b) => a - b);
  if (audio.playing) { // new keys first: the arpeggiator restarts if it sees an empty chord
    next.filter((k) => !chord.includes(k)).forEach((k) => arp.key(k, true));
    chord.filter((k) => !next.includes(k)).forEach((k) => arp.key(k, false));
  }
  chord = next;
  refresh();
}

// --- controls ----------------------------------------------------------------
function change(values) {
  const degree = degreeOf(chord);
  for (const id in values) arp.set(id, values[id]);
  // A chord picked from the scale stays on its degree when the scale changes.
  if (degree !== undefined && ('scale_root' in values || 'scale_type' in values)) hold(triad(degree));
  else refresh();
}
function refresh() {
  syncs.forEach((f) => f());
  drawLoop();
}

function button(parent, { className = '', label, html, click, on }) {
  const b = document.createElement('button');
  b.type = 'button';
  b.className = className;
  if (label) { b.setAttribute('aria-label', label); b.title = label; }
  b.innerHTML = html;
  b.addEventListener('click', click);
  if (on) syncs.push(() => b.setAttribute('aria-pressed', String(on())));
  parent.append(b);
  return b;
}
const card = (picture, name) => `<span class="pic">${picture}</span><span>${name}</span>`;

function stepper(parent, id, name, picture) {
  const { min, max } = arp.byId[id];
  const by = (d) => () => { const v = arp.values[id] + d; if (v >= min && v <= max) change({ [id]: v }); };
  const less = button(parent, { label: `${name}: less`, html: '−', click: by(-1) });
  const out = document.createElement('output');
  parent.append(out);
  const more = button(parent, { label: `${name}: more`, html: '+', click: by(1) });
  syncs.push(() => {
    const v = arp.values[id];
    out.innerHTML = picture(v);
    less.setAttribute('aria-disabled', String(v === min));
    more.setAttribute('aria-disabled', String(v === max));
  });
}
function slider(input, id) {
  input.addEventListener('input', () => change({ [id]: Number(input.value) }));
  syncs.push(() => { input.value = arp.values[id]; });
}

// White keys side by side, black keys over them.
function keyboard(parent, from, to, label, click, on) {
  const whites = Array.from({ length: to - from }, (_, i) => from + i).filter((k) => !isBlack(k)).length;
  let left = 0;
  for (let note = from; note < to; ++note) {
    const black = isBlack(note);
    const b = button(parent, { className: black ? 'black' : '', label: label(note), html: '<i></i>', click: () => click(note), on: () => on(note) });
    b.style.left = `${((black ? left - 0.31 : left) / whites) * 100}%`;
    b.style.width = `${((black ? 0.62 : 1) / whites) * 100}%`;
    if (!black) ++left;
    syncs.push(() => {
      const { scale_root, scale_type } = arp.values;
      const inScale = [0, 1, 2, 3, 4, 5, 6].some((k) => arp.scaleNote(scale_root, scale_type, k) % 12 === note % 12);
      b.dataset.dot = pcsOf(chord) >> (note % 12) & 1 ? 'chord' : inScale ? 'scale' : '';
    });
  }
}

function build() {
  const v = arp.values;
  for (let d = 0; d < 7; ++d) {
    const b = button(part('chips'), { html: '', click: () => { hold(triad(d)); }, on: () => degreeOf(chord) === d });
    syncs.push(() => { b.textContent = triadName(triad(d)); });
  }
  keyboard(part('keys'), 48, 72, (k) => noteName(k) + (Math.floor(k / 12) - 1),
    (k) => hold(chord.includes(k) ? chord.filter((x) => x !== k) : [...chord, k]), (k) => chord.includes(k));

  const shapes = part('shapes'), named = arp.namedShapes();
  const shape = (group) => ([process, modes]) => {
    const name = arp.shapeName(process, modes);
    button(shapes, { className: `arp-card ${group}`, html: card(shapePicture(process, modes), name),
      click: () => change({ process, modes }), on: () => v.process === process && v.modes === modes });
  };
  named.forEach(shape('ten'));
  for (let process = 0; process < 4; ++process) for (let modes = 0; modes < 9; ++modes) shape('every')([process, modes]);
  part('all').addEventListener('click', () => { allShapes = !allShapes; refresh(); });
  syncs.push(() => {
    shapes.classList.toggle('all', allShapes);
    const one = named.some(([p, m]) => p === v.process && m === v.modes);
    part('all').textContent = allShapes ? 'Back to the ten shapes' : one ? 'All 36 shapes' : `All 36 shapes, now ${arp.shapeName(v.process, v.modes)}`;
  });

  for (const position of [0, 1]) for (const side of [0, 1, 2]) {
    button(part('bells'), { className: 'arp-card', html: card(bellPicture(side, position + 1), (position ? 'far ' : '') + ['above', 'below', 'both'][side]),
      click: () => change({ t_side: side, t_position: position }), on: () => v.t_side === side && v.t_position === position });
  }

  for (const [name, id] of [['Melody', 'm'], ['Bell', 't']]) {
    const row = part('voices');
    button(row, { className: 'arp-toggle', html: name, click: () => change({ [`${id}_on`]: v[`${id}_on`] ? 0 : 1 }), on: () => v[`${id}_on`] === 1 });
    const label = document.createElement('label');
    label.innerHTML = `Loudness <input type="range" min="1" max="127" aria-label="${name} loudness">`;
    slider(label.lastChild, `${id}_velocity`);
    const octave = document.createElement('div');
    octave.className = 'arp-stepper';
    row.append(label, octave);
    stepper(octave, `${id}_octave`, `${name} octave`, (o) => `<span>octave ${o > 0 ? '+' : ''}${o}</span>`);
  }

  keyboard(part('root'), 0, 12, noteName, (pc) => change({ scale_root: pc }), (pc) => v.scale_root === pc);
  const turn = (by) => () => change({ scale_type: (v.scale_type + by + 9) % 9 });
  button(part('scale'), { label: 'Previous scale', html: '‹', click: turn(-1) });
  const scale = document.createElement('output');
  part('scale').append(scale);
  button(part('scale'), { label: 'Next scale', html: '›', click: turn(1) });
  syncs.push(() => { scale.textContent = `${noteName(v.scale_root)} ${arp.byId.scale_type.choices[v.scale_type].toLowerCase()}`; });

  for (const choice of [0, 1, 7, 2, 3, 4, 5, 6]) {
    button(part('steps'), { label: `${arp.byId.division.choices[choice]} note`, html: stepPicture(choice), click: () => change({ division: choice }), on: () => v.division === choice });
  }
  slider(part('gate'), 'gate');
  const long = part('long_final');
  long.addEventListener('click', () => change({ long_final: v.long_final ? 0 : 1 }));
  syncs.push(() => long.setAttribute('aria-pressed', String(v.long_final === 1)));
  const count = (k, unit) => `<span>${k === 0 ? 'none' : `${k} ${unit}${k === 1 ? '' : 's'}`}</span>`;
  stepper(part('length'), 'length', 'Longest phrase', (k) => lengthPicture(k) + count(k, 'note'));
  stepper(part('breath'), 'breath', 'Breath', (k) => breathPicture(k) + count(k, 'step'));

  const sounds = [...part('sounds').children];
  sounds.forEach((b, i) => {
    const params = JSON.parse(b.dataset.synth);
    b.firstElementChild.innerHTML = soundPicture(params);
    b.addEventListener('click', () => { audio.sound = i; audio.applySound(); refresh(); });
    syncs.push(() => b.setAttribute('aria-pressed', String(audio.sound === i)));
  });
  audio.sounds = sounds.map((b) => JSON.parse(b.dataset.synth));

  part('volume').addEventListener('input', () => audio.setVolume());
  part('tempo').addEventListener('input', () => { part('bpm').textContent = part('tempo').value; });
  part('play').addEventListener('click', () => (audio.playing ? audio.stop() : audio.start()));
  syncs.push(() => {
    part('play').textContent = audio.playing ? root.dataset.stop : root.dataset.play;
    if (!audio.busy) status(chord.length ? chord.map(noteName).join(' ') : root.dataset.none);
  });
}
const status = (text) => { if (part('status').textContent !== text) part('status').textContent = text; };

// --- sound -------------------------------------------------------------------
// The arpeggiator runs a little ahead of the audio clock, in small blocks as in
// a DAW; its notes go to the synth with the time they must sound at.
const BLOCK = 256, AHEAD = 0.12;
const audio = {
  ctx: null, synth: null, gain: null, playing: false, busy: false, sound: 0, sounds: [], timer: 0,
  time: 0, ppq: 0, places: [], last: '',

  async load() {
    const AC = window.AudioContext || window.webkitAudioContext;
    if (navigator.audioSession) navigator.audioSession.type = 'playback'; // iOS: sound with the ring switch on silent
    if (!this.ctx) this.ctx = new AC({ latencyHint: 'interactive' });
    this.ctx.resume(); // inside the click, before anything is awaited
    if (this.synth) return;
    this.synth = await createResonantSynth(this.ctx, { params: this.sounds[this.sound] });
    this.gain = this.ctx.createGain();
    this.synth.connect(this.gain);
    this.gain.connect(this.ctx.destination);
    this.setVolume();
  },
  // 1.6: 1/32 notes with both voices at full loudness and volume peak at 0.87 (measured, three sounds).
  setVolume() { if (this.gain) this.gain.gain.setTargetAtTime(1.6 * Number(part('volume').value) ** 2, this.ctx.currentTime, 0.02); },
  applySound() { if (this.synth) for (const [id, value] of Object.entries(this.sounds[this.sound])) this.synth.setParam(id, value); },

  async start() {
    if (this.busy) return;
    this.busy = true;
    status(root.dataset.loading);
    document.dispatchEvent(new Event('arp:play')); // the audio examples stop (player.js)
    try {
      await this.load();
    } catch (error) {
      status(`${root.dataset.failed} ${error.message}`);
      this.busy = false;
      return;
    }
    this.busy = false;
    if (document.hidden) return;
    arp.reset(this.ctx.sampleRate);
    chord.forEach((k) => arp.key(k, true));
    Object.assign(this, { playing: true, ppq: 0, time: this.ctx.currentTime + 0.05, places: [], last: '' });
    this.timer = setInterval(() => this.run(), 25);
    this.run();
    requestAnimationFrame(() => this.follow());
    refresh();
    if (window.posthog && window.posthog.capture) window.posthog.capture('arp_play', { shape: arp.shapeName(arp.values.process, arp.values.modes) });
  },
  stop() {
    if (!this.playing) return;
    clearInterval(this.timer);
    this.playing = false;
    this.synth.cancelScheduled();
    this.synth.allNotesOff();
    showPlace(null);
    refresh();
  },

  run() {
    const { ctx } = this, bpm = Number(part('tempo').value), events = [];
    if (this.time < ctx.currentTime) this.time = ctx.currentTime + 0.02; // the page was stuck: go on from here, skipping nothing
    while (this.time < ctx.currentTime + AHEAD) {
      for (const e of arp.process(this.ppq, bpm, BLOCK)) {
        events.push({ kind: e.on ? 'on' : 'off', note: e.note, velocity: e.velocity, time: this.time + e.sample / ctx.sampleRate });
      }
      const { phrase, note } = arp.played, place = `${phrase},${note}`;
      if (place !== this.last) this.places.push([this.time, place]);
      this.last = place;
      this.time += BLOCK / ctx.sampleRate;
      this.ppq += (BLOCK / ctx.sampleRate) * bpm / 60;
    }
    if (events.length) this.synth.schedule(events);
  },
  follow() {
    if (!this.playing) return;
    const heard = this.ctx.currentTime - (this.ctx.outputLatency || 0);
    let place;
    while (this.places.length && this.places[0][0] <= heard) place = this.places.shift()[1];
    if (place) showPlace(place);
    requestAnimationFrame(() => this.follow());
  },
};
document.addEventListener('visibilitychange', () => { if (document.hidden) audio.stop(); });
document.addEventListener('play', () => audio.stop(), true); // an audio example started

// --- start -------------------------------------------------------------------
fetch(`${assets}arp/tinti.wasm`)
  .then((r) => { if (!r.ok) throw new Error(`tinti.wasm: ${r.status}`); return r.arrayBuffer(); })
  .then(createArp)
  .then((engine) => {
    arp = engine;
    arp.reset(48000);
    arp.set('m_octave', 1); // the chord is held low, like a left hand
    chord = triad(0);
    root.hidden = false;
    build();
    refresh();
    new ResizeObserver(drawLoop).observe(part('loop'));
  })
  .catch((error) => { root.hidden = false; root.textContent = `${root.dataset.failed} ${error.message}`; });
