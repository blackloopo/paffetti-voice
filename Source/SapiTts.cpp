#include "SapiTts.h"

#if defined (_WIN32)

#ifndef NOMINMAX
 #define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
 #define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <sapi.h>
#include <map>

#pragma comment (lib, "sapi.lib")
#pragma comment (lib, "ole32.lib")

namespace SapiTts
{
namespace
{
    const wchar_t* kCategories[] = {
        L"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Speech_OneCore\\Voices",   // Windows 10/11 voices (many languages)
        L"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Speech\\Voices"            // classic SAPI desktop voices
    };

    struct ComInit
    {
        HRESULT hr;
        ComInit()  { hr = CoInitializeEx (nullptr, COINIT_MULTITHREADED); }
        ~ComInit() { if (SUCCEEDED (hr)) CoUninitialize(); }
    };

    template <typename T> void release (T*& p) { if (p != nullptr) { p->Release(); p = nullptr; } }

    std::string toUtf8 (const wchar_t* w)
    {
        if (w == nullptr) return {};
        const int n = WideCharToMultiByte (CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
        std::string s ((size_t) (n > 0 ? n - 1 : 0), '\0');
        if (n > 1) WideCharToMultiByte (CP_UTF8, 0, w, -1, &s[0], n, nullptr, nullptr);
        return s;
    }

    std::wstring toWide (const std::string& s)
    {
        const int n = MultiByteToWideChar (CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
        std::wstring w ((size_t) (n > 0 ? n - 1 : 0), L'\0');
        if (n > 1) MultiByteToWideChar (CP_UTF8, 0, s.c_str(), -1, &w[0], n);
        return w;
    }

    std::string localeFromLcid (const std::string& langAttr)
    {
        static const std::map<unsigned, const char*> m = {
            { 0x409, "en_US" }, { 0x809, "en_GB" }, { 0xC09, "en_AU" }, { 0x1809, "en_IE" }, { 0x4009, "en_IN" },
            { 0x1009, "en_CA" }, { 0x1C09, "en_ZA" }, { 0x1409, "en_NZ" }, { 0x410, "it_IT" }, { 0x416, "pt_BR" },
            { 0x816, "pt_PT" }, { 0x40C, "fr_FR" }, { 0xC0C, "fr_CA" }, { 0x40A, "es_ES" }, { 0xC0A, "es_ES" },
            { 0x80A, "es_MX" }, { 0x407, "de_DE" }, { 0x413, "nl_NL" }, { 0x41D, "sv_SE" }, { 0x411, "ja_JP" },
            { 0x419, "ru_RU" }, { 0x412, "ko_KR" }, { 0x804, "zh_CN" }, { 0x408, "el_GR" }, { 0x415, "pl_PL" },
            { 0x41F, "tr_TR" }, { 0x406, "da_DK" }, { 0x414, "nb_NO" }, { 0x40B, "fi_FI" } };
        const std::string first = langAttr.substr (0, langAttr.find (';'));
        unsigned lcid = 0;
        try { lcid = (unsigned) std::stoul (first, nullptr, 16); } catch (...) {}
        auto it = m.find (lcid);
        return it != m.end() ? it->second : "xx_XX";
    }

    std::string shortName (std::string n)
    {
        const std::string pre = "Microsoft ";
        if (n.rfind (pre, 0) == 0) n = n.substr (pre.size());
        for (const char* suf : { " Desktop", " Mobile" })
        {
            const std::string s (suf);
            if (n.size() > s.size() && n.compare (n.size() - s.size(), s.size(), s) == 0) n = n.substr (0, n.size() - s.size());
        }
        // "Zira - English (United States)" style names
        const auto dash = n.find (" - ");
        if (dash != std::string::npos) n = n.substr (0, dash);
        return n;
    }

    std::string attr (ISpObjectToken* token, const wchar_t* key)
    {
        std::string result;
        ISpDataKey* attrs = nullptr;
        if (SUCCEEDED (token->OpenKey (L"Attributes", &attrs)) && attrs != nullptr)
        {
            LPWSTR v = nullptr;
            if (SUCCEEDED (attrs->GetStringValue (key, &v)) && v != nullptr) { result = toUtf8 (v); CoTaskMemFree (v); }
            release (attrs);
        }
        return result;
    }

    // Calls fn (token, info) for every voice; stops when fn returns true.
    template <typename Fn>
    void forEachVoice (Fn&& fn)
    {
        for (auto* cat : kCategories)
        {
            ISpObjectTokenCategory* category = nullptr;
            if (FAILED (CoCreateInstance (CLSID_SpObjectTokenCategory, nullptr, CLSCTX_ALL, IID_ISpObjectTokenCategory, (void**) &category)))
                continue;
            IEnumSpObjectTokens* tokens = nullptr;
            if (SUCCEEDED (category->SetId (cat, FALSE)) && SUCCEEDED (category->EnumTokens (nullptr, nullptr, &tokens)) && tokens != nullptr)
            {
                ISpObjectToken* token = nullptr;
                ULONG fetched = 0;
                bool stop = false;
                while (! stop && tokens->Next (1, &token, &fetched) == S_OK && token != nullptr)
                {
                    VoiceInfo vi;
                    vi.name   = shortName (attr (token, L"Name"));
                    vi.locale = localeFromLcid (attr (token, L"Language"));
                    vi.gender = attr (token, L"Gender");
                    if (! vi.name.empty()) stop = fn (token, vi);
                    release (token);
                }
                release (tokens);
            }
            release (category);
        }
    }
}

bool available() { return true; }

std::vector<VoiceInfo> listVoices()
{
    ComInit com;
    std::vector<VoiceInfo> out;
    forEachVoice ([&] (ISpObjectToken*, const VoiceInfo& vi)
    {
        for (auto& v : out) if (v.name == vi.name) return false;   // same voice in both lists
        out.push_back (vi);
        return false;
    });
    return out;
}

std::string renderToWav (const std::string& voiceName, const std::string& textUtf8, const std::string& wavPathUtf8)
{
    ComInit com;
    ISpVoice* voice = nullptr;
    if (FAILED (CoCreateInstance (CLSID_SpVoice, nullptr, CLSCTX_ALL, IID_ISpVoice, (void**) &voice)) || voice == nullptr)
        return "Windows speech engine not available";

    // pick the voice
    bool found = voiceName.empty();
    forEachVoice ([&] (ISpObjectToken* token, const VoiceInfo& vi)
    {
        if (vi.name != voiceName) return false;
        found = SUCCEEDED (voice->SetVoice (token));
        return found;
    });
    if (! found) { release (voice); return "Voice not available: " + voiceName; }

    ISpStream* stream = nullptr;
    if (FAILED (CoCreateInstance (CLSID_SpStream, nullptr, CLSCTX_ALL, IID_ISpStream, (void**) &stream)) || stream == nullptr)
    {
        release (voice);
        return "Could not create the audio stream";
    }

    WAVEFORMATEX wfx {};
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = 1;
    wfx.nSamplesPerSec = 22050;
    wfx.wBitsPerSample = 16;
    wfx.nBlockAlign = (WORD) (wfx.nChannels * wfx.wBitsPerSample / 8);
    wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;

    const std::wstring path = toWide (wavPathUtf8);
    std::string err;
    if (FAILED (stream->BindToFile (path.c_str(), SPFM_CREATE_ALWAYS, &SPDFID_WaveFormatEx, &wfx, 0)))
        err = "Could not write the speech file";
    else
    {
        voice->SetOutput (stream, TRUE);
        const std::wstring text = toWide (textUtf8);
        if (FAILED (voice->Speak (text.c_str(), SPF_DEFAULT | SPF_IS_NOT_XML, nullptr)))
            err = "The voice could not speak this text";
        voice->WaitUntilDone (30000);
        stream->Close();
    }
    release (stream);
    release (voice);
    return err;
}
}

#else   // not Windows: the Mac uses `say`, see SpeechRenderer.cpp

namespace SapiTts
{
bool available() { return false; }
std::vector<VoiceInfo> listVoices() { return {}; }
std::string renderToWav (const std::string&, const std::string&, const std::string&) { return "Windows only"; }
}

#endif
