#pragma once
#include <JuceHeader.h>
#include "DspHelpers.h"
#include <vector>

struct FxSettings
{
    float sexy = 0.0f;
    float lofi = 0.0f;
    float ring = 0.0f, ringHz = 60.0f;
    float metal = 0.0f;
    float reverb = 0.0f, size = 0.5f;
    float delay = 0.0f, feedback = 0.4f;
    double delaySeconds = 0.375;
    float volumeDb = 0.0f;
};

//==============================================================================
// Mono voice bus in -> stereo out
class FxChain
{
public:
    void prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        const int maxDelay = (int) (sr * 2.5) + 4;
        dlL.assign ((size_t) maxDelay, 0.0f);
        dlR.assign ((size_t) maxDelay, 0.0f);
        comb.assign ((size_t) (sr * 0.02) + 4, 0.0f);
        dlW = 0; combW = 0;
        mono.resize ((size_t) maxBlock);
        reverbL.resize ((size_t) maxBlock);
        reverbR.resize ((size_t) maxBlock);
        reverb.setSampleRate (sr);
        reverb.reset();
        fbLP[0].lowpass (sr, 2800.0f); fbLP[1].lowpass (sr, 2800.0f);
        fbHP[0].highpass (sr, 280.0f); fbHP[1].highpass (sr, 280.0f);
        lastSexy = -1.0f;
        compEnv = 0.0f; holdSample = 0.0f; holdCount = 0.0f; ringPhase = 0.0;
        levelEnv = 0.0f;
        delaySmoothed = -1.0;
    }

    void reset()
    {
        std::fill (dlL.begin(), dlL.end(), 0.0f);
        std::fill (dlR.begin(), dlR.end(), 0.0f);
        std::fill (comb.begin(), comb.end(), 0.0f);
        reverb.reset();
        warm.reset(); harsh.reset(); air.reset(); lowCut.reset();
    }

    // level for the lips (0..1)
    float getLevel() const { return levelEnv; }

    void process (const float* in, float* outL, float* outR, int n, const FxSettings& s)
    {
        updateTone (s.sexy);

        // ---- lo-fi parameters
        const float targetRate = (float) sr * std::pow (5500.0f / (float) sr, s.lofi);
        const float holdStep   = targetRate / (float) sr;
        const float bits       = 16.0f - 10.0f * s.lofi;
        const float quant      = std::pow (2.0f, bits - 1.0f);

        // ---- comb (metal)
        const int combLen = std::max (1, (int) (sr * 0.0045));
        const float combFb = 0.86f * s.metal;

        // ---- compressor
        const bool compOn = s.sexy > 0.001f;
        const float thrDb = -22.0f;
        const float ratio = 1.0f + 1.5f * s.sexy;
        const float makeupDb = 4.0f * s.sexy;
        const float cAtt = 1.0f - std::exp (-1.0f / (float) (sr * 0.020));
        const float cRel = 1.0f - std::exp (-1.0f / (float) (sr * 0.250));



        const float levelAtt = 1.0f - std::exp (-1.0f / (float) (sr * 0.01));
        const float levelRel = 1.0f - std::exp (-1.0f / (float) (sr * 0.07));

        for (int i = 0; i < n; ++i)
        {
            float x = in[i];

            // lips meter (voice only, before space effects)
            const float a = std::abs (x);
            levelEnv += (a - levelEnv) * (a > levelEnv ? levelAtt : levelRel);

            // lo-fi: sample-hold + bit reduction
            if (s.lofi > 0.001f)
            {
                holdCount += holdStep;
                if (holdCount >= 1.0f) { holdCount -= 1.0f; holdSample = x; }
                float y = std::round (holdSample * quant) / quant;
                x = x + (y - x) * std::min (1.0f, s.lofi * 1.5f);
            }

            // ring mod
            if (s.ring > 0.001f)
            {
                ringPhase += s.ringHz / sr;
                if (ringPhase >= 1.0) ringPhase -= 1.0;
                const float m = std::sin (2.0f * pv::kPi * (float) ringPhase);
                x = x * (1.0f - s.ring) + x * m * s.ring;
            }

            // metallic comb
            if (s.metal > 0.001f)
            {
                int r = combW - combLen; if (r < 0) r += (int) comb.size();
                const float d = comb[(size_t) r];
                const float y = x + d * combFb;
                comb[(size_t) combW] = y;
                if (++combW >= (int) comb.size()) combW = 0;
                x = x * (1.0f - 0.6f * s.metal) + y * 0.6f * s.metal;
            }

            // tone (sexy close-mic)
            x = lowCut.process (x);
            x = warm.process (x);
            x = harsh.process (x);
            x = air.process (x);

            // smooth RMS compressor (SEXY only): closer, more even delivery
            if (compOn)
            {
                const float sq = x * x;
                compEnv += (sq - compEnv) * (sq > compEnv ? cAtt : cRel);
                const float envDb = 10.0f * std::log10 (compEnv + 1.0e-10f);
                float grDb = 0.0f;
                if (envDb > thrDb) grDb = (thrDb - envDb) * (1.0f - 1.0f / ratio);
                x *= pv::dbToGain (grDb + makeupDb);
            }


            mono[(size_t) i] = x;
        }

        // ---- delay (ping-pong dub)
        const double targetDelay = juce::jlimit (0.01, 2.4, s.delaySeconds) * sr;
        if (delaySmoothed < 0.0) delaySmoothed = targetDelay;
        const float fb = juce::jlimit (0.0f, 0.92f, s.feedback);

        for (int i = 0; i < n; ++i)
        {
            delaySmoothed += (targetDelay - delaySmoothed) * 0.0005;
            const float x = mono[(size_t) i];
            float wetL = 0.0f, wetR = 0.0f;
            if (s.delay > 0.001f || anyDelayTail)
            {
                wetL = readDelay (dlL, delaySmoothed);
                wetR = readDelay (dlR, delaySmoothed);
                const float fbToL = fbHP[0].process (fbLP[0].process (wetR)) * fb;
                const float fbToR = fbHP[1].process (fbLP[1].process (wetL)) * fb;
                dlL[(size_t) dlW] = pv::softClip (x * s.delay + fbToL);
                dlR[(size_t) dlW] = pv::softClip (fbToR);
                if (++dlW >= (int) dlL.size()) dlW = 0;
                anyDelayTail = (std::abs (wetL) + std::abs (wetR)) > 1.0e-5f || s.delay > 0.001f;
            }
            outL[i] = x + wetL;
            outR[i] = x + wetR;
        }

        // ---- reverb (plate-ish), sexy adds a small intimate room
        const float revMix = juce::jlimit (0.0f, 1.0f, s.reverb + 0.18f * s.sexy * (1.0f - s.reverb));
        if (revMix > 0.001f)
        {
            juce::Reverb::Parameters rp;
            rp.roomSize = juce::jlimit (0.05f, 0.98f, s.size * (s.reverb > 0.001f ? 1.0f : 0.35f));
            rp.damping  = 0.45f;
            rp.width    = 1.0f;
            rp.wetLevel = 1.0f;
            rp.dryLevel = 0.0f;
            rp.freezeMode = 0.0f;
            reverb.setParameters (rp);

            for (int i = 0; i < n; ++i) { reverbL[(size_t) i] = outL[i]; reverbR[(size_t) i] = outR[i]; }
            reverb.processStereo (reverbL.data(), reverbR.data(), n);
            const float wet = revMix * 0.55f, dry = 1.0f - 0.35f * revMix;
            for (int i = 0; i < n; ++i)
            {
                outL[i] = outL[i] * dry + reverbL[(size_t) i] * wet;
                outR[i] = outR[i] * dry + reverbR[(size_t) i] * wet;
            }
        }

        // volume + safety peak limiter (ceiling about -0.5 dBFS)
        const float vol = pv::dbToGain (s.volumeDb);
        const float limAtt = 1.0f - std::exp (-1.0f / (float) (sr * 0.002));
        const float limRel = 1.0f - std::exp (-1.0f / (float) (sr * 0.20));
        for (int i = 0; i < n; ++i)
        {
            const float l = outL[i] * vol, r = outR[i] * vol;
            const float pk = std::max (std::abs (l), std::abs (r));
            const float target = pk > 0.9f ? 0.9f / pk : 1.0f;
            limGain += (target - limGain) * (target < limGain ? limAtt : limRel);
            outL[i] = juce::jlimit (-1.0f, 1.0f, l * limGain);
            outR[i] = juce::jlimit (-1.0f, 1.0f, r * limGain);
        }
    }

private:
    float readDelay (const std::vector<float>& buf, double delaySamples) const
    {
        double r = (double) dlW - delaySamples;
        const double size = (double) buf.size();
        while (r < 0.0) r += size;
        const int i0 = (int) r;
        const int i1 = (i0 + 1) % (int) buf.size();
        const float fr = (float) (r - i0);
        return buf[(size_t) i0] + fr * (buf[(size_t) i1] - buf[(size_t) i0]);
    }

    void updateTone (float sexy)
    {
        if (std::abs (sexy - lastSexy) < 0.002f) return;
        lastSexy = sexy;
        lowCut.highpass (sr, 60.0f);
        warm.lowShelf (sr, 220.0f, 4.0f * sexy);
        harsh.peak (sr, 3400.0f, 0.9f, -3.5f * sexy);
        air.highShelf (sr, 9500.0f, 3.0f * sexy);
    }

    double sr = 44100.0;
    std::vector<float> dlL, dlR, comb, mono, reverbL, reverbR;
    int dlW = 0, combW = 0;
    double delaySmoothed = -1.0;
    bool anyDelayTail = false;
    pv::Biquad fbLP[2], fbHP[2];
    pv::Biquad lowCut, warm, harsh, air;
    float lastSexy = -1.0f;
    float compEnv = 0.0f, holdSample = 0.0f, holdCount = 0.0f;
    double ringPhase = 0.0;
    float levelEnv = 0.0f;
    float limGain = 1.0f;
    juce::Reverb reverb;
};
