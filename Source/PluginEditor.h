#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <memory>
#include <vector>
#include "PluginProcessor.h"
#include "WaveformView.h"

// Editor da Fase 1: sete módulos gerados a partir dos parâmetros reais do plugin
// (ON/OFF, Mix e controlos próprios), master, BPM e medidores. Todos os controlos
// estão ligados ao APVTS, por isso a automação no FL Studio funciona.
class TonecraftAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TonecraftAudioProcessorEditor (TonecraftAudioProcessor&);
    ~TonecraftAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    enum class Kind { slider, combo, toggle };

    struct Control
    {
        Kind kind = Kind::slider;
        std::unique_ptr<juce::Component> comp;
        std::unique_ptr<juce::Label> label;
        std::shared_ptr<void> attachment;   // declarado por último: destruído primeiro
    };

    struct Module
    {
        juce::String prefix, title;
        juce::Colour accent;
        Control* onCtl = nullptr;
        std::vector<std::unique_ptr<Control>> controls;
        juce::Rectangle<int> area;
    };

    std::unique_ptr<Control> makeControl (juce::RangedAudioParameter&, juce::Colour accent, bool linear);
    void timerCallback() override;
    void updateFileLabel();

    TonecraftAudioProcessor& proc;
    juce::LookAndFeel_V4 laf;
    std::vector<Module> modules;
    std::vector<std::unique_ptr<Control>> masterControls, fileControls;
    WaveformView waveView { proc };
    juce::TextButton loadButton { "Carregar..." }, clearButton { "Limpar" }, resetButton { "Repor região" };
    juce::Label fileLabel;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> meterArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonecraftAudioProcessorEditor)
};
