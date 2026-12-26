#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>
#include <memory>
#include <vector>
#include "gp5_params.h"
#include "engine.h"

class SeekerProcessor : public juce::AudioProcessor
{
public:
    SeekerProcessor();
    ~SeekerProcessor() override = default;

    void prepareToPlay(double sampleRate, int maxBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Seeker GP5"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Par defaut"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter("BYPASS"); }

    static const char* paramID(int index);
    juce::AudioProcessorValueTreeState state;

private:
    struct Free { void operator()(engine_t* e) const { engine_free(e); } };
    int32_t value(int id) const
    {
        if (id == GP5_P_SYNC) return 0;          // le tap tempo n'existe que sur la pédale
        const auto v = (int32_t) juce::roundToInt(values[(size_t) id]->load());
        return id == GP5_P_ON ? ! v : v;         // le pied est le bypass du plugin, inversé
    }

    std::unique_ptr<engine_t, Free> engine;
    std::array<std::atomic<float>*, GP5_NPARAMS> values {};
    std::array<int32_t, GP5_NPARAMS> sent {};
    std::vector<float> mono;
    bool wasPlaying = false;
};
