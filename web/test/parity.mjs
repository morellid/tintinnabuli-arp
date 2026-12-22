// The WebAssembly arpeggiator, driven through the site's own arp-engine.js, must
// play the notes the native core writes with tinti-render.
//
//   node web/test/parity.mjs docs/assets/arp/tinti.wasm build/render/tinti-render
import { execFileSync } from 'node:child_process';
import { mkdtempSync, readFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { createArp } from '../../docs/assets/js/arp-engine.js';

const [wasm, render] = process.argv.slice(2);
const bytes = readFileSync(wasm);
const SR = 48000, BLOCK = 512, PPQN = 480;

const probe = await createArp(bytes);
const cases = [];
for (let process = 0; process < 4; ++process) // every shape
  for (let modes = 0; modes < 9; ++modes) cases.push({ chords: [[57, 60, 64]], bars: 8, bpm: 72, set: { process, modes } });
for (const p of probe.params) // every parameter at both ends
  for (const value of [p.min, p.max]) cases.push({ chords: [[57, 60, 64]], bars: 8, bpm: 72, set: { [p.id]: value } });
for (const e of JSON.parse(readFileSync(new URL('../../examples/examples.json', import.meta.url))).examples)
  cases.push({ chords: e.chords, bars: e.bars, bpm: e.bpm, set: e.arp });

const dir = mkdtempSync(join(tmpdir(), 'tinti-'));
let notes = 0;
for (const c of cases) {
  const file = join(dir, 'a.mid');
  execFileSync(render, [...c.chords.flatMap((k) => ['--chord', k.join(',')]), '--bars', c.bars, '--bpm', c.bpm,
    ...Object.entries(c.set).flatMap(([id, v]) => ['--set', `${id}=${v}`]), '--out', file].map(String));
  const native = readTrack(readFileSync(file));
  const web = await play(c);
  // tinti-render ends by releasing everything, which the page does in its own way: compare up to there.
  const end = Math.round(c.bars * 4 * PPQN) - 1;
  const cut = (list) => list.filter((e) => e[0] < end).map(String);
  const a = cut(native), b = cut(web);
  const at = a.findIndex((e, i) => e !== b[i]);
  if (a.length !== b.length || at >= 0) {
    console.error(`different: ${JSON.stringify(c)}\n  events ${a.length} native, ${b.length} web; first at ${at}: ${a[at]} / ${b[at]}`);
    process.exit(1);
  }
  notes += a.length;
}
if (notes < 1000) throw new Error('too few events compared');
console.log(`${cases.length} settings, ${notes} MIDI events: identical`);

// The same calls, in the same order, as render/main.cpp.
async function play({ chords, bars, bpm, set }) {
  const arp = await createArp(bytes);
  arp.reset(SR);
  for (const id in set) arp.set(id, set[id]);
  const events = [];
  const beats = bars / chords.length * 4;
  let current = 0;
  chords[0].forEach((n) => arp.key(n, true));
  for (let b = 0; b < Math.floor(bars * 4 * 60 / bpm * SR / BLOCK) + 1; ++b) {
    const ppq = b * BLOCK * bpm / 60 / SR, due = Math.floor((ppq + 1e-9) / beats) % chords.length;
    if (due !== current) {
      chords[due].forEach((n) => arp.key(n, true));
      chords[current].filter((n) => !chords[due].includes(n)).forEach((n) => arp.key(n, false));
      current = due;
    }
    for (const e of arp.process(ppq, bpm, BLOCK))
      events.push([Math.round((ppq + e.sample * bpm / 60 / SR) * PPQN), e.status, e.note, Math.round(e.velocity * 127)]);
  }
  return events;
}

function readTrack(file) {
  const events = [];
  let i = 22, tick = 0;
  while (i < file.length) {
    let delta = 0, byte;
    do { byte = file[i++]; delta = delta * 128 + (byte & 127); } while (byte & 128);
    tick += delta;
    if (file[i] === 0xff) { i += 3 + file[i + 2]; continue; }
    events.push([tick, file[i], file[i + 1], file[i + 2]]);
    i += 3;
  }
  return events;
}
