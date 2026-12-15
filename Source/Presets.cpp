#include "Presets.h"

namespace tc
{
const std::vector<FactoryPreset>& PresetManager::factory()
{
    static const std::vector<FactoryPreset> list = {
        // ---------- Todos os 7 efeitos ligados ao mesmo tempo (cadeia completa) ----------
        { "Trap Vocal", "Todos os 7 efeitos", true, {
            { "clean_on", 1 }, { "clean_gain", 1 }, { "clean_lowcut", 80 }, { "clean_high", 2 },
            { "doubler_on", 1 }, { "doubler_mix", 0.45f }, { "doubler_width", 0.9f }, { "doubler_delay", 16 }, { "doubler_detune", 10 },
            { "tape_on", 1 }, { "tape_mix", 0.7f }, { "tape_drive", 6 }, { "tape_warmth", 3 }, { "tape_tone", 11000 }, { "tape_wow", 0.15f }, { "tape_flutter", 0.1f },
            { "demon_on", 1 }, { "demon_mix", 0.25f }, { "demon_mode", 1 }, { "demon_drive", 12 }, { "demon_tone", 7000 }, { "demon_level", -6 },
            { "stutter_on", 1 }, { "stutter_mix", 0.6f }, { "stutter_div", 3 }, { "stutter_reps", 2 }, { "stutter_gate", 0.25f },
            { "reverse_on", 1 }, { "reverse_mix", 0.3f }, { "reverse_div", 2 }, { "reverse_fb", 0.2f },
            { "throw_on", 1 }, { "throw_mix", 0.3f }, { "throw_sync", 1 }, { "throw_div", 3 }, { "throw_fb", 0.4f }, { "throw_tone", 5500 }, { "throw_pp", 1 } } },

        { "MAXIMO (ouvir cada efeito)", "Todos os 7 efeitos", true, {
            { "clean_on", 1 }, { "clean_gain", 0 }, { "clean_high", 3 },
            { "doubler_on", 1 }, { "doubler_mix", 1 }, { "doubler_width", 1 }, { "doubler_delay", 24 }, { "doubler_detune", 25 },
            { "tape_on", 1 }, { "tape_mix", 1 }, { "tape_drive", 16 }, { "tape_warmth", 4 }, { "tape_tone", 7000 }, { "tape_wow", 0.6f }, { "tape_flutter", 0.5f }, { "tape_noise", 0.25f },
            { "demon_on", 1 }, { "demon_mix", 0.6f }, { "demon_mode", 0 }, { "demon_drive", 20 }, { "demon_tone", 6000 }, { "demon_level", -8 },
            { "stutter_on", 1 }, { "stutter_mix", 1 }, { "stutter_div", 4 }, { "stutter_reps", 4 }, { "stutter_gate", 0.5f },
            { "reverse_on", 1 }, { "reverse_mix", 0.6f }, { "reverse_div", 2 }, { "reverse_fb", 0.4f },
            { "throw_on", 1 }, { "throw_mix", 0.5f }, { "throw_sync", 1 }, { "throw_div", 3 }, { "throw_fb", 0.6f }, { "throw_tone", 5000 }, { "throw_pp", 1 } } },

        { "Lo-fi Tape", "Todos os 7 efeitos", true, {
            { "clean_on", 1 }, { "clean_lowcut", 60 }, { "clean_high", -2 },
            { "doubler_on", 1 }, { "doubler_mix", 0.25f }, { "doubler_width", 0.6f }, { "doubler_delay", 14 }, { "doubler_detune", 14 },
            { "tape_on", 1 }, { "tape_mix", 1 }, { "tape_drive", 9 }, { "tape_warmth", 4 }, { "tape_tone", 5500 }, { "tape_wow", 0.5f }, { "tape_flutter", 0.4f }, { "tape_noise", 0.15f },
            { "demon_on", 1 }, { "demon_mix", 0.15f }, { "demon_mode", 1 }, { "demon_drive", 8 }, { "demon_tone", 5000 }, { "demon_level", -4 },
            { "stutter_on", 1 }, { "stutter_mix", 0.4f }, { "stutter_div", 2 }, { "stutter_reps", 2 }, { "stutter_gate", 0.2f },
            { "reverse_on", 1 }, { "reverse_mix", 0.2f }, { "reverse_div", 1 }, { "reverse_fb", 0.3f },
            { "throw_on", 1 }, { "throw_mix", 0.25f }, { "throw_sync", 1 }, { "throw_div", 2 }, { "throw_fb", 0.45f }, { "throw_tone", 3500 }, { "throw_pp", 0 } } },

        { "Init (so CLEAN)", "Todos os 7 efeitos", true, { { "clean_on", 1 } } },

        // ---------- Por efeito (só mexem nesse efeito e ligam-no) ----------
        { "Brilho", "CLEAN", false, { { "clean_on", 1 }, { "clean_mix", 1 }, { "clean_lowcut", 60 }, { "clean_low", -1 }, { "clean_mid", 1 }, { "clean_high", 4 } } },
        { "Corpo", "CLEAN", false, { { "clean_on", 1 }, { "clean_mix", 1 }, { "clean_lowcut", 30 }, { "clean_low", 4 }, { "clean_mid", -2 }, { "clean_high", 1 } } },

        { "Roll 1/16", "STUTTER", false, { { "stutter_on", 1 }, { "stutter_mix", 1 }, { "stutter_div", 4 }, { "stutter_reps", 4 }, { "stutter_gate", 0.3f } } },
        { "Gate 1/8", "STUTTER", false, { { "stutter_on", 1 }, { "stutter_mix", 1 }, { "stutter_div", 3 }, { "stutter_reps", 1 }, { "stutter_gate", 0.6f } } },

        { "Quente", "TAPE", false, { { "tape_on", 1 }, { "tape_mix", 1 }, { "tape_drive", 8 }, { "tape_warmth", 4 }, { "tape_tone", 9000 }, { "tape_wow", 0.2f }, { "tape_flutter", 0.15f }, { "tape_noise", 0 } } },
        { "Cassete velha", "TAPE", false, { { "tape_on", 1 }, { "tape_mix", 1 }, { "tape_drive", 12 }, { "tape_warmth", 3 }, { "tape_tone", 5000 }, { "tape_wow", 0.6f }, { "tape_flutter", 0.5f }, { "tape_noise", 0.25f } } },

        { "Eco 1/8 Ping-Pong", "THROW", false, { { "throw_on", 1 }, { "throw_mix", 0.35f }, { "throw_sync", 1 }, { "throw_div", 3 }, { "throw_fb", 0.45f }, { "throw_tone", 6000 }, { "throw_pp", 1 } } },
        { "Longo 1/4", "THROW", false, { { "throw_on", 1 }, { "throw_mix", 0.4f }, { "throw_sync", 1 }, { "throw_div", 2 }, { "throw_fb", 0.6f }, { "throw_tone", 4500 }, { "throw_pp", 0 } } },

        { "Sutil", "DOUBLER", false, { { "doubler_on", 1 }, { "doubler_mix", 0.4f }, { "doubler_width", 0.6f }, { "doubler_delay", 12 }, { "doubler_detune", 8 } } },
        { "Largo", "DOUBLER", false, { { "doubler_on", 1 }, { "doubler_mix", 0.6f }, { "doubler_width", 1 }, { "doubler_delay", 28 }, { "doubler_detune", 20 } } },

        { "Overdrive", "DEMON", false, { { "demon_on", 1 }, { "demon_mix", 1 }, { "demon_mode", 0 }, { "demon_drive", 15 }, { "demon_tone", 8000 }, { "demon_level", -7 } } },
        { "Fold agressivo", "DEMON", false, { { "demon_on", 1 }, { "demon_mix", 1 }, { "demon_mode", 3 }, { "demon_drive", 20 }, { "demon_tone", 9000 }, { "demon_level", -9 } } },

        { "1/4 reverso", "REVERSE", false, { { "reverse_on", 1 }, { "reverse_mix", 0.6f }, { "reverse_div", 2 }, { "reverse_fb", 0 } } },
        { "Eco reverso 1/2", "REVERSE", false, { { "reverse_on", 1 }, { "reverse_mix", 0.5f }, { "reverse_div", 1 }, { "reverse_fb", 0.4f } } },
    };
    return list;
}

void PresetManager::setReal (const juce::String& id, float value)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (value));
        p->endChangeGesture();
    }
}

void PresetManager::resetToDefaults()
{
    for (auto* base : apvts.processor.getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (base))
            if (! excluded (p->paramID))
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (p->getDefaultValue());
                p->endChangeGesture();
            }
}

void PresetManager::applyFactory (int index)
{
    const auto& list = factory();
    if (index < 0 || index >= (int) list.size()) return;
    const auto& pr = list[(size_t) index];
    if (pr.resetFirst) resetToDefaults();
    for (auto& v : pr.values) setReal (v.first, v.second);
}

juce::File PresetManager::userDir() const
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("TONECRAFT FX").getChildFile ("Presets");
}

juce::File PresetManager::fileFor (const juce::String& name) const
{
    return userDir().getChildFile (juce::File::createLegalFileName (name.trim()) + ".tcpreset");
}

juce::StringArray PresetManager::listUser() const
{
    juce::StringArray names;
    for (auto& f : userDir().findChildFiles (juce::File::findFiles, false, "*.tcpreset"))
        names.add (f.getFileNameWithoutExtension());
    names.sort (true);
    return names;
}

bool PresetManager::saveUser (const juce::String& name)
{
    if (name.trim().isEmpty()) return false;
    userDir().createDirectory();

    juce::XmlElement root ("TCPRESET");
    root.setAttribute ("name", name.trim());
    for (auto* base : apvts.processor.getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (base))
            if (! excluded (p->paramID))
            {
                auto* e = root.createNewChildElement ("P");
                e->setAttribute ("id", p->paramID);
                e->setAttribute ("value", (double) p->convertFrom0to1 (p->getValue()));
            }
    return root.writeTo (fileFor (name));
}

bool PresetManager::loadUser (const juce::String& name)
{
    auto xml = juce::parseXML (fileFor (name));
    if (xml == nullptr || ! xml->hasTagName ("TCPRESET")) return false;
    resetToDefaults();
    for (auto* e : xml->getChildWithTagNameIterator ("P"))
        if (! excluded (e->getStringAttribute ("id")))
            setReal (e->getStringAttribute ("id"), (float) e->getDoubleAttribute ("value"));
    return true;
}

bool PresetManager::deleteUser (const juce::String& name) { return fileFor (name).deleteFile(); }
} // namespace tc
