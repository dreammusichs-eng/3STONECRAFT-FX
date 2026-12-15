#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

namespace tc
{
// Áudio importado (imutável depois de carregado) + picos pré-calculados para desenhar.
struct Clip
{
    static constexpr int kBin = 256;              // amostras por "bin" de pico
    juce::AudioBuffer<float> audio;               // 1 ou 2 canais
    double sampleRate = 44100.0;
    juce::String name, path;
    std::vector<float> binMin, binMax;

    int numSamples() const noexcept { return audio.getNumSamples(); }
    double durationSeconds() const noexcept { return sampleRate > 0.0 ? numSamples() / sampleRate : 0.0; }
};

// Reprodução de ficheiro importado, somada à entrada do plugin.
// - load()/clear()/setRegion() correm na thread da interface.
// - process() corre na thread de áudio: sem locks, sem alocações.
//   O clip é trocado por um ponteiro atómico; o clip antigo só é libertado
//   pela thread da interface, passados 2 s (collectGarbage).
class FilePlayer
{
public:
    FilePlayer();
    ~FilePlayer();

    // --- thread da interface ---
    bool load (const juce::File& file, juce::String& error);
    void clear();
    void collectGarbage();
    const Clip* getClip() const noexcept { return current.load (std::memory_order_acquire); }
    void setRegion (double startFrac, double endFrac) noexcept;
    double getRegionStart() const noexcept { return regionStart.load(); }
    double getRegionEnd() const noexcept { return regionEnd.load(); }
    double getPlayheadFraction() const noexcept;

    // --- thread de áudio ---
    void process (juce::AudioBuffer<float>& buffer, bool shouldPlay, bool loop, float gain,
                  bool restart, double hostSampleRate) noexcept;

private:
    void retire (Clip* old);

    juce::AudioFormatManager formats;
    std::atomic<Clip*> current { nullptr };
    std::atomic<uint32_t> generation { 0 };
    std::atomic<double> regionStart { 0.0 }, regionEnd { 1.0 }, playPos { 0.0 };

    struct Retired { Clip* clip; juce::uint32 when; };
    std::mutex retiredMutex;                 // só usado pela thread da interface
    std::vector<Retired> retired;

    // estado da thread de áudio
    double pos = 0.0;
    float env = 0.0f;
    bool wasPlaying = false, ended = false;
    uint32_t lastGen = 0xffffffffu;
};
} // namespace tc
