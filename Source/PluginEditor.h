#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "../MNKit/MNKit.h"

class MidiSuingueEditor : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    explicit MidiSuingueEditor (MidiSuingueProcessor&);
    ~MidiSuingueEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void selectGenre (int g);
    void drawGroove (juce::Graphics& g);

    MidiSuingueProcessor& processor;
    mn::LookAndFeel lnf;

    juce::OwnedArray<juce::TextButton> genreButtons;
    juce::Slider intensity, accent, humanize;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> intensityAtt, accentAtt, humanizeAtt;

    juce::Rectangle<int> grooveArea, capInt, capAcc, capHum;
    int shownGenre = -1, shownStep = -2;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidiSuingueEditor)
};
