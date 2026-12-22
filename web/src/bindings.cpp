// C ABI over the core for the site's playable arpeggiator. One arpeggiator per
// WebAssembly instance. The page asks here for everything that follows a rule
// (notes, loop, cards), so nothing is written twice in JavaScript.

#include "tinti/arp.h"
#include "tinti/loop.h"
#include "tinti/shapes.h"
#include "tinti/theory.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

using namespace tinti;

namespace {
Arp arp;
MidiOut out;
std::array<Midi, 256> input;
int inputSize = 0;
std::vector<std::int32_t> data; // the last list asked for, read by the page through ta_data()
std::string text;

bool valid(int i) { return i >= 0 && i < static_cast<int>(Param::Count); }
const ParamSpec& specAt(int i) { return kParams[static_cast<std::size_t>(i)]; }
} // namespace

#define TA_EXPORT extern "C" __attribute__((used, visibility("default")))

TA_EXPORT const std::int32_t* ta_data() { return data.data(); }

// Parameters. The texts are string literals, so .data() is NUL-terminated.
TA_EXPORT int ta_param_count() { return static_cast<int>(Param::Count); }
TA_EXPORT const char* ta_param_id(int i) { return valid(i) ? specAt(i).id.data() : ""; }
TA_EXPORT const char* ta_param_choices(int i) { return valid(i) ? specAt(i).choices.data() : ""; }
TA_EXPORT float ta_param_min(int i) { return valid(i) ? specAt(i).min : 0.0f; }
TA_EXPORT float ta_param_max(int i) { return valid(i) ? specAt(i).max : 0.0f; }
TA_EXPORT float ta_param_default(int i) { return valid(i) ? specAt(i).def : 0.0f; }
TA_EXPORT void ta_set(int i, float v) { if (valid(i)) arp.setParam(static_cast<Param>(i), v); }

// Playing.
TA_EXPORT void ta_reset(double sampleRate) {
    arp = Arp();
    arp.prepare(sampleRate);
    inputSize = 0;
}
TA_EXPORT void ta_key(int note, int down) { // heard at the start of the next ta_process()
    if (inputSize == static_cast<int>(input.size()) || note < 0 || note > 127) return;
    input[static_cast<std::size_t>(inputSize++)] = {0, static_cast<std::uint8_t>(down ? 0x90 : 0x80), static_cast<std::uint8_t>(note),
                                                    static_cast<std::uint8_t>(down ? 90 : 0)};
}
// Runs `samples` samples from beat `ppq`; ta_data() then holds sample, status, data1, data2 of each event.
TA_EXPORT int ta_process(double ppq, double bpm, int samples) {
    if (samples < 1) return 0;
    out.clear();
    arp.process({true, ppq, bpm}, samples, input.data(), inputSize, out);
    inputSize = 0;
    data.clear();
    for (int k = 0; k < out.size; ++k) {
        const auto& e = out.events[static_cast<std::size_t>(k)];
        data.insert(data.end(), {e.sample, e.status, e.data1, e.data2});
    }
    return out.size;
}
TA_EXPORT int ta_played_phrase() { return arp.playedPhrase(); }
TA_EXPORT int ta_played_note() { return arp.playedNote(); }

// Pictures.
// The loop: phrase, note, at, steps, m, t of each note; its length in steps is ta_loop_steps().
namespace { int loopSteps = 0; }
TA_EXPORT int ta_loop(int chordPcs, int lowest) {
    ParamValues values{};
    for (std::size_t i = 0; i < values.size(); ++i) values[i] = arp.param(static_cast<Param>(i));
    const Loop loop = loopFor(values, static_cast<std::uint16_t>(chordPcs), lowest);
    loopSteps = loop.steps;
    data.clear();
    for (const auto& n : loop.notes) data.insert(data.end(), {n.phrase, n.note, n.at, n.steps, n.m, n.t});
    return static_cast<int>(loop.notes.size());
}
TA_EXPORT int ta_loop_steps() { return loopSteps; }

// A shape with phrases of up to `length` notes: phrase, note, scale steps from home.
TA_EXPORT int ta_shape(int process, int modes, int length) {
    const auto& cycle = modeCycle(modes);
    data.clear();
    for (int k = 0; k < phraseCount(process, length); ++k) {
        const int n = phraseLength(process, length, k);
        for (int j = 0; j < n; ++j) data.insert(data.end(), {k, j, mOffset(cycle[static_cast<std::size_t>(k) % cycle.size()], n, j)});
    }
    return static_cast<int>(data.size() / 3);
}
TA_EXPORT const char* ta_shape_name(int process, int modes) { text = shapeName(process, modes); return text.c_str(); }
// The named shapes: process, modes of each.
TA_EXPORT int ta_named_shapes() {
    data.clear();
    for (const auto& s : kShapes) data.insert(data.end(), {s.process, s.modes});
    return static_cast<int>(kShapes.size());
}
TA_EXPORT int ta_t_note(int m, int chordPcs, int side, int position, int j) {
    return tNote(m, static_cast<std::uint16_t>(chordPcs), static_cast<TSide>(side), position, j);
}
TA_EXPORT int ta_scale_note(int root, int type, int index) { return Scale::ofType(root, type).note(index); }
