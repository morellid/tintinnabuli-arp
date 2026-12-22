#include "Processor.h"

#include "Editor.h"

using namespace tinti;

namespace {

juce::String str(std::string_view s) { return juce::String(s.data(), s.size()); }

juce::AudioProcessorValueTreeState::ParameterLayout makeLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& s : kParams) {
        const juce::ParameterID id{str(s.id), 1};
        const auto name = str(s.name);
        switch (s.kind) {
            case Kind::Choice:
                layout.add(std::make_unique<juce::AudioParameterChoice>(
                    id, name, juce::StringArray::fromTokens(str(s.choices), "|", ""), static_cast<int>(s.def)));
                break;
            case Kind::Int:
                layout.add(std::make_unique<juce::AudioParameterInt>(
                    id, name, static_cast<int>(s.min), static_cast<int>(s.max), static_cast<int>(s.def)));
                break;
            case Kind::Bool:
                layout.add(std::make_unique<juce::AudioParameterBool>(id, name, s.def > 0.5f));
                break;
            case Kind::Float:
                layout.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>{s.min, s.max}, s.def));
                break;
        }
    }
    return layout;
}

} // namespace

TintiProcessor::TintiProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      state(*this, nullptr, "TintinnabuliArp", makeLayout()) {
    for (std::size_t i = 0; i < kParams.size(); ++i) raw_[i] = state.getRawParameterValue(str(kParams[i].id));
    in_.reserve(1024);
}

void TintiProcessor::prepareToPlay(double sampleRate, int) {
    arp_.prepare(sampleRate);
}

bool TintiProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void TintiProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    buffer.clear(); // no audio: the notes go out as MIDI
    for (std::size_t i = 0; i < kParams.size(); ++i) arp_.setParam(static_cast<Param>(i), raw_[i]->load());

    Transport t;
    if (auto* head = getPlayHead()) {
        if (const auto pos = head->getPosition()) {
            if (const auto bpm = pos->getBpm()) t.bpm = *bpm;
            if (const auto ppq = pos->getPpqPosition()) t.playing = pos->getIsPlaying(), t.ppq = *ppq;
        }
    }

    in_.clear();
    for (const auto meta : midi) {
        if (meta.numBytes < 1 || meta.numBytes > 3 || in_.size() == in_.capacity()) continue; // no sysex
        Midi m;
        m.sample = meta.samplePosition;
        m.status = meta.data[0];
        if (meta.numBytes > 1) m.data1 = meta.data[1];
        if (meta.numBytes > 2) m.data2 = meta.data[2];
        in_.push_back(m);
    }
    midi.clear();
    out_.clear();
    arp_.process(t, buffer.getNumSamples(), in_.data(), static_cast<int>(in_.size()), out_);
    live_.store(Live{arp_.chordPcs(), std::max(0, arp_.lowestChordNote()), arp_.playedPhrase(), arp_.playedNote()}.pack(), std::memory_order_relaxed);
    for (int e = 0; e < out_.size; ++e) {
        const auto& m = out_.events[static_cast<std::size_t>(e)];
        midi.addEvent(juce::MidiMessage(m.status, m.data1, m.data2), m.sample); // length from the status byte
    }
}

juce::AudioProcessorEditor* TintiProcessor::createEditor() {
    return new TintiEditor(*this);
}

tinti::ParamValues TintiProcessor::values() const {
    tinti::ParamValues v{};
    for (std::size_t i = 0; i < v.size(); ++i) v[i] = raw_[i]->load();
    return v;
}

void TintiProcessor::getStateInformation(juce::MemoryBlock& destData) {
    if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml, destData);
}

void TintiProcessor::setStateInformation(const void* data, int sizeInBytes) {
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(state.state.getType())) state.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TintiProcessor(); }
