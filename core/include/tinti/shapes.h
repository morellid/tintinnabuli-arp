#pragma once

// The shape of the melody as one choice: phrase lengths (Process) and motion
// (Modes) together. Ten named shapes come first in the plug-in's window; every
// other combination stays reachable. Names are shared with the Tintinnabuli
// page of process-music (shapes.ts): change them in both.

#include <array>
#include <string>
#include <string_view>

namespace tinti {

struct Shape {
    std::string_view name;
    int process, modes; // choice indices of "process" and "modes"
};

inline constexpr std::array<Shape, 10> kShapes{{
    {"opening up", 0, 0},
    {"opening both ways", 0, 4},
    {"reaching home", 0, 3},
    {"settling", 1, 1},
    {"closing in", 1, 4},
    {"swell up", 2, 0},
    {"swell both ways", 2, 4},
    {"hills", 3, 6},
    {"valleys", 3, 7},
    {"waves", 3, 8},
}};

inline constexpr std::array<std::string_view, 4> kLengthNames{{"grow", "shrink", "swell", "stay"}};
inline constexpr std::array<std::string_view, 9> kWalkNames{{
    "climb", "fall home", "sink", "rise home", "climb, sink", "fall, rise", "peak", "valley", "all four"}};

// The name of any combination: one of the ten, or its two halves.
std::string shapeName(int process, int modes);

} // namespace tinti
