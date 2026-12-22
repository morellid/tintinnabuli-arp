# Tintinnabuli Arp

A real-time arpeggiator that plays [tintinnabuli](https://en.wikipedia.org/wiki/Tintinnabuli):
hold a chord and it becomes the **T voice** (the "bells"); pick a scale and the
**M voice** walks it stepwise in phrases, Pärt-style, around the lowest held
note. Every M note gets its T note: the nearest chord tone above or below,
never the unison.

Website, guide and audio examples: <https://morellid.github.io/tintinnabuli-arp/>

It outputs MIDI only, so it plays any instrument (Resonant Synth, a piano, a
sampler).

## How it plays

- **Phrases.** The M voice plays phrases whose lengths follow a process:
  additive 1, 2, …, n; subtractive n, …, 1; arch 1 … n … 1; or fixed (n
  phrases of n notes). The process loops for as long as the chord is held.
- **Modes** (Hillier's four M-voice motions), cycled phrase by phrase:
  1 up from the centre, 2 down to it from above, 3 down from it, 4 up to it
  from below.
- **Centre** is the lowest held note, snapped to the scale, shifted by
  *M octave*. It follows a chord change only at the start of a phrase, so a
  phrase is never bent mid-way; the T voice follows the new chord at once.
- **T voice**: superior (above), inferior (below) or alternating, 1st or 2nd
  chord tone away, with its own octave shift. The held chord can be any set of
  notes, not only a triad.
- **Rhythm**: one M note per step, synced to the host grid. The last note of a
  phrase can last two steps (*Long final*), and *Breath* adds rest steps after
  each phrase. With the transport stopped it keeps running at the host tempo.
- **Latch** keeps the chord after you release the keys; the next chord played
  from silence replaces it. Without latch, a chord played from silence starts
  again from the first phrase.

## The window

Every option is drawn as its outcome, by the same rules that play it: the whole
loop on top, then cards for the shape of the melody (*Process* and *M modes* as
one choice: ten named shapes, or all 36), where the T voice answers, the two
voices, the scale on a keyboard, and the rhythm.

## Parameters

| Parameter | Values |
| --- | --- |
| Scale root, Scale | C…B; major, natural minor, dorian, phrygian, lydian, mixolydian, locrian, harmonic minor, melodic minor |
| Step, Gate | 1/2 … 1/32 with triplets; note length as a fraction of the step |
| Process, Length | additive, subtractive, arch, fixed; n = 1…12 |
| M modes | 1, 2, 3, 4, 1-3, 2-4, 1-2, 4-3, 1-2-3-4 |
| Long final, Breath | on/off; 0…8 rest steps |
| T side, T position, T octave | superior / inferior / alternating; 1st / 2nd; −2…+2 |
| M octave | −3…+3 |
| M voice, T voice | on/off each |
| M velocity, T velocity | 1…127 |
| M channel, T channel | 1…16 (send M and T to different instruments) |
| Latch, Pass chord | keep the chord; also forward the held chord |

Controllers (sustain pedal, pitch bend, …) are always passed through.

## Using it in Ableton Live

VST3 has no MIDI-effect category, so the plugin loads as an instrument that
outputs silence and MIDI.

1. Track A (MIDI): insert **Tintinnabuli Arp**. Play or draw the chord here.
2. Track B (MIDI): insert your instrument. Set **MIDI From** to track A and,
   in the second menu, to **Tintinnabuli Arp**. Set Monitor to **In**.
3. To send M and T to different instruments, give them different *M channel*
   and *T channel* and split the channels on the receiving side (not yet
   tried in Live).

## Building

```sh
cmake -S . -B build -DTINTI_PLUGIN=ON      # downloads JUCE 8.0.15
cmake --build build -j8
ctest --test-dir build --output-on-failure
```

macOS builds a universal (arm64 + x86_64) binary. `-DTINTI_COPY_PLUGIN=ON`
installs the VST3 into `~/Library/Audio/Plug-Ins/VST3`.

Without `TINTI_PLUGIN`, only the core, the tests and `tinti-render` build (no
JUCE). `tinti-render` writes what the arpeggiator plays to a MIDI file:

```sh
build/render/tinti-render --chord 57,60,64 --bars 8 --bpm 72 \
  --set scale_root=9 --set scale_type=1 --set t_channel=2 --out a.mid
```

### The playable version on the site

`web/` compiles the core to WebAssembly with Emscripten 7.0.5. Pages doesn't
compile it, so the result is committed in `docs/assets/arp/`:

```sh
emcmake cmake -S . -B build-web && cmake --build build-web
node web/test/parity.mjs build-web/web/tinti.wasm build/render/tinti-render
web/sync-site.sh
```

## Licence

MIT, except [plugin/](plugin/), which links JUCE and is AGPLv3. See
[LICENSE](LICENSE).
