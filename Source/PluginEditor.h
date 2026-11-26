#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace PVColours
{
    const juce::Colour bg       { 0xff1a0f0a };
    const juce::Colour gold     { 0xffd9b25a };
    const juce::Colour goldHi   { 0xfff6e3a8 };
    const juce::Colour goldDark { 0xff7a5a24 };
    const juce::Colour red      { 0xffd81e2a };
    const juce::Colour redDark  { 0xff5a0a10 };
    const juce::Colour orange   { 0xffff8a1e };
    const juce::Colour amber    { 0xffffd9a0 };
    const juce::Colour green    { 0xff9fe08a };
    const juce::Colour aqua     { 0xff7fd6c6 };
    const juce::Colour screen   { 0xff140c08 };
}

//==============================================================================
class PVLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PVLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>&) override;
    juce::Font getSliderPopupFont (juce::Slider&) override;
};

//==============================================================================
class PaffettiVoiceEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PaffettiVoiceEditor (PaffettiVoiceProcessor&);
    ~PaffettiVoiceEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    Knob* addKnob (const char* paramId, const juce::String& text, const juce::String& kind, juce::Colour colour);
    void timerCallback() override;
    void renderStaticLayer();
    void drawDynamic (juce::Graphics&);
    void showPresetMenu();
    void refreshPresetDisplay();
    void rebuildVoiceList();
    void speak();

    PaffettiVoiceProcessor& proc;
    PVLookAndFeel lnf;

    std::vector<std::unique_ptr<Knob>> knobs;
    Knob* sexyKnob = nullptr;
    Knob* formantKnob = nullptr;
    Knob* pitchKnob = nullptr;

    juce::TextEditor phraseBox;
    bool phraseIsJapanese = false;
    juce::TextButton speakButton { "SPEAK" }, phrasesButton { "PHRASES" }, randomButton { "RANDOM" };
    juce::ComboBox accentBox, genderBox;
    juce::Label accentLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> accentAtt, genderAtt;
    juce::Random rng;
    void showPhraseMenu();
    void randomPhrase();
    void setPhraseAndSpeak (const juce::String& text);
    juce::String voiceLanguage() const;
    juce::Label statusLabel, phraseTitle;

    juce::TextButton presetPrev { "<" }, presetNext { ">" }, presetName;
    juce::Label presetCategory, voiceTitle;
    juce::ComboBox voiceBox;

    juce::ComboBox pitchModeBox, triggerBox, delayTimeBox, syncModeBox, syncLengthBox, syncGridBox, quantizeBox;
    juce::Label pitchModeLabel, triggerLabel, delayTimeLabel, syncModeLabel, syncLengthLabel, syncGridLabel, quantizeLabel;
    juce::ToggleButton loopButton { "LOOP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> pitchModeAtt, triggerAtt, delayTimeAtt,
                                                                           syncModeAtt, syncLengthAtt, syncGridAtt, quantizeAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> loopAtt;

    juce::Image staticLayer;
    juce::Rectangle<float> headArea;
    float headCx = 0, headCy = 0, headRx = 0, headRy = 0;
    float mouthLevel = 0.0f, scanPhase = 0.0f, glossPhase = 0.0f;
    int shownPreset = -1;
    juce::String shownVoice;
    juce::StringArray voiceNames;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PaffettiVoiceEditor)
};
