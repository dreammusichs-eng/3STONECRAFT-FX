#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

// Forma de onda real do ficheiro importado, com zoom/scroll horizontal,
// selecção de região por arrasto e cursor de reprodução.
class WaveformView : public juce::Component
{
public:
    explicit WaveformView (TonecraftAudioProcessor& p) : proc (p) {}

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void resetView() { viewStart = 0.0; viewLen = 1.0; repaint(); }

private:
    double xToFrac (float x) const noexcept { return viewStart + (double) x / std::max (1, getWidth()) * viewLen; }
    float fracToX (double f) const noexcept { return (float) ((f - viewStart) / viewLen * getWidth()); }

    TonecraftAudioProcessor& proc;
    double viewStart = 0.0, viewLen = 1.0, dragAnchor = 0.0;
};
