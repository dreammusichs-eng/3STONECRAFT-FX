#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <vector>

struct DrawStroke
{
    double startSeconds = 0.0; // posição na timeline do host
    double endSeconds = 0.0;
    double bpm = 120.0;
    int effectIndex = 0;       // CLEAN, STUTTER, TAPE, THROW, DOUBLER, DEMON, REVERSE
    juce::ValueTree parameters { "PARAMETERS" };
};

namespace tc
{
bool renderDrawTake (const juce::AudioBuffer<float>& source, double sampleRate, double sourceStartSeconds,
                     const std::vector<DrawStroke>& strokes, const juce::File& destination,
                     juce::String& error);
}
