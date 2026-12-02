#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class MasterAutomationAudioProcessorEditor : public juce::AudioProcessorEditor,
                                             private juce::Timer
{
public:
    explicit MasterAutomationAudioProcessorEditor(MasterAutomationAudioProcessor&);
    ~MasterAutomationAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    std::optional<juce::WebBrowserComponent::Resource> getResource(const juce::String& url);

    MasterAutomationAudioProcessor& audioProcessor;

    // Relays (must be declared BEFORE webView so they outlive it)
    juce::WebToggleButtonRelay globalBypassRelay { ParamIDs::globalBypass };
    juce::WebSliderRelay masterVolumeRelay       { ParamIDs::masterVolume };
    juce::WebSliderRelay inGainRelay             { ParamIDs::inGain };
    juce::WebSliderRelay outGainRelay            { ParamIDs::outGain };

    juce::WebToggleButtonRelay m1BypassRelay     { ParamIDs::m1Bypass };
    juce::WebComboBoxRelay eqPresetRelay         { ParamIDs::eqPreset };
    juce::WebSliderRelay eqCutoffRelay           { ParamIDs::eqCutoff };
    juce::WebSliderRelay eqResRelay              { ParamIDs::eqRes };
    juce::WebComboBoxRelay eqSlopeRelay          { ParamIDs::eqSlope };
    juce::WebSliderRelay uwMixRelay              { ParamIDs::uwMix };
    juce::WebComboBoxRelay uwRateRelay           { ParamIDs::uwRate };
    juce::WebSliderRelay uwRateHzRelay           { ParamIDs::uwRateHz };
    juce::WebSliderRelay uwDepthRelay            { ParamIDs::uwDepth };
    juce::WebSliderRelay uwCutoffRelay           { ParamIDs::uwCutoff };
    juce::WebSliderRelay uwResRelay              { ParamIDs::uwRes };

    juce::WebToggleButtonRelay m2BypassRelay     { ParamIDs::m2Bypass };
    juce::WebComboBoxRelay htModeRelay           { ParamIDs::htMode };
    juce::WebSliderRelay htMixRelay              { ParamIDs::htMix };
    juce::WebSliderRelay htSmoothRelay           { ParamIDs::htSmooth };
    juce::WebSliderRelay htBandSplitRelay        { ParamIDs::htBandSplit };

    juce::WebToggleButtonRelay m3BypassRelay     { ParamIDs::m3Bypass };
    juce::WebComboBoxRelay rvTypeRelay           { ParamIDs::rvType };
    juce::WebSliderRelay rvMixRelay              { ParamIDs::rvMix };
    juce::WebSliderRelay rvDecayRelay            { ParamIDs::rvDecay };
    juce::WebSliderRelay rvPredelayRelay         { ParamIDs::rvPredelay };
    juce::WebSliderRelay rvDampingRelay          { ParamIDs::rvDamping };
    juce::WebSliderRelay rvLowcutRelay           { ParamIDs::rvLowcut };

    juce::WebToggleButtonRelay m4BypassRelay     { ParamIDs::m4Bypass };
    juce::WebComboBoxRelay vnModeRelay           { ParamIDs::vnMode };
    juce::WebToggleButtonRelay vnTriggerRelay    { ParamIDs::vnTrigger };
    juce::WebComboBoxRelay vnCurveRelay          { ParamIDs::vnCurve };
    juce::WebToggleButtonRelay vnSyncUpRelay     { ParamIDs::vnSyncUp };

    juce::WebBrowserComponent webView;

    // Parameter Attachments
    juce::WebToggleButtonParameterAttachment globalBypassAtt;
    juce::WebSliderParameterAttachment masterVolumeAtt;
    juce::WebSliderParameterAttachment inGainAtt;
    juce::WebSliderParameterAttachment outGainAtt;

    juce::WebToggleButtonParameterAttachment m1BypassAtt;
    juce::WebComboBoxParameterAttachment eqPresetAtt;
    juce::WebSliderParameterAttachment eqCutoffAtt;
    juce::WebSliderParameterAttachment eqResAtt;
    juce::WebComboBoxParameterAttachment eqSlopeAtt;
    juce::WebSliderParameterAttachment uwMixAtt;
    juce::WebComboBoxParameterAttachment uwRateAtt;
    juce::WebSliderParameterAttachment uwRateHzAtt;
    juce::WebSliderParameterAttachment uwDepthAtt;
    juce::WebSliderParameterAttachment uwCutoffAtt;
    juce::WebSliderParameterAttachment uwResAtt;

    juce::WebToggleButtonParameterAttachment m2BypassAtt;
    juce::WebComboBoxParameterAttachment htModeAtt;
    juce::WebSliderParameterAttachment htMixAtt;
    juce::WebSliderParameterAttachment htSmoothAtt;
    juce::WebSliderParameterAttachment htBandSplitAtt;

    juce::WebToggleButtonParameterAttachment m3BypassAtt;
    juce::WebComboBoxParameterAttachment rvTypeAtt;
    juce::WebSliderParameterAttachment rvMixAtt;
    juce::WebSliderParameterAttachment rvDecayAtt;
    juce::WebSliderParameterAttachment rvPredelayAtt;
    juce::WebSliderParameterAttachment rvDampingAtt;
    juce::WebSliderParameterAttachment rvLowcutAtt;

    juce::WebToggleButtonParameterAttachment m4BypassAtt;
    juce::WebComboBoxParameterAttachment vnModeAtt;
    juce::WebToggleButtonParameterAttachment vnTriggerAtt;
    juce::WebComboBoxParameterAttachment vnCurveAtt;
    juce::WebToggleButtonParameterAttachment vnSyncUpAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MasterAutomationAudioProcessorEditor)
};
