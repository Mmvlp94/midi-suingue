#include "PluginProcessor.h"
#include "PluginEditor.h"

MidiSuingueProcessor::MidiSuingueProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "PARAMS", createLayout())
{
    genreParam     = params.getRawParameterValue ("genre");
    intensityParam = params.getRawParameterValue ("intensity");
    accentParam    = params.getRawParameterValue ("accent");
    humanizeParam  = params.getRawParameterValue ("humanize");
    pending.reserve (1024);
}

juce::AudioProcessorValueTreeState::ParameterLayout MidiSuingueProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    StringArray names;
    for (int i = 0; i < kNumGrooves; ++i)
        names.add (kGrooves[i].name);

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "genre", 1 }, "Genero", names, 0));

    auto percent = AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; });

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "intensity", 1 }, "Intensidade",
                                                        NormalisableRange<float> (0.0f, 1.5f), 1.0f, percent));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "accent", 1 }, "Acentos",
                                                        NormalisableRange<float> (0.0f, 1.0f), 0.7f, percent));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "humanize", 1 }, "Humanizar",
                                                        NormalisableRange<float> (0.0f, 1.0f), 0.2f, percent));

    return { p.begin(), p.end() };
}

void MidiSuingueProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate > 0 ? sampleRate : 44100.0;
    pending.clear();
    activeDelays.fill (0);
    sampleClock = 0;
    wasPlaying = false;
}

bool MidiSuingueProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void MidiSuingueProcessor::flushNoteOffs (juce::MidiBuffer& out, int offset)
{
    // Solta imediatamente todas as notas pendentes (evita notas presas ao parar/pular)
    for (auto& e : pending)
        if (e.msg.isNoteOff())
            out.addEvent (e.msg, offset);

    pending.clear();
    activeDelays.fill (0);
}

void MidiSuingueProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    buffer.clear(); // nao gera audio, so MIDI

    const int numSamples = buffer.getNumSamples();
    juce::MidiBuffer out;

    // Transporte da DAW
    bool playing = false;
    double bpm = 120.0, ppqStart = 0.0;
    bool hasPpq = false;

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            playing = pos->getIsPlaying();
            if (auto b = pos->getBpm())         bpm = juce::jmax (20.0, *b);
            if (auto q = pos->getPpqPosition()) { ppqStart = *q; hasPpq = true; }
        }
    }

    if (wasPlaying && ! playing)
        flushNoteOffs (out, 0);
    wasPlaying = playing;

    const double samplesPerBeat = sr * 60.0 / bpm;
    const double samplesPer16th = samplesPerBeat / 4.0;

    const auto& g = kGrooves[juce::jlimit (0, kNumGrooves - 1, (int) genreParam->load())];
    const float intensity = intensityParam->load();
    const float accentAmt = accentParam->load();
    const float humanize  = humanizeParam->load();

    if (playing && hasPpq)
    {
        const double pos16 = ppqStart * 4.0;
        currentStep.store ((int) (((juce::int64) std::floor (pos16 + 1.0e-6)) % 8));
    }
    else
    {
        currentStep.store (-1);
    }

    for (const auto meta : midi)
    {
        auto msg = meta.getMessage();
        const int pos = meta.samplePosition;

        if (msg.isNoteOn())
        {
            juce::int64 delay = 0;
            float vel = msg.getFloatVelocity();

            if (playing && hasPpq)
            {
                const double eventPos16 = (ppqStart + pos / samplesPerBeat) * 4.0;
                const double nearest = std::round (eventPos16);

                // So mexe em notas que estao (quase) no grid de semicolcheias
                if (std::abs (eventPos16 - nearest) < 0.2)
                {
                    int step = (int) (((juce::int64) nearest) % 8);
                    if (step < 0) step += 8;

                    double t = g.timing[step] * intensity;
                    t += random.nextDouble() * 0.06 * humanize;
                    delay = (juce::int64) std::llround (juce::jmax (0.0, t) * samplesPer16th);

                    const float a = 1.0f + (g.accent[step] - 1.0f) * accentAmt;
                    const float h = 1.0f + (random.nextFloat() * 2.0f - 1.0f) * 0.08f * humanize;
                    vel = juce::jlimit (0.04f, 1.0f, vel * a * h);
                }
            }

            const int key = msg.getChannel() * 128 + msg.getNoteNumber();
            activeDelays[(size_t) key] = delay;

            auto on = juce::MidiMessage::noteOn (msg.getChannel(), msg.getNoteNumber(), vel);
            if (delay == 0)
                out.addEvent (on, pos);
            else
                pending.push_back ({ sampleClock + pos + delay, on });
        }
        else if (msg.isNoteOff())
        {
            const int key = msg.getChannel() * 128 + msg.getNoteNumber();
            juce::int64 delay = 0;

            delay = activeDelays[(size_t) key];
            activeDelays[(size_t) key] = 0;

            if (delay == 0)
                out.addEvent (msg, pos);
            else
                pending.push_back ({ sampleClock + pos + delay, msg });
        }
        else
        {
            out.addEvent (msg, pos); // CC, pitch bend etc. passam direto
        }
    }

    // Solta os eventos atrasados que caem neste bloco
    const juce::int64 blockEnd = sampleClock + numSamples;
    std::stable_sort (pending.begin(), pending.end(),
                      [] (const PendingEvent& a, const PendingEvent& b) { return a.time < b.time; });

    size_t n = 0;
    for (; n < pending.size() && pending[n].time < blockEnd; ++n)
        out.addEvent (pending[n].msg, (int) juce::jmax ((juce::int64) 0, pending[n].time - sampleClock));

    pending.erase (pending.begin(), pending.begin() + (std::ptrdiff_t) n);

    midi.swapWith (out);
    sampleClock = blockEnd;
}

juce::AudioProcessorEditor* MidiSuingueProcessor::createEditor()
{
    return new MidiSuingueEditor (*this);
}

void MidiSuingueProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = params.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void MidiSuingueProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (params.state.getType()))
            params.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MidiSuingueProcessor();
}
