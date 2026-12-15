#pragma once
#include "EffectBase.h"

namespace tc
{
// CLEAN: ganho, low-cut, EQ de 3 bandas (shelf 200 Hz / pico 1 kHz / shelf 6 kHz)
class CleanEffect : public EffectBase
{
public:
    float gainDb = 0.0f, lowCutHz = 20.0f, lowDb = 0.0f, midDb = 0.0f, highDb = 0.0f;

    void prepare (double sr, int mb, int ch) override
    {
        EffectBase::prepare (sr, mb, ch);
        gainSm.reset (sr, 0.02);
        for (auto& f : lowCut) f.makeHighPass (sr, 20.0);
        reset();
    }

    void reset() override
    {
        for (int c = 0; c < 2; ++c) { lowCut[c].reset(); low[c].reset(); mid[c].reset(); high[c].reset(); }
        lastCut = lastLow = lastMid = lastHigh = 1.0e9f;
        needsInit = true;
    }

    void process (juce::AudioBuffer<float>& buffer) override
    {
        if (lowCutHz != lastCut)  { for (auto& f : lowCut) f.makeHighPass (sampleRate, lowCutHz);            lastCut = lowCutHz; }
        if (lowDb != lastLow)     { for (auto& f : low)  f.makeLowShelf (sampleRate, 200.0, lowDb);          lastLow = lowDb; }
        if (midDb != lastMid)     { for (auto& f : mid)  f.makePeak (sampleRate, 1000.0, 0.8, midDb);        lastMid = midDb; }
        if (highDb != lastHigh)   { for (auto& f : high) f.makeHighShelf (sampleRate, 6000.0, highDb);       lastHigh = highDb; }

        const float g = dbToGain (gainDb);
        if (needsInit) { gainSm.setCurrentAndTargetValue (g); needsInit = false; }
        else gainSm.setTargetValue (g);

        const bool cutOn = lowCutHz > 21.0f;
        const int nCh = std::min (buffer.getNumChannels(), 2), n = buffer.getNumSamples();
        float* d[2] = { nullptr, nullptr };
        for (int c = 0; c < nCh; ++c) d[c] = buffer.getWritePointer (c);

        for (int i = 0; i < n; ++i)
        {
            const float gain = gainSm.getNextValue();
            for (int c = 0; c < nCh; ++c)
            {
                float x = d[c][i];
                if (cutOn) x = lowCut[c].process (x);
                x = low[c].process (x);
                x = mid[c].process (x);
                x = high[c].process (x);
                d[c][i] = x * gain;
            }
        }
    }

private:
    Biquad lowCut[2], low[2], mid[2], high[2];
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gainSm;
    float lastCut = 1e9f, lastLow = 1e9f, lastMid = 1e9f, lastHigh = 1e9f;
    bool needsInit = true;
};
} // namespace tc
