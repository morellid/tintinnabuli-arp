#include "Editor.h"

#include "tinti/shapes.h"
#include "tinti/theory.h"

#include <cmath>

using namespace tinti;

namespace {

const juce::Colour kPaper{0xffEDEBE6}, kPanel{0xffE3E0D9}, kCard{0xffFFFDF8}, kInk{0xff191817}, kMute{0xff5F5B54},
    kLine{0xffCFCAC0}, kEdge{0xff8D877B}, kBell{0xff8A5A14}, kChord{0xffE2D5BD};

juce::Font sans(float height, bool bold = false) { return juce::Font(juce::FontOptions(height, bold ? juce::Font::bold : juce::Font::plain)); }
juce::Font serif(float height, bool italic = false) {
    return juce::Font(juce::FontOptions("Georgia", height, italic ? juce::Font::italic : juce::Font::plain));
}
juce::String str(std::string_view s) { return juce::String(s.data(), s.size()); }
juce::String choiceName(Param p, int index) { return juce::StringArray::fromTokens(str(spec(p).choices), "|", "")[index]; }

void dot(juce::Graphics& g, float x, float y, float r, juce::Colour c) {
    g.setColour(c);
    g.fillEllipse(x - r, y - r, 2 * r, 2 * r);
}

// Every phrase of a shape around the home note, always four notes long: the length is its own control.
void drawShape(juce::Graphics& g, juce::Rectangle<float> a, int process, int modes, float r) {
    constexpr int kPhrase = 4;
    const auto& cycle = modeCycle(modes);
    int units = 0;
    for (int k = 0; k < phraseCount(process, kPhrase); ++k) units += phraseLength(process, kPhrase, k) + 1;
    const float dx = a.getWidth() / static_cast<float>(units), dy = (a.getHeight() / 2 - r) / 3.0f, mid = a.getCentreY();
    g.setColour(kEdge);
    const float dashes[] = {2.0f, 3.0f};
    g.drawDashedLine({a.getX(), mid, a.getRight(), mid}, dashes, 2);
    int at = 0;
    for (int k = 0; k < phraseCount(process, kPhrase); ++k) {
        const int length = phraseLength(process, kPhrase, k);
        juce::Path line;
        for (int j = 0; j < length; ++j) {
            const float x = a.getX() + (static_cast<float>(at + j) + 1.0f) * dx;
            const float y = mid - static_cast<float>(mOffset(cycle[static_cast<std::size_t>(k) % cycle.size()], length, j)) * dy;
            if (j == 0) line.startNewSubPath(x, y); else line.lineTo(x, y);
            dot(g, x, y, r, kInk);
        }
        g.strokePath(line, juce::PathStrokeType(1.1f));
        at += length + 1;
    }
}

// Five rising notes of C major with their T notes on its triad.
void drawBell(juce::Graphics& g, juce::Rectangle<float> a, TSide side, int position) {
    const Scale scale = Scale::ofType(0, 0);
    const float dx = a.getWidth() / 5, dy = a.getHeight() / 27;
    for (int j = 0; j < 5; ++j) {
        const int m = scale.note(35 + j), t = tNote(m, 0x91, side, position, j);
        const float x = a.getX() + (static_cast<float>(j) + 0.5f) * dx;
        const auto y = [&](int note) { return a.getBottom() - static_cast<float>(note - 51) * dy; };
        g.setColour(kBell);
        g.drawLine(x, y(m), x, y(t), 1.0f);
        dot(g, x, y(m), 2.9f, kInk);
        dot(g, x, y(t), 2.7f, kBell);
    }
}

// A note glyph for a Step choice.
void drawStep(juce::Graphics& g, juce::Rectangle<float> a, int choice, juce::Colour c) {
    static constexpr int kFlags[] = {0, 0, 1, 1, 2, 2, 3, 0};
    const bool triplet = choice == 3 || choice == 5 || choice == 7;
    const float x = a.getCentreX() - 3, y = a.getCentreY() + (triplet ? 5.0f : 9.0f);
    juce::Path head;
    head.addEllipse(-5.2f, -3.7f, 10.4f, 7.4f);
    head.applyTransform(juce::AffineTransform::rotation(-0.35f).translated(x, y));
    g.setColour(c);
    if (choice == 0) g.strokePath(head, juce::PathStrokeType(1.7f)); else g.fillPath(head);
    const float stem = x + 4.8f, top = y - 21;
    g.drawLine(stem, y - 1, stem, top, 1.6f);
    for (int f = 0; f < kFlags[choice]; ++f) {
        juce::Path flag;
        flag.startNewSubPath(stem, top + static_cast<float>(f) * 5);
        flag.quadraticTo(stem + 1, top + 5 + static_cast<float>(f) * 5, stem + 6, top + 9 + static_cast<float>(f) * 5);
        g.strokePath(flag, juce::PathStrokeType(1.7f));
    }
    if (triplet) {
        g.setFont(serif(12, true));
        g.drawText("3", juce::Rectangle<float>(a.getX(), a.getBottom() - 15, a.getWidth(), 13), juce::Justification::centred);
    }
}

bool isBlack(int pc) { return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; }

} // namespace

// ---- Parts ------------------------------------------------------------------

class TintiEditor::Look final : public juce::LookAndFeel_V4 {
public:
    Look() {
        setColour(juce::TooltipWindow::backgroundColourId, kInk);
        setColour(juce::TooltipWindow::textColourId, kCard);
        setColour(juce::BubbleComponent::backgroundColourId, kInk);
    }
    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s) override {
        const float mid = static_cast<float>(y) + static_cast<float>(h) / 2;
        const auto colour = s.findColour(juce::Slider::thumbColourId);
        g.setColour(kEdge);
        g.fillRect(static_cast<float>(x), mid - 1, static_cast<float>(w), 2.0f);
        g.setColour(colour);
        g.fillRect(static_cast<float>(x), mid - 1, pos - static_cast<float>(x), 2.0f);
        // The dot grows with the value: louder, or longer.
        dot(g, pos, mid, 5 + 5 * static_cast<float>(s.valueToProportionOfLength(s.getValue())), colour);
    }
    int getSliderThumbRadius(juce::Slider&) override { return 10; }
};

// A button that is a picture: a card, a key of the keyboard, a plus or minus.
class TintiEditor::PictureButton final : public juce::Button {
public:
    PictureButton(const juce::String& name, Paint picture, std::function<void()> click, std::function<bool()> on)
        : juce::Button(name), picture_(std::move(picture)), on_(std::move(on)) {
        onClick = std::move(click);
        setTitle(name);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        if (on_) setClickingTogglesState(false);
    }
    void sync() { if (on_) setToggleState(on_(), juce::dontSendNotification); repaint(); }
    void paintButton(juce::Graphics& g, bool over, bool) override {
        if (over && isEnabled() && frame) {
            g.setColour(kCard.withAlpha(0.6f));
            g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(1), 6);
        }
        if (frame) {
            const bool on = getToggleState();
            const auto r = getLocalBounds().toFloat().reduced(on ? 1.0f : 0.5f);
            if (on) { g.setColour(kCard); g.fillRoundedRectangle(r, 6); }
            g.setColour(on ? kInk : kLine);
            g.drawRoundedRectangle(r, 6, on ? 2.0f : 1.0f);
        }
        g.setOpacity(1.0f);
        picture_(g, getLocalBounds().toFloat(), getToggleState());
        if (hasKeyboardFocus(true)) { g.setColour(kBell); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(3), 4, 1.5f); }
    }
    bool frame = true;

private:
    Paint picture_;
    std::function<bool()> on_;
};

// Headings and grounds behind the controls; carries the scale of the window.
struct TintiEditor::Page final : juce::Component {
    struct Text { juce::Rectangle<int> area; juce::String text; float size; bool small; };
    std::vector<Text> texts;
    std::function<juce::String()> scaleName, chordName;
    void paint(juce::Graphics& g) override {
        g.fillAll(kPaper);
        g.setColour(kPanel);
        g.fillRect(0, 546, kWidth, kHeight - 546);
        g.setColour(kLine);
        g.fillRect(0, 56, kWidth, 1);
        g.fillRect(0, 546, kWidth, 1);
        g.setColour(kInk);
        g.setFont(serif(24, true));
        g.drawText("Tintinnabuli Arp", 28, 0, 300, 56, juce::Justification::centredLeft);
        g.setFont(sans(15));
        g.drawText(chordName(), 400, 0, 440, 56, juce::Justification::centredRight);
        for (const auto& t : texts) {
            g.setColour(t.small ? kMute : kInk);
            g.setFont(t.small ? sans(t.size) : serif(t.size));
            g.drawText(t.text, t.area, juce::Justification::centredLeft);
        }
        g.setColour(kInk);
        g.setFont(serif(17));
        g.drawText(scaleName(), 60, 652, 182, 34, juce::Justification::centred);
    }
};

// The loop as it will sound: M in ink, T in bronze, with the place being played.
class TintiEditor::LoopView final : public juce::Component {
public:
    LoopView() { setInterceptsMouseClicks(false, false); setTitle("The loop"); }
    void show(Loop loop, const ParamValues& values) { loop_ = std::move(loop); values_ = values; repaint(); }
    void play(int phrase, int note) {
        if (phrase == phrase_ && note == note_) return;
        phrase_ = phrase;
        note_ = note;
        repaint();
    }
    void paint(juce::Graphics& g) override {
        if (loop_.notes.empty()) return;
        const auto value = [&](Param p) { return values_[static_cast<std::size_t>(p)]; };
        const bool mOn = value(Param::MOn) > 0.5f, tOn = value(Param::TOn) > 0.5f;
        int lo = 127, hi = 0;
        for (const auto& n : loop_.notes) {
            lo = std::min(lo, n.t >= 0 ? std::min(n.m, n.t) : n.m);
            hi = std::max(hi, std::max(n.m, n.t));
        }
        const auto a = getLocalBounds().toFloat().reduced(8, 10);
        const float dx = a.getWidth() / static_cast<float>(loop_.steps), dy = a.getHeight() / static_cast<float>(std::max(12, hi - lo));
        const float r = juce::jlimit(1.6f, 6.5f, dx * 0.34f), gate = value(Param::Gate);
        const auto y = [&](int note) { return a.getCentreY() - (static_cast<float>(note) - static_cast<float>(lo + hi) / 2) * dy; };
        for (const auto& n : loop_.notes) {
            const float x = a.getX() + static_cast<float>(n.at) * dx + r, length = static_cast<float>(n.steps) * dx * gate - r;
            const bool now = n.phrase == phrase_ && n.note == note_;
            const auto voice = [&](int note, juce::Colour c, float radius) {
                g.setColour(c.withMultipliedAlpha(0.42f));
                if (length > 0) g.fillRoundedRectangle(x, y(note) - radius * 0.36f, length, radius * 0.72f, radius * 0.36f);
                dot(g, x, y(note), now ? radius * 1.35f : radius, c);
            };
            if (now) { g.setColour(kInk); g.fillRect(x - 0.6f, 0.0f, 1.2f, static_cast<float>(getHeight())); }
            if (n.t >= 0 && mOn && tOn) { g.setColour(kBell.withAlpha(0.45f)); g.drawLine(x, y(n.m), x, y(n.t), 1.0f); }
            if (mOn) voice(n.m, kInk, r * (0.7f + 0.5f * value(Param::MVelocity) / 127.0f));
            if (n.t >= 0 && tOn) voice(n.t, kBell, r * (0.7f + 0.5f * value(Param::TVelocity) / 127.0f));
        }
    }

private:
    Loop loop_;
    ParamValues values_{};
    int phrase_ = -1, note_ = -1;
};

// ---- Parameters ----------------------------------------------------------------

int TintiEditor::value(Param p) const { return static_cast<int>(std::lround(values_[static_cast<std::size_t>(p)])); }

void TintiEditor::set(Param p, float v) { set({{p, v}}); }

void TintiEditor::set(std::initializer_list<std::pair<Param, float>> changes) {
    for (const auto& [p, v] : changes) {
        auto* parameter = processor_.state.getParameter(str(spec(p).id));
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost(parameter->convertTo0to1(v));
        parameter->endChangeGesture();
    }
    timerCallback();
}

void TintiEditor::timerCallback() {
    const auto values = processor_.values();
    const auto live = processor_.live();
    if (values != values_ || (live & 0xFFFFFF) != (live_ & 0xFFFFFF)) {
        values_ = values;
        live_ = live;
        sync();
    }
    live_ = live;
    const auto played = TintiProcessor::Live::unpack(live);
    loop_->play(played.phrase, played.note);
}

void TintiEditor::sync() {
    auto [pcs, lowest, phrase, note] = TintiProcessor::Live::unpack(live_);
    if (pcs == 0) { // nothing held: draw on the tonic triad of the scale
        const Scale scale = Scale::ofType(value(Param::ScaleRoot), value(Param::ScaleType));
        lowest = scale.note(scale.indexAtOrBelow(60));
        while (lowest % 12 != scale.root) --lowest;
        for (const int degree : {0, 2, 4}) pcs = static_cast<std::uint16_t>(pcs | (1u << ((scale.root + scale.steps[static_cast<std::size_t>(degree)]) % 12)));
    }
    loop_->show(loopFor(values_, pcs, lowest), values_);
    for (auto& b : buttons_) b->sync();
    const int process = value(Param::Process), modes = value(Param::Modes);
    bool named = false;
    for (const auto& s : kShapes) named = named || (s.process == process && s.modes == modes);
    allToggle_->setButtonText(allShapes_ ? "Back to the ten shapes" : named ? "All 36 shapes" : "All 36 shapes, now " + juce::String(shapeName(process, modes)));
    page_->repaint();
}

// ---- Building blocks --------------------------------------------------------------

TintiEditor::PictureButton& TintiEditor::button(juce::Rectangle<int> area, const juce::String& name, Paint picture,
                                                std::function<void()> click, std::function<bool()> on) {
    buttons_.push_back(std::make_unique<PictureButton>(name, std::move(picture), std::move(click), std::move(on)));
    auto& b = *buttons_.back();
    b.setBounds(area);
    page_->addAndMakeVisible(b);
    return b;
}

void TintiEditor::toggle(juce::Rectangle<int> area, const juce::String& name, Param p) {
    button(area, name, [name](juce::Graphics& g, juce::Rectangle<float> a, bool on) {
        if (on) { g.setColour(kInk); g.fillRoundedRectangle(a, 6); }
        g.setColour(on ? kPaper : kInk);
        g.setFont(sans(14));
        g.drawText(name, a, juce::Justification::centred);
    }, [this, p] { set(p, value(p) ? 0.0f : 1.0f); }, [this, p] { return value(p) != 0; });
}

void TintiEditor::stepper(juce::Rectangle<int> area, const juce::String& name, Param p, Paint picture) {
    const auto sign = [this, p](int by) {
        return [this, p, by](juce::Graphics& g, juce::Rectangle<float> a, bool) {
            const auto next = static_cast<float>(value(p) + by);
            g.setColour(next < spec(p).min || next > spec(p).max ? kEdge.withAlpha(0.5f) : kInk);
            g.fillRect(a.getCentreX() - 6, a.getCentreY() - 0.8f, 12.0f, 1.6f);
            if (by > 0) g.fillRect(a.getCentreX() - 0.8f, a.getCentreY() - 6, 1.6f, 12.0f);
        };
    };
    const auto move = [this, p](int by) {
        return [this, p, by] {
            const auto next = static_cast<float>(value(p) + by);
            if (next >= spec(p).min && next <= spec(p).max) set(p, next);
        };
    };
    button(area.removeFromLeft(30), name + ": less", sign(-1), move(-1)).frame = false;
    button(area.removeFromRight(30), name + ": more", sign(1), move(1)).frame = false;
    auto& middle = button(area, name, std::move(picture), {});
    middle.frame = false;
    middle.setInterceptsMouseClicks(false, false);
    middle.setWantsKeyboardFocus(false);
}

void TintiEditor::slider(juce::Rectangle<int> area, Param p, const juce::String& name) {
    auto s = std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal, juce::Slider::NoTextBox);
    s->setTitle(name);
    s->setTooltip(name);
    s->setBounds(area);
    s->setPopupDisplayEnabled(true, false, this);
    s->setColour(juce::Slider::thumbColourId, p == Param::TVelocity ? kBell : kInk);
    page_->addAndMakeVisible(*s);
    attachments_.push_back(std::make_unique<juce::SliderParameterAttachment>(*processor_.state.getParameter(str(spec(p).id)), *s));
    sliders_.push_back(std::move(s));
}

// ---- The window ----------------------------------------------------------------------

void TintiEditor::buildShapes() {
    page_->texts.push_back({{28, 206, 400, 26}, "Shape of the melody", 19, false});
    const auto shape = [this](juce::Rectangle<int> area, int process, int modes, bool large) -> PictureButton* {
        const juce::String name{shapeName(process, modes)};
        auto& b = button(area, name, [=](juce::Graphics& g, juce::Rectangle<float> a, bool on) {
            auto label = a.removeFromBottom(large ? 25.0f : 17.0f);
            drawShape(g, a.reduced(large ? 16.0f : 9.0f, large ? 7.0f : 3.0f).withTrimmedBottom(large ? 0.0f : -2.0f), process, modes, large ? 2.8f : 1.6f);
            g.setColour(kInk);
            g.setFont(sans(large ? 14.0f : 11.5f, on));
            g.drawText(name, label.withTrimmedBottom(large ? 5.0f : 3.0f), juce::Justification::centred);
        }, [this, process, modes] { set({{Param::Process, static_cast<float>(process)}, {Param::Modes, static_cast<float>(modes)}}); },
           [this, process, modes] { return value(Param::Process) == process && value(Param::Modes) == modes; });
        b.setTooltip(large ? juce::String() : name);
        return &b;
    };
    for (int i = 0; i < static_cast<int>(kShapes.size()); ++i) {
        const auto& s = kShapes[static_cast<std::size_t>(i)];
        ten_.push_back(shape({28 + (i % 5) * 214, 236 + (i / 5) * 92, 208, 84}, s.process, s.modes, true));
    }
    for (int process = 0; process < 4; ++process)
        for (int modes = 0; modes < 9; ++modes)
            all_.push_back(shape({28 + modes * 119, 236 + process * 45, 112, 41}, process, modes, false));
    allToggle_ = &button({792, 204, 300, 28}, "All 36 shapes", [this](juce::Graphics& g, juce::Rectangle<float> a, bool) {
        g.setColour(kBell);
        g.setFont(sans(14));
        g.drawText(allToggle_->getButtonText(), a, juce::Justification::centredRight);
    }, [this] { showAllShapes(!allShapes_); });
    allToggle_->frame = false;
}

void TintiEditor::showAllShapes(bool all) {
    allShapes_ = all;
    for (auto* b : ten_) b->setVisible(!all);
    for (auto* b : all_) b->setVisible(all);
    sync();
}

void TintiEditor::buildBells() {
    page_->texts.push_back({{28, 420, 400, 26}, "Where the bell answers", 19, false});
    static const char* const kNames[] = {"above", "below", "both"};
    for (int i = 0; i < 6; ++i) {
        const int side = i % 3, position = i / 3;
        const juce::String name = juce::String(position ? "far " : "") + kNames[side];
        button({28 + i * 90, 450, 84, 84}, name, [=](juce::Graphics& g, juce::Rectangle<float> a, bool on) {
            auto label = a.removeFromBottom(25);
            drawBell(g, a.reduced(9, 5), static_cast<TSide>(side), position + 1);
            g.setColour(kInk);
            g.setFont(sans(14, on));
            g.drawText(name, label.withTrimmedBottom(5), juce::Justification::centred);
        }, [this, side, position] { set({{Param::TSide, static_cast<float>(side)}, {Param::TPosition, static_cast<float>(position)}}); },
           [this, side, position] { return value(Param::TSide) == side && value(Param::TPosition) == position; });
    }
}

void TintiEditor::buildVoices() {
    page_->texts.push_back({{604, 420, 200, 26}, "Voices", 19, false});
    page_->texts.push_back({{706, 424, 110, 22}, "Loudness", 13, true});
    page_->texts.push_back({{862, 424, 90, 22}, "Octave", 13, true});
    page_->texts.push_back({{985, 424, 107, 22}, "MIDI channel", 13, true});
    const auto row = [this](int y, const juce::String& name, Param on, Param velocity, Param octave, Param channel) {
        toggle({604, y, 88, 38}, name, on);
        slider({700, y, 124, 38}, velocity, name + " loudness");
        const auto number = [this](Param p, bool sign) {
            return [this, p, sign](juce::Graphics& g, juce::Rectangle<float> a, bool) {
                g.setColour(kInk);
                g.setFont(sans(15));
                g.drawText((sign && value(p) > 0 ? "+" : "") + juce::String(value(p)), a, juce::Justification::centred);
            };
        };
        stepper({836, y, 112, 38}, name + " octave", octave, number(octave, true));
        stepper({980, y, 112, 38}, name + " MIDI channel", channel, number(channel, false));
    };
    row(450, "Melody", Param::MOn, Param::MVelocity, Param::MOctave, Param::MChannel);
    row(496, "Bell", Param::TOn, Param::TVelocity, Param::TOctave, Param::TChannel);
}

void TintiEditor::buildFooter() {
    const auto caption = [this](int x, int y, const juce::String& text) { page_->texts.push_back({{x, y, 240, 20}, text, 13, true}); };

    // The scale: choose its root on the keyboard, its mode with the arrows; dots mark its notes, bronze the chord's.
    caption(28, 554, "Scale");
    const auto key = [this](juce::Rectangle<int> area, int pc) {
        auto& b = button(area, choiceName(Param::ScaleRoot, pc), [this, pc](juce::Graphics& g, juce::Rectangle<float> a, bool on) {
            const bool black = isBlack(pc);
            g.setColour(black ? juce::Colour(0xff3A3733) : kCard);
            g.fillRoundedRectangle(a.reduced(1), 3);
            g.setColour(on ? kBell : kEdge);
            g.drawRoundedRectangle(a.reduced(1), 3, on ? 2.0f : 1.0f);
            const Scale scale = Scale::ofType(value(Param::ScaleRoot), value(Param::ScaleType));
            bool inScale = false;
            for (const int s : scale.steps) inScale = inScale || (scale.root + s) % 12 == pc;
            const bool inChord = (TintiProcessor::Live::unpack(live_).pcs >> pc) & 1;
            if (inChord) dot(g, a.getCentreX(), a.getBottom() - 13, 6, black ? juce::Colour(0xffD9A04A) : kBell);
            else if (inScale) dot(g, a.getCentreX(), a.getBottom() - 13, 3.5f, black ? kCard : kInk);
        }, [this, pc] { set(Param::ScaleRoot, static_cast<float>(pc)); }, [this, pc] { return value(Param::ScaleRoot) == pc; });
        b.frame = false;
    };
    int white = 0;
    for (int pc = 0; pc < 12; ++pc) if (!isBlack(pc)) key({28 + 35 * white++, 576, 35, 72}, pc);
    white = 0;
    for (int pc = 0; pc < 12; ++pc) { if (isBlack(pc)) key({28 + 35 * white - 11, 576, 22, 43}, pc); else ++white; }
    const auto arrow = [this](int by) {
        return [by](juce::Graphics& g, juce::Rectangle<float> a, bool) {
            juce::Path p;
            const float d = by > 0 ? 4.0f : -4.0f;
            p.startNewSubPath(a.getCentreX() - d / 2, a.getCentreY() - 6);
            p.lineTo(a.getCentreX() + d, a.getCentreY());
            p.lineTo(a.getCentreX() - d / 2, a.getCentreY() + 6);
            g.setColour(kInk);
            g.strokePath(p, juce::PathStrokeType(1.8f));
        };
    };
    const auto turn = [this](int by) { return [this, by] { set(Param::ScaleType, static_cast<float>((value(Param::ScaleType) + by + 9) % 9)); }; };
    button({28, 652, 32, 34}, "Previous scale", arrow(-1), turn(-1)).frame = false;
    button({242, 652, 32, 34}, "Next scale", arrow(1), turn(1)).frame = false;

    // One step, from the longest to the shortest.
    caption(306, 554, "One step");
    static constexpr int kSteps[] = {0, 1, 7, 2, 3, 4, 5, 6};
    for (int i = 0; i < 8; ++i) {
        const int choice = kSteps[i];
        auto& b = button({306 + i * 41, 576, 38, 46}, choiceName(Param::Division, choice) + " note", [choice](juce::Graphics& g, juce::Rectangle<float> a, bool on) {
            if (on) { g.setColour(kInk); g.fillRoundedRectangle(a, 6); }
            drawStep(g, a, choice, on ? kPaper : kInk);
        }, [this, choice] { set(Param::Division, static_cast<float>(choice)); }, [this, choice] { return value(Param::Division) == choice; });
        b.setTooltip(choiceName(Param::Division, choice));
    }
    caption(306, 632, "Note length");
    slider({300, 652, 160, 34}, Param::Gate, "Note length, as a part of the step");
    toggle({484, 652, 147, 34}, "Long last note", Param::LongFinal);

    caption(672, 554, "Longest phrase");
    stepper({666, 576, 200, 72}, "Longest phrase", Param::Length, [this](juce::Graphics& g, juce::Rectangle<float> a, bool) {
        const int n = value(Param::Length);
        for (int i = 0; i < n; ++i) {
            const float k = static_cast<float>(i) - static_cast<float>(n - 1) / 2;
            dot(g, a.getCentreX() + k * 11, a.getCentreY() - k * 4.4f, 4, kInk);
        }
    });
    caption(892, 554, "Breath between phrases");
    stepper({886, 576, 212, 72}, "Breath", Param::Breath, [this](juce::Graphics& g, juce::Rectangle<float> a, bool) {
        const float gap = 9.0f * static_cast<float>(value(Param::Breath));
        g.setColour(kChord);
        g.fillRect(a.getCentreX() - gap / 2, a.getCentreY() - 14, gap, 28.0f);
        for (const float side : {-1.0f, 1.0f})
            for (int i = 0; i < 3; ++i) dot(g, a.getCentreX() + side * (gap / 2 + 8 + static_cast<float>(i) * 11), a.getCentreY(), 4, kInk);
    });
    const auto count = [this](juce::Rectangle<int> area, Param p, const juce::String& one, const juce::String& many) {
        auto& b = button(area, many, [this, p, one, many](juce::Graphics& g, juce::Rectangle<float> a, bool) {
            g.setColour(kMute);
            g.setFont(sans(13));
            g.drawText(value(p) == 0 ? "none" : juce::String(value(p)) + (value(p) == 1 ? one : many), a, juce::Justification::centred);
        }, {});
        b.frame = false;
        b.setInterceptsMouseClicks(false, false);
        b.setWantsKeyboardFocus(false);
    };
    count({666, 654, 200, 24}, Param::Length, " note", " notes");
    count({886, 654, 212, 24}, Param::Breath, " step", " steps");
}

TintiEditor::TintiEditor(TintiProcessor& p)
    : AudioProcessorEditor(p), processor_(p), look_(std::make_unique<Look>()), page_(std::make_unique<Page>()), loop_(std::make_unique<LoopView>()) {
    setLookAndFeel(look_.get());
    values_ = processor_.values();
    live_ = processor_.live();
    page_->scaleName = [this] { return choiceName(Param::ScaleRoot, value(Param::ScaleRoot)) + " " + choiceName(Param::ScaleType, value(Param::ScaleType)).toLowerCase(); };
    page_->chordName = [this] {
        const auto held = TintiProcessor::Live::unpack(live_);
        if (held.pcs == 0) return juce::String("Hold a chord (until then, drawn on the tonic triad)");
        juce::StringArray names;
        for (int i = 0; i < 12; ++i) if ((held.pcs >> ((held.lowest + i) % 12)) & 1) names.add(choiceName(Param::ScaleRoot, (held.lowest + i) % 12));
        return "Chord " + names.joinIntoString(" ");
    };
    addAndMakeVisible(*page_);
    page_->setBounds(0, 0, kWidth, kHeight);
    loop_->setBounds(20, 62, 1080, 138);
    page_->addAndMakeVisible(*loop_);
    toggle({866, 10, 96, 36}, "Latch", Param::Latch);
    toggle({972, 10, 120, 36}, "Pass chord", Param::PassThrough);
    buildShapes();
    buildBells();
    buildVoices();
    buildFooter();
    showAllShapes(false);

    // Read before the limits below resize the window, which stores its width.
    const int width = juce::jlimit(kWidth * 6 / 10, kWidth * 2, static_cast<int>(processor_.state.state.getProperty("ui_width", kWidth * 9 / 10)));
    setResizable(true, true);
    setResizeLimits(kWidth * 6 / 10, kHeight * 6 / 10, kWidth * 2, kHeight * 2);
    getConstrainer()->setFixedAspectRatio(static_cast<double>(kWidth) / kHeight);
    setSize(width, juce::roundToInt(static_cast<double>(width) * kHeight / kWidth));
    startTimerHz(30);
}

TintiEditor::~TintiEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void TintiEditor::resized() {
    page_->setTransform(juce::AffineTransform::scale(static_cast<float>(getWidth()) / static_cast<float>(kWidth)));
    processor_.state.state.setProperty("ui_width", getWidth(), nullptr);
}

void TintiEditor::paint(juce::Graphics& g) { g.fillAll(kPaper); }
