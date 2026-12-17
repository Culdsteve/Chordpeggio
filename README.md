# Chordpeggio

A chord + arpeggio sequencer instrument for Windows (VST3 + Standalone), built with JUCE.
Hold a note or chord and Chordpeggio plays it back as an arpeggio, a chord progression, or
both: with **Follow** on, the chords play through the arp pattern. It has a built-in hybrid
synth, can host your own VST3 instruments, and records everything you hear.

The full spec it was built from is in [`PROMPT.md`](PROMPT.md).

![Chordpeggio - Midnight theme](docs/screenshot-midnight.png)

## Features

| Area | What you get |
|------|--------------|
| **Arp sequencer** | Up to 8 bars, 44 presets (Up, Down, Up-Down, Cascade, Fantasy, Pinky Up, Alberti, Harp, Trance Gate, Gallop, Waterfall, Spiral…), **Generate** for random musical arps, Chord Tones / Scale Steps modes |
| **Chord sequencer** | Rows are scale degrees I–VII over two octaves; 18 progressions × 8 rhythms; triad/7th/9th/6th/sus2/sus4/add9/power/11th; inversions; close/open/wide voicing; **Generate** |
| **Record section** | Records the plugin's final output (what you hear). Waits for the first note, then records for 1–8 bars. Auto-quantize (grid + strength), lock to scale, overdub, loop playback, editable piano roll |
| **Per-section controls** | Enable, bars, rate/note length (1/4 … 1/32, triplets), octave, velocity, gate, density, swing |
| **Global** | Key, 17 scales, lock to scale, time signature, BPM with Host/Internal sync, Follow, Latch, Retrigger (Restart / Continue / Host), Play (preview without a keyboard), MIDI out channel |
| **Editing** | Draw mode (click + drag sets length, drag notes to move, click to delete) or Paint mode (drag to paint). Right-click erases, mouse wheel sets velocity. Every note shows its note or chord name |
| **MIDI** | MIDI in and out, **drag-and-drop to the DAW** (the *Drag* buttons), drop `.mid` files onto a grid, MIDI import/export per section, **Panic** |
| **Sound** | Built-in **hybrid synth** (VA + morphing wavetable + FM, sub, unison, multimode filter, 2 envelopes, LFO, chorus/delay/reverb) with 32 presets; **VST3 hosting** with a scanner; **instrument templates**; **Sound off** for MIDI-out-only use |
| **Files** | Presets (`.cpgpreset`) plus 10 factory presets, full DAW state recall, **MP3 export** (WAV fallback) |
| **UI** | Resizable, **Maximize** button, 8 colour themes (Midnight, Neon, Sunset, Forest, Ocean, Candy, Mono Light, Ember), tooltips on every control, on-screen keyboard |

![Sunset theme](docs/screenshot-sunset.png)

## How Arp and Chord work together

| Arp | Chord | Follow | Result |
|-----|-------|--------|--------|
| on  | off   | –      | Arpeggiates the notes you hold |
| off | on    | –      | Plays the chord progression, rooted on the lowest held key |
| on  | on    | **on** (default) | Each chord becomes the arp's note pool: **the chord plays through the arp pattern** |
| on  | on    | off    | Chords and arp play separately (arp runs over your held notes) |
| off | off   | –      | Held notes pass straight through (scale lock still applies) |

**Retrigger** sets what happens when you play again after letting go. *Restart* starts the
patterns from step 1. *Continue* picks up from where they stopped. *Host* follows the DAW
timeline. With **Lock Scale** on, the chord progression stays in the key you picked.

## Audio examples

Rendered with the built-in hybrid synth by `chordpeggio_render` (see `docs/audio`, which also
has the MIDI for each example):

| File | What it shows |
|------|---------------|
| `01_arp_up_glass_pluck.mp3` | Arp only, *Up-Down* over an A minor triad, Glass Pluck |
| `02_follow_cascade_pop.mp3` | Follow: I–V–vi–IV played through the *Cascade* arp, Trance Pluck |
| `03_chords_charleston_7ths.mp3` | Chord only: vi–ii–V–I sevenths, open voicing, Charleston rhythm, FM E-Piano |
| `04_fantasy_epic_minor.mp3` | A minor, i–VI–III–VII through the *Fantasy* arp, Dream Keys |
| `05_generated.mp3` | Generated arp + generated progression, swing, Wavetable Morph |
| `06_follow_off_pad_plus_arp.mp3` | Follow off: chord pad an octave down plus a *Pinky Up* arp, Celesta |
| `07_trance_gate_supersaw.mp3` | D minor *Trance Gate* stabs through i–VI–iv–v, Big Chords |
| `08_acid_bassline.mp3` | E minor pentatonic *Bassline* arp with swing, Acid Bass |
| `09_recorded_take_replayed.mp3` | Example 2 captured by the Record section (quantized), replayed on Crystal Bell |

## Install (Windows)

1. Download **[`release/Chordpeggio-Windows-x64.zip`](release/Chordpeggio-Windows-x64.zip)** and unzip it.
2. Copy the `Chordpeggio.vst3` folder to `C:\Program Files\Common Files\VST3\`.
3. Rescan plug-ins in your DAW and load **Chordpeggio** as an instrument.
   To send its MIDI to another track, route the plugin's MIDI output in your DAW
   (and switch **Sound** off if you only want MIDI).
4. Or run `Chordpeggio.exe` on its own; pick your audio and MIDI devices under *Options*.

The binaries are not code-signed, so Windows SmartScreen may warn the first time
(*More info → Run anyway*).

User files are kept in `Documents\Chordpeggio\` (`Presets`, `Templates`, `MIDI`, `Exports`).

### Using your own VST instruments

Click **Scan VSTs** → *Options…* → *Scan for new or updated VST3 plug-ins*, then pick an
instrument from the **Instrument** list. **Edit VST** opens its editor. **Save Tpl** saves
that instrument's current state as a template, which you can recall from the **Templates**
list. If no VST is loaded, the built-in Hybrid Synth plays.

## Build from source

Needs CMake 3.22+ and a C++17 compiler. JUCE 8 is fetched automatically.

**On Windows** (Visual Studio 2022):

```bash
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target Chordpeggio_VST3 Chordpeggio_Standalone
```

**Windows binaries from Linux** (clang-cl + lld-link, with the Windows SDK and MSVC CRT
downloaded by [xwin](https://github.com/Jake-Shadle/xwin); this is how the zip in
`release/` was built):

```bash
./scripts/build-windows-cross.sh     # -> release/Chordpeggio-Windows-x64.zip
```

**Linux**: install the JUCE dependencies first (`libasound2-dev libx11-dev libxrandr-dev
libxinerama-dev libxcursor-dev libfreetype-dev libgl1-mesa-dev`), then build as above
without the generator arguments.

The GitHub Actions workflow in `.github/workflows/build.yml` builds and tests on a Windows
runner and uploads the zip as an artifact.

### Tests and demos

```bash
cmake --build build --target chordpeggio_render ChordpeggioSelfTest
./build/chordpeggio_render out/          # engine checks + renders the audio/MIDI demos
./build/ChordpeggioSelfTest_artefacts/Release/ChordpeggioSelfTest out/   # drives the real plugin processor
```

The engine can also be built without JUCE: `cmake -B build -DCHORDPEGGIO_BUILD_PLUGIN=OFF`.

## Project layout

```
Source/Engine/    JUCE-free core: theory, patterns, presets, sequencer engine, hybrid synth, offline render
Source/Plugin/    JUCE plugin: processor, editor, grids, section panels, themes, VST host, audio export
Tools/            render_demos.cpp (CLI demos + checks), plugin_selftest.cpp (headless plugin test)
docs/             screenshots and audio examples
cmake/            clang-cl cross-compile toolchain
scripts/          build-windows-cross.sh
release/          prebuilt Windows x64 zip
.github/          Windows build workflow
```

## Notes

- MP3 export uses the Media Foundation encoder that ships with Windows. On Windows "N"
  editions without the Media Feature Pack, and on other systems without a `lame`
  executable, the export is saved as WAV instead.
- VST scanning runs inside the plugin. If a broken plug-in crashes the scan, it is added to
  the scanner's blacklist next time.
