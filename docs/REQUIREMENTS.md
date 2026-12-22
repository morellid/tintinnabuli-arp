# Requirements

## Intent

Davide (2026-12-21): "a VST plugin, an arpeggiator that uses the tintinnabuli
rules, or a variation of them. The input is a chord (the T voice) and a scale,
and the plugin generates tintinnabuli in real time." The wider goal of the
project: Pärt's compositional language with C418's sound (Resonant Synth).

## Scope (v0.1)

- MIDI in (the held chord), MIDI out (M and T voices). No audio.
- VST3, for Ableton Live on macOS first; builds on Linux and Windows too.
- Rules: M voice stepwise in a 7-note scale, Hillier's modes 1-4 in cycles,
  additive / subtractive / arch / fixed phrase processes; T voice = the
  1st or 2nd chord tone above / below / alternating, never the unison.
- Real time: host-synced grid, chord changes heard immediately in T and at the
  next phrase in M.

## Window (v0.2)

Davide (2026-12-22): the options looked like "a 90s web site" form; they should
be readable at a glance, as pictures of the outcome. He chose cards, with phrase
lengths and M modes as one choice.

- The loop on top is `loopFor` (core), tested against what `Arp` plays.
- The ten shapes (`core/include/tinti/shapes.h`) share their names with the
  Tintinnabuli page of process-music. They were picked from drawings: to be
  reviewed by ear. All 36 combinations stay reachable, and no parameter changed.

## Playable on the site

Davide (2026-12-22) asked for a JS version on the site's home page, sounding
through Resonant Synth, so a visitor hears the arpeggiator without installing it.

- The notes, the loop and the cards come from `core/` compiled to WebAssembly
  (`web/`); JavaScript only draws and schedules. CI compares its notes with
  `tinti-render`.
- Resonant Synth is a vendored copy of its Web build (`docs/assets/synth/`),
  changed only in its own repository.
- Left out, because they need a DAW: MIDI channels, Latch, Pass chord. Added:
  chords of the scale, tempo, volume, three sounds.
- A new parameter or card in the plug-in's window goes here too.

## Variations from strict tintinnabuli (deliberate)

- The T pitch set is whatever chord is held, not only the tonic triad, and it
  can change while playing. Strict tintinnabuli keeps one triad for a piece.
- The process loops forever instead of ending; there is no closing chord.
- The M centre is the lowest held note, not the tonic of the scale.

## Open decisions (not approved)

- Mensuration canon (several M+T pairs at speeds 1:2:4, as in
  process-music): useful, adds voices; later.
- AU MIDI-effect build for Logic (needs a separate target).
- Whether the tintinnabuli theory becomes a shared library with
  process-music or Resonant Synth (only if a second consumer appears).

## Acceptance

- Unit tests of the rules and the timing (`ctest`), pluginval level 10 on
  the VST3.
- Davide plays it in Ableton through Resonant Synth and judges it by ear.
