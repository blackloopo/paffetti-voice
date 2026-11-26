#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <vector>

//==============================================================================
// A rendered + analysed phrase, at the host sample rate.
struct PhraseData
{
    std::vector<float> audio;          // mono, normalised
    double sampleRate = 44100.0;

    // pitch marks (TD-PSOLA analysis)
    std::vector<int>     markPos;
    std::vector<float>   markPeriod;   // samples
    std::vector<float>   markF0;       // Hz (0 when unvoiced)
    std::vector<uint8_t> markVoiced;

    float medianF0 = 200.0f;

    // words / syllables (for the Word Grid sync mode)
    std::vector<int> chunkStart, chunkEnd;
    juce::String voiceName, text;

    int numSamples() const { return (int) audio.size(); }
};

//==============================================================================
struct TtsVoice
{
    juce::String name;     // exact name to pass to `say -v`
    juce::String locale;   // e.g. en_GB, it_IT
};

//==============================================================================
// Offline pitch analysis + pitch-mark placement (public so it can be unit tested)
namespace PhraseAnalysis
{
    void analyse (PhraseData& p);
    void trimAndNormalise (std::vector<float>& audio, double sr);
    std::vector<float> resample (const std::vector<float>& in, double inRate, double outRate);
}

//==============================================================================
// Background thread: renders text with the macOS speech engine (`say`),
// resamples to host rate, analyses, hands the result to a callback.
class SpeechRenderer : private juce::Thread
{
public:
    using ResultCallback = std::function<void (PhraseData*)>; // takes ownership

    SpeechRenderer();
    ~SpeechRenderer() override;

    void setResultCallback (ResultCallback cb) { callback = std::move (cb); }

    void requestRender (const juce::String& text, const juce::String& voice, double hostRate);

    // Status for the UI
    juce::String getStatus() const;
    bool isBusy() const { return busy.load(); }

    // Voice list (queried once with `say -v ?`)
    static const juce::Array<TtsVoice>& getVoices();
    static juce::String resolveVoice (const juce::String& preferenceList); // "Serena;Kate;en_GB"
    static bool containsJapanese (const juce::String& text);
    static juce::String localeOf (const juce::String& voiceName);

    // Called periodically to free retired phrases on a non-audio thread
    std::function<void()> housekeeping;

private:
    void run() override;
    void setStatus (const juce::String& s);
    PhraseData* renderNow (const juce::String& text, const juce::String& voice, double hostRate);

    juce::CriticalSection lock;
    juce::String pendingText, pendingVoice;
    double pendingRate = 44100.0;
    bool hasJob = false;
    juce::WaitableEvent wake;

    mutable juce::CriticalSection statusLock;
    juce::String status { "Type a phrase and press SPEAK" };
    std::atomic<bool> busy { false };

    ResultCallback callback;
};
