#pragma once

#include "Processor.h"

#include "tinti/loop.h"

#include <functional>
#include <memory>
#include <vector>

// The window: the loop as it will sound on top, then every option as a card or
// a control that draws its outcome. Laid out once at kWidth x kHeight and scaled.
class TintiEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    static constexpr int kWidth = 1120, kHeight = 700;

    explicit TintiEditor(TintiProcessor&);
    ~TintiEditor() override;
    void resized() override;
    void paint(juce::Graphics&) override;

private:
    class Look;
    class LoopView;
    class PictureButton;
    struct Page;

    using Paint = std::function<void(juce::Graphics&, juce::Rectangle<float>, bool on)>;

    void timerCallback() override;
    void sync();
    int value(tinti::Param p) const;
    void set(tinti::Param p, float v);
    void set(std::initializer_list<std::pair<tinti::Param, float>> changes);

    PictureButton& button(juce::Rectangle<int> area, const juce::String& name, Paint picture,
                          std::function<void()> click, std::function<bool()> on = {});
    void toggle(juce::Rectangle<int> area, const juce::String& name, tinti::Param p);
    void stepper(juce::Rectangle<int> area, const juce::String& name, tinti::Param p, Paint picture);
    void slider(juce::Rectangle<int> area, tinti::Param p, const juce::String& name);
    void buildShapes();
    void buildBells();
    void buildVoices();
    void buildFooter();
    void showAllShapes(bool all);

    TintiProcessor& processor_;
    std::unique_ptr<Look> look_;
    std::unique_ptr<Page> page_;
    std::unique_ptr<LoopView> loop_;
    std::vector<std::unique_ptr<PictureButton>> buttons_;
    std::vector<PictureButton*> ten_, all_;
    PictureButton* allToggle_ = nullptr;
    std::vector<std::unique_ptr<juce::Slider>> sliders_;
    std::vector<std::unique_ptr<juce::SliderParameterAttachment>> attachments_;
    juce::TooltipWindow tooltips_{this};
    tinti::ParamValues values_{};
    std::uint64_t live_ = 0;
    bool allShapes_ = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TintiEditor)
};
