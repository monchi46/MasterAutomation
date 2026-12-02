#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <algorithm>

class EqUnderwaterDsp
{
public:
    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        numChannels = static_cast<int>(spec.numChannels);

        for (auto& f : eqStage1) { f.prepare(spec); f.reset(); }
        for (auto& f : eqStage2) { f.prepare(spec); f.reset(); }
        for (auto& f : uwFilter) { f.prepare(spec); f.reset(); }

        uwMixSmoothed.reset(sampleRate, 0.02);
        eqCutoffSmoothed.reset(sampleRate, 0.02);
        uwCutoffSmoothed.reset(sampleRate, 0.02);

        dryBuffer.setSize(numChannels, static_cast<int>(spec.maximumBlockSize), false, false, true);
        lfoPhase = 0.0;
    }

    void reset()
    {
        for (auto& f : eqStage1) f.reset();
        for (auto& f : eqStage2) f.reset();
        for (auto& f : uwFilter) f.reset();
        lfoPhase = 0.0;
    }

    struct Params
    {
        int eqPreset = 0; // 0: 808 Cut, 1: High-Pass, 2: Low-Pass, 3: Radio, 4: Custom
        float eqCutoff = 120.0f;
        float eqRes = 0.707f;
        int eqSlope = 0; // 0: 12dB, 1: 24dB
        float uwMix = 0.0f; // 0..100
        int uwRateChoice = 2; // 0:1/4, 1:1/2, 2:1Bar, 3:2Bars, 4:4Bars, 5:Free
        float uwRateHz = 1.0f;
        float uwDepth = 65.0f; // 0..100
        float uwCutoff = 450.0f;
        float uwRes = 2.2f;
        double bpm = 120.0;
    };

    void process(juce::AudioBuffer<float>& buffer, const Params& p)
    {
        const int nSamples = buffer.getNumSamples();
        const int nCh = std::min(buffer.getNumChannels(), 2);
        if (nSamples == 0 || nCh == 0) return;

        // Configure EQ filter type
        auto filterType = juce::dsp::StateVariableTPTFilterType::highpass;
        if (p.eqPreset == 2)      filterType = juce::dsp::StateVariableTPTFilterType::lowpass;
        else if (p.eqPreset == 3) filterType = juce::dsp::StateVariableTPTFilterType::bandpass;

        float targetCutoff = p.eqCutoff;
        if (p.eqPreset == 0) targetCutoff = juce::jlimit(20.0f, 300.0f, p.eqCutoff);
        else                 targetCutoff = juce::jlimit(20.0f, 20000.0f, p.eqCutoff);

        eqCutoffSmoothed.setTargetValue(targetCutoff);
        uwMixSmoothed.setTargetValue(juce::jlimit(0.0f, 1.0f, p.uwMix * 0.01f));
        uwCutoffSmoothed.setTargetValue(juce::jlimit(80.0f, 8000.0f, p.uwCutoff));

        const float qVal = juce::jlimit(0.5f, 10.0f, p.eqRes);
        const bool is24dB = (p.eqSlope == 1);

        // LFO frequency calculation
        double lfoFreqHz = static_cast<double>(p.uwRateHz);
        if (p.uwRateChoice < 5)
        {
            static constexpr double beatsPerCycle[] = { 1.0, 2.0, 4.0, 8.0, 16.0 };
            const double beats = beatsPerCycle[juce::jlimit(0, 4, p.uwRateChoice)];
            lfoFreqHz = (p.bpm / 60.0) / beats;
        }
        const double phaseInc = lfoFreqHz / std::max(1.0, sampleRate);
        const float depthNorm = juce::jlimit(0.0f, 1.0f, p.uwDepth * 0.01f);
        const float uwQ = juce::jlimit(0.5f, 10.0f, p.uwRes);

        for (int ch = 0; ch < nCh; ++ch)
        {
            eqStage1[ch].setType(filterType);
            eqStage1[ch].setResonance(qVal);
            eqStage2[ch].setType(filterType);
            eqStage2[ch].setResonance(qVal);

            uwFilter[ch].setType(juce::dsp::StateVariableTPTFilterType::lowpass);
            uwFilter[ch].setResonance(uwQ);
        }

        // Copy EQ'd signal for dry underwater blend
        for (int i = 0; i < nSamples; ++i)
        {
            const float cut = eqCutoffSmoothed.getNextValue();
            const float uwBaseCut = uwCutoffSmoothed.getNextValue();
            const float uwMix = uwMixSmoothed.getNextValue();

            // Triangle LFO in [0, 1]
            const float tri = 1.0f - static_cast<float>(std::abs(2.0 * lfoPhase - 1.0));
            // Modulate exponentially around uwBaseCut (+/- 2.5 octaves scaled by depth)
            const float octShift = (tri * 2.0f - 1.0f) * 2.5f * depthNorm;
            const float modCut = juce::jlimit(40.0f, 18000.0f, uwBaseCut * std::pow(2.0f, octShift));

            lfoPhase += phaseInc;
            if (lfoPhase >= 1.0) lfoPhase -= 1.0;

            for (int ch = 0; ch < nCh; ++ch)
            {
                float s = buffer.getSample(ch, i);
                eqStage1[ch].setCutoffFrequency(cut);
                s = eqStage1[ch].processSample(0, s);
                if (is24dB)
                {
                    eqStage2[ch].setCutoffFrequency(cut);
                    s = eqStage2[ch].processSample(0, s);
                }

                if (uwMix > 0.0001f)
                {
                    uwFilter[ch].setCutoffFrequency(modCut);
                    const float wet = uwFilter[ch].processSample(0, s);
                    s = s * (1.0f - uwMix) + wet * uwMix;
                }
                else
                {
                    uwFilter[ch].setCutoffFrequency(modCut);
                    (void)uwFilter[ch].processSample(0, s);
                }

                buffer.setSample(ch, i, s);
            }
        }
    }

private:
    double sampleRate = 44100.0;
    int numChannels = 2;
    double lfoPhase = 0.0;

    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> eqStage1;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> eqStage2;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> uwFilter;

    juce::SmoothedValue<float> uwMixSmoothed { 0.0f };
    juce::SmoothedValue<float> eqCutoffSmoothed { 120.0f };
    juce::SmoothedValue<float> uwCutoffSmoothed { 450.0f };
    juce::AudioBuffer<float> dryBuffer;
};
