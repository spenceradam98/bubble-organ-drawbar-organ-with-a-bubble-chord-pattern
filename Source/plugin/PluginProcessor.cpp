#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace bo
{
juce::AudioProcessor::BusesProperties BubbleOrganProcessor::makeBuses()
{
    return BusesProperties()
        .withOutput ("Main", juce::AudioChannelSet::stereo(), true)
        .withOutput ("Spring Send", juce::AudioChannelSet::stereo(), true);
}

juce::AudioProcessorValueTreeState::ParameterLayout BubbleOrganProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < NumParams; ++i)
    {
        const auto& d = paramDefs()[i];
        const juce::ParameterID pid { d.id, 1 };
        switch (d.kind)
        {
            case Kind::Float:
            {
                juce::NormalisableRange<float> r (d.min, d.max);
                if (d.centre > 0) r.setSkewForCentre (d.centre);
                const juce::String unit (d.unit);
                auto attrs = juce::AudioParameterFloatAttributes().withLabel (unit == "%" ? "" : unit)
                    .withStringFromValueFunction ([unit] (float v, int)
                    {
                        if (unit == "%") return juce::String (juce::roundToInt (v * 100.0f)) + "%";
                        if (unit == "dB") return v <= -47.9f ? juce::String ("-inf dB") : juce::String (v, 1) + " dB";
                        if (unit == "Hz") return v >= 1000 ? juce::String (v / 1000.0f, 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
                        if (unit == "ms") return juce::String (juce::roundToInt (v)) + " ms";
                        if (unit == "s") return juce::String (v, 2) + " s";
                        if (unit == "bpm") return juce::String (v, 1) + " bpm";
                        return juce::String (juce::roundToInt (v * 100.0f)) + "%";
                    });
                layout.add (std::make_unique<juce::AudioParameterFloat> (pid, d.name, r, d.def, attrs));
                break;
            }
            case Kind::Int:
                layout.add (std::make_unique<juce::AudioParameterInt> (pid, d.name, (int) d.min, (int) d.max, (int) d.def));
                break;
            case Kind::Bool:
                layout.add (std::make_unique<juce::AudioParameterBool> (pid, d.name, d.def > 0.5f));
                break;
            case Kind::Choice:
                layout.add (std::make_unique<juce::AudioParameterChoice> (pid, d.name, juce::StringArray::fromTokens (d.choices, "|", ""), (int) d.def));
                break;
        }
    }
    return layout;
}

BubbleOrganProcessor::BubbleOrganProcessor()
    : AudioProcessor (makeBuses()),
      apvts (*this, nullptr, "BubbleOrgan", createLayout())
{
    for (int i = 0; i < NumParams; ++i) raw[(size_t) i] = apvts.getRawParameterValue (paramDefs()[i].id);
    for (auto& n : lastChord) n.store (0);
    const int c[3] = { 60, 64, 67 };
    for (int i = 0; i < 3; ++i) lastChord[(size_t) i].store (c[i]);
    lastChordSize.store (3);
    heldNow.reserve (128);
}

bool BubbleOrganProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo() && l.getMainOutputChannelSet() != juce::AudioChannelSet::mono()) return false;
    if (l.outputBuses.size() > 1)
    {
        const auto send = l.outputBuses[1];
        if (! send.isDisabled() && send != juce::AudioChannelSet::stereo() && send != juce::AudioChannelSet::mono()) return false;
    }
    return l.inputBuses.isEmpty() || l.getMainInputChannelSet().isDisabled();
}

void BubbleOrganProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, juce::jmax (16, samplesPerBlock));
    scratchL.assign ((size_t) juce::jmax (16, samplesPerBlock), 0.0f);
    scratchR = scratchL;
    events.reserve (512);
    keyboardState.reset();
}

std::array<float, NumParams> BubbleOrganProcessor::currentValues() const
{
    std::array<float, NumParams> v {};
    for (int i = 0; i < NumParams; ++i) v[(size_t) i] = raw[(size_t) i]->load();
    return v;
}

void BubbleOrganProcessor::setValue (int p, float plain)
{
    if (auto* prm = apvts.getParameter (paramDefs()[p].id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
}

void BubbleOrganProcessor::applyValues (const std::array<float, NumParams>& v)
{
    for (int i = 0; i < NumParams; ++i) setValue (i, v[(size_t) i]);
}

void BubbleOrganProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    events.clear();
    bool chordChanged = false;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        MidiEvent e;
        e.offset = juce::jlimit (0, juce::jmax (0, n - 1), meta.samplePosition);
        if (m.isNoteOn())
        {
            e.type = MidiEvent::NoteOn; e.note = m.getNoteNumber(); e.value = m.getFloatVelocity();
            if (std::find (heldNow.begin(), heldNow.end(), e.note) == heldNow.end() && heldNow.size() < 128) heldNow.push_back (e.note);
            chordChanged = true;
        }
        else if (m.isNoteOff())
        {
            e.type = MidiEvent::NoteOff; e.note = m.getNoteNumber();
            heldNow.erase (std::remove (heldNow.begin(), heldNow.end(), e.note), heldNow.end());
        }
        else if (m.isSustainPedalOn() || m.isSustainPedalOff())
        {
            e.type = MidiEvent::Sustain; e.value = m.isSustainPedalOn() ? 1.0f : 0.0f;
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            e.type = MidiEvent::AllOff;
            heldNow.clear();
        }
        else continue;
        if (events.size() < events.capacity()) events.push_back (e);
    }
    if (chordChanged && ! heldNow.empty())
    {
        const int c = juce::jmin ((int) heldNow.size(), (int) lastChord.size());
        auto sorted = heldNow;
        std::sort (sorted.begin(), sorted.end());
        for (int i = 0; i < c; ++i) lastChord[(size_t) i].store (sorted[(size_t) i]);
        lastChordSize.store (c);
    }

    Transport tp;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            tp.hasInfo = pos->getBpm().hasValue() && pos->getPpqPosition().hasValue();
            tp.playing = pos->getIsPlaying();
            if (auto b = pos->getBpm()) tp.bpm = *b;
            if (auto q = pos->getPpqPosition()) tp.ppq = *q;
            if (auto bs = pos->getPpqPositionOfLastBarStart()) tp.barStartPpq = *bs;
            if (auto ts = pos->getTimeSignature()) { tp.timeSigNum = ts->numerator; tp.timeSigDen = ts->denominator; }
        }
    if (! tp.hasInfo) tp.bpm = value (Tempo);

    engine.setParams (currentValues());

    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    if ((int) scratchL.size() < n) { scratchL.resize ((size_t) n); scratchR.resize ((size_t) n); }

    float* sendL = nullptr; float* sendR = nullptr;
    auto* sendBus = getBus (false, 1);
    if (sendBus != nullptr && sendBus->isEnabled() && sendBus->getNumberOfChannels() > 0)
    {
        auto sendBuf = getBusBuffer (buffer, false, 1);
        sendL = sendBuf.getWritePointer (0);
        sendR = sendBuf.getNumChannels() > 1 ? sendBuf.getWritePointer (1) : nullptr;
    }
    engine.process (outL, outR != nullptr ? outR : scratchR.data(), sendL, sendR, n, tp, events.data(), (int) events.size());
    if (outR == nullptr)   // mono main out: sum
        for (int i = 0; i < n; ++i) outL[i] = 0.5f * (outL[i] + scratchR[(size_t) i]);
    midi.clear();
}

juce::AudioProcessorEditor* BubbleOrganProcessor::createEditor() { return new BubbleOrganEditor (*this); }

const juce::String BubbleOrganProcessor::getProgramName (int index)
{
    const auto& p = factoryPresets();
    return juce::isPositiveAndBelow (index, (int) p.size()) ? juce::String (p[(size_t) index].name) : juce::String();
}

void BubbleOrganProcessor::loadFactoryPreset (int index)
{
    const auto& p = factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) p.size())) return;
    applyValues (presetValues (p[(size_t) index], currentValues()));
    currentProgram = index;
    presetName = p[(size_t) index].name;
}

void BubbleOrganProcessor::stepPreset (int delta)
{
    const int n = (int) factoryPresets().size();
    loadFactoryPreset (((juce::jmax (0, currentProgram) + delta) % n + n) % n);
}

juce::File BubbleOrganProcessor::userPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Bubble Organ").getChildFile ("Presets");
}

juce::Array<juce::File> BubbleOrganProcessor::userPresets() const
{
    auto files = userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.bopreset");
    files.sort();
    return files;
}

bool BubbleOrganProcessor::saveUserPreset (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    userPresetFolder().createDirectory();
    juce::XmlElement xml ("BubbleOrganPreset");
    xml.setAttribute ("name", name.trim());
    for (int i = 0; i < NumParams; ++i) xml.setAttribute (paramDefs()[i].id, (double) value (i));
    if (! xml.writeTo (userPresetFolder().getChildFile (clean + ".bopreset"))) return false;
    presetName = name.trim();
    currentProgram = -1;
    return true;
}

bool BubbleOrganProcessor::loadUserPreset (const juce::File& f)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr || ! xml->hasTagName ("BubbleOrganPreset")) return false;
    auto v = defaultValues();
    for (int i = 0; i < NumParams; ++i)
        v[(size_t) i] = (float) xml->getDoubleAttribute (paramDefs()[i].id, v[(size_t) i]);
    applyValues (v);
    presetName = xml->getStringAttribute ("name", f.getFileNameWithoutExtension());
    currentProgram = -1;
    return true;
}

int BubbleOrganProcessor::stepValueAt (int step) const
{
    std::array<int, kNumSteps> custom {};
    for (int i = 0; i < kNumSteps; ++i) custom[(size_t) i] = juce::roundToInt (value (Step1 + i));
    return stepValue (juce::roundToInt (value (Pattern)), step, custom);
}

void BubbleOrganProcessor::cycleStep (int step)
{
    if (! juce::isPositiveAndBelow (step, kNumSteps)) return;
    const int pat = juce::roundToInt (value (Pattern));
    if (pat != kCustomPattern)
    {
        for (int i = 0; i < kNumSteps; ++i) setValue (Step1 + i, (float) factoryPattern (pat).steps[(size_t) i]);
        setValue (Pattern, (float) kCustomPattern);
    }
    const int cur = juce::roundToInt (value (Step1 + step));
    setValue (Step1 + step, (float) (cur == 0 ? 2 : (cur == 2 ? 1 : 0)));
}

juce::File BubbleOrganProcessor::exportPatternMidi (int bars)
{
    constexpr int tpq = 960;
    juce::MidiMessageSequence seq;
    const int pat = juce::roundToInt (value (Pattern));
    const double sl = stepBeats (juce::roundToInt (value (Rate)));
    const double sw = value (Swing);
    const int mode = juce::roundToInt (value (DownMute)), ml = juce::roundToInt (value (MuteLen));
    const float accent = value (Accent);
    const int chordN = juce::jmax (1, lastChordSize.load());
    const double end = bars * 4.0;
    for (long long k = 0;; ++k)
    {
        const double t = stepStart (k, sl, sw);
        if (t >= end) break;
        const int v = stepValueAt ((int) (k % kNumSteps));
        if (v == 0 || inMuteWindow (mode, ml, t, 4.0)) continue;
        const double len = juce::jmax (1.0 / 64, stepLength (k, sl, sw) * value (Gate));
        const auto vel = (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (v == 2 ? 110.0f : 110.0f * (1.0f - 0.65f * accent)));
        for (int c = 0; c < chordN; ++c)
        {
            const int note = lastChord[(size_t) c].load();
            seq.addEvent (juce::MidiMessage::noteOn (1, note, vel), t * tpq);
            seq.addEvent (juce::MidiMessage::noteOff (1, note), (t + len) * tpq - 1);
        }
    }
    seq.updateMatchedPairs();
    juce::MidiMessageSequence meta;
    meta.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / juce::jmax (20.0f, value (Tempo)))), 0);
    meta.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0);
    meta.addSequence (seq, 0);
    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (tpq);
    mf.addTrack (meta);
    const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory)
                       .getChildFile ("Bubble Organ - " + juce::File::createLegalFileName (patternName (pat)) + ".mid");
    f.deleteFile();
    juce::FileOutputStream os (f);
    if (os.openedOk()) mf.writeTo (os);
    return f;
}

void BubbleOrganProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("theme", themeIndex, nullptr);
    state.setProperty ("uiScale", uiScale, nullptr);
    state.setProperty ("preset", presetName, nullptr);
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void BubbleOrganProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto state = juce::ValueTree::fromXml (*xml);
    apvts.replaceState (state);
    themeIndex = juce::jlimit (0, 3, (int) state.getProperty ("theme", 0));
    uiScale = juce::jlimit (0.6f, 2.0f, (float) (double) state.getProperty ("uiScale", 1.0));
    presetName = state.getProperty ("preset", "Roots Bubble").toString();
    currentProgram = (int) state.getProperty ("program", 0);
}
} // namespace bo

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new bo::BubbleOrganProcessor(); }
