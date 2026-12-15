#pragma once
#include "EffectBase.h"

namespace tc
{
// DEMON: distorção agressiva. Modos: 0 Overdrive (tanh), 1 Saturate (assimétrico),
// 2 Clip (hard clip), 3 Fold (wavefolder). High-pass de 60 Hz à entrada, tom (low-pass) à saída.
// Nota: sem oversampling na Fase 1.
class DemonEffect : public EffectBase
{
public:
    int mode = 0;
    float driveDb = 12.0f, toneHz = 8000.0f, levelDb = -6.0f;

    void prepare (double sr, int mb, int ch) override
    {
        EffectBase::prepare (sr, mb, ch);
        for (auto& f : hp) f.makeHighPass (sr, 60.0);
        for (auto& f : dc) f.makeHighPass (sr, 20.0);
        driveSm.reset (sr, 0.02);
        levelSm.reset (sr, 0.02);
        reset();
    }

    void reset() override
    {
        for (int c = 0; c < 2; ++c) { hp[c].reset(); tone[c].reset(); dc[c].reset(); }
        lastTone = 1e9f;
        needsInit = true;
    }

    void process (juce::AudioBuffer<float>& buffer) override
    {
        if (toneHz != lastTone) { for (auto& f : tone) f.makeLowPass (sampleRate, toneHz); lastTone = toneHz; }

        const float gT = dbToGain (driveDb), lT = dbToGain (levelDb);
        if (needsInit) { driveSm.setCurrentAndTargetValue (gT); levelSm.setCurrentAndTargetValue (lT); needsInit = false; }
        else { driveSm.setTargetValue (gT); levelSm.setTargetValue (lT); }

        const int nCh = std::min (buffer.getNumChannels(), 2), n = buffer.getNumSamples();
        float* d[2] = { nullptr, nullptr };
        for (int c = 0; c < nCh; ++c) d[c] = buffer.getWritePointer (c);

        for (int i = 0; i < n; ++i)
        {
            const float g = driveSm.getNextValue(), lv = levelSm.getNextValue();
            for (int c = 0; c < nCh; ++c)
            {
                float x = hp[c].process (d[c][i]) * g;
                float y = shape (x);
                y = tone[c].process (y);
                y = dc[c].process (y);
                d[c][i] = y * lv;
            }
        }
    }

private:
    float shape (float x) const noexcept
    {
        switch (mode)
        {
            case 0:  return std::tanh (x);
            case 1:  return x >= 0.0f ? std::tanh (x) : 0.8f * std::tanh (1.25f * x);
            case 2:  return std::max (-1.0f, std::min (1.0f, x));
            default: return std::sin (1.5707963f * x);
        }
    }

    Biquad hp[2], tone[2], dc[2];
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> driveSm, levelSm;
    float lastTone = 1e9f;
    bool needsInit = true;
};
} // namespace tc
