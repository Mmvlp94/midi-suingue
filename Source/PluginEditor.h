#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class MidiSuingueEditor : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    explicit MidiSuingueEditor (MidiSuingueProcessor&);
    ~MidiSuingueEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override { repaint (gridArea); }
    void setupKnob (juce::Slider& s, juce::Label& l, const juce::String& text);

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    MidiSuingueProcessor& processor;
    juce::LookAndFeel_V4 lnf;

    juce::ComboBox genreBox;
    juce::Label genreLabel;
    juce::Slider intensity, accent, humanize;
    juce::Label intensityLabel, accentLabel, humanizeLabel;

    std::unique_ptr<ComboAttachment> genreAtt;
    std::unique_ptr<SliderAttachment> intensityAtt, accentAtt, humanizeAtt;

    juce::Rectangle<int> gridArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidiSuingueEditor)
};
