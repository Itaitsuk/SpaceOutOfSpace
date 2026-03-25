cmake_minimum_required(VERSION 3.22)
project(SpaceOutOfSpace VERSION 1.0.0)

set(JUCE_PATH "/Users/itaitsuk/Downloads/JUCE"
    CACHE PATH "Path to JUCE framework source")

add_subdirectory(${JUCE_PATH} JUCE)

juce_add_plugin(SpaceOutOfSpace
    COMPANY_NAME                  "ITS"
    PLUGIN_MANUFACTURER_CODE      "ITSa"
    PLUGIN_CODE                   "SooS"
    FORMATS                       AU VST3
    PRODUCT_NAME                  "Space out of Space"
    IS_SYNTH                      FALSE
    NEEDS_MIDI_INPUT              FALSE
    NEEDS_MIDI_OUTPUT             FALSE
    IS_MIDI_EFFECT                FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS   FALSE
    AU_MAIN_TYPE                  "kAudioUnitType_Effect"
)

juce_generate_juce_header(SpaceOutOfSpace)

target_sources(SpaceOutOfSpace
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
)

target_compile_definitions(SpaceOutOfSpace
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_compile_features(SpaceOutOfSpace PUBLIC cxx_std_17)

target_link_libraries(SpaceOutOfSpace
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
