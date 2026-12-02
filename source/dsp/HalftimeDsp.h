#pragma once

#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cmath>
#include <algorithm>

class HalftimeDsp
{
public:
    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        // Max 2 bars at 40 BPM = 12 seconds; allocate 16 seconds to be safe
        maxBufferSamples = static_cast<int>(sampleRate * 16.0);
        ringBuffer.assign(2, std::vector<float>(static_cast<size_t>(maxBufferSamples), 0.0f));

        for (auto& f : lpSplit) { f.prepare(spec); f.reset(); f.setType(juce::dsp::StateVariableTPTFilterType::lowpass); }
        for (auto& f : hpSplit) { f.prepare(spec); f.reset(); f.setType(juce::dsp::StateVariableTPTFilterType::highpass); }

        mixSmoothed.reset(sampleRate, 0.02);
        splitSmoothed.reset(sampleRate, 0.02);
        reset();
    }

    void reset()
    {
        for (auto& ch : ringBuffer)
            std::fill(ch.begin(), ch.end(), 0.0f);
        for (auto& f : lpSplit) f.reset();
        for (auto& f : hpSplit) f.reset();
        writePos = 0;
        readOffset = 0.0;
        loopCounter = 0;
        prevReadOffset = 0.0;
        crossfadeSamplesRemaining = 0;
    }

    struct Params
    {
        int mode = 2; // 0: 1/4 Bar, 1: 1/2 Bar, 2: 1 Bar, 3: 2 Bars
        float mix = 0.0f; // 0..100
        float smoothMs = 15.0f; // 1..100 ms
        float bandSplitHz = 120.0f; // 20..500 Hz
        double bpm = 120.0;
    };

    void process(juce::AudioBuffer<float>& buffer, const Params& p)
    {
        const int nSamples = buffer.getNumSamples();
        const int nCh = std::min(buffer.getNumChannels(), 2);
        if (nSamples == 0 || nCh == 0 || maxBufferSamples <= 4) return;

        mixSmoothed.setTargetValue(juce::jlimit(0.0f, 1.0f, p.mix * 0.01f));
        splitSmoothed.setTargetValue(juce::jlimit(20.0f, 500.0f, p.bandSplitHz));

        static constexpr double beatsPerMode[] = { 1.0, 2.0, 4.0, 8.0 };
        const double beats = beatsPerMode[juce::jlimit(0, 3, p.mode)];
        const int loopSamples = juce::jlimit(64, maxBufferSamples - 4,
            static_cast<int>(std::round((60.0 / std::max(30.0, p.bpm)) * beats * sampleRate)));

        const int fadeTotal = juce::jlimit(8, loopSamples / 2,
            static_cast<int>(std::round(p.smoothMs * 0.001 * sampleRate)));

        for (int i = 0; i < nSamples; ++i)
        {
            const float mix = mixSmoothed.getNextValue();
            const float splitFreq = splitSmoothed.getNextValue();

            // Wrap loop and trigger crossfade
            if (loopCounter >= loopSamples)
            {
                prevReadOffset = readOffset;
                readOffset = static_cast<double>(writePos);
                loopCounter = 0;
                crossfadeSamplesRemaining = fadeTotal;
            }

            float fadeAlpha = 1.0f;
            if (crossfadeSamplesRemaining > 0)
            {
                const float t = 1.0f - (static_cast<float>(crossfadeSamplesRemaining) / static_cast<float>(fadeTotal));
                fadeAlpha = 0.5f - 0.5f * std::cos(t * juce::MathConstants<float>::pi);
                --crossfadeSamplesRemaining;
            }

            for (int ch = 0; ch < nCh; ++ch)
            {
                const float in = buffer.getSample(ch, i);

                lpSplit[ch].setCutoffFrequency(splitFreq);
                hpSplit[ch].setCutoffFrequency(splitFreq);
                const float lowDry = lpSplit[ch].processSample(0, in);
                const float highIn = hpSplit[ch].processSample(0, in);

                // Write high band into circular buffer
                ringBuffer[static_cast<size_t>(ch)][static_cast<size_t>(writePos)] = highIn;

                // Read at 0.5x speed
                float htSample = readInterpolated(ch, readOffset);
                if (fadeAlpha < 1.0f)
                {
                    const float prevSample = readInterpolated(ch, prevReadOffset);
                    htSample = prevSample * (1.0f - fadeAlpha) + htSample * fadeAlpha;
                }

                const float wetHigh = highIn * (1.0f - mix) + htSample * mix;
                buffer.setSample(ch, i, lowDry + wetHigh);
            }

            writePos = (writePos + 1) % maxBufferSamples;
            readOffset += 0.5;
            if (readOffset >= static_cast<double>(maxBufferSamples))
                readOffset -= static_cast<double>(maxBufferSamples);

            prevReadOffset += 0.5;
            if (prevReadOffset >= static_cast<double>(maxBufferSamples))
                prevReadOffset -= static_cast<double>(maxBufferSamples);

            ++loopCounter;
        }
    }

private:
    float readInterpolated(int ch, double pos) const
    {
        const int idx0 = static_cast<int>(pos) % maxBufferSamples;
        const int idx1 = (idx0 + 1) % maxBufferSamples;
        const float frac = static_cast<float>(pos - std::floor(pos));
        const auto& buf = ringBuffer[static_cast<size_t>(ch)];
        return buf[static_cast<size_t>(idx0)] * (1.0f - frac) + buf[static_cast<size_t>(idx1)] * frac;
    }

    double sampleRate = 44100.0;
    int maxBufferSamples = 0;
    std::vector<std::vector<float>> ringBuffer;

    int writePos = 0;
    double readOffset = 0.0;
    double prevReadOffset = 0.0;
    int loopCounter = 0;
    int crossfadeSamplesRemaining = 0;

    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> lpSplit;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> hpSplit;

    juce::SmoothedValue<float> mixSmoothed { 0.0f };
    juce::SmoothedValue<float> splitSmoothed { 120.0f };
};
