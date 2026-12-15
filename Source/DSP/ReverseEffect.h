#pragma once
#include "EffectBase.h"

namespace tc
{
// REVERSE: grava continuamente e, a cada bloco (divisão musical), reproduz ao contrário
// o bloco anterior. O feedback realimenta a saída invertida na gravação (delay reverso).
// Duração máxima do bloco: 4 s. Devolve apenas o sinal invertido (Dry/Wet no processador).
class ReverseEffect : public EffectBase
{
public:
    int division = 2;
    float feedback = 0.0f;

    void prepare (double sr, int mb, int ch) override
    {
        EffectBase::prepare (sr, mb, ch);
        maxChunk = (int) (sr * 4.0);
        ringSize = maxChunk * 2 + 16;
        for (auto& r : ring) r.assign ((size_t) ringSize, 0.0f);
        reset();
    }

    void reset() override
    {
        for (auto& r : ring) std::fill (r.begin(), r.end(), 0.0f);
        w = 0; chunkPos = 0; chunkLen = 0; readStart = 0;
    }

    void onTransportStart (double) override { chunkPos = chunkLen; } // força novo bloco

    void process (juce::AudioBuffer<float>& buffer) override
    {
        const int nCh = std::min (buffer.getNumChannels(), 2), n = buffer.getNumSamples();
        const int L = std::max (64, std::min (maxChunk, (int) (samplesPerBeat() * divisionToBeats (division))));
        const int fade = std::max (1, std::min (L / 4, (int) (0.005 * sampleRate)));
        const float fb = std::max (0.0f, std::min (feedback, 0.9f));

        float* d[2] = { nullptr, nullptr };
        for (int c = 0; c < nCh; ++c) d[c] = buffer.getWritePointer (c);

        for (int i = 0; i < n; ++i)
        {
            if (chunkPos >= chunkLen)
            {
                chunkLen = L;
                chunkPos = 0;
                readStart = w - 1; if (readStart < 0) readStart += ringSize;
            }

            int idx = readStart - chunkPos; if (idx < 0) idx += ringSize;
            const float env = std::min (1.0f, (float) std::min (chunkPos, chunkLen - 1 - chunkPos) / (float) fade);

            for (int c = 0; c < nCh; ++c)
            {
                const float out = ring[c][(size_t) idx] * env;
                ring[c][(size_t) w] = d[c][i] + fb * out;
                d[c][i] = out;
            }

            if (++w >= ringSize) w = 0;
            ++chunkPos;
        }
    }

private:
    std::vector<float> ring[2];
    int ringSize = 0, maxChunk = 0, w = 0, chunkPos = 0, chunkLen = 0, readStart = 0;
};
} // namespace tc
