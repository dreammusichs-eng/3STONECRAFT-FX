#include "WaveformView.h"

namespace
{
    juce::String mmss (double s)
    {
        const int t = (int) std::floor (s);
        return juce::String (t / 60) + ":" + juce::String (t % 60).paddedLeft ('0', 2);
    }
}

double WaveformView::total() const
{
    if (source == Source::file)
        return proc.filePlayer.getClip() != nullptr ? proc.filePlayer.getClip()->durationSeconds() : 0.0;
    return std::max (30.0, std::ceil (proc.capture.extentSeconds() / 30.0) * 30.0);   // cresce em passos de 30 s
}

bool WaveformView::getRegion (double& a, double& b) const
{
    if (source == Source::file) { a = proc.filePlayer.getRegionStart(); b = proc.filePlayer.getRegionEnd(); return proc.filePlayer.getClip() != nullptr; }
    const double T = total(), s = proc.getTimelineRegionStart(), e = proc.getTimelineRegionEnd();
    a = s / T; b = e / T;
    return e > s + 0.01;
}

void WaveformView::setRegion (double a, double b, bool persistState)
{
    if (source == Source::file) proc.setRegion (a, b, persistState);
    else { const double T = total(); proc.setTimelineRegion (a * T, b * T, persistState); }
}

void WaveformView::resetRegion()
{
    if (source == Source::file) proc.setRegion (0.0, 1.0); else proc.clearTimelineRegion();
    resetView();
}

double WaveformView::playheadFraction() const
{
    if (source == Source::file) return proc.filePlayer.getPlayheadFraction();
    return proc.hostTimeValid.load() ? proc.hostTimeSec.load() / total() : -1.0;
}

void WaveformView::drawRuler (juce::Graphics& g, double T)
{
    static const double steps[] = { 1, 2, 5, 10, 15, 30, 60, 120, 300, 600 };
    const double secPerPx = viewLen * T / std::max (1, getWidth());
    double step = steps[9];
    for (double s : steps) if (s / secPerPx >= 70.0) { step = s; break; }

    g.setColour (juce::Colour (0xff8a8f9c));
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    const double t0 = viewStart * T, t1 = (viewStart + viewLen) * T;
    for (double t = std::ceil (t0 / step) * step; t <= t1; t += step)
    {
        const int x = (int) fracToX (t / T);
        g.drawVerticalLine (x, 0.0f, 8.0f);
        g.drawText (mmss (t), x + 3, 0, 50, 12, juce::Justification::centredLeft);
    }
}

void WaveformView::paint (juce::Graphics& g)
{
    const int w = getWidth(), h = getHeight();
    g.setColour (juce::Colour (0xff14161c));
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);

    const double T = total();
    const auto* clip = proc.filePlayer.getClip();
    const bool isFile = source == Source::file;

    auto hint = [&] (const juce::String& s)
    {
        g.setColour (juce::Colour (0xff8a8f9c));
        g.setFont (juce::Font (juce::FontOptions (13.0f)));
        g.drawFittedText (s, getLocalBounds().reduced (24, 8), juce::Justification::centred, 3);
    };

    if (isFile && (clip == nullptr || clip->numSamples() == 0))
    {
        hint ("Sem ficheiro - carrega um áudio (WAV, AIFF, FLAC ou OGG).");
        return;
    }

    const float top = isFile ? 4.0f : 16.0f;
    const float mid = top + (h - top - 18.0f) * 0.5f, amp = (h - top - 18.0f) * 0.46f;

    g.setColour (juce::Colour (0xff2b2e3a));
    g.drawHorizontalLine ((int) mid, 0.0f, (float) w);
    if (! isFile) drawRuler (g, T);

    bool anyData = isFile;
    g.setColour (isFile ? juce::Colour (0xff4fc3f7) : juce::Colour (0xff81c784));

    for (int x = 0; x < w; ++x)
    {
        const double f0 = xToFrac ((float) x), f1 = xToFrac ((float) x + 1.0f);
        if (f1 <= 0.0 || f0 >= 1.0) continue;
        float lo = 0.0f, hi = 0.0f;

        if (isFile)
        {
            const int n = clip->numSamples();
            const int s0 = juce::jlimit (0, n - 1, (int) (f0 * n));
            const int s1 = juce::jlimit (s0 + 1, n, std::max (s0 + 1, (int) (f1 * n)));
            if (s1 - s0 >= 2 * tc::Clip::kBin)
            {
                const int b0 = s0 / tc::Clip::kBin, b1 = std::min ((int) clip->binMin.size() - 1, s1 / tc::Clip::kBin);
                for (int b = b0; b <= b1; ++b) { lo = std::min (lo, clip->binMin[(size_t) b]); hi = std::max (hi, clip->binMax[(size_t) b]); }
            }
            else
                for (int c = 0; c < clip->audio.getNumChannels(); ++c)
                {
                    const float* d = clip->audio.getReadPointer (c);
                    for (int i = s0; i < s1; ++i) { lo = std::min (lo, d[i]); hi = std::max (hi, d[i]); }
                }
        }
        else
        {
            const int b0 = juce::jlimit (0, tc::TimelineCapture::kNumBins - 1, (int) (f0 * T * tc::TimelineCapture::kBinsPerSec));
            const int b1 = juce::jlimit (b0, tc::TimelineCapture::kNumBins - 1, (int) (f1 * T * tc::TimelineCapture::kBinsPerSec));
            bool found = false;
            for (int b = b0; b <= b1; ++b)
            {
                float l, hh;
                if (proc.capture.get (b, l, hh)) { lo = std::min (lo, l); hi = std::max (hi, hh); found = true; }
            }
            if (! found) continue;
            anyData = true;
        }
        g.drawVerticalLine (x, mid - juce::jlimit (0.0f, 1.0f, hi) * amp, mid - juce::jlimit (-1.0f, 0.0f, lo) * amp + 1.0f);
    }

    if (! anyData)
        hint ("Playlist: dá Play no FL Studio e o áudio que passa por este canal aparece aqui, na linha do tempo do arranjo. "
              "Arrasta para escolher a região e liga \"Efeitos só na região\".");

    if (! isFile && proc.getTakeSamples() > 0)
    {
        static const juce::Colour colours[] = { juce::Colour (0xff4fc3f7), juce::Colour (0xffffb74d),
            juce::Colour (0xffa1887f), juce::Colour (0xff81c784), juce::Colour (0xffba68c8),
            juce::Colour (0xffef5350), juce::Colour (0xff4db6ac) };
        static const char* names[] = { "CLEAN", "STUTTER", "TAPE", "THROW", "DOUBLER", "DEMON", "REVERSE" };
        for (const auto& stroke : proc.getDrawStrokes())
        {
            const float x0 = fracToX (stroke.startSeconds / T), x1 = fracToX (stroke.endSeconds / T);
            const auto bounds = juce::Rectangle<float> (x0, 0.0f, std::max (2.0f, x1 - x0), (float) h);
            const auto colour = colours[juce::jlimit (0, 6, stroke.effectIndex)];
            g.setColour (colour.withAlpha (0.23f));
            g.fillRect (bounds);
            g.setColour (colour);
            g.drawRect (bounds, 1.5f);
            g.setFont (juce::Font (juce::FontOptions (10.0f).withStyle ("Bold")));
            g.drawText (names[juce::jlimit (0, 6, stroke.effectIndex)],
                        (int) x0 + 3, 14, std::max (45, (int) (x1 - x0) - 6), 14,
                        juce::Justification::centredLeft, false);
        }
    }

    double ra, rb;
    if ((isFile || proc.getTakeSamples() <= 0) && getRegion (ra, rb))
    {
        const float rx0 = fracToX (ra), rx1 = fracToX (rb);
        g.setColour (juce::Colour (0xffffb74d).withAlpha (0.18f));
        g.fillRect (juce::Rectangle<float> (rx0, 0.0f, rx1 - rx0, (float) h));
        g.setColour (juce::Colour (0xffffb74d));
        g.drawVerticalLine ((int) rx0, 0.0f, (float) h);
        g.drawVerticalLine ((int) rx1, 0.0f, (float) h);
    }

    const double ph = playheadFraction();
    if (ph >= 0.0)
    {
        const float px = fracToX (ph);
        if (px >= 0.0f && px <= (float) w) { g.setColour (juce::Colours::white); g.drawVerticalLine ((int) px, 0.0f, (float) h); }
    }

    g.setColour (juce::Colour (0xff8a8f9c));
    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.drawText ((isFile ? clip->name + "  |  " : juce::String ("Playlist  |  ")) + mmss (T) + "  |  zoom x" + juce::String (1.0 / viewLen, 1)
                    + "  |  arrastar = região, roda = zoom, Shift+roda = scroll, duplo clique = repor",
                8, h - 18, w - 16, 16, juce::Justification::centredLeft);
}

void WaveformView::mouseDown (const juce::MouseEvent& e)
{
    dragAnchor = dragCurrent = juce::jlimit (0.0, 1.0, xToFrac ((float) e.x));
    hasDragged = false;
}

void WaveformView::mouseDrag (const juce::MouseEvent& e)
{
    if (total() <= 0.0) return;
    dragCurrent = juce::jlimit (0.0, 1.0, xToFrac ((float) e.x));
    hasDragged = true;
    if (source == Source::playlist && proc.getTakeSamples() > 0)
    {
        if (proc.isCapturing()) return;
    }
    else
        setRegion (std::min (dragAnchor, dragCurrent), std::max (dragAnchor, dragCurrent), false);
    repaint();
}

void WaveformView::mouseUp (const juce::MouseEvent&)
{
    if (hasDragged)
    {
        if (source == Source::playlist && proc.getTakeSamples() > 0)
        {
            if (! proc.isCapturing())
            {
                const double T = total();
                proc.addDrawStroke (std::min (dragAnchor, dragCurrent) * T,
                                    std::max (dragAnchor, dragCurrent) * T, drawEffectIndex);
            }
        }
        else
            setRegion (std::min (dragAnchor, dragCurrent), std::max (dragAnchor, dragCurrent), true);
    }
    hasDragged = false;
}

void WaveformView::mouseDoubleClick (const juce::MouseEvent&) { resetRegion(); }

void WaveformView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    const double T = total();
    if (T <= 0.0) return;

    if (e.mods.isShiftDown() || wheel.deltaX != 0.0f)
    {
        const float d = wheel.deltaX != 0.0f ? wheel.deltaX : wheel.deltaY;
        viewStart = juce::jlimit (0.0, 1.0 - viewLen, viewStart - (double) d * viewLen * 0.5);
    }
    else
    {
        const double anchor = xToFrac ((float) e.x);
        const auto* clip = proc.filePlayer.getClip();
        const double minLen = source == Source::file ? std::min (1.0, 64.0 / std::max (1, clip != nullptr ? clip->numSamples() : 1))
                                                     : std::min (1.0, 2.0 / T);
        viewLen = juce::jlimit (minLen, 1.0, viewLen * std::exp (-(double) wheel.deltaY * 1.5));
        viewStart = juce::jlimit (0.0, 1.0 - viewLen, anchor - (double) e.x / std::max (1, getWidth()) * viewLen);
    }
    repaint();
}
