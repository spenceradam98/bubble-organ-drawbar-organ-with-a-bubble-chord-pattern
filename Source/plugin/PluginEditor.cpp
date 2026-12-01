#include "PluginEditor.h"

namespace bo
{
static juce::Font fnt (float h, bool bold = false) { return OrganLookAndFeel::font (h, bold); }

// =============================================================================== Drawbar
Drawbar::Drawbar (BubbleOrganProcessor& p, BubbleOrganContent& o, int i)
    : owner (o), index (i),
      attach (*p.apvts.getParameter (paramDefs()[Bar16 + i].id), [this] (float v) { pos = juce::roundToInt (v); repaint(); }, nullptr)
{
    attach.sendInitialUpdate();
    setTooltip (juce::String ("Drawbar ") + barFootage (i) + ": drag down to pull it out (0 to 8), double-click to push it in.");
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
}

juce::Rectangle<float> Drawbar::slot() const
{
    return getLocalBounds().toFloat().withTrimmedTop (4).withTrimmedBottom (22).reduced (6, 0);
}

int Drawbar::valueAtY (float y) const
{
    const auto s = slot();
    const float unit = (s.getHeight() - 52.0f) / 8.0f;
    return juce::jlimit (0, 8, juce::roundToInt ((y - s.getY() - 26.0f) / unit));
}

void Drawbar::mouseDown (const juce::MouseEvent& e) { attach.beginGesture(); mouseDrag (e); }
void Drawbar::mouseDrag (const juce::MouseEvent& e) { const int v = valueAtY ((float) e.y); if (v != pos) attach.setValueAsPartOfGesture ((float) v); }
void Drawbar::mouseUp (const juce::MouseEvent&) { attach.endGesture(); }
void Drawbar::mouseDoubleClick (const juce::MouseEvent&) { attach.setValueAsCompleteGesture (0.0f); }
void Drawbar::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    wheelAcc += w.deltaY * (w.isReversed ? -1.0f : 1.0f);
    if (std::abs (wheelAcc) >= 0.12f)
    {
        attach.setValueAsCompleteGesture ((float) juce::jlimit (0, 8, pos + (wheelAcc < 0 ? 1 : -1)));
        wheelAcc = 0;
    }
}

void Drawbar::paint (juce::Graphics& g)
{
    const auto& t = owner.theme();
    const auto s = slot();
    // slot
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (s.withWidth (s.getWidth()).reduced (s.getWidth() * 0.28f, 0), 3.0f);
    // rod pulled out to `pos`
    const float unit = (s.getHeight() - 52.0f) / 8.0f;
    const float rodW = s.getWidth() * 0.34f;
    const float rodBottom = s.getY() + 26.0f + pos * unit;
    const auto rod = juce::Rectangle<float> (s.getCentreX() - rodW * 0.5f, s.getY(), rodW, rodBottom - s.getY());
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd9d9d9), rod.getX(), 0, juce::Colour (0xff8e8e8e), rod.getRight(), 0, false));
    g.fillRect (rod);
    g.setFont (fnt (9.5f, true));
    for (int n = 1; n <= pos; ++n)
    {
        const float y = s.getY() + 26.0f + (n - 0.5f) * unit;
        g.setColour (juce::Colour (0xff303030));
        g.drawText (juce::String (n), juce::Rectangle<float> (rod.getX(), y - 6, rod.getWidth(), 12), juce::Justification::centred);
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.drawHorizontalLine ((int) (y + unit * 0.5f), rod.getX(), rod.getRight());
    }
    // cap
    const int capIdx = index < 2 ? 0 : ((index == 4 || index == 6 || index == 7) ? 2 : 1);
    const auto cap = juce::Rectangle<float> (s.getX(), rodBottom - 4.0f, s.getWidth(), 26.0f);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (cap.translated (0, 2), 5.0f);
    const auto cc = t.barCaps[(size_t) capIdx];
    g.setGradientFill (juce::ColourGradient (cc.brighter (0.25f), 0, cap.getY(), cc.darker (0.3f), 0, cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 5.0f);
    g.setColour (capIdx == 1 ? juce::Colour (0xff222222) : juce::Colour (0xffeeeeee));
    g.setFont (fnt (10.5f, true));
    g.drawText (barFootage (index), cap, juce::Justification::centred);
    // value under the slot
    g.setColour (pos > 0 ? t.accent : t.textDim);
    g.setFont (fnt (13.0f, true));
    g.drawText (juce::String (pos), getLocalBounds().toFloat().removeFromBottom (18), juce::Justification::centred);
}

// =============================================================================== StepGrid
StepGrid::StepGrid (BubbleOrganProcessor& p, BubbleOrganContent& o) : proc (p), owner (o)
{
    setTooltip ("Click a step to cycle hard, soft and rest. Editing a factory pattern copies it to Custom. "
                "Red marks the downbeat mute window: hits there are skipped.");
}

juce::Rectangle<float> StepGrid::cell (int i) const
{
    const auto r = getLocalBounds().toFloat().withTrimmedTop (16);
    const float gap = 4.0f, beatGap = 10.0f;
    const float w = (r.getWidth() - gap * 12 - beatGap * 3) / (float) kNumSteps;
    const float x = r.getX() + i * (w + gap) - (i / 4) * gap + (i / 4) * beatGap;
    return { x, r.getY(), w, r.getHeight() };
}

void StepGrid::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < kNumSteps; ++i)
        if (cell (i).contains (e.position)) { proc.cycleStep (i); repaint(); return; }
}

void StepGrid::tick()
{
    const auto& eng = proc.getEngine();
    const uint32_t h = eng.uiHits.load();
    if (h != lastHits)
    {
        lastHits = h;
        const int s = eng.uiLastHitStep.load();
        if (juce::isPositiveAndBelow (s, kNumSteps)) flash[(size_t) s] = 1.0f;
    }
    for (auto& f : flash) f *= 0.82f;
    repaint();
}

void StepGrid::paint (juce::Graphics& g)
{
    const auto& t = owner.theme();
    const int mode = juce::roundToInt (proc.value (DownMute)), ml = juce::roundToInt (proc.value (MuteLen));
    const double sl = stepBeats (juce::roundToInt (proc.value (Rate)));
    const double sw = proc.value (Swing);
    const int play = proc.getEngine().uiStep.load();
    const char* counts[4] = { "", "e", "&", "a" };
    for (int i = 0; i < kNumSteps; ++i)
    {
        const auto c = cell (i);
        const int v = proc.stepValueAt (i);
        // a step is muted if it lands in the window in any bar the pattern covers
        bool muted = false;
        for (int rep = 0; rep < 4 && ! muted; ++rep)
            muted = inMuteWindow (mode, ml, stepStart (i + rep * kNumSteps, sl, sw), 4.0);
        g.setColour (v == 2 ? t.stepHard : (v == 1 ? t.stepSoft : t.stepOff));
        const float hgt = v == 1 ? c.getHeight() * 0.62f : c.getHeight();
        const auto body = c.withTrimmedTop (c.getHeight() - hgt);
        g.fillRoundedRectangle (body, 4.0f);
        if (flash[(size_t) i] > 0.02f)
        {
            g.setColour (juce::Colours::white.withAlpha (0.55f * flash[(size_t) i]));
            g.fillRoundedRectangle (body, 4.0f);
        }
        if (muted)
        {
            g.saveState();
            g.reduceClipRegion (c.toNearestInt());
            g.setColour (t.muteZone.withAlpha (0.7f));
            for (float d = -c.getHeight(); d < c.getWidth(); d += 7.0f)
                g.drawLine (c.getX() + d, c.getBottom(), c.getX() + d + c.getHeight(), c.getY(), 1.6f);
            g.restoreState();
        }
        g.setColour (i == play ? t.accent : t.panelEdge);
        g.drawRoundedRectangle (c, 4.0f, i == play ? 2.2f : 1.0f);
        g.setColour (i % 4 == 0 ? t.text : t.textDim);
        g.setFont (fnt (11.0f, i % 4 == 0));
        g.drawText (i % 4 == 0 ? juce::String (i / 4 + 1) : juce::String (counts[i % 4]),
                    juce::Rectangle<float> (c.getX(), 0, c.getWidth(), 14), juce::Justification::centred);
    }
}

// =============================================================================== MidiDragButton
void MidiDragButton::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    const auto f = proc.exportPatternMidi (4);
    if (f.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}

// =============================================================================== Content
BubbleOrganContent::BubbleOrganContent (BubbleOrganProcessor& p)
    : proc (p), steps (p, *this), midiButton (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);

    panels = {
        { "DRAWBARS", { 16, 70, 418, 300 } },
        { "VOICE", { 446, 70, 250, 300 } },
        { "TONE", { 708, 70, 356, 300 } },
        { "BUBBLE", { 16, 382, 700, 196 } },
        { "SPRING SEND", { 728, 382, 336, 196 } },
    };

    for (int i = 0; i < kNumBars; ++i)
    {
        bars.push_back (std::make_unique<Drawbar> (proc, *this, i));
        addAndMakeVisible (*bars.back());
    }
    addAndMakeVisible (steps);

    addKnob ("CLICK", "click", "Key click: the contact noise when a key goes down (and softly when it comes up).");
    addKnob ("PERC", "perc", "Percussion: an extra harmonic that decays while the key is held. Retriggers on every bubble hit.");
    addKnob ("DECAY", "perc_decay", "Percussion decay time (to -40 dB).");
    addKnob ("VELOCITY", "velocity", "How much key velocity changes the level. 0 = organ-style, no velocity.");
    addKnob ("RELEASE", "release", "Release time when a key or a bubble gate closes.");
    addKnob ("DRIVE", "drive", "Valve-style overdrive on the main output.");
    addKnob ("TONE", "tone", "Low-pass tone control on the main output.");
    addKnob ("CHORUS", "chorus", "Stereo chorus on the main output. The spring send stays dry.");
    addKnob ("OUTPUT", "output", "Main output level.");
    addKnob ("FREE BPM", "tempo", "Tempo for the bubble when the host isn't playing (and in the standalone app).");
    addKnob ("GATE", "gate", "Length of each bubble hit, as a fraction of its step.");
    addKnob ("SWING", "swing", "Delays every second step: 50% straight, 66% triplet feel, 75% dotted.");
    addKnob ("ACCENT", "accent", "How much quieter the soft steps are than the hard ones.");
    addKnob ("SEND", "send_level", "Level of the Spring Send output (second stereo output bus).");
    addKnob ("LOW CUT", "send_lo", "High-pass on the send, so the spring doesn't boom.");
    addKnob ("HIGH CUT", "send_hi", "Low-pass on the send, so the spring doesn't hiss.");

    addBox (percHarmBox, "perc_harm", percHarmAtt, "Percussion harmonic: 2nd (4') or 3rd (2 2/3').");
    addBox (patternBox, "pattern", patternAtt, "Bubble pattern. Custom plays the steps you click in the grid.");
    addBox (rateBox, "rate", rateAtt, "Step size: Half = 8ths, Normal = 16ths, Double = 32nds.");
    addBox (muteBox, "down_mute", muteAtt, "Downbeat mute: keeps beat 1 (or 1 and 3, or every beat) clear for the bass and kick.");
    addBox (muteLenBox, "mute_len", muteLenAtt, "How long the downbeat mute window lasts.");
    addToggle (bubbleToggle, "bubble_on", bubbleAtt, "On: held chords play the bubble pattern in time. Off: the organ plays while you hold the keys.");
    addToggle (accentsToggle, "send_accents", accentsAtt, "Only the hard (accented) hits go to the spring send.");

    themeBox.addItemList ([] { juce::StringArray s; for (const auto& t : themes()) s.add (t.name); return s; }(), 1);
    themeBox.onChange = [this] { applyTheme (themeBox.getSelectedItemIndex()); };
    themeBox.setTooltip ("UI theme");
    addAndMakeVisible (themeBox);

    presetButton.onClick = [this] { showPresetMenu(); };
    prevButton.onClick = [this] { proc.stepPreset (-1); };
    nextButton.onClick = [this] { proc.stepPreset (1); };
    saveButton.onClick = [this] { savePresetDialog(); };
    midiButton.setTooltip ("Drag the pattern (4 bars, on the last chord you played) into your DAW as a MIDI clip.");
    for (auto* b : { &presetButton, &prevButton, &nextButton, &saveButton, (juce::TextButton*) &midiButton }) addAndMakeVisible (*b);

    for (auto* l : { &clockLabel, &statusLabel, &patternInfo })
    {
        l->setFont (fnt (12.5f));
        l->setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (*l);
    }
    patternInfo.setFont (fnt (12.0f));

    keyboard.setKeyWidth ((W - 32) / 43.0f);
    keyboard.setAvailableRange (24, 96);
    keyboard.setLowestVisibleKey (36);
    keyboard.setOctaveForMiddleC (4);
    addAndMakeVisible (keyboard);

    applyTheme (proc.themeIndex);
    themeBox.setSelectedItemIndex (proc.themeIndex, juce::dontSendNotification);
    setSize (W, H);
    startTimerHz (30);
}

BubbleOrganContent::~BubbleOrganContent()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

BubbleOrganContent::Knob& BubbleOrganContent::addKnob (const juce::String& label, const char* paramId, const juce::String& tip)
{
    auto k = std::make_unique<Knob>();
    k->label = label;
    k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    k->slider.setPopupDisplayEnabled (true, true, this);
    k->slider.setTooltip (tip);
    k->attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, paramId, k->slider);
    addAndMakeVisible (k->slider);
    knobById[paramId] = k.get();
    knobs.push_back (std::move (k));
    return *knobs.back();
}

void BubbleOrganContent::addBox (juce::ComboBox& box, const char* paramId, std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>& att, const juce::String& tip)
{
    box.addItemList (juce::StringArray::fromTokens (paramDefs()[paramIndex (paramId)].choices, "|", ""), 1);
    box.setTooltip (tip);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, paramId, box);
    addAndMakeVisible (box);
}

void BubbleOrganContent::addToggle (juce::ToggleButton& b, const char* paramId, std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att, const juce::String& tip)
{
    b.setTooltip (tip);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, paramId, b);
    addAndMakeVisible (b);
}

void BubbleOrganContent::placeKnob (Knob& k, int x, int y, int size)
{
    k.slider.setBounds (x, y, size, size);
}

void BubbleOrganContent::resized()
{
    // header
    presetButton.setBounds (300, 16, 230, 28);
    prevButton.setBounds (266, 16, 30, 28);
    nextButton.setBounds (534, 16, 30, 28);
    saveButton.setBounds (570, 16, 60, 28);
    midiButton.setBounds (640, 16, 100, 28);
    clockLabel.setBounds (752, 16, 170, 28);
    themeBox.setBounds (934, 16, 130, 28);

    // drawbars
    {
        const auto r = panels[0].bounds.withTrimmedTop (30).reduced (10, 6);
        const int w = r.getWidth() / kNumBars;
        for (int i = 0; i < kNumBars; ++i) bars[(size_t) i]->setBounds (r.getX() + i * w, r.getY(), w, r.getHeight());
    }
    auto K = [this] (const char* id) -> Knob& { return *knobById[id]; };
    // voice
    {
        const auto r = panels[1].bounds;
        placeKnob (K ("click"), r.getX() + 16, r.getY() + 44);
        placeKnob (K ("perc"), r.getX() + 96, r.getY() + 44);
        placeKnob (K ("perc_decay"), r.getX() + 176, r.getY() + 44);
        percHarmBox.setBounds (r.getX() + 96, r.getY() + 128, 138, 24);
        placeKnob (K ("velocity"), r.getX() + 16, r.getY() + 190);
        placeKnob (K ("release"), r.getX() + 96, r.getY() + 190);
    }
    // tone
    {
        const auto r = panels[2].bounds;
        placeKnob (K ("drive"), r.getX() + 20, r.getY() + 44, 64);
        placeKnob (K ("tone"), r.getX() + 104, r.getY() + 44, 64);
        placeKnob (K ("chorus"), r.getX() + 188, r.getY() + 44, 64);
        placeKnob (K ("output"), r.getX() + 272, r.getY() + 44, 64);
        placeKnob (K ("tempo"), r.getX() + 20, r.getY() + 190);
        statusLabel.setBounds (r.getX() + 100, r.getY() + 196, 240, 50);
    }
    // bubble
    {
        const auto r = panels[3].bounds;
        bubbleToggle.setBounds (r.getX() + 110, r.getY() + 6, 80, 22);
        patternBox.setBounds (r.getX() + 14, r.getY() + 38, 150, 24);
        rateBox.setBounds (r.getX() + 172, r.getY() + 38, 90, 24);
        muteBox.setBounds (r.getX() + 270, r.getY() + 38, 120, 24);
        muteLenBox.setBounds (r.getX() + 398, r.getY() + 38, 72, 24);
        placeKnob (K ("gate"), r.getX() + 480, r.getY() + 30, 52);
        placeKnob (K ("swing"), r.getX() + 550, r.getY() + 30, 52);
        placeKnob (K ("accent"), r.getX() + 620, r.getY() + 30, 52);
        steps.setBounds (r.getX() + 14, r.getY() + 114, r.getWidth() - 28, 56);
        patternInfo.setBounds (r.getX() + 14, r.getY() + 172, r.getWidth() - 28, 22);
    }
    // send
    {
        const auto r = panels[4].bounds;
        placeKnob (K ("send_level"), r.getX() + 20, r.getY() + 44, 64);
        placeKnob (K ("send_lo"), r.getX() + 132, r.getY() + 44, 64);
        placeKnob (K ("send_hi"), r.getX() + 244, r.getY() + 44, 64);
        accentsToggle.setBounds (r.getX() + 20, r.getY() + 150, 130, 26);
    }
    keyboard.setBounds (16, 590, W - 32, 76);
    background = {};
}

void BubbleOrganContent::paint (juce::Graphics& g)
{
    const auto& t = theme();
    if (! background.isValid())
    {
        background = juce::Image (juce::Image::RGB, W, H, true);
        juce::Graphics bg (background);
        lnf.paintBackdrop (bg, W, H);
    }
    g.drawImageAt (background, 0, 0);

    // title
    g.setColour (t.text);
    g.setFont (fnt (26.0f, true));
    g.drawText ("BUBBLE ORGAN", 18, 12, 240, 34, juce::Justification::centredLeft);
    g.setColour (t.accent);
    for (int i = 0; i < 3; ++i) g.fillEllipse (232.0f + i * 9.0f, 34.0f - i * 6.0f, 6.0f - i, 6.0f - i);

    for (const auto& p : panels)
    {
        const auto r = p.bounds.toFloat();
        g.setColour (t.panel); g.fillRoundedRectangle (r, t.corner);
        g.setColour (t.panelEdge); g.drawRoundedRectangle (r, t.corner, 1.0f);
        g.setColour (t.accent); g.setFont (fnt (13.0f, true));
        g.drawText (p.title, p.bounds.getX() + 12, p.bounds.getY() + 6, 200, 20, juce::Justification::centredLeft);
    }
    // knob labels
    g.setFont (fnt (11.0f, true));
    for (const auto& k : knobs)
    {
        if (! k->slider.isVisible()) continue;
        const auto b = k->slider.getBounds();
        g.setColour (t.textDim);
        g.drawText (k->label, b.getX() - 14, b.getBottom() + 1, b.getWidth() + 28, 14, juce::Justification::centred);
        g.setColour (t.text);
        g.drawText (k->slider.getTextFromValue (k->slider.getValue()), b.getX() - 14, b.getBottom() + 14, b.getWidth() + 28, 14, juce::Justification::centred);
    }
    g.setColour (t.textDim); g.setFont (fnt (11.0f, true));
    const auto vb = panels[1].bounds;
    g.drawText ("HARMONIC", vb.getX() + 14, vb.getY() + 128, 80, 24, juce::Justification::centredLeft);
    const auto bb = panels[3].bounds;
    g.drawText ("PATTERN", bb.getX() + 14, bb.getY() + 64, 150, 14, juce::Justification::centredLeft);
    g.drawText ("RATE", bb.getX() + 172, bb.getY() + 64, 90, 14, juce::Justification::centredLeft);
    g.drawText ("DOWNBEAT MUTE", bb.getX() + 270, bb.getY() + 64, 200, 14, juce::Justification::centredLeft);

    // send meter: shows how much of the organ is going to the spring
    const auto sb = panels[4].bounds;
    g.setColour (t.textDim);
    g.drawText ("Plugin output 2: dry mono send", sb.getX() + 160, sb.getY() + 150, 170, 28, juce::Justification::centredLeft, false);
}

void BubbleOrganContent::applyTheme (int index)
{
    index = juce::jlimit (0, (int) themes().size() - 1, index);
    proc.themeIndex = index;
    lnf.setTheme (themes()[(size_t) index]);
    background = {};
    statusLabel.setColour (juce::Label::textColourId, lnf.theme().textDim);
    patternInfo.setColour (juce::Label::textColourId, lnf.theme().textDim);
    sendLookAndFeelChange();
    repaint();
}

void BubbleOrganContent::showPresetMenu()
{
    juce::PopupMenu m, user;
    const auto& f = factoryPresets();
    for (int i = 0; i < (int) f.size(); ++i)
        m.addItem (i + 1, f[(size_t) i].name, true, proc.getPresetName() == f[(size_t) i].name);
    const auto files = proc.userPresets();
    for (int i = 0; i < files.size(); ++i) user.addItem (1000 + i, files[i].getFileNameWithoutExtension());
    if (files.isEmpty()) user.addItem (999, "(none saved yet)", false);
    m.addSeparator();
    m.addSubMenu ("User", user);
    m.addItem (2000, "Open preset folder");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetButton), [this, files] (int r)
    {
        if (r >= 1 && r < 1000) proc.loadFactoryPreset (r - 1);
        else if (r >= 1000 && r < 2000) proc.loadUserPreset (files[r - 1000]);
        else if (r == 2000) { BubbleOrganProcessor::userPresetFolder().createDirectory(); BubbleOrganProcessor::userPresetFolder().startAsProcess(); }
    });
}

void BubbleOrganContent::savePresetDialog()
{
    saveWindow = std::make_unique<juce::AlertWindow> ("Save preset", "Name:", juce::MessageBoxIconType::NoIcon, this);
    saveWindow->addTextEditor ("name", proc.getPresetName());
    saveWindow->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    saveWindow->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    saveWindow->enterModalState (true, juce::ModalCallbackFunction::create ([this] (int r)
    {
        if (r == 1 && saveWindow != nullptr) proc.saveUserPreset (saveWindow->getTextEditorContents ("name"));
        saveWindow.reset();
    }), false);
}

void BubbleOrganContent::timerCallback()
{
    const auto& eng = proc.getEngine();
    if (proc.getPresetName() != shownPreset)
    {
        shownPreset = proc.getPresetName();
        presetButton.setButtonText (shownPreset);
    }
    const int pat = juce::roundToInt (proc.value (Pattern));
    if (pat != shownPattern)
    {
        shownPattern = pat;
        patternInfo.setText (pat == kCustomPattern ? juce::String ("Custom: click the steps to write your own.") : juce::String (factoryPattern (pat).description), juce::dontSendNotification);
    }
    const bool bubble = proc.value (BubbleOn) > 0.5f;
    const bool hostClock = eng.uiHostClock.load();
    clockLabel.setText (bubble ? (hostClock ? juce::String ("CLOCK: HOST") : "CLOCK: FREE " + juce::String (proc.value (Tempo), 0) + " BPM")
                               : juce::String ("SUSTAIN MODE"), juce::dontSendNotification);
    clockLabel.setColour (juce::Label::textColourId, hostClock ? theme().accent : theme().textDim);
    juce::String st;
    st << eng.uiVoices.load() << " voices sounding";
    if (bubble) st << ", " << eng.uiHeld.load() << " notes armed";
    if (eng.uiMuted.load()) st << "\nDOWNBEAT MUTE";
    statusLabel.setText (st, juce::dontSendNotification);
    for (auto* c : { &patternBox, &rateBox })
        c->setAlpha (bubble ? 1.0f : 0.45f);
    steps.setAlpha (bubble ? 1.0f : 0.45f);
    steps.tick();
    repaint (panels[2].bounds);   // knob value text
    repaint (panels[1].bounds);
    repaint (panels[3].bounds.withHeight (100));
    repaint (panels[4].bounds);
}

// =============================================================================== Editor
BubbleOrganEditor::BubbleOrganEditor (BubbleOrganProcessor& p)
    : AudioProcessorEditor (p), proc (p), content (p)
{
    addAndMakeVisible (content);
    setResizable (true, true);
    setResizeLimits (BubbleOrganContent::W * 6 / 10, BubbleOrganContent::H * 6 / 10, BubbleOrganContent::W * 2, BubbleOrganContent::H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) BubbleOrganContent::W / BubbleOrganContent::H);
    setSize (juce::roundToInt (BubbleOrganContent::W * proc.uiScale), juce::roundToInt (BubbleOrganContent::H * proc.uiScale));
}

void BubbleOrganEditor::resized()
{
    const float s = (float) getWidth() / (float) BubbleOrganContent::W;
    proc.uiScale = s;
    content.setTransform (juce::AffineTransform::scale (s));
    content.setBounds (0, 0, BubbleOrganContent::W, BubbleOrganContent::H);
}
} // namespace bo
