#pragma once

#include "PluginProcessor.h"
#include "Engraved.h"
#include "UserPresets.h"

// The panel, after the plugin's icon: a film set's clapperboard, with the studio's "Quiet Please" sign beside it.

// The slate, with the spectrum in chalk: input (grey), output (green), the noise level (red) and the threshold (dashed), 20 Hz to 20 kHz.
// The Low / High band is shaded; drag its edges to move them.
class QuietSpectrumView : public juce::Component
{
public:
    explicit QuietSpectrumView (QuietProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void tick();
    float takenDb() const;      // how much quieter the output is than the input, over the whole spectrum
private:
    float xOf (double hz) const;
    double hzOf (float x) const;
    float yOf (float db) const;
    QuietProcessor& proc;
    engraved::SharedFonts fonts;
    std::array<float, quiet::kDisplay> in {}, out {}, noise {}, thresh {};
    int lastFrames = -1;
    juce::RangedAudioParameter* dragging = nullptr;
};

// The striped sticks on top of the slate. They stand open while sound gets through and come down as the noise is taken away.
class ClapperView : public juce::Component
{
public:
    ClapperView() { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;
    void set (float hush);      // 0: everything passes, 1: all of the reduction at work
private:
    float open = 1.0f;
};

// The sign over the studio door: lit as far as the noise is being turned down, and red while the plugin listens to the noise.
class SignView : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void set (float hush, bool isLearning);
private:
    engraved::SharedFonts fonts;
    float glow = 0.0f;
    bool learning = false;
};

class QuietEditor : public juce::AudioProcessorEditor,
                    private juce::Timer
{
public:
    explicit QuietEditor (QuietProcessor&);
    ~QuietEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    struct Knob { juce::Slider s; juce::Label l; std::unique_ptr<SA> att; };

    void timerCallback() override;
    void setupKnob (Knob&, const juce::String& id, const juce::String& title, const juce::String& suffix);
    void drawStill (juce::Graphics&);

    engraved::Look look { { engraved::colour::mint, engraved::colour::steel,
                            juce::Colour (0xff2f343a), engraved::colour::paper, 10, 0.05f } };   // black knobs with white caps, like the slate; must stay the first member

    QuietProcessor& processor;
    juce::Component content;
    static constexpr int baseW = 960, baseH = 656;
    engraved::Still scene;
    juce::Typeface::Ptr nameFace;

    QuietSpectrumView spectrum;
    ClapperView clapper;
    SignView sign;
    juce::TextButton learnBtn { "Learn" }, clearBtn { "Clear print" };
    juce::Label printLabel, meterLabel;
    juce::ComboBox modeBox;
    std::unique_ptr<CA> modeAtt;
    juce::ToggleButton linkBtn { "Stereo link" }, listenBtn { "Listen to noise" };
    std::unique_ptr<BA> linkAtt, listenAtt;
    std::unique_ptr<ufx::PresetBar> presets;
    Knob reduction, sensitivity, release, smoothing, low, high, mix, output;
    float shownReduction = 0.0f;
    int blink = 0;
    bool broughtToFront = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (QuietEditor)
};
