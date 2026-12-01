#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include "Engine.h"
#include "Presets.h"

namespace bo
{
// Instrument: MIDI in, stereo main out, plus an optional stereo "Spring Send" bus that
// carries the dry, band-limited organ for an external spring reverb.
class BubbleOrganProcessor : public juce::AudioProcessor
{
public:
    BubbleOrganProcessor();
    ~BubbleOrganProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.7; }

    int getNumPrograms() override { return (int) factoryPresets().size(); }
    int getCurrentProgram() override { return juce::jmax (0, currentProgram); }
    void setCurrentProgram (int index) override { loadFactoryPreset (index); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- presets (factory + user files)
    void loadFactoryPreset (int index);
    bool loadUserPreset (const juce::File&);
    bool saveUserPreset (const juce::String& name);
    juce::Array<juce::File> userPresets() const;
    static juce::File userPresetFolder();
    juce::String getPresetName() const { return presetName; }
    void stepPreset (int delta);

    // ---- pattern editing (message thread)
    int stepValueAt (int step) const;               // what the current pattern plays on this step
    void cycleStep (int step);                      // edits the step; a factory pattern is first copied to Custom

    // ---- export: the pattern on the held (or last) chord as a .mid file, ready to drag out
    juce::File exportPatternMidi (int bars = 4);

    // ---- UI state saved with the session
    int themeIndex = 0;
    float uiScale = 1.0f;

    const Engine& getEngine() const { return engine; }
    juce::MidiKeyboardState keyboardState;
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::array<float, NumParams> currentValues() const;
    void applyValues (const std::array<float, NumParams>&);
    float value (int p) const { return raw[(size_t) p]->load(); }
    void setValue (int p, float plain);

private:
    static BusesProperties makeBuses();

    Engine engine;
    std::array<std::atomic<float>*, NumParams> raw {};
    std::vector<MidiEvent> events;
    std::vector<float> scratchL, scratchR;
    std::array<std::atomic<int>, 16> lastChord {};   // notes of the last chord played, for the MIDI export
    std::atomic<int> lastChordSize { 0 };
    std::vector<int> heldNow;
    int currentProgram = 0;
    juce::String presetName { "Roots Bubble" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BubbleOrganProcessor)
};
} // namespace bo
