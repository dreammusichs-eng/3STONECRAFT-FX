#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

namespace tc
{
struct FactoryPreset
{
    juce::String name, group;
    bool resetFirst;                                          // true: repõe tudo aos valores por defeito antes
    std::vector<std::pair<juce::String, float>> values;       // valores reais (dB, Hz, índice de escolha...)
};

// Presets de fábrica (todos os 7 efeitos e por efeito) e presets do utilizador
// (ficheiros .tcpreset em %APPDATA%\TONECRAFT FX\Presets). Aplicam-se via parâmetros
// (automação-safe). Master, ficheiro importado e região não fazem parte dos presets.
class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& s) : apvts (s) {}

    static const std::vector<FactoryPreset>& factory();
    void applyFactory (int index);

    juce::File userDir() const;
    juce::StringArray listUser() const;
    bool saveUser (const juce::String& name);
    bool loadUser (const juce::String& name);
    bool deleteUser (const juce::String& name);

private:
    static bool excluded (const juce::String& id)
    {
        return id.startsWith ("master_") || id.startsWith ("file_") || id.startsWith ("region_");
    }
    void resetToDefaults();
    void setReal (const juce::String& id, float value);
    juce::File fileFor (const juce::String& name) const;

    juce::AudioProcessorValueTreeState& apvts;
};
} // namespace tc
