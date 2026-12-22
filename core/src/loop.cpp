#include "tinti/loop.h"

#include "tinti/shapes.h"
#include "tinti/theory.h"

#include <cmath>

namespace tinti {

Loop loopFor(const ParamValues& values, std::uint16_t chordPcs, int lowestNote) {
    const auto at = [&](Param p) { return static_cast<int>(std::lround(values[static_cast<std::size_t>(p)])); };
    const Scale scale = Scale::ofType(at(Param::ScaleRoot), at(Param::ScaleType));
    const int centre = scale.indexAtOrBelow(lowestNote) + at(Param::MOctave) * Scale::size();
    const int process = at(Param::Process), n = at(Param::Length);
    const auto& cycle = modeCycle(at(Param::Modes));

    Loop loop;
    for (int phrase = 0; phrase < phraseCount(process, n); ++phrase) {
        const int length = phraseLength(process, n, phrase);
        const Mode mode = cycle[static_cast<std::size_t>(phrase) % cycle.size()];
        for (int j = 0; j < length; ++j) {
            const int m = scale.note(centre + mOffset(mode, length, j));
            const int t = tNote(m, chordPcs, static_cast<TSide>(at(Param::TSide)), at(Param::TPosition) + 1, j);
            const int steps = j == length - 1 && at(Param::LongFinal) != 0 ? 2 : 1;
            loop.notes.push_back({phrase, j, loop.steps, steps, m, t < 0 ? -1 : t + 12 * at(Param::TOctave)});
            loop.steps += steps;
        }
        loop.steps += at(Param::Breath);
    }
    return loop;
}

std::string shapeName(int process, int modes) {
    for (const auto& s : kShapes)
        if (s.process == process && s.modes == modes) return std::string(s.name);
    return std::string(kLengthNames[static_cast<std::size_t>(process)]) + ": " + std::string(kWalkNames[static_cast<std::size_t>(modes)]);
}

} // namespace tinti
