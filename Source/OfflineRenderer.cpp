#include "OfflineRenderer.h"
#include "DSP/Effects.h"
#include <algorithm>
#include <memory>

namespace
{
float value (const DrawStroke& s, const char* id, float fallback)
{
    return (float) s.parameters.getProperty (id, fallback);
}

std::unique_ptr<tc::EffectBase> makeEffect (int index, const DrawStroke& s)
{
    switch (index)
    {
        case 0: { auto e = std::make_unique<tc::CleanEffect>(); e->gainDb=value(s,"clean_gain",0); e->lowCutHz=value(s,"clean_lowcut",20); e->lowDb=value(s,"clean_low",0); e->midDb=value(s,"clean_mid",0); e->highDb=value(s,"clean_high",0); return e; }
        case 1: { auto e = std::make_unique<tc::StutterEffect>(); e->division=(int)value(s,"stutter_div",3); e->repeats=(int)value(s,"stutter_reps",2); e->gate=value(s,"stutter_gate",0.3f); return e; }
        case 2: { auto e = std::make_unique<tc::TapeEffect>(); e->driveDb=value(s,"tape_drive",6); e->warmthDb=value(s,"tape_warmth",2); e->toneHz=value(s,"tape_tone",12000); e->wow=value(s,"tape_wow",0.2f); e->flutter=value(s,"tape_flutter",0.2f); e->noise=value(s,"tape_noise",0); return e; }
        case 3: { auto e = std::make_unique<tc::ThrowEffect>(); e->sync=value(s,"throw_sync",1)>0.5f; e->timeMs=value(s,"throw_time",350); e->division=(int)value(s,"throw_div",3); e->feedback=value(s,"throw_fb",0.4f); e->toneHz=value(s,"throw_tone",6000); e->pingPong=value(s,"throw_pp",1)>0.5f; return e; }
        case 4: { auto e = std::make_unique<tc::DoublerEffect>(); e->width=value(s,"doubler_width",0.8f); e->delayMs=value(s,"doubler_delay",18); e->detuneCents=value(s,"doubler_detune",12); return e; }
        case 5: { auto e = std::make_unique<tc::DemonEffect>(); e->mode=(int)value(s,"demon_mode",0); e->driveDb=value(s,"demon_drive",12); e->toneHz=value(s,"demon_tone",8000); e->levelDb=value(s,"demon_level",-6); return e; }
        case 6: { auto e = std::make_unique<tc::ReverseEffect>(); e->division=(int)value(s,"reverse_div",2); e->feedback=value(s,"reverse_fb",0); return e; }
        default: return {};
    }
}

const char* prefixFor (int index)
{
    static const char* const p[] = { "clean", "stutter", "tape", "throw", "doubler", "demon", "reverse" };
    return index >= 0 && index < 7 ? p[index] : "clean";
}
}

namespace tc
{
bool renderDrawTake (const juce::AudioBuffer<float>& source, double sampleRate, double sourceStartSeconds,
                     const std::vector<DrawStroke>& strokes, const juce::File& destination,
                     juce::String& error)
{
    if (source.getNumSamples() <= 0 || source.getNumChannels() <= 0 || sampleRate <= 0.0)
    {
        error = "Não existe áudio capturado para renderizar.";
        return false;
    }

    constexpr int blockSize = 512;
    const int channels = std::min (2, source.getNumChannels());
    const int tailSamples = (int) std::ceil (sampleRate * 2.0);
    juce::AudioBuffer<float> output (channels, source.getNumSamples() + (strokes.empty() ? 0 : tailSamples));
    output.clear();
    for (int c = 0; c < channels; ++c)
        output.copyFrom (c, 0, source, c, 0, source.getNumSamples());

    juce::AudioBuffer<float> work (channels, blockSize);
    for (const auto& stroke : strokes)
    {
        const int64_t start = (int64_t) std::llround ((stroke.startSeconds - sourceStartSeconds) * sampleRate);
        const int64_t end = (int64_t) std::llround ((stroke.endSeconds - sourceStartSeconds) * sampleRate);
        if (end <= start || end <= 0 || start >= source.getNumSamples()) continue;

        const int64_t renderStart = std::max<int64_t> (0, start);
        const int64_t renderEnd = std::min<int64_t> ((int64_t) output.getNumSamples(), end + tailSamples);
        auto effect = makeEffect (stroke.effectIndex, stroke);
        if (effect == nullptr) continue;
        effect->prepare (sampleRate, blockSize, channels);
        effect->setTempo (stroke.bpm);
        effect->reset();
        effect->onTransportStart (0.0);
        const float mix = juce::jlimit (0.0f, 1.0f, value (stroke, (juce::String (prefixFor (stroke.effectIndex)) + "_mix").toRawUTF8(), 1.0f));

        for (int64_t pos = renderStart; pos < renderEnd; pos += blockSize)
        {
            const int n = (int) std::min<int64_t> (blockSize, renderEnd - pos);
            work.clear();
            for (int c = 0; c < channels; ++c)
                for (int i = 0; i < n; ++i)
                {
                    const int64_t absolute = pos + i;
                    if (absolute >= start && absolute < end && absolute < source.getNumSamples())
                        work.setSample (c, i, source.getSample (c, (int) absolute));
                }
            juce::AudioBuffer<float> view (work.getArrayOfWritePointers(), channels, n);
            effect->process (view);
            for (int c = 0; c < channels; ++c)
                for (int i = 0; i < n; ++i)
                {
                    const int64_t absolute = pos + i;
                    const float dry = absolute >= start && absolute < end && absolute < source.getNumSamples()
                                        ? source.getSample (c, (int) absolute) : 0.0f;
                    output.addSample (c, (int) absolute, (work.getSample (c, i) - dry) * mix);
                }
        }
    }

    for (int c = 0; c < channels; ++c)
        for (int i = 0; i < output.getNumSamples(); ++i)
            output.setSample (c, i, juce::jlimit (-1.0f, 1.0f, output.getSample (c, i)));

    if (destination.existsAsFile()) destination.deleteFile();
    juce::WavAudioFormat wav;
    auto stream = destination.createOutputStream();
    if (stream == nullptr)
    {
        error = "Não foi possível criar o ficheiro WAV de saída.";
        return false;
    }
    std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (stream.release(), sampleRate,
                                                   (unsigned int) channels, 24, {}, 0));
    if (writer == nullptr)
    {
        error = "Não foi possível inicializar o escritor WAV.";
        return false;
    }
    if (! writer->writeFromAudioSampleBuffer (output, 0, output.getNumSamples()))
    {
        error = "Falha ao gravar o WAV renderizado.";
        return false;
    }
    error.clear();
    return true;
}
} // namespace tc
