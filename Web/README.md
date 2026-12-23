# Chordpeggio Web

The browser version of Chordpeggio, served from `docs/app` (GitHub Pages:
https://culdsteve.github.io/Chordpeggio/app/).

## How it is put together

- `Source/Engine` (no JUCE) is compiled as it is.
- `Source/Plugin/FactoryPresets.cpp` (presets, dice, dice styles, arrangements) is compiled unchanged
  against `Web/shim/JuceHeader.h`, a small stand-in for the few JUCE classes it uses (String,
  StringArray, the parameter classes).
- `Web/extract.py` copies the parameter, pattern, sound and export functions out of
  `Source/Plugin/PluginProcessor.cpp` at build time, so the web version has exactly the plug-in's
  parameters and behaviour. `Web/WebProcessor.cpp` adds the constructor and the audio path (built-in
  synth, SoundFont and drum kits per track, track FX, master bus); `Web/PluginProcessor.h` is the web
  class.
- `Web/WebApi.cpp` is what the page calls (JSON in and out).
- `Web/app`: `index.html`, `app.js`, `app.css` (the page) and `engine-tail.js`, which is appended to the
  Emscripten output to make `engine.js`: the AudioWorklet processor for playback, and the export Worker.

## Build

    source /path/to/emsdk/emsdk_env.sh
    Web/build.sh           # writes docs/app
    Web/build.sh native    # native test build: plays a preset, exports MIDI / WAV, checks save / load

The page fetches the GeneralUser GS SoundFont from its pinned GitHub release (or a
`GeneralUser-GS.sf2` next to the page, if there is one).
