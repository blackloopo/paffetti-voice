#pragma once
#include <JuceHeader.h>

//==============================================================================
// Phrase library (original phrases) + random phrase generator
//==============================================================================
namespace Phrases
{
    struct Category
    {
        const char* name;
        int suggestedAccent;           // Accents::Id to switch to if the current one can't read it (-1 = none)
        std::vector<const char*> phrases;
    };

    const std::vector<Category>& library();

    // lang: "en", "patois", "it", "pt", "ja"
    juce::String random (const juce::String& lang, juce::Random& rng);
}
