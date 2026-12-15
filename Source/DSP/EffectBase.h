#pragma once
#include "Common.h"

namespace tc
{
// Interface comum dos sete motores. Todos os buffers são alocados em prepare();
// process() não aloca memória, não faz locks e não faz I/O.
class EffectBase
{
public:
    virtual ~EffectBase() = default;

    virtual void prepare (double sr, int maxBlock, int /*maxChannels*/)
    {
        sampleRate = sr;
        maxBlockSize = maxBlock;
    }

    virtual void reset() = 0;
    virtual void process (juce::AudioBuffer<float>& buffer) = 0; // in-place; devolve o sinal "wet"
    virtual void onTransportStart (double /*ppq*/) {}

    void setTempo (double bpm) noexcept { tempo = (bpm >= 20.0 && bpm <= 400.0) ? bpm : 120.0; }

    // 1/1, 1/2, 1/4, 1/8, 1/16, 1/32, 1/8T, 1/16T (em tempos de semínima)
    static double divisionToBeats (int idx) noexcept
    {
        static constexpr double t[8] = { 4.0, 2.0, 1.0, 0.5, 0.25, 0.125, 1.0 / 3.0, 1.0 / 6.0 };
        return t[std::max (0, std::min (7, idx))];
    }

protected:
    double samplesPerBeat() const noexcept { return sampleRate * 60.0 / tempo; }

    double sampleRate = 44100.0, tempo = 120.0;
    int maxBlockSize = 512;
};
} // namespace tc
