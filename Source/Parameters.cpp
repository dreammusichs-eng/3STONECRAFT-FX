#include "Parameters.h"

namespace tc
{
using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;
using PID = juce::ParameterID;

namespace
{
    constexpr int kVersion = 1;

    const juce::StringArray& divisions()
    {
        static const juce::StringArray d { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/8T", "1/16T" };
        return d;
    }

    void addFloat (Layout& l, const juce::String& id, const juce::String& name, float lo, float hi, float def,
                   const juce::String& suffix = {}, int decimals = 1, float skew = 1.0f, float displayScale = 1.0f)
    {
        juce::NormalisableRange<float> range (lo, hi, 0.0f, skew);
        auto attrs = juce::AudioParameterFloatAttributes()
                         .withStringFromValueFunction ([=] (float v, int) { return juce::String (v * displayScale, decimals) + suffix; })
                         .withValueFromStringFunction ([=] (const juce::String& s) { return s.getFloatValue() / displayScale; });
        l.add (std::make_unique<juce::AudioParameterFloat> (PID { id, kVersion }, name, range, def, attrs));
    }

    void addBool (Layout& l, const juce::String& id, const juce::String& name, bool def)
    {
        l.add (std::make_unique<juce::AudioParameterBool> (PID { id, kVersion }, name, def));
    }

    void addChoice (Layout& l, const juce::String& id, const juce::String& name, const juce::StringArray& items, int def)
    {
        l.add (std::make_unique<juce::AudioParameterChoice> (PID { id, kVersion }, name, items, def));
    }

    void addInt (Layout& l, const juce::String& id, const juce::String& name, int lo, int hi, int def)
    {
        l.add (std::make_unique<juce::AudioParameterInt> (PID { id, kVersion }, name, lo, hi, def));
    }

    void addCommon (Layout& l, const juce::String& p, const juce::String& title, bool on, float mix)
    {
        addBool (l, p + "_on", title + " On", on);
        addFloat (l, p + "_mix", title + " Mix", 0.0f, 1.0f, mix, "%", 0, 1.0f, 100.0f);
    }
}

Layout createParameterLayout()
{
    Layout l;

    addCommon (l, "clean", "Clean", true, 1.0f);
    addFloat (l, "clean_gain",   "Clean Gain",    -24.0f, 24.0f, 0.0f, " dB");
    addFloat (l, "clean_lowcut", "Clean Low Cut",  20.0f, 400.0f, 20.0f, " Hz", 0, 0.4f);
    addFloat (l, "clean_low",    "Clean Low",     -12.0f, 12.0f, 0.0f, " dB");
    addFloat (l, "clean_mid",    "Clean Mid",     -12.0f, 12.0f, 0.0f, " dB");
    addFloat (l, "clean_high",   "Clean High",    -12.0f, 12.0f, 0.0f, " dB");

    addCommon (l, "stutter", "Stutter", false, 1.0f);
    addChoice (l, "stutter_div",  "Stutter Division", divisions(), 3);
    addInt    (l, "stutter_reps", "Stutter Repeats", 1, 8, 2);
    addFloat  (l, "stutter_gate", "Stutter Gate", 0.0f, 1.0f, 0.3f, "%", 0, 1.0f, 100.0f);

    addCommon (l, "tape", "Tape", false, 1.0f);
    addFloat (l, "tape_drive",   "Tape Drive",   0.0f, 24.0f, 6.0f, " dB");
    addFloat (l, "tape_warmth",  "Tape Warmth",  0.0f, 6.0f, 2.0f, " dB");
    addFloat (l, "tape_tone",    "Tape Tone",    1000.0f, 18000.0f, 12000.0f, " Hz", 0, 0.4f);
    addFloat (l, "tape_wow",     "Tape Wow",     0.0f, 1.0f, 0.2f, "%", 0, 1.0f, 100.0f);
    addFloat (l, "tape_flutter", "Tape Flutter", 0.0f, 1.0f, 0.2f, "%", 0, 1.0f, 100.0f);
    addFloat (l, "tape_noise",   "Tape Noise",   0.0f, 1.0f, 0.0f, "%", 0, 1.0f, 100.0f);

    addCommon (l, "throw", "Throw", false, 0.35f);
    addBool   (l, "throw_sync", "Throw Sync", true);
    addFloat  (l, "throw_time", "Throw Time", 1.0f, 2000.0f, 350.0f, " ms", 0, 0.4f);
    addChoice (l, "throw_div",  "Throw Division", divisions(), 3);
    addFloat  (l, "throw_fb",   "Throw Feedback", 0.0f, 0.95f, 0.4f, "%", 0, 1.0f, 100.0f);
    addFloat  (l, "throw_tone", "Throw Tone", 500.0f, 16000.0f, 6000.0f, " Hz", 0, 0.4f);
    addBool   (l, "throw_pp",   "Throw PingPong", true);

    addCommon (l, "doubler", "Doubler", false, 0.5f);
    addFloat (l, "doubler_width",  "Doubler Width",  0.0f, 1.0f, 0.8f, "%", 0, 1.0f, 100.0f);
    addFloat (l, "doubler_delay",  "Doubler Delay",  5.0f, 40.0f, 18.0f, " ms");
    addFloat (l, "doubler_detune", "Doubler Detune", 0.0f, 30.0f, 12.0f, " ct", 0);

    addCommon (l, "demon", "Demon", false, 1.0f);
    addChoice (l, "demon_mode",  "Demon Mode", juce::StringArray { "Overdrive", "Saturate", "Clip", "Fold" }, 0);
    addFloat  (l, "demon_drive", "Demon Drive", 0.0f, 40.0f, 12.0f, " dB");
    addFloat  (l, "demon_tone",  "Demon Tone", 500.0f, 16000.0f, 8000.0f, " Hz", 0, 0.4f);
    addFloat  (l, "demon_level", "Demon Level", -24.0f, 6.0f, -6.0f, " dB");

    addCommon (l, "reverse", "Reverse", false, 0.5f);
    addChoice (l, "reverse_div", "Reverse Division", divisions(), 2);
    addFloat  (l, "reverse_fb",  "Reverse Feedback", 0.0f, 0.9f, 0.0f, "%", 0, 1.0f, 100.0f);

    addBool  (l, "file_play", "File Play", false);
    addBool  (l, "file_loop", "File Loop", true);
    addBool  (l, "file_sync", "File Host Sync", false);
    addFloat (l, "file_gain", "File Gain", -24.0f, 12.0f, 0.0f, " dB");

    addBool  (l, "region_only", "Region Only", false);

    addFloat (l, "master_gain", "Master Gain", -60.0f, 12.0f, 0.0f, " dB");
    addFloat (l, "master_bpm",  "Master BPM (sem host)", 20.0f, 300.0f, 120.0f, " bpm", 0);

    return l;
}
} // namespace tc
