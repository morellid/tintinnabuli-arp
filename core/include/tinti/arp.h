#pragma once

// Real-time tintinnabuli arpeggiator. The held chord is the T-voice pitch set;
// the M voice walks the scale stepwise in phrases (Pärt's modes and additive
// processes) around the lowest held note; each M note gets its T note.
//
// Real-time-safe: no allocation in process() after prepare().

#include "tinti/params.h"
#include "tinti/theory.h"

#include <array>
#include <cstdint>

namespace tinti {

struct Midi {
    int sample = 0;               // position in the block
    std::uint8_t status = 0, data1 = 0, data2 = 0;
};

// Fixed-capacity output buffer; overflowing events are dropped (and counted).
struct MidiOut {
    static constexpr int kCapacity = 512;
    std::array<Midi, kCapacity> events{};
    int size = 0;
    int dropped = 0;
    void clear() { size = 0; dropped = 0; }
    void push(const Midi& m) {
        if (size < kCapacity) events[static_cast<std::size_t>(size++)] = m;
        else ++dropped;
    }
};

struct Transport {
    bool playing = false;  // host transport running and ppq valid
    double ppq = 0.0;      // quarter notes at the first sample of the block
    double bpm = 120.0;
};

class Arp {
public:
    Arp();

    void prepare(double sampleRate);
    void setParam(Param p, float value);
    float param(Param p) const { return values_[static_cast<std::size_t>(p)]; }

    // `in` must be sorted by sample. Output events are sorted by sample.
    void process(const Transport& t, int numSamples, const Midi* in, int numIn, MidiOut& out);

    // Silence: note-offs for everything sounding go out at the next process().
    void allNotesOff();

    // For tests and UI.
    std::uint16_t chordPcs() const { return chordPcs_; }
    int lowestChordNote() const { return lowest_; }
    // Place in the loop of the last note played; -1 when nothing is running.
    int playedPhrase() const { return running_ ? playedPhrase_ : -1; }
    int playedNote() const { return running_ ? playedNote_ : -1; }

private:
    struct Sounding { int offAt; std::uint8_t channel, note; };
    static constexpr int kMaxSounding = 64;

    void handleInput(const Midi& m, int at, MidiOut& out);
    void updateChord();
    void step(int at, double samplesPerBeat, MidiOut& out);
    void noteOn(int at, int channel, int note, int velocity, int offAt, MidiOut& out);
    void releaseDue(int upTo, MidiOut& out);
    void releaseAll(int at, MidiOut& out);
    void resetSequence();
    int intParam(Param p) const;

    std::array<float, static_cast<std::size_t>(Param::Count)> values_{};
    double sampleRate_ = 44100.0;

    // Input
    std::array<bool, 128> held_{};
    int heldCount_ = 0;
    std::uint16_t heldPcs_ = 0;
    int heldLowest_ = -1;
    std::uint16_t chordPcs_ = 0;   // the T chord in use (held or latched)
    int lowest_ = -1;

    // Clock
    double internalPpq_ = 0.0;
    double expectedPpq_ = -1.0;
    double nextStepPpq_ = 0.0;
    bool resync_ = true;
    bool wasPlaying_ = false;
    double stepBeats_ = 0.5;

    // Sequence
    int phrase_ = 0, note_ = 0, rest_ = 0, hold_ = 0;
    int playedPhrase_ = -1, playedNote_ = -1;
    int centre_ = 0;               // scale index of the M centre for this phrase
    bool running_ = false;

    // Output
    std::array<Sounding, kMaxSounding> sounding_{};
    int numSounding_ = 0;
    bool flush_ = false;
};

} // namespace tinti
