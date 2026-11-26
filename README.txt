PAFFETTI VOICE  v0.6  -  Black Loops
=====================================

A VST3 instrument for Ableton Live. Type a phrase, pick a voice, press SPEAK,
then play it from MIDI: every note sings the phrase on that pitch, chords stack it.
The voices come from the macOS speech engine (no internet needed).


BUILD (Terminal, one command at a time)
---------------------------------------

1) Type   cd   followed by a space, then DRAG the "Paffetti Voice" folder
   into the Terminal window, and press Enter.

2) Paste and press Enter:

/Applications/CMake.app/Contents/bin/cmake -B build -DCMAKE_BUILD_TYPE=Release

3) Paste and press Enter (takes a few minutes the first time):

/Applications/CMake.app/Contents/bin/cmake --build build --config Release -j 8

When it finishes, the plugin is copied automatically to the standard VST3 folder
(Library/Audio/Plug-Ins/VST3/Paffetti Voice.vst3). In Live: Preferences >
Plug-ins > Rescan, then find "Paffetti Voice" under Plug-ins > Black Loops.

The build uses JUCE from Documents/JUCE, the same as your other plugins.


BETTER VOICES (recommended)
---------------------------
System Settings > Accessibility > Spoken Content > System Voice > Manage Voices...
Download the female voices you like, in their Premium or Enhanced versions:
  English (UK): Serena, Kate, Stephanie, Martha     Scottish: Fiona   Irish: Moira
  English (US): Samantha, Ava, Allison, Zoe, Susan, Victoria, Nicky
  Italiano:     Federica, Alice, Paola
  plus French, Spanish, German, Portuguese... for the International presets.
The plugin automatically uses the Premium/Enhanced version when it's installed.
Robot presets use the classic Mac voices (Fred, Ralph, Zarvox, Trinoids, Whisper).
If a preset's voice isn't installed, it falls back to the closest one installed.
After downloading new voices, close and reopen Live so the list refreshes.

PHRASES / RANDOM
PHRASES  176 ready phrases in 10 groups: House Music, Dance Floor, DJ and Vinyl,
         Deep and Soulful, Late Night, Machine Talk, Sound System (Jamaican),
         Italiano, Brasil, Japanese. Pick one and she says it straight away.
RANDOM   writes a new phrase every press, in the language of the accent/voice:
         English club phrases, Jamaican sound-system talk, Italian,
         Portuguese or Japanese.

ACCENT / DIALECT  (with Female / Male)
Jamaican              your English is rewritten into patois (pronunciation and
                      slang: "my friend" -> "mi bredren", "the" -> "di"...).
                      The status line shows what she actually says.
Patois - chosen voice the same patois, read by the voice you pick in the menu
Brazilian, Portuguese, Italian, French, Spanish, Mexican, German, Dutch, Swedish,
Japanese, Indian, South African, Irish, Scottish, Australian, British, American:
                      a native voice of that country reads your English, so you
                      get a real accent.
There is no Jamaican voice on the Mac: the Jamaican sound comes from the patois
rewrite. Download more voices (also male ones: Luca, Thomas, Jorge, Rishi...)
in Manage Voices; if a male voice isn't installed the female one is used.
Choosing a voice in the VOICE menu switches ACCENT back to Off.

JAPANESE
Type Japanese (hiragana, katakana or kanji) in the phrase box: the plugin
recognises it and switches to a Japanese voice by itself (Kyoko, O-Ren, Otoya),
then goes back to your voice when you type English or Italian again.
Download Kyoko (Enhanced) in Manage Voices > Japanese for the best quality.
The "Japanese" preset category is ready for it.

VERSION
The version number is shown at the top right of the panel. If Live shows an
older number after a rebuild, quit Live completely and open it again.


HOW IT WORKS
------------
PHRASE     type, then SPEAK (or Enter). She says it once so you can hear it.
MIDI       each note plays the phrase on that pitch; chords up to 12 voices.
           Sustain pedal and pitch bend (+/-2 st) work.
PITCH MODE Notes    = she sings on the note you play (MELODY sets how much
                      of her natural speech melody is kept: 0 = robot-flat)
           Original = her natural voice, transposed by the note (C3 = original)
TRIGGER    Restart  = each note starts the phrase from the top
           Continue = new notes pick up where the phrase already is
LOOP       repeats the phrase while you hold the note

SEXY       the big red knob: slower and lower delivery, breathier tone,
           close-mic warmth, smoother upper mids, airy top, gentle smooth
           compression, intimate reverb, a breath-in at the start, and the
           lips pout. No distortion. Every preset has its own starting point.
FORMANT    (left chest knob) moves the voice character up/down without
           changing the pitch.
PITCH      (right chest knob) transposes +/- 24 semitones.

VOICE row  BREATH   0-60%: softer top harmonics + air (breathy voice)
                    60-100%: turns into a whisper
ROBOT row  ROBOT    vocoder: a synth sings her words on exactly the pitch she
                    sings; turning it up also flattens her melody (monotone robot).
                    Consonants (s, t, sh) switch to noise like a real vocoder.
           CARRIER  vocoder synth tone: 0 = saw (talkbox), 100 = pulse (disco)
           LO-FI    sample-rate + bit crush (Speak & Spell)
           RING / RING HZ   ring modulator (sci-fi, low Hz = Dalek)
           METAL    metallic comb resonance
SPACE row  REVERB / SIZE, DELAY (synced to Live's tempo) / TIME / FEEDBACK

TEMPO SYNC (follows Live's tempo)
SYNC          Free         = SPEED knob sets the pace (manual)
              Fit Length   = the whole phrase lasts exactly PHRASE LENGTH
              Word Grid    = every word / syllable starts on the WORD GRID
                             (1/4, 1/8, 1/16, triplets, dotted) - robotic, rhythmic
              Lock to Song = the phrase follows Live's song position and repeats
                             every PHRASE LENGTH: press a key anywhere and she is
                             exactly where she would be in the bar
PHRASE LENGTH 1/2 beat ... 4 bars (for Fit Length and Lock to Song)
START ON      Off / 1/16 / 1/8 / 1/4 / 1 Bar: a note waits for the next grid
              line of the song before she starts (when Live is playing)

145 presets in 12 categories - see PRESETS.txt.
Click the preset name to open the browser, or use < >.
Live's own preset list (the program list) shows them too.

If typing in the phrase box triggers Live shortcuts, click inside the box first.
