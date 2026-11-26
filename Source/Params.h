#pragma once
#include <JuceHeader.h>
#include "Accents.h"

namespace ParamID
{
    inline constexpr const char* sexy       = "sexy";
    inline constexpr const char* speed      = "speed";
    inline constexpr const char* pitch      = "pitch";
    inline constexpr const char* formant    = "formant";
    inline constexpr const char* intonation = "intonation";
    inline constexpr const char* breath     = "breath";
    inline constexpr const char* robot      = "robot";
    inline constexpr const char* carrier    = "carrier";
    inline constexpr const char* lofi       = "lofi";
    inline constexpr const char* ring       = "ring";
    inline constexpr const char* ringHz     = "ringHz";
    inline constexpr const char* metal      = "metal";
    inline constexpr const char* reverb     = "reverb";
    inline constexpr const char* size       = "size";
    inline constexpr const char* delay      = "delay";
    inline constexpr const char* feedback   = "feedback";
    inline constexpr const char* delayTime  = "delayTime";
    inline constexpr const char* attack     = "attack";
    inline constexpr const char* release    = "release";
    inline constexpr const char* volume     = "volume";
    inline constexpr const char* pitchMode  = "pitchMode";
    inline constexpr const char* trigger    = "trigger";
    inline constexpr const char* loop       = "loop";
    inline constexpr const char* syncMode   = "syncMode";
    inline constexpr const char* syncLength = "syncLength";
    inline constexpr const char* syncGrid   = "syncGrid";
    inline constexpr const char* quantize   = "quantize";
    inline constexpr const char* accent     = "accent";
    inline constexpr const char* gender     = "gender";
}

inline juce::StringArray syncModeNames()   { return { "Free", "Fit Length", "Word Grid", "Lock to Song" }; }
inline juce::StringArray syncLengthNames() { return { "1/2 beat", "1 beat", "2 beats", "3 beats", "1 bar", "1.5 bars", "2 bars", "3 bars", "4 bars" }; }
inline double syncLengthBeats (int i) { static const double v[] = { 0.5, 1, 2, 3, 4, 6, 8, 12, 16 }; return v[juce::jlimit (0, 8, i)]; }
inline juce::StringArray syncGridNames()   { return { "1/4", "1/8", "1/16", "1/8 T", "1/16 T", "1/8 D" }; }
inline double syncGridBeats (int i) { static const double v[] = { 1.0, 0.5, 0.25, 1.0 / 3.0, 1.0 / 6.0, 0.75 }; return v[juce::jlimit (0, 5, i)]; }
inline juce::StringArray quantizeNames()   { return { "Off", "1/16", "1/8", "1/4", "1 Bar" }; }
inline double quantizeBeats (int i) { static const double v[] = { 0.0, 0.25, 0.5, 1.0, 4.0 }; return v[juce::jlimit (0, 4, i)]; }

inline juce::StringArray delayTimeNames() { return { "1/16", "1/8", "1/8 D", "1/4", "1/4 D", "1/2", "3/16" }; }
inline double delayTimeBeats (int idx)
{
    static const double beats[] = { 0.25, 0.5, 0.75, 1.0, 1.5, 2.0, 0.75 };
    return beats[juce::jlimit (0, 6, idx)];
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    auto pct = [] (const char* id, const char* name, float def)
    {
        return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
                   NormalisableRange<float> (0.0f, 1.0f, 0.001f), def,
                   AudioParameterFloatAttributes().withStringFromValueFunction (
                       [] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; }));
    };

    l.add (pct (ParamID::sexy, "Sexy", 0.3f));

    {
        NormalisableRange<float> r (0.25f, 2.0f, 0.001f);
        r.setSkewForCentre (1.0f);
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::speed, 1 }, "Speed", r, 1.0f,
                   AudioParameterFloatAttributes().withStringFromValueFunction (
                       [] (float v, int) { return String (v, 2) + "x"; })));
    }
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::pitch, 1 }, "Pitch",
               NormalisableRange<float> (-24.0f, 24.0f, 1.0f), 0.0f,
               AudioParameterFloatAttributes().withStringFromValueFunction (
                   [] (float v, int) { return (v > 0 ? "+" : "") + String (roundToInt (v)) + " st"; })));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::formant, 1 }, "Formant",
               NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f,
               AudioParameterFloatAttributes().withStringFromValueFunction (
                   [] (float v, int) { return (v > 0 ? "+" : "") + String (v, 1) + " st"; })));
    l.add (pct (ParamID::intonation, "Intonation", 0.3f));
    l.add (pct (ParamID::breath,     "Breath",     0.0f));
    l.add (pct (ParamID::robot,      "Robot",      0.0f));
    l.add (pct (ParamID::carrier,    "Carrier",    0.0f));
    l.add (pct (ParamID::lofi,       "Lo-Fi",      0.0f));
    l.add (pct (ParamID::ring,       "Ring",       0.0f));
    {
        NormalisableRange<float> r (10.0f, 1000.0f, 0.1f);
        r.setSkewForCentre (80.0f);
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::ringHz, 1 }, "Ring Hz", r, 50.0f,
                   AudioParameterFloatAttributes().withStringFromValueFunction (
                       [] (float v, int) { return String (roundToInt (v)) + " Hz"; })));
    }
    l.add (pct (ParamID::metal,    "Metal",    0.0f));
    l.add (pct (ParamID::reverb,   "Reverb",   0.15f));
    l.add (pct (ParamID::size,     "Size",     0.5f));
    l.add (pct (ParamID::delay,    "Delay",    0.0f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::feedback, 1 }, "Feedback",
               NormalisableRange<float> (0.0f, 0.9f, 0.001f), 0.4f,
               AudioParameterFloatAttributes().withStringFromValueFunction (
                   [] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; })));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::delayTime, 1 }, "Delay Time", delayTimeNames(), 2));
    {
        NormalisableRange<float> r (1.0f, 2000.0f, 0.1f);
        r.setSkewForCentre (60.0f);
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::attack, 1 }, "Attack", r, 5.0f,
                   AudioParameterFloatAttributes().withStringFromValueFunction (
                       [] (float v, int) { return String (roundToInt (v)) + " ms"; })));
    }
    {
        NormalisableRange<float> r (5.0f, 5000.0f, 0.1f);
        r.setSkewForCentre (300.0f);
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::release, 1 }, "Release", r, 250.0f,
                   AudioParameterFloatAttributes().withStringFromValueFunction (
                       [] (float v, int) { return String (roundToInt (v)) + " ms"; })));
    }
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::volume, 1 }, "Volume",
               NormalisableRange<float> (-36.0f, 6.0f, 0.1f), 0.0f,
               AudioParameterFloatAttributes().withStringFromValueFunction (
                   [] (float v, int) { return String (v, 1) + " dB"; })));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::pitchMode, 1 }, "Pitch Mode",
               StringArray { "Notes", "Original" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::trigger, 1 }, "Trigger",
               StringArray { "Restart", "Continue" }, 0));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ParamID::loop, 1 }, "Loop", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::syncMode, 1 },   "Sync",       syncModeNames(), 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::syncLength, 1 }, "Sync Length", syncLengthNames(), 4));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::syncGrid, 1 },   "Word Grid",  syncGridNames(), 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::quantize, 1 },   "Quantize",   quantizeNames(), 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::accent, 1 },     "Accent",     Accents::names(), 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::gender, 1 },     "Voice Gender", StringArray { "Female", "Male" }, 0));
    return l;
}
