#include "Accents.h"
#include <regex>
#include <map>

namespace Accents
{
struct Def
{
    const char* name;
    const char* female;
    const char* male;
};

// Voice names are tried in order; a locale code (xx_YY) matches any voice of that language.
// Mac names first, then Windows names; "Name@xx_YY" limits a name to one language.
static const Def defs[numAccents] = {
    { "Off (voice menu)",        "",                                                         "" },
    { "Jamaican",                "Tessa;Moira;Karen;Samantha;Hazel;Susan;en_ZA;en_GB",       "Daniel@en_GB;Lee;Rishi;Alex;Fred;George;Ravi;David;en_GB" },
    { "Patois - chosen voice",   "",                                                         "" },
    { "Brazilian",               "Luciana;Maria@pt_BR;pt_BR",                                "Felipe;Daniel@pt_BR;Luciana;Maria@pt_BR;pt_BR" },
    { "Portuguese",              "Joana;Catarina;Helia;pt_PT",                               "Joaquim;Joana;Helia;pt_PT" },
    { "Italian",                 "Federica;Alice;Paola;Emma;Elsa;it_IT",                     "Luca;Cosimo;Alice;Elsa;it_IT" },
    { "French",                  "Audrey;Aurelie;Amelie;Marie;Hortense;Julie;fr_FR",         "Thomas;Jacques;Paul;Audrey;fr_FR" },
    { "Spanish",                 "Monica;Marisol;Helena;Laura;es_ES",                        "Jorge;Pablo;Monica;Helena;es_ES" },
    { "Mexican",                 "Paulina;Sabina;es_MX",                                     "Juan;Raul;Paulina;Sabina;es_MX" },
    { "German",                  "Anna;Petra;Helena@de_DE;Hedda;Katja;de_DE",                "Markus;Yannick;Stefan;Anna;Hedda;de_DE" },
    { "Dutch",                   "Claire;Ellen;nl_NL",                                       "Xander;Frank@nl_NL;Claire;nl_NL" },
    { "Swedish",                 "Alva;Klara;sv_SE",                                         "Oskar;Bengt;Alva;sv_SE" },
    { "Japanese",                "Kyoko;O-Ren;O-ren;Haruka;Ayumi;Sayaka;ja_JP",              "Otoya;Hattori;Ichiro;Kyoko;Haruka;ja_JP" },
    { "Indian",                  "Veena;Isha;Lekha;Heera;en_IN",                             "Rishi;Ravi;Veena;Heera;en_IN" },
    { "South African",           "Tessa;en_ZA;Hazel;en_GB",                                  "Tessa;en_ZA;George;en_GB" },
    { "Irish",                   "Moira;en_IE",                                              "Sean;Moira;en_IE" },
    { "Scottish",                "Fiona;Hazel;en_GB",                                        "Fiona;George;en_GB" },
    { "Australian",              "Karen;Catherine;en_AU",                                    "Lee;Gordon;James;Karen;Catherine;en_AU" },
    { "British",                 "Serena;Kate;Stephanie;Martha;Hazel;Susan;en_GB",           "Daniel@en_GB;Arthur;Oliver;George;en_GB" },
    { "American",                "Samantha;Ava;Allison;Zoe;Zira;Aria;en_US",                 "Alex;Tom;Evan;Nathan;Aaron;Fred;David;Mark;Guy;en_US" },
};

juce::StringArray names()
{
    juce::StringArray a;
    for (auto& d : defs) a.add (d.name);
    return a;
}

juce::String voicePreferences (int accent, bool male)
{
    accent = juce::jlimit (0, numAccents - 1, accent);
    return male ? juce::String (defs[accent].male) : juce::String (defs[accent].female);
}

bool usesPatois (int accent)      { return accent == jamaican || accent == patoisAnyVoice; }
bool usesChosenVoice (int accent) { return accent == off || accent == patoisAnyVoice; }

juce::String phraseLanguage (int accent) { return usesPatois (accent) ? "patois" : "en"; }
}

//==============================================================================
namespace Patois
{
namespace
{
    struct Rep { const char* from; const char* to; };

    // multi-word English -> patois (applied first, longest first)
    const Rep phrases[] = {
        { "what is going on", "wah gwaan" }, { "what's going on", "wah gwaan" }, { "whats going on", "wah gwaan" },
        { "what's up", "wah gwaan" }, { "whats up", "wah gwaan" },
        { "how are you doing", "how yuh stay" }, { "how are you", "how yuh stay" },
        { "i am going to", "mi a go" }, { "i'm going to", "mi a go" }, { "im going to", "mi a go" },
        { "are going to", "a go" }, { "is going to", "a go" }, { "going to", "a go" }, { "gonna", "a go" },
        { "want to", "waan" }, { "wanna", "waan" }, { "have to", "haffi" }, { "got to", "haffi" }, { "gotta", "haffi" },
        { "i am", "mi a" }, { "i'm", "mi a" }, { "you are", "yuh a" }, { "you're", "yuh a" },
        { "we are", "wi a" }, { "we're", "wi a" }, { "they are", "dem a" }, { "they're", "dem a" },
        { "it is", "a" }, { "it's", "a" },
        { "do not", "nuh" }, { "don't", "nuh" }, { "dont", "nuh" }, { "does not", "nuh" }, { "doesn't", "nuh" },
        { "did not", "neva" }, { "didn't", "neva" }, { "is not", "nuh" }, { "isn't", "nuh" },
        { "are not", "nuh" }, { "aren't", "nuh" }, { "cannot", "cyaan" }, { "can not", "cyaan" }, { "can't", "cyaan" },
        { "will not", "nah go" }, { "won't", "nah go" },
        { "right now", "right yah now" }, { "sound system", "soun system" }, { "all right", "aright" },
        { "thank you", "tenk yuh" }, { "a lot of", "nuff" }, { "lots of", "nuff" }, { "a lot", "nuff" },
        { "the best", "di bess" }, { "everyone", "everybody" }, { "pay attention", "tek time" },
    };

    // single words English -> patois
    const std::map<std::string, std::string>& words()
    {
        static const std::map<std::string, std::string> m = {
            { "the", "di" }, { "this", "dis" }, { "that", "dat" }, { "these", "dese" }, { "those", "dose" },
            { "them", "dem" }, { "they", "dem" }, { "their", "dem" }, { "there", "deh" }, { "here", "yah" },
            { "then", "den" }, { "than", "dan" }, { "though", "do" },
            { "my", "mi" }, { "me", "mi" }, { "i", "mi" }, { "you", "yuh" }, { "your", "yuh" }, { "ya", "yuh" },
            { "yourself", "yuhself" }, { "we", "wi" }, { "our", "wi" }, { "us", "wi" },
            { "he", "im" }, { "him", "im" }, { "his", "im" }, { "she", "shi" }, { "her", "har" },
            { "what", "wah" }, { "where", "weh" }, { "when", "wen" }, { "with", "wid" }, { "without", "widout" },
            { "for", "fi" }, { "nothing", "nutten" }, { "something", "sumting" }, { "everything", "everyting" },
            { "anything", "anyting" }, { "think", "tink" }, { "thing", "ting" }, { "things", "tings" },
            { "three", "tree" }, { "through", "tru" }, { "thank", "tenk" }, { "thanks", "tenks" },
            { "children", "pickney" }, { "child", "pickney" }, { "kid", "pickney" }, { "kids", "pickney" },
            { "little", "likkle" }, { "small", "likkle" }, { "look", "luk" },
            { "girl", "gyal" }, { "girls", "gyal dem" }, { "boy", "bwoy" }, { "boys", "bwoy dem" },
            { "friend", "bredren" }, { "friends", "bredren dem" }, { "brother", "bredda" }, { "brothers", "bredren" },
            { "sister", "sistren" }, { "sisters", "sistren" }, { "woman", "ooman" }, { "women", "ooman dem" },
            { "people", "people dem" }, { "very", "well" }, { "really", "real" },
            { "okay", "irie" }, { "ok", "irie" }, { "good", "gud" }, { "great", "wicked" },
            { "yes", "yeah man" }, { "no", "nah" }, { "not", "nuh" }, { "never", "neva" }, { "ever", "eva" },
            { "over", "ova" }, { "better", "betta" }, { "water", "wata" }, { "mother", "madda" }, { "mom", "madda" },
            { "father", "faada" }, { "dad", "faada" }, { "eat", "nyam" }, { "tired", "tiad" },
            { "just", "jus" }, { "must", "mus" }, { "first", "fus" }, { "best", "bess" }, { "last", "lass" },
            { "and", "an" }, { "around", "roun" }, { "ground", "groun" }, { "sound", "soun" }, { "down", "dung" },
            { "home", "yaad" }, { "house", "yaad" }, { "love", "luv" }, { "is", "" }, { "are", "a" }, { "am", "a" },
            { "has", "have" }, { "understand", "overstand" }, { "rhythm", "riddim" }, { "selector", "selecta" },
            { "going", "go" }, { "everybody", "everybody" }, { "music", "music" }, { "big", "big" },
            { "listen", "lissen" }, { "hear", "hear" }, { "other", "odda" }, { "together", "togedda" },
            { "night", "night" }, { "tonight", "tonight" }, { "car", "cyar" }, { "can", "can" }, { "about", "bout" },
            { "because", "cause" }, { "cause", "cause" }, { "before", "before" }, { "after", "afta" },
            { "want", "waan" }, { "in", "inna" }, { "into", "inna" }, { "on", "pon" }, { "say", "seh" },
            { "make", "mek" }, { "take", "tek" }, { "give", "gi" }, { "dj", "deejay" }, { "street", "street" }, { "dancing", "dancin" }, { "feeling", "feelin" }, { "something's", "sumting" },
        };
        return m;
    }

    // patois spelling -> how a standard English voice should read it
    const std::map<std::string, std::string>& sayAs()
    {
        static const std::map<std::string, std::string> m = {
            { "di", "dee" }, { "mi", "mee" }, { "fi", "fee" }, { "shi", "shee" }, { "wi", "wee" },
            { "gwaan", "gwahn" }, { "waan", "wahn" }, { "cyaan", "kyahn" }, { "irie", "eye ree" },
            { "yute", "yoot" }, { "youth", "yoot" }, { "bredren", "bred ren" }, { "sistren", "sis tren" },
            { "nyam", "nyahm" }, { "likkle", "lickle" }, { "pickney", "pick nee" }, { "yaad", "yahd" },
            { "yard", "yahd" }, { "gyal", "gyahl" }, { "bwoy", "bwoi" }, { "ooman", "oo man" },
            { "bashment", "bash ment" }, { "riddim", "rid dim" }, { "selecta", "seleck tah" },
            { "aright", "ah right" }, { "faada", "fah dah" }, { "wata", "wah tah" }, { "tiad", "tie ahd" },
            { "luk", "look" }, { "haffi", "haffee" }, { "nuh", "nuh" }, { "dung", "dung" }, { "har", "hah" },
            { "wah", "wah" }, { "weh", "weh" }, { "deh", "deh" }, { "yah", "yah" }, { "seh", "seh" },
            { "inna", "inna" }, { "pon", "pon" }, { "dem", "dem" }, { "tek", "tek" }, { "mek", "mek" },
            { "nuff", "nuff" }, { "wicked", "wicked" }, { "bess", "bess" }, { "fus", "fuss" }, { "jah", "jah" },
            { "rastafari", "rasta far eye" }, { "babylon", "baby lon" }, { "duppy", "duppy" }, { "zion", "zye on" },
            { "ya", "yah" }, { "yuh", "yuh" }, { "unu", "oo noo" }, { "wha", "wah" }, { "fiyah", "fire" },
            { "bumbaclaat", "bumba clot" }, { "bloodclaat", "blood clot" }, { "rassclaat", "rass clot" },
            { "overstand", "over stand" }, { "cyar", "kyar" }, { "ting", "ting" }, { "tings", "tings" },
            { "forward", "farward" }, { "massive", "massive" }, { "crew", "crew" }, { "vibes", "vibes" },
        };
        return m;
    }

    bool isWordChar (juce::juce_wchar c) { return juce::CharacterFunctions::isLetterOrDigit (c) || c == '\''; }

    std::string ruleBased (const std::string& w)
    {
        std::string r = w;
        const size_t n = r.size();
        if (n <= 2) return r;
        if (r.rfind ("th", 0) == 0) r = "t" + r.substr (2);                          // think -> tink
        for (size_t p = r.find ("th", 1); p != std::string::npos; p = r.find ("th", p + 1))
            r.replace (p, 2, p + 2 == r.size() ? "t" : "d");                         // other -> odder, mouth -> mout
        if (r.size() > 4 && r.compare (r.size() - 3, 3, "ing") == 0) r = r.substr (0, r.size() - 3) + "in";
        else if (r.size() > 3 && r.compare (r.size() - 2, 2, "er") == 0) r = r.substr (0, r.size() - 2) + "a";
        else if (r.size() > 3 && r.compare (r.size() - 2, 2, "nd") == 0) r = r.substr (0, r.size() - 1);
        else if (r.size() > 3 && r.compare (r.size() - 2, 2, "st") == 0) r = r.substr (0, r.size() - 1);
        return r;
    }
}

juce::String convert (const juce::String& english)
{
    // 1) phrases
    std::string s = english.toLowerCase().replaceCharacter (0x2019, '\'').toStdString();
    for (auto& rep : phrases)
    {
        const std::regex re (std::string ("\\b") + rep.from + "\\b");
        s = std::regex_replace (s, re, rep.to);
    }

    // 2) words: english -> patois, then patois -> say-as
    const juce::String in (juce::CharPointer_UTF8 (s.c_str()));
    juce::String out;
    int i = 0;
    const int len = in.length();
    while (i < len)
    {
        if (! isWordChar (in[i])) { out << juce::String::charToString (in[i]); ++i; continue; }
        int j = i;
        while (j < len && isWordChar (in[j])) ++j;
        std::string w = in.substring (i, j).toStdString();
        i = j;

        auto it = words().find (w);
        std::string p = it != words().end() ? it->second : ruleBased (w);

        // say-as may apply word by word (p can be "gyal dem")
        juce::StringArray parts;
        parts.addTokens (juce::String (p), " ", "");
        juce::StringArray said;
        for (auto& part : parts)
        {
            auto sa = sayAs().find (part.toStdString());
            said.add (sa != sayAs().end() ? juce::String (sa->second) : part);
        }
        out << said.joinIntoString (" ");
    }

    // tidy spaces
    while (out.contains ("  ")) out = out.replace ("  ", " ");
    return out.replace (" ,", ",").replace (" .", ".").trim();
}
}
