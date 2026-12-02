#include "PluginEditor.h"

#if HAS_WEBUI_BINARY_DATA
#include "WebUIBinaryData.h"
#endif

namespace
{
    const char* getMimeType(const juce::String& path)
    {
        if (path.endsWithIgnoreCase(".html")) return "text/html";
        if (path.endsWithIgnoreCase(".js"))   return "application/javascript";
        if (path.endsWithIgnoreCase(".css"))  return "text/css";
        if (path.endsWithIgnoreCase(".svg"))  return "image/svg+xml";
        if (path.endsWithIgnoreCase(".png"))  return "image/png";
        if (path.endsWithIgnoreCase(".json")) return "application/json";
        return "application/octet-stream";
    }
}

MasterAutomationAudioProcessorEditor::MasterAutomationAudioProcessorEditor(MasterAutomationAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      webView(juce::WebBrowserComponent::Options{}
                  .withBackend(juce::WebBrowserComponent::Options::Backend::webview2)
                  .withWinWebView2Options(
                      juce::WebBrowserComponent::Options::WinWebView2{}
                          .withUserDataFolder(juce::File::getSpecialLocation(juce::File::tempDirectory)))
                  .withNativeIntegrationEnabled()
                  .withResourceProvider([this](const auto& url) { return getResource(url); })
                  .withOptionsFrom(globalBypassRelay)
                  .withOptionsFrom(masterVolumeRelay)
                  .withOptionsFrom(inGainRelay)
                  .withOptionsFrom(outGainRelay)
                  .withOptionsFrom(m1BypassRelay)
                  .withOptionsFrom(eqPresetRelay)
                  .withOptionsFrom(eqCutoffRelay)
                  .withOptionsFrom(eqResRelay)
                  .withOptionsFrom(eqSlopeRelay)
                  .withOptionsFrom(uwMixRelay)
                  .withOptionsFrom(uwRateRelay)
                  .withOptionsFrom(uwRateHzRelay)
                  .withOptionsFrom(uwDepthRelay)
                  .withOptionsFrom(uwCutoffRelay)
                  .withOptionsFrom(uwResRelay)
                  .withOptionsFrom(m2BypassRelay)
                  .withOptionsFrom(htModeRelay)
                  .withOptionsFrom(htMixRelay)
                  .withOptionsFrom(htSmoothRelay)
                  .withOptionsFrom(htBandSplitRelay)
                  .withOptionsFrom(m3BypassRelay)
                  .withOptionsFrom(rvTypeRelay)
                  .withOptionsFrom(rvMixRelay)
                  .withOptionsFrom(rvDecayRelay)
                  .withOptionsFrom(rvPredelayRelay)
                  .withOptionsFrom(rvDampingRelay)
                  .withOptionsFrom(rvLowcutRelay)
                  .withOptionsFrom(m4BypassRelay)
                  .withOptionsFrom(vnModeRelay)
                  .withOptionsFrom(vnTriggerRelay)
                  .withOptionsFrom(vnCurveRelay)
                  .withOptionsFrom(vnSyncUpRelay)),
      globalBypassAtt(*p.apvts.getParameter(ParamIDs::globalBypass), globalBypassRelay, nullptr),
      masterVolumeAtt(*p.apvts.getParameter(ParamIDs::masterVolume), masterVolumeRelay, nullptr),
      inGainAtt(*p.apvts.getParameter(ParamIDs::inGain), inGainRelay, nullptr),
      outGainAtt(*p.apvts.getParameter(ParamIDs::outGain), outGainRelay, nullptr),
      m1BypassAtt(*p.apvts.getParameter(ParamIDs::m1Bypass), m1BypassRelay, nullptr),
      eqPresetAtt(*p.apvts.getParameter(ParamIDs::eqPreset), eqPresetRelay, nullptr),
      eqCutoffAtt(*p.apvts.getParameter(ParamIDs::eqCutoff), eqCutoffRelay, nullptr),
      eqResAtt(*p.apvts.getParameter(ParamIDs::eqRes), eqResRelay, nullptr),
      eqSlopeAtt(*p.apvts.getParameter(ParamIDs::eqSlope), eqSlopeRelay, nullptr),
      uwMixAtt(*p.apvts.getParameter(ParamIDs::uwMix), uwMixRelay, nullptr),
      uwRateAtt(*p.apvts.getParameter(ParamIDs::uwRate), uwRateRelay, nullptr),
      uwRateHzAtt(*p.apvts.getParameter(ParamIDs::uwRateHz), uwRateHzRelay, nullptr),
      uwDepthAtt(*p.apvts.getParameter(ParamIDs::uwDepth), uwDepthRelay, nullptr),
      uwCutoffAtt(*p.apvts.getParameter(ParamIDs::uwCutoff), uwCutoffRelay, nullptr),
      uwResAtt(*p.apvts.getParameter(ParamIDs::uwRes), uwResRelay, nullptr),
      m2BypassAtt(*p.apvts.getParameter(ParamIDs::m2Bypass), m2BypassRelay, nullptr),
      htModeAtt(*p.apvts.getParameter(ParamIDs::htMode), htModeRelay, nullptr),
      htMixAtt(*p.apvts.getParameter(ParamIDs::htMix), htMixRelay, nullptr),
      htSmoothAtt(*p.apvts.getParameter(ParamIDs::htSmooth), htSmoothRelay, nullptr),
      htBandSplitAtt(*p.apvts.getParameter(ParamIDs::htBandSplit), htBandSplitRelay, nullptr),
      m3BypassAtt(*p.apvts.getParameter(ParamIDs::m3Bypass), m3BypassRelay, nullptr),
      rvTypeAtt(*p.apvts.getParameter(ParamIDs::rvType), rvTypeRelay, nullptr),
      rvMixAtt(*p.apvts.getParameter(ParamIDs::rvMix), rvMixRelay, nullptr),
      rvDecayAtt(*p.apvts.getParameter(ParamIDs::rvDecay), rvDecayRelay, nullptr),
      rvPredelayAtt(*p.apvts.getParameter(ParamIDs::rvPredelay), rvPredelayRelay, nullptr),
      rvDampingAtt(*p.apvts.getParameter(ParamIDs::rvDamping), rvDampingRelay, nullptr),
      rvLowcutAtt(*p.apvts.getParameter(ParamIDs::rvLowcut), rvLowcutRelay, nullptr),
      m4BypassAtt(*p.apvts.getParameter(ParamIDs::m4Bypass), m4BypassRelay, nullptr),
      vnModeAtt(*p.apvts.getParameter(ParamIDs::vnMode), vnModeRelay, nullptr),
      vnTriggerAtt(*p.apvts.getParameter(ParamIDs::vnTrigger), vnTriggerRelay, nullptr),
      vnCurveAtt(*p.apvts.getParameter(ParamIDs::vnCurve), vnCurveRelay, nullptr),
      vnSyncUpAtt(*p.apvts.getParameter(ParamIDs::vnSyncUp), vnSyncUpRelay, nullptr)
{
    addAndMakeVisible(webView);
    webView.goToURL(juce::WebBrowserComponent::getResourceProviderRoot());

    setSize(1000, 560);
    setResizable(true, true);
    setResizeLimits(800, 448, 1600, 896);
    getConstrainer()->setFixedAspectRatio(1000.0 / 560.0);

    startTimerHz(60);
}

MasterAutomationAudioProcessorEditor::~MasterAutomationAudioProcessorEditor()
{
    stopTimer();
}

void MasterAutomationAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xFF16171A));
}

void MasterAutomationAudioProcessorEditor::resized()
{
    webView.setBounds(getLocalBounds());
}

void MasterAutomationAudioProcessorEditor::timerCallback()
{
    const auto m = audioProcessor.getMeterSnapshot();
    juce::DynamicObject::Ptr obj = new juce::DynamicObject();
    obj->setProperty("inL", m.inPeakL);
    obj->setProperty("inR", m.inPeakR);
    obj->setProperty("outL", m.outPeakL);
    obj->setProperty("outR", m.outPeakR);
    obj->setProperty("bpm", m.bpm);

    webView.emitEventIfBrowserIsVisible("meterData", juce::var(obj.get()));
}

std::optional<juce::WebBrowserComponent::Resource> MasterAutomationAudioProcessorEditor::getResource(const juce::String& url)
{
#if HAS_WEBUI_BINARY_DATA
    auto path = url.fromFirstOccurrenceOf("/", false, false);
    if (path.isEmpty() || path == "/")
        path = "index.html";

    // Match against BinaryData resources
    for (int i = 0; i < WebUIBinaryData::namedResourceListSize; ++i)
    {
        const juce::String origName = WebUIBinaryData::originalFilenames[i];
        if (origName == path || path.endsWith(origName))
        {
            int size = 0;
            const char* data = WebUIBinaryData::getNamedResource(WebUIBinaryData::namedResourceList[i], size);
            if (data != nullptr && size > 0)
            {
                std::vector<std::byte> bytes(static_cast<size_t>(size));
                std::memcpy(bytes.data(), data, static_cast<size_t>(size));
                return juce::WebBrowserComponent::Resource{ std::move(bytes), getMimeType(origName) };
            }
        }
    }
#endif
    juce::ignoreUnused(url);
    return std::nullopt;
}
