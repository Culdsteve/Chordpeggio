cmake_minimum_required (VERSION 3.22)
project (Chordpeggio VERSION 12.0.0 LANGUAGES C CXX)

set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
if (MSVC)
    set (CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

option (CHORDPEGGIO_BUILD_PLUGIN "Build the JUCE plugin" ON)

# ---------------------------------------------------------------------------
# Core engine (no JUCE): sequencer, theory, presets, hybrid synth, offline render
add_library (chordpeggio_engine STATIC
    Source/Engine/Theory.cpp
    Source/Engine/Pattern.cpp
    Source/Engine/Presets.cpp
    Source/Engine/LinePresets.cpp
    Source/Engine/Engine.cpp
    Source/Engine/HybridSynth.cpp
    Source/Engine/OfflineRender.cpp
    Source/Engine/Mixer.cpp
    Source/Engine/Variation.cpp
    Source/Engine/SoundFont.cpp
    Source/Engine/TrackFx.cpp)
target_include_directories (chordpeggio_engine PUBLIC Source/Engine)
set_target_properties (chordpeggio_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Command-line demo renderer + self tests
add_executable (chordpeggio_render Tools/render_demos.cpp)
target_link_libraries (chordpeggio_render PRIVATE chordpeggio_engine)
add_executable (measure_loudness Tools/measure_loudness.cpp)
target_link_libraries (measure_loudness PRIVATE chordpeggio_engine)
enable_testing()
add_test (NAME engine_checks COMMAND chordpeggio_render ${CMAKE_BINARY_DIR}/demo_out)

if (NOT CHORDPEGGIO_BUILD_PLUGIN)
    return()
endif()

# ---------------------------------------------------------------------------
# moduleinfo.json generation runs the built plugin, which is impossible when cross-compiling
if (CMAKE_CROSSCOMPILING)
    set (CHORDPEGGIO_VST3_MANIFEST FALSE)
else()
    set (CHORDPEGGIO_VST3_MANIFEST TRUE)
endif()

# JUCE (fetched automatically; pass -DFETCHCONTENT_SOURCE_DIR_JUCE=<path> to use a local copy)
include (FetchContent)
FetchContent_Declare (JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable (JUCE)

juce_add_plugin (Chordpeggio
    COMPANY_NAME "Chordpeggio"
    COMPANY_COPYRIGHT "Chordpeggio"
    DESCRIPTION "Chordpeggio fantasy orchestral MIDI sequencer"
    BUNDLE_ID "com.chordpeggio.plugin"
    PLUGIN_MANUFACTURER_CODE Cpgo
    PLUGIN_CODE Cpg1
    FORMATS VST3 Standalone
    PRODUCT_NAME "Chordpeggio"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Generator
    VST3_AUTO_MANIFEST ${CHORDPEGGIO_VST3_MANIFEST}
    DESCRIPTION "Chord + arpeggio sequencer instrument")

juce_generate_juce_header (Chordpeggio)

target_sources (Chordpeggio PRIVATE
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.cpp
    Source/Plugin/SequencerGrid.cpp
    Source/Plugin/SectionPanel.cpp
    Source/Plugin/MixerPanel.cpp
    Source/Plugin/FxPanel.cpp
    Source/Plugin/SynthPanel.cpp
    Source/Plugin/Theme.cpp
    Source/Plugin/InstrumentHost.cpp
    Source/Plugin/AudioExport.cpp
    Source/Plugin/FactoryPresets.cpp)

target_compile_definitions (Chordpeggio PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_PLUGINHOST_VST3=1
    JUCE_PLUGINHOST_AU=0
    JUCE_USE_LAME_AUDIO_FORMAT=1
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries (Chordpeggio
    PRIVATE
        chordpeggio_engine
        juce::juce_audio_utils
        juce::juce_audio_processors
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if (WIN32)
    target_link_libraries (Chordpeggio PRIVATE mfuuid ole32)
endif()

# ---------------------------------------------------------------------------
# Out-of-process plug-in scanner: Chordpeggio scans each VST3 in this helper so a crashing
# plug-in can't take the host down. Ship it next to Chordpeggio.exe and inside
# Chordpeggio.vst3/Contents/x86_64-win/.
# Version info and the same link-time optimisation as the plug-in: unused JUCE code (sockets,
# internet) is stripped, so the helper doesn't look like a downloader to antivirus heuristics.
juce_add_console_app (ChordpeggioScanner
    PRODUCT_NAME "ChordpeggioScanner"
    COMPANY_NAME "Chordpeggio"
    COMPANY_COPYRIGHT "Chordpeggio"
    BUNDLE_ID "com.chordpeggio.scanner"
    DESCRIPTION "Chordpeggio VST3 plug-in scanner")
juce_generate_juce_header (ChordpeggioScanner)
target_sources (ChordpeggioScanner PRIVATE Tools/vst_scanner.cpp)
target_compile_definitions (ChordpeggioScanner PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_AU=0 JUCE_STANDALONE_APPLICATION=1)
target_link_libraries (ChordpeggioScanner PRIVATE
    juce::juce_audio_processors juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
if (WIN32)
    target_link_libraries (ChordpeggioScanner PRIVATE ole32)
endif()

# ---------------------------------------------------------------------------
# Headless self-test of the real plugin processor
option (CHORDPEGGIO_BUILD_SELFTEST "Build the headless plugin self-test" ON)
if (CHORDPEGGIO_BUILD_SELFTEST)
    juce_add_console_app (ChordpeggioSelfTest PRODUCT_NAME "ChordpeggioSelfTest")
    juce_generate_juce_header (ChordpeggioSelfTest)
    target_sources (ChordpeggioSelfTest PRIVATE
        Tools/plugin_selftest.cpp
        Source/Plugin/PluginProcessor.cpp
        Source/Plugin/PluginEditor.cpp
        Source/Plugin/SequencerGrid.cpp
        Source/Plugin/SectionPanel.cpp
        Source/Plugin/MixerPanel.cpp
        Source/Plugin/FxPanel.cpp
        Source/Plugin/SynthPanel.cpp
        Source/Plugin/Theme.cpp
        Source/Plugin/InstrumentHost.cpp
        Source/Plugin/AudioExport.cpp
        Source/Plugin/FactoryPresets.cpp)
    target_compile_definitions (ChordpeggioSelfTest PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1 JUCE_USE_LAME_AUDIO_FORMAT=1
        JUCE_STANDALONE_APPLICATION=1 JucePlugin_Name="Chordpeggio")
    target_link_libraries (ChordpeggioSelfTest PRIVATE
        chordpeggio_engine juce::juce_audio_utils juce::juce_audio_processors
        juce::juce_recommended_config_flags)
    if (WIN32)
        target_link_libraries (ChordpeggioSelfTest PRIVATE mfuuid ole32)
    endif()
    add_test (NAME plugin_selftest COMMAND ChordpeggioSelfTest ${CMAKE_BINARY_DIR}/selftest_out)
endif()
