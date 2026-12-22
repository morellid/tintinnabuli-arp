#pragma once

#include "tinti/arp.h"
#include "tinti/loop.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <vector>

class TintiProcessor final : public juce::AudioProcessor {
public:
    TintiProcessor();

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override { arp_.allNotesOff(); }
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState state;

    // For the window: the parameters as they are now, and what is held and played.
    tinti::ParamValues values() const;
    std::uint64_t live() const { return live_.load(std::memory_order_relaxed); }

    // What the audio thread shows the window, in one atomic word.
    struct Live {
        std::uint16_t pcs = 0;          // the chord in use, 0 when nothing is held
        int lowest = 0;                 // its lowest note
        int phrase = -1, note = -1;     // place in the loop, -1 when silent
        std::uint64_t pack() const {
            return pcs | (static_cast<std::uint64_t>(lowest & 0xFF) << 16) | (static_cast<std::uint64_t>((phrase + 1) & 0xFF) << 24)
                 | (static_cast<std::uint64_t>((note + 1) & 0xFF) << 32);
        }
        static Live unpack(std::uint64_t w) {
            return {static_cast<std::uint16_t>(w & 0xFFFF), static_cast<int>((w >> 16) & 0xFF), static_cast<int>((w >> 24) & 0xFF) - 1,
                    static_cast<int>((w >> 32) & 0xFF) - 1};
        }
    };

private:
    std::atomic<std::uint64_t> live_{0};
    tinti::Arp arp_;
    tinti::MidiOut out_;
    std::vector<tinti::Midi> in_;
    std::array<std::atomic<float>*, tinti::kParams.size()> raw_{};
};
