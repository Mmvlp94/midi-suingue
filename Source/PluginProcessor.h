#pragma once
#include <JuceHeader.h>
#include "Grooves.h"

class MidiSuingueProcessor : public juce::AudioProcessor
{
public:
    MidiSuingueProcessor();
    ~MidiSuingueProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override { pending.clear(); activeDelays.fill (0); }
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState params;

    // Para a interface: passo atual (0-7) ou -1 se parado
    std::atomic<int> currentStep { -1 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    struct PendingEvent
    {
        juce::int64 time;        // tempo absoluto em samples
        juce::MidiMessage msg;
    };

    void flushNoteOffs (juce::MidiBuffer& out, int offset);

    std::vector<PendingEvent> pending;
    std::array<juce::int64, 17 * 128> activeDelays {}; // (canal*128+nota) -> atraso usado no note-on
    juce::int64 sampleClock = 0;
    bool wasPlaying = false;
    double sr = 44100.0;
    juce::Random random;

    std::atomic<float>* genreParam     = nullptr;
    std::atomic<float>* intensityParam = nullptr;
    std::atomic<float>* accentParam    = nullptr;
    std::atomic<float>* humanizeParam  = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidiSuingueProcessor)
};
