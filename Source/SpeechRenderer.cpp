#include "SpeechRenderer.h"
#include "SapiTts.h"
#include <cmath>
#include <numeric>

//==============================================================================
// Analysis
//==============================================================================
namespace PhraseAnalysis
{

std::vector<float> resample (const std::vector<float>& in, double inRate, double outRate)
{
    if (in.empty()) return {};
    if (std::abs (inRate - outRate) < 0.5) return in;

    const double ratio = inRate / outRate;
    const int outLen = (int) std::floor ((double) in.size() / ratio);
    std::vector<float> out ((size_t) juce::jmax (1, outLen), 0.0f);

    // Pad the input so the interpolator can read past the end
    std::vector<float> padded (in);
    padded.resize (in.size() + 16, 0.0f);

    juce::LagrangeInterpolator interp;
    interp.reset();
    interp.process (ratio, padded.data(), out.data(), (int) out.size());
    return out;
}

void trimAndNormalise (std::vector<float>& audio, double sr)
{
    if (audio.empty()) return;

    float peak = 0.0f;
    for (auto s : audio) peak = std::max (peak, std::abs (s));
    if (peak < 1.0e-6f) return;

    const float thresh = peak * 0.01f; // -40 dB
    int start = 0, end = (int) audio.size() - 1;
    while (start < end && std::abs (audio[(size_t) start]) < thresh) ++start;
    while (end > start && std::abs (audio[(size_t) end]) < thresh) --end;

    const int pre  = (int) (sr * 0.004);
    const int post = (int) (sr * 0.060);
    start = std::max (0, start - pre);
    end   = std::min ((int) audio.size() - 1, end + post);

    std::vector<float> trimmed (audio.begin() + start, audio.begin() + end + 1);

    const float g = 0.89f / peak;
    for (auto& s : trimmed) s *= g;

    // tiny fades
    const int fade = std::min ((int) trimmed.size() / 2, (int) (sr * 0.003));
    for (int i = 0; i < fade; ++i)
    {
        const float w = (float) i / (float) fade;
        trimmed[(size_t) i] *= w;
        trimmed[trimmed.size() - 1 - (size_t) i] *= w;
    }
    audio.swap (trimmed);
}

namespace
{
    // YIN on a decimated copy. Returns f0 per hop (0 = unvoiced).
    std::vector<float> yinTrack (const std::vector<float>& x, double sr, int hop, float& medianOut)
    {
        const int dec = std::max (1, (int) std::round (sr / 16000.0));
        const double dsr = sr / dec;

        // boxcar-lowpassed decimation
        std::vector<float> d (x.size() / (size_t) dec + 1, 0.0f);
        for (size_t i = 0; i < d.size(); ++i)
        {
            float acc = 0.0f; int n = 0;
            for (int k = 0; k < dec; ++k)
            {
                const size_t idx = i * (size_t) dec + (size_t) k;
                if (idx < x.size()) { acc += x[idx]; ++n; }
            }
            d[i] = n > 0 ? acc / (float) n : 0.0f;
        }

        const int tauMin = (int) (dsr / 700.0);
        const int tauMax = (int) (dsr / 60.0);
        const int W      = tauMax;
        const int numFrames = (int) (x.size() / (size_t) hop) + 1;

        float peak = 0.0f;
        for (auto s : x) peak = std::max (peak, std::abs (s));
        const float energyGate = peak * 0.02f;

        std::vector<float> f0 ((size_t) numFrames, 0.0f);
        std::vector<float> diff ((size_t) tauMax + 2, 0.0f);

        for (int fr = 0; fr < numFrames; ++fr)
        {
            const int centre = fr * hop / dec;
            const int t0 = centre - W / 2;
            if (t0 < 0 || t0 + W + tauMax >= (int) d.size()) continue;

            // energy gate
            float rms = 0.0f;
            for (int j = 0; j < W; ++j) rms += d[(size_t) (t0 + j)] * d[(size_t) (t0 + j)];
            rms = std::sqrt (rms / (float) W);
            if (rms < energyGate * 0.35f) continue;

            for (int tau = 1; tau <= tauMax; ++tau)
            {
                float s = 0.0f;
                const float* a = d.data() + t0;
                const float* b = a + tau;
                for (int j = 0; j < W; ++j) { const float v = a[j] - b[j]; s += v * v; }
                diff[(size_t) tau] = s;
            }

            // cumulative mean normalised difference
            float running = 0.0f;
            diff[0] = 1.0f;
            for (int tau = 1; tau <= tauMax; ++tau)
            {
                running += diff[(size_t) tau];
                diff[(size_t) tau] = running > 0.0f ? diff[(size_t) tau] * (float) tau / running : 1.0f;
            }

            int best = -1;
            for (int tau = tauMin; tau < tauMax; ++tau)
            {
                if (diff[(size_t) tau] < 0.15f)
                {
                    while (tau + 1 < tauMax && diff[(size_t) tau + 1] < diff[(size_t) tau]) ++tau;
                    best = tau;
                    break;
                }
            }
            if (best < 0) continue;

            // parabolic interpolation
            float tauF = (float) best;
            if (best > 1 && best < tauMax)
            {
                const float s0 = diff[(size_t) best - 1], s1 = diff[(size_t) best], s2 = diff[(size_t) best + 1];
                const float den = s0 + s2 - 2.0f * s1;
                if (std::abs (den) > 1.0e-9f) tauF += 0.5f * (s0 - s2) / den;
            }
            f0[(size_t) fr] = (float) (dsr / tauF);
        }

        // median filter (5) on voiced frames, kill isolated voiced frames
        std::vector<float> out (f0);
        for (int i = 0; i < numFrames; ++i)
        {
            if (f0[(size_t) i] <= 0.0f) continue;
            float win[5]; int n = 0;
            for (int k = -2; k <= 2; ++k)
            {
                const int j = i + k;
                if (j >= 0 && j < numFrames && f0[(size_t) j] > 0.0f) win[n++] = f0[(size_t) j];
            }
            if (n < 2) { out[(size_t) i] = 0.0f; continue; }
            std::sort (win, win + n);
            out[(size_t) i] = win[n / 2];
        }

        std::vector<float> voiced;
        for (auto v : out) if (v > 0.0f) voiced.push_back (v);
        if (! voiced.empty())
        {
            std::nth_element (voiced.begin(), voiced.begin() + (long) voiced.size() / 2, voiced.end());
            medianOut = voiced[voiced.size() / 2];
        }
        else medianOut = 200.0f;

        return out;
    }
}

static void findChunks (PhraseData& p)
{
    p.chunkStart.clear(); p.chunkEnd.clear();
    const auto& x = p.audio;
    const int N = (int) x.size();
    const double sr = p.sampleRate;
    const int hop = std::max (1, (int) (sr * 0.005));
    const int win = (int) (sr * 0.020);
    const int F = N / hop;
    if (F < 4) { p.chunkStart.push_back (0); p.chunkEnd.push_back (N); return; }

    std::vector<float> E ((size_t) F, 0.0f);
    float mx = 0.0f;
    for (int f = 0; f < F; ++f)
    {
        double acc = 0; int n = 0;
        for (int i = f * hop - win / 2; i < f * hop + win / 2; ++i)
            if (i >= 0 && i < N) { acc += x[(size_t) i] * x[(size_t) i]; ++n; }
        E[(size_t) f] = n ? (float) std::sqrt (acc / n) : 0.0f;
    }
    // smooth ~25 ms
    std::vector<float> S (E);
    for (int f = 0; f < F; ++f)
    {
        float a = 0; int n = 0;
        for (int k = -2; k <= 2; ++k) if (f + k >= 0 && f + k < F) { a += E[(size_t) (f + k)]; ++n; }
        S[(size_t) f] = a / (float) n;
        mx = std::max (mx, S[(size_t) f]);
    }
    if (mx <= 0.0f) { p.chunkStart.push_back (0); p.chunkEnd.push_back (N); return; }

    const float gapTh = mx * 0.06f;
    const int minFrames = (int) (0.09 * sr / hop);
    std::vector<int> onsets;
    int f = 0;
    while (f < F && S[(size_t) f] < gapTh) ++f;
    if (f >= F) { p.chunkStart.push_back (0); p.chunkEnd.push_back (N); return; }
    onsets.push_back (f);

    float pk = S[(size_t) f], vl = 1e9f; int vlIdx = f;
    for (++f; f < F; ++f)
    {
        const float v = S[(size_t) f];
        if (v > pk && vl > 1e8f) pk = v;
        if (v < pk * 0.98f && v < vl) { vl = v; vlIdx = f; }
        const bool deepValley = vl < 0.45f * pk || vl < gapTh;
        if (vl < 1e8f && deepValley && v > std::max (gapTh * 1.5f, vl * 2.2f) && vlIdx - onsets.back() >= minFrames)
        {
            // start of the next syllable: just after the valley
            int on = vlIdx;
            if (vl < gapTh) { on = vlIdx; while (on < f && S[(size_t) on] < gapTh) ++on; }
            onsets.push_back (on);
            pk = v; vl = 1e9f;
        }
        else if (vl < 1e8f && v > pk) { pk = v; vl = 1e9f; }
    }

    const int pre = (int) (sr * 0.006);
    for (size_t c = 0; c < onsets.size(); ++c)
    {
        const int a = std::max (0, onsets[c] * hop - pre);
        const int bLimit = c + 1 < onsets.size() ? onsets[c + 1] : F;
        int last = onsets[c];
        for (int k = onsets[c]; k < bLimit; ++k) if (S[(size_t) k] >= gapTh) last = k;
        const int b = std::min (N, (last + 2) * hop);
        if (b > a) { p.chunkStart.push_back (a); p.chunkEnd.push_back (b); }
    }
    if (p.chunkStart.empty()) { p.chunkStart.push_back (0); p.chunkEnd.push_back (N); }
}

void analyse (PhraseData& p)
{
    findChunks (p);
    p.markPos.clear(); p.markPeriod.clear(); p.markF0.clear(); p.markVoiced.clear();
    const auto& x = p.audio;
    const int N = (int) x.size();
    if (N < 64) return;

    const double sr = p.sampleRate;
    const int hop = std::max (1, (int) (sr * 0.005));
    float median = 200.0f;
    const auto f0 = yinTrack (x, sr, hop, median);
    p.medianF0 = median;

    auto f0At = [&] (int sample) -> float
    {
        const int fr = juce::jlimit (0, (int) f0.size() - 1, sample / hop);
        return f0[(size_t) fr];
    };

    const float unvoicedPeriod = (float) (sr * 0.006);
    int t = 0;
    int prevMark = -1;
    bool prevVoiced = false;
    float polarity = 1.0f;

    while (t < N)
    {
        const float f = f0At (t);
        if (f > 0.0f)
        {
            const float P = (float) sr / f;
            int mark;
            if (prevVoiced && prevMark >= 0)
            {
                const int lo = prevMark + (int) (0.75f * P);
                const int hi = std::min (N - 1, prevMark + (int) (1.25f * P));
                if (lo >= N) break;
                mark = lo; float best = -1.0e9f;
                for (int i = lo; i <= hi; ++i)
                    if (polarity * x[(size_t) i] > best) { best = polarity * x[(size_t) i]; mark = i; }
            }
            else
            {
                const int hi = std::min (N - 1, t + (int) P);
                mark = t; float best = -1.0f;
                for (int i = t; i <= hi; ++i)
                    if (std::abs (x[(size_t) i]) > best) { best = std::abs (x[(size_t) i]); mark = i; }
                polarity = x[(size_t) mark] >= 0.0f ? 1.0f : -1.0f;
            }

            if (prevMark >= 0 && mark <= prevMark + (int) (0.5f * P))
                mark = prevMark + (int) P;
            if (mark >= N) break;

            p.markPos.push_back (mark);
            p.markPeriod.push_back (P);
            p.markF0.push_back (f);
            p.markVoiced.push_back (1);
            prevMark = mark; prevVoiced = true;
            t = mark + 1;
        }
        else
        {
            const int mark = (prevMark >= 0 && ! prevVoiced) ? prevMark + (int) unvoicedPeriod
                                                              : std::max (t, prevMark + 1);
            if (mark >= N) break;
            p.markPos.push_back (mark);
            p.markPeriod.push_back (unvoicedPeriod);
            p.markF0.push_back (0.0f);
            p.markVoiced.push_back (0);
            prevMark = mark; prevVoiced = false;
            t = mark + 1;
        }
    }
}

} // namespace PhraseAnalysis

//==============================================================================
// Voices
//==============================================================================
static juce::Array<TtsVoice> queryVoices()
{
    juce::Array<TtsVoice> result;
    if (SapiTts::available())
    {
        for (auto& v : SapiTts::listVoices())
            result.add ({ juce::String (juce::CharPointer_UTF8 (v.name.c_str())), juce::String (v.locale) });
        return result;
    }
    if (! juce::File ("/usr/bin/say").existsAsFile()) return result;
    juce::ChildProcess proc;
    if (proc.start (juce::StringArray { "/usr/bin/say", "-v", "?" }))
    {
        const auto out = proc.readAllProcessOutput();
        juce::StringArray lines;
        lines.addLines (out);
        for (auto line : lines)
        {
            auto left = line.upToFirstOccurrenceOf ("#", false, false).trimEnd();
            if (left.isEmpty()) continue;
            const int lastSpace = left.lastIndexOfChar (' ');
            if (lastSpace <= 0) continue;
            auto locale = left.substring (lastSpace + 1).trim();
            auto name   = left.substring (0, lastSpace).trim();
            if (name.isEmpty() || ! (locale.containsChar ('_') || locale.containsChar ('-'))) continue;
            result.add ({ name, locale });
        }
    }
    return result;
}

const juce::Array<TtsVoice>& SpeechRenderer::getVoices()
{
    static const juce::Array<TtsVoice> voices = queryVoices();
    return voices;
}

juce::String SpeechRenderer::resolveVoice (const juce::String& preferenceList)
{
    const auto& voices = getVoices();
    if (voices.isEmpty())
    {
        // Not on macOS / list failed: pass the first preference through
        return preferenceList.upToFirstOccurrenceOf (";", false, false).trim();
    }

    juce::StringArray prefs;
    prefs.addTokens (preferenceList, ";", "");
    prefs.trim();
    prefs.removeEmptyStrings();

    for (auto& p : prefs)
    {
        const bool isLocale = p.length() <= 5 && p.containsChar ('_');
        if (isLocale)
        {
            for (auto& v : voices)
                if (v.locale.startsWithIgnoreCase (p)) return v.name;
            continue;
        }
        // "Name@xx_YY": that name only in that language (same names exist on Mac and Windows)
        juce::String onlyLocale;
        if (p.containsChar ('@')) { onlyLocale = p.fromFirstOccurrenceOf ("@", false, false); p = p.upToFirstOccurrenceOf ("@", false, false); }
        auto localeOk = [&] (const TtsVoice& v) { return onlyLocale.isEmpty() || v.locale.startsWithIgnoreCase (onlyLocale); };
        // Prefer the best-quality version of a named voice
        for (auto suffix : { " (Premium)", " (Enhanced)", "" })
            for (auto& v : voices)
                if (localeOk (v) && v.name.equalsIgnoreCase (p + suffix)) return v.name;
        for (auto& v : voices)
            if (localeOk (v) && v.name.startsWithIgnoreCase (p + " (")) return v.name;
    }

    for (auto& v : voices) if (v.locale == "en_GB") return v.name;
    for (auto& v : voices) if (v.locale == "en_US") return v.name;
    return voices.getFirst().name;
}

bool SpeechRenderer::containsJapanese (const juce::String& text)
{
    for (auto c : text)
    {
        const auto u = (juce::uint32) c;
        if ((u >= 0x3040 && u <= 0x30FF)     // hiragana + katakana
         || (u >= 0x31F0 && u <= 0x31FF)     // katakana extensions
         || (u >= 0x4E00 && u <= 0x9FFF)     // kanji
         || (u >= 0x3400 && u <= 0x4DBF)     // kanji ext. A
         || (u >= 0xFF66 && u <= 0xFF9F))    // half-width katakana
            return true;
    }
    return false;
}

juce::String SpeechRenderer::localeOf (const juce::String& voiceName)
{
    for (auto& v : getVoices()) if (v.name == voiceName) return v.locale;
    return {};
}

//==============================================================================
// Renderer thread
//==============================================================================
SpeechRenderer::SpeechRenderer() : juce::Thread ("Paffetti Voice Renderer")
{
    startThread();
}

SpeechRenderer::~SpeechRenderer()
{
    signalThreadShouldExit();
    wake.signal();
    stopThread (8000);
}

void SpeechRenderer::requestRender (const juce::String& text, const juce::String& voice, double hostRate)
{
    {
        const juce::ScopedLock sl (lock);
        pendingText = text;
        pendingVoice = voice;
        pendingRate = hostRate;
        hasJob = true;
    }
    wake.signal();
}

juce::String SpeechRenderer::getStatus() const
{
    const juce::ScopedLock sl (statusLock);
    return status;
}

void SpeechRenderer::setStatus (const juce::String& s)
{
    const juce::ScopedLock sl (statusLock);
    status = s;
}

void SpeechRenderer::run()
{
    while (! threadShouldExit())
    {
        wake.wait (250);
        if (housekeeping) housekeeping();
        if (threadShouldExit()) break;

        juce::String text, voice;
        double rate = 44100.0;
        {
            const juce::ScopedLock sl (lock);
            if (! hasJob) continue;
            text = pendingText; voice = pendingVoice; rate = pendingRate;
            hasJob = false;
        }

        busy = true;
        setStatus ("Speaking...");
        auto* phrase = renderNow (text, voice, rate);
        busy = false;

        if (phrase != nullptr)
        {
            const double secs = (double) phrase->numSamples() / phrase->sampleRate;
            setStatus ("Ready  |  " + juce::String (secs, 1) + " s  |  " + phrase->voiceName);
            if (callback) callback (phrase); else delete phrase;
        }
    }
}

PhraseData* SpeechRenderer::renderNow (const juce::String& text, const juce::String& requestedVoice, double hostRate)
{
    if (text.trim().isEmpty()) { setStatus ("Type a phrase first"); return nullptr; }

    // Japanese text: a Western voice can't read it, so switch to a Japanese voice automatically
    juce::String voice = requestedVoice;
    juce::String note;
    if (containsJapanese (text) && ! localeOf (voice).startsWith ("ja"))
    {
        bool haveJapanese = false;
        for (auto& v : getVoices()) if (v.locale.startsWith ("ja")) haveJapanese = true;
        if (haveJapanese || getVoices().isEmpty())
        {
            voice = resolveVoice ("Kyoko;O-Ren;O-ren;Haruka;Ayumi;Sayaka;Otoya;Ichiro;ja_JP");
            note = "  (Japanese text: " + voice + ")";
        }
        else
        {
            setStatus (SapiTts::available() ? "Japanese text: add the Japanese voice in Windows Settings > Speech"
                                          : "Japanese text: install a Japanese voice (Kyoko) in System Settings");
            return nullptr;
        }
    }

    std::vector<float> mono;
    double srcRate = 22050.0;

    if (SapiTts::available())
    {
        // Windows: Microsoft voices -> WAV file
        auto wav = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("paffetti_voice_render.wav");
        wav.deleteFile();
        const auto err = SapiTts::renderToWav (voice.toStdString(), text.toStdString(), wav.getFullPathName().toStdString());
        if (! err.empty()) { setStatus (juce::String (juce::CharPointer_UTF8 (err.c_str()))); return nullptr; }

        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (wav));
        if (reader == nullptr || reader->lengthInSamples <= 0) { setStatus ("Could not read the rendered speech"); return nullptr; }
        const int len = (int) reader->lengthInSamples;
        juce::AudioBuffer<float> buf ((int) reader->numChannels, len);
        reader->read (&buf, 0, len, 0, true, true);
        mono.assign ((size_t) len, 0.0f);
        for (int ch = 0; ch < buf.getNumChannels(); ++ch)
        {
            const float* d = buf.getReadPointer (ch);
            for (int i = 0; i < len; ++i) mono[(size_t) i] += d[i] / (float) buf.getNumChannels();
        }
        srcRate = reader->sampleRate;
        reader.reset();
        wav.deleteFile();
    }
    else if (juce::File ("/usr/bin/say").existsAsFile())
    {
    auto tmpDir  = juce::File::getSpecialLocation (juce::File::tempDirectory);
    auto txtFile = tmpDir.getChildFile ("paffetti_voice_text.txt");
    auto outFile = tmpDir.getChildFile ("paffetti_voice_render.aiff");
    txtFile.replaceWithText (text, false, false); // UTF-8, works for Japanese
    outFile.deleteFile();

    juce::StringArray args { "/usr/bin/say" };
    if (voice.isNotEmpty()) { args.add ("-v"); args.add (voice); }
    args.add ("-o"); args.add (outFile.getFullPathName());
    args.add ("-f"); args.add (txtFile.getFullPathName());

    juce::ChildProcess proc;
    if (! proc.start (args, juce::ChildProcess::wantStdErr))
    {
        setStatus ("Could not start the macOS speech engine");
        return nullptr;
    }
    if (! proc.waitForProcessToFinish (30000))
    {
        proc.kill();
        setStatus ("Speech engine timed out");
        return nullptr;
    }
    if (! outFile.existsAsFile())
    {
        setStatus ("Voice not available: " + voice);
        return nullptr;
    }

    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (outFile));
    if (reader == nullptr || reader->lengthInSamples <= 0)
    {
        setStatus ("Could not read the rendered speech");
        return nullptr;
    }

    const int len = (int) reader->lengthInSamples;
    juce::AudioBuffer<float> buf ((int) reader->numChannels, len);
    reader->read (&buf, 0, len, 0, true, true);

    mono.assign ((size_t) len, 0.0f);
    for (int ch = 0; ch < buf.getNumChannels(); ++ch)
    {
        const float* d = buf.getReadPointer (ch);
        for (int i = 0; i < len; ++i) mono[(size_t) i] += d[i] / (float) buf.getNumChannels();
    }
    srcRate = reader->sampleRate;
    reader.reset();
    outFile.deleteFile();
    }
    else
    {
    // No macOS speech engine (development only): a vowel-ish test tone
    mono.assign ((size_t) (srcRate * 1.5), 0.0f);
    for (size_t i = 0; i < mono.size(); ++i)
    {
        const double t = (double) i / srcRate;
        const double f = 220.0 * (1.0 + 0.05 * std::sin (t * 3.0));
        double s = 0.0;
        for (int h = 1; h < 20; ++h)
        {
            const double fh = f * h;
            const double a = 1.0 / (1.0 + std::pow ((fh - 800.0) / 200.0, 2.0)) + 0.5 / (1.0 + std::pow ((fh - 1200.0) / 300.0, 2.0));
            s += a * std::sin (2.0 * juce::MathConstants<double>::pi * fh * t) / h;
        }
        mono[i] = (float) s;
    }
    }

    auto* p = new PhraseData();
    p->sampleRate = hostRate;
    p->audio = PhraseAnalysis::resample (mono, srcRate, hostRate);
    PhraseAnalysis::trimAndNormalise (p->audio, hostRate);
    PhraseAnalysis::analyse (*p);
    p->voiceName = voice;
    p->text = text;
    return p;
}
