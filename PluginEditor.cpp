#include "PluginEditor.h"

TonecraftFXAudioProcessorEditor::TonecraftFXAudioProcessorEditor (TonecraftFXAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (760, 500);
    title.setText ("TONECRAFT FX", juce::dontSendNotification);
    title.setFont (juce::Font (26.0f, juce::Font::bold));
    title.setColour (juce::Label::textColourId, juce::Colour (0xfff0a34a));
    addAndMakeVisible (title);
    fileLabel.setText ("No audio loaded — plugin input remains active", juce::dontSendNotification);
    fileLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (fileLabel);
    addAndMakeVisible (loadButton);
    loadButton.onClick = [this]
    {
        chooser.launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc)
            {
                const auto f = fc.getResult();
                if (f.existsAsFile())
                {
                    if (audioProcessor.loadAudioFile (f))
                        fileLabel.setText (f.getFileName(), juce::dontSendNotification);
                    else
                        fileLabel.setText ("Could not read this audio file", juce::dontSendNotification);
                }
            });
    };
    addAndMakeVisible (filePlayButton);
    filePlayButton.onClick = [this]
    {
        const bool next = !audioProcessor.isFilePlaybackEnabled();
        audioProcessor.setFilePlaybackEnabled (next);
        filePlayButton.setButtonText (next ? "FILE PLAY: ON" : "FILE PLAY: OFF");
    };

    effectBox.addItemList ({ "Clean", "Stutter", "Tape", "Throw", "Doubler", "Demon" }, 1);
    addAndMakeVisible (effectBox);
    modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.parameters, "mode", effectBox);

    auto setupSlider = [this](juce::Slider& s, juce::Label& l, const juce::String& name)
    {
        l.setText (name, juce::dontSendNotification);
        l.setColour (juce::Label::textColourId, juce::Colours::white);
        addAndMakeVisible (l);
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 20);
        addAndMakeVisible (s);
    };
    setupSlider (mixSlider, mixLabel, "MIX");
    setupSlider (feedbackSlider, feedbackLabel, "FEEDBACK");
    setupSlider (rateSlider, rateLabel, "RATE");
    setupSlider (driveSlider, driveLabel, "DRIVE");
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters, "mix", mixSlider);
    feedbackAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters, "feedback", feedbackSlider);
    rateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters, "rate", rateSlider);
    driveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters, "drive", driveSlider);
    startTimerHz (5);
}

void TonecraftFXAudioProcessorEditor::timerCallback()
{
    if (audioProcessor.getImportedDuration() > 0.0 && fileLabel.getText().isEmpty())
        fileLabel.setText (audioProcessor.importedFileName, juce::dontSendNotification);
}

void TonecraftFXAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff171a1f));
    g.setColour (juce::Colour (0xff2a3038));
    g.fillRoundedRectangle (20.0f, 95.0f, 720.0f, 175.0f, 12.0f);
    g.setColour (juce::Colour (0xffe59a45));
    g.drawRoundedRectangle (20.0f, 95.0f, 720.0f, 175.0f, 12.0f, 1.5f);
    g.setColour (juce::Colours::white.withAlpha (0.7f));
    g.setFont (14.0f);
    g.drawText ("WAVEFORM / REGION EDITOR — MVP: file import and region playback engine next", 38, 115, 680, 24, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xff719b9b));
    for (int i = 0; i < 150; ++i)
    {
        const float x = 40.0f + i * 4.45f;
        const float h = 8.0f + 42.0f * std::abs (std::sin (i * 1.71f) * std::cos (i * 0.17f));
        g.drawLine (x, 195.0f - h, x, 195.0f + h, 2.0f);
    }
    g.setColour (juce::Colour (0xffe59a45).withAlpha (0.16f));
    g.fillRect (175.0f, 140.0f, 190.0f, 110.0f);
    g.setColour (juce::Colour (0xffe59a45));
    g.drawRect (175.0f, 140.0f, 190.0f, 110.0f, 1.5f);
}

void TonecraftFXAudioProcessorEditor::resized()
{
    title.setBounds (24, 18, 360, 48);
    loadButton.setBounds (24, 65, 130, 28);
    filePlayButton.setBounds (164, 65, 130, 28);
    fileLabel.setBounds (310, 65, 420, 28);
    effectBox.setBounds (35, 300, 170, 32);
    mixSlider.setBounds (220, 290, 120, 150);
    feedbackSlider.setBounds (365, 290, 120, 150);
    rateSlider.setBounds (510, 290, 100, 150);
    driveSlider.setBounds (625, 290, 100, 150);
    effectLabel.setBounds (35, 275, 170, 20);
    mixLabel.setBounds (220, 275, 120, 20);
    feedbackLabel.setBounds (365, 275, 120, 20);
    rateLabel.setBounds (510, 275, 100, 20);
    driveLabel.setBounds (625, 275, 100, 20);
}
