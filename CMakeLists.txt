cmake_minimum_required(VERSION 3.22)
project(TonecraftFX VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(TonecraftFX
    COMPANY_NAME                "DreamMusic"
    PLUGIN_MANUFACTURER_CODE    Dmhs
    PLUGIN_CODE                 Tcfx
    PRODUCT_NAME                "TONECRAFT FX"
    FORMATS                     VST3 Standalone
    VST3_CATEGORIES             Fx
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE)

target_sources(TonecraftFX PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/OfflineRenderer.cpp
    Source/Parameters.cpp
    Source/FilePlayer.cpp
    Source/Presets.cpp
    Source/WaveformView.cpp)

target_compile_definitions(TonecraftFX PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(TonecraftFX
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

option(TONECRAFT_ENABLE_LTO "Link-time optimisation" ON)
if(TONECRAFT_ENABLE_LTO)
    target_link_libraries(TonecraftFX PUBLIC juce::juce_recommended_lto_flags)
endif()

# MinGW (compilação cruzada): binários sem dependências de DLLs do compilador
if(MINGW)
    target_link_options(TonecraftFX PRIVATE -static -static-libgcc -static-libstdc++)
endif()
