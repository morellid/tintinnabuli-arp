#include "tinti/params.h"
#include "tinti/theory.h"

#include <doctest/doctest.h>

using namespace tinti;

namespace {
constexpr std::uint16_t pcs(std::initializer_list<int> l) {
    std::uint16_t m = 0;
    for (int p : l) m = static_cast<std::uint16_t>(m | (1u << (p % 12)));
    return m;
}
} // namespace

TEST_CASE("scale notes and snapping") {
    const Scale aMinor = Scale::ofType(9, 1);
    const int a3 = aMinor.indexAtOrBelow(57);
    CHECK(aMinor.note(a3) == 57);
    CHECK(aMinor.note(a3 + 1) == 59);  // B3
    CHECK(aMinor.note(a3 + 2) == 60);  // C4
    CHECK(aMinor.note(a3 - 1) == 55);  // G3
    CHECK(aMinor.note(a3 + 7) == 69);  // A4
    CHECK(aMinor.note(aMinor.indexAtOrBelow(58)) == 57); // Bb snaps down to A
    const Scale cMajor = Scale::ofType(0, 0);
    CHECK(cMajor.note(cMajor.indexAtOrBelow(-1)) == -1); // B below MIDI 0: negative indices work
    CHECK(cMajor.note(cMajor.indexAtOrBelow(0)) == 0);
}

TEST_CASE("M-voice modes") {
    // length 4: 1 up from the centre, 2 down to it, 3 down from it, 4 up to it
    CHECK(mOffset(Mode::Up, 4, 0) == 0);
    CHECK(mOffset(Mode::Up, 4, 3) == 3);
    CHECK(mOffset(Mode::DownTo, 4, 0) == 3);
    CHECK(mOffset(Mode::DownTo, 4, 3) == 0);
    CHECK(mOffset(Mode::Down, 4, 3) == -3);
    CHECK(mOffset(Mode::UpTo, 4, 0) == -3);
    CHECK(mOffset(Mode::UpTo, 4, 3) == 0);
}

TEST_CASE("processes") {
    CHECK(phraseLengths(0, 3) == std::vector<int>{1, 2, 3});
    CHECK(phraseLengths(1, 3) == std::vector<int>{3, 2, 1});
    CHECK(phraseLengths(2, 3) == std::vector<int>{1, 2, 3, 2, 1});
    CHECK(phraseLengths(3, 3) == std::vector<int>{3, 3, 3});
    CHECK(phraseLength(2, 3, 8) == 2); // wraps: 1 2 3 2 1 | 1 2 3 [2]
}

TEST_CASE("T voice: nearest chord tone, never the unison") {
    const auto am = pcs({9, 0, 4});
    CHECK(tNote(71, am, TSide::Superior, 1, 0) == 72); // B4 -> C5
    CHECK(tNote(71, am, TSide::Inferior, 1, 0) == 69); // B4 -> A4
    CHECK(tNote(71, am, TSide::Superior, 2, 0) == 76); // B4 -> E5
    CHECK(tNote(72, am, TSide::Superior, 1, 0) == 76); // C5 is in the chord: next one up
    CHECK(tNote(72, am, TSide::Inferior, 1, 0) == 69);
    CHECK(tNote(71, am, TSide::Alternating, 1, 0) == 72);
    CHECK(tNote(71, am, TSide::Alternating, 1, 1) == 69);
    CHECK(tNote(60, pcs({0}), TSide::Superior, 1, 0) == 72); // one-note chord: its octave
    CHECK(tNote(60, 0, TSide::Superior, 1, 0) == -1);
}

TEST_CASE("parameter table") {
    CHECK(paramFromId("t_side") == Param::TSide);
    CHECK(paramFromId("nope") == Param::Count);
    for (const auto& s : kParams) {
        CHECK(s.def >= s.min);
        CHECK(s.def <= s.max);
        if (s.kind == Kind::Choice) {
            int bars = 0;
            for (char c : s.choices) bars += c == '|';
            CHECK(bars == static_cast<int>(s.max)); // one label per choice
        }
    }
    CHECK(divisionBeats(2) == doctest::Approx(0.5));
}
