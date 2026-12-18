#include "PluginEditor.h"

namespace
{
    const juce::Colour kGold  (0xffc8a252);
    const juce::Colour kDark  (0xff1c130e);
    const juce::Colour kCream (0xfff4e1c0);
}

MidiSuingueEditor::MidiSuingueEditor (MidiSuingueProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    lnf.setColour (juce::Slider::rotarySliderFillColourId,    kGold);
    lnf.setColour (juce::Slider::rotarySliderOutlineColourId, kDark.brighter (0.35f));
    lnf.setColour (juce::Slider::thumbColourId,               kCream);
    lnf.setColour (juce::Slider::textBoxTextColourId,         kCream);
    lnf.setColour (juce::Label::textColourId,                 kCream);
    lnf.setColour (juce::ComboBox::backgroundColourId,        kDark.brighter (0.15f));
    lnf.setColour (juce::ComboBox::textColourId,              kCream);
    lnf.setColour (juce::ComboBox::outlineColourId,           kGold);
    lnf.setColour (juce::ComboBox::arrowColourId,             kGold);
    lnf.setColour (juce::PopupMenu::backgroundColourId,       kDark);
    lnf.setColour (juce::PopupMenu::textColourId,             kCream);
    lnf.setColour (juce::PopupMenu::highlightedBackgroundColourId, kGold);
    lnf.setColour (juce::PopupMenu::highlightedTextColourId,  kDark);
    setLookAndFeel (&lnf);

    for (int i = 0; i < kNumGrooves; ++i)
        genreBox.addItem (kGrooves[i].name, i + 1);
    addAndMakeVisible (genreBox);
    genreLabel.setText ("GENERO", juce::dontSendNotification);
    genreLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (genreLabel);

    setupKnob (intensity, intensityLabel, "INTENSIDADE");
    setupKnob (accent,    accentLabel,    "ACENTOS");
    setupKnob (humanize,  humanizeLabel,  "HUMANIZAR");

    genreAtt     = std::make_unique<ComboAttachment>  (processor.params, "genre",     genreBox);
    intensityAtt = std::make_unique<SliderAttachment> (processor.params, "intensity", intensity);
    accentAtt    = std::make_unique<SliderAttachment> (processor.params, "accent",    accent);
    humanizeAtt  = std::make_unique<SliderAttachment> (processor.params, "humanize",  humanize);

    setSize (640, 380);
    startTimerHz (30);
}

MidiSuingueEditor::~MidiSuingueEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MidiSuingueEditor::setupKnob (juce::Slider& s, juce::Label& l, const juce::String& text)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
    s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (s);

    l.setText (text, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (l);
}

void MidiSuingueEditor::paint (juce::Graphics& g)
{
    g.fillAll (kDark);

    auto header = getLocalBounds().removeFromTop (70).reduced (24, 0);
    g.setColour (kGold);
    g.setFont (juce::FontOptions (30.0f, juce::Font::bold));
    g.drawText ("MIDI SUINGUE", header.removeFromLeft (340), juce::Justification::centredLeft);
    g.setColour (kCream);
    g.setFont (juce::FontOptions (15.0f));
    g.drawText ("MEIA NOITE  v1.0", header, juce::Justification::centredRight);
    g.setColour (kGold.withAlpha (0.6f));
    g.fillRect (24, 68, getWidth() - 48, 1);

    // Visualizacao do groove: 8 semicolcheias, altura = acento, deslocamento = atraso
    const auto& gr = kGrooves[juce::jlimit (0, kNumGrooves - 1, genreBox.getSelectedItemIndex())];
    const float inten = (float) intensity.getValue();
    const float acc   = (float) accent.getValue();
    const int cur = processor.currentStep.load();

    auto area = gridArea.toFloat();
    g.setColour (kDark.brighter (0.08f));
    g.fillRoundedRectangle (area, 6.0f);

    area = area.reduced (18.0f, 0.0f);
    const float cellW = area.getWidth() / 8.0f;
    for (int i = 0; i < 8; ++i)
    {
        const float x0 = area.getX() + i * cellW;

        // linha do grid
        g.setColour (kCream.withAlpha (i % 4 == 0 ? 0.35f : 0.12f));
        g.drawVerticalLine ((int) x0, area.getY() + 6, area.getBottom() - 6);

        const float a = 1.0f + (gr.accent[i] - 1.0f) * acc;
        const float h = juce::jlimit (0.1f, 1.0f, a / 1.2f) * (area.getHeight() - 20.0f);
        const float shift = gr.timing[i] * inten * cellW;
        const float bw = 12.0f;
        juce::Rectangle<float> bar (x0 + shift - bw * 0.5f + 1.0f, area.getBottom() - 8.0f - h, bw, h);

        g.setColour (i == cur ? kCream : kGold);
        g.fillRoundedRectangle (bar, 3.0f);
    }
}

void MidiSuingueEditor::resized()
{
    auto area = getLocalBounds().withTrimmedTop (84).reduced (24, 10);
    gridArea = area.removeFromTop (120);
    area.removeFromTop (16);

    const int colW = area.getWidth() / 4;

    auto genreCol = area.removeFromLeft (colW);
    genreLabel.setBounds (genreCol.removeFromTop (22));
    genreBox.setBounds (genreCol.withSizeKeepingCentre (colW - 12, 30).translated (0, -20));

    juce::Slider* knobs[]  = { &intensity, &accent, &humanize };
    juce::Label*  labels[] = { &intensityLabel, &accentLabel, &humanizeLabel };
    for (int i = 0; i < 3; ++i)
    {
        auto col = area.removeFromLeft (colW);
        labels[i]->setBounds (col.removeFromTop (22));
        knobs[i]->setBounds (col.reduced (6, 0));
    }
}
