#pragma once

#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <algorithm>
#include <cmath>

class ReverbDsp
{
public:
    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        reverb.prepare(spec);
        reverb.reset();

        maxPreDelaySamples = static_cast<int>(sampleRate * 0.20) + 4;
        preDelayBuf.assign(2, std::vector<float>(static_cast<size_t>(maxPreDelaySamples), 0.0f));
        preDelayWrite = 0;

        for (auto& f : wetLowCut) { f.prepare(spec); f.reset(); f.setType(juce::dsp::StateVariableTPTFilterType::highpass); }
        for (auto& f : wetHighDamp) { f.prepare(spec); f.reset(); f.setType(juce::dsp::StateVariableTPTFilterType::lowpass); }

        mixSmoothed.reset(sampleRate, 0.02);
        wetBuffer.setSize(2, static_cast<int>(spec.maximumBlockSize), false, false, true);
    }

    void reset()
    {
        reverb.reset();
        for (auto& ch : preDelayBuf) std::fill(ch.begin(), ch.end(), 0.0f);
        for (auto& f : wetLowCut) f.reset();
        for (auto& f : wetHighDamp) f.reset();
        preDelayWrite = 0;
    }

    struct Params
    {
        int type = 3; // 0: Room, 1: Hall, 2: Plate, 3: Dark Ambient
        float mix = 0.0f; // 0..100
        float decay = 0.65f; // 0.1..1.0
        float preDelayMs = 20.0f; // 0..150
        float damping = 0.45f; // 0..1
        float lowCutHz = 140.0f; // 20..600
    };

    void process(juce::AudioBuffer<float>& buffer, const Params& p)
    {
        const int nSamples = buffer.getNumSamples();
        const int nCh = std::min(buffer.getNumChannels(), 2);
        if (nSamples == 0 || nCh == 0) return;

        mixSmoothed.setTargetValue(juce::jlimit(0.0f, 1.0f, p.mix * 0.01f));

        // Map type presets to roomSize, width, damping bias, and wet lowpass
        float roomBias = 0.0f;
        float dampBias = 0.0f;
        float wetLpHz = 14000.0f;
        float width = 1.0f;

        switch (p.type)
        {
            case 0: roomBias = -0.25f; dampBias = -0.10f; wetLpHz = 12000.0f; width = 0.75f; break; // Room
            case 1: roomBias =  0.10f; dampBias =  0.00f; wetLpHz = 10000.0f; width = 1.00f; break; // Hall
            case 2: roomBias =  0.00f; dampBias = -0.25f; wetLpHz = 16000.0f; width = 0.95f; break; // Plate
            case 3:
            default: roomBias = 0.22f; dampBias =  0.25f; wetLpHz =  4800.0f; width = 1.00f; break; // Dark Ambient
        }

        juce::dsp::Reverb::Parameters rp;
        rp.roomSize = juce::jlimit(0.05f, 0.98f, p.decay * 0.85f + roomBias);
        rp.damping  = juce::jlimit(0.05f, 0.98f, p.damping + dampBias);
        rp.wetLevel = 1.0f;
        rp.dryLevel = 0.0f;
        rp.width    = width;
        rp.freezeMode = 0.0f;
        reverb.setParameters(rp);

        const int delaySamples = juce::jlimit(0, maxPreDelaySamples - 2,
            static_cast<int>(std::round(p.preDelayMs * 0.001 * sampleRate)));

        // Fill wetBuffer with pre-delayed input
        for (int i = 0; i < nSamples; ++i)
        {
            const int readPos = (preDelayWrite - delaySamples + maxPreDelaySamples) % maxPreDelaySamples;
            for (int ch = 0; ch < nCh; ++ch)
            {
                const float in = buffer.getSample(ch, i);
                preDelayBuf[static_cast<size_t>(ch)][static_cast<size_t>(preDelayWrite)] = in;
                wetBuffer.setSample(ch, i, preDelayBuf[static_cast<size_t>(ch)][static_cast<size_t>(readPos)]);
            }
            preDelayWrite = (preDelayWrite + 1) % maxPreDelaySamples;
        }

        // Process reverb on wetBuffer
        juce::dsp::AudioBlock<float> wetBlock(wetBuffer.getArrayOfWritePointers(), static_cast<size_t>(nCh), static_cast<size_t>(nSamples));
        juce::dsp::ProcessContextReplacing<float> ctx(wetBlock);
        reverb.process(ctx);

        // Filter wet signal & blend with dry
        for (int ch = 0; ch < nCh; ++ch)
        {
            wetLowCut[ch].setCutoffFrequency(juce::jlimit(20.0f, 600.0f, p.lowCutHz));
            wetHighDamp[ch].setCutoffFrequency(wetLpHz);
        }

        for (int i = 0; i < nSamples; ++i)
        {
            const float mix = mixSmoothed.getNextValue();
            for (int ch = 0; ch < nCh; ++ch)
            {
                const float dry = buffer.getSample(ch, i);
                float wet = wetBuffer.getSample(ch, i);
                wet = wetLowCut[ch].processSample(0, wet);
                wet = wetHighDamp[ch].processSample(0, wet);
                buffer.setSample(ch, i, dry * (1.0f - mix * 0.4f) + wet * mix);
            }
        }
    }

private:
    double sampleRate = 44100.0;
    juce::dsp::Reverb reverb;
    int maxPreDelaySamples = 0;
    std::vector<std::vector<float>> preDelayBuf;
    int preDelayWrite = 0;

    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> wetLowCut;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> wetHighDamp;

    juce::SmoothedValue<float> mixSmoothed { 0.0f };
    juce::AudioBuffer<float> wetBuffer;
};
