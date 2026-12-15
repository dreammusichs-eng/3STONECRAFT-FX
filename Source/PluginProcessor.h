#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <thread>
#include "DSP/Effects.h"
#include "FilePlayer.h"
#include "OfflineRenderer.h"
#include "Presets.h"
#include "TimelineCapture.h"

class TonecraftAudioProcessor : public juce::AudioProcessor
{
public:
    TonecraftAudioProcessor();
    ~TonecraftAudioProcessor() override;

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
    juce::String loadFile (const juce::File& file);   // "" se correu bem, ou a mensagem de erro
    void clearFile();
    void setRegion (double startFrac, double endFrac, bool persistState = true);

    // --- região na linha do tempo do host (segundos da playlist/arranjo) ---
    void setTimelineRegion (double startSec, double endSec, bool persistState = true);
    void clearTimelineRegion() { setTimelineRegion (0.0, 0.0); }
    double getTimelineRegionStart() const noexcept { return tlStart.load(); }
    double getTimelineRegionEnd() const noexcept { return tlEnd.load(); }

    // Fluxo Draw: captura limitada e pré-alocada; todo o processamento/export ocorre fora do áudio.
    bool startCapture();
    void stopCapture();
    void clearTake();
    bool isCapturing() const noexcept { return captureArmed.load(); }
    int getTakeSamples() const noexcept { return takeSamples.load(); }
    int getTakeCapacity() const noexcept { return takeCapacity; }
    double getTakeSampleRate() const noexcept { return takeSampleRate; }
    double getTakeStartSeconds() const noexcept { return takeStartSeconds.load(); }
    std::vector<DrawStroke> getDrawStrokes() const { return drawStrokes; }
    bool addDrawStroke (double startSec, double endSec, int effectIndex);
    void clearDrawStrokes();
    bool startRender (const juce::File& destination);
    int getRenderStatus() const noexcept { return renderStatus.load(); } // 0 idle, 1 working, 2 ready, 3 error
    juce::File getRenderedFile() const { return renderedFile; }
    juce::String getRenderError() const { return renderError; }

    tc::FilePlayer filePlayer;
    tc::TimelineCapture capture;
    juce::AudioProcessorValueTreeState apvts;
    tc::PresetManager presets { apvts };

    std::atomic<float> inPeak { 0.0f }, outPeak { 0.0f };   // medidores
    std::atomic<double> hostTimeSec { 0.0 };                // posição do host (para o cursor)
    std::atomic<bool> hostTimeValid { false };
    std::atomic<bool> hostPlaying { false };

private:
    struct Slot
    {
        tc::EffectBase* fx = nullptr;
        std::atomic<float>* on = nullptr;
        std::atomic<float>* mix = nullptr;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wet;
        bool wasOn = false;
    };

    void restoreExtrasFromState();
    void saveDrawStrokesToState();
    void restoreDrawStrokesFromState();
    void updateEffectParams (double bpm);
    void processChunk (juce::AudioBuffer<float>& buffer, double chunkStartSec, bool regionOn);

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
        std::atomic<float> *flPlay, *flLoop, *flSync, *flGain, *regionOnly;
        std::atomic<float> *masterGain, *masterBpm;
    } P {};

    juce::AudioBuffer<float> wetBuffer, gateBuffer;
    juce::AudioBuffer<float> takeBuffer;
    std::atomic<int> takeSamples { 0 }, takeChannels { 2 };
    std::atomic<bool> captureArmed { false }, captureWriting { false };
    std::atomic<unsigned int> captureGeneration { 0 };
    std::atomic<double> takeStartSeconds { 0.0 }, takeBpm { 120.0 };
    double takeSampleRate = 44100.0;
    int takeCapacity = 0;
    std::vector<DrawStroke> drawStrokes; // UI/render thread only; never read by processBlock
    std::thread renderThread;
    std::atomic<int> renderStatus { 0 };
    juce::File renderedFile;
    juce::String renderError;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> masterSm;
    std::atomic<double> tlStart { 0.0 }, tlEnd { 0.0 };
    float gateValue = 1.0f;
    double currentSampleRate = 44100.0;
    bool wasPlaying = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonecraftAudioProcessor)
};
