cmake_minimum_required(VERSION 3.22)
project(VeitSynthZ VERSION 0.1.0)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(VeitSynthZ
    COMPANY_NAME "Veit"
    PLUGIN_MANUFACTURER_CODE Veit
    PLUGIN_CODE VsyZ
    FORMATS VST3 Standalone
    PRODUCT_NAME "Veit SynthZ"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    COPY_PLUGIN_AFTER_BUILD TRUE)
target_sources(VeitSynthZ PRIVATE Source/PluginProcessor.cpp)
target_compile_definitions(VeitSynthZ PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(VeitSynthZ PRIVATE juce::juce_audio_utils juce::juce_audio_processors
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
