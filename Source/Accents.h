#pragma once
#include <JuceHeader.h>

//==============================================================================
// Accents / dialects.
// - Jamaican: English is rewritten into Jamaican patois (pronunciation + slang),
//   then read by a voice.
// - The others use a native voice of that language reading your English text,
//   which gives a real accent (Brazilian, Italian, French...).
//==============================================================================
namespace Accents
{
    enum Id
    {
        off = 0, jamaican, patoisAnyVoice, brazilian, portuguese, italian, french, spanish, mexican,
        german, dutch, swedish, japanese, indian, southAfrican, irish, scottish, australian, british, american,
        numAccents
    };

    juce::StringArray names();                    // for the parameter / combo box
    juce::String voicePreferences (int accent, bool male);
    bool usesPatois (int accent);
    bool usesChosenVoice (int accent);            // Off and "Patois - chosen voice"

    // Random-phrase language for an accent ("en", "patois")
    juce::String phraseLanguage (int accent);
}

//==============================================================================
namespace Patois
{
    // English -> Jamaican patois, spelled so a standard English voice pronounces it right.
    // Patois typed directly ("wah gwaan", "irie") is respelled for the voice too.
    juce::String convert (const juce::String& english);
}
