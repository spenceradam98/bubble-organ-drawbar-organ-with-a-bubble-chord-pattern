// Renders the editor to PNGs (one per theme) for the docs, smoke-tests the processor
// (bubble plays from the free clock, both output buses, state round trip, MIDI export,
// step editing), and, if paths to built VST3 bundles are given, loads each like a host.
#include "../Source/plugin/PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();
    int failures = 0;
    auto check = [&] (bool ok, const juce::String& what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); if (! ok) ++failures; };

    bo::BubbleOrganProcessor proc;
    check (proc.getBusCount (false) == 2, "two output buses (main + spring send)");
    {
        juce::AudioProcessor::BusesLayout layout;
        layout.outputBuses.add (juce::AudioChannelSet::stereo());
        layout.outputBuses.add (juce::AudioChannelSet::stereo());
        check (proc.setBusesLayout (layout), "main + send layout accepted");
    }
    proc.setRateAndBufferSizeDetails (48000.0, 512);
    proc.prepareToPlay (48000.0, 512);
    proc.loadFactoryPreset (0);

    // play a chord on the free clock so the grid flashes and both outputs carry sound
    juce::AudioBuffer<float> buf (4, 512);
    double peakMain = 0, peakSend = 0;
    for (int b = 0; b < 160; ++b)
    {
        juce::MidiBuffer midi;
        if (b == 0) for (int n : { 55, 60, 64 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
        buf.clear();
        proc.processBlock (buf, midi);
        peakMain = juce::jmax (peakMain, (double) buf.getMagnitude (0, 0, 512));
        peakSend = juce::jmax (peakSend, (double) buf.getMagnitude (2, 0, 512));
    }
    check (peakMain > 0.05, "bubble plays on the free clock (peak " + juce::String (peakMain, 3) + ")");
    check (peakSend > 0.01, "spring send carries the organ (peak " + juce::String (peakSend, 3) + ")");

    for (int t = 0; t < (int) bo::themes().size(); ++t)
    {
        proc.themeIndex = t;
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (bo::BubbleOrganContent::W, bo::BubbleOrganContent::H);
        if (auto* e = dynamic_cast<bo::BubbleOrganEditor*> (ed.get())) e->getContent().refreshNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        auto name = bo::themes()[(size_t) t].name.toLowerCase().replaceCharacter (' ', '-');
        juce::FileOutputStream os (outDir.getChildFile ("theme-" + name + ".png"));
        os.setPosition (0); os.truncate();
        juce::PNGImageFormat().writeImageToStream (img, os);
    }
    proc.themeIndex = 0;

    // step editing copies the factory pattern into Custom
    {
        const int before = proc.stepValueAt (6);
        proc.cycleStep (4);
        check (juce::roundToInt (proc.value (bo::Pattern)) == bo::kCustomPattern, "editing a step switches to Custom");
        check (proc.stepValueAt (6) == before, "the rest of the pattern is kept");
        check (proc.stepValueAt (4) == 2, "the clicked step becomes hard");
    }

    // state round trip
    {
        proc.setValue (bo::Bar4, 6.0f);
        proc.setValue (bo::Swing, 0.61f);
        proc.themeIndex = 2;
        juce::MemoryBlock state;
        proc.getStateInformation (state);
        bo::BubbleOrganProcessor p2;
        p2.setStateInformation (state.getData(), (int) state.getSize());
        check (juce::roundToInt (p2.value (bo::Bar4)) == 6, "drawbar restored");
        check (std::abs (p2.value (bo::Swing) - 0.61f) < 1e-3f, "swing restored");
        check (p2.stepValueAt (4) == 2 && juce::roundToInt (p2.value (bo::Pattern)) == bo::kCustomPattern, "custom steps restored");
        check (p2.themeIndex == 2, "theme restored");
        proc.themeIndex = 0;
    }
    {
        const auto f = proc.exportPatternMidi (4);
        juce::MidiFile mf;
        juce::FileInputStream in (f);
        check (in.openedOk() && mf.readFrom (in) && mf.getNumTracks() == 1 && mf.getTrack (0)->getNumEvents() > 20, "MIDI pattern export " + f.getFileName());
    }
    {
        // every factory preset loads by program number
        for (int i = 0; i < proc.getNumPrograms(); ++i)
        {
            proc.setCurrentProgram (i);
            if (proc.getPresetName() != proc.getProgramName (i)) { check (false, "program " + juce::String (i)); break; }
        }
        check (true, juce::String (proc.getNumPrograms()) + " factory programs load");
    }

    juce::VST3PluginFormat vst3;
    for (int i = 2; i < argc; ++i)
    {
        juce::OwnedArray<juce::PluginDescription> found;
        vst3.findAllTypesForFile (found, argv[i]);
        check (found.size() == 1, "found plugin in " + juce::String (argv[i]));
        if (found.isEmpty()) continue;
        juce::String err;
        auto inst = vst3.createInstanceFromDescription (*found[0], 48000.0, 512, err);
        check (inst != nullptr, "instantiated " + found[0]->name + " " + err);
        if (inst == nullptr) continue;
        std::printf ("      %s: instrument=%d outputs=%d buses=%d midiIn=%d\n", found[0]->name.toRawUTF8(), (int) found[0]->isInstrument,
                     inst->getTotalNumOutputChannels(), inst->getBusCount (false), (int) inst->acceptsMidi());
        inst->prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> b (juce::jmax (2, inst->getTotalNumOutputChannels()), 512);
        double pk = 0;
        for (int k = 0; k < 80; ++k)
        {
            juce::MidiBuffer m;
            if (k == 0) m.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
            b.clear();
            inst->processBlock (b, m);
            pk = juce::jmax (pk, (double) b.getMagnitude (0, 0, 512));
        }
        check (pk > 0.01, found[0]->name + " makes sound (peak " + juce::String (pk, 3) + ")");
        std::unique_ptr<juce::AudioProcessorEditor> ed (inst->createEditorIfNeeded());
        check (ed != nullptr, "editor opens");
        ed.reset();
        inst->releaseResources();
    }
    std::printf ("%s\n", failures == 0 ? "all ok" : "FAILURES");
    return failures == 0 ? 0 : 1;
}
