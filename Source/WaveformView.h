#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

// Vista de forma de onda com duas fontes:
//  - Playlist: áudio que passa pelo canal, desenhado na linha do tempo do arranjo do host
//              enquanto este toca; a região define onde os efeitos se aplicam ("Region Only").
//  - Ficheiro: áudio importado, com região de reprodução.
// Zoom (roda), scroll (Shift + roda), região (arrastar), repor (duplo clique).
class WaveformView : public juce::Component
{
public:
    enum class Source { playlist, file };

    explicit WaveformView (TonecraftAudioProcessor& p) : proc (p) {}

    void setSource (Source s) { source = s; resetView(); }
    void setDrawEffectIndex (int i) noexcept { drawEffectIndex = juce::jlimit (0, 6, i); }
    Source getSource() const noexcept { return source; }
    void resetRegion();
    void resetView() { viewStart = 0.0; viewLen = 1.0; repaint(); }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    double total() const;                       // duração total da vista (s)
    bool getRegion (double& a, double& b) const; // em fracção do total
    void setRegion (double a, double b, bool persistState = true);
    double playheadFraction() const;
    double xToFrac (float x) const noexcept { return viewStart + (double) x / std::max (1, getWidth()) * viewLen; }
    float fracToX (double f) const noexcept { return (float) ((f - viewStart) / viewLen * getWidth()); }
    void drawRuler (juce::Graphics&, double totalSec);

    TonecraftAudioProcessor& proc;
    Source source = Source::playlist;
    double viewStart = 0.0, viewLen = 1.0, dragAnchor = 0.0, dragCurrent = 0.0;
    bool hasDragged = false;
    int drawEffectIndex = 0;
};
