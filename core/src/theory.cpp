#include "tinti/theory.h"

#include <array>

namespace tinti {

namespace {
int floorDiv(int a, int b) { return (a >= 0) ? a / b : -((-a + b - 1) / b); }
int mod(int a, int b) { return ((a % b) + b) % b; }
} // namespace

Scale Scale::ofType(int root, int type) {
    // Same order as the "scale_type" choices.
    static constexpr std::array<std::array<int, 7>, 9> kTypes = {{
        {0, 2, 4, 5, 7, 9, 11}, // major
        {0, 2, 3, 5, 7, 8, 10}, // natural minor
        {0, 2, 3, 5, 7, 9, 10}, // dorian
        {0, 1, 3, 5, 7, 8, 10}, // phrygian
        {0, 2, 4, 6, 7, 9, 11}, // lydian
        {0, 2, 4, 5, 7, 9, 10}, // mixolydian
        {0, 1, 3, 5, 6, 8, 10}, // locrian
        {0, 2, 3, 5, 7, 8, 11}, // harmonic minor
        {0, 2, 3, 5, 7, 9, 11}, // melodic minor (ascending form)
    }};
    Scale s;
    s.root = mod(root, 12);
    s.steps = kTypes[static_cast<std::size_t>(type >= 0 && type < static_cast<int>(kTypes.size()) ? type : 0)];
    return s;
}

int Scale::note(int index) const {
    const int n = size();
    return root + 12 * floorDiv(index, n) + steps[static_cast<std::size_t>(mod(index, n))];
}

int Scale::indexAtOrBelow(int midi) const {
    const int n = size();
    int i = floorDiv(midi - root, 12) * n; // index of the root at or below midi
    while (note(i + 1) <= midi) ++i;
    while (note(i) > midi) --i;
    return i;
}

int mOffset(Mode mode, int length, int j) {
    switch (mode) {
        case Mode::Up: return j;
        case Mode::DownTo: return length - 1 - j;
        case Mode::Down: return -j;
        case Mode::UpTo: return -(length - 1) + j;
    }
    return 0;
}

int phraseCount(int process, int n) {
    if (n < 1) n = 1;
    return process == 2 ? 2 * n - 1 : n;
}

int phraseLength(int process, int n, int k) {
    if (n < 1) n = 1;
    k = mod(k, phraseCount(process, n));
    switch (process) {
        case 1: return n - k;                    // subtractive n..1
        case 2: return k < n ? k + 1 : 2 * n - 1 - k; // arch 1..n..1
        case 3: return n;                        // fixed
        default: return k + 1;                   // additive 1..n
    }
}

std::vector<int> phraseLengths(int process, int n) {
    std::vector<int> v;
    for (int k = 0; k < phraseCount(process, n); ++k) v.push_back(phraseLength(process, n, k));
    return v;
}

const std::vector<Mode>& modeCycle(int choice) {
    using M = Mode;
    static const std::vector<std::vector<Mode>> kCycles = {
        {M::Up}, {M::DownTo}, {M::Down}, {M::UpTo},
        {M::Up, M::Down}, {M::DownTo, M::UpTo}, {M::Up, M::DownTo}, {M::UpTo, M::Down},
        {M::Up, M::DownTo, M::Down, M::UpTo},
    };
    return kCycles[static_cast<std::size_t>(choice >= 0 && choice < static_cast<int>(kCycles.size()) ? choice : 0)];
}

int tNote(int m, std::uint16_t chordPcs, TSide side, int position, int j) {
    if ((chordPcs & 0xFFF) == 0) return -1;
    const bool up = side == TSide::Superior || (side == TSide::Alternating && j % 2 == 0);
    const int dir = up ? 1 : -1;
    if (position < 1) position = 1;
    int i = m;
    for (int found = 0; found < position;) {
        i += dir;
        if (chordPcs & (1u << mod(i, 12))) ++found;
    }
    return i;
}

} // namespace tinti
