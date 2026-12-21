#pragma once

// The one table of controls. The plugin and the render CLI are generated from it.
// IDs are persisted by hosts (Live Sets): never rename or reuse one, and only
// append to a choice list.

#include <array>
#include <cstddef>
#include <string_view>

namespace tinti {

enum class Param : std::size_t {
    ScaleRoot,    // tonic of the M-voice scale, C..B
    ScaleType,    // mode of the M-voice scale
    Division,     // length of one step (one M note)
    Gate,         // fraction of the step a note sounds
    Process,      // phrase lengths: additive, subtractive, arch, fixed
    Length,       // n of the process
    Modes,        // cycle of M-voice modes (Hillier 1..4), phrase by phrase
    LongFinal,    // the last note of each phrase lasts two steps
    Breath,       // rest steps after each phrase
    TSide,        // T note above, below, or alternating
    TPosition,    // 1st or 2nd chord tone away from the M note
    TOctave,      // T voice octave shift
    MOctave,      // M voice octave shift from the lowest held note
    MOn,          // play the M voice
    TOn,          // play the T voice
    MVelocity,
    TVelocity,
    MChannel,     // MIDI channel of the M voice
    TChannel,     // MIDI channel of the T voice
    Latch,        // keep the chord after the keys are released
    PassThrough,  // forward the held chord too
    Count
};

enum class Kind { Choice, Int, Bool, Float };

struct ParamSpec {
    std::string_view id;    // stable, persisted
    std::string_view name;  // shown to the user
    Kind kind;
    float min, max, def;    // for Choice: 0..choices-1
    std::string_view choices; // '|' separated, Choice only
};

inline constexpr std::array<ParamSpec, static_cast<std::size_t>(Param::Count)> kParams{{
    {"scale_root",   "Scale root",    Kind::Choice, 0, 11, 9, "C|C#|D|Eb|E|F|F#|G|Ab|A|Bb|B"},
    {"scale_type",   "Scale",         Kind::Choice, 0, 8, 1,
        "Major|Natural minor|Dorian|Phrygian|Lydian|Mixolydian|Locrian|Harmonic minor|Melodic minor"},
    {"division",     "Step",          Kind::Choice, 0, 7, 2, "1/2|1/4|1/8|1/8T|1/16|1/16T|1/32|1/4T"},
    {"gate",         "Gate",          Kind::Float, 0.05f, 1.0f, 0.95f, ""},
    {"process",      "Process",       Kind::Choice, 0, 3, 0, "Additive|Subtractive|Arch|Fixed"},
    {"length",       "Length",        Kind::Int, 1, 12, 4, ""},
    {"modes",        "M modes",       Kind::Choice, 0, 8, 4, "1|2|3|4|1-3|2-4|1-2|4-3|1-2-3-4"},
    {"long_final",   "Long final",    Kind::Bool, 0, 1, 1, ""},
    {"breath",       "Breath",        Kind::Int, 0, 8, 1, ""},
    {"t_side",       "T side",        Kind::Choice, 0, 2, 0, "Superior|Inferior|Alternating"},
    {"t_position",   "T position",    Kind::Choice, 0, 1, 0, "1st|2nd"},
    {"t_octave",     "T octave",      Kind::Int, -2, 2, 0, ""},
    {"m_octave",     "M octave",      Kind::Int, -3, 3, 0, ""},
    {"m_on",         "M voice",       Kind::Bool, 0, 1, 1, ""},
    {"t_on",         "T voice",       Kind::Bool, 0, 1, 1, ""},
    {"m_velocity",   "M velocity",    Kind::Int, 1, 127, 80, ""},
    {"t_velocity",   "T velocity",    Kind::Int, 1, 127, 64, ""},
    {"m_channel",    "M channel",     Kind::Int, 1, 16, 1, ""},
    {"t_channel",    "T channel",     Kind::Int, 1, 16, 1, ""},
    {"latch",        "Latch",         Kind::Bool, 0, 1, 0, ""},
    {"pass_through", "Pass chord",    Kind::Bool, 0, 1, 0, ""},
}};

constexpr const ParamSpec& spec(Param p) { return kParams[static_cast<std::size_t>(p)]; }

// Index of a parameter by its persisted id, or Param::Count if unknown.
Param paramFromId(std::string_view id);

// Step length in quarter notes for a Division choice.
double divisionBeats(int choice);

} // namespace tinti
