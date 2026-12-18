#include "PluginEditor.h"

using namespace mn;

static juce::String utf8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

// nomes exibidos nos botoes (com acento)
static const char* kDisplayNames[] =
{
    "SAMBA", "PAGODE", "BOSSA NOVA", "FUNK CARIOCA",
    "BREGA FUNK", "PISEIRO", "FORR\xc3\x93 / BAI\xc3\x83O", "AX\xc3\x89"
};

MidiSuingueEditor::MidiSuingueEditor (MidiSuingueProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);

    for (int i = 0; i < kNumGrooves; ++i)
    {
        auto* b = genreButtons.add (new juce::TextButton (utf8 (kDisplayNames[i])));
        b->onClick = [this, i] { selectGenre (i); };
        addAndMakeVisible (b);
    }

    for (auto* s : { &intensity, &accent, &humanize })
    {
        setupKnob (*s);
        addAndMakeVisible (s);
    }

    intensityAtt = std::make_unique<SliderAttachment> (processor.params, "intensity", intensity);
    accentAtt    = std::make_unique<SliderAttachment> (processor.params, "accent",    accent);
    humanizeAtt  = std::make_unique<SliderAttachment> (processor.params, "humanize",  humanize);
    intensity.setDoubleClickReturnValue (true, 1.0);
    accent.setDoubleClickReturnValue (true, 0.7);
    humanize.setDoubleClickReturnValue (true, 0.2);

    for (auto* s : { &intensity, &accent })
        s->onValueChange = [this] { repaint (grooveArea); };

    setSize (780, 560);
    timerCallback();
    startTimerHz (30);
}

MidiSuingueEditor::~MidiSuingueEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MidiSuingueEditor::selectGenre (int g)
{
    if (auto* param = processor.params.getParameter ("genre"))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 ((float) g));
        param->endChangeGesture();
    }
    timerCallback();
}

void MidiSuingueEditor::timerCallback()
{
    const int g = (int) processor.params.getRawParameterValue ("genre")->load();
    if (g != shownGenre)
    {
        shownGenre = g;
        for (int i = 0; i < genreButtons.size(); ++i)
            genreButtons[i]->setToggleState (i == g, juce::dontSendNotification);
        repaint (grooveArea);
    }
    const int step = processor.currentStep.load();
    if (step != shownStep)
    {
        shownStep = step;
        repaint (grooveArea);
    }
}

void MidiSuingueEditor::drawGroove (juce::Graphics& g)
{
    using namespace colours;
    auto panelR = grooveArea.toFloat();
    drawPanel (g, panelR);

    auto r = panelR.reduced (28.0f, 16.0f);
    auto labels = r.removeFromBottom (18.0f);
    const auto& gr = kGrooves[juce::jlimit (0, kNumGrooves - 1, shownGenre)];
    const float inten = (float) intensity.getValue();
    const float acc   = (float) accent.getValue();
    const float cellW = r.getWidth() / 7.35f; // a ultima semicolcheia termina perto da borda

    for (int i = 0; i < 8; ++i)
    {
        const float x0 = r.getX() + i * cellW;

        // grid: linha forte no tempo, fraca nas semicolcheias
        g.setColour (cream.withAlpha (i % 4 == 0 ? 0.22f : 0.07f));
        g.fillRect (juce::Rectangle<float> (x0, r.getY(), 1.0f, r.getHeight()));

        // posicao do grid (fantasma) e posicao real com o suingue
        const float a = 1.0f + (gr.accent[i] - 1.0f) * acc;
        const float h = juce::jlimit (0.12f, 1.0f, a / 1.2f) * (r.getHeight() - 8.0f);
        const float shift = gr.timing[i] * inten * cellW;
        const float bw = juce::jmin (16.0f, cellW * 0.22f);

        auto ghost = juce::Rectangle<float> (x0 - bw * 0.5f + 0.5f, r.getBottom() - h, bw, h);
        g.setColour (cream.withAlpha (0.05f));
        g.fillRoundedRectangle (ghost, bw * 0.4f);

        auto bar = ghost.translated (shift, 0.0f);
        const bool active = (i == shownStep);
        g.setColour ((active ? cream : gold).withAlpha (0.18f));
        g.fillRoundedRectangle (bar.expanded (3.0f), bw * 0.5f);
        g.setColour (active ? cream : gold);
        g.fillRoundedRectangle (bar, bw * 0.4f);

        // rotulo do tempo
        g.setColour (cream.withAlpha (i % 4 == 0 ? 0.5f : 0.25f));
        g.setFont (bodySemi (10.5f));
        const juce::String lab = (i % 4 == 0) ? juce::String (i / 4 + 1) : juce::String (".");
        g.drawText (lab, juce::Rectangle<float> (x0 - 20.0f, labels.getY() + 2.0f, 40.0f, 14.0f), juce::Justification::centred);
    }
}

void MidiSuingueEditor::paint (juce::Graphics& g)
{
    drawBackground (g, getLocalBounds());
    drawHeader (g, getLocalBounds().removeFromTop (78), "MIDI SUINGUE", "v1.1");
    drawGroove (g);
    drawCaption (g, capInt, "INTENSIDADE");
    drawCaption (g, capAcc, "ACENTOS");
    drawCaption (g, capHum, "HUMANIZAR");
}

void MidiSuingueEditor::resized()
{
    auto area = getLocalBounds().withTrimmedTop (104).withTrimmedBottom (22).reduced (28, 0);

    // botoes de genero: 2 linhas x 4
    auto grid = area.removeFromTop (84);
    const int gap = 10;
    const int bw = (grid.getWidth() - gap * 3) / 4;
    for (int row = 0; row < 2; ++row)
    {
        auto line = grid.removeFromTop (37);
        for (int col = 0; col < 4; ++col)
        {
            genreButtons[row * 4 + col]->setBounds (line.removeFromLeft (bw));
            line.removeFromLeft (gap);
        }
        grid.removeFromTop (10);
    }

    area.removeFromTop (16);
    grooveArea = area.removeFromTop (170);
    area.removeFromTop (14);

    const int colW = area.getWidth() / 3;
    juce::Slider* knobs[] = { &intensity, &accent, &humanize };
    juce::Rectangle<int>* caps[] = { &capInt, &capAcc, &capHum };
    for (int i = 0; i < 3; ++i)
    {
        auto col = area.removeFromLeft (colW);
        *caps[i] = col.removeFromBottom (18);
        knobs[i]->setBounds (col.withSizeKeepingCentre (110, 110));
    }
}
