#pragma once
#include "EffectBase.h"

namespace tc
{
// STUTTER: a cada passo (divisão musical) o passo é dividido em N repetições.
// A 1.ª repetição é áudio ao vivo; as seguintes repetem a fatia capturada (retrigger).
// "gate" fecha a parte final de cada fatia (gating rítmico). repeats=1 => só gating.
class StutterEffect : public EffectBase
{
public:
    int division = 3, repeats = 2;
    float gate = 0.3f;

    void prepare (double sr, int mb, int ch) override
    {
        EffectBase::prepare (sr, mb, ch);
        ringSize = (int) (sr * 6.5) + 8;
        for (auto& r : ring) r.assign ((size_t) ringSize, 0.0f);
        reset();
    }

    void reset() override
    {
        for (auto& r : ring) std::fill (r.begin(), r.end(), 0.0f);
        w = 0; phase = 0.0; lastSub = -1; repeating = false; subPos = 0; frozenStart = 0; gateEnv = 1.0f;
    }

    void onTransportStart (double ppq) override
    {
        phase = ppq / divisionToBeats (division);
        phase -= std::floor (phase);
        lastSub = -1;
    }

    void process (juce::AudioBuffer<float>& buffer) override
    {
        const int nCh = std::min (buffer.getNumChannels(), 2), n = buffer.getNumSamples();
        const int reps = std::max (1, std::min (8, repeats));
        const double stepSamples = std::max (64.0, std::min (6.0 * sampleRate, samplesPerBeat() * divisionToBeats (division)));
        const double phaseInc = 1.0 / stepSamples;
        const int L = std::max (32, (int) (stepSamples / reps));
        const int fade = std::max (1, std::min ((int) (0.002 * sampleRate), L / 4));
        const float gateCoef = 1.0f - std::exp (-1.0f / (0.001f * (float) sampleRate));
        const float g = std::max (0.0f, std::min (1.0f, gate));

        float* d[2] = { nullptr, nullptr };
        for (int c = 0; c < nCh; ++c) d[c] = buffer.getWritePointer (c);

        for (int i = 0; i < n; ++i)
        {
            const int sub = std::min (reps - 1, (int) (phase * reps));
            if (sub != lastSub)
            {
                if (sub == 0) repeating = false;
                else { if (! repeating) frozenStart = wrapIdx (w - L); repeating = true; }
                subPos = 0;
                lastSub = sub;
            }

            const int pos = std::min (subPos, L - 1);
            const float posFrac = (float) pos / (float) L;
            const float gateTarget = posFrac > 1.0f - g * 0.9f ? 0.0f : 1.0f;
            gateEnv += gateCoef * (gateTarget - gateEnv);

            float env = gateEnv;
            if (repeating) env *= std::min (1.0f, (float) std::min (pos, L - 1 - pos) / (float) fade);

            for (int c = 0; c < nCh; ++c)
            {
                const float in = d[c][i];
                const float out = repeating ? ring[c][(size_t) wrapIdx (frozenStart + pos)] : in;
                ring[c][(size_t) w] = in;
                d[c][i] = out * env;
            }

            if (++w >= ringSize) w = 0;
            phase += phaseInc;
            if (phase >= 1.0) { phase -= 1.0; lastSub = -1; }
            ++subPos;
        }
    }

private:
    int wrapIdx (int i) const noexcept { while (i < 0) i += ringSize; while (i >= ringSize) i -= ringSize; return i; }

    std::vector<float> ring[2];
    int ringSize = 0, w = 0, lastSub = -1, subPos = 0, frozenStart = 0;
    double phase = 0.0;
    bool repeating = false;
    float gateEnv = 1.0f;
};
} // namespace tc
