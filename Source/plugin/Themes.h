// UI themes. Each one changes the textures, knobs and drawbar caps, not only the colours.
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

namespace bo
{
struct Theme
{
    juce::String name;
    juce::Colour bgTop, bgBottom, panel, panelEdge, text, textDim, accent, accent2, knobFace, knobRim, track;
    juce::Colour stepOff, stepSoft, stepHard, muteZone;
    std::array<juce::Colour, 3> barCaps;   // brown (sub), white (octaves), black (fifths and third)
    int knobStyle = 0;                     // 0 bakelite skirt, 1 chrome dome, 2 flat ring, 3 chicken-head
    int texture = 0;                       // 0 felt, 1 vinyl grooves, 2 wood grain, 3 tape stripes
    float corner = 6.0f;
};

const std::vector<Theme>& themes();

class OrganLookAndFeel : public juce::LookAndFeel_V4
{
public:
    OrganLookAndFeel();
    void setTheme (const Theme&);
    const Theme& theme() const { return t; }

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getSliderPopupFont (juce::Slider&) override;
    void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>& tip, const juce::Rectangle<float>& body) override;

    void paintBackdrop (juce::Graphics&, int w, int h) const;

    static juce::Font font (float h, bool bold = false);

private:
    Theme t;
};
} // namespace bo
