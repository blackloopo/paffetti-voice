#include "PluginEditor.h"
#include "Phrases.h"
#include "Accents.h"

using namespace PVColours;

#ifndef JucePlugin_VersionString
 #define JucePlugin_VersionString "dev"
#endif

namespace
{
    constexpr int kWidth = 980, kHeight = 700;

    juce::Font pvFont (float h, bool bold = true, const juce::String& family = {})
    {
        const auto name = family.isNotEmpty() ? family : juce::Font::getDefaultMonospacedFontName();
        const int style = bold ? juce::Font::bold : juce::Font::plain;
       #if JUCE_MAJOR_VERSION >= 8
        return juce::Font (juce::FontOptions (name, h, style));
       #else
        return juce::Font (name, h, style);
       #endif
    }

    juce::String localeLabel (const juce::String& loc)
    {
        static const std::pair<const char*, const char*> map[] = {
            { "en_GB", "English (UK)" }, { "en_US", "English (US)" }, { "en_AU", "English (Australia)" },
            { "en_IE", "English (Ireland)" }, { "en_ZA", "English (South Africa)" }, { "en_IN", "English (India)" },
            { "en-scotland", "English (Scotland)" }, { "it_IT", "Italiano" }, { "fr_FR", "Francais" },
            { "fr_CA", "Francais (Canada)" }, { "es_ES", "Espanol" }, { "es_MX", "Espanol (Mexico)" },
            { "de_DE", "Deutsch" }, { "pt_BR", "Portugues (Brasil)" }, { "pt_PT", "Portugues" },
            { "ja_JP", "Japanese" }, { "ru_RU", "Russian" }, { "nl_NL", "Nederlands" }, { "sv_SE", "Svenska" },
            { "el_GR", "Greek" }, { "ko_KR", "Korean" }, { "zh_CN", "Chinese" } };
        for (auto& m : map) if (loc == m.first) return m.second;
        return loc;
    }

    // ---------------------------------------------------------------------
    void drawLips (juce::Graphics& g, float cx, float cy, float w, float open, float pout, float gloss)
    {
        const float h   = w * 0.30f * (1.0f + 0.28f * pout);
        const float gap = open * h * 0.95f;
        const float Lx = cx - w * 0.5f, Rx = cx + w * 0.5f;
        const float up = gap * 0.5f;

        juce::Path upper;
        upper.startNewSubPath (Lx, cy);
        upper.cubicTo (cx - w * 0.36f, cy - h * 0.25f - up * 0.6f, cx - w * 0.24f, cy - h * 0.95f - up, cx - w * 0.13f, cy - h * 0.90f - up);
        upper.quadraticTo (cx - w * 0.05f, cy - h * 0.86f - up, cx, cy - h * 0.60f - up);
        upper.quadraticTo (cx + w * 0.05f, cy - h * 0.86f - up, cx + w * 0.13f, cy - h * 0.90f - up);
        upper.cubicTo (cx + w * 0.24f, cy - h * 0.95f - up, cx + w * 0.36f, cy - h * 0.25f - up * 0.6f, Rx, cy);
        upper.cubicTo (cx + w * 0.25f, cy - up * 1.1f + h * 0.05f, cx - w * 0.25f, cy - up * 1.1f + h * 0.05f, Lx, cy);
        upper.closeSubPath();

        juce::Path lower;
        lower.startNewSubPath (Lx, cy);
        lower.cubicTo (cx - w * 0.25f, cy + up * 1.1f - h * 0.02f, cx + w * 0.25f, cy + up * 1.1f - h * 0.02f, Rx, cy);
        lower.cubicTo (cx + w * 0.30f, cy + h * 1.15f + up, cx - w * 0.30f, cy + h * 1.15f + up, Lx, cy);
        lower.closeSubPath();

        // mouth interior
        if (gap > 0.8f)
        {
            juce::Path mouth;
            mouth.startNewSubPath (Lx, cy);
            mouth.cubicTo (cx - w * 0.25f, cy - up * 1.1f + h * 0.05f, cx + w * 0.25f, cy - up * 1.1f + h * 0.05f, Rx, cy);
            mouth.cubicTo (cx + w * 0.25f, cy + up * 1.1f - h * 0.02f, cx - w * 0.25f, cy + up * 1.1f - h * 0.02f, Lx, cy);
            mouth.closeSubPath();
            g.setColour (juce::Colour (0xff1a0505));
            g.fillPath (mouth);

            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (mouth);
            g.setColour (juce::Colour (0xfff3e6c8));
            g.fillRoundedRectangle (cx - w * 0.28f, cy - up - 1.0f, w * 0.56f, juce::jmin (gap * 0.38f, h * 0.45f) + 1.0f, 2.0f);
            g.setColour (juce::Colour (0x40000000));
            for (int i = -2; i <= 2; ++i)
                g.drawVerticalLine ((int) (cx + (float) i * w * 0.1f), cy - up - 1.0f, cy - up + gap * 0.38f);
        }

        const juce::ColourGradient upperGrad (juce::Colour (0xffff3b45), cx, cy - h, red.darker (0.35f), cx, cy, false);
        g.setGradientFill (upperGrad);
        g.fillPath (upper);
        const juce::ColourGradient lowerGrad (juce::Colour (0xffe8232f), cx, cy, red.darker (0.55f), cx, cy + h * 1.1f + up, false);
        g.setGradientFill (lowerGrad);
        g.fillPath (lower);

        g.setColour (redDark);
        g.strokePath (upper, juce::PathStrokeType (1.2f));
        g.strokePath (lower, juce::PathStrokeType (1.2f));

        // gloss (lipstick shine)
        const float shine = 0.55f + 0.25f * std::sin (gloss);
        g.setColour (juce::Colours::white.withAlpha (0.55f * shine));
        g.fillEllipse (cx - w * 0.20f, cy + up + h * 0.30f, w * 0.20f, h * 0.18f);
        g.setColour (juce::Colours::white.withAlpha (0.35f * shine));
        g.fillEllipse (cx + w * 0.06f, cy + up + h * 0.38f, w * 0.08f, h * 0.10f);
        g.fillEllipse (cx - w * 0.17f, cy - up - h * 0.72f, w * 0.10f, h * 0.10f);

        g.setColour (redDark.withAlpha (0.8f));
        g.fillEllipse (Lx - 1.5f, cy - 1.5f, 3.0f, 3.0f);
        g.fillEllipse (Rx - 1.5f, cy - 1.5f, 3.0f, 3.0f);
    }

    juce::ColourGradient chrome (float x1, float y1, float x2, float y2)
    {
        juce::ColourGradient cg (goldHi, x1, y1, goldDark, x2, y2, false);
        cg.addColour (0.35, gold);
        cg.addColour (0.7, juce::Colour (0xffb08a3c));
        return cg;
    }
}

//==============================================================================
// LookAndFeel
//==============================================================================
PVLookAndFeel::PVLookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, screen);
    setColour (juce::ComboBox::textColourId, green);
    setColour (juce::ComboBox::outlineColourId, gold.withAlpha (0.6f));
    setColour (juce::ComboBox::arrowColourId, orange);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1e130c));
    setColour (juce::PopupMenu::textColourId, amber);
    setColour (juce::PopupMenu::headerTextColourId, orange);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, orange.withAlpha (0.85f));
    setColour (juce::PopupMenu::highlightedTextColourId, bg);
    setColour (juce::TextEditor::backgroundColourId, screen);
    setColour (juce::TextEditor::textColourId, green);
    setColour (juce::TextEditor::outlineColourId, gold.withAlpha (0.6f));
    setColour (juce::TextEditor::focusedOutlineColourId, orange);
    setColour (juce::TextEditor::highlightColourId, orange.withAlpha (0.4f));
    setColour (juce::CaretComponent::caretColourId, orange);
    setColour (juce::Label::textColourId, amber);
    setColour (juce::TextButton::textColourOffId, amber);
    setColour (juce::TextButton::textColourOnId, bg);
    setColour (juce::ToggleButton::textColourId, amber);
    setColour (juce::BubbleComponent::backgroundColourId, screen);
    setColour (juce::BubbleComponent::outlineColourId, orange);
    setColour (juce::TooltipWindow::textColourId, amber);
}

void PVLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                      float a0, float a1, juce::Slider& s)
{
    const auto kind = s.getProperties()["kind"].toString();
    const juce::Colour accent (juce::Colour::fromString (s.getProperties()["colour"].toString()));
    const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const float cx = b.getCentreX(), cy = b.getCentreY();
    const float ang = a0 + pos * (a1 - a0);

    if (kind == "sexy")
    {
        const float ringR = r - 8.0f;
        juce::Path track; track.addCentredArc (cx, cy, ringR, ringR, 0.0f, a0, a1, true);
        g.setColour (juce::Colour (0xff2a1a10));
        g.strokePath (track, juce::PathStrokeType (12.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path val; val.addCentredArc (cx, cy, ringR, ringR, 0.0f, a0, ang, true);
        g.setColour (red.withAlpha (0.25f));
        g.strokePath (val, juce::PathStrokeType (22.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (red.interpolatedWith (juce::Colour (0xffff4d6d), pos));
        g.strokePath (val, juce::PathStrokeType (12.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float br = r - 24.0f;
        g.setColour (juce::Colour (0xff120a06));
        g.fillEllipse (cx - br - 4, cy - br - 4, (br + 4) * 2, (br + 4) * 2);
        g.setGradientFill (chrome (cx - br, cy - br, cx + br, cy + br));
        g.fillEllipse (cx - br, cy - br, br * 2, br * 2);

        g.setColour (goldDark.withAlpha (0.7f));
        for (int i = 0; i < 48; ++i)
        {
            const float a = (float) i / 48.0f * juce::MathConstants<float>::twoPi;
            g.drawLine (cx + std::sin (a) * br * 0.86f, cy - std::cos (a) * br * 0.86f,
                        cx + std::sin (a) * br * 0.98f, cy - std::cos (a) * br * 0.98f, 1.2f);
        }
        const float cr = br * 0.62f;
        g.setGradientFill (chrome (cx + cr, cy + cr, cx - cr, cy - cr));
        g.fillEllipse (cx - cr, cy - cr, cr * 2, cr * 2);

        juce::Path ptr; ptr.addRoundedRectangle (-3.5f, -br * 0.95f, 7.0f, br * 0.45f, 3.0f);
        g.setColour (red);
        g.fillPath (ptr, juce::AffineTransform::rotation (ang).translated (cx, cy));
        return;
    }

    if (kind == "chest")
    {
        // ticks around the socket
        g.setColour (amber.withAlpha (0.55f));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = a0 + (float) i / 10.0f * (a1 - a0);
            g.drawLine (cx + std::sin (a) * r * 0.90f, cy - std::cos (a) * r * 0.90f,
                        cx + std::sin (a) * r * 1.0f,  cy - std::cos (a) * r * 1.0f, i == 5 ? 2.0f : 1.0f);
        }
        const float dr = r * 0.80f;
        g.setColour (juce::Colour (0x66000000));
        g.fillEllipse (cx - dr + 2, cy - dr + 4, dr * 2, dr * 2);
        juce::ColourGradient dome (goldHi, cx - dr * 0.35f, cy - dr * 0.45f, goldDark, cx + dr * 0.9f, cy + dr * 0.9f, true);
        dome.addColour (0.25, gold.brighter (0.15f));
        dome.addColour (0.75, juce::Colour (0xff9a7632));
        g.setGradientFill (dome);
        g.fillEllipse (cx - dr, cy - dr, dr * 2, dr * 2);
        g.setColour (goldDark);
        g.drawEllipse (cx - dr, cy - dr, dr * 2, dr * 2, 1.5f);
        // specular highlight
        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.fillEllipse (cx - dr * 0.55f, cy - dr * 0.62f, dr * 0.5f, dr * 0.32f);
        // red indicator light
        const float ir = dr * 0.68f;
        const float lx = cx + std::sin (ang) * ir, ly = cy - std::cos (ang) * ir;
        g.setColour (red.withAlpha (0.35f));
        g.fillEllipse (lx - 7, ly - 7, 14, 14);
        g.setColour (red);
        g.fillEllipse (lx - 4, ly - 4, 8, 8);
        return;
    }

    // small knob
    const float tr = r - 3.0f;
    juce::Path track; track.addCentredArc (cx, cy, tr, tr, 0.0f, a0, a1, true);
    g.setColour (juce::Colour (0xff2a1a10));
    g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path val; val.addCentredArc (cx, cy, tr, tr, 0.0f, a0, ang, true);
    g.setColour (accent);
    g.strokePath (val, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float br = r - 9.0f;
    g.setColour (juce::Colour (0x88000000));
    g.fillEllipse (cx - br + 1, cy - br + 2, br * 2, br * 2);
    g.setGradientFill (chrome (cx - br, cy - br, cx + br, cy + br));
    g.fillEllipse (cx - br, cy - br, br * 2, br * 2);
    g.setColour (goldDark);
    g.drawEllipse (cx - br, cy - br, br * 2, br * 2, 1.0f);
    g.setColour (juce::Colour (0xff2a1a10));
    g.drawLine (cx + std::sin (ang) * br * 0.3f, cy - std::cos (ang) * br * 0.3f,
                cx + std::sin (ang) * br * 0.9f, cy - std::cos (ang) * br * 0.9f, 2.5f);
}

void PVLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (box.findColour (juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    juce::Path arrow;
    const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 5, ay - 3, ax + 5, ay - 3, ax, ay + 4);
    g.setColour (orange);
    g.fillPath (arrow);
}

juce::Font PVLookAndFeel::getComboBoxFont (juce::ComboBox&) { return pvFont (13.0f); }
juce::Font PVLookAndFeel::getPopupMenuFont() { return pvFont (14.0f, false); }
juce::Font PVLookAndFeel::getTextButtonFont (juce::TextButton&, int h) { return pvFont (juce::jmin (16.0f, (float) h * 0.55f)); }
juce::Font PVLookAndFeel::getSliderPopupFont (juce::Slider&) { return pvFont (13.0f); }

void PVLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const auto kind = b.getProperties()["kind"].toString();
    if (kind == "flat")
    {
        if (over) { g.setColour (orange.withAlpha (0.12f)); g.fillRoundedRectangle (r, 4.0f); }
        return;
    }
    auto base = kind == "speak" ? red : juce::Colour (0xff3a2414);
    if (down) base = base.darker (0.3f); else if (over) base = base.brighter (0.15f);
    g.setColour (base);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (kind == "speak" ? juce::Colour (0xffff6b6b) : gold.withAlpha (0.6f));
    g.drawRoundedRectangle (r, 5.0f, 1.2f);
}

void PVLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    const auto r = b.getLocalBounds().toFloat();
    const auto led = juce::Rectangle<float> (r.getX() + 2, r.getCentreY() - 7, 14, 14);
    g.setColour (juce::Colour (0xff2a1a10));
    g.fillEllipse (led);
    if (b.getToggleState())
    {
        g.setColour (orange.withAlpha (0.35f)); g.fillEllipse (led.expanded (3));
        g.setColour (orange); g.fillEllipse (led.reduced (2));
    }
    g.setColour (gold.withAlpha (over ? 1.0f : 0.7f));
    g.drawEllipse (led, 1.0f);
    g.setColour (amber);
    g.setFont (pvFont (12.0f));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (22), juce::Justification::centredLeft);
}

void PVLookAndFeel::drawBubble (juce::Graphics& g, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>& body)
{
    g.setColour (screen);
    g.fillRoundedRectangle (body, 4.0f);
    g.setColour (orange);
    g.drawRoundedRectangle (body, 4.0f, 1.0f);
}

//==============================================================================
// Editor
//==============================================================================
PaffettiVoiceEditor::PaffettiVoiceEditor (PaffettiVoiceProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    headCx = kWidth * 0.5f; headCy = 205.0f; headRx = 118.0f; headRy = 140.0f;
    headArea = { headCx - headRx - 12, headCy - 60, headRx * 2 + 24, 210 };

    // --- phrase
    phraseTitle.setText ("PHRASE  (type, then SPEAK or press Enter)", juce::dontSendNotification);
    phraseTitle.setFont (pvFont (11.0f));
    addAndMakeVisible (phraseTitle);

    phraseBox.setMultiLine (true, true);
    phraseBox.setReturnKeyStartsNewLine (false);
    phraseBox.setFont (pvFont (17.0f));
    phraseBox.setText (proc.getPhrase(), false);
    phraseBox.setIndents (8, 8);
    phraseBox.onReturnKey = [this] { speak(); };
    // Japanese needs a font with kana/kanji; Latin text keeps the retro mono look
   #if JUCE_WINDOWS
    static const juce::String jpFont ("Yu Gothic UI");
   #else
    static const juce::String jpFont ("Hiragino Sans");
   #endif
    phraseBox.onTextChange = [this]
    {
        const bool jp = SpeechRenderer::containsJapanese (phraseBox.getText());
        if (jp != phraseIsJapanese)
        {
            phraseIsJapanese = jp;
            phraseBox.applyFontToAllText (jp ? pvFont (17.0f, true, jpFont) : pvFont (17.0f), true);
        }
    };
    phraseIsJapanese = SpeechRenderer::containsJapanese (proc.getPhrase());
    if (phraseIsJapanese) phraseBox.applyFontToAllText (pvFont (17.0f, true, jpFont), true);
    addAndMakeVisible (phraseBox);

    speakButton.getProperties().set ("kind", "speak");
    speakButton.onClick = [this] { speak(); };
    addAndMakeVisible (speakButton);

    statusLabel.setFont (pvFont (11.0f, false));
    statusLabel.setColour (juce::Label::textColourId, green.withAlpha (0.85f));
    statusLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (statusLabel);

    // --- presets
    presetCategory.setFont (pvFont (11.0f));
    presetCategory.setColour (juce::Label::textColourId, orange);
    addAndMakeVisible (presetCategory);

    presetName.getProperties().set ("kind", "flat");
    presetName.setColour (juce::TextButton::textColourOffId, green);
    presetName.onClick = [this] { showPresetMenu(); };
    presetName.setTooltip ("Browse presets");
    addAndMakeVisible (presetName);

    presetPrev.onClick = [this] { const int n = proc.getNumPrograms(); proc.loadPreset ((proc.getCurrentPresetIndex() + n - 1) % n); };
    presetNext.onClick = [this] { const int n = proc.getNumPrograms(); proc.loadPreset ((proc.getCurrentPresetIndex() + 1) % n); };
    addAndMakeVisible (presetPrev);
    addAndMakeVisible (presetNext);

    voiceTitle.setText ("VOICE", juce::dontSendNotification);
    voiceTitle.setFont (pvFont (11.0f));
    addAndMakeVisible (voiceTitle);
    rebuildVoiceList();
    voiceBox.onChange = [this]
    {
        const int idx = voiceBox.getSelectedId() - 1;
        if (idx >= 0 && idx < voiceNames.size())
        {
            shownVoice = voiceNames[idx];
            // picking a voice means "use this voice": leave accent mode (patois keeps working with any voice)
            if (! Accents::usesChosenVoice (proc.getAccent())) proc.setAccent (Accents::off);
            proc.setVoice (shownVoice);
        }
    };
    addAndMakeVisible (voiceBox);

    accentLabel.setText ("ACCENT / DIALECT", juce::dontSendNotification);
    accentLabel.setFont (pvFont (11.0f));
    addAndMakeVisible (accentLabel);
    accentBox.addItemList (Accents::names(), 1);
    accentBox.setTooltip ("Jamaican rewrites your English into patois. The others use a native voice reading your English, for a real accent.");
    addAndMakeVisible (accentBox);
    accentAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, ParamID::accent, accentBox);
    genderBox.addItemList ({ "Female", "Male" }, 1);
    addAndMakeVisible (genderBox);
    genderAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, ParamID::gender, genderBox);

    phrasesButton.onClick = [this] { showPhraseMenu(); };
    phrasesButton.setTooltip ("Ready-made phrases");
    randomButton.onClick  = [this] { randomPhrase(); };
    randomButton.setTooltip ("Generate a new random phrase in the current language / accent");
    addAndMakeVisible (phrasesButton);
    addAndMakeVisible (randomButton);

    // --- knobs
    const auto gold_ = juce::Colour (0xffffb347), green_ = green, aqua_ = aqua;
    sexyKnob    = addKnob (ParamID::sexy, "SEXY", "sexy", red);
    formantKnob = addKnob (ParamID::formant, "FORMANT", "chest", red);
    pitchKnob   = addKnob (ParamID::pitch, "PITCH", "chest", red);
    sexyKnob->label.setFont (pvFont (20.0f));
    sexyKnob->label.setColour (juce::Label::textColourId, juce::Colour (0xffff5a64));
    for (auto* k : { formantKnob, pitchKnob })
    {
        k->label.setFont (pvFont (12.0f));
        k->label.setColour (juce::Label::textColourId, juce::Colour (0xff3a2410));
    }

    addKnob (ParamID::speed,      "SPEED",   "small", gold_);
    addKnob (ParamID::intonation, "MELODY",  "small", gold_);
    addKnob (ParamID::attack,     "ATTACK",  "small", gold_);
    addKnob (ParamID::release,    "RELEASE", "small", gold_);
    addKnob (ParamID::volume,     "VOLUME",  "small", gold_);
    addKnob (ParamID::breath,     "BREATH",  "small", gold_);
    addKnob (ParamID::robot,      "ROBOT",   "small", green_);
    addKnob (ParamID::carrier,    "CARRIER", "small", green_);
    addKnob (ParamID::lofi,       "LO-FI",   "small", green_);
    addKnob (ParamID::ring,       "RING",    "small", green_);
    addKnob (ParamID::ringHz,     "RING HZ", "small", green_);
    addKnob (ParamID::metal,      "METAL",   "small", green_);
    addKnob (ParamID::reverb,     "REVERB",  "small", aqua_);
    addKnob (ParamID::size,       "SIZE",    "small", aqua_);
    addKnob (ParamID::delay,      "DELAY",   "small", aqua_);
    addKnob (ParamID::feedback,   "FEEDBACK","small", aqua_);

    // --- combos / toggles
    auto setupCombo = [this] (juce::ComboBox& box, juce::Label& label, const char* id, const juce::String& text,
                              std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>& att)
    {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
            box.addItemList (choice->choices, 1);
        addAndMakeVisible (box);
        label.setText (text, juce::dontSendNotification);
        label.setFont (pvFont (11.0f));
        addAndMakeVisible (label);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id, box);
    };
    setupCombo (pitchModeBox, pitchModeLabel, ParamID::pitchMode, "PITCH MODE", pitchModeAtt);
    setupCombo (triggerBox,   triggerLabel,   ParamID::trigger,   "TRIGGER",    triggerAtt);
    setupCombo (delayTimeBox, delayTimeLabel, ParamID::delayTime, "TIME",       delayTimeAtt);
    delayTimeLabel.setJustificationType (juce::Justification::centred);
    setupCombo (syncModeBox,   syncModeLabel,   ParamID::syncMode,   "SYNC",          syncModeAtt);
    setupCombo (syncLengthBox, syncLengthLabel, ParamID::syncLength, "PHRASE LENGTH", syncLengthAtt);
    setupCombo (syncGridBox,   syncGridLabel,   ParamID::syncGrid,   "WORD GRID",     syncGridAtt);
    setupCombo (quantizeBox,   quantizeLabel,   ParamID::quantize,   "START ON",      quantizeAtt);
    syncModeBox.setTooltip ("Free: SPEED knob.  Fit Length: phrase lasts exactly PHRASE LENGTH.  Word Grid: every word lands on the grid.  Lock to Song: phrase follows Live's song position.");

    addAndMakeVisible (loopButton);
    loopAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ParamID::loop, loopButton);

    setSize (kWidth, kHeight);
    refreshPresetDisplay();
    startTimerHz (30);
}

PaffettiVoiceEditor::~PaffettiVoiceEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

PaffettiVoiceEditor::Knob* PaffettiVoiceEditor::addKnob (const char* id, const juce::String& text,
                                                         const juce::String& kind, juce::Colour colour)
{
    auto k = std::make_unique<Knob>();
    k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    k->slider.setPopupDisplayEnabled (true, true, this);
    k->slider.getProperties().set ("kind", kind);
    k->slider.getProperties().set ("colour", colour.toString());
    k->slider.setColour (juce::Slider::textBoxTextColourId, amber);
    k->slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
    addAndMakeVisible (k->slider);
    k->label.setText (text, juce::dontSendNotification);
    k->label.setFont (pvFont (11.0f));
    k->label.setJustificationType (juce::Justification::centred);
    k->label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (k->label);
    k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k->slider);
    k->slider.setName (id);
    knobs.push_back (std::move (k));
    return knobs.back().get();
}

void PaffettiVoiceEditor::rebuildVoiceList()
{
    voiceBox.clear (juce::dontSendNotification);
    voiceNames.clear();

    auto voices = SpeechRenderer::getVoices();
    struct Cmp { int compareElements (const TtsVoice& a, const TtsVoice& b) const
    {
        auto rank = [] (const TtsVoice& v) { return v.locale == "en_GB" ? 0 : v.locale == "en_US" ? 1 : v.locale == "it_IT" ? 2 : 3; };
        if (rank (a) != rank (b)) return rank (a) - rank (b);
        if (a.locale != b.locale) return a.locale.compare (b.locale);
        return a.name.compare (b.name);
    } } cmp;
    voices.sort (cmp);

    juce::String lastLocale;
    for (auto& v : voices)
    {
        if (v.locale != lastLocale) { voiceBox.addSectionHeading (localeLabel (v.locale)); lastLocale = v.locale; }
        voiceNames.add (v.name);
        voiceBox.addItem (v.name, voiceNames.size());
    }
    if (voiceNames.isEmpty())
    {
        voiceNames.add (proc.getVoice().isNotEmpty() ? proc.getVoice() : juce::String ("Default"));
        voiceBox.addItem (voiceNames[0], 1);
    }
    shownVoice = proc.getVoice();
    const int idx = voiceNames.indexOf (shownVoice);
    if (idx >= 0) voiceBox.setSelectedId (idx + 1, juce::dontSendNotification);
}

void PaffettiVoiceEditor::refreshPresetDisplay()
{
    const auto& ps = getFactoryPresets();
    shownPreset = proc.getCurrentPresetIndex();
    if (shownPreset < 0 || shownPreset >= (int) ps.size()) return;
    const auto& pr = ps[(size_t) shownPreset];
    presetCategory.setText (juce::String (pr.category).toUpperCase() + "   "
                                + juce::String (shownPreset + 1).paddedLeft ('0', 3) + " / " + juce::String ((int) ps.size()),
                            juce::dontSendNotification);
    presetName.setButtonText (pr.name);
}

void PaffettiVoiceEditor::showPresetMenu()
{
    const auto& ps = getFactoryPresets();
    juce::PopupMenu menu;
    juce::String cat;
    std::unique_ptr<juce::PopupMenu> sub;
    juce::String subName;
    for (int i = 0; i < (int) ps.size(); ++i)
    {
        if (cat != ps[(size_t) i].category)
        {
            if (sub != nullptr) menu.addSubMenu (subName, *sub);
            cat = ps[(size_t) i].category;
            sub = std::make_unique<juce::PopupMenu>();
            subName = cat;
        }
        sub->addItem (i + 1, ps[(size_t) i].name, true, i == proc.getCurrentPresetIndex());
    }
    if (sub != nullptr) menu.addSubMenu (subName, *sub);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetName),
                        [this] (int result) { if (result > 0) proc.loadPreset (result - 1); });
}

juce::String PaffettiVoiceEditor::voiceLanguage() const
{
    const auto loc = SpeechRenderer::localeOf (proc.getVoice());
    return loc.substring (0, 2);
}

void PaffettiVoiceEditor::setPhraseAndSpeak (const juce::String& text)
{
    phraseBox.setText (text, true);
    speak();
}

void PaffettiVoiceEditor::showPhraseMenu()
{
    const auto& lib = Phrases::library();
    juce::PopupMenu menu;
    int id = 1;
    for (auto& cat : lib)
    {
        juce::PopupMenu sub;
        for (auto* ph : cat.phrases) sub.addItem (id++, juce::String (juce::CharPointer_UTF8 (ph)));
        menu.addSubMenu (cat.name, sub);
    }
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&phrasesButton), [this] (int result)
    {
        if (result <= 0) return;
        int id2 = 1;
        for (auto& cat : Phrases::library())
            for (auto* ph : cat.phrases)
                if (id2++ == result)
                {
                    // switch to an accent that can read this phrase, if needed
                    const int a = proc.getAccent();
                    if (cat.suggestedAccent == Accents::jamaican && ! Accents::usesPatois (a))
                        proc.setAccent (Accents::jamaican);
                    else if (cat.suggestedAccent == Accents::italian && a != Accents::italian
                             && ! (Accents::usesChosenVoice (a) && voiceLanguage() == "it"))
                        proc.setAccent (Accents::italian);
                    else if (cat.suggestedAccent == Accents::brazilian && a != Accents::brazilian && a != Accents::portuguese
                             && ! (Accents::usesChosenVoice (a) && voiceLanguage() == "pt"))
                        proc.setAccent (Accents::brazilian);
                    setPhraseAndSpeak (juce::String (juce::CharPointer_UTF8 (ph)));
                    return;
                }
    });
}

void PaffettiVoiceEditor::randomPhrase()
{
    const int a = proc.getAccent();
    juce::String lang = Accents::phraseLanguage (a);
    if (a == Accents::off)
    {
        const auto vl = voiceLanguage();
        if (vl == "it" || vl == "pt" || vl == "ja") lang = vl;
    }
    setPhraseAndSpeak (Phrases::random (lang, rng));
}

void PaffettiVoiceEditor::speak()
{
    proc.speakNow (phraseBox.getText());
}

void PaffettiVoiceEditor::timerCallback()
{
    const float level = proc.getOutputLevel();
    const float target = std::pow (juce::jlimit (0.0f, 1.0f, level * 3.5f), 0.7f);
    mouthLevel += (target - mouthLevel) * (target > mouthLevel ? 0.65f : 0.35f);
    scanPhase  += 0.06f + level * 0.5f;
    glossPhase += 0.07f;
    repaint (headArea.toNearestInt());

    auto st = proc.getStatus();
    if (Accents::usesPatois (proc.getAccent()) && st.startsWith ("Ready"))
        st = "Says: " + proc.getSpokenText();
    if (statusLabel.getText() != st) { statusLabel.setText (st, juce::dontSendNotification); statusLabel.setTooltip (st); }

    if (proc.getCurrentPresetIndex() != shownPreset) refreshPresetDisplay();

    // with an accent active, the menu shows the voice the accent is actually using
    const auto v = Accents::usesChosenVoice (proc.getAccent()) ? proc.getVoice() : proc.getEffectiveVoice();
    if (v != shownVoice)
    {
        shownVoice = v;
        const int idx = voiceNames.indexOf (v);
        if (idx >= 0) voiceBox.setSelectedId (idx + 1, juce::dontSendNotification);
    }
}

//==============================================================================
void PaffettiVoiceEditor::resized()
{
    // left column
    phraseTitle.setBounds (24, 62, 300, 18);
    phraseBox.setBounds (24, 82, 300, 58);
    phrasesButton.setBounds (24, 146, 96, 28);
    randomButton.setBounds (124, 146, 94, 28);
    speakButton.setBounds (222, 146, 102, 28);
    statusLabel.setBounds (20, 175, 308, 16);

    auto placeKnob = [] (Knob* k, int x, int y, int w, int h, int labelH = 16)
    {
        k->slider.setBounds (x, y, w, h - labelH);
        k->label.setBounds (x - 6, y + h - labelH, w + 12, labelH);
    };
    auto find = [this] (const char* id) -> Knob*
    {
        for (auto& k : knobs) if (k->slider.getName() == id) return k.get();
        return nullptr;
    };

    placeKnob (find (ParamID::speed),      24,  232, 70, 84);
    placeKnob (find (ParamID::intonation), 100, 232, 70, 84);
    placeKnob (find (ParamID::attack),     176, 232, 70, 84);
    placeKnob (find (ParamID::release),    252, 232, 70, 84);

    pitchModeLabel.setBounds (24, 330, 140, 16);
    pitchModeBox.setBounds   (24, 348, 140, 28);
    triggerLabel.setBounds   (184, 330, 140, 16);
    triggerBox.setBounds     (184, 348, 140, 28);
    loopButton.setBounds     (24, 390, 120, 26);

    syncModeLabel.setBounds   (24, 448, 140, 16);
    syncModeBox.setBounds     (24, 466, 140, 28);
    syncLengthLabel.setBounds (184, 448, 140, 16);
    syncLengthBox.setBounds   (184, 466, 140, 28);
    syncGridLabel.setBounds   (24, 502, 140, 16);
    syncGridBox.setBounds     (24, 520, 140, 28);
    quantizeLabel.setBounds   (184, 502, 140, 16);
    quantizeBox.setBounds     (184, 520, 140, 28);

    // right column
    presetCategory.setBounds (668, 68, 276, 18);
    presetName.setBounds (668, 88, 276, 38);
    presetPrev.setBounds (668, 132, 44, 30);
    presetNext.setBounds (900, 132, 44, 30);
    voiceTitle.setBounds (656, 178, 300, 16);
    voiceBox.setBounds (656, 194, 300, 28);
    accentLabel.setBounds (656, 226, 300, 16);
    accentBox.setBounds (656, 242, 204, 28);
    genderBox.setBounds (864, 242, 92, 28);

    sexyKnob->slider.setBounds (721, 294, 170, 170);
    sexyKnob->label.setBounds (656, 464, 300, 26);
    placeKnob (find (ParamID::volume), 771, 494, 70, 82);

    // chest knobs
    const int chestY = 476;
    formantKnob->slider.setBounds ((int) headCx - 82 - 46, chestY - 46, 92, 92);
    formantKnob->label.setBounds ((int) headCx - 82 - 50, chestY + 44, 100, 16);
    pitchKnob->slider.setBounds ((int) headCx + 82 - 46, chestY - 46, 92, 92);
    pitchKnob->label.setBounds ((int) headCx + 82 - 50, chestY + 44, 100, 16);

    // bottom row
    const char* row[] = { ParamID::breath, ParamID::robot, ParamID::carrier, ParamID::lofi, ParamID::ring,
                          ParamID::ringHz, ParamID::metal, ParamID::reverb, ParamID::size, ParamID::delay };
    int x = 22;
    const int y = 596, w = 76, h = 94;
    for (auto* id : row) { placeKnob (find (id), x + 4, y, w - 8, h); x += w; }
    delayTimeLabel.setBounds (x + 4, y + 18, 92, 16);
    delayTimeBox.setBounds (x + 4, y + 36, 92, 28);
    x += 100;
    placeKnob (find (ParamID::feedback), x + 4, y, w - 8, h);

    renderStaticLayer();
}

//==============================================================================
void PaffettiVoiceEditor::renderStaticLayer()
{
    const float scale = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay() != nullptr
                          ? (float) juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->scale : 1.0f;
    staticLayer = juce::Image (juce::Image::ARGB, (int) (kWidth * scale), (int) (kHeight * scale), true);
    juce::Graphics g (staticLayer);
    g.addTransform (juce::AffineTransform::scale (scale));

    const float W = (float) kWidth, H = (float) kHeight;
    const float cx = headCx, cy = headCy, rx = headRx, ry = headRy;
    const float horizon = 430.0f;

    // ---- sky
    {
        juce::ColourGradient sky (bg, 0, 0, juce::Colour (0xffe0782a), 0, horizon, false);
        sky.addColour (0.45, juce::Colour (0xff4a200e));
        sky.addColour (0.8, juce::Colour (0xffb4501c));
        g.setGradientFill (sky);
        g.fillRect (0.0f, 0.0f, W, horizon);
    }
    // ---- 80s sun with stripes
    {
        const float sr = 190.0f, sx = cx, sy = horizon - 40.0f;
        juce::Path sun; sun.addEllipse (sx - sr, sy - sr, sr * 2, sr * 2);
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (juce::Rectangle<int> (0, 0, kWidth, (int) horizon));
        juce::ColourGradient sg (juce::Colour (0xffffe08a), sx, sy - sr, juce::Colour (0xffff5a1e), sx, sy + sr * 0.4f, false);
        g.setGradientFill (sg);
        g.fillPath (sun);
        g.setColour (juce::Colour (0xffb4501c));
        for (int i = 0; i < 7; ++i)
        {
            const float yy = sy + 10.0f + (float) i * 18.0f;
            g.fillRect (sx - sr, yy, sr * 2, 3.0f + (float) i * 1.6f);
        }
    }
    // ---- ground + perspective grid
    {
        juce::ColourGradient gr (juce::Colour (0xff2e160a), 0, horizon, bg, 0, H, false);
        g.setGradientFill (gr);
        g.fillRect (0.0f, horizon, W, H - horizon);
        g.setColour (orange.withAlpha (0.35f));
        for (int i = 1; i < 12; ++i)
        {
            const float t = (float) i / 12.0f;
            const float yy = horizon + (H - horizon) * t * t;
            g.drawHorizontalLine ((int) yy, 0.0f, W);
        }
        for (int i = -14; i <= 14; ++i)
            g.drawLine (cx, horizon, cx + (float) i * 90.0f, H, 1.0f);
        g.setColour (juce::Colour (0xffffb347));
        g.drawHorizontalLine ((int) horizon, 0.0f, W);
    }

    // ---- title
    g.setColour (amber);
    g.setFont (pvFont (26.0f));
    g.drawText ("PAFFETTI VOICE", 0, 10, kWidth, 32, juce::Justification::centred);
    g.setColour (orange);
    g.setFont (pvFont (11.0f));
    g.drawText ("BLACK LOOPS  -  TALKING MACHINE", 0, 38, kWidth, 14, juce::Justification::centred);
    g.setColour (amber.withAlpha (0.75f));
    g.drawText ("v" + juce::String (JucePlugin_VersionString), kWidth - 120, 16, 100, 20, juce::Justification::centredRight);

    // ---- panels
    auto panel = [&] (juce::Rectangle<float> r)
    {
        g.setColour (juce::Colour (0xcc120a06));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (gold.withAlpha (0.45f));
        g.drawRoundedRectangle (r, 8.0f, 1.2f);
    };
    panel ({ 14, 56, 320, 136 });
    panel ({ 14, 204, 320, 364 });
    panel ({ 646, 56, 320, 222 });
    panel ({ 646, 284, 320, 298 });
    panel ({ 14, 574, 952, 120 });

    g.setFont (pvFont (11.0f));
    g.setColour (orange);
    g.drawText ("PERFORMANCE", 24, 210, 200, 16, juce::Justification::centredLeft);
    g.drawText ("VOICE", 26, 578, 70, 14, juce::Justification::centredLeft);
    g.drawText ("ROBOT", 26 + 76, 578, 200, 14, juce::Justification::centredLeft);
    g.drawText ("SPACE", 26 + 76 * 7, 578, 200, 14, juce::Justification::centredLeft);
    g.setColour (gold.withAlpha (0.35f));
    g.drawVerticalLine (22 + 76, 580.0f, 688.0f);
    g.drawVerticalLine (22 + 76 * 7, 580.0f, 688.0f);

    g.setColour (orange);
    g.setFont (pvFont (11.0f));
    g.drawText ("TEMPO SYNC", 24, 428, 200, 16, juce::Justification::centredLeft);
    g.setColour (gold.withAlpha (0.35f));
    g.drawHorizontalLine (424, 24.0f, 324.0f);

    // preset screen
    g.setColour (screen);
    g.fillRoundedRectangle (660, 64, 292, 104, 5.0f);
    g.setColour (orange.withAlpha (0.5f));
    g.drawRoundedRectangle (660, 64, 292, 104, 5.0f, 1.0f);
    g.setColour (green.withAlpha (0.06f));
    for (int yy = 66; yy < 166; yy += 3) g.drawHorizontalLine (yy, 662.0f, 950.0f);

    // ---- torso
    {
        juce::Path torso;
        torso.startNewSubPath (cx - 62, 392);
        torso.cubicTo (cx - 110, 396, cx - 146, 410, cx - 150, 450);
        torso.lineTo (cx - 156, 566);
        torso.lineTo (cx + 156, 566);
        torso.lineTo (cx + 150, 450);
        torso.cubicTo (cx + 146, 410, cx + 110, 396, cx + 62, 392);
        torso.closeSubPath();
        g.setColour (juce::Colour (0x66000000));
        g.fillPath (torso, juce::AffineTransform::translation (4, 6));
        g.setGradientFill (chrome (cx - 150, 380, cx + 160, 566));
        g.fillPath (torso);
        g.setColour (goldDark);
        g.strokePath (torso, juce::PathStrokeType (1.5f));

        // chest plate seams
        juce::Path seam;
        seam.startNewSubPath (cx - 138, 420);
        seam.quadraticTo (cx, 402, cx + 138, 420);
        seam.startNewSubPath (cx, 410); seam.lineTo (cx, 566);
        g.setColour (goldDark.withAlpha (0.8f));
        g.strokePath (seam, juce::PathStrokeType (1.2f));
        g.setColour (goldHi.withAlpha (0.35f));
        g.strokePath (seam, juce::PathStrokeType (1.0f), juce::AffineTransform::translation (1, 1));

        // shoulder rivets
        for (float sx : { cx - 138, cx - 118, cx + 118, cx + 138 })
        {
            g.setColour (goldDark); g.fillEllipse (sx - 4, 548, 8, 8);
            g.setColour (goldHi.withAlpha (0.7f)); g.fillEllipse (sx - 2.5f, 549, 3, 3);
        }

        // chest sockets for the two knobs
        for (float kx : { cx - 82.0f, cx + 82.0f })
        {
            const float sr = 50.0f, ky = 476.0f;
            juce::ColourGradient sock (juce::Colour (0xff5a4018), kx, ky - sr, goldHi.withAlpha (0.9f), kx, ky + sr, false);
            g.setGradientFill (sock);
            g.fillEllipse (kx - sr, ky - sr, sr * 2, sr * 2);
            g.setColour (juce::Colour (0xff2a1a10));
            g.fillEllipse (kx - sr + 5, ky - sr + 5, (sr - 5) * 2, (sr - 5) * 2);
        }
    }

    // ---- neck with cables
    {
        for (int i = 0; i < 4; ++i)
        {
            const float yy = cy + ry - 22 + (float) i * 17.0f;
            const float nw = 52.0f + (float) i * 4.0f;
            g.setGradientFill (chrome (cx - nw, yy, cx + nw, yy + 14));
            g.fillRoundedRectangle (cx - nw, yy, nw * 2, 14, 6);
            g.setColour (goldDark);
            g.drawRoundedRectangle (cx - nw, yy, nw * 2, 14, 6, 1.0f);
        }
        const juce::Colour cables[] = { juce::Colour (0xffc0451c), juce::Colour (0xff3a2410), juce::Colour (0xffe8a23a), juce::Colour (0xff3a2410) };
        for (int i = 0; i < 4; ++i)
        {
            const float side = i < 2 ? -1.0f : 1.0f;
            const float off = (float) (i % 2) * 14.0f;
            juce::Path c;
            c.startNewSubPath (cx + side * (40 + off), cy + ry - 30);
            c.cubicTo (cx + side * (80 + off), cy + ry + 6, cx + side * (82 + off), 372, cx + side * (92 + off), 402);
            g.setColour (juce::Colour (0x55000000));
            g.strokePath (c, juce::PathStrokeType (7.0f), juce::AffineTransform::translation (2, 3));
            g.setColour (cables[i]);
            g.strokePath (c, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (juce::Colours::white.withAlpha (0.2f));
            g.strokePath (c, juce::PathStrokeType (1.5f), juce::AffineTransform::translation (-1, -1));
        }
    }

    // ---- ears
    for (float side : { -1.0f, 1.0f })
    {
        const float ex = cx + side * (rx - 4), ey = cy + 8, er = 30.0f;
        g.setGradientFill (chrome (ex - er, ey - er, ex + er, ey + er));
        g.fillEllipse (ex - er, ey - er, er * 2, er * 2);
        g.setColour (goldDark);
        g.drawEllipse (ex - er, ey - er, er * 2, er * 2, 1.5f);
        g.drawEllipse (ex - er * 0.65f, ey - er * 0.65f, er * 1.3f, er * 1.3f, 1.2f);
        g.setColour (juce::Colour (0xff2a1a10));
        for (int i = -2; i <= 2; ++i)
            g.drawLine (ex - er * 0.45f, ey + (float) i * 5.0f, ex + er * 0.45f, ey + (float) i * 5.0f, 1.5f);
        g.setColour (orange);
        g.fillEllipse (ex + side * er * 0.2f - 3, ey - er * 0.78f, 6, 6);
    }

    // ---- head shell
    {
        juce::Path head;
        head.addEllipse (cx - rx, cy - ry, rx * 2, ry * 2);
        g.setColour (juce::Colour (0x77000000));
        g.fillPath (head, juce::AffineTransform::translation (5, 7));
        juce::ColourGradient hg (goldHi, cx - rx * 0.45f, cy - ry * 0.6f, goldDark, cx + rx * 0.9f, cy + ry * 0.95f, true);
        hg.addColour (0.3, gold.brighter (0.1f));
        hg.addColour (0.75, juce::Colour (0xffa07a34));
        g.setGradientFill (hg);
        g.fillPath (head);
        g.setColour (goldDark);
        g.strokePath (head, juce::PathStrokeType (1.6f));

        // forehead seam + temple seams
        juce::Path seams;
        seams.startNewSubPath (cx, cy - ry + 2); seams.lineTo (cx, cy - 46);
        seams.startNewSubPath (cx - rx * 0.92f, cy - 10); seams.quadraticTo (cx, cy - ry * 0.55f, cx + rx * 0.92f, cy - 10);
        seams.startNewSubPath (cx - rx * 0.78f, cy + 40); seams.quadraticTo (cx - rx * 0.55f, cy + ry * 0.75f, cx - 20, cy + ry * 0.97f);
        seams.startNewSubPath (cx + rx * 0.78f, cy + 40); seams.quadraticTo (cx + rx * 0.55f, cy + ry * 0.75f, cx + 20, cy + ry * 0.97f);
        g.setColour (goldDark.withAlpha (0.75f));
        g.strokePath (seams, juce::PathStrokeType (1.3f));
        g.setColour (goldHi.withAlpha (0.4f));
        g.strokePath (seams, juce::PathStrokeType (1.0f), juce::AffineTransform::translation (1, 1));

        // top light
        g.setColour (goldDark); g.fillEllipse (cx - 9, cy - ry - 6, 18, 12);
        g.setColour (orange); g.fillEllipse (cx - 5, cy - ry - 4, 10, 7);

        // big specular highlight
        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.fillEllipse (cx - rx * 0.62f, cy - ry * 0.82f, rx * 0.55f, ry * 0.32f);

        // cheek blush shine (warm)
        g.setColour (orange.withAlpha (0.12f));
        g.fillEllipse (cx - rx * 0.75f, cy + 30, 46, 26);
        g.fillEllipse (cx + rx * 0.75f - 46, cy + 30, 46, 26);

        // nose ridge
        juce::Path nose;
        nose.startNewSubPath (cx, cy + 14);
        nose.lineTo (cx - 9, cy + 52);
        nose.quadraticTo (cx, cy + 57, cx + 9, cy + 52);
        nose.closeSubPath();
        g.setColour (goldDark.withAlpha (0.45f));
        g.fillPath (nose);
        g.setColour (goldHi.withAlpha (0.5f));
        g.drawLine (cx - 1, cy + 16, cx - 7, cy + 50, 1.0f);

        // visor housing
        const juce::Rectangle<float> visor (cx - rx * 0.82f, cy - 38, rx * 1.64f, 44);
        g.setColour (goldDark);
        g.fillRoundedRectangle (visor.expanded (4), 24);
        g.setColour (juce::Colour (0xff120a06));
        g.fillRoundedRectangle (visor, 21);
    }
}

void PaffettiVoiceEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    if (staticLayer.isValid())
        g.drawImage (staticLayer, getLocalBounds().toFloat());
    drawDynamic (g);
}

void PaffettiVoiceEditor::drawDynamic (juce::Graphics& g)
{
    const float cx = headCx, cy = headCy, rx = headRx;
    const juce::Rectangle<float> visor (cx - rx * 0.82f, cy - 38, rx * 1.64f, 44);

    // visor: eye glow + scan line
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path vp; vp.addRoundedRectangle (visor, 21);
        g.reduceClipRegion (vp);

        const float glow = 0.35f + 0.65f * mouthLevel;
        for (float side : { -1.0f, 1.0f })
        {
            const float ex = cx + side * rx * 0.38f, ey = visor.getCentreY();
            juce::ColourGradient eg (orange.withAlpha (glow), ex, ey, orange.withAlpha (0.0f), ex + 34, ey, true);
            g.setGradientFill (eg);
            g.fillEllipse (ex - 34, ey - 16, 68, 32);
            g.setColour (juce::Colour (0xffffd08a).withAlpha (glow));
            g.fillRoundedRectangle (ex - 14, ey - 3, 28, 6, 3);
        }

        const float sweep = 0.5f + 0.5f * std::sin (scanPhase);
        const float sx = visor.getX() + 10 + sweep * (visor.getWidth() - 50);
        juce::ColourGradient sg (orange.withAlpha (0.0f), sx, 0, orange.withAlpha (0.0f), sx + 40, 0, false);
        sg.addColour (0.5, juce::Colour (0xffffb347).withAlpha (0.8f));
        g.setGradientFill (sg);
        g.fillRect (sx, visor.getY(), 40.0f, visor.getHeight());

        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.fillRoundedRectangle (visor.getX() + 14, visor.getY() + 4, visor.getWidth() - 28, 8, 4);
    }

    // lips
    const float sexy = proc.getSexyValue();
    drawLips (g, cx, cy + 86, rx * 0.86f, mouthLevel, sexy, glossPhase);
}
