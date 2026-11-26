#pragma once
#include <JuceHeader.h>
#include "Params.h"
#include "SpeechRenderer.h"
#include "VoiceEngine.h"
#include "FxChain.h"
#include "Presets.h"

class PaffettiVoiceProcessor : public juce::AudioProcessor,
                               private juce::AudioProcessorValueTreeState::Listener,
                               private juce::AsyncUpdater
{
public:
    PaffettiVoiceProcessor();
    ~PaffettiVoiceProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Paffetti Voice"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override { loadPreset (index); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    juce::AudioProcessorValueTreeState apvts;

    void setPhrase (const juce::String& text);       // re-renders
    void setVoice (const juce::String& voiceName);   // re-renders
    void speakNow (const juce::String& text);        // set text, render, then audition it
    juce::String getPhrase() const;
    juce::String getVoice() const;
    juce::String getStatus() const { return renderer.getStatus(); }
    juce::String getSpokenText() const { const juce::ScopedLock sl (textLock); return spokenText; }
    juce::String getEffectiveVoice() const { const juce::ScopedLock sl (textLock); return effectiveVoice; }
    int getAccent() const { return (int) raw.accent->load(); }
    void setAccent (int a);
    bool isRendering() const { return renderer.isBusy(); }

    void loadPreset (int index);
    int getCurrentPresetIndex() const { return currentPreset; }

    float getOutputLevel() const { return outputLevel.load(); }
    float getSexyValue() const   { return sexyParam->load(); }
    std::atomic<int> previewNote { -1 };     // UI keyboard-free audition (SPEAK button)

private:
    bool requestRender();   // false = nothing new to render
    void parameterChanged (const juce::String& id, float) override;
    void handleAsyncUpdate() override { requestRender(); }
    void acceptPendingPhrase();
    void handleMidi (const juce::MidiMessage& m, int samplePos = 0);
    void renderVoices (float* dest, int start, int num);
    VoiceSettings makeVoiceSettings() const;

    SpeechRenderer renderer;
    std::atomic<PhraseData*> pendingPhrase { nullptr };
    std::atomic<PhraseData*> retiredPhrase { nullptr };
    PhraseData* currentPhrase = nullptr;    // audio thread only

    mutable juce::CriticalSection textLock;
    juce::String phraseText { "Feel the music" };
    juce::String voiceName;
    juce::String spokenText, lastRenderKey, effectiveVoice;

    static constexpr int numVoices = 12;
    std::array<PsolaVoice, numVoices> voices;
    VocoderLayout vocLayout;
    FxChain fx;
    VoiceSettings blockSettings;
    uint64_t noteCounter = 0;
    bool sustain = false;
    std::array<bool, 128> sustainedNotes {};
    float bendSemis = 0.0f;
    int previewPlaying = -1;
    double hostBpm = 120.0, hostPpq = 0.0;
    bool hostPlaying = false;
    bool previewForcesOriginal = false;

    std::vector<float> voiceBus, scratchR;
    std::atomic<bool> previewAfterRender { false };
    double currentRate = 0.0;
    std::atomic<double> hostRate { 44100.0 };
    std::atomic<float> outputLevel { 0.0f };
    int currentPreset = 0;

    struct Raw
    {
        std::atomic<float> *sexy, *speed, *pitch, *formant, *intonation, *breath, *robot, *carrier,
                           *lofi, *ring, *ringHz, *metal, *reverb, *size, *delay, *feedback, *delayTime,
                           *attack, *release, *volume, *pitchMode, *trigger, *loop,
                           *syncMode, *syncLength, *syncGrid, *quantize, *accent, *gender;
    } raw {};
    std::atomic<float>* sexyParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PaffettiVoiceProcessor)
};
