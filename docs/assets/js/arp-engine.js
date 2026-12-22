// The arpeggiator in the browser: the same C++ core as the plug-in, compiled to
// WebAssembly (web/ in the repository). No audio and no page in here.

export function createArp(wasmBytes) {
  return WebAssembly.instantiate(wasmBytes, {}).then(({ instance }) => new Arp(instance.exports));
}

class Arp {
  constructor(exports) {
    this.ex = exports;
    exports._initialize();
    this.memory = exports.memory.buffer; // never grows
    this.params = Array.from({ length: exports.ta_param_count() }, (_, index) => ({
      index,
      id: this.#text(exports.ta_param_id(index)),
      choices: this.#text(exports.ta_param_choices(index)).split('|').filter(Boolean),
      min: exports.ta_param_min(index), max: exports.ta_param_max(index), def: exports.ta_param_default(index),
    }));
    this.byId = Object.fromEntries(this.params.map((p) => [p.id, p]));
    this.values = Object.fromEntries(this.params.map((p) => [p.id, p.def]));
  }

  set(id, value) {
    const p = this.byId[id];
    this.values[id] = Math.min(p.max, Math.max(p.min, value));
    this.ex.ta_set(p.index, this.values[id]);
  }

  /** Back to the first phrase with no keys held; the settings stay. */
  reset(sampleRate) {
    this.ex.ta_reset(sampleRate);
    for (const id in this.values) this.set(id, this.values[id]);
  }

  /** Press or release a key; heard at the start of the next process(). */
  key(note, down) { this.ex.ta_key(note, down ? 1 : 0); }

  /** Plays `samples` samples from beat `ppq`: [{sample, on, note, velocity}], velocity 0..1. */
  process(ppq, bpm, samples) {
    return this.#rows(this.ex.ta_process(ppq, bpm, samples), 4).map(([sample, status, note, velocity]) =>
      ({ sample, status, on: (status & 0xf0) === 0x90 && velocity > 0, note, velocity: velocity / 127 }));
  }

  /** The note being played, as its phrase and its place in it. */
  get played() { return { phrase: this.ex.ta_played_phrase(), note: this.ex.ta_played_note() }; }

  /** Everything played before it repeats, on a chord (12-bit mask) whose lowest note is `lowest`. */
  loop(chordPcs, lowest) {
    const notes = this.#rows(this.ex.ta_loop(chordPcs, lowest), 6).map(([phrase, note, at, steps, m, t]) => ({ phrase, note, at, steps, m, t }));
    return { notes, steps: this.ex.ta_loop_steps() };
  }

  /** The phrases of a shape: each a list of scale steps from the home note. */
  shape(process, modes, length) {
    const phrases = [];
    for (const [k, , offset] of this.#rows(this.ex.ta_shape(process, modes, length), 3)) (phrases[k] ??= []).push(offset);
    return phrases;
  }
  shapeName(process, modes) { return this.#text(this.ex.ta_shape_name(process, modes)); }
  namedShapes() { return this.#rows(this.ex.ta_named_shapes(), 2); }
  tNote(m, chordPcs, side, position, j) { return this.ex.ta_t_note(m, chordPcs, side, position, j); }
  scaleNote(root, type, index) { return this.ex.ta_scale_note(root, type, index); }

  #rows(count, width) {
    const list = new Int32Array(this.memory, this.ex.ta_data(), count * width);
    return Array.from({ length: count }, (_, i) => Array.from(list.subarray(i * width, (i + 1) * width)));
  }
  #text(pointer) {
    const bytes = new Uint8Array(this.memory);
    let s = '';
    while (bytes[pointer]) s += String.fromCharCode(bytes[pointer++]);
    return s;
  }
}
