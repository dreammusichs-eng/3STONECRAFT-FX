#include "PluginEditor.h"

namespace
{
    const juce::Colour kBg      { 0xff0f1014 };
    const juce::Colour kPanel   { 0xff1a1c23 };
    const juce::Colour kText    { 0xffe6e8ee };
    const juce::Colour kDim     { 0xff8a8f9c };
}

TonecraftAudioProcessorEditor::TonecraftAudioProcessorEditor (TonecraftAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    laf.setColourScheme (juce::LookAndFeel_V4::getMidnightColourScheme());
    laf.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff262935));
    laf.setColour (juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    laf.setColour (juce::Slider::textBoxTextColourId, kText);
    laf.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    laf.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff2b2e3a));
    setLookAndFeel (&laf);

    struct Def { const char* prefix; const char* title; juce::uint32 colour; };
    const Def defs[] = {
        { "clean",   "CLEAN",   0xff4fc3f7 }, { "stutter", "STUTTER", 0xffffb74d }, { "tape",    "TAPE",    0xffa1887f },
        { "throw",   "THROW",   0xff81c784 }, { "doubler", "DOUBLER", 0xffba68c8 }, { "demon",   "DEMON",   0xffef5350 },
        { "reverse", "REVERSE", 0xff4db6ac }
    };
    for (auto& d : defs)
    {
        Module m;
        m.prefix = d.prefix; m.title = d.title; m.accent = juce::Colour (d.colour);
        modules.push_back (std::move (m));
    }

    for (auto* base : proc.getParameters())
    {
        auto* rp = dynamic_cast<juce::RangedAudioParameter*> (base);
        if (rp == nullptr) continue;

        const auto prefix = rp->paramID.upToFirstOccurrenceOf ("_", false, false);
        if (prefix == "master")
        {
            auto c = makeControl (*rp, juce::Colour (0xffe6e8ee), true);
            addAndMakeVisible (*c->comp); addAndMakeVisible (*c->label);
            masterControls.push_back (std::move (c));
            continue;
        }

        if (prefix == "file")
        {
            auto c = makeControl (*rp, juce::Colour (0xffffb74d), true);
            addAndMakeVisible (*c->comp);
            if (c->label != nullptr) addAndMakeVisible (*c->label);
            fileControls.push_back (std::move (c));
            continue;
        }

        for (auto& m : modules)
            if (m.prefix == prefix)
            {
                auto c = makeControl (*rp, m.accent, false);
                addAndMakeVisible (*c->comp);
                if (c->label != nullptr) addAndMakeVisible (*c->label);
                if (rp->paramID.endsWith ("_on")) { m.onCtl = c.get(); }
                m.controls.push_back (std::move (c));
            }
    }

    addAndMakeVisible (waveView);
    addAndMakeVisible (loadButton);
    addAndMakeVisible (clearButton);
    addAndMakeVisible (resetButton);
    fileLabel.setColour (juce::Label::textColourId, kDim);
    addAndMakeVisible (fileLabel);

    loadButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Importar áudio", juce::File(), "*.wav;*.aiff;*.aif;*.flac;*.ogg");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  const auto f = fc.getResult();
                                  if (! f.existsAsFile()) return;
                                  const auto err = proc.loadFile (f);
                                  waveView.resetView();
                                  if (err.isNotEmpty()) fileLabel.setText (err, juce::dontSendNotification);
                                  else updateFileLabel();
                                  waveView.repaint();
                              });
    };
    clearButton.onClick = [this] { proc.clearFile(); waveView.resetView(); updateFileLabel(); };
    resetButton.onClick = [this] { proc.setRegion (0.0, 1.0); waveView.resetView(); };

    updateFileLabel();
    setSize (1180, 730);
    startTimerHz (30);
}

void TonecraftAudioProcessorEditor::updateFileLabel()
{
    if (auto* clip = proc.filePlayer.getClip())
        fileLabel.setText (clip->name, juce::dontSendNotification);
    else
        fileLabel.setText ("Sem ficheiro", juce::dontSendNotification);
}

void TonecraftAudioProcessorEditor::timerCallback()
{
    proc.filePlayer.collectGarbage();
    waveView.repaint();
    repaint (meterArea);
}

TonecraftAudioProcessorEditor::~TonecraftAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

std::unique_ptr<TonecraftAudioProcessorEditor::Control>
TonecraftAudioProcessorEditor::makeControl (juce::RangedAudioParameter& p, juce::Colour accent, bool linear)
{
    auto c = std::make_unique<Control>();
    const juce::String name = p.getName (40).fromFirstOccurrenceOf (" ", false, false);

    if (auto* b = dynamic_cast<juce::AudioParameterBool*> (&p))
    {
        auto t = std::make_unique<juce::ToggleButton> (p.paramID.endsWith ("_on") ? juce::String ("ON") : name);
        t->setColour (juce::ToggleButton::tickColourId, accent);
        t->setColour (juce::ToggleButton::textColourId, kText);
        c->attachment = std::make_shared<juce::ButtonParameterAttachment> (*b, *t);
        c->kind = Kind::toggle;
        c->comp = std::move (t);
        return c;
    }

    c->label = std::make_unique<juce::Label> (juce::String(), name);
    c->label->setJustificationType (juce::Justification::centred);
    c->label->setFont (juce::Font (juce::FontOptions (11.0f)));
    c->label->setColour (juce::Label::textColourId, kDim);

    if (auto* ch = dynamic_cast<juce::AudioParameterChoice*> (&p))
    {
        auto cb = std::make_unique<juce::ComboBox>();
        cb->addItemList (ch->choices, 1);
        c->attachment = std::make_shared<juce::ComboBoxParameterAttachment> (*ch, *cb);
        c->kind = Kind::combo;
        c->comp = std::move (cb);
        return c;
    }

    auto s = std::make_unique<juce::Slider> (linear ? juce::Slider::LinearHorizontal : juce::Slider::RotaryHorizontalVerticalDrag,
                                             juce::Slider::TextBoxBelow);
    if (linear) s->setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 20);
    else        s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 16);
    s->setColour (juce::Slider::rotarySliderFillColourId, accent);
    s->setColour (juce::Slider::thumbColourId, accent);
    s->setColour (juce::Slider::trackColourId, accent);
    c->attachment = std::make_shared<juce::SliderParameterAttachment> (p, *s);
    c->kind = Kind::slider;
    c->comp = std::move (s);
    return c;
}

void TonecraftAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBg);

    g.setColour (kText);
    g.setFont (juce::Font (juce::FontOptions (24.0f).withStyle ("Bold")));
    g.drawText ("TONECRAFT FX", 18, 10, 300, 32, juce::Justification::centredLeft);
    g.setColour (kDim);
    g.setFont (juce::Font (juce::FontOptions (12.0f)));
    g.drawText ("Fase 1+  |  CLEAN > DOUBLER > TAPE > DEMON > STUTTER > REVERSE > THROW", 300, 10, 700, 32,
                juce::Justification::centredLeft);

    for (auto& m : modules)
    {
        g.setColour (kPanel);
        g.fillRoundedRectangle (m.area.toFloat(), 8.0f);
        g.setColour (m.accent);
        g.fillRoundedRectangle (m.area.getX() + 0.0f, (float) m.area.getY(), (float) m.area.getWidth(), 3.0f, 1.5f);
        g.setFont (juce::Font (juce::FontOptions (15.0f).withStyle ("Bold")));
        g.drawText (m.title, m.area.getX() + 10, m.area.getY() + 6, 90, 24, juce::Justification::centredLeft);
    }

    // Medidores de entrada/saída
    auto toNorm = [] (float v) { return juce::jlimit (0.0f, 1.0f, juce::jmap (juce::Decibels::gainToDecibels (v, -60.0f), -60.0f, 0.0f, 0.0f, 1.0f)); };
    const float levels[2] = { toNorm (proc.inPeak.load()), toNorm (proc.outPeak.load()) };
    const char* names[2] = { "IN", "OUT" };
    for (int i = 0; i < 2; ++i)
    {
        auto bar = meterArea.withTrimmedLeft (34).withHeight (14).translated (0, 6 + i * 26);
        g.setColour (kDim);
        g.setFont (juce::Font (juce::FontOptions (11.0f)));
        g.drawText (names[i], meterArea.getX(), bar.getY(), 30, 14, juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xff262935));
        g.fillRoundedRectangle (bar.toFloat(), 3.0f);
        g.setColour (levels[i] > 0.95f ? juce::Colour (0xffef5350) : juce::Colour (0xff66bb6a));
        g.fillRoundedRectangle (bar.withWidth ((int) ((float) bar.getWidth() * levels[i])).toFloat(), 3.0f);
    }
}

void TonecraftAudioProcessorEditor::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (52);
    auto bottom = r.removeFromBottom (76).reduced (16, 6);
    auto wave = r.removeFromTop (210).reduced (10, 4);
    auto tool = wave.removeFromTop (30);
    loadButton.setBounds (tool.removeFromLeft (96)); tool.removeFromLeft (6);
    clearButton.setBounds (tool.removeFromLeft (70)); tool.removeFromLeft (6);
    resetButton.setBounds (tool.removeFromLeft (110)); tool.removeFromLeft (10);
    fileLabel.setBounds (tool.removeFromLeft (240));
    for (auto& c : fileControls)
    {
        if (c->kind == Kind::toggle) c->comp->setBounds (tool.removeFromLeft (110));
        else
        {
            c->label->setBounds (tool.removeFromLeft (36));
            c->comp->setBounds (tool.removeFromLeft (200));
        }
    }
    waveView.setBounds (wave.withTrimmedTop (4));

    auto strip = r.reduced (10, 4);
    const int colW = strip.getWidth() / (int) modules.size();

    for (auto& m : modules)
    {
        m.area = strip.removeFromLeft (colW).reduced (4, 0);
        auto a = m.area.reduced (6, 0);
        if (m.onCtl != nullptr) m.onCtl->comp->setBounds (a.getRight() - 56, a.getY() + 6, 56, 24);

        int y = a.getY() + 38, col = 0;
        const int cellW = a.getWidth() / 2;

        for (auto& c : m.controls)   // knobs primeiro, em grelha de 2 colunas
        {
            if (c.get() == m.onCtl || c->kind != Kind::slider) continue;
            const int x = a.getX() + col * cellW;
            c->label->setBounds (x, y, cellW, 14);
            c->comp->setBounds (x, y + 14, cellW, 72);
            if (++col == 2) { col = 0; y += 86; }
        }
        if (col != 0) y += 86;

        for (auto& c : m.controls)   // combos e toggles em linhas inteiras
        {
            if (c.get() == m.onCtl || c->kind == Kind::slider) continue;
            if (c->kind == Kind::combo)
            {
                c->label->setBounds (a.getX(), y, a.getWidth(), 14);
                c->comp->setBounds (a.getX() + 4, y + 15, a.getWidth() - 8, 24);
                y += 44;
            }
            else
            {
                c->comp->setBounds (a.getX() + 2, y, a.getWidth() - 4, 24);
                y += 28;
            }
        }
    }

    meterArea = bottom.removeFromLeft (300);
    bottom.removeFromLeft (30);
    const int w = bottom.getWidth() / std::max<int> (1, (int) masterControls.size());
    for (auto& c : masterControls)
    {
        auto cell = bottom.removeFromLeft (w).reduced (8, 0);
        c->label->setBounds (cell.removeFromTop (16));
        c->comp->setBounds (cell);
    }
}
