#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters.h"
#include <limits>

TonecraftAudioProcessor::TonecraftAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TONECRAFT", tc::createParameterLayout())
{
    auto raw = [this] (const char* id)
    {
        auto* p = apvts.getRawParameterValue (id);
        jassert (p != nullptr);
        return p;
    };

    auto bind = [&] (int i, tc::EffectBase& fx, const juce::String& prefix)
    {
        slots[(size_t) i].fx  = &fx;
        slots[(size_t) i].on  = raw ((prefix + "_on").toRawUTF8());
        slots[(size_t) i].mix = raw ((prefix + "_mix").toRawUTF8());
    };
    bind (0, clean, "clean");     bind (1, doubler, "doubler"); bind (2, tape, "tape");
    bind (3, demon, "demon");     bind (4, stutter, "stutter"); bind (5, reverse, "reverse");
    bind (6, throwFx, "throw");

    P.clGain = raw ("clean_gain"); P.clLowCut = raw ("clean_lowcut"); P.clLow = raw ("clean_low");
    P.clMid = raw ("clean_mid");   P.clHigh = raw ("clean_high");
    P.stDiv = raw ("stutter_div"); P.stReps = raw ("stutter_reps"); P.stGate = raw ("stutter_gate");
    P.tpDrive = raw ("tape_drive"); P.tpWarmth = raw ("tape_warmth"); P.tpTone = raw ("tape_tone");
    P.tpWow = raw ("tape_wow"); P.tpFlutter = raw ("tape_flutter"); P.tpNoise = raw ("tape_noise");
    P.thSync = raw ("throw_sync"); P.thTime = raw ("throw_time"); P.thDiv = raw ("throw_div");
    P.thFb = raw ("throw_fb"); P.thTone = raw ("throw_tone"); P.thPing = raw ("throw_pp");
    P.dbWidth = raw ("doubler_width"); P.dbDelay = raw ("doubler_delay"); P.dbDetune = raw ("doubler_detune");
    P.dmMode = raw ("demon_mode"); P.dmDrive = raw ("demon_drive"); P.dmTone = raw ("demon_tone");
    P.dmLevel = raw ("demon_level");
    P.rvDiv = raw ("reverse_div"); P.rvFb = raw ("reverse_fb");
    P.regionOnly = raw ("region_only");
    P.flPlay = raw ("file_play"); P.flLoop = raw ("file_loop"); P.flSync = raw ("file_sync"); P.flGain = raw ("file_gain");
    P.masterGain = raw ("master_gain"); P.masterBpm = raw ("master_bpm");
}

TonecraftAudioProcessor::~TonecraftAudioProcessor()
{
    stopCapture();
    if (renderThread.joinable()) renderThread.join();
}

bool TonecraftAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return layouts.getMainInputChannelSet() == out;
}

void TonecraftAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    const int maxBlock = std::max (1, samplesPerBlock);

    // O take é reservado antes de iniciar a captura; o callback nunca redimensiona buffers.
    takeSampleRate = sampleRate;
    takeCapacity = std::max (1, (int) std::min (sampleRate * 180.0, (double) std::numeric_limits<int>::max() / 2));
    takeBuffer.setSize (2, takeCapacity, false, true, false);
    takeSamples.store (0);
    takeChannels.store (std::min (2, std::max (1, getTotalNumInputChannels())));

    for (auto& s : slots) s.fx->prepare (sampleRate, maxBlock, 2);
    wetBuffer.setSize (2, maxBlock, false, true, false);   // alocações de buffers só aqui
    gateBuffer.setSize (2, maxBlock, false, true, false);
    gateValue = 1.0f;

    for (auto& s : slots)
    {
        s.wasOn = s.on->load() > 0.5f;
        s.wet.reset (sampleRate, 0.02);
        s.wet.setCurrentAndTargetValue (s.wasOn ? s.mix->load() : 0.0f);
    }

    masterSm.reset (sampleRate, 0.02);
    masterSm.setCurrentAndTargetValue (tc::dbToGain (P.masterGain->load()));
    wasPlaying = false;
}

void TonecraftAudioProcessor::updateEffectParams (double bpm)
{
    clean.gainDb = P.clGain->load(); clean.lowCutHz = P.clLowCut->load(); clean.lowDb = P.clLow->load();
    clean.midDb = P.clMid->load();   clean.highDb = P.clHigh->load();

    stutter.division = (int) P.stDiv->load(); stutter.repeats = (int) P.stReps->load(); stutter.gate = P.stGate->load();

    tape.driveDb = P.tpDrive->load(); tape.warmthDb = P.tpWarmth->load(); tape.toneHz = P.tpTone->load();
    tape.wow = P.tpWow->load(); tape.flutter = P.tpFlutter->load(); tape.noise = P.tpNoise->load();

    throwFx.sync = P.thSync->load() > 0.5f; throwFx.timeMs = P.thTime->load(); throwFx.division = (int) P.thDiv->load();
    throwFx.feedback = P.thFb->load(); throwFx.toneHz = P.thTone->load(); throwFx.pingPong = P.thPing->load() > 0.5f;

    doubler.width = P.dbWidth->load(); doubler.delayMs = P.dbDelay->load(); doubler.detuneCents = P.dbDetune->load();

    demon.mode = (int) P.dmMode->load(); demon.driveDb = P.dmDrive->load();
    demon.toneHz = P.dmTone->load(); demon.levelDb = P.dmLevel->load();

    reverse.division = (int) P.rvDiv->load(); reverse.feedback = P.rvFb->load();

    for (auto& s : slots) s.fx->setTempo (bpm);
}

void TonecraftAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = buffer.getNumChannels(), numSamples = buffer.getNumSamples();
    if (numSamples == 0) return;
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c) buffer.clear (c, 0, numSamples);

    const float decay = std::exp (-(float) numSamples / (0.25f * (float) std::max (1.0, currentSampleRate)));
    auto peakOf = [&]() { float m = 0.0f; for (int c = 0; c < numCh; ++c) m = std::max (m, buffer.getMagnitude (c, 0, numSamples)); return m; };

    // Transporte do host: BPM, posição (ppq) e tempo (segundos) da linha do tempo.
    double bpm = P.masterBpm->load(), ppq = 0.0, timeSec = 0.0;
    bool playing = false, timeOK = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto pp = pos->getPpqPosition()) ppq = *pp;
            playing = pos->getIsPlaying();
            if (auto t = pos->getTimeInSeconds()) { timeSec = *t; timeOK = true; }
            else if (auto pp = pos->getPpqPosition()) { timeSec = *pp * 60.0 / std::max (20.0, bpm); timeOK = true; }
        }
    const bool started = playing && ! wasPlaying;
    hostTimeSec.store (timeSec);
    hostTimeValid.store (timeOK);
    hostPlaying.store (playing);

    const unsigned int captureEpoch = captureGeneration.load (std::memory_order_acquire);
    const bool dryCapture = captureArmed.load (std::memory_order_acquire);
    // A captura é seca (ToneDraw-style); fora dela, mantém-se o processamento normal do plugin.
    if (playing && timeOK)
    {
        capture.write (buffer.getArrayOfReadPointers(), std::min (2, numCh), numSamples, timeSec, currentSampleRate);
        if (captureArmed.load (std::memory_order_acquire))
        {
            captureWriting.store (true, std::memory_order_release);
            if (captureArmed.load (std::memory_order_acquire)
                && captureGeneration.load (std::memory_order_acquire) == captureEpoch)
            {
                const int start = takeSamples.load (std::memory_order_relaxed);
                const int count = std::min (numSamples, std::max (0, takeCapacity - start));
                const int channels = std::min (2, std::max (1, getTotalNumInputChannels()));
                if (start == 0)
                {
                    takeStartSeconds.store (timeSec, std::memory_order_relaxed);
                    takeBpm.store (bpm, std::memory_order_relaxed);
                    takeChannels.store (channels, std::memory_order_relaxed);
                }
                for (int c = 0; c < channels; ++c)
                {
                    const int sourceChannel = std::min (c, numCh - 1);
                    takeBuffer.copyFrom (c, start, buffer, sourceChannel, 0, count);
                }
                takeSamples.store (start + count, std::memory_order_release);
                if (start + count >= takeCapacity) captureArmed.store (false, std::memory_order_release);
            }
            captureWriting.store (false, std::memory_order_release);
        }
    }

    inPeak.store (std::max (peakOf(), inPeak.load() * decay));
    if (dryCapture)
    {
        outPeak.store (std::max (peakOf(), outPeak.load() * decay));
        wasPlaying = playing;
        return;
    }

    // Ficheiro importado: somado à entrada antes da cadeia de efeitos.
    const bool followHost = P.flSync->load() > 0.5f;
    filePlayer.process (buffer, P.flPlay->load() > 0.5f && (! followHost || playing), P.flLoop->load() > 0.5f,
                        tc::dbToGain (P.flGain->load()), followHost && started, currentSampleRate);

    updateEffectParams (bpm);
    if (started) for (auto& s : slots) s.fx->onTransportStart (ppq);
    wasPlaying = playing;

    masterSm.setTargetValue (tc::dbToGain (P.masterGain->load()));
    const bool regionOn = P.regionOnly->load() > 0.5f && playing && timeOK && tlEnd.load() > tlStart.load() + 0.01;
    const int maxChunk = std::max (1, wetBuffer.getNumSamples());
    for (int start = 0; start < numSamples; start += maxChunk)
    {
        const int len = std::min (maxChunk, numSamples - start);
        juce::AudioBuffer<float> sub (buffer.getArrayOfWritePointers(), numCh, start, len);
        processChunk (sub, timeSec + (double) start / std::max (1.0, currentSampleRate), regionOn);
    }
    outPeak.store (std::max (peakOf(), outPeak.load() * decay));
}

void TonecraftAudioProcessor::processChunk (juce::AudioBuffer<float>& buffer, double chunkStartSec, bool regionOn)
{
    const int numCh = std::min (buffer.getNumChannels(), 2), n = buffer.getNumSamples();
    float* dry[2] = { nullptr, nullptr };
    float* wet[2] = { nullptr, nullptr };
    float* gd[2]  = { nullptr, nullptr };
    for (int c = 0; c < numCh; ++c)
    {
        dry[c] = buffer.getWritePointer (c);
        wet[c] = wetBuffer.getWritePointer (c);
        gd[c]  = gateBuffer.getWritePointer (c);
    }

    const bool needGate = regionOn || gateValue < 0.9999f;
    if (needGate) for (int c = 0; c < numCh; ++c) juce::FloatVectorOperations::copy (gd[c], dry[c], n);

    for (auto& s : slots)
    {
        const bool on = s.on->load() > 0.5f;
        s.wet.setTargetValue (on ? s.mix->load() : 0.0f);

        if (! on && ! s.wet.isSmoothing() && s.wet.getCurrentValue() <= 1.0e-5f)
        {
            s.wasOn = false;               // efeito desligado: não gasta CPU
            continue;
        }

        if (on && ! s.wasOn) { s.fx->reset(); s.wasOn = true; }

        for (int c = 0; c < numCh; ++c) juce::FloatVectorOperations::copy (wet[c], dry[c], n);
        juce::AudioBuffer<float> wetView (wetBuffer.getArrayOfWritePointers(), numCh, n);
        s.fx->process (wetView);

        for (int i = 0; i < n; ++i)
        {
            const float m = s.wet.getNextValue();
            for (int c = 0; c < numCh; ++c) dry[c][i] += m * (wet[c][i] - dry[c][i]);
        }
    }

    if (needGate)   // fora da região: sinal original; dentro: cadeia completa (fade de 10 ms)
    {
        const double rs = tlStart.load(), re = tlEnd.load(), dt = 1.0 / std::max (1.0, currentSampleRate);
        const float coef = 1.0f - std::exp (-1.0f / (0.01f * (float) currentSampleRate));
        for (int i = 0; i < n; ++i)
        {
            const double t = chunkStartSec + (double) i * dt;
            const float target = regionOn ? ((t >= rs && t < re) ? 1.0f : 0.0f) : 1.0f;
            gateValue += coef * (target - gateValue);
            for (int c = 0; c < numCh; ++c) dry[c][i] = gd[c][i] + gateValue * (dry[c][i] - gd[c][i]);
        }
    }

    for (int i = 0; i < n; ++i)
    {
        const float g = masterSm.getNextValue();
        for (int c = 0; c < numCh; ++c) dry[c][i] *= g;
    }
}

juce::AudioProcessorEditor* TonecraftAudioProcessor::createEditor() { return new TonecraftAudioProcessorEditor (*this); }

void TonecraftAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void TonecraftAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            restoreExtrasFromState();
        }
}

juce::String TonecraftAudioProcessor::loadFile (const juce::File& file)
{
    juce::String error;
    if (! filePlayer.load (file, error)) return error;
    apvts.state.setProperty ("filePath", file.getFullPathName(), nullptr);
    apvts.state.setProperty ("regionStart", 0.0, nullptr);
    apvts.state.setProperty ("regionEnd", 1.0, nullptr);
    return {};
}

void TonecraftAudioProcessor::clearFile()
{
    filePlayer.clear();
    apvts.state.removeProperty ("filePath", nullptr);
    apvts.state.removeProperty ("regionStart", nullptr);
    apvts.state.removeProperty ("regionEnd", nullptr);
}

bool TonecraftAudioProcessor::startCapture()
{
    if (renderStatus.load (std::memory_order_acquire) == 1 || takeCapacity <= 0) return false;
    stopCapture();
    renderedFile = juce::File();
    renderError.clear();
    renderStatus.store (0, std::memory_order_release);
    takeSamples.store (0, std::memory_order_relaxed);
    takeStartSeconds.store (0.0, std::memory_order_relaxed);
    clearDrawStrokes();
    captureArmed.store (true, std::memory_order_release);
    return true;
}

void TonecraftAudioProcessor::stopCapture()
{
    captureArmed.store (false, std::memory_order_release);
    captureGeneration.fetch_add (1, std::memory_order_acq_rel);
    while (captureWriting.load (std::memory_order_acquire)) std::this_thread::yield();
}

void TonecraftAudioProcessor::clearTake()
{
    if (renderStatus.load (std::memory_order_acquire) == 1) return;
    stopCapture();
    renderedFile = juce::File();
    renderError.clear();
    renderStatus.store (0, std::memory_order_release);
    takeSamples.store (0, std::memory_order_release);
    takeStartSeconds.store (0.0, std::memory_order_relaxed);
    clearDrawStrokes();
    capture.clear();
}

bool TonecraftAudioProcessor::addDrawStroke (double startSec, double endSec, int effectIndex)
{
    if (isCapturing() || getTakeSamples() <= 0 || renderStatus.load() == 1 || effectIndex < 0 || effectIndex > 6)
        return false;
    if (endSec < startSec) std::swap (startSec, endSec);
    const double start = getTakeStartSeconds();
    const double end = start + (double) getTakeSamples() / std::max (1.0, takeSampleRate);
    startSec = std::max (start, startSec);
    endSec = std::min (end, endSec);
    if (endSec - startSec < 0.005) return false;

    static const char* const ids[7][7] = {
        { "clean_mix", "clean_gain", "clean_lowcut", "clean_low", "clean_mid", "clean_high", nullptr },
        { "stutter_mix", "stutter_div", "stutter_reps", "stutter_gate", nullptr, nullptr, nullptr },
        { "tape_mix", "tape_drive", "tape_warmth", "tape_tone", "tape_wow", "tape_flutter", "tape_noise" },
        { "throw_mix", "throw_sync", "throw_time", "throw_div", "throw_fb", "throw_tone", "throw_pp" },
        { "doubler_mix", "doubler_width", "doubler_delay", "doubler_detune", nullptr, nullptr, nullptr },
        { "demon_mix", "demon_mode", "demon_drive", "demon_tone", "demon_level", nullptr, nullptr },
        { "reverse_mix", "reverse_div", "reverse_fb", nullptr, nullptr, nullptr, nullptr }
    };
    DrawStroke stroke;
    stroke.startSeconds = startSec;
    stroke.endSeconds = endSec;
    stroke.bpm = takeBpm.load (std::memory_order_relaxed);
    stroke.effectIndex = effectIndex;
    for (const char* id : ids[effectIndex])
    {
        if (id == nullptr) continue;
        if (auto* p = apvts.getRawParameterValue (id)) stroke.parameters.setProperty (id, p->load(), nullptr);
    }
    drawStrokes.push_back (std::move (stroke));
    saveDrawStrokesToState();
    return true;
}

void TonecraftAudioProcessor::clearDrawStrokes()
{
    if (renderStatus.load() == 1) return;
    drawStrokes.clear();
    saveDrawStrokesToState();
}

void TonecraftAudioProcessor::saveDrawStrokesToState()
{
    const auto old = apvts.state.getChildWithName ("DRAW_STROKES");
    if (old.isValid()) apvts.state.removeChild (old, nullptr);
    juce::ValueTree root ("DRAW_STROKES");
    for (const auto& s : drawStrokes)
    {
        juce::ValueTree node ("STROKE");
        node.setProperty ("start", s.startSeconds, nullptr);
        node.setProperty ("end", s.endSeconds, nullptr);
        node.setProperty ("bpm", s.bpm, nullptr);
        node.setProperty ("effect", s.effectIndex, nullptr);
        node.addChild (s.parameters.createCopy(), -1, nullptr);
        root.addChild (node, -1, nullptr);
    }
    apvts.state.addChild (root, -1, nullptr);
}

void TonecraftAudioProcessor::restoreDrawStrokesFromState()
{
    drawStrokes.clear();
    const auto root = apvts.state.getChildWithName ("DRAW_STROKES");
    for (int i = 0; i < root.getNumChildren(); ++i)
    {
        const auto node = root.getChild (i);
        if (node.getType() != juce::Identifier ("STROKE")) continue;
        DrawStroke s;
        s.startSeconds = (double) node.getProperty ("start", 0.0);
        s.endSeconds = (double) node.getProperty ("end", 0.0);
        s.bpm = (double) node.getProperty ("bpm", 120.0);
        s.effectIndex = (int) node.getProperty ("effect", 0);
        s.parameters = node.getChildWithName ("PARAMETERS");
        if (s.endSeconds > s.startSeconds && s.effectIndex >= 0 && s.effectIndex <= 6)
            drawStrokes.push_back (std::move (s));
    }
}

bool TonecraftAudioProcessor::startRender (const juce::File& destination)
{
    stopCapture();
    if (renderStatus.load (std::memory_order_acquire) == 1 || getTakeSamples() <= 0) return false;
    if (renderThread.joinable()) renderThread.join();
    renderStatus.store (1, std::memory_order_release);
    renderError.clear();
    renderThread = std::thread ([this, destination]
    {
        const int n = takeSamples.load (std::memory_order_acquire);
        const int channels = std::min (2, std::max (1, takeChannels.load (std::memory_order_relaxed)));
        juce::AudioBuffer<float> source (channels, n);
        for (int c = 0; c < channels; ++c) source.copyFrom (c, 0, takeBuffer, c, 0, n);
        juce::String error;
        const bool ok = tc::renderDrawTake (source, takeSampleRate, takeStartSeconds.load(), drawStrokes, destination, error);
        if (ok) renderedFile = destination;
        else renderError = error;
        renderStatus.store (ok ? 2 : 3, std::memory_order_release);
    });
    return true;
}

void TonecraftAudioProcessor::setRegion (double s, double e, bool persistState)
{
    filePlayer.setRegion (s, e);
    if (persistState)
    {
        apvts.state.setProperty ("regionStart", filePlayer.getRegionStart(), nullptr);
        apvts.state.setProperty ("regionEnd", filePlayer.getRegionEnd(), nullptr);
    }
}

void TonecraftAudioProcessor::setTimelineRegion (double s, double e, bool persistState)
{
    if (e < s) std::swap (s, e);
    tlStart.store (std::max (0.0, s));
    tlEnd.store (std::max (0.0, e));
    if (persistState)
    {
        apvts.state.setProperty ("tlStart", tlStart.load(), nullptr);
        apvts.state.setProperty ("tlEnd", tlEnd.load(), nullptr);
    }
}

void TonecraftAudioProcessor::restoreExtrasFromState()
{
    tlStart.store ((double) apvts.state.getProperty ("tlStart", 0.0));
    tlEnd.store ((double) apvts.state.getProperty ("tlEnd", 0.0));
    restoreDrawStrokesFromState();

    const juce::String path = apvts.state.getProperty ("filePath").toString();
    if (path.isEmpty()) { filePlayer.clear(); return; }

    const juce::File f (path);
    if (! f.existsAsFile()) return;                       // ficheiro movido: mantém o estado, sem áudio
    if (auto* c = filePlayer.getClip(); c != nullptr && c->path == path) return;

    juce::String error;
    if (filePlayer.load (f, error))
        filePlayer.setRegion ((double) apvts.state.getProperty ("regionStart", 0.0),
                              (double) apvts.state.getProperty ("regionEnd", 1.0));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TonecraftAudioProcessor(); }
