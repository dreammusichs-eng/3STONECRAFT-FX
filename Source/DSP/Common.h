#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace tc
{
constexpr double kPi = 3.14159265358979323846;

inline float dbToGain (float db) noexcept { return std::pow (10.0f, db * 0.05f); }

// Aproximação racional de tanh, barata e estável (usada em caminhos de feedback)
inline float fastTanh (float x) noexcept
{
    x = std::max (-3.0f, std::min (3.0f, x));
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// Biquad (forma transposta II) com coeficientes RBJ. Sem alocações.
struct Biquad
{
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    void reset() noexcept { z1 = z2 = 0.0f; }

    float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void makeLowPass (double sr, double f, double q = 0.7071) noexcept
    {
        double w0, c, s, alpha; prep (sr, f, q, w0, c, s, alpha);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + alpha, -2 * c, 1 - alpha);
    }

    void makeHighPass (double sr, double f, double q = 0.7071) noexcept
    {
        double w0, c, s, alpha; prep (sr, f, q, w0, c, s, alpha);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + alpha, -2 * c, 1 - alpha);
    }

    void makePeak (double sr, double f, double q, double gainDb) noexcept
    {
        double w0, c, s, alpha; prep (sr, f, q, w0, c, s, alpha);
        const double A = std::pow (10.0, gainDb / 40.0);
        set (1 + alpha * A, -2 * c, 1 - alpha * A, 1 + alpha / A, -2 * c, 1 - alpha / A);
    }

    void makeLowShelf (double sr, double f, double gainDb) noexcept
    {
        double w0, c, s, alpha; prep (sr, f, 0.7071, w0, c, s, alpha);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double beta = 2.0 * std::sqrt (A) * alpha;
        set (A * ((A + 1) - (A - 1) * c + beta),
             2 * A * ((A - 1) - (A + 1) * c),
             A * ((A + 1) - (A - 1) * c - beta),
             (A + 1) + (A - 1) * c + beta,
             -2 * ((A - 1) + (A + 1) * c),
             (A + 1) + (A - 1) * c - beta);
    }

    void makeHighShelf (double sr, double f, double gainDb) noexcept
    {
        double w0, c, s, alpha; prep (sr, f, 0.7071, w0, c, s, alpha);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double beta = 2.0 * std::sqrt (A) * alpha;
        set (A * ((A + 1) + (A - 1) * c + beta),
             -2 * A * ((A - 1) + (A + 1) * c),
             A * ((A + 1) + (A - 1) * c - beta),
             (A + 1) - (A - 1) * c + beta,
             2 * ((A - 1) - (A + 1) * c),
             (A + 1) - (A - 1) * c - beta);
    }

private:
    static void prep (double sr, double f, double q, double& w0, double& c, double& s, double& alpha) noexcept
    {
        f = std::max (10.0, std::min (f, sr * 0.45));
        w0 = 2.0 * kPi * f / sr;
        c = std::cos (w0);
        s = std::sin (w0);
        alpha = s / (2.0 * q);
    }

    void set (double nb0, double nb1, double nb2, double na0, double na1, double na2) noexcept
    {
        const double inv = 1.0 / na0;
        b0 = (float) (nb0 * inv); b1 = (float) (nb1 * inv); b2 = (float) (nb2 * inv);
        a1 = (float) (na1 * inv); a2 = (float) (na2 * inv);
    }
};

// Linha de atraso com interpolação linear. Memória alocada apenas em allocate().
// Ler ANTES de escrever: read(d) devolve a amostra escrita há d amostras (d >= 1).
struct DelayLine
{
    std::vector<float> buf;
    int size = 0, w = 0;

    void allocate (int maxDelaySamples) { size = maxDelaySamples + 4; buf.assign ((size_t) size, 0.0f); w = 0; }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }

    float read (double delay) const noexcept
    {
        delay = std::max (1.0, std::min (delay, (double) (size - 3)));
        double pos = (double) w - delay;
        if (pos < 0.0) pos += (double) size;
        const int i0 = (int) pos;
        const float fr = (float) (pos - (double) i0);
        const int i1 = (i0 + 1 >= size) ? 0 : i0 + 1;
        return buf[(size_t) i0] + fr * (buf[(size_t) i1] - buf[(size_t) i0]);
    }

    void push (float x) noexcept { buf[(size_t) w] = x; if (++w >= size) w = 0; }
};
} // namespace tc
