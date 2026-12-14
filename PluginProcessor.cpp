#include "PluginProcessor.h"
#include "PluginEditor.h"

TonecraftFXAudioProcessor::TonecraftFXAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "TONECRAFT_STATE", createParameterLayout())
{
    formatManager.registerBasicFormats();
}

juce::AudioProcessorValueTreeState::ParameterLayout TonecraftFXAudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back (std::make_unique<AudioParameterChoice>("mode", "Effect",
        StringArray { "Clean", "Stutter", "Tape", "Throw", "Doubler", "Demon" }, 0));
    p.push_back (std::make_unique<AudioParameterFloat>("mix", "Mix", NormalisableRange<float>(0.f, 1.f), 1.f));
    p.push_back (std::make_unique<AudioParameterFloat>("feedback", "Feedback", NormalisableRange<float>(0.f, .95f), .25f));
    p.push_back (std::make_unique<AudioParameterFloat>("rate", "Rate", NormalisableRange<float>(1.f, 16.f, 1.f), 4.f));
    p.push_back (std::make_unique<AudioParameterFloat>("drive", "Drive", NormalisableRange<float>(0.f, 1.f), .25f));
    p.push_back (std::make_unique<AudioParameterFloat>("regionStart", "Region Start", NormalisableRange<float>(0.f, 1.f), 0.f));
    p.push_back (std::make_unique<AudioParameterFloat>("regionEnd", "Region End", NormalisableRange<float>(0.f, 1.f), 1.f));
    return { p.begin(), p.end() };
}

void TonecraftFXAudioProcessor::prepareToPlay (double sr, int block)
{
    effectEngine.prepare (sr, block, getTotalNumOutputChannels());
    filePlaybackBuffer.setSize (getTotalNumOutputChannels(), block);
}

void TonecraftFXAudioProcessor::releaseResources() {}

bool TonecraftFXAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return in == out && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void TonecraftFXAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = getTotalNumOutputChannels();
    for (int ch = getTotalNumInputChannels(); ch < channels; ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    // Optional imported-file playback is mixed with the DAW input.
    if (filePlaybackEnabled.load())
    {
        const juce::ScopedLock sl (importedAudioLock);
        if (importedAudio.getNumSamples() > 0)
        {
            const int n = buffer.getNumSamples();
            const auto start = (juce::int64) (regionStartSeconds.load() * fileSampleRate);
            const auto end = (juce::int64) (regionEndSeconds.load() * fileSampleRate);
            const auto safeEnd = juce::jlimit<juce::int64>(1, importedAudio.getNumSamples(), end);
            if (fileReadPosition < start || fileReadPosition >= safeEnd) fileReadPosition = start;
            for (int i = 0; i < n; ++i)
            {
                if (fileReadPosition >= safeEnd) fileReadPosition = start;
                for (int ch = 0; ch < channels; ++ch)
                {
                    const int srcCh = juce::jmin(ch, importedAudio.getNumChannels() - 1);
                    buffer.addSample(ch, i, importedAudio.getSample(srcCh, (int) fileReadPosition));
                }
                ++fileReadPosition;
            }
        }
    }

    effectEngine.process (buffer,
        (int) parameters.getRawParameterValue("mode")->load(),
        parameters.getRawParameterValue("mix")->load(),
        parameters.getRawParameterValue("feedback")->load(),
        parameters.getRawParameterValue("rate")->load(),
        parameters.getRawParameterValue("drive")->load());
}

bool TonecraftFXAudioProcessor::loadAudioFile (const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor(file));
    if (reader == nullptr) return false;
    juce::AudioBuffer<float> loaded ((int) reader->numChannels, (int) reader->lengthInSamples);
    reader->read (&loaded, 0, (int) reader->lengthInSamples, 0, true, true);
    {
        const juce::ScopedLock sl (importedAudioLock);
        importedAudio = std::move (loaded);
        fileSampleRate = reader->sampleRate;
        importedFileName = file.getFileName();
        regionStartSeconds.store (0.0);
        regionEndSeconds.store ((double) reader->lengthInSamples / reader->sampleRate);
        fileReadPosition = 0;
    }
    return true;
}

void TonecraftFXAudioProcessor::setRegion (double start, double end)
{
    const double duration = getImportedDuration();
    regionStartSeconds.store (juce::jlimit (0.0, duration, start));
    regionEndSeconds.store (juce::jlimit (regionStartSeconds.load(), duration, end));
    fileReadPosition = (juce::int64) (regionStartSeconds.load() * fileSampleRate);
}

double TonecraftFXAudioProcessor::getImportedDuration() const
{
    const juce::ScopedLock sl (importedAudioLock);
    return fileSampleRate > 0.0 ? importedAudio.getNumSamples() / fileSampleRate : 0.0;
}

void TonecraftFXAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    state.setProperty ("importedFile", importedFileName, nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, dest);
}

void TonecraftFXAudioProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (xml != nullptr && xml->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* TonecraftFXAudioProcessor::createEditor()
{
    return new TonecraftFXAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TonecraftFXAudioProcessor();
}
