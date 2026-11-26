cmake_minimum_required(VERSION 3.22)

project(PaffettiVoice VERSION 0.6.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version")

# Windows: static runtime, so the installer needs no extra Microsoft packages
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Copy the plugin into the system plug-in folder after building (off on the build servers)
option(PV_COPY_AFTER_BUILD "Copy the plugin to the system plug-in folder after building" ON)

# JUCE location: by default ~/Documents/JUCE (override with -DJUCE_DIR=...)
if(NOT DEFINED JUCE_DIR)
    set(JUCE_DIR "$ENV{HOME}/Documents/JUCE")
endif()

add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")

juce_add_plugin(PaffettiVoice
    COMPANY_NAME "Black Loops"
    PLUGIN_MANUFACTURER_CODE Blkl
    PLUGIN_CODE PfVc
    FORMATS VST3
    PRODUCT_NAME "Paffetti Voice"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD ${PV_COPY_AFTER_BUILD}
    VST3_CATEGORIES Instrument Synth)

juce_generate_juce_header(PaffettiVoice)

target_sources(PaffettiVoice PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/SpeechRenderer.cpp
    Source/Presets.cpp
    Source/Accents.cpp
    Source/Phrases.cpp
    Source/SapiTts.cpp)

target_compile_definitions(PaffettiVoice PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

# phrases contain accented letters and Japanese: compile them as UTF-8 on Windows too
target_compile_options(PaffettiVoice PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
if(WIN32)
    target_link_libraries(PaffettiVoice PRIVATE sapi ole32)
endif()

target_link_libraries(PaffettiVoice
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
