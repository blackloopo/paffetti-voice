#include "Phrases.h"
#include "Accents.h"
#include <cstring>

namespace Phrases
{
const std::vector<Category>& library()
{
    static const std::vector<Category> lib = {
        { "House Music", -1, {
            "Welcome to the house of music", "House is a feeling you can't explain", "From the basement to the stars",
            "Four to the floor, all night long", "This groove belongs to everybody", "One love, one floor, one house",
            "Let the kick drum be your heartbeat", "Deep down in the house tonight", "We came here to jack",
            "Chicago taught us how to move", "The groove is in your soul", "House never sleeps",
            "Sweat, soul and a drum machine", "Hands in the air for the house nation", "Find your freedom on the floor",
            "Every beat is a blessing", "Let the bassline lead you home", "This is a house party for your soul",
            "Underground and proud", "When the music plays, the world disappears", "Strictly for the dancers",
            "Keep the house warm", "The warehouse is our church", "Born in the basement, raised on the floor" } },

        { "Dance Floor", -1, {
            "Move your body", "Don't stop the groove", "Lose control on the dance floor", "Shake it till the sun comes up",
            "Turn the lights down low", "Get lost in the rhythm", "Feet on the floor, hands to the sky",
            "Can you feel the bass?", "Let go and feel it", "Higher and higher", "All night long",
            "Freedom is a dance floor", "We dance until the morning light", "Close your eyes and move",
            "The floor is yours", "Everybody, get down", "Bring the energy", "Louder, louder", "Work it",
            "Let your body talk", "Don't think, just dance", "The night belongs to the dancers" } },

        { "DJ and Vinyl", -1, {
            "Selector, play the next one", "Drop the needle", "Wheel it up and bring it back",
            "Two turntables and a story", "Crate digging since day one", "Vinyl only, all night", "Let the record spin",
            "Play it one more time", "The DJ is the storyteller", "Trust the selector", "Mix it deeper",
            "Ride the fader", "One more record", "This one is for the diggers", "Back to back till sunrise",
            "From the crates to the club", "Flip it to the B-side", "Pitch it down, take it slow", "Cue it up",
            "Black Loops in the mix", "Paffetti on the decks" } },

        { "Deep and Soulful", -1, {
            "Deeper than the ocean", "Let your soul take over", "Warm chords for a cold night", "Feel it deep inside",
            "Soul music for the late hours", "Sweet melody, take me away", "Midnight in the city of dreams",
            "Let the music heal you", "Gentle rhythm, heavy heart", "Everything is love tonight",
            "The groove is a prayer", "Slow down and feel", "Deep house, warm heart", "Lost in the chords" } },

        { "Late Night", -1, {
            "Come closer", "I like the way you move", "Stay with me tonight", "Whisper to me",
            "Just you and the music", "Don't stop", "Feel my heartbeat", "Turn the lights off", "Take your time",
            "I can feel you", "Dance with me", "You and me, until the morning", "Closer to the speaker, closer to me",
            "Mmm, yes", "Touch the sky", "Lose yourself with me" } },

        { "Machine Talk", -1, {
            "I am the machine", "System online", "Synchronizing with the beat", "Initiating dance protocol",
            "Frequency locked", "Rhythm algorithm activated", "We are the drum machines", "Program: party",
            "Error: too much bass", "Analog heart, digital soul", "Calculating groove", "Human after midnight",
            "Sequence start", "Voltage controlled emotion", "Beep. Boop. Dance.", "Transmission from the future",
            "Robots need love too", "Machine funk forever", "Reboot the dance floor", "Battery full, ready to dance" } },

        { "Sound System (Jamaican)", Accents::jamaican, {
            "Big up all di sound system massive", "Wah gwaan, selecta!", "Pull it up, pull it up!",
            "Bass inna yuh chest", "One love, one riddim", "Mi waan hear di dub", "Rewind an come again",
            "Irie vibes inna di dance", "Forward, selecta", "Respect to all di bredren an sistren",
            "Feel di riddim inna yuh soul", "Strictly dub wise", "Soun system culture", "Nuh stop di music",
            "Bless up everybody", "Dis a di heavyweight soun", "Echo inna di valley", "Jah love fi everybody",
            "Fiyah pon di mic", "Gyal dem a dance", "Mek di bass drop", "Inna di dancehall tonight" } },

        { "Italiano", Accents::italian, {
            "Senti la musica", "Balla fino all'alba", "La notte è nostra", "Il basso ti entra nell'anima",
            "Musica house, cuore caldo", "Muovi il corpo", "Chiudi gli occhi e balla", "Più forte!",
            "Questa è casa nostra", "Ritmo profondo, notte infinita", "Vieni più vicino", "Lasciati andare",
            "Dalla cantina alle stelle", "La pista è tua", "Solo vinile stanotte" } },

        { "Brasil", Accents::brazilian, {
            "Sente a música", "Dança até o sol nascer", "A noite é nossa", "Mexe o corpo", "Vem mais perto",
            "Que vibe gostosa", "Sente o grave", "Deixa a música te levar", "Todo mundo na pista",
            "Batida do coração", "Do porão para as estrelas", "Alegria na pista" } },

        { "Japanese", -1, {
            "音楽を感じて", "朝まで踊ろう", "もっと近くに来て", "ベースを感じて", "夜はまだ始まったばかり",
            "目を閉じて踊って", "ダンスフロアは君のもの", "心のビート", "東京の夜", "音楽は愛" } },
    };
    return lib;
}

//==============================================================================
namespace
{
    using List = std::vector<const char*>;
    const char* pick (const List& l, juce::Random& r) { return l[(size_t) r.nextInt ((int) l.size())]; }
    juce::String U (const char* p) { return juce::String (juce::CharPointer_UTF8 (p)); }

    juce::String fill (const char* templ, const std::vector<std::pair<const char*, List>>& slots, juce::Random& r)
    {
        juce::String t = U (templ);
        for (auto& s : slots)
            while (t.contains (s.first))
                t = t.replaceSection (t.indexOf (s.first), (int) strlen (s.first), U (pick (s.second, r)));
        return t;
    }
}

juce::String random (const juce::String& lang, juce::Random& r)
{
    if (lang == "patois")
    {
        static const List t = {
            "Big up all di {ppl} inna di {place}", "Mi waan {v} pon di {n}", "Di {n} a play {how}",
            "Wah gwaan {ppl}, feel di {n}", "{sel} pull it up an come again", "Feel di {n} inna yuh {body}",
            "{ppl} dem a {v} till {time}", "Nuh stop di {n}, {sel}", "Dis a di {adj} {n}", "Mek di {n} {go} {dir}",
            "Bless up {ppl}, {adj} vibes tonight", "Inna di {place} wi {v} till {time}" };
        static const std::vector<std::pair<const char*, List>> slots = {
            { "{ppl}", { "massive", "bredren", "sistren", "yute dem", "crew", "gyal dem", "selecta", "people" } },
            { "{place}", { "dance", "yaad", "street", "basement", "sound system", "session", "city", "valley" } },
            { "{v}", { "dance", "skank", "wine", "move", "rock", "jump", "bubble", "vibe" } },
            { "{n}", { "riddim", "bass", "dub", "music", "drum", "echo", "sound", "vibes", "selection" } },
            { "{how}", { "nice", "loud", "sweet", "heavy", "real deep", "wicked", "all night" } },
            { "{sel}", { "Selecta", "Operator", "Deejay", "Bossman", "Engineer" } },
            { "{body}", { "soul", "chest", "heart", "bones", "foot dem", "spirit" } },
            { "{time}", { "morning", "sun come up", "di light come on", "dawn", "forever" } },
            { "{adj}", { "heavyweight", "irie", "wicked", "sweet", "deep", "mighty", "roots" } },
            { "{go}", { "drop", "roll", "run", "shake", "echo" } },
            { "{dir}", { "deep", "low", "loud", "slow", "inna di dance" } } };
        return fill (pick (t, r), slots, r);
    }

    if (lang == "it")
    {
        static const List t = {
            "Senti il {n} {adj}", "Balla fino {time}", "La musica è il mio {n2}", "{v} il corpo, libera la mente",
            "Nella {place} si balla fino {time}", "Il {n} ti porta {dir}", "Notte {adj}, {n} {adj}",
            "Chiudi gli occhi e senti il {n}", "Questa è la nostra {place}", "Lasciati {v2} dal {n}" };
        static const std::vector<std::pair<const char*, List>> slots = {
            { "{n}", { "basso", "ritmo", "groove", "battito", "suono", "beat" } },
            { "{n2}", { "rifugio", "cuore", "respiro", "destino", "segreto" } },
            { "{adj}", { "profondo", "caldo", "infinito", "dolce", "ipnotico", "magico" } },
            { "{time}", { "all'alba", "al mattino", "alla fine", "a domani" } },
            { "{v}", { "Muovi", "Scuoti", "Libera", "Apri" } },
            { "{v2}", { "portare", "guidare", "cullare", "trasportare" } },
            { "{place}", { "cantina", "pista", "città", "notte", "casa" } },
            { "{dir}", { "lontano", "più in alto", "più a fondo", "a casa" } } };
        return fill (pick (t, r), slots, r);
    }

    if (lang == "pt")
    {
        static const List t = {
            "Sente o {n} {adj}", "Dança até {time}", "A música é o meu {n2}", "{v} o corpo, solta a mente",
            "Na {place} a gente dança até {time}", "Deixa o {n} te levar {dir}", "Noite {adj}, {n} {adj}" };
        static const std::vector<std::pair<const char*, List>> slots = {
            { "{n}", { "grave", "ritmo", "groove", "batida", "som", "beat" } },
            { "{n2}", { "abrigo", "coração", "segredo", "lugar" } },
            { "{adj}", { "profundo", "quente", "sem fim", "gostoso", "hipnótico" } },
            { "{time}", { "o sol nascer", "de manhã", "o fim", "amanhã" } },
            { "{v}", { "Mexe", "Solta", "Balança", "Abre" } },
            { "{place}", { "pista", "festa", "cidade", "noite" } },
            { "{dir}", { "longe", "mais alto", "mais fundo", "pra casa" } } };
        return fill (pick (t, r), slots, r);
    }

    if (lang == "ja")
    {
        static const List t = { "{n}を感じて", "{time}まで踊ろう", "音楽は{n2}", "{place}で踊ろう", "{adj}夜", "目を閉じて{n}を感じて" };
        static const std::vector<std::pair<const char*, List>> slots = {
            { "{n}", { "ベース", "リズム", "グルーヴ", "ビート", "音楽" } },
            { "{n2}", { "愛", "心", "自由", "魔法" } },
            { "{time}", { "朝", "夜明け", "いつ", "永遠" } },
            { "{place}", { "東京", "フロア", "地下", "街" } },
            { "{adj}", { "深い", "熱い", "甘い", "終わらない" } } };
        return fill (pick (t, r), slots, r);
    }

    // English: house / club / electronic
    static const List t = {
        "{verb} your {body} to the {noun}", "Feel the {adj} {noun}", "This is {adj} {genre}",
        "In the {place}, we dance till {time}", "Let the {noun} take you {dir}", "{adjC} {noun}, {adj} {noun2}",
        "Can you feel the {noun}?", "We are the {people} of the {place}", "Lose yourself in the {noun}",
        "The {noun} is the answer", "Move your {body}, free your {mind}", "{genreC} music, {adj} {noun2}",
        "Down in the {place}, the {noun} is {adj}", "Give me {adj} {noun} till {time}", "{adjC} vibes only",
        "Turn up the {noun}", "Every {noun} is a {noun3}", "Love is the {noun3}", "Close your eyes, feel the {noun}" };
    static const std::vector<std::pair<const char*, List>> slots = {
        { "{verb}", { "Move", "Shake", "Lift", "Give", "Free", "Open", "Raise", "Let go" } },
        { "{body}", { "body", "feet", "hands", "soul", "mind", "heart", "hips" } },
        { "{mind}", { "mind", "soul", "spirit", "heart" } },
        { "{noun}", { "groove", "bass", "rhythm", "beat", "music", "kick", "vibe", "feeling", "bassline", "frequency" } },
        { "{noun2}", { "night", "lights", "people", "sound", "dreams", "city", "love" } },
        { "{noun3}", { "message", "prayer", "journey", "promise", "secret", "freedom" } },
        { "{adj}", { "deep", "warm", "endless", "sweet", "heavy", "golden", "underground", "hypnotic", "electric", "analog", "late night", "smooth" } },
        { "{adjC}", { "Deep", "Warm", "Endless", "Sweet", "Heavy", "Golden", "Underground", "Hypnotic", "Electric", "Analog", "Midnight" } },
        { "{genre}", { "house", "techno", "deep house", "garage", "acid", "dub", "disco", "soul" } },
        { "{genreC}", { "House", "Techno", "Garage", "Disco", "Dub", "Soul", "Acid" } },
        { "{place}", { "basement", "warehouse", "club", "city", "dark", "garage", "dance floor", "underground" } },
        { "{people}", { "children", "dancers", "lovers", "people", "family", "freaks" } },
        { "{time}", { "sunrise", "the morning", "the lights come on", "the break of dawn", "forever" } },
        { "{dir}", { "higher", "deeper", "home", "away", "all night", "somewhere new" } } };
    return fill (pick (t, r), slots, r);
}
}
