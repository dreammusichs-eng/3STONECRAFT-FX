#include "EffectEngine.h"
#include <cmath>

void TonecraftEffectEngine::prepare (double sampleRate, int maxBlock, int channels)
{
    sr = sampleRate;
    delay.setSize (channels, (int) (sampleRate * 1.5) + maxBlock);
    delay.clear();
    loopCapture.setSize (channels, (int) (sampleRate * 0.5));
    loopCapture.clear();
    writePosition = captureWrite = 0;
    captured = false;
}

void TonecraftEffectEngine::process (juce::AudioBuffer<float>& b, int mode, float mix,
                                     float feedback, float rate, float drive)
{
    const int channels = b.getNumChannels(), n = b.getNumSamples();
    if (mode == 0 || mix <= 0.0001f) return;
    for (int i = 0; i < n; ++i)
    {
        const float wetGain = mix;
        for (int ch = 0; ch < channels; ++ch)
        {
            const float dry = b.getSample(ch, i);
            float wet = dry;
            if (mode == 1) // Stutter: short captured loop, synced by rate division
            {
                const int loopLen = juce::jlimit(64, loopCapture.getNumSamples(),
                    (int) (sr * 0.5 / juce::jmax(1.0f, rate)));
                if (!captured || captureWrite >= loopLen)
                {
                    for (int c = 0; c < channels; ++c)
                        loopCapture.setSample(c, captureWrite % loopCapture.getNumSamples(), b.getSample(c, i));
                    captureWrite = (captureWrite + 1) % loopLen;
                    if (captureWrite == 0) captured = true;
                }
                else
                    wet = loopCapture.getSample(ch, captureWrite % loopCapture.getNumSamples());
            }
            else if (mode == 2) // Tape: soft saturation + slowed amplitude envelope
            {
                const float sat = std::tanh (dry * (1.0f + drive * 18.0f));
                wet = sat * (0.85f + 0.15f * std::sin (stutterPhase));
            }
            else if (mode == 3) // Throw: feedback delay
            {
                const int d = juce::jlimit(1, delay.getNumSamples() - 1, (int) (sr * 0.25));
                const int rp = (writePosition - d + delay.getNumSamples()) % delay.getNumSamples();
                wet = delay.getSample(ch, rp);
                delay.setSample(ch, writePosition, dry + wet * feedback);
            }
            else if (mode == 4) // Doubler: short modulated delay
            {
                const int d = juce::jlimit(1, delay.getNumSamples() - 1,
                    (int) (sr * (0.012 + 0.008 * std::sin (stutterPhase))));
                const int rp = (writePosition - d + delay.getNumSamples()) % delay.getNumSamples();
                wet = delay.getSample(ch, rp);
                delay.setSample(ch, writePosition, dry);
            }
            else if (mode == 5) // Demon: pitch-like nonlinear coloration
            {
                wet = std::tanh (dry * (2.0f + drive * 28.0f));
            }
            b.setSample (ch, i, dry * (1.0f - wetGain) + wet * wetGain);
        }
        if (mode == 3 || mode == 4)
            writePosition = (writePosition + 1) % delay.getNumSamples();
        stutterPhase += (float) (juce::MathConstants<double>::twoPi * 5.0 / sr);
        if (stutterPhase > juce::MathConstants<float>::twoPi) stutterPhase -= juce::MathConstants<float>::twoPi;
    }
}
