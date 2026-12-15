#include "FilePlayer.h"

namespace tc
{
FilePlayer::FilePlayer() { formats.registerBasicFormats(); }   // WAV, AIFF, FLAC, OGG

FilePlayer::~FilePlayer()
{
    delete current.exchange (nullptr);
    for (auto& r : retired) delete r.clip;
}

bool FilePlayer::load (const juce::File& file, juce::String& error)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr || reader->numChannels == 0 || reader->lengthInSamples <= 0)
    {
        error = "Formato não suportado ou ficheiro inválido (WAV, AIFF, FLAC, OGG).";
        return false;
    }
    if (reader->sampleRate <= 0.0 || (double) reader->lengthInSamples > reader->sampleRate * 900.0)
    {
        error = "Ficheiro demasiado longo (máximo 15 minutos).";
        return false;
    }

    const int n = (int) reader->lengthInSamples;
    const int nCh = (int) std::min<unsigned int> (2u, reader->numChannels);

    auto clip = std::make_unique<Clip>();
    clip->audio.setSize (nCh, n);
    if (! reader->read (&clip->audio, 0, n, 0, true, nCh > 1))
    {
        error = "Falha ao ler o ficheiro.";
        return false;
    }
    clip->sampleRate = reader->sampleRate;
    clip->name = file.getFileName();
    clip->path = file.getFullPathName();

    const int nBins = (n + Clip::kBin - 1) / Clip::kBin;
    clip->binMin.assign ((size_t) nBins, 0.0f);
    clip->binMax.assign ((size_t) nBins, 0.0f);
    for (int b = 0; b < nBins; ++b)
    {
        const int s0 = b * Clip::kBin, s1 = std::min (n, s0 + Clip::kBin);
        float lo = 0.0f, hi = 0.0f;
        for (int c = 0; c < nCh; ++c)
        {
            const float* d = clip->audio.getReadPointer (c);
            for (int i = s0; i < s1; ++i) { lo = std::min (lo, d[i]); hi = std::max (hi, d[i]); }
        }
        clip->binMin[(size_t) b] = lo;
        clip->binMax[(size_t) b] = hi;
    }

    regionStart.store (0.0);
    regionEnd.store (1.0);
    generation.fetch_add (1);
    retire (current.exchange (clip.release(), std::memory_order_acq_rel));
    return true;
}

void FilePlayer::clear()
{
    generation.fetch_add (1);
    retire (current.exchange (nullptr, std::memory_order_acq_rel));
}

void FilePlayer::retire (Clip* old)
{
    std::lock_guard<std::mutex> lock (retiredMutex);
    if (old != nullptr) retired.push_back ({ old, juce::Time::getMillisecondCounter() });
    collectGarbage();
}

void FilePlayer::collectGarbage()
{
    const auto now = juce::Time::getMillisecondCounter();
    for (size_t i = retired.size(); i-- > 0;)
        if (now - retired[i].when > 2000u) { delete retired[i].clip; retired.erase (retired.begin() + (long) i); }
}

void FilePlayer::setRegion (double s, double e) noexcept
{
    s = juce::jlimit (0.0, 1.0, s);
    e = juce::jlimit (0.0, 1.0, e);
    if (e < s) std::swap (s, e);
    if (e - s < 1.0e-5) e = std::min (1.0, s + 1.0e-5);
    regionStart.store (s);
    regionEnd.store (e);
}

double FilePlayer::getPlayheadFraction() const noexcept
{
    auto* c = getClip();
    return (c != nullptr && c->numSamples() > 0) ? playPos.load() / (double) c->numSamples() : 0.0;
}

void FilePlayer::process (juce::AudioBuffer<float>& buffer, bool shouldPlay, bool loop, float gain,
                          bool restart, double hostSR) noexcept
{
    const Clip* clip = current.load (std::memory_order_acquire);
    if (clip == nullptr || hostSR <= 0.0) { wasPlaying = shouldPlay; env = 0.0f; return; }
    if (! shouldPlay && env <= 0.0f) { wasPlaying = false; return; }

    const int nS = clip->numSamples(), clipCh = clip->audio.getNumChannels();
    const double rs = regionStart.load() * nS;
    const double re = std::max (rs + 2.0, regionEnd.load() * nS);
    const uint32_t gen = generation.load();

    if (gen != lastGen || restart || (shouldPlay && ! wasPlaying)) { pos = rs; ended = false; lastGen = gen; }
    wasPlaying = shouldPlay;
    if (pos < rs || pos >= re) pos = rs;

    const double step = clip->sampleRate / hostSR;
    const float envStep = 1.0f / std::max (1.0f, 0.005f * (float) hostSR);   // fade de 5 ms
    const int n = buffer.getNumSamples(), nCh = buffer.getNumChannels();

    for (int i = 0; i < n; ++i)
    {
        if (pos >= re - 1.0)
        {
            if (loop) pos = rs; else ended = true;
        }

        const float target = (shouldPlay && ! ended) ? 1.0f : 0.0f;
        env += juce::jlimit (-envStep, envStep, target - env);
        if (env <= 0.0f && target == 0.0f) continue;

        const int i0 = (int) pos, i1 = std::min (i0 + 1, nS - 1);
        const float fr = (float) (pos - (double) i0);
        for (int c = 0; c < nCh; ++c)
        {
            const float* a = clip->audio.getReadPointer (std::min (c, clipCh - 1));
            buffer.getWritePointer (c)[i] += (a[i0] + fr * (a[i1] - a[i0])) * gain * env;
        }
        if (! ended) pos += step;
    }
    playPos.store (pos);
}
} // namespace tc
