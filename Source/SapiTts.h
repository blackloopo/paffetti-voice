#pragma once
#include <string>
#include <vector>

// Windows speech engine (Microsoft SAPI 5, including the "OneCore" voices of Windows 10/11).
// Kept apart from JUCE so windows.h / sapi.h stay in their own file.
namespace SapiTts
{
    struct VoiceInfo
    {
        std::string name;     // short name, e.g. "Zira", "Elsa", "Haruka" (UTF-8)
        std::string locale;   // e.g. "en_US", "it_IT"
        std::string gender;   // "Female" / "Male" / ""
    };

    bool available();                                   // true only on Windows
    std::vector<VoiceInfo> listVoices();
    // Renders UTF-8 text with the named voice to a 16-bit WAV file. Returns "" on success, else an error.
    std::string renderToWav (const std::string& voiceName, const std::string& textUtf8, const std::string& wavPathUtf8);
}
