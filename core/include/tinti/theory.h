#pragma once

// Pitch rules of tintinnabuli, on MIDI notes. Pure functions, no state.

#include <array>
#include <cstdint>
#include <vector>

namespace tinti {

// A diatonic (or any 7-note) scale: root pitch class and the semitones of its degrees.
struct Scale {
    int root = 0;                // 0 = C
    std::array<int, 7> steps{};  // ascending, within one octave, steps[0] == 0

    static Scale ofType(int root, int type); // type = ScaleType choice index
    static constexpr int size() { return 7; }
    // MIDI note of scale index i (index 0 = root in MIDI octave -1, i.e. note `root`).
    int note(int index) const;
    // Highest scale index whose note is <= midi (snaps down to the scale).
    int indexAtOrBelow(int midi) const;
};

// Hillier's M-voice modes: 1 up from the centre, 2 down to it from above,
// 3 down from it, 4 up to it from below.
enum class Mode { Up = 1, DownTo = 2, Down = 3, UpTo = 4 };

// Offset in scale steps from the centre of note j of a phrase of `length` notes.
int mOffset(Mode mode, int length, int j);

// Phrase lengths of a process (Process choice index) with parameter n:
// additive 1..n, subtractive n..1, arch 1..n..1, fixed n phrases of n.
std::vector<int> phraseLengths(int process, int n);
// The same without allocating: number of phrases, and length of phrase k.
int phraseCount(int process, int n);
int phraseLength(int process, int n, int k);

// Mode cycles, in the order of the Modes choice.
const std::vector<Mode>& modeCycle(int choice);

enum class TSide { Superior = 0, Inferior = 1, Alternating = 2 };

// The T note for M note `m`: the `position`-th (1 or 2) note of the chord above
// or below m, never the unison. `chordPcs` is a 12-bit pitch-class mask; `j` is
// the note's place in its phrase (alternating: superior on even j). Returns -1
// if the chord is empty.
int tNote(int m, std::uint16_t chordPcs, TSide side, int position, int j);

} // namespace tinti
