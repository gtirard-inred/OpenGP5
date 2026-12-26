#include "processor.h"
#include "editor.h"

// Les réglages viennent de firmwares/seeker/params.h : mêmes noms, plages et valeurs par défaut que la pédale.
#define ID_P(id, ...) #id,
#define ID_C(id, ...) #id,
static const char* const ids[] = { GP5_PARAMS(ID_P, ID_C) };

const char* SeekerProcessor::paramID(int index) { return ids[index]; }

static juce::String text(int id, float value)
{
    const int v = juce::roundToInt(value);
    if (id == GP5_P_BPM) return juce::String(v) + " BPM";
    switch (gp5_param_table[id].unit)
    {
        case GP5_U_PERCENT: return juce::String(v) + " %";
        case GP5_U_DB10:    return juce::String(v / 10.0, 1) + " dB";
        case GP5_U_HZ:      return juce::String(v) + " Hz";
        default:            return juce::String(v);
    }
}

static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < GP5_NPARAMS; ++i)
    {
        if (i == GP5_P_ON || i == GP5_P_SYNC) continue;      // le pied est le bypass du plugin ; SYNC, le tap tempo
        const auto& d = gp5_param_table[i];
        const juce::ParameterID pid { ids[i], 1 };
        const auto name = juce::String(d.group) + " - " + d.name;
        if (d.flags & GP5_P_CHOICE)
        {
            l.add(std::make_unique<juce::AudioParameterChoice>(pid, name, juce::StringArray::fromTokens(d.choices, "|", ""), d.def));
            continue;
        }
        juce::NormalisableRange<float> range(d.min, d.max, 1.0f);
        if (d.unit == GP5_U_HZ) range.setSkewForCentre(std::sqrt((float) d.min * (float) d.max));   // comme app.js
        const bool db = d.unit == GP5_U_DB10;
        l.add(std::make_unique<juce::AudioParameterFloat>(pid, name, range, (float) d.def,
            juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction([i](float v, int) { return text(i, v); })
                .withValueFromStringFunction([db](const juce::String& s) {
                    const auto v = s.replaceCharacter(',', '.').getFloatValue();
                    return db ? v * 10.0f : v; })));
    }
    l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "BYPASS", 1 }, "Bypass", false));
    return l;
}

SeekerProcessor::SeekerProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      state(*this, nullptr, "SeekerGP5", layout()), engine(engine_new())
{
    for (int i = 0; i < GP5_NPARAMS; ++i)
        if (i != GP5_P_SYNC) values[(size_t) i] = state.getRawParameterValue(i == GP5_P_ON ? "BYPASS" : ids[i]);
}

bool SeekerProcessor::isBusesLayoutSupported(const BusesLayout& b) const
{
    const auto in = b.getMainInputChannelSet(), out = b.getMainOutputChannelSet();
    const auto m = juce::AudioChannelSet::mono(), s = juce::AudioChannelSet::stereo();
    return (in == m && (out == m || out == s)) || (in == s && out == s);
}

void SeekerProcessor::prepareToPlay(double sampleRate, int maxBlock)
{
    for (int i = 0; i < GP5_NPARAMS; ++i) sent[(size_t) i] = value(i);
    engine_init(engine.get(), (float) sampleRate, sent.data());
    mono.assign((size_t) juce::jmax(1, maxBlock), 0.0f);
    wasPlaying = false;
}

void SeekerProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // le motif part au premier pas quand Logic démarre la lecture, comme un appui sur le pied à cet instant
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            const bool playing = pos->getIsPlaying();
            if (playing && ! wasPlaying) engine_restart(engine.get());
            wasPlaying = playing;
        }

    for (int i = 0; i < GP5_NPARAMS; ++i)
        if (const auto v = value(i); v != sent[(size_t) i])
            engine_param(engine.get(), (uint32_t) i, sent[(size_t) i] = v);

    // la pédale a une entrée mono et envoie le même son des deux côtés
    const int ins = getTotalNumInputChannels(), outs = getTotalNumOutputChannels(), total = buffer.getNumSamples();
    for (int at = 0; at < total;)
    {
        const int n = juce::jmin(total - at, (int) mono.size());
        juce::FloatVectorOperations::copy(mono.data(), buffer.getReadPointer(0, at), n);
        if (ins > 1)
        {
            juce::FloatVectorOperations::add(mono.data(), buffer.getReadPointer(1, at), n);
            juce::FloatVectorOperations::multiply(mono.data(), 0.5f, n);
        }
        engine_process(engine.get(), mono.data(), n);
        for (int c = 0; c < outs; ++c) buffer.copyFrom(c, at, mono.data(), n);
        at += n;
    }
}

void SeekerProcessor::getStateInformation(juce::MemoryBlock& out)
{
    if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml, out);
}

void SeekerProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size); xml && xml->hasTagName(state.state.getType()))
        state.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* SeekerProcessor::createEditor() { return new SeekerEditor(*this, state); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SeekerProcessor(); }
