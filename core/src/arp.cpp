#include "tinti/arp.h"

#include <algorithm>
#include <cmath>

namespace tinti {

Arp::Arp() {
    for (std::size_t i = 0; i < kParams.size(); ++i) values_[i] = kParams[i].def;
}

void Arp::prepare(double sampleRate) {
    sampleRate_ = sampleRate > 0 ? sampleRate : 44100.0;
    resync_ = true;
    flush_ = true;
}

void Arp::setParam(Param p, float value) {
    const auto& s = spec(p);
    value = std::clamp(value, s.min, s.max);
    auto& slot = values_[static_cast<std::size_t>(p)];
    if (p == Param::Division && std::lround(slot) != std::lround(value)) resync_ = true;
    slot = value;
}

int Arp::intParam(Param p) const { return static_cast<int>(std::lround(param(p))); }

void Arp::allNotesOff() { flush_ = true; }

void Arp::resetSequence() {
    phrase_ = note_ = rest_ = hold_ = 0;
    playedPhrase_ = playedNote_ = -1;
}

void Arp::updateChord() {
    int count = 0, lowest = -1;
    std::uint16_t pcs = 0;
    for (int n = 0; n < 128; ++n) {
        if (!held_[static_cast<std::size_t>(n)]) continue;
        if (lowest < 0) lowest = n;
        pcs = static_cast<std::uint16_t>(pcs | (1u << (n % 12)));
        ++count;
    }
    heldCount_ = count;
    heldPcs_ = pcs;
    heldLowest_ = lowest;

    if (count > 0) {
        if (!running_) resetSequence(); // a chord out of silence starts from the first phrase
        running_ = true;
        chordPcs_ = pcs;
        lowest_ = lowest;
    } else if (!(intParam(Param::Latch) && running_)) {
        running_ = false;
        chordPcs_ = 0;
        lowest_ = -1;
    }
}

void Arp::handleInput(const Midi& m, int at, MidiOut& out) {
    const int type = m.status & 0xF0;
    const bool isOn = type == 0x90 && m.data2 > 0;
    const bool isOff = type == 0x80 || (type == 0x90 && m.data2 == 0);
    if (isOn || isOff) {
        const int note = m.data1 & 0x7F;
        // Latch: the first key after a full release replaces the latched chord.
        held_[static_cast<std::size_t>(note)] = isOn;
        updateChord();
        if (intParam(Param::PassThrough)) out.push({at, m.status, m.data1, m.data2});
        return;
    }
    if (type == 0xB0 && (m.data1 == 120 || m.data1 == 123)) { // all sound / all notes off
        held_.fill(false);
        updateChord();
        running_ = false;
        chordPcs_ = 0;
        releaseAll(at, out);
    }
    out.push({at, m.status, m.data1, m.data2}); // CC, pitch bend, sustain... reach the instrument
}

void Arp::releaseAll(int at, MidiOut& out) {
    for (int k = 0; k < numSounding_; ++k) {
        const auto& s = sounding_[static_cast<std::size_t>(k)];
        out.push({at, static_cast<std::uint8_t>(0x80 | s.channel), s.note, 0});
    }
    numSounding_ = 0;
}

void Arp::releaseDue(int upTo, MidiOut& out) {
    for (int k = 0; k < numSounding_;) {
        auto& s = sounding_[static_cast<std::size_t>(k)];
        if (s.offAt <= upTo) {
            out.push({std::max(0, s.offAt), static_cast<std::uint8_t>(0x80 | s.channel), s.note, 0});
            s = sounding_[static_cast<std::size_t>(--numSounding_)];
        } else {
            ++k;
        }
    }
}

void Arp::noteOn(int at, int channel, int note, int velocity, int offAt, MidiOut& out) {
    if (note < 0 || note > 127) return;
    const auto ch = static_cast<std::uint8_t>(std::clamp(channel, 1, 16) - 1);
    const auto nn = static_cast<std::uint8_t>(note);
    // A repeated pitch: end the old note first, so the instrument gets on/off in pairs.
    for (int k = 0; k < numSounding_;) {
        auto& s = sounding_[static_cast<std::size_t>(k)];
        if (s.channel == ch && s.note == nn) {
            out.push({at, static_cast<std::uint8_t>(0x80 | ch), nn, 0});
            s = sounding_[static_cast<std::size_t>(--numSounding_)];
        } else {
            ++k;
        }
    }
    if (numSounding_ == kMaxSounding) { // never expected; free the oldest slot rather than hang a note
        out.push({at, static_cast<std::uint8_t>(0x80 | sounding_[0].channel), sounding_[0].note, 0});
        sounding_[0] = sounding_[static_cast<std::size_t>(--numSounding_)];
    }
    out.push({at, static_cast<std::uint8_t>(0x90 | ch), nn, static_cast<std::uint8_t>(std::clamp(velocity, 1, 127))});
    sounding_[static_cast<std::size_t>(numSounding_++)] = {offAt, ch, nn};
}

void Arp::step(int at, double samplesPerBeat, MidiOut& out) {
    if (!running_ || lowest_ < 0) return;
    if (hold_ > 0) { --hold_; return; }
    if (rest_ > 0) { --rest_; return; }

    const int process = intParam(Param::Process);
    const int n = intParam(Param::Length);
    const int count = phraseCount(process, n);
    if (phrase_ >= count) { phrase_ = 0; note_ = 0; }
    int len = phraseLength(process, n, phrase_);
    if (note_ >= len) { // the length shrank mid-phrase: start the next one
        note_ = 0;
        phrase_ = (phrase_ + 1) % count;
        len = phraseLength(process, n, phrase_);
    }

    const Scale scale = Scale::ofType(intParam(Param::ScaleRoot), intParam(Param::ScaleType));
    // The centre follows the chord only at phrase starts: a phrase is never bent mid-way.
    if (note_ == 0) centre_ = scale.indexAtOrBelow(lowest_) + intParam(Param::MOctave) * Scale::size();

    const auto& cycle = modeCycle(intParam(Param::Modes));
    const Mode mode = cycle[static_cast<std::size_t>(phrase_) % cycle.size()];
    const int m = scale.note(centre_ + mOffset(mode, len, note_));

    const bool last = note_ == len - 1;
    const int steps = (last && intParam(Param::LongFinal)) ? 2 : 1;
    const double length = steps * stepBeats_ * samplesPerBeat * param(Param::Gate);
    const int offAt = at + std::max(1, static_cast<int>(std::lround(length)));

    const int mCh = intParam(Param::MChannel), tCh = intParam(Param::TChannel);
    const bool mOn = intParam(Param::MOn) != 0;
    if (mOn) noteOn(at, mCh, m, intParam(Param::MVelocity), offAt, out);
    if (intParam(Param::TOn)) {
        const int t = tNote(m, chordPcs_, static_cast<TSide>(intParam(Param::TSide)),
                            intParam(Param::TPosition) + 1, note_);
        if (t >= 0) {
            const int tn = t + 12 * intParam(Param::TOctave);
            if (!(mOn && tCh == mCh && tn == m)) noteOn(at, tCh, tn, intParam(Param::TVelocity), offAt, out);
        }
    }

    playedPhrase_ = phrase_;
    playedNote_ = note_;
    hold_ = steps - 1;
    if (++note_ >= len) {
        note_ = 0;
        phrase_ = (phrase_ + 1) % count;
        rest_ = intParam(Param::Breath);
    }
}

void Arp::process(const Transport& t, int numSamples, const Midi* in, int numIn, MidiOut& out) {
    if (flush_) {
        releaseAll(0, out);
        flush_ = false;
    }
    if (!intParam(Param::Latch) && heldCount_ == 0 && running_) updateChord();

    const double bpm = (t.bpm > 1.0 && std::isfinite(t.bpm)) ? t.bpm : 120.0;
    const double spb = sampleRate_ * 60.0 / bpm; // samples per beat
    stepBeats_ = divisionBeats(intParam(Param::Division));

    double ppq0 = internalPpq_;
    if (t.playing) {
        ppq0 = t.ppq;
        // Start, loop or relocation: align to the host grid again.
        if (!wasPlaying_ || std::fabs(ppq0 - expectedPpq_) > 0.5 / spb + 1e-6) resync_ = true;
    }
    wasPlaying_ = t.playing;
    if (resync_ || nextStepPpq_ < ppq0 - 1e-9) {
        nextStepPpq_ = std::ceil(ppq0 / stepBeats_ - 1e-9) * stepBeats_;
        resync_ = false;
    }

    int i = 0;
    for (;;) {
        const double toStep = (nextStepPpq_ - ppq0) * spb;
        const int tStep = toStep < numSamples ? std::max(0, static_cast<int>(std::ceil(toStep - 1e-6))) : numSamples;
        const int tIn = i < numIn ? std::clamp(in[i].sample, 0, numSamples - 1) : numSamples;
        int tOff = numSamples;
        for (int k = 0; k < numSounding_; ++k) tOff = std::min(tOff, sounding_[static_cast<std::size_t>(k)].offAt);
        tOff = std::max(0, tOff);
        const int now = std::min({tStep, tIn, tOff});
        if (now >= numSamples) break;
        if (tOff <= now) { releaseDue(now, out); continue; }
        if (tIn <= now) { handleInput(in[i], now, out); ++i; continue; }
        step(now, spb, out);
        nextStepPpq_ += stepBeats_;
    }
    for (; i < numIn; ++i) handleInput(in[i], numSamples - 1, out);
    for (int k = 0; k < numSounding_; ++k) sounding_[static_cast<std::size_t>(k)].offAt -= numSamples;

    internalPpq_ = ppq0 + numSamples / spb;
    expectedPpq_ = internalPpq_;
}

} // namespace tinti
