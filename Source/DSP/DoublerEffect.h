#pragma once
#include "EffectBase.h"

namespace tc
{
// DOUBLER: duas vozes com micro-delay e variação de afinação (LFO lento no atraso),
// uma para cada lado do campo estéreo. Em mono resulta num engrossamento (sem alargamento).
class DoublerEffect : public EffectBase
{
public:
    float width = 0.8f, delayMs = 18.0f, detuneCents = 12.0f;

    void prepare (double sr, int mb, int ch) override
    {
        EffectBase::prepare (sr, mb, ch);
        for (auto& l : line) l.allocate ((int) (sr * 0.12) + 8);
        reset();
    }

    void reset() override { for (auto& l : line) l.clear(); phA = 0.0; phB = 0.37; }

    void process (juce::AudioBuffer<float>& buffer) override
    {
        const int nCh = std::min (buffer.getNumChannels(), 2), n = buffer.getNumSamples();
        float* d[2] = { nullptr, nullptr };
        for (int c = 0; c < nCh; ++c) d[c] = buffer.getWritePointer (c);

        const double sr = sampleRate;
        const double rateA = 0.55, rateB = 0.83;
        const double ratio = std::pow (2.0, (double) detuneCents / 1200.0) - 1.0;   // desvio máximo de afinação
        const double depthA = ratio / (2.0 * kPi * rateA) * sr;                       // em amostras
        const double depthB = ratio / (2.0 * kPi * rateB) * sr;
        const double baseA = (double) delayMs * 0.001 * sr + depthA;
        const double baseB = (double) delayMs * 0.001 * sr * 1.27 + depthB;
        const float w = std::max (0.0f, std::min (1.0f, width));
        const float norm = 1.0f / (1.0f + 0.5f * w);

        for (int i = 0; i < n; ++i)
        {
            const float m = nCh == 2 ? 0.5f * (d[0][i] + d[1][i]) : d[0][i];
            const float a = line[0].read (baseA + depthA * std::sin (2.0 * kPi * phA));
            const float b = line[1].read (baseB + depthB * std::sin (2.0 * kPi * phB));
            line[0].push (m);
            line[1].push (m);

            if (nCh == 2)
            {
                d[0][i] = (d[0][i] + 0.7f * w * a) * norm;
                d[1][i] = (d[1][i] + 0.7f * w * b) * norm;
            }
            else
                d[0][i] = (d[0][i] + 0.35f * w * (a + b)) * norm;

            phA += rateA / sr; if (phA >= 1.0) phA -= 1.0;
            phB += rateB / sr; if (phB >= 1.0) phB -= 1.0;
        }
    }

private:
    DelayLine line[2];
    double phA = 0.0, phB = 0.37;
};
} // namespace tc
