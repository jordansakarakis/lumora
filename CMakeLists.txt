cmake_minimum_required(VERSION 3.22)
project(Lumora VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Use a local JUCE checkout if JUCE_DIR is given, otherwise download it.
set(JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout (optional)")
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

if(APPLE)
    set(LUMORA_FORMATS VST3 AU Standalone)
else()
    set(LUMORA_FORMATS VST3 Standalone)
endif()

juce_add_plugin(Lumora
    COMPANY_NAME "Lumora Audio"
    BUNDLE_ID com.lumoraaudio.lumora
    PLUGIN_MANUFACTURER_CODE Lumo
    PLUGIN_CODE Lmr1
    FORMATS ${LUMORA_FORMATS}
    PRODUCT_NAME "Lumora"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Fx Distortion Reverb
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE)

target_sources(Lumora PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Lumora PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Lumora
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Offline renderer used to test presets: renders a WAV through every preset.
option(LUMORA_RENDER_TOOL "Build the offline preset renderer" OFF)
if(LUMORA_RENDER_TOOL)
    juce_add_console_app(LumoraRender PRODUCT_NAME "LumoraRender")
    target_sources(LumoraRender PRIVATE
        tools/Render.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)
    target_compile_definitions(LumoraRender PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 LUMORA_NO_PLUGIN_ENTRY=1
        JucePlugin_Name="Lumora")
    target_link_libraries(LumoraRender PRIVATE
        juce::juce_audio_utils juce::juce_dsp
        juce::juce_recommended_config_flags)
endif()
