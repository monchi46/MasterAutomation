#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace ParamIDs
{
    // Master
    inline constexpr const char* globalBypass   = "global_bypass";
    inline constexpr const char* masterVolume   = "master_volume";
    inline constexpr const char* inGain         = "in_gain";
    inline constexpr const char* outGain        = "out_gain";

    // Module 1: EQ & Underwater
    inline constexpr const char* m1Bypass       = "m1_bypass";
    inline constexpr const char* eqPreset       = "eq_preset";
    inline constexpr const char* eqCutoff       = "eq_cutoff";
    inline constexpr const char* eqRes          = "eq_res";
    inline constexpr const char* eqSlope        = "eq_slope";
    inline constexpr const char* uwMix          = "uw_mix";
    inline constexpr const char* uwRate         = "uw_rate";
    inline constexpr const char* uwRateHz       = "uw_rate_hz";
    inline constexpr const char* uwDepth        = "uw_depth";
    inline constexpr const char* uwCutoff       = "uw_cutoff";
    inline constexpr const char* uwRes          = "uw_res";

    // Module 2: Halftime
    inline constexpr const char* m2Bypass       = "m2_bypass";
    inline constexpr const char* htMode         = "ht_mode";
    inline constexpr const char* htMix          = "ht_mix";
    inline constexpr const char* htSmooth       = "ht_smooth";
    inline constexpr const char* htBandSplit    = "ht_band_split";

    // Module 3: Reverb
    inline constexpr const char* m3Bypass       = "m3_bypass";
    inline constexpr const char* rvType         = "rv_type";
    inline constexpr const char* rvMix          = "rv_mix";
    inline constexpr const char* rvDecay        = "rv_decay";
    inline constexpr const char* rvPredelay     = "rv_predelay";
    inline constexpr const char* rvDamping      = "rv_damping";
    inline constexpr const char* rvLowcut       = "rv_lowcut";

    // Module 4: Vinyl Spin
    inline constexpr const char* m4Bypass       = "m4_bypass";
    inline constexpr const char* vnMode         = "vn_mode";
    inline constexpr const char* vnTrigger      = "vn_trigger";
    inline constexpr const char* vnCurve        = "vn_curve";
    inline constexpr const char* vnSyncUp       = "vn_sync_up";
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Master
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ ParamIDs::globalBypass, 1 }, "Global Bypass", false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::masterVolume, 1 }, "Master Volume",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 1.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::inGain, 1 }, "Input Gain",
        juce::NormalisableRange<float>(-60.0f, 6.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::outGain, 1 }, "Output Gain",
        juce::NormalisableRange<float>(-60.0f, 6.0f, 0.1f), 0.0f));

    // Module 1: EQ & Underwater
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ ParamIDs::m1Bypass, 1 }, "EQ/UW Bypass", false));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ ParamIDs::eqPreset, 1 }, "EQ Preset",
        juce::StringArray{ "808 CUT", "HIGH-PASS", "LOW-PASS", "RADIO", "CUSTOM" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::eqCutoff, 1 }, "EQ Cutoff",
        juce::NormalisableRange<float>(20.0f, 20000.0f, 0.1f, 0.25f), 120.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::eqRes, 1 }, "EQ Resonance",
        juce::NormalisableRange<float>(0.5f, 10.0f, 0.01f, 0.5f), 0.707f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ ParamIDs::eqSlope, 1 }, "EQ Slope",
        juce::StringArray{ "12 dB/oct", "24 dB/oct" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::uwMix, 1 }, "Underwater Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ ParamIDs::uwRate, 1 }, "Underwater Rate",
        juce::StringArray{ "1/4", "1/2", "1 BAR", "2 BARS", "4 BARS", "FREE" }, 2));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::uwRateHz, 1 }, "Underwater Rate Hz",
        juce::NormalisableRange<float>(0.05f, 10.0f, 0.01f, 0.5f), 1.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::uwDepth, 1 }, "Underwater Depth",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 65.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::uwCutoff, 1 }, "Underwater Cutoff",
        juce::NormalisableRange<float>(80.0f, 8000.0f, 1.0f, 0.3f), 450.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::uwRes, 1 }, "Underwater Res",
        juce::NormalisableRange<float>(0.5f, 10.0f, 0.01f, 0.5f), 2.2f));

    // Module 2: Halftime
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ ParamIDs::m2Bypass, 1 }, "Halftime Bypass", false));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ ParamIDs::htMode, 1 }, "Halftime Mode",
        juce::StringArray{ "1/4 BAR", "1/2 BAR", "1 BAR", "2 BARS" }, 2));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::htMix, 1 }, "Halftime Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::htSmooth, 1 }, "Halftime Smooth",
        juce::NormalisableRange<float>(1.0f, 100.0f, 0.1f), 15.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::htBandSplit, 1 }, "Halftime Band Split",
        juce::NormalisableRange<float>(20.0f, 500.0f, 1.0f, 0.5f), 120.0f));

    // Module 3: Reverb
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ ParamIDs::m3Bypass, 1 }, "Reverb Bypass", false));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ ParamIDs::rvType, 1 }, "Reverb Type",
        juce::StringArray{ "ROOM", "HALL", "PLATE", "DARK AMBIENT" }, 3));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::rvMix, 1 }, "Reverb Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::rvDecay, 1 }, "Reverb Decay",
        juce::NormalisableRange<float>(0.1f, 1.0f, 0.01f), 0.65f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::rvPredelay, 1 }, "Reverb Pre-Delay",
        juce::NormalisableRange<float>(0.0f, 150.0f, 0.5f), 20.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::rvDamping, 1 }, "Reverb Damping",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.45f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ ParamIDs::rvLowcut, 1 }, "Reverb Low-Cut",
        juce::NormalisableRange<float>(20.0f, 600.0f, 1.0f, 0.5f), 140.0f));

    // Module 4: Vinyl Spin
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ ParamIDs::m4Bypass, 1 }, "Vinyl Bypass", false));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ ParamIDs::vnMode, 1 }, "Vinyl Duration",
        juce::StringArray{ "1/4 BAR", "1/2 BAR", "1 BAR", "2 BARS" }, 2));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ ParamIDs::vnTrigger, 1 }, "Vinyl Spin Trigger", false));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ ParamIDs::vnCurve, 1 }, "Vinyl Curve",
        juce::StringArray{ "LINEAR", "EXP", "LOG" }, 1));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ ParamIDs::vnSyncUp, 1 }, "Vinyl Sync Spin-Up", true));

    return { params.begin(), params.end() };
}
