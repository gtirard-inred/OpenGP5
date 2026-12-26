// plugin_check entree.wav sortie.wav fenetre.png [ID=valeur ...]
// Passe un WAV dans le plugin, par blocs de tailles variables, et dessine sa fenêtre.
#include "processor.h"
#include <cstdio>

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc < 4) return 2;
    const auto file = [&](int i) { return juce::File::getCurrentWorkingDirectory().getChildFile(argv[i]); };
    SeekerProcessor p;
    for (int i = 4; i < argc; ++i)
    {
        const auto kv = juce::StringArray::fromTokens(argv[i], "=", "");
        const bool foot = kv[0] == "ON";                  // le pied = le bypass du plugin, inversé
        auto* param = p.state.getParameter(foot ? juce::String("BYPASS") : kv[0]);
        if (param == nullptr) { std::printf("reglage inconnu : %s\n", argv[i]); return 2; }
        param->setValueNotifyingHost(param->convertTo0to1(foot ? (kv[1] == "0" ? 1.0f : 0.0f) : (float) kv[1].getIntValue()));
    }
    // l'état sauvegardé par Logic doit redonner les mêmes réglages
    juce::MemoryBlock saved;
    p.getStateInformation(saved);
    SeekerProcessor q;
    q.setStateInformation(saved.getData(), (int) saved.getSize());
    for (int i = 0; i < GP5_P_ON; ++i)
        if (p.state.getRawParameterValue(SeekerProcessor::paramID(i))->load() != q.state.getRawParameterValue(SeekerProcessor::paramID(i))->load())
            { std::printf("reglage mal restaure : %s\n", SeekerProcessor::paramID(i)); return 1; }

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> in(formats.createReaderFor(file(1)));
    if (in == nullptr) return 2;
    const int n = (int) in->lengthInSamples;
    juce::AudioBuffer<float> audio(2, n);
    in->read(&audio, 0, n, 0, true, true);
    if (in->numChannels == 1) audio.copyFrom(1, 0, audio, 0, 0, n);
    q.setPlayConfigDetails(2, 2, in->sampleRate, 512);
    q.prepareToPlay(in->sampleRate, 512);
    juce::Random random(1);
    juce::MidiBuffer midi;
    for (int at = 0; at < n;)
    {
        const int len = juce::jmin(n - at, 1 + random.nextInt(512));
        float* ch[] = { audio.getWritePointer(0, at), audio.getWritePointer(1, at) };
        juce::AudioBuffer<float> block(ch, 2, len);
        q.processBlock(block, midi);
        at += len;
    }
    file(2).deleteFile();
    juce::FileOutputStream raw(file(2));                   // float bruts, canal gauche
    raw.write(audio.getReadPointer(0), (size_t) n * sizeof(float));

    std::unique_ptr<juce::AudioProcessorEditor> ed(q.createEditor());
    file(3).deleteFile();
    juce::FileOutputStream png(file(3));
    juce::PNGImageFormat().writeImageToStream(ed->createComponentSnapshot(ed->getLocalBounds(), true, 2.0f), png);
    return 0;
}
