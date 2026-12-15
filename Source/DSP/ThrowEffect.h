#pragma once
#include "EffectBase.h"

namespace tc
{
// THROW: delay com feedback, filtro de tom no feedback, ping-pong e sincronização ao BPM.
// Devolve apenas o sinal atrasado (o Dry/Wet é aplicado pelo processador).
class ThrowEffect : public EffectBase
{
public:
    bool sync = true, pingPong = true;
    int division = 3;
    float timeMs = 350.0f, feedback = 0.4f, toneHz = 6000.0f;

    void prepare (double sr, int mb, int ch) override
    {
        EffectBase::prepare (sr, mb, ch);
        for (auto& l : line) l.allocate ((int) (sr * 6.1) + 8);
        delaySm.reset (sr, 0.05);
        fbSm.reset (sr, 0.02);
        reset();
    }

    void reset() override
    {
        for (auto& l : line) l.clear();
        for (auto& f : tone) f.reset();
        lastTone = 1e9f;
        needsInit = true;
    }

    void process (juce::AudioBuffer<float>& buffer) override
    {
        if (toneHz != lastTone) { for (auto& f : tone) f.makeLowPass (sampleRate, toneHz); lastTone = toneHz; }

        const double ds = sync ? samplesPerBeat() * divisionToBeats (division) : (double) timeMs * 0.001 * sampleRate;
        const float dT = (float) std::max (2.0, std::min (ds, (double) (line[0].size - 8)));
        const float fT = std::max (0.0f, std::min (feedback, 0.95f));
        if (needsInit) { delaySm.setCurrentAndTargetValue (dT); fbSm.setCurrentAndTargetValue (fT); needsInit = false; }
        else { delaySm.setTargetValue (dT); fbSm.setTargetValue (fT); }

        const int nCh = std::min (buffer.getNumChannels(), 2), n = buffer.getNumSamples();
        float* d[2] = { nullptr, nullptr };
        for (int c = 0; c < nCh; ++c) d[c] = buffer.getWritePointer (c);

        for (int i = 0; i < n; ++i)
        {
            const float dly = delaySm.getNextValue();
            const float fb = fbSm.getNextValue();

            if (pingPong && nCh == 2)
            {
                const float oL = line[0].read (dly), oR = line[1].read (dly);
                const float in = 0.5f * (d[0][i] + d[1][i]);
                line[0].push (in + fastTanh (tone[0].process (oR) * fb));
                line[1].push (fastTanh (tone[1].process (oL) * fb));
                d[0][i] = oL; d[1][i] = oR;
            }
            else
            {
                for (int c = 0; c < nCh; ++c)
                {
                    const float o = line[c].read (dly);
                    line[c].push (d[c][i] + fastTanh (tone[c].process (o) * fb));
                    d[c][i] = o;
                }
            }
        }
    }

private:
    DelayLine line[2];
    Biquad tone[2];
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> delaySm, fbSm;
    float lastTone = 1e9f;
    bool needsInit = true;
};
} // namespace tc
