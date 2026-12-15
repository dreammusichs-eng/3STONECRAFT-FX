#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>

namespace tc
{
// Regista os picos (min/max) do áudio que passa pelo plugin, indexados pelo tempo da
// linha do tempo do host (playlist/arranjo). 50 bins por segundo, até 30 minutos.
// Escrita na thread de áudio (sem alocações), leitura na interface (átomos).
class TimelineCapture
{
public:
    static constexpr int kBinsPerSec = 50;
    static constexpr int kMaxSeconds = 1800;
    static constexpr int kNumBins = kBinsPerSec * kMaxSeconds;

    TimelineCapture() : mn (new std::atomic<float>[kNumBins]), mx (new std::atomic<float>[kNumBins]) { clear(); }

    void clear() noexcept
    {
        for (int i = 0; i < kNumBins; ++i) { mn[i].store (1.0f, std::memory_order_relaxed); mx[i].store (-1.0f, std::memory_order_relaxed); }
        highest.store (-1, std::memory_order_relaxed);
    }

    // thread de áudio
    void write (const float* const* ch, int nCh, int n, double startSec, double sr) noexcept
    {
        if (sr <= 0.0 || n <= 0 || nCh <= 0) return;
        const double dt = 1.0 / sr;
        int curBin = -1;
        float lo = 1.0f, hi = -1.0f;

        auto flush = [&]
        {
            if (curBin < 0) return;
            if (curBin == lastBinAudio)
            {
                mn[curBin].store (std::min (mn[curBin].load (std::memory_order_relaxed), lo), std::memory_order_relaxed);
                mx[curBin].store (std::max (mx[curBin].load (std::memory_order_relaxed), hi), std::memory_order_relaxed);
            }
            else
            {
                mn[curBin].store (lo, std::memory_order_relaxed);
                mx[curBin].store (hi, std::memory_order_relaxed);
            }
            lastBinAudio = curBin;
            if (curBin > highest.load (std::memory_order_relaxed)) highest.store (curBin, std::memory_order_relaxed);
            curBin = -1; lo = 1.0f; hi = -1.0f;
        };

        for (int i = 0; i < n; ++i)
        {
            const double t = startSec + (double) i * dt;
            const int b = t < 0.0 ? -1 : (int) (t * kBinsPerSec);
            if (b < 0 || b >= kNumBins) { flush(); continue; }
            if (b != curBin) { flush(); curBin = b; }
            for (int c = 0; c < nCh; ++c) { const float v = ch[c][i]; lo = std::min (lo, v); hi = std::max (hi, v); }
        }
        flush();
    }

    // interface
    bool get (int bin, float& lo, float& hi) const noexcept
    {
        lo = mn[bin].load (std::memory_order_relaxed);
        hi = mx[bin].load (std::memory_order_relaxed);
        return hi >= lo;
    }

    double extentSeconds() const noexcept
    {
        const int h = highest.load (std::memory_order_relaxed);
        return h < 0 ? 0.0 : (double) (h + 1) / kBinsPerSec;
    }

private:
    std::unique_ptr<std::atomic<float>[]> mn, mx;
    std::atomic<int> highest { -1 };
    int lastBinAudio = -1;   // só thread de áudio
};
} // namespace tc
