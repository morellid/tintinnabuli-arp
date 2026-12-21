#include "tinti/arp.h"

#include <doctest/doctest.h>

#include <map>
#include <vector>

using namespace tinti;

namespace {

struct Note { double ppq; int channel; int note; int velocity; };

struct Run {
    std::vector<Note> ons;
    std::vector<Note> offs;
    int unmatched = 0; // note-offs without a sounding note
    std::map<std::pair<int, int>, int> sounding;
};

constexpr double kSr = 48000, kBpm = 120;

// Plays `beats` with the transport running; `in` events at absolute samples.
Run play(Arp& arp, double beats, std::vector<std::pair<long, Midi>> in, int block = 512, double startPpq = 0,
         Run run = {}) {
    arp.prepare(kSr);
    const long total = static_cast<long>(beats * 60.0 / kBpm * kSr);
    MidiOut out;
    for (long pos = 0; pos < total; pos += block) {
        std::vector<Midi> blockIn;
        for (auto& [at, m] : in)
            if (at >= pos && at < pos + block) blockIn.push_back({static_cast<int>(at - pos), m.status, m.data1, m.data2});
        const double ppq = startPpq + pos * kBpm / 60.0 / kSr;
        out.clear();
        arp.process({true, ppq, kBpm}, block, blockIn.data(), static_cast<int>(blockIn.size()), out);
        for (int e = 0; e < out.size; ++e) {
            const auto& m = out.events[static_cast<std::size_t>(e)];
            const Note n{ppq + m.sample * kBpm / 60.0 / kSr, m.status & 0x0F, m.data1, m.data2};
            const auto key = std::make_pair(n.channel, n.note);
            if ((m.status & 0xF0) == 0x90) { run.ons.push_back(n); ++run.sounding[key]; }
            if ((m.status & 0xF0) == 0x80) {
                run.offs.push_back(n);
                if (run.sounding[key] > 0) --run.sounding[key]; else ++run.unmatched;
            }
        }
    }
    return run;
}

Midi on(int n) { return {0, 0x90, static_cast<std::uint8_t>(n), 100}; }
Midi off(int n) { return {0, 0x80, static_cast<std::uint8_t>(n), 0}; }

std::vector<std::pair<long, Midi>> chordAt(long at, std::initializer_list<int> notes) {
    std::vector<std::pair<long, Midi>> v;
    for (int n : notes) v.push_back({at, on(n)});
    return v;
}

void setDefaults(Arp& arp) {
    arp.setParam(Param::ScaleRoot, 9);  // A
    arp.setParam(Param::ScaleType, 1);  // natural minor
    arp.setParam(Param::Division, 2);   // 1/8
    arp.setParam(Param::Process, 0);    // additive
    arp.setParam(Param::Length, 4);
    arp.setParam(Param::Modes, 4);      // 1-3
    arp.setParam(Param::LongFinal, 1);
    arp.setParam(Param::Breath, 1);
}

std::vector<int> notesOn(const Run& r, int channel) {
    std::vector<int> v;
    for (auto& n : r.ons) if (n.channel == channel) v.push_back(n.note);
    return v;
}

} // namespace

TEST_CASE("additive process in A minor over an A minor chord") {
    Arp arp;
    setDefaults(arp);
    arp.setParam(Param::TChannel, 2);
    const Run r = play(arp, 16, chordAt(0, {57, 60, 64}));
    // Phrases 1, 2, 3, 4 notes; modes alternate 1 (up from A3) and 3 (down from A3).
    const std::vector<int> m = {57, 57, 55, 57, 59, 60, 57, 55, 53, 52};
    const auto gotM = notesOn(r, 0);
    REQUIRE(gotM.size() >= m.size());
    CHECK(std::vector<int>(gotM.begin(), gotM.begin() + static_cast<long>(m.size())) == m);
    // T superior 1st: the next chord tone above each M note.
    const std::vector<int> t = {60, 60, 57, 60, 60, 64, 60, 57, 57, 57};
    const auto gotT = notesOn(r, 1);
    CHECK(std::vector<int>(gotT.begin(), gotT.begin() + static_cast<long>(t.size())) == t);

    // Timing on the 1/8 grid: long final (2 steps) + 1 breath step after each phrase.
    std::vector<double> ppqM;
    for (auto& n : r.ons) if (n.channel == 0) ppqM.push_back(n.ppq);
    CHECK(ppqM[0] == doctest::Approx(0.0));
    CHECK(ppqM[1] == doctest::Approx(1.5));
    CHECK(ppqM[2] == doctest::Approx(2.0));
    CHECK(ppqM[3] == doctest::Approx(3.5));
    CHECK(ppqM[6] == doctest::Approx(6.0)); // 3.5, 4, 4.5 (+ hold), breath, then phrase 4
}

TEST_CASE("output does not depend on the block size") {
    auto notes = [](int block) {
        Arp arp;
        setDefaults(arp);
        return play(arp, 12, chordAt(1000, {57, 60, 64}), block).ons;
    };
    const auto a = notes(64), b = notes(512), c = notes(1031);
    REQUIRE(a.size() == b.size());
    REQUIRE(a.size() == c.size());
    for (std::size_t i = 0; i < a.size(); ++i) {
        CHECK(a[i].note == b[i].note);
        CHECK(a[i].ppq == doctest::Approx(b[i].ppq).epsilon(1e-6));
        CHECK(a[i].ppq == doctest::Approx(c[i].ppq).epsilon(1e-6));
    }
}

TEST_CASE("every note-on gets a note-off; nothing hangs when the chord is released") {
    Arp arp;
    setDefaults(arp);
    arp.setParam(Param::Gate, 1.0f);
    auto in = chordAt(0, {57, 60, 64});
    const long release = static_cast<long>(5.3 * 60 / kBpm * kSr);
    for (int n : {57, 60, 64}) in.push_back({release, off(n)});
    const Run r = play(arp, 10, in);
    CHECK(r.unmatched == 0);
    for (auto& [k, v] : r.sounding) CHECK(v == 0);
    for (auto& n : r.ons) CHECK(n.ppq < 5.3);
    CHECK(!r.ons.empty());
}

TEST_CASE("latch keeps playing after release; a new chord replaces it") {
    Arp arp;
    setDefaults(arp);
    arp.setParam(Param::Latch, 1);
    arp.setParam(Param::MOn, 0);
    auto in = chordAt(0, {57, 60, 64});
    const long sec = static_cast<long>(kSr);
    for (int n : {57, 60, 64}) in.push_back({sec, off(n)});
    for (auto& e : chordAt(4 * sec, {53, 57, 60})) in.push_back(e); // F major
    const Run r = play(arp, 16, in);
    bool lateA = false, fChord = false;
    for (auto& n : r.ons) {
        if (n.ppq > 2.5 && n.ppq < 7.9) lateA = true; // still playing after release at 2 beats
        if (n.ppq >= 8.0 && n.note % 12 == 5) fChord = true; // F appears only with the new chord
    }
    CHECK(lateA);
    CHECK(fChord);
}

TEST_CASE("a chord out of silence starts from the first phrase") {
    Arp arp;
    setDefaults(arp);
    arp.setParam(Param::TChannel, 2);
    auto in = chordAt(0, {57, 60, 64});
    const long sec = static_cast<long>(kSr);
    for (int n : {57, 60, 64}) in.push_back({3 * sec, off(n)});
    for (auto& e : chordAt(4 * sec, {57, 60, 64})) in.push_back(e);
    const Run r = play(arp, 14, in);
    std::vector<int> after;
    for (auto& n : r.ons) if (n.ppq >= 8.0 && n.channel == 0) after.push_back(n.note);
    REQUIRE(after.size() >= 3);
    CHECK(after[0] == 57);
    CHECK(after[1] == 57); // phrase 2 starts on the centre again
    CHECK(after[2] == 55);
}

TEST_CASE("T inferior 2nd, octave shift and channels") {
    Arp arp;
    setDefaults(arp);
    arp.setParam(Param::TSide, 1);
    arp.setParam(Param::TPosition, 1);
    arp.setParam(Param::TOctave, -1);
    arp.setParam(Param::MChannel, 3);
    arp.setParam(Param::TChannel, 4);
    const Run r = play(arp, 4, chordAt(0, {57, 60, 64}));
    REQUIRE(!r.ons.empty());
    // A3: chord tones below are E3 (1st), C3 (2nd) -> C3 an octave down = C2 (36)
    CHECK(notesOn(r, 2).front() == 57);
    CHECK(notesOn(r, 3).front() == 36);
}

TEST_CASE("the step grid follows the host after a jump") {
    Arp arp;
    setDefaults(arp);
    arp.setParam(Param::Breath, 0);
    arp.setParam(Param::LongFinal, 0);
    const Run r = play(arp, 4, chordAt(0, {57, 60, 64}), 512, 100.37);
    REQUIRE(!r.ons.empty());
    CHECK(r.ons.front().ppq == doctest::Approx(100.5).epsilon(1e-6));
}

TEST_CASE("pass-through and controller forwarding") {
    Arp arp;
    setDefaults(arp);
    arp.setParam(Param::PassThrough, 1);
    auto in = chordAt(100, {57});
    in.push_back({200, Midi{0, 0xB0, 64, 127}}); // sustain
    arp.prepare(kSr);
    MidiOut out;
    std::vector<Midi> blk;
    for (auto& [at, m] : in) blk.push_back({static_cast<int>(at), m.status, m.data1, m.data2});
    arp.process({true, 0.3, kBpm}, 512, blk.data(), static_cast<int>(blk.size()), out);
    bool chord = false, cc = false;
    for (int e = 0; e < out.size; ++e) {
        const auto& m = out.events[static_cast<std::size_t>(e)];
        if (m.status == 0x90 && m.data1 == 57 && m.sample == 100) chord = true;
        if (m.status == 0xB0 && m.data1 == 64) cc = true;
    }
    CHECK(chord);
    CHECK(cc);
}
