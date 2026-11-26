#pragma once
#include "DspHelpers.h"
#include "SpeechRenderer.h"
#include <array>

//==============================================================================
// Per-block settings shared by all voices
struct VoiceSettings
{
    float speed = 1.0f;          // time-stretch ratio
    float transpose = 0.0f;      // semitones
    float formantRatio = 1.0f;   // >1 raises formants
    float intonation = 0.3f;     // 0 = flat on the note, 1 = natural contour
    int   pitchMode = 0;         // 0 = Notes, 1 = Original
    float breath = 0.0f;
    float robot = 0.0f;
    float carrierShape = 0.0f;   // 0 saw -> 1 pulse
    float vocRelease = 0.02f;    // seconds
    float attack = 0.005f, release = 0.3f;
    bool  loop = false;
    float bend = 0.0f;           // semitones
    float inhale = 0.0f;         // 0..1, sexy breath-in at phrase start

    // tempo sync
    int    syncMode = 0;         // 0 Free, 1 Fit Length, 2 Word Grid, 3 Transport Lock
    double syncBeats = 4.0;      // phrase length in beats (Fit / Lock)
    double gridBeats = 0.5;      // word grid step in beats
    double samplesPerBeat = 22050.0;
    double ppqBlockStart = 0.0;
    bool   hostPlaying = false;
};

//==============================================================================
// Vocoder band layout (coefficients shared, states per voice)
struct VocoderLayout
{
    static constexpr int numBands = 16;
    std::array<pv::Biquad, numBands> bands;
    std::array<float, numBands> airWeight {};
    pv::Biquad sibilanceHP;
    float makeup = 1.0f;

    void prepare (double sr)
    {
        const float lo = 120.0f, hi = (float) std::min (7500.0, sr * 0.42);
        for (int i = 0; i < numBands; ++i)
        {
            const float f = lo * std::pow (hi / lo, (float) i / (float) (numBands - 1));
            bands[(size_t) i].bandpass (sr, f, 4.0f);
            airWeight[(size_t) i] = juce::jlimit (0.0f, 1.0f, (f - 1800.0f) / 3000.0f);
        }
        sibilanceHP.highpass (sr, 5000.0f);
        makeup = 7.0f;
    }
};

//==============================================================================
class PsolaVoice
{
public:
    static constexpr float kRobotGain  = 0.53f;  // calibrated: robot 100% ~ same loudness as the dry voice
    static constexpr float kBreathGain = 1.0f;
    void prepare (double sampleRate, uint32_t seed)
    {
        sr = sampleRate;
        noise.seed (seed);
        inhaleFilter.bandpass (sr, 1800.0f, 0.8f);
        reset();
    }

    void reset()
    {
        active = false; noteHeld = false;
        for (auto& g : grains) g.active = false;
        for (auto& b : anaB) b.reset();
        for (auto& b : synB) b.reset();
        for (auto& b : noiB) b.reset();
        sibB.reset();
        inhaleFilter.reset();
        std::fill (std::begin (envs), std::end (envs), 0.0f);
        std::fill (std::begin (envs1), std::end (envs1), 0.0f);
        for (auto& b : synB2) b.reset();
        uvHP.reset(); uvHi = uvAll = 0.0f;
        targetHz = carrierHz = 0.0f;
        std::fill (std::begin (brEnvs), std::end (brEnvs), 0.0f);
        dryTilt.reset();
        env = 0.0f;
    }

    bool isActive() const    { return active; }
    bool isHeld() const      { return noteHeld; }
    int  getNote() const     { return note; }
    uint64_t getAge() const  { return age; }
    double getSrcTime() const { return srcTime; }

    void start (int midiNote, float velocity, double startTime, uint64_t stamp,
                const VocoderLayout& layout, float inhaleAmount, int startDelaySamples = 0)
    {
        gridClock = 0.0; nextBoundary = 0.0; chunkIdx = -1; gated = false; lockPrev = -1.0;
        const bool wasActive = active;
        note = midiNote; vel = velocity; age = stamp;
        active = true; noteHeld = true; releasing = false;
        srcTime = startTime; nextMark = 0.0; markHint = 0;
        phraseDone = false;
        if (! wasActive) env = 0.0f;

        for (int i = 0; i < VocoderLayout::numBands; ++i)
        {
            anaB[(size_t) i].copyCoefs (layout.bands[(size_t) i]);
            synB[(size_t) i].copyCoefs (layout.bands[(size_t) i]);
            synB2[(size_t) i].copyCoefs (layout.bands[(size_t) i]);
            noiB[(size_t) i].copyCoefs (layout.bands[(size_t) i]);
        }
        sibB.copyCoefs (layout.sibilanceHP);
        uvHP.highpass (sr, 3000.0f);
        targetHz = carrierHz = 0.0f;

        // Optional breath-in before the first word (only when starting from the top)
        inhaleLen = 0; inhalePos = 0;
        if (inhaleAmount > 0.01f && startTime <= 0.0)
        {
            inhaleLen = (int) (sr * (0.12 + 0.16 * inhaleAmount));
            inhaleGain = 0.07f * inhaleAmount;
            speechDelay = (int) (inhaleLen * 0.55);
        }
        else speechDelay = 0;
        speechDelay += std::max (0, startDelaySamples);
    }

    void stop() { noteHeld = false; releasing = true; }
    void kill() { reset(); }

    // Renders and ADDS into out
    void render (float* out, int numSamples, const PhraseData& p, const VoiceSettings& s,
                 const VocoderLayout& layout, int blockOffset = 0)
    {
        if (! active) return;
        const int N = p.numSamples();
        if (N < 2 || p.markPos.empty()) { active = false; return; }

        const float attackCoef  = 1.0f - std::exp (-1.0f / (float) (sr * std::max (0.001f, s.attack)));
        const float releaseCoef = 1.0f - std::exp (-1.0f / (float) (sr * std::max (0.005f, s.release)));
        // vocoder envelopes follow the WORDS (syllables, formants), not each vibration of the voice
        const float vocAtt = 1.0f - std::exp (-1.0f / (float) (sr * 0.004));
        const float vocRel = 1.0f - std::exp (-1.0f / (float) (sr * std::max (0.02f, s.vocRelease + 0.01f)));
        const float uvCoef = 1.0f - std::exp (-1.0f / (float) (sr * 0.010));
        // breath follows the SLOW spectral shape only: no chopping at the pitch rate (that sounded like grit)
        const float brAtt = 1.0f - std::exp (-1.0f / (float) (sr * 0.012));
        const float brRel = 1.0f - std::exp (-1.0f / (float) (sr * 0.070));

        // breathy voice = softer top harmonics + air in their place
        const float tiltDb = -7.0f * std::min (1.0f, s.breath / 0.6f);
        if (std::abs (tiltDb - lastTiltDb) > 0.05f) { dryTilt.highShelf (sr, 3200.0f, tiltDb); lastTiltDb = tiltDb; }

        const float noteHz = pv::midiToHz ((float) note + s.transpose + s.bend);
        if (targetHz <= 0.0f)
            targetHz = s.pitchMode == 1 ? std::max (40.0f, p.medianF0) * std::pow (2.0f, ((float) note - 60.0f + s.transpose + s.bend) / 12.0f)
                                        : noteHz;
        if (carrierHz <= 0.0f) carrierHz = targetHz;
        const float glide = 1.0f - std::exp (-1.0f / (float) (sr * 0.006));

        const bool useVoc   = s.robot > 0.001f || s.breath > 0.001f;
        // breath: up to 0.6 it is "air" on top of the voice; above that it turns into a whisper
        const float whisper = juce::jlimit (0.0f, 1.0f, (s.breath - 0.6f) / 0.4f);
        const float dryMix  = (1.0f - s.robot) * (1.0f - 0.25f * s.breath - 0.65f * whisper);
        float bandW[VocoderLayout::numBands];
        for (int b = 0; b < VocoderLayout::numBands; ++b)
            bandW[b] = layout.airWeight[(size_t) b] + (1.0f - layout.airWeight[(size_t) b]) * whisper;
        const float pulseW  = 0.5f - 0.35f * s.carrierShape;

        for (int i = 0; i < numSamples; ++i)
        {
            // envelope
            const float target = releasing ? 0.0f : 1.0f;
            env += (target - env) * (releasing ? releaseCoef : attackCoef);

            float inhaleSample = 0.0f;
            if (inhalePos < inhaleLen)
            {
                const float ph = (float) inhalePos / (float) inhaleLen;
                const float shape = std::sin (pv::kPi * ph) * std::sin (pv::kPi * ph);
                inhaleSample = inhaleFilter.process (noise.next()) * shape * inhaleGain;
                ++inhalePos;
            }

            float speech = 0.0f;
            if (speechDelay > 0) --speechDelay;
            else
            {
                // spawn grains on schedule
                if (! phraseDone)
                {
                    if (! gated)
                    {
                        nextMark -= 1.0;
                        while (nextMark <= 0.0) spawnGrain (p, s, noteHz);
                    }
                    else nextMark = 0.0;     // first grain right on the next grid step
                    advanceClock (p, s, blockOffset + i);
                }

                for (auto& g : grains)
                {
                    if (! g.active) continue;
                    const double idx = g.srcStart + (double) g.pos * g.readInc;
                    float v = 0.0f;
                    if (idx >= 0.0 && idx < (double) N - 1)
                    {
                        const int i0 = (int) idx;
                        const float fr = (float) (idx - i0);
                        v = p.audio[(size_t) i0] + fr * (p.audio[(size_t) i0 + 1] - p.audio[(size_t) i0]);
                    }
                    const float w = 0.5f - 0.5f * std::cos (2.0f * pv::kPi * (float) g.pos / (float) g.length);
                    speech += v * w * g.gain;
                    if (++g.pos >= g.length) g.active = false;
                }
            }

            float y = (s.breath > 0.001f ? dryTilt.process (speech) : speech) * dryMix;

            if (useVoc)
            {
                // carriers: rich synth on the sung pitch, plus noise for consonants (s, t, sh, f)
                carrierHz += (targetHz - carrierHz) * glide;
                const float dt = carrierHz / (float) sr;
                phase += dt; if (phase >= 1.0f) phase -= 1.0f;
                phase2 += dt * 1.004f; if (phase2 >= 1.0f) phase2 -= 1.0f;
                const float sawB = 2.0f * phase2 - 1.0f - pv::polyBlep (phase2, dt * 1.004f);
                float saw = 2.0f * phase - 1.0f - pv::polyBlep (phase, dt);
                float ph2 = phase + (1.0f - pulseW); if (ph2 >= 1.0f) ph2 -= 1.0f;
                float saw2 = 2.0f * ph2 - 1.0f - pv::polyBlep (ph2, dt);
                const float pulse = saw - saw2;
                const float synthTone = (saw + 0.5f * sawB) * 0.67f * (1.0f - s.carrierShape) + pulse * 0.7f * s.carrierShape;
                const float wn = noise.next();

                // voiced / unvoiced detector (classic vocoder V/UV switch)
                const float hi = uvHP.process (speech);
                uvHi  += (hi * hi - uvHi) * uvCoef;
                uvAll += (speech * speech - uvAll) * uvCoef;
                const float uv = juce::jlimit (0.0f, 1.0f, (uvHi / (uvAll + 1.0e-9f) - 0.25f) * 2.0f);
                const float synth = synthTone * (1.0f - uv) + wn * 1.2f * uv;

                float vs = 0.0f, vn = 0.0f;
                for (int b = 0; b < VocoderLayout::numBands; ++b)
                {
                    const float bandSig = anaB[(size_t) b].process (speech);
                    const float a = std::abs (bandSig);
                    float& e1 = envs1[b];
                    e1 += (a - e1) * (a > e1 ? vocAtt : vocRel);
                    float& e = envs[b];
                    e += (e1 - e) * vocAtt;          // second smoothing stage: no pitch-rate ripple
                    float& eb = brEnvs[b];
                    eb += (a - eb) * (a > eb ? brAtt : brRel);
                    if (s.robot > 0.001f)
                        vs += synB2[(size_t) b].process (synB[(size_t) b].process (synth)) * e;
                    if (s.breath > 0.001f) vn += noiB[(size_t) b].process (wn) * eb * bandW[b];
                }
                const float sib = sibB.process (speech);
                y += (vs * layout.makeup * kRobotGain + sib * 0.25f) * s.robot;
                y += vn * layout.makeup * kBreathGain * s.breath;
            }

            out[i] += (y + inhaleSample) * env * vel;
        }

        bool anyGrain = false;
        for (auto& g : grains) anyGrain |= g.active;

        if ((releasing && env < 1.0e-4f) || (phraseDone && ! anyGrain && inhalePos >= inhaleLen && env < 1.0e-4f))
            reset();
        else if (phraseDone && ! anyGrain && inhalePos >= inhaleLen && ! s.loop)
        {
            // phrase finished while key still held: let the vocoder tail die, then free
            releasing = true;
        }
    }

private:
    // Moves the phrase playhead according to the sync mode
    void advanceClock (const PhraseData& p, const VoiceSettings& s, int sampleInBlock)
    {
        const int N = p.numSamples();
        const double end = (double) N - 1;
        const double spb = std::max (1.0, s.samplesPerBeat);

        auto wrapOrFinish = [&]
        {
            if (srcTime >= end)
            {
                if (s.loop) { srcTime = 0.0; markHint = 0; }
                else phraseDone = true;
            }
        };

        switch (s.syncMode)
        {
            case 1: // Fit Length: the whole phrase lasts exactly N beats
                srcTime += (double) N / (s.syncBeats * spb);
                wrapOrFinish();
                break;

            case 3: // Transport Lock: position follows Live's song position
                if (s.hostPlaying)
                {
                    const double ppq = s.ppqBlockStart + (double) sampleInBlock / spb;
                    double pos = std::fmod (ppq, s.syncBeats);
                    if (pos < 0.0) pos += s.syncBeats;
                    const double t = pos / s.syncBeats * end;
                    if (lockPrev >= 0.0 && t < lockPrev - end * 0.5)
                        markHint = 0;   // locked to the song: repeats every PHRASE LENGTH while held
                    lockPrev = t;
                    srcTime = t;
                }
                else
                {
                    srcTime += (double) N / (s.syncBeats * spb);
                    wrapOrFinish();
                }
                break;

            case 2: // Word Grid: every word / syllable starts on a grid step
            {
                const int C = (int) p.chunkStart.size();
                const double step = std::max (16.0, s.gridBeats * spb);
                if (C == 0) { srcTime += s.speed; wrapOrFinish(); break; }

                if (gridClock >= nextBoundary)
                {
                    ++chunkIdx;
                    if (chunkIdx >= C)
                    {
                        if (! s.loop) { phraseDone = true; break; }
                        chunkIdx = 0;
                    }
                    srcTime = (double) p.chunkStart[(size_t) chunkIdx];
                    markHint = 0;
                    gated = false;
                    const double len = (double) (p.chunkEnd[(size_t) chunkIdx] - p.chunkStart[(size_t) chunkIdx]) / std::max (0.1f, s.speed);
                    const double steps = std::max (1.0, std::ceil (len / step - 0.15));
                    nextBoundary += steps * step;
                }
                else if (! gated)
                {
                    srcTime += s.speed;
                    if (srcTime >= (double) p.chunkEnd[(size_t) chunkIdx] || srcTime >= end) gated = true;
                }
                gridClock += 1.0;
                break;
            }

            default: // Free
                srcTime += s.speed;
                wrapOrFinish();
                break;
        }
    }

    struct Grain
    {
        double srcStart = 0.0, readInc = 1.0;
        int length = 1, pos = 0;
        float gain = 1.0f;
        bool active = false;
    };

    void spawnGrain (const PhraseData& p, const VoiceSettings& s, float noteHz)
    {
        const int M = (int) p.markPos.size();
        // nearest mark to srcTime (marks are increasing)
        if (markHint >= M) markHint = M - 1;
        while (markHint + 1 < M && p.markPos[(size_t) markHint + 1] <= srcTime) ++markHint;
        while (markHint > 0 && p.markPos[(size_t) markHint] > srcTime) --markHint;
        int k = markHint;
        if (k + 1 < M && std::abs (p.markPos[(size_t) k + 1] - srcTime) < std::abs (p.markPos[(size_t) k] - srcTime)) k = k + 1;

        const float Pa = p.markPeriod[(size_t) k];
        const bool voiced = p.markVoiced[(size_t) k] != 0;

        float Pt = Pa;
        if (voiced)
        {
            const float median = std::max (40.0f, p.medianF0);
            const float base = s.pitchMode == 1
                                 ? median * std::pow (2.0f, ((float) note - 60.0f + s.transpose + s.bend) / 12.0f)
                                 : noteHz;
            const float melody = (s.pitchMode == 1 ? 1.0f : s.intonation) * (1.0f - s.robot);
            float f = base * std::pow (p.markF0[(size_t) k] / median, melody);
            f = juce::jlimit (30.0f, 2000.0f, f);
            Pt = (float) sr / f;
            targetHz = f;   // the vocoder synth follows exactly the pitch she is singing
        }

        const float fr = s.formantRatio;
        Grain* slot = nullptr;
        for (auto& g : grains) if (! g.active) { slot = &g; break; }
        if (slot == nullptr)
        {
            slot = &grains[0];
            for (auto& g : grains) if (g.pos > slot->pos) slot = &g;
        }
        double centre = (double) p.markPos[(size_t) k];
        if (! voiced) centre = srcTime + (double) (noise.next() * 0.5f * Pa); // no periodic repeats in noise
        slot->srcStart = centre - (double) Pa;
        slot->readInc  = fr;
        slot->length   = std::max (4, (int) (2.0f * Pa / fr));
        slot->pos      = 0;
        slot->gain     = juce::jlimit (0.15f, 2.5f, fr * Pt / Pa);
        slot->active   = true;

        nextMark += std::max (8.0f, Pt);
    }

    double sr = 44100.0;
    bool active = false, noteHeld = false, releasing = false, phraseDone = false;
    int note = 60;
    float vel = 1.0f, env = 0.0f;
    uint64_t age = 0;

    double srcTime = 0.0, nextMark = 0.0;
    double gridClock = 0.0, nextBoundary = 0.0, lockPrev = -1.0;
    int chunkIdx = -1;
    bool gated = false;
    int markHint = 0;
    std::array<Grain, 10> grains;

    // vocoder
    std::array<pv::Biquad, VocoderLayout::numBands> anaB, synB, noiB;
    pv::Biquad sibB;
    float envs[VocoderLayout::numBands] {};
    float envs1[VocoderLayout::numBands] {};
    float brEnvs[VocoderLayout::numBands] {};
    std::array<pv::Biquad, VocoderLayout::numBands> synB2;
    pv::Biquad uvHP;
    float uvHi = 0.0f, uvAll = 0.0f;
    float targetHz = 0.0f, carrierHz = 0.0f, phase2 = 0.0f;
    pv::Biquad dryTilt;
    float lastTiltDb = 1000.0f;
    float phase = 0.0f;
    pv::Noise noise;

    // inhale
    pv::Biquad inhaleFilter;
    int inhaleLen = 0, inhalePos = 0, speechDelay = 0;
    float inhaleGain = 0.0f;
};
