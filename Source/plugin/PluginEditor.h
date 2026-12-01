#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "Themes.h"

namespace bo
{
class BubbleOrganContent;

// One organ drawbar: drag down to pull it out (0..8), double-click to push it in.
class Drawbar : public juce::Component, public juce::SettableTooltipClient
{
public:
    Drawbar (BubbleOrganProcessor&, BubbleOrganContent&, int index);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    int position() const { return pos; }

private:
    int valueAtY (float y) const;
    juce::Rectangle<float> slot() const;
    BubbleOrganContent& owner;
    int index;
    int pos = 0;
    float wheelAcc = 0;
    juce::ParameterAttachment attach;
};

// The 16-step bubble pattern: click a step to cycle hard / soft / rest (copies a factory
// pattern to Custom first). Shows the playhead, the hits and the downbeat mute window.
class StepGrid : public juce::Component, public juce::SettableTooltipClient
{
public:
    StepGrid (BubbleOrganProcessor&, BubbleOrganContent&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void tick();

private:
    juce::Rectangle<float> cell (int i) const;
    BubbleOrganProcessor& proc;
    BubbleOrganContent& owner;
    uint32_t lastHits = 0;
    std::array<float, kNumSteps> flash {};
};

// Drags the current pattern on the last chord out as a .mid file.
class MidiDragButton : public juce::TextButton
{
public:
    explicit MidiDragButton (BubbleOrganProcessor& p) : juce::TextButton ("DRAG MIDI"), proc (p) {}
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent& e) override { dragging = false; juce::TextButton::mouseUp (e); }

private:
    BubbleOrganProcessor& proc;
    bool dragging = false;
};

class BubbleOrganContent : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1080, H = 680;

    explicit BubbleOrganContent (BubbleOrganProcessor&);
    ~BubbleOrganContent() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    const Theme& theme() const { return lnf.theme(); }
    void refreshNow() { timerCallback(); }

private:
    struct Knob
    {
        juce::String label;
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };
    struct Panel { juce::String title; juce::Rectangle<int> bounds; };

    Knob& addKnob (const juce::String& label, const char* paramId, const juce::String& tip);
    void addBox (juce::ComboBox&, const char* paramId, std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>&, const juce::String& tip);
    void addToggle (juce::ToggleButton&, const char* paramId, std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>&, const juce::String& tip);
    void placeKnob (Knob&, int x, int y, int size = 58);
    void applyTheme (int index);
    void showPresetMenu();
    void savePresetDialog();
    void timerCallback() override;

    BubbleOrganProcessor& proc;
    OrganLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };
    std::vector<std::unique_ptr<Drawbar>> bars;
    StepGrid steps;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<Panel> panels;
    std::map<juce::String, Knob*> knobById;

    juce::ComboBox patternBox, rateBox, muteBox, muteLenBox, percHarmBox, themeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> patternAtt, rateAtt, muteAtt, muteLenAtt, percHarmAtt;
    juce::ToggleButton bubbleToggle { "BUBBLE" }, accentsToggle { "ACCENTS ONLY" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bubbleAtt, accentsAtt;
    juce::TextButton presetButton, prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" };
    MidiDragButton midiButton;
    juce::Label clockLabel, statusLabel, patternInfo;
    juce::MidiKeyboardComponent keyboard;

    juce::Image background;
    juce::String shownPreset;
    int shownPattern = -1;
    std::unique_ptr<juce::AlertWindow> saveWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BubbleOrganContent)
};

class BubbleOrganEditor : public juce::AudioProcessorEditor
{
public:
    explicit BubbleOrganEditor (BubbleOrganProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
    BubbleOrganContent& getContent() { return content; }

private:
    BubbleOrganProcessor& proc;
    BubbleOrganContent content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BubbleOrganEditor)
};
} // namespace bo
