#pragma once
#include <JuceHeader.h>

class TonecraftEffectEngine
{
public:
    void prepare (double sampleRate, int maxBlock, int channels);
    void process (juce::AudioBuffer<float>& buffer, int mode, float mix,
                  float feedback, float rate, float drive);
private:
    juce::AudioBuffer<float> delay;
    int writePosition = 0;
    double sr = 44100.0;
    float stutterPhase = 0.0f;
    juce::AudioBuffer<float> loopCapture;
    int captureWrite = 0;
    bool captured = false;
};
