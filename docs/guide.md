---
layout: doc
lang: en
ref: guide
title: Guide
lead: How to set up Tintinnabuli Arp, what every control does, and a few ways to start composing with it.
---

## The idea in one minute

Tintinnabuli is Arvo Pärt's technique: two voices that are one. The **M voice** (melody) walks by step through a scale. The **T voice** (from *tintinnabulum*, little bell) answers each M note with a tone of the triad. The two are often summed up as 1 + 1 = 1.

Tintinnabuli Arp plays that rule live. The chord you hold is the T voice's set of tones; the scale you choose is where the M voice walks. On every step of the host's grid it plays one M note and its T note.

## Ableton Live {#ableton-live}

VST3 has no MIDI-effect type, so the arpeggiator loads as an instrument that outputs silence and MIDI. You need two tracks:

1. **Track A** (MIDI): insert **Tintinnabuli Arp** (Plug-ins › VST3 › Controtempo). Play or draw your chord here.
2. **Track B** (MIDI): insert your instrument. In its *MIDI From* menus choose **Track A**, then **Tintinnabuli Arp**. Set *Monitor* to **In**.
3. Press play, or just hold a chord: with the transport stopped the arpeggiator keeps time at the set's tempo.

To give M and T different sounds, set *M channel* and *T channel* to different values, then use two instrument tracks that each listen to Track A on one channel. This last setup has not been tried in Live yet.

## The window {#window}

The window draws what each choice does, with the same rules that play it.

- **The loop** at the top is everything you will hear before it repeats: M notes in black, T notes in bronze, on the chord you hold. A line follows the note being played.
- **Shape of the melody** sets *Process* and *M modes* together: ten shapes to start from, or **All 36 shapes** for every combination.
- **Where the bell answers** sets *T side* and *T position*: above, below or both, near or far.
- **Voices** turns each voice on or off and sets its loudness, octave and MIDI channel.
- **Scale**: click a key for the root, use the arrows for the scale. Black dots are the scale, bronze dots the chord you hold.
- **One step**, **Note length** (*Gate*), **Long last note** (*Long final*), **Longest phrase** (*Length*) and **Breath** set the rhythm.

Drag the bottom right corner to resize it; the size is saved with your set.

## Controls {#controls}

These are the parameter names your DAW shows for automation.

| Control | What it does |
| --- | --- |
| **Scale root**, **Scale** | Where the M voice walks: major, natural minor, dorian, phrygian, lydian, mixolydian, locrian, harmonic minor, melodic minor. |
| **Step** | One M note per step: 1/2 to 1/32, with triplets. |
| **Gate** | How long each note lasts, as a fraction of the step. |
| **Process**, **Length** | The phrase lengths. Additive 1, 2, … n; subtractive n … 1; arch 1 … n … 1; fixed n phrases of n notes. |
| **M modes** | Hillier's four motions, cycled phrase by phrase: 1 up from the centre, 2 down to it from above, 3 down from it, 4 up to it from below. |
| **Long final** | The last note of each phrase lasts two steps. |
| **Breath** | Rest steps after each phrase. |
| **T side**, **T position** | Superior (above), inferior (below) or alternating; the 1st or 2nd chord tone away. Never the M note itself. |
| **T octave**, **M octave** | Shift each voice by octaves. |
| **M voice**, **T voice** | Turn either voice off to hear the other alone. |
| **M velocity**, **T velocity** | The loudness of each voice. |
| **M channel**, **T channel** | Send the voices to different instruments. |
| **Latch** | Keep the chord after you release the keys; the next chord played from silence replaces it. |
| **Pass chord** | Also send the held chord to the instrument. |

Controllers such as the sustain pedal and pitch bend always pass through.

## How the voices move {#voices}

- The **centre** of the M voice is the lowest note you hold, moved onto the scale and shifted by *M octave*. It follows a new chord only at the start of a phrase, so a phrase is never bent halfway.
- The **T voice** follows a new chord at once.
- A chord played from silence starts again from the first phrase. With *Latch* on, the process keeps going.
- The process loops for as long as the chord is held.

## Ways to start {#start}

- **One chord, a long time.** Hold a minor triad, additive process, length 5, modes 1-3. Let it run for a few minutes and listen to the phrases grow.
- **Bells below.** T side inferior, T octave −1, T velocity lower than M: the bells become a soft ground.
- **Chord changes.** Change chord every bar or two. The bells move at once, the melody at the next phrase: listen for the moment they meet again.
- **Two instruments.** M on a soft piano, T on a chime, through *M channel* and *T channel*.

## The command line {#cli}

`tinti-render` plays the arpeggiator offline into a MIDI file, using the same core as the plug-in:

```bash
tinti-render --chord 57,60,64 --bars 8 --bpm 72 \
  --set scale_root=9 --set scale_type=1 --set t_channel=2 --out a.mid
```

Repeat `--chord` for a progression (`--bars-per-chord` sets how long each lasts). `--set` takes any parameter id from [`params.h`]({{ site.repo }}/blob/main/core/include/tinti/params.h). The examples on the home page are made this way; the script is in [`examples/`]({{ site.repo }}/tree/main/examples).

## Credits {#credits}

{{ site.data.t.en.rule }}
