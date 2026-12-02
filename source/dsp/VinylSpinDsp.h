#pragma once

#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cmath>
#include <algorithm>

class VinylSpinDsp
{
public:
    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        // Max 2 bars at 30 BPM = 16 seconds
        maxDelaySamples = static_cast<int>(sampleRate * 16.0);
        delayBuf.assign(2, std::vector<float>(static_cast<size_t>(maxDelaySamples), 0.0f));
        reset();
    }

    void reset()
    {
        for (auto& ch : delayBuf) std::fill(ch.begin(), ch.end(), 0.0f);
        writePos = 0;
        delayOffset = 0.0;
        progress = 0.0; // 0.0 = normal 1.0x, 1.0 = stopped 0.0x
        wasTriggered = false;
        crossfadeToLive = 0;
    }

    struct Params
    {
        int mode = 2; // 0: 1/4 Bar (1 beat), 1: 1/2 Bar (2 beats), 2: 1 Bar (4 beats), 3: 2 Bars (8 beats)
        bool triggered = false;
        int curve = 1; // 0: Linear, 1: Exp, 2: Log
        bool syncSpinUp = true;
        double bpm = 120.0;
    };

    void process(juce::AudioBuffer<float>& buffer, const Params& p)
    {
        const int nSamples = buffer.getNumSamples();
        const int nCh = std::min(buffer.getNumChannels(), 2);
        if (nSamples == 0 || nCh == 0 || maxDelaySamples <= 8) return;

        static constexpr double beatsPerMode[] = { 1.0, 2.0, 4.0, 8.0 };
        const double beats = beatsPerMode[juce::jlimit(0, 3, p.mode)];
        const double durationSec = (60.0 / std::max(30.0, p.bpm)) * beats;
        const double stepPerSample = 1.0 / std::max(1.0, durationSec * sampleRate);

        if (wasTriggered && !p.triggered && !p.syncSpinUp)
        {
            // Instant spin-up crossfade back to 1.0x
            progress = 0.0;
            delayOffset = 0.0;
            crossfadeToLive = static_cast<int>(sampleRate * 0.015);
        }
        wasTriggered = p.triggered;

        for (int i = 0; i < nSamples; ++i)
        {
            if (p.triggered)
            {
                progress = std::min(1.0, progress + stepPerSample);
            }
            else if (p.syncSpinUp)
            {
                progress = std::max(0.0, progress - stepPerSample);
            }

            // Compute speed from progress [0..1] -> [1..0]
            double shaped = progress;
            if (p.curve == 1)      shaped = progress * progress; // Exp
            else if (p.curve == 2) shaped = std::sqrt(progress); // Log

            const double speed = 1.0 - shaped;
            // Gain fades out smoothly right as platter hits 0.0x
            const float stopGain = static_cast<float>(juce::jlimit(0.0, 1.0, speed * 8.0));

            if (progress <= 0.00001)
            {
                delayOffset = 0.0;
            }
            else
            {
                delayOffset = juce::jlimit(0.0, static_cast<double>(maxDelaySamples - 8),
                                           delayOffset + (1.0 - speed));
            }

            float liveBlend = 1.0f;
            if (crossfadeToLive > 0)
            {
                liveBlend = 1.0f - static_cast<float>(crossfadeToLive) / static_cast<float>(std::max(1.0, sampleRate * 0.015));
                --crossfadeToLive;
            }

            for (int ch = 0; ch < nCh; ++ch)
            {
                const float in = buffer.getSample(ch, i);
                delayBuf[static_cast<size_t>(ch)][static_cast<size_t>(writePos)] = in;

                if (progress <= 0.00001)
                {
                    buffer.setSample(ch, i, in * liveBlend);
                }
                else
                {
                    double readPos = static_cast<double>(writePos) - delayOffset;
                    while (readPos < 0.0) readPos += static_cast<double>(maxDelaySamples);
                    const float delayed = readLagrange4(ch, readPos);
                    buffer.setSample(ch, i, delayed * stopGain);
                }
            }

            writePos = (writePos + 1) % maxDelaySamples;
        }
    }

private:
    float readLagrange4(int ch, double pos) const
    {
        const int i1 = static_cast<int>(std::floor(pos)) % maxDelaySamples;
        const int i0 = (i1 - 1 + maxDelaySamples) % maxDelaySamples;
        const int i2 = (i1 + 1) % maxDelaySamples;
        const int i3 = (i1 + 2) % maxDelaySamples;

        const float t = static_cast<float>(pos - std::floor(pos));
        const auto& buf = delayBuf[static_cast<size_t>(ch)];

        const float y0 = buf[static_cast<size_t>(i0)];
        const float y1 = buf[static_cast<size_t>(i1)];
        const float y2 = buf[static_cast<size_t>(i2)];
        const float y3 = buf[static_cast<size_t>(i3)];

        const float c0 = y1;
        const float c1 = y2 - y0 * (1.0f / 3.0f) - y1 * 0.5f - y3 * (1.0f / 6.0f);
        const float c2 = 0.5f * (y0 + y2) - y1;
        const float c3 = (1.0f / 6.0f) * (y3 - y0) + 0.5f * (y1 - y2);

        return ((c3 * t + c2) * t + c1) * t + c0;
    }

    double sampleRate = 44100.0;
    int maxDelaySamples = 0;
    std::vector<std::vector<float>> delayBuf;

    int writePos = 0;
    double delayOffset = 0.0;
    double progress = 0.0;
    bool wasTriggered = false;
    int crossfadeToLive = 0;
};
