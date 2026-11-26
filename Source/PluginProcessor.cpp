#include "PluginProcessor.h"
#include "PluginEditor.h"

PaffettiVoiceProcessor::PaffettiVoiceProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
    auto g = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    raw.sexy = g (ParamID::sexy);           raw.speed = g (ParamID::speed);
    raw.pitch = g (ParamID::pitch);         raw.formant = g (ParamID::formant);
    raw.intonation = g (ParamID::intonation); raw.breath = g (ParamID::breath);
    raw.robot = g (ParamID::robot);         raw.carrier = g (ParamID::carrier);
    raw.lofi = g (ParamID::lofi);           raw.ring = g (ParamID::ring);
    raw.ringHz = g (ParamID::ringHz);       raw.metal = g (ParamID::metal);
    raw.reverb = g (ParamID::reverb);       raw.size = g (ParamID::size);
    raw.delay = g (ParamID::delay);         raw.feedback = g (ParamID::feedback);
    raw.delayTime = g (ParamID::delayTime); raw.attack = g (ParamID::attack);
    raw.release = g (ParamID::release);     raw.volume = g (ParamID::volume);
    raw.pitchMode = g (ParamID::pitchMode); raw.trigger = g (ParamID::trigger);
    raw.loop = g (ParamID::loop);
    raw.syncMode = g (ParamID::syncMode);   raw.syncLength = g (ParamID::syncLength);
    raw.syncGrid = g (ParamID::syncGrid);   raw.quantize = g (ParamID::quantize);
    raw.accent = g (ParamID::accent);       raw.gender = g (ParamID::gender);
    sexyParam = raw.sexy;

    renderer.setResultCallback ([this] (PhraseData* phrase)
    {
        if (auto* old = pendingPhrase.exchange (phrase)) delete old; // never seen by audio
    });
    renderer.housekeeping = [this]
    {
        if (auto* r = retiredPhrase.exchange (nullptr)) delete r;
    };

    apvts.addParameterListener (ParamID::accent, this);
    apvts.addParameterListener (ParamID::gender, this);

    // Default voice: first factory preset's voice
    voiceName = SpeechRenderer::resolveVoice (getFactoryPresets().front().voices);
    loadPreset (0);
}

PaffettiVoiceProcessor::~PaffettiVoiceProcessor()
{
    apvts.removeParameterListener (ParamID::accent, this);
    apvts.removeParameterListener (ParamID::gender, this);
    cancelPendingUpdate();
    renderer.setResultCallback (nullptr);
    renderer.housekeeping = nullptr;
    delete pendingPhrase.exchange (nullptr);
    delete retiredPhrase.exchange (nullptr);
    delete currentPhrase;
    currentPhrase = nullptr;
}

bool PaffettiVoiceProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void PaffettiVoiceProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const bool rateChanged = std::abs (sampleRate - currentRate) > 0.5;
    currentRate = sampleRate;
    hostRate = sampleRate;

    vocLayout.prepare (sampleRate);
    for (int i = 0; i < numVoices; ++i) voices[(size_t) i].prepare (sampleRate, 0x1234u + (uint32_t) i * 7919u);
    fx.prepare (sampleRate, samplesPerBlock);
    voiceBus.assign ((size_t) samplesPerBlock, 0.0f);
    scratchR.assign ((size_t) samplesPerBlock, 0.0f);

    if (rateChanged || currentPhrase == nullptr || std::abs (currentPhrase->sampleRate - sampleRate) > 0.5)
        requestRender();
}

//==============================================================================
bool PaffettiVoiceProcessor::requestRender()
{
    const int accent = (int) raw.accent->load();
    const bool male  = raw.gender->load() > 0.5f;
    juce::String t, v;
    {
        const juce::ScopedLock sl (textLock);
        t = phraseText; v = voiceName;
    }

    if (! Accents::usesChosenVoice (accent))
    {
        // accent voice, falling back to the other gender when that one isn't installed
        v = SpeechRenderer::resolveVoice (Accents::voicePreferences (accent, male) + ";"
                                          + Accents::voicePreferences (accent, ! male));
    }
    if (Accents::usesPatois (accent) && ! SpeechRenderer::containsJapanese (t))
        t = Patois::convert (t);

    const juce::String key = v + "|" + t + "|" + juce::String (hostRate.load());
    {
        const juce::ScopedLock sl (textLock);
        spokenText = t;
        effectiveVoice = v;
        if (key == lastRenderKey) return false;   // already rendered / rendering exactly this
        lastRenderKey = key;
    }
    renderer.requestRender (t, v, hostRate.load());
    return true;
}

void PaffettiVoiceProcessor::parameterChanged (const juce::String&, float)
{
    triggerAsyncUpdate();   // accent / gender changed: re-render on the message thread
}

void PaffettiVoiceProcessor::setAccent (int a)
{
    if (auto* p = apvts.getParameter (ParamID::accent))
        p->setValueNotifyingHost (p->convertTo0to1 ((float) a));
}

void PaffettiVoiceProcessor::setPhrase (const juce::String& text)
{
    {
        const juce::ScopedLock sl (textLock);
        phraseText = text;
    }
    requestRender();
}

void PaffettiVoiceProcessor::setVoice (const juce::String& v)
{
    {
        const juce::ScopedLock sl (textLock);
        if (voiceName == v) return;
        voiceName = v;
    }
    requestRender();
}

void PaffettiVoiceProcessor::speakNow (const juce::String& text)
{
    {
        const juce::ScopedLock sl (textLock);
        phraseText = text;
    }
    // a failed render (missing voice...) must be retried on the next SPEAK
    if (! renderer.isBusy() && ! renderer.getStatus().startsWith ("Ready"))
    {
        const juce::ScopedLock sl (textLock);
        lastRenderKey.clear();
    }
    if (requestRender() || renderer.isBusy())
        previewAfterRender = true;
    else
        previewNote = 60;   // same phrase already loaded: just say it
}

juce::String PaffettiVoiceProcessor::getPhrase() const { const juce::ScopedLock sl (textLock); return phraseText; }
juce::String PaffettiVoiceProcessor::getVoice() const  { const juce::ScopedLock sl (textLock); return voiceName; }

//==============================================================================
int PaffettiVoiceProcessor::getNumPrograms() { return (int) getFactoryPresets().size(); }

const juce::String PaffettiVoiceProcessor::getProgramName (int index)
{
    const auto& ps = getFactoryPresets();
    if (index < 0 || index >= (int) ps.size()) return {};
    return juce::String (ps[(size_t) index].category) + " - " + ps[(size_t) index].name;
}

void PaffettiVoiceProcessor::loadPreset (int index)
{
    const auto& ps = getFactoryPresets();
    if (index < 0 || index >= (int) ps.size()) return;
    currentPreset = index;
    const auto& pr = ps[(size_t) index];

    // reset every parameter to default, then apply the preset values
    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            rp->setValueNotifyingHost (rp->getDefaultValue());

    for (auto& kv : pr.values)
        if (auto* rp = apvts.getParameter (kv.first))
            rp->setValueNotifyingHost (rp->convertTo0to1 (kv.second));

    setVoice (SpeechRenderer::resolveVoice (pr.voices));
}

//==============================================================================
VoiceSettings PaffettiVoiceProcessor::makeVoiceSettings() const
{
    VoiceSettings s;
    const float sexy = raw.sexy->load();

    s.pitchMode  = (int) raw.pitchMode->load();
    s.speed      = raw.speed->load() * (1.0f - 0.15f * sexy);
    s.transpose  = raw.pitch->load() - (s.pitchMode == 1 ? 2.0f * sexy : 0.0f);
    const float formantSemis = raw.formant->load() - 0.4f * sexy;
    s.formantRatio = std::pow (2.0f, formantSemis / 12.0f);
    s.intonation = raw.intonation->load();
    s.breath     = juce::jlimit (0.0f, 1.0f, raw.breath->load() + 0.25f * sexy);
    s.robot      = raw.robot->load();
    s.carrierShape = raw.carrier->load();
    s.vocRelease = 0.02f + 0.06f * sexy;
    s.attack     = raw.attack->load() * 0.001f + 0.015f * sexy;
    s.release    = raw.release->load() * 0.001f;
    s.loop       = raw.loop->load() > 0.5f;
    s.bend       = bendSemis;
    s.inhale     = sexy > 0.35f ? (sexy - 0.35f) / 0.65f : 0.0f;

    s.syncMode   = (int) raw.syncMode->load();
    s.syncBeats  = syncLengthBeats ((int) raw.syncLength->load());
    s.gridBeats  = syncGridBeats ((int) raw.syncGrid->load());
    s.samplesPerBeat = getSampleRate() * 60.0 / juce::jmax (30.0, hostBpm);
    s.ppqBlockStart  = hostPpq;
    s.hostPlaying    = hostPlaying;
    return s;
}

void PaffettiVoiceProcessor::acceptPendingPhrase()
{
    // Swap in a freshly rendered phrase only when the previous retired one was collected
    if (retiredPhrase.load() != nullptr) return;
    if (auto* fresh = pendingPhrase.exchange (nullptr))
    {
        for (auto& v : voices) v.kill();
        retiredPhrase.store (currentPhrase);
        currentPhrase = fresh;
        if (previewAfterRender.exchange (false)) previewNote = 60;
    }
}

void PaffettiVoiceProcessor::handleMidi (const juce::MidiMessage& m, int samplePos)
{
    if (m.isNoteOn())
    {
        const int note = m.getNoteNumber();
        const bool cont = raw.trigger->load() > 0.5f;

        // phrase position for "Continue" mode: follow the most recent sounding voice
        double startTime = 0.0;
        if (cont)
        {
            const PsolaVoice* newest = nullptr;
            for (auto& v : voices)
                if (v.isActive() && (newest == nullptr || v.getAge() > newest->getAge())) newest = &v;
            if (newest != nullptr) startTime = newest->getSrcTime();
        }

        // pick a voice: same note > free > oldest released > oldest
        PsolaVoice* target = nullptr;
        for (auto& v : voices) if (v.isActive() && v.getNote() == note) { target = &v; break; }
        if (target == nullptr) for (auto& v : voices) if (! v.isActive()) { target = &v; break; }
        if (target == nullptr)
            for (auto& v : voices)
                if (! v.isHeld() && (target == nullptr || v.getAge() < target->getAge())) target = &v;
        if (target == nullptr)
            for (auto& v : voices)
                if (target == nullptr || v.getAge() < target->getAge()) target = &v;

        // Quantize: wait for the next grid line of the song (only while Live is playing)
        int delay = 0;
        const double q = quantizeBeats ((int) raw.quantize->load());
        if (q > 0.0 && hostPlaying && blockSettings.syncMode != 3)
        {
            const double spb = blockSettings.samplesPerBeat;
            const double ppqNow = hostPpq + (double) samplePos / spb;
            double next = std::ceil (ppqNow / q - 1.0e-4) * q;
            delay = (int) std::round ((next - ppqNow) * spb);
            if (delay < (int) (getSampleRate() * 0.002)) delay = 0;
        }

        sustainedNotes[(size_t) note] = false;
        target->start (note, m.getFloatVelocity(), startTime, ++noteCounter, vocLayout, blockSettings.inhale, delay);
    }
    else if (m.isNoteOff())
    {
        const int note = m.getNoteNumber();
        if (sustain) { sustainedNotes[(size_t) note] = true; return; }
        for (auto& v : voices) if (v.isActive() && v.isHeld() && v.getNote() == note) v.stop();
    }
    else if (m.isSustainPedalOn())  sustain = true;
    else if (m.isSustainPedalOff())
    {
        sustain = false;
        for (int n = 0; n < 128; ++n)
            if (sustainedNotes[(size_t) n])
            {
                sustainedNotes[(size_t) n] = false;
                for (auto& v : voices) if (v.isActive() && v.isHeld() && v.getNote() == n) v.stop();
            }
    }
    else if (m.isPitchWheel())
    {
        bendSemis = (float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f;
        blockSettings.bend = bendSemis;
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        for (auto& v : voices) v.stop();
    }
}

void PaffettiVoiceProcessor::renderVoices (float* dest, int start, int num)
{
    if (num <= 0 || currentPhrase == nullptr) return;
    for (auto& v : voices)
        if (v.isActive()) v.render (dest + start, num, *currentPhrase, blockSettings, vocLayout, start);
}

void PaffettiVoiceProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    if ((int) voiceBus.size() < n) { voiceBus.resize ((size_t) n); scratchR.resize ((size_t) n); } // safety
    std::fill (voiceBus.begin(), voiceBus.begin() + n, 0.0f);

    acceptPendingPhrase();

    hostPlaying = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) hostBpm = juce::jlimit (30.0, 300.0, *b);
            if (auto q = pos->getPpqPosition()) hostPpq = *q;
            hostPlaying = pos->getIsPlaying();
        }
    blockSettings = makeVoiceSettings();

    // SPEAK button preview
    const int pv = previewNote.exchange (-1);
    if (pv >= 0) previewForcesOriginal = true;
    if (previewForcesOriginal) blockSettings.pitchMode = 1;
    if (pv >= 0)
    {
        if (previewPlaying >= 0)
            for (auto& v : voices) if (v.getNote() == previewPlaying) v.stop();
        previewPlaying = pv;
        handleMidi (juce::MidiMessage::noteOn (1, pv, 0.85f));
    }
    if (! midi.isEmpty()) previewForcesOriginal = false;

    int pos = 0;
    for (const auto meta : midi)
    {
        const int when = juce::jlimit (0, n, meta.samplePosition);
        renderVoices (voiceBus.data(), pos, when - pos);
        pos = when;
        handleMidi (meta.getMessage(), when);
    }
    renderVoices (voiceBus.data(), pos, n - pos);

    // headroom for chords
    for (int i = 0; i < n; ++i) voiceBus[(size_t) i] *= 0.5f;

    // FX
    FxSettings fs;
    fs.sexy = raw.sexy->load();
    fs.lofi = raw.lofi->load();
    fs.ring = raw.ring->load();
    fs.ringHz = raw.ringHz->load();
    fs.metal = raw.metal->load();
    fs.reverb = raw.reverb->load();
    fs.size = raw.size->load();
    fs.delay = raw.delay->load();
    fs.feedback = raw.feedback->load();
    fs.volumeDb = raw.volume->load();

    const double bpm = hostBpm;
    const int dt = (int) raw.delayTime->load();
    fs.delaySeconds = delayTimeBeats (dt) * 60.0 / bpm;

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    if (R != nullptr)
        fx.process (voiceBus.data(), L, R, n, fs);
    else
    {
        fx.process (voiceBus.data(), L, scratchR.data(), n, fs);
        for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + scratchR[(size_t) i]);
    }

    outputLevel = fx.getLevel();
}

//==============================================================================
juce::AudioProcessorEditor* PaffettiVoiceProcessor::createEditor()
{
    return new PaffettiVoiceEditor (*this);
}

void PaffettiVoiceProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("phrase", getPhrase(), nullptr);
    state.setProperty ("voice", getVoice(), nullptr);
    state.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void PaffettiVoiceProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (! state.isValid() || ! state.hasType (apvts.state.getType())) return;
        apvts.replaceState (state);
        currentPreset = (int) state.getProperty ("preset", 0);
        {
            const juce::ScopedLock sl (textLock);
            phraseText = state.getProperty ("phrase", phraseText).toString();
            const auto saved = state.getProperty ("voice", voiceName).toString();
            voiceName = SpeechRenderer::resolveVoice (saved);
        }
        requestRender();
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PaffettiVoiceProcessor();
}
