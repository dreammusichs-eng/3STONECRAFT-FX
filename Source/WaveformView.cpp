#include "WaveformView.h"

void WaveformView::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff14161c));
    g.fillRoundedRectangle (bounds, 8.0f);

    const auto* clip = proc.filePlayer.getClip();
    if (clip == nullptr || clip->numSamples() == 0)
    {
        g.setColour (juce::Colour (0xff8a8f9c));
        g.setFont (juce::Font (juce::FontOptions (14.0f)));
        g.drawText ("Sem áudio - carrega um ficheiro (WAV, AIFF, FLAC ou OGG)", getLocalBounds(), juce::Justification::centred);
        return;
    }

    const int w = getWidth(), h = getHeight(), n = clip->numSamples();
    const float mid = h * 0.5f, amp = h * 0.46f;

    g.setColour (juce::Colour (0xff2b2e3a));
    g.drawHorizontalLine ((int) mid, 0.0f, (float) w);

    g.setColour (juce::Colour (0xff4fc3f7));
    for (int x = 0; x < w; ++x)
    {
        const double f0 = xToFrac ((float) x), f1 = xToFrac ((float) x + 1.0f);
        if (f1 <= 0.0 || f0 >= 1.0) continue;
        const int s0 = juce::jlimit (0, n - 1, (int) (f0 * n));
        const int s1 = juce::jlimit (s0 + 1, n, std::max (s0 + 1, (int) (f1 * n)));

        float lo = 0.0f, hi = 0.0f;
        if (s1 - s0 >= 2 * tc::Clip::kBin)
        {
            const int b0 = s0 / tc::Clip::kBin, b1 = std::min ((int) clip->binMin.size() - 1, s1 / tc::Clip::kBin);
            for (int b = b0; b <= b1; ++b) { lo = std::min (lo, clip->binMin[(size_t) b]); hi = std::max (hi, clip->binMax[(size_t) b]); }
        }
        else
        {
            for (int c = 0; c < clip->audio.getNumChannels(); ++c)
            {
                const float* d = clip->audio.getReadPointer (c);
                for (int i = s0; i < s1; ++i) { lo = std::min (lo, d[i]); hi = std::max (hi, d[i]); }
            }
        }
        g.drawVerticalLine (x, mid - juce::jlimit (0.0f, 1.0f, hi) * amp, mid - juce::jlimit (-1.0f, 0.0f, lo) * amp + 1.0f);
    }

    // região seleccionada
    const float rx0 = fracToX (proc.filePlayer.getRegionStart()), rx1 = fracToX (proc.filePlayer.getRegionEnd());
    g.setColour (juce::Colour (0xffffb74d).withAlpha (0.18f));
    g.fillRect (juce::Rectangle<float> (rx0, 0.0f, rx1 - rx0, (float) h));
    g.setColour (juce::Colour (0xffffb74d));
    g.drawVerticalLine ((int) rx0, 0.0f, (float) h);
    g.drawVerticalLine ((int) rx1, 0.0f, (float) h);

    // cursor de reprodução
    const float px = fracToX (proc.filePlayer.getPlayheadFraction());
    if (px >= 0.0f && px <= (float) w)
    {
        g.setColour (juce::Colours::white);
        g.drawVerticalLine ((int) px, 0.0f, (float) h);
    }

    g.setColour (juce::Colour (0xff8a8f9c));
    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.drawText (clip->name + "  |  " + juce::String (clip->durationSeconds(), 2) + " s  |  zoom x" + juce::String (1.0 / viewLen, 1)
                    + "  |  arrastar = região, roda = zoom, duplo clique = repor",
                8, h - 18, w - 16, 16, juce::Justification::centredLeft);
}

void WaveformView::mouseDown (const juce::MouseEvent& e) { dragAnchor = juce::jlimit (0.0, 1.0, xToFrac ((float) e.x)); }

void WaveformView::mouseDrag (const juce::MouseEvent& e)
{
    if (proc.filePlayer.getClip() == nullptr) return;
    const double f = juce::jlimit (0.0, 1.0, xToFrac ((float) e.x));
    proc.setRegion (std::min (dragAnchor, f), std::max (dragAnchor, f));
    repaint();
}

void WaveformView::mouseDoubleClick (const juce::MouseEvent&)
{
    proc.setRegion (0.0, 1.0);
    resetView();
}

void WaveformView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    const auto* clip = proc.filePlayer.getClip();
    if (clip == nullptr) return;

    if (e.mods.isShiftDown() || wheel.deltaX != 0.0f)
    {
        const float d = wheel.deltaX != 0.0f ? wheel.deltaX : wheel.deltaY;
        viewStart = juce::jlimit (0.0, 1.0 - viewLen, viewStart - (double) d * viewLen * 0.5);
    }
    else
    {
        const double anchor = xToFrac ((float) e.x);
        const double minLen = std::min (1.0, 64.0 / std::max (1, clip->numSamples()));
        viewLen = juce::jlimit (minLen, 1.0, viewLen * std::exp (-(double) wheel.deltaY * 1.5));
        viewStart = juce::jlimit (0.0, 1.0 - viewLen, anchor - (double) e.x / std::max (1, getWidth()) * viewLen);
    }
    repaint();
}
