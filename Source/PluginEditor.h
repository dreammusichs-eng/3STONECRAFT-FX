#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <memory>
#include <vector>
#include "PluginProcessor.h"
#include "WaveformView.h"

// Editor: sete módulos gerados a partir dos parâmetros reais do plugin, presets, vista da
// playlist/ficheiro, master, BPM e medidores. Tudo ligado ao APVTS (automação no FL Studio).
class TonecraftAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      public juce::DragAndDropContainer,
                                      private juce::Timer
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
        juce::String id;
        std::unique_ptr<juce::Component> comp;
        std::unique_ptr<juce::Label> label;
        std::shared_ptr<void> attachment;   // declarado por último: destruído primeiro
    };

    struct Module
    {
        juce::String prefix, title;
        juce::Colour accent;
        Control* onCtl = nullptr;
        std::atomic<float>* onValue = nullptr;
        std::vector<std::unique_ptr<Control>> controls;
        juce::Rectangle<int> area;
    };

    std::unique_ptr<Control> makeControl (juce::RangedAudioParameter&, juce::Colour accent, bool linear);
    void timerCallback() override;
    void updateFileLabel();
    void updatePresetButton();
    void showPresetMenu();
    void showSaveDialog();
    void setAllOn (bool on);

    TonecraftAudioProcessor& proc;
    juce::LookAndFeel_V4 laf;
    std::vector<Module> modules;
    std::vector<std::unique_ptr<Control>> masterControls, fileControls;
    WaveformView waveView { proc };

    juce::TextButton srcPlaylist { "Playlist" }, srcFile { "Ficheiro" };
    juce::TextButton presetButton { "Presets" }, allOnButton { "ALL ON" }, allOffButton { "ALL OFF" };
    juce::TextButton resetButton { "Repor região" }, clearCaptureButton { "Limpar captura" };
    juce::TextButton loadButton { "Carregar..." }, clearButton { "Limpar" };
    juce::TextButton captureButton { "Capturar take" }, renderButton { "Renderizar WAV" }, dragClipButton { "Arrastar clip para DAW" };
    juce::ComboBox drawEffectSelector;
    juce::Label fileLabel;
    juce::Label drawStatusLabel;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String presetName;
    juce::Rectangle<int> meterArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonecraftAudioProcessorEditor)
};
