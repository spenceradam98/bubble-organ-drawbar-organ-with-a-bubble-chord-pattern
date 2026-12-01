#include "Themes.h"

namespace bo
{
using juce::Colour;

const std::vector<Theme>& themes()
{
    static const std::vector<Theme> list = [] {
        std::vector<Theme> v;
        {
            Theme t; t.name = "Roots";
            t.bgTop = Colour (0xff1d2a1f); t.bgBottom = Colour (0xff111a13);
            t.panel = Colour (0xff223325).withAlpha (0.92f); t.panelEdge = Colour (0xff3d5a40);
            t.text = Colour (0xfff2e6c4); t.textDim = Colour (0xffa9b59a);
            t.accent = Colour (0xffe8b832); t.accent2 = Colour (0xffd2452f);
            t.knobFace = Colour (0xff2b2b26); t.knobRim = Colour (0xffe8b832); t.track = Colour (0xff15201a);
            t.stepOff = Colour (0xff17231a); t.stepSoft = Colour (0xff7d8f3a); t.stepHard = Colour (0xffe8b832);
            t.muteZone = Colour (0xffd2452f);
            t.barCaps = { Colour (0xff6b3b22), Colour (0xfff3ecdc), Colour (0xff1b1b1b) };
            t.knobStyle = 0; t.texture = 0; t.corner = 8.0f;
            v.push_back (t);
        }
        {
            Theme t; t.name = "Dub Plate";
            t.bgTop = Colour (0xff141416); t.bgBottom = Colour (0xff060607);
            t.panel = Colour (0xff1c1c20).withAlpha (0.9f); t.panelEdge = Colour (0xff3a3a44);
            t.text = Colour (0xffe8e8ee); t.textDim = Colour (0xff8a8a98);
            t.accent = Colour (0xff4fd2c8); t.accent2 = Colour (0xffff5c8a);
            t.knobFace = Colour (0xff9a9aa6); t.knobRim = Colour (0xffdcdce4); t.track = Colour (0xff0d0d10);
            t.stepOff = Colour (0xff18181d); t.stepSoft = Colour (0xff2b7f79); t.stepHard = Colour (0xff4fd2c8);
            t.muteZone = Colour (0xffff5c8a);
            t.barCaps = { Colour (0xff7a4a2c), Colour (0xffeeeeee), Colour (0xff111111) };
            t.knobStyle = 1; t.texture = 1; t.corner = 4.0f;
            v.push_back (t);
        }
        {
            Theme t; t.name = "Cabinet";
            t.bgTop = Colour (0xff5a3720); t.bgBottom = Colour (0xff3a2212);
            t.panel = Colour (0xff2a1a10).withAlpha (0.82f); t.panelEdge = Colour (0xff8a5a34);
            t.text = Colour (0xfff7ebd3); t.textDim = Colour (0xffc9a983);
            t.accent = Colour (0xfff0a43a); t.accent2 = Colour (0xffe0613a);
            t.knobFace = Colour (0xff1c120c); t.knobRim = Colour (0xfff0d9b0); t.track = Colour (0xff1e130b);
            t.stepOff = Colour (0xff24170e); t.stepSoft = Colour (0xffa86b2e); t.stepHard = Colour (0xfff0a43a);
            t.muteZone = Colour (0xffe0613a);
            t.barCaps = { Colour (0xff5b2f17), Colour (0xfffbf4e4), Colour (0xff141010) };
            t.knobStyle = 3; t.texture = 2; t.corner = 3.0f;
            v.push_back (t);
        }
        {
            Theme t; t.name = "Tape Room";
            t.bgTop = Colour (0xffe9dcc1); t.bgBottom = Colour (0xffd5c3a0);
            t.panel = Colour (0xfff4ead5).withAlpha (0.92f); t.panelEdge = Colour (0xffb59f78);
            t.text = Colour (0xff2e2a24); t.textDim = Colour (0xff76695a);
            t.accent = Colour (0xffe0682b); t.accent2 = Colour (0xff2f7d8c);
            t.knobFace = Colour (0xff35312c); t.knobRim = Colour (0xffe0682b); t.track = Colour (0xffcdbb98);
            t.stepOff = Colour (0xffe2d3b4); t.stepSoft = Colour (0xff6fa3ab); t.stepHard = Colour (0xffe0682b);
            t.muteZone = Colour (0xff2f7d8c);
            t.barCaps = { Colour (0xff7a4628), Colour (0xfffffcf4), Colour (0xff2a2622) };
            t.knobStyle = 2; t.texture = 3; t.corner = 10.0f;
            v.push_back (t);
        }
        return v;
    }();
    return list;
}

juce::Font OrganLookAndFeel::font (float h, bool bold)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}

OrganLookAndFeel::OrganLookAndFeel() { setTheme (themes()[0]); }

void OrganLookAndFeel::setTheme (const Theme& th)
{
    t = th;
    setColour (juce::Label::textColourId, t.text);
    setColour (juce::Slider::textBoxTextColourId, t.text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::textColourId, t.text);
    setColour (juce::ComboBox::arrowColourId, t.accent);
    setColour (juce::PopupMenu::backgroundColourId, t.bgBottom.brighter (0.05f));
    setColour (juce::PopupMenu::textColourId, t.text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, t.accent);
    setColour (juce::PopupMenu::highlightedTextColourId, t.bgBottom);
    setColour (juce::TextButton::textColourOffId, t.text);
    setColour (juce::TextButton::textColourOnId, t.bgBottom);
    setColour (juce::ToggleButton::textColourId, t.text);
    setColour (juce::TooltipWindow::backgroundColourId, t.bgBottom.brighter (0.1f));
    setColour (juce::TooltipWindow::textColourId, t.text);
    setColour (juce::TooltipWindow::outlineColourId, t.panelEdge);
    setColour (juce::AlertWindow::backgroundColourId, t.bgBottom);
    setColour (juce::AlertWindow::textColourId, t.text);
    setColour (juce::TextEditor::backgroundColourId, t.track);
    setColour (juce::TextEditor::textColourId, t.text);
    setColour (juce::TextEditor::outlineColourId, t.panelEdge);
    setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, t.accent.withAlpha (0.75f));
    setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, t.accent.withAlpha (0.3f));
    setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xfff6f1e6));
    setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff1a1a1a));
    setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0x66000000));
    setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colour (0x44000000));
    setColour (juce::MidiKeyboardComponent::upDownButtonBackgroundColourId, t.panel);
    setColour (juce::MidiKeyboardComponent::upDownButtonArrowColourId, t.accent);
}

void OrganLookAndFeel::paintBackdrop (juce::Graphics& g, int w, int h) const
{
    g.setGradientFill (juce::ColourGradient (t.bgTop, 0, 0, t.bgBottom, 0, (float) h, false));
    g.fillAll();
    juce::Random rng (77);
    switch (t.texture)
    {
        case 0:   // felt: fine speckle
            for (int i = 0; i < w * h / 40; ++i)
            {
                g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.035f));
                g.fillRect ((float) rng.nextInt (w), (float) rng.nextInt (h), 1.5f, 1.5f);
            }
            break;
        case 1:   // vinyl grooves from a centre off to the right
        {
            const float cx = w * 0.82f, cy = h * 0.35f;
            for (float r = 20; r < w * 1.2f; r += 2.2f)
            {
                g.setColour (juce::Colours::white.withAlpha (rng.nextFloat() * 0.025f + 0.008f));
                g.drawEllipse (cx - r, cy - r, r * 2, r * 2, 0.7f);
            }
            break;
        }
        case 2:   // wood grain
            for (int y = 0; y < h; y += 3)
            {
                juce::Path p;
                const float a = 1.5f + rng.nextFloat() * 4.0f, f = 0.004f + rng.nextFloat() * 0.01f, ph = rng.nextFloat() * 6.0f;
                p.startNewSubPath (0, (float) y);
                for (int x = 0; x <= w; x += 12) p.lineTo ((float) x, y + a * std::sin (x * f + ph));
                g.setColour (juce::Colours::black.withAlpha (0.05f + rng.nextFloat() * 0.07f));
                g.strokePath (p, juce::PathStrokeType (1.0f + rng.nextFloat()));
            }
            break;
        case 3:   // tape stripes along the top and bottom
        {
            const juce::Colour c[3] = { t.accent, t.accent2, t.text.withAlpha (0.6f) };
            for (int i = 0; i < 3; ++i)
            {
                g.setColour (c[i].withAlpha (0.55f));
                g.fillRect (0.0f, 6.0f + i * 7.0f, (float) w, 4.0f);
                g.fillRect (0.0f, (float) h - 10.0f - i * 7.0f, (float) w, 4.0f);
            }
            break;
        }
        default: break;
    }
}

void OrganLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3.0f);
    const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float ang = start + pos * (end - start);
    const bool enabled = s.isEnabled();

    // value arc
    {
        juce::Path track, val;
        track.addCentredArc (c.x, c.y, r, r, 0, start, end, true);
        g.setColour (t.track);
        g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const bool bip = s.getProperties()["bipolar"];
        const float from = bip ? (start + end) * 0.5f : start;
        val.addCentredArc (c.x, c.y, r, r, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
        g.setColour (enabled ? t.accent : t.textDim);
        g.strokePath (val, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    const float kr = r * 0.74f;
    auto pointer = [&] (float len, float width, juce::Colour col)
    {
        juce::Path p;
        p.addRoundedRectangle (-width * 0.5f, -len, width, len * 0.62f, width * 0.5f);
        g.setColour (col);
        g.fillPath (p, juce::AffineTransform::rotation (ang).translated (c.x, c.y));
    };
    switch (t.knobStyle)
    {
        case 0:   // bakelite skirt knob
            g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillEllipse (c.x - kr, c.y - kr + 2, kr * 2, kr * 2);
            g.setGradientFill (juce::ColourGradient (t.knobFace.brighter (0.35f), c.x, c.y - kr, t.knobFace.darker (0.4f), c.x, c.y + kr, false));
            g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
            for (int i = 0; i < 24; ++i)
            {
                const float a = i * juce::MathConstants<float>::twoPi / 24;
                g.setColour (juce::Colours::black.withAlpha (0.25f));
                g.drawLine (c.x + std::sin (a) * kr * 0.86f, c.y - std::cos (a) * kr * 0.86f, c.x + std::sin (a) * kr, c.y - std::cos (a) * kr, 1.0f);
            }
            g.setColour (t.knobFace.brighter (0.15f)); g.fillEllipse (c.x - kr * 0.66f, c.y - kr * 0.66f, kr * 1.32f, kr * 1.32f);
            pointer (kr * 0.95f, 2.6f, t.knobRim);
            break;
        case 1:   // chrome dome
            g.setGradientFill (juce::ColourGradient (t.knobRim, c.x - kr * 0.5f, c.y - kr * 0.7f, t.knobFace.darker (0.6f), c.x + kr * 0.5f, c.y + kr, true));
            g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
            g.setColour (juce::Colours::white.withAlpha (0.4f)); g.fillEllipse (c.x - kr * 0.45f, c.y - kr * 0.7f, kr * 0.6f, kr * 0.35f);
            pointer (kr * 0.9f, 2.2f, t.accent);
            break;
        case 2:   // flat ring
            g.setColour (t.knobFace); g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
            g.setColour (t.knobRim); g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 2.0f);
            {
                const float dx = std::sin (ang) * kr * 0.62f, dy = -std::cos (ang) * kr * 0.62f;
                g.setColour (t.knobRim); g.fillEllipse (c.x + dx - 3, c.y + dy - 3, 6, 6);
            }
            break;
        default:  // chicken-head
        {
            g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillEllipse (c.x - kr * 0.8f, c.y - kr * 0.8f + 2, kr * 1.6f, kr * 1.6f);
            g.setColour (t.knobFace); g.fillEllipse (c.x - kr * 0.8f, c.y - kr * 0.8f, kr * 1.6f, kr * 1.6f);
            juce::Path p;
            p.startNewSubPath (0, -kr * 1.05f);
            p.lineTo (kr * 0.32f, kr * 0.2f); p.lineTo (0, kr * 0.55f); p.lineTo (-kr * 0.32f, kr * 0.2f); p.closeSubPath();
            g.setColour (t.knobFace.brighter (0.25f));
            g.fillPath (p, juce::AffineTransform::rotation (ang).translated (c.x, c.y));
            pointer (kr * 1.0f, 2.0f, t.knobRim);
            break;
        }
    }
}

void OrganLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? t.accent : t.track);
    g.fillRoundedRectangle (r, t.corner * 0.6f);
    g.setColour (highlighted ? t.accent : t.panelEdge);
    g.drawRoundedRectangle (r, t.corner * 0.6f, 1.0f);
    g.setColour (on ? t.bgBottom : t.text);
    g.setFont (font (12.5f, true));
    g.drawText (b.getButtonText(), r, juce::Justification::centred);
}

void OrganLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? t.accent : (down ? t.accent.withAlpha (0.4f) : t.track));
    g.fillRoundedRectangle (r, t.corner * 0.6f);
    g.setColour (highlighted ? t.accent : t.panelEdge);
    g.drawRoundedRectangle (r, t.corner * 0.6f, 1.0f);
}

void OrganLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (1.0f);
    g.setColour (t.track); g.fillRoundedRectangle (r, t.corner * 0.6f);
    g.setColour (box.hasKeyboardFocus (true) ? t.accent : t.panelEdge); g.drawRoundedRectangle (r, t.corner * 0.6f, 1.0f);
    juce::Path arrow;
    const float ax = (float) w - 14, ay = h * 0.5f;
    arrow.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (t.accent); g.fillPath (arrow);
}

juce::Font OrganLookAndFeel::getComboBoxFont (juce::ComboBox&) { return font (13.0f); }
juce::Font OrganLookAndFeel::getTextButtonFont (juce::TextButton&, int) { return font (12.5f, true); }
juce::Font OrganLookAndFeel::getPopupMenuFont() { return font (14.0f); }
juce::Font OrganLookAndFeel::getLabelFont (juce::Label&) { return font (12.5f); }
juce::Font OrganLookAndFeel::getSliderPopupFont (juce::Slider&) { return font (13.0f, true); }

void OrganLookAndFeel::drawBubble (juce::Graphics& g, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>& body)
{
    g.setColour (t.bgBottom.brighter (0.1f)); g.fillRoundedRectangle (body, 4.0f);
    g.setColour (t.accent); g.drawRoundedRectangle (body, 4.0f, 1.0f);
}
} // namespace bo
