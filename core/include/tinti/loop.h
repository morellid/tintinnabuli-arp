#pragma once

// The whole loop the arpeggiator plays for a set of parameters and a chord, as
// data: what the plug-in's window draws. Allocates: not for the audio thread.

#include "tinti/params.h"

#include <array>
#include <cstdint>
#include <vector>

namespace tinti {

using ParamValues = std::array<float, static_cast<std::size_t>(Param::Count)>;

struct LoopNote {
    int phrase, note;  // place in the loop
    int at, steps;     // start and length, in steps
    int m, t;          // MIDI notes; -1 for a T voice without a chord
};

struct Loop {
    std::vector<LoopNote> notes;
    int steps = 0; // length of the loop, breaths included
};

// Both voices are listed whether they are switched on or not.
Loop loopFor(const ParamValues& values, std::uint16_t chordPcs, int lowestNote);

} // namespace tinti
