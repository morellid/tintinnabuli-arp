// Offline render of the arpeggiator to a standard MIDI file, for listening
// without a DAW (e.g. through any synth, or Resonant Synth's resonant-render).
//
//   tinti-render --chord 57,60,64 --bars 8 --bpm 72 --set scale_root=9 --set length=5 --out a.mid
//
// One --chord is held for the whole render; several --chord options are played
// in turn, each held for --bars-per-chord bars (default: bars / number of chords). --set takes any parameter id from
// core/include/tinti/params.h with its value (choice index, integer or float).

#include "tinti/arp.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

void usage() {
    std::cerr << "usage: tinti-render --chord N,N,... [--chord ...] --out FILE.mid [--bars N] [--bars-per-chord N]\n"
                 "                    [--bpm X] [--set id=value]...\n";
}

void put32(std::string& s, std::uint32_t v) { for (int k = 3; k >= 0; --k) s += static_cast<char>((v >> (8 * k)) & 0xFF); }
void putVar(std::string& s, std::uint32_t v) {
    char buf[5];
    int n = 0;
    buf[n++] = static_cast<char>(v & 0x7F);
    while ((v >>= 7) != 0) buf[n++] = static_cast<char>((v & 0x7F) | 0x80);
    while (n > 0) s += buf[--n];
}

} // namespace

int main(int argc, char** argv) {
    std::vector<std::vector<int>> chords;
    std::string outPath;
    double bars = 8, bpm = 72, barsPerChord = 0;
    tinti::Arp arp;
    for (int a = 1; a < argc; ++a) {
        const std::string k = argv[a];
        const char* v = a + 1 < argc ? argv[a + 1] : nullptr;
        if (!v) { usage(); return 2; }
        ++a;
        if (k == "--chord") {
            std::stringstream ss(v);
            chords.emplace_back();
            for (std::string x; std::getline(ss, x, ',');) chords.back().push_back(std::atoi(x.c_str()));
            if (chords.back().empty()) { usage(); return 2; }
        } else if (k == "--out") outPath = v;
        else if (k == "--bars-per-chord") barsPerChord = std::atof(v);
        else if (k == "--bars") bars = std::atof(v);
        else if (k == "--bpm") bpm = std::atof(v);
        else if (k == "--set") {
            const std::string kv = v;
            const auto eq = kv.find('=');
            const auto p = tinti::paramFromId(kv.substr(0, eq));
            if (eq == std::string::npos || p == tinti::Param::Count) { std::cerr << "unknown parameter: " << kv << "\n"; return 2; }
            arp.setParam(p, std::strtof(kv.c_str() + eq + 1, nullptr));
        } else { usage(); return 2; }
    }
    if (chords.empty() || outPath.empty()) { usage(); return 2; }
    if (barsPerChord <= 0) barsPerChord = bars / static_cast<double>(chords.size());

    const double sr = 48000, block = 512, ppqn = 480;
    arp.prepare(sr);
    const double totalBeats = bars * 4;
    const int blocks = static_cast<int>(totalBeats * 60.0 / bpm * sr / block) + 1;

    std::string track;
    double lastTick = 0;
    tinti::MidiOut out;
    std::vector<tinti::Midi> in;
    std::size_t current = 0;
    auto press = [&](const std::vector<int>& c, std::uint8_t status, std::uint8_t vel) {
        for (int n : c) in.push_back({0, status, static_cast<std::uint8_t>(n & 0x7F), vel});
    };
    press(chords[0], 0x90, 90);
    for (int b = 0; b <= blocks; ++b) {
        tinti::Transport t{true, b * block * bpm / 60.0 / sr, bpm};
        // Change chord at the block where its bar starts: new keys first, then the old ones
        // released, so the arpeggiator never sees an empty chord (which would restart it).
        const auto due = static_cast<std::size_t>((t.ppq + 1e-9) / (barsPerChord * 4)) % chords.size();
        if (b < blocks && due != current) {
            press(chords[due], 0x90, 90);
            std::vector<int> off;
            for (int n : chords[current])
                if (std::find(chords[due].begin(), chords[due].end(), n) == chords[due].end()) off.push_back(n);
            press(off, 0x80, 0);
            current = due;
        }
        if (b == blocks) { // release the chord and flush what is sounding
            in.clear();
            press(chords[current], 0x80, 0);
            arp.allNotesOff();
        }
        out.clear();
        arp.process(t, static_cast<int>(block), in.data(), static_cast<int>(in.size()), out);
        in.clear();
        for (int e = 0; e < out.size; ++e) {
            const auto& m = out.events[static_cast<std::size_t>(e)];
            const double tick = std::round((t.ppq + m.sample * bpm / 60.0 / sr) * ppqn);
            putVar(track, static_cast<std::uint32_t>(std::max(0.0, tick - lastTick)));
            lastTick = std::max(lastTick, tick);
            track += static_cast<char>(m.status);
            track += static_cast<char>(m.data1);
            track += static_cast<char>(m.data2);
        }
    }
    // Tempo meta at the start, end of track.
    std::string head;
    head += '\0'; head += '\xFF'; head += '\x51'; head += '\x03';
    const auto us = static_cast<std::uint32_t>(60000000.0 / bpm);
    head += static_cast<char>((us >> 16) & 0xFF); head += static_cast<char>((us >> 8) & 0xFF); head += static_cast<char>(us & 0xFF);
    track = head + track + std::string("\0\xFF\x2F\0", 4);

    std::string file = "MThd";
    put32(file, 6);
    file += std::string("\0\0\0\1", 4);
    file += static_cast<char>((static_cast<int>(ppqn) >> 8) & 0xFF);
    file += static_cast<char>(static_cast<int>(ppqn) & 0xFF);
    file += "MTrk";
    put32(file, static_cast<std::uint32_t>(track.size()));
    file += track;
    std::ofstream f(outPath, std::ios::binary);
    f.write(file.data(), static_cast<std::streamsize>(file.size()));
    if (!f) { std::cerr << "cannot write " << outPath << "\n"; return 1; }
    return 0;
}
