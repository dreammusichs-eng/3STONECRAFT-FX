#pragma once
#include "EffectBase.h"

namespace tc
{
// TAPE: wow/flutter (atraso modulado), saturação assimétrica (tanh com bias),
// aquecimento (low shelf 150 Hz), roll-off de agudos, hiss opcional.
// Nota: sem oversampling na Fase 1 (pode haver aliasing com drive alto).
class TapeEffect : public EffectBase
{
public:
    float driveDb = 6.0f, warmthDb = 2.0f, toneHz = 12000.0f, wow = 0.2f, flutter = 0.2f, noise = 0.0f;

    void prepare (double sr, int mb, int ch) override
    {
        EffectBase::prepare (sr, mb, ch);
        for (auto& l : line) l.allocate ((int) (sr * 0.02) + 8);
        for (auto& f : dc) f.makeHighPass (sr, 20.0);
        driveSm.reset (sr, 0.02);
        reset();
    }

    void reset() override
    {
        for (auto& l : line) l.clear();
        for (int c = 0; c < 2; ++c) { tone[c].reset(); warm[c].reset(); dc[c].reset(); }
        lastTone = lastWarm = 1e9f;
        wowPh = flPh = 0.0;
        needsInit = true;
    }

    void process (juce::AudioBuffer<float>& buffer) override
    {
        if (toneHz != lastTone)   { for (auto& f : tone) f.makeLowPass (sampleRate, toneHz);               lastTone = toneHz; }
        if (warmthDb != lastWarm) { for (auto& f : warm) f.makeLowShelf (sampleRate, 150.0, warmthDb);     lastWarm = warmthDb; }

        const float gT = dbToGain (driveDb);
        if (needsInit) { driveSm.setCurrentAndTargetValue (gT); needsInit = false; }
        else driveSm.setTargetValue (gT);

        const int nCh = std::min (buffer.getNumChannels(), 2), n = buffer.getNumSamples();
        float* d[2] = { nullptr, nullptr };
        for (int c = 0; c < nCh; ++c) d[c] = buffer.getWritePointer (c);

        const double sr = sampleRate;
        const double base = 0.003 * sr;                        // 3 ms
        const double wowD = (double) wow * 0.002 * sr;         // até 2 ms @ 0.6 Hz (~13 cents)
        const double flD  = (double) flutter * 0.0002 * sr;    // até 0.2 ms @ 7.3 Hz
        const float noiseAmp = noise * noise * 0.02f;
        const double wowInc = 0.6 / sr, flInc = 7.3 / sr;
        const float biasT = std::tanh (kBias);

        for (int i = 0; i < n; ++i)
        {
            const float g = driveSm.getNextValue();
            const float comp = 1.0f / (1.0f + (g - 1.0f) * 0.25f);

            for (int c = 0; c < nCh; ++c)
            {
                const double sw = std::sin (2.0 * kPi * (wowPh + 0.13 * c));
                const double sf = std::sin (2.0 * kPi * (flPh + 0.29 * c));
                const double dly = base + wowD * sw + flD * sf;

                const float x = d[c][i];
                float y = line[c].read (dly);
                line[c].push (x);

                float s = (std::tanh (y * g + kBias) - biasT) * comp;
                s += noiseAmp * (rng.nextFloat() * 2.0f - 1.0f);
                s = warm[c].process (s);
                s = tone[c].process (s);
                s = dc[c].process (s);
                d[c][i] = s;
            }

            wowPh += wowInc; if (wowPh >= 1.0) wowPh -= 1.0;
            flPh  += flInc;  if (flPh  >= 1.0) flPh  -= 1.0;
        }
    }

private:
    static constexpr float kBias = 0.1f;
    DelayLine line[2];
    Biquad tone[2], warm[2], dc[2];
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> driveSm;
    juce::Random rng { 12345 };
    float lastTone = 1e9f, lastWarm = 1e9f;
    double wowPh = 0.0, flPh = 0.0;
    bool needsInit = true;
};
} // namespace tc
