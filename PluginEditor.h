#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class TonecraftFXAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                               private juce::Timer
{
public:
    explicit TonecraftFXAudioProcessorEditor (TonecraftFXAudioProcessor&);
    ~TonecraftFXAudioProcessorEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    TonecraftFXAudioProcessor& audioProcessor;
    juce::TextButton loadButton { "LOAD AUDIO" }, filePlayButton { "FILE PLAY: OFF" };
    juce::ComboBox effectBox;
    juce::Slider mixSlider, feedbackSlider, rateSlider, driveSlider;
    juce::Label title, fileLabel, effectLabel, mixLabel, feedbackLabel, rateLabel, driveLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment, feedbackAttachment, rateAttachment, driveAttachment;
    juce::FileChooser chooser { "Select audio file" };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonecraftFXAudioProcessorEditor)
};
