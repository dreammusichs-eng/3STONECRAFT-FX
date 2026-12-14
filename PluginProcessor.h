#pragma once
#include <JuceHeader.h>
#include "Effects/EffectEngine.h"

class TonecraftFXAudioProcessor final : public juce::AudioProcessor
{
public:
    TonecraftFXAudioProcessor();
    ~TonecraftFXAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    juce::AudioFormatManager formatManager;
    juce::AudioBuffer<float> importedAudio;
    juce::String importedFileName;
    mutable juce::CriticalSection importedAudioLock;

    bool loadAudioFile (const juce::File& file);
    void setRegion (double startSeconds, double endSeconds);
    double getRegionStart() const { return regionStartSeconds.load(); }
    double getRegionEnd() const { return regionEndSeconds.load(); }
    double getImportedDuration() const;
    void setFilePlaybackEnabled (bool enabled) { filePlaybackEnabled.store(enabled); }
    bool isFilePlaybackEnabled() const { return filePlaybackEnabled.load(); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    TonecraftEffectEngine effectEngine;
    std::atomic<double> regionStartSeconds { 0.0 }, regionEndSeconds { 0.0 };
    std::atomic<bool> filePlaybackEnabled { false };
    std::atomic<bool> filePlayRequested { false };
    juce::AudioBuffer<float> filePlaybackBuffer;
    juce::int64 fileReadPosition = 0;
    double fileSampleRate = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonecraftFXAudioProcessor)
};
