#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include "DSP.h"
#include "Params.h"

class LumoraProcessor : public juce::AudioProcessor
{
public:
    LumoraProcessor();
    ~LumoraProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Lumora"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> outputLevel { 0.0f };   // for the editor's glow

private:
    float p (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    lumora::Noise noise;
    lumora::Wobble wobble;
    lumora::Drive drive;
    lumora::Crush crush;
    lumora::Grains grains;
    juce::Reverb reverb;
    juce::dsp::StateVariableTPTFilter<float> lowCut, highCut;

    juce::AudioBuffer<float> dryBuffer;
    std::array<std::vector<float>, 2> dryDelay;
    int dryDelayPos = 0, latency = 0;

    juce::SmoothedValue<float> sMix, sOut, sNoise, sWob, sDrvOn, sDrvAmt, sCrs, sGrn;
    double sr = 44100.0;
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LumoraProcessor)
};
