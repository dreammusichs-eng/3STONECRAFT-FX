cmake_minimum_required(VERSION 3.22)
project(TONECRAFT_FX VERSION 0.1.0)

include(FetchContent)
FetchContent_Declare(
  JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.6
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(TONECRAFT_FX
    COMPANY_NAME "Tonecraft Audio"
    BUNDLE_ID "audio.tonecraft.fx"
    PLUGIN_MANUFACTURER_CODE Tncf
    PLUGIN_CODE Tcf1
    FORMATS VST3 Standalone
    PRODUCT_NAME "TONECRAFT FX"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(TONECRAFT_FX PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Effects/EffectEngine.cpp
)
target_include_directories(TONECRAFT_FX PRIVATE Source)
target_compile_features(TONECRAFT_FX PRIVATE cxx_std_17)
target_link_libraries(TONECRAFT_FX PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
