#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include "DSP/Effects.h"
#include "FilePlayer.h"

class TonecraftAudioProcessor : public juce::AudioProcessor
{
public:
    TonecraftAudioProcessor();
    ~TonecraftAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "TONECRAFT FX"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // --- ficheiro importado (thread da interface) ---
    juce::String loadFile (const juce::File& file);   // devolve "" se correu bem, ou a mensagem de erro
    void clearFile();
    void setRegion (double startFrac, double endFrac);

    tc::FilePlayer filePlayer;
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> inPeak { 0.0f }, outPeak { 0.0f };   // lidos pelo editor (medidores)

private:
    struct Slot
    {
        tc::EffectBase* fx = nullptr;
        std::atomic<float>* on = nullptr;
        std::atomic<float>* mix = nullptr;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wet;
        bool wasOn = false;
    };

    void restoreFileFromState();
    void updateEffectParams (double bpm);
    void processChunk (juce::AudioBuffer<float>& buffer);

    tc::CleanEffect clean;
    tc::StutterEffect stutter;
    tc::TapeEffect tape;
    tc::ThrowEffect throwFx;
    tc::DoublerEffect doubler;
    tc::DemonEffect demon;
    tc::ReverseEffect reverse;

    // Ordem da cadeia: CLEAN > DOUBLER > TAPE > DEMON > STUTTER > REVERSE > THROW
    std::array<Slot, 7> slots;

    struct Ptrs
    {
        std::atomic<float> *clGain, *clLowCut, *clLow, *clMid, *clHigh;
        std::atomic<float> *stDiv, *stReps, *stGate;
        std::atomic<float> *tpDrive, *tpWarmth, *tpTone, *tpWow, *tpFlutter, *tpNoise;
        std::atomic<float> *thSync, *thTime, *thDiv, *thFb, *thTone, *thPing;
        std::atomic<float> *dbWidth, *dbDelay, *dbDetune;
        std::atomic<float> *dmMode, *dmDrive, *dmTone, *dmLevel;
        std::atomic<float> *rvDiv, *rvFb;
        std::atomic<float> *flPlay, *flLoop, *flSync, *flGain;
        std::atomic<float> *masterGain, *masterBpm;
    } P {};

    juce::AudioBuffer<float> wetBuffer;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> masterSm;
    double currentSampleRate = 44100.0;
    bool wasPlaying = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonecraftAudioProcessor)
};
