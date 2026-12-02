#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>

#include "PluginParameters.h"
#include "dsp/EqUnderwaterDsp.h"
#include "dsp/HalftimeDsp.h"
#include "dsp/ReverbDsp.h"
#include "dsp/VinylSpinDsp.h"

class MasterAutomationAudioProcessor : public juce::AudioProcessor
{
public:
    MasterAutomationAudioProcessor();
    ~MasterAutomationAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    struct MeterSnapshot
    {
        float inPeakL = 0.0f;
        float inPeakR = 0.0f;
        float outPeakL = 0.0f;
        float outPeakR = 0.0f;
        double bpm = 120.0;
    };

    MeterSnapshot getMeterSnapshot() const noexcept
    {
        return {
            inPeakL.load(std::memory_order_relaxed),
            inPeakR.load(std::memory_order_relaxed),
            outPeakL.load(std::memory_order_relaxed),
            outPeakR.load(std::memory_order_relaxed),
            currentBpm.load(std::memory_order_relaxed)
        };
    }

private:
    static float dbToGainWithFloor(float db) noexcept
    {
        return (db <= -59.9f) ? 0.0f : juce::Decibels::decibelsToGain(db);
    }

    // Natural log/exp curve for Master Volume [0..1] -> [0..1] (-inf dB to 0 dB)
    static float masterCurve(float norm) noexcept
    {
        if (norm <= 0.001f) return 0.0f;
        return std::pow(norm, 2.5f);
    }

    EqUnderwaterDsp eqUnderwaterDsp;
    HalftimeDsp halftimeDsp;
    ReverbDsp reverbDsp;
    VinylSpinDsp vinylSpinDsp;

    juce::SmoothedValue<float> inGainSmoothed { 1.0f };
    juce::SmoothedValue<float> outGainSmoothed { 1.0f };
    juce::SmoothedValue<float> masterVolSmoothed { 1.0f };
    juce::SmoothedValue<float> globalBypassSmoothed { 1.0f }; // 1.0 = active, 0.0 = bypassed

    juce::AudioBuffer<float> dryBypassBuffer;

    std::atomic<float> inPeakL { 0.0f }, inPeakR { 0.0f };
    std::atomic<float> outPeakL { 0.0f }, outPeakR { 0.0f };
    std::atomic<double> currentBpm { 120.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MasterAutomationAudioProcessor)
};
