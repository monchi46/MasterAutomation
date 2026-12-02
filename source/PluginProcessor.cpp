#include "PluginProcessor.h"
#include "PluginEditor.h"

MasterAutomationAudioProcessor::MasterAutomationAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
}

void MasterAutomationAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32>(juce::jmax(1, getTotalNumOutputChannels()));

    eqUnderwaterDsp.prepare(spec);
    halftimeDsp.prepare(spec);
    reverbDsp.prepare(spec);
    vinylSpinDsp.prepare(spec);

    inGainSmoothed.reset(sampleRate, 0.02);
    outGainSmoothed.reset(sampleRate, 0.02);
    masterVolSmoothed.reset(sampleRate, 0.02);
    globalBypassSmoothed.reset(sampleRate, 0.005); // 5ms anti-click crossfade

    dryBypassBuffer.setSize(2, samplesPerBlock, false, false, true);
}

void MasterAutomationAudioProcessor::releaseResources()
{
}

bool MasterAutomationAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void MasterAutomationAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int nSamples = buffer.getNumSamples();
    const int nCh = juce::jmin(buffer.getNumChannels(), 2);
    if (nSamples == 0 || nCh == 0) return;

    // Read host BPM safely
    double bpm = 120.0;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto hostBpm = pos->getBpm())
                bpm = juce::jlimit(30.0, 300.0, *hostBpm);
        }
    }
    currentBpm.store(bpm, std::memory_order_relaxed);

    // Save dry signal for 5ms global bypass crossfade
    for (int ch = 0; ch < nCh; ++ch)
        dryBypassBuffer.copyFrom(ch, 0, buffer, ch, 0, nSamples);

    const bool globalBypass = apvts.getRawParameterValue(ParamIDs::globalBypass)->load() > 0.5f;
    globalBypassSmoothed.setTargetValue(globalBypass ? 0.0f : 1.0f);

    // Input Gain
    const float inGainTarget = dbToGainWithFloor(apvts.getRawParameterValue(ParamIDs::inGain)->load());
    inGainSmoothed.setTargetValue(inGainTarget);

    float pkInL = 0.0f, pkInR = 0.0f;
    for (int i = 0; i < nSamples; ++i)
    {
        const float g = inGainSmoothed.getNextValue();
        for (int ch = 0; ch < nCh; ++ch)
        {
            const float s = buffer.getSample(ch, i) * g;
            buffer.setSample(ch, i, s);
            if (ch == 0) pkInL = std::max(pkInL, std::abs(s));
            else         pkInR = std::max(pkInR, std::abs(s));
        }
    }
    if (nCh == 1) pkInR = pkInL;
    inPeakL.store(pkInL, std::memory_order_relaxed);
    inPeakR.store(pkInR, std::memory_order_relaxed);

    // 1. EQ & Underwater
    if (apvts.getRawParameterValue(ParamIDs::m1Bypass)->load() < 0.5f)
    {
        EqUnderwaterDsp::Params p;
        p.eqPreset     = static_cast<int>(apvts.getRawParameterValue(ParamIDs::eqPreset)->load());
        p.eqCutoff     = apvts.getRawParameterValue(ParamIDs::eqCutoff)->load();
        p.eqRes        = apvts.getRawParameterValue(ParamIDs::eqRes)->load();
        p.eqSlope      = static_cast<int>(apvts.getRawParameterValue(ParamIDs::eqSlope)->load());
        p.uwMix        = apvts.getRawParameterValue(ParamIDs::uwMix)->load();
        p.uwRateChoice = static_cast<int>(apvts.getRawParameterValue(ParamIDs::uwRate)->load());
        p.uwRateHz     = apvts.getRawParameterValue(ParamIDs::uwRateHz)->load();
        p.uwDepth      = apvts.getRawParameterValue(ParamIDs::uwDepth)->load();
        p.uwCutoff     = apvts.getRawParameterValue(ParamIDs::uwCutoff)->load();
        p.uwRes        = apvts.getRawParameterValue(ParamIDs::uwRes)->load();
        p.bpm          = bpm;
        eqUnderwaterDsp.process(buffer, p);
    }

    // 2. Halftime
    if (apvts.getRawParameterValue(ParamIDs::m2Bypass)->load() < 0.5f)
    {
        HalftimeDsp::Params p;
        p.mode        = static_cast<int>(apvts.getRawParameterValue(ParamIDs::htMode)->load());
        p.mix         = apvts.getRawParameterValue(ParamIDs::htMix)->load();
        p.smoothMs    = apvts.getRawParameterValue(ParamIDs::htSmooth)->load();
        p.bandSplitHz = apvts.getRawParameterValue(ParamIDs::htBandSplit)->load();
        p.bpm         = bpm;
        halftimeDsp.process(buffer, p);
    }

    // 3. Reverb
    if (apvts.getRawParameterValue(ParamIDs::m3Bypass)->load() < 0.5f)
    {
        ReverbDsp::Params p;
        p.type       = static_cast<int>(apvts.getRawParameterValue(ParamIDs::rvType)->load());
        p.mix        = apvts.getRawParameterValue(ParamIDs::rvMix)->load();
        p.decay      = apvts.getRawParameterValue(ParamIDs::rvDecay)->load();
        p.preDelayMs = apvts.getRawParameterValue(ParamIDs::rvPredelay)->load();
        p.damping    = apvts.getRawParameterValue(ParamIDs::rvDamping)->load();
        p.lowCutHz   = apvts.getRawParameterValue(ParamIDs::rvLowcut)->load();
        reverbDsp.process(buffer, p);
    }

    // 4. Vinyl Spin
    if (apvts.getRawParameterValue(ParamIDs::m4Bypass)->load() < 0.5f)
    {
        VinylSpinDsp::Params p;
        p.mode       = static_cast<int>(apvts.getRawParameterValue(ParamIDs::vnMode)->load());
        p.triggered  = apvts.getRawParameterValue(ParamIDs::vnTrigger)->load() > 0.5f;
        p.curve      = static_cast<int>(apvts.getRawParameterValue(ParamIDs::vnCurve)->load());
        p.syncSpinUp = apvts.getRawParameterValue(ParamIDs::vnSyncUp)->load() > 0.5f;
        p.bpm        = bpm;
        vinylSpinDsp.process(buffer, p);
    }

    // 5. Master Volume & Output Gain + Global Bypass crossfade
    const float masterNorm = apvts.getRawParameterValue(ParamIDs::masterVolume)->load();
    masterVolSmoothed.setTargetValue(masterCurve(masterNorm));
    outGainSmoothed.setTargetValue(dbToGainWithFloor(apvts.getRawParameterValue(ParamIDs::outGain)->load()));

    float pkOutL = 0.0f, pkOutR = 0.0f;
    for (int i = 0; i < nSamples; ++i)
    {
        const float mVol = masterVolSmoothed.getNextValue();
        const float oGain = outGainSmoothed.getNextValue();
        const float activeMix = globalBypassSmoothed.getNextValue();

        for (int ch = 0; ch < nCh; ++ch)
        {
            const float wet = buffer.getSample(ch, i) * mVol * oGain;
            const float dry = dryBypassBuffer.getSample(ch, i);
            const float out = dry * (1.0f - activeMix) + wet * activeMix;
            buffer.setSample(ch, i, out);

            if (ch == 0) pkOutL = std::max(pkOutL, std::abs(out));
            else         pkOutR = std::max(pkOutR, std::abs(out));
        }
    }
    if (nCh == 1) pkOutR = pkOutL;
    outPeakL.store(pkOutL, std::memory_order_relaxed);
    outPeakR.store(pkOutR, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* MasterAutomationAudioProcessor::createEditor()
{
    return new MasterAutomationAudioProcessorEditor(*this);
}

void MasterAutomationAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void MasterAutomationAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MasterAutomationAudioProcessor();
}
