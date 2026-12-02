cmake_minimum_required(VERSION 3.22)

project(MasterAutomation VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# Fetch JUCE 8
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

# Check if webui/dist exists; if not, warn during configure
set(WEBUI_DIST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/webui/dist")
file(GLOB_RECURSE WEBUI_DIST_FILES CONFIGURE_DEPENDS "${WEBUI_DIST_DIR}/*")

juce_add_plugin(MasterAutomation
    COMPANY_NAME "MasterAutomation"
    PLUGIN_MANUFACTURER_CODE Maut
    PLUGIN_CODE MAut
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS VST3 Standalone
    PRODUCT_NAME "Master Automation"
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
)

if(WIN32)
    target_compile_definitions(MasterAutomation PUBLIC
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
    )
endif()

if(WEBUI_DIST_FILES)
    juce_add_binary_data(MasterAutomationWebUI
        HEADER_NAME "WebUIBinaryData.h"
        NAMESPACE WebUIBinaryData
        SOURCES ${WEBUI_DIST_FILES}
    )
    target_link_libraries(MasterAutomation PRIVATE MasterAutomationWebUI)
    target_compile_definitions(MasterAutomation PRIVATE HAS_WEBUI_BINARY_DATA=1)
else()
    message(WARNING "webui/dist not found. Run 'npm install && npm run build' inside webui/ before building.")
    target_compile_definitions(MasterAutomation PRIVATE HAS_WEBUI_BINARY_DATA=0)
endif()

target_sources(MasterAutomation PRIVATE
    source/PluginProcessor.cpp
    source/PluginEditor.cpp
)

target_include_directories(MasterAutomation PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/source
)

target_compile_definitions(MasterAutomation PUBLIC
    JUCE_WEB_BROWSER=1
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(MasterAutomation PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
