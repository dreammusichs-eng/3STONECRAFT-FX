#include "PluginEditor.h"

namespace
{
    const juce::Colour kBg    { 0xff0f1014 };
    const juce::Colour kPanel { 0xff1a1c23 };
    const juce::Colour kText  { 0xffe6e8ee };
    const juce::Colour kDim   { 0xff8a8f9c };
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
        m.onValue = proc.apvts.getRawParameterValue (m.prefix + "_on");
        modules.push_back (std::move (m));
    }

    for (auto* base : proc.getParameters())
    {
        auto* rp = dynamic_cast<juce::RangedAudioParameter*> (base);
        if (rp == nullptr) continue;

        const auto prefix = rp->paramID.upToFirstOccurrenceOf ("_", false, false);
        if (prefix == "master")
        {
            auto c = makeControl (*rp, kText, true);
            addAndMakeVisible (*c->comp); addAndMakeVisible (*c->label);
            masterControls.push_back (std::move (c));
            continue;
        }
        if (prefix == "file" || prefix == "region")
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
                if (rp->paramID.endsWith ("_on")) m.onCtl = c.get();
                m.controls.push_back (std::move (c));
            }
    }

    addAndMakeVisible (waveView);
    for (auto* b : { &srcPlaylist, &srcFile, &presetButton, &allOnButton, &allOffButton, &resetButton, &clearCaptureButton,
                     &loadButton, &clearButton, &captureButton, &renderButton, &dragClipButton })
        addAndMakeVisible (*b);
    drawEffectSelector.addItemList ({ "CLEAN", "STUTTER", "TAPE", "THROW", "DOUBLER", "DEMON", "REVERSE" }, 1);
    drawEffectSelector.setSelectedId (1, juce::dontSendNotification);
    drawEffectSelector.setTooltip ("Escolhe o efeito do próximo traço desenhado na waveform.");
    addAndMakeVisible (drawEffectSelector);
    drawEffectSelector.onChange = [this]
    {
        waveView.setDrawEffectIndex (drawEffectSelector.getSelectedId() - 1);
        repaint();
    };
    drawStatusLabel.setColour (juce::Label::textColourId, kDim);
    drawStatusLabel.setText ("Arma a captura e reproduz o áudio no host.", juce::dontSendNotification);
    addAndMakeVisible (drawStatusLabel);
    fileLabel.setColour (juce::Label::textColourId, kDim);
    addAndMakeVisible (fileLabel);

    srcPlaylist.setClickingTogglesState (true); srcFile.setClickingTogglesState (true);
    srcPlaylist.setRadioGroupId (101); srcFile.setRadioGroupId (101);
    srcPlaylist.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff81c784));
    srcFile.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff4fc3f7));
    srcPlaylist.setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    srcFile.setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    srcPlaylist.setToggleState (true, juce::dontSendNotification);
    srcPlaylist.onClick = [this] { if (srcPlaylist.getToggleState()) waveView.setSource (WaveformView::Source::playlist); };
    srcFile.onClick     = [this] { if (srcFile.getToggleState())     waveView.setSource (WaveformView::Source::file); };

    allOnButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2e7d32));
    allOffButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff7a2b2b));
    allOnButton.onClick  = [this] { setAllOn (true); };
    allOffButton.onClick = [this] { setAllOn (false); };
    presetButton.onClick = [this] { showPresetMenu(); };
    resetButton.onClick  = [this] { waveView.resetRegion(); };
    clearCaptureButton.setButtonText ("Limpar take");
    clearCaptureButton.onClick = [this] { proc.clearTake(); waveView.resetView(); };
    clearButton.onClick  = [this] { proc.clearFile(); waveView.resetView(); updateFileLabel(); };

    captureButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff7a2b2b));
    captureButton.onClick = [this]
    {
        if (proc.isCapturing()) proc.stopCapture();
        else if (proc.startCapture()) waveView.setSource (WaveformView::Source::playlist);
        else drawStatusLabel.setText ("Não foi possível iniciar a captura.", juce::dontSendNotification);
        waveView.repaint();
    };
    renderButton.onClick = [this]
    {
        auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("TONECRAFT FX Renders");
        if (! dir.createDirectory()) { drawStatusLabel.setText ("Não foi possível criar a pasta temporária.", juce::dontSendNotification); return; }
        const auto output = dir.getNonexistentChildFile ("TONECRAFT FX take", ".wav", false);
        if (! proc.startRender (output)) drawStatusLabel.setText ("Grava um take antes de renderizar.", juce::dontSendNotification);
    };
    dragClipButton.onClick = [this]
    {
        const auto file = proc.getRenderedFile();
        if (proc.getRenderStatus() == 2 && file.existsAsFile())
            performExternalDragDropOfFiles (juce::StringArray { file.getFullPathName() }, false, this);
    };

    loadButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Importar áudio", juce::File(), "*.wav;*.aiff;*.aif;*.flac;*.ogg");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  const auto f = fc.getResult();
                                  if (! f.existsAsFile()) return;
                                  const auto err = proc.loadFile (f);
                                  if (err.isNotEmpty()) fileLabel.setText (err, juce::dontSendNotification);
                                  else
                                  {
                                      updateFileLabel();
                                      srcFile.setToggleState (true, juce::sendNotificationSync);   // mostra o ficheiro
                                  }
                                  waveView.repaint();
                              });
    };

    presetName = proc.apvts.state.getProperty ("presetName", "").toString();
    updatePresetButton();
    updateFileLabel();
    setSize (1180, 800);
    startTimerHz (12);
}

TonecraftAudioProcessorEditor::~TonecraftAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void TonecraftAudioProcessorEditor::updateFileLabel()
{
    if (auto* clip = proc.filePlayer.getClip()) fileLabel.setText (clip->name, juce::dontSendNotification);
    else fileLabel.setText ("Sem ficheiro", juce::dontSendNotification);
}

void TonecraftAudioProcessorEditor::updatePresetButton()
{
    presetButton.setButtonText ("Preset: " + (presetName.isEmpty() ? juce::String ("(nenhum)") : presetName) + "  v");
}

void TonecraftAudioProcessorEditor::setAllOn (bool on)
{
    for (auto& m : modules)
        if (auto* p = proc.apvts.getParameter (m.prefix + "_on"))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (on ? 1.0f : 0.0f);
            p->endChangeGesture();
        }
}

void TonecraftAudioProcessorEditor::showPresetMenu()
{
    juce::PopupMenu menu;
    const auto& list = tc::PresetManager::factory();

    std::vector<std::pair<juce::String, juce::PopupMenu>> groups;
    for (int i = 0; i < (int) list.size(); ++i)
    {
        auto it = std::find_if (groups.begin(), groups.end(), [&] (auto& g) { return g.first == list[(size_t) i].group; });
        if (it == groups.end()) { groups.push_back ({ list[(size_t) i].group, juce::PopupMenu() }); it = groups.end() - 1; }
        it->second.addItem (1000 + i, list[(size_t) i].name);
    }
    menu.addSectionHeader ("Fábrica");
    for (auto& g : groups) menu.addSubMenu (g.first, g.second);

    const auto names = proc.presets.listUser();
    juce::PopupMenu user, del;
    for (int i = 0; i < names.size(); ++i) { user.addItem (2000 + i, names[i]); del.addItem (3000 + i, names[i]); }
    if (names.isEmpty()) user.addItem (0, "(vazio)", false);

    menu.addSeparator();
    menu.addSubMenu ("Os meus presets", user);
    menu.addItem (1, "Guardar preset actual...");
    menu.addSubMenu ("Apagar preset", del, ! names.isEmpty());

    juce::Component::SafePointer<TonecraftAudioProcessorEditor> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetButton),
                        [safe, names, list] (int r)
                        {
                            if (safe == nullptr || r == 0) return;
                            auto& pm = safe->proc.presets;
                            auto setName = [safe] (const juce::String& n)
                            {
                                safe->presetName = n;
                                safe->proc.apvts.state.setProperty ("presetName", n, nullptr);
                                safe->updatePresetButton();
                            };
                            if (r == 1) safe->showSaveDialog();
                            else if (r >= 1000 && r < 2000) { pm.applyFactory (r - 1000); setName (list[(size_t) (r - 1000)].group + " - " + list[(size_t) (r - 1000)].name); }
                            else if (r >= 2000 && r < 3000) { if (pm.loadUser (names[r - 2000])) setName (names[r - 2000]); }
                            else if (r >= 3000) { pm.deleteUser (names[r - 3000]); }
                        });
}

void TonecraftAudioProcessorEditor::showSaveDialog()
{
    auto* w = new juce::AlertWindow ("Guardar preset", "Nome do preset:", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", presetName, juce::String());
    w->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<TonecraftAudioProcessorEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int result)
    {
        if (result != 1 || safe == nullptr) return;
        const auto name = w->getTextEditorContents ("name").trim();
        if (safe->proc.presets.saveUser (name))
        {
            safe->presetName = name;
            safe->proc.apvts.state.setProperty ("presetName", name, nullptr);
            safe->updatePresetButton();
        }
    }), true);
}

void TonecraftAudioProcessorEditor::timerCallback()
{
    proc.filePlayer.collectGarbage();
    waveView.repaint();
    repaint (meterArea);

    juce::String status;
    juce::String captureText;
    if (proc.isCapturing())
    {
        captureText = "Parar captura";
        status = proc.getTakeSamples() >= proc.getTakeCapacity()
            ? "Limite de captura atingido (180 s)." : "A capturar — reproduz o áudio no host.";
    }
    else
    {
        captureText = "Capturar take";
        const double seconds = proc.getTakeSamples() / std::max (1.0, proc.getTakeSampleRate());
        if (proc.getRenderStatus() == 1)
            status = "A renderizar em background…";
        else if (proc.getRenderStatus() == 2)
            status = "WAV pronto — arrasta o clip para a playlist.";
        else if (proc.getRenderStatus() == 3)
            status = "Erro ao renderizar: " + proc.getRenderError();
        else if (proc.getTakeSamples() >= proc.getTakeCapacity())
            status = "Limite de captura atingido (180 s).";
        else if (proc.getTakeSamples() > 0)
            status = "Take: " + juce::String (seconds, 1) + " s | traços: "
                   + juce::String ((int) proc.getDrawStrokes().size());
        else
            status = "Arma a captura e reproduz o áudio no host.";
    }
    if (captureButton.getButtonText() != captureText) captureButton.setButtonText (captureText);
    if (drawStatusLabel.getText() != status) drawStatusLabel.setText (status, juce::dontSendNotification);
    const bool canRender = proc.getTakeSamples() > 0 && proc.getRenderStatus() != 1;
    if (renderButton.isEnabled() != canRender) renderButton.setEnabled (canRender);
    const bool canDrag = proc.getRenderStatus() == 2;
    if (dragClipButton.isEnabled() != canDrag) dragClipButton.setEnabled (canDrag);
    const bool canClear = proc.getRenderStatus() != 1;
    if (clearCaptureButton.isEnabled() != canClear) clearCaptureButton.setEnabled (canClear);
}

std::unique_ptr<TonecraftAudioProcessorEditor::Control>
TonecraftAudioProcessorEditor::makeControl (juce::RangedAudioParameter& p, juce::Colour accent, bool linear)
{
    auto c = std::make_unique<Control>();
    c->id = p.paramID;
    juce::String name = p.getName (40).fromFirstOccurrenceOf (" ", false, false);
    if (p.paramID == "region_only") name = "Efeitos só na região";

    if (auto* b = dynamic_cast<juce::AudioParameterBool*> (&p))
    {
        if (p.paramID.endsWith ("_on"))   // botão ON grande, com a cor do módulo quando activo
        {
            auto t = std::make_unique<juce::TextButton> ("ON");
            t->setClickingTogglesState (true);
            t->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2b2e3a));
            t->setColour (juce::TextButton::buttonOnColourId, accent);
            t->setColour (juce::TextButton::textColourOffId, kDim);
            t->setColour (juce::TextButton::textColourOnId, juce::Colours::black);
            c->attachment = std::make_shared<juce::ButtonParameterAttachment> (*b, *t);
            c->kind = Kind::toggle;
            c->comp = std::move (t);
            return c;
        }
        auto t = std::make_unique<juce::ToggleButton> (name);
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
    g.drawText ("Captura seca > desenha os efeitos por intervalo > renderiza um WAV para a playlist", 300, 10, 860, 32,
                juce::Justification::centredLeft);

    for (auto& m : modules)
    {
        const bool on = m.prefix == drawEffectSelector.getText().toLowerCase();
        g.setColour (on ? kPanel : juce::Colour (0xff131419));
        g.fillRoundedRectangle (m.area.toFloat(), 8.0f);
        g.setColour (m.accent.withAlpha (on ? 1.0f : 0.25f));
        g.fillRoundedRectangle ((float) m.area.getX(), (float) m.area.getY(), (float) m.area.getWidth(), 3.0f, 1.5f);
        g.setColour (on ? m.accent : kDim);
        g.setFont (juce::Font (juce::FontOptions (15.0f).withStyle ("Bold")));
        g.drawText (m.title, m.area.getX() + 10, m.area.getY() + 6, 90, 24, juce::Justification::centredLeft);
    }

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

    // --- bloco da forma de onda ---
    auto wave = r.removeFromTop (292).reduced (10, 4);
    auto row1 = wave.removeFromTop (30);
    srcPlaylist.setBounds (row1.removeFromLeft (90));
    srcFile.setBounds (row1.removeFromLeft (90));       row1.removeFromLeft (10);
    presetButton.setBounds (row1.removeFromLeft (260)); row1.removeFromLeft (10);
    allOnButton.setBounds (row1.removeFromLeft (70)); row1.removeFromLeft (6);
    allOffButton.setBounds (row1.removeFromLeft (70)); row1.removeFromLeft (10);
    for (auto& c : fileControls)
        if (c->id == "region_only") c->comp->setBounds (row1.removeFromLeft (170));
    resetButton.setBounds (row1.removeFromLeft (110));  row1.removeFromLeft (6);
    clearCaptureButton.setBounds (row1.removeFromLeft (110));

    wave.removeFromTop (4);
    auto row2 = wave.removeFromTop (30);
    loadButton.setBounds (row2.removeFromLeft (96));    row2.removeFromLeft (6);
    clearButton.setBounds (row2.removeFromLeft (70));   row2.removeFromLeft (10);
    fileLabel.setBounds (row2.removeFromLeft (200));
    for (auto& c : fileControls)
    {
        if (c->id == "region_only") continue;
        if (c->kind == Kind::toggle) c->comp->setBounds (row2.removeFromLeft (110));
        else
        {
            c->label->setBounds (row2.removeFromLeft (36));
            c->comp->setBounds (row2.removeFromLeft (200));
        }
    }
    wave.removeFromTop (4);
    auto row3 = wave.removeFromTop (30);
    captureButton.setBounds (row3.removeFromLeft (120)); row3.removeFromLeft (6);
    drawEffectSelector.setBounds (row3.removeFromLeft (120)); row3.removeFromLeft (6);
    renderButton.setBounds (row3.removeFromLeft (130)); row3.removeFromLeft (6);
    dragClipButton.setBounds (row3.removeFromLeft (160)); row3.removeFromLeft (10);
    drawStatusLabel.setBounds (row3);
    waveView.setBounds (wave);

    // --- módulos ---
    auto strip = r.reduced (10, 4);
    const int colW = strip.getWidth() / (int) modules.size();

    for (auto& m : modules)
    {
        m.area = strip.removeFromLeft (colW).reduced (4, 0);
        auto a = m.area.reduced (6, 0);
        if (m.onCtl != nullptr) m.onCtl->comp->setBounds (a.getRight() - 62, a.getY() + 6, 62, 26);

        int y = a.getY() + 40, col = 0;
        const int cellW = a.getWidth() / 2;

        for (auto& c : m.controls)
        {
            if (c.get() == m.onCtl || c->kind != Kind::slider) continue;
            const int x = a.getX() + col * cellW;
            c->label->setBounds (x, y, cellW, 14);
            c->comp->setBounds (x, y + 14, cellW, 72);
            if (++col == 2) { col = 0; y += 86; }
        }
        if (col != 0) y += 86;

        for (auto& c : m.controls)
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
