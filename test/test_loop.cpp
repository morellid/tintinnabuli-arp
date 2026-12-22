#include "tinti/arp.h"
#include "tinti/loop.h"
#include "tinti/shapes.h"

#include <doctest/doctest.h>

#include <set>
#include <vector>

using namespace tinti;

TEST_CASE("the drawn loop is what the arpeggiator plays, for every shape and T voice") {
    constexpr double kSr = 48000, kBpm = 120;
    for (int process = 0; process < 4; ++process)
        for (int modes = 0; modes < 9; ++modes)
            for (int t = 0; t < 6; ++t) {
                ParamValues values{};
                for (std::size_t i = 0; i < kParams.size(); ++i) values[i] = kParams[i].def;
                const auto set = [&](Param p, int v) { values[static_cast<std::size_t>(p)] = static_cast<float>(v); };
                set(Param::Process, process);
                set(Param::Modes, modes);
                set(Param::TSide, t % 3);
                set(Param::TPosition, t / 3);
                set(Param::TOctave, 1);
                set(Param::MOctave, 1);
                set(Param::TChannel, 2);
                set(Param::Breath, t % 3);
                set(Param::LongFinal, t % 2);

                Arp arp;
                for (std::size_t i = 0; i < kParams.size(); ++i) arp.setParam(static_cast<Param>(i), values[i]);
                arp.prepare(kSr);
                const Loop loop = loopFor(values, (1u << 9) | (1u << 0) | (1u << 4), 57);

                // One block per step (an eighth note), so the step of each note is its block.
                const int block = static_cast<int>(kSr * 60 / kBpm / 2);
                const std::array<Midi, 3> chord{{{0, 0x90, 57, 100}, {0, 0x90, 60, 100}, {0, 0x90, 64, 100}}};
                MidiOut out;
                std::size_t next = 0;
                for (int step = 0; step < loop.steps; ++step) {
                    out.clear();
                    arp.process({true, step * 0.5, kBpm}, block, chord.data(), step == 0 ? 3 : 0, out);
                    int m = -1, bell = -1;
                    for (int e = 0; e < out.size; ++e) {
                        const auto& ev = out.events[static_cast<std::size_t>(e)];
                        if ((ev.status & 0xF0) == 0x90) ((ev.status & 0x0F) == 0 ? m : bell) = ev.data1;
                    }
                    if (next < loop.notes.size() && loop.notes[next].at == step) {
                        const auto& n = loop.notes[next++];
                        REQUIRE(m == n.m);
                        REQUIRE(bell == n.t);
                        REQUIRE(arp.playedPhrase() == n.phrase);
                        REQUIRE(arp.playedNote() == n.note);
                    } else {
                        REQUIRE(m == -1);
                    }
                }
                REQUIRE(next == loop.notes.size());
            }
}

TEST_CASE("every combination has its own name, ten of them the named shapes") {
    std::set<std::string> names;
    for (int process = 0; process < 4; ++process)
        for (int modes = 0; modes < 9; ++modes) names.insert(shapeName(process, modes));
    CHECK(names.size() == 36);
    for (const auto& s : kShapes) CHECK(names.count(std::string(s.name)) == 1);
}
