# Chordpeggio — Build Prompt

> Use this prompt with an AI coding assistant (or hand it to a developer) to build
> Chordpeggio from scratch. The code in this repository is an implementation of it.

---

## Role

You are a senior audio-plugin engineer fluent in C++17, JUCE 8 and the VST3 SDK.
Build **Chordpeggio**, an original chord-and-arpeggio MIDI instrument plugin for
Windows (VST3 + Standalone; Linux/macOS builds are a bonus). It belongs to the same
family of tools as chord-memory/arpeggiator plugins, but its name, look, presets
and workflow are its own.

## Deliverables

1. A CMake project (JUCE fetched with `FetchContent`) that builds `Chordpeggio.vst3`
   and a standalone `Chordpeggio.exe` on Windows with MSVC.
2. A JUCE-free core engine (`Source/Engine`) holding all musical logic and the synth,
   so it can be unit-tested and rendered offline from the command line.
3. A command-line renderer (`Tools/`) that renders audio demos (WAV/MP3) and MIDI.
4. A GitHub Actions workflow that builds Windows binaries and uploads a zip.
5. A README explaining install and use.

## Main screen

A top bar, an instrument bar, then **three stacked sequencer sections**:

| # | Section | Purpose |
|---|---------|---------|
| 1 | **Arp** | Arpeggio step sequencer |
| 2 | **Chord** | Chord-progression step sequencer, laid out like the Arp |
| 3 | **Record** | Records what you hear, shown as a piano roll |

Each section holds up to **8 bars** and has its own buttons, sliders, dropdowns and
knobs for: enable, **bars (1–8)**, **rate / note length** (1/4, 1/8, 1/8T, 1/16,
1/16T, 1/32), **octave (±3)**, **velocity**, **gate**, **density** (step probability),
**swing**, plus import / export / drag-out / clear.

Global (top bar): **key**, **scale** (major, minor, modes, harmonic/melodic minor,
pentatonics, blues, chromatic and more), **time signature**, **BPM** with
Host/Internal sync, **lock to scale**, **Follow**, **Latch**, **Retrigger
(Restart / Continue / Host)**, **Play** (preview without a keyboard), **Sound**
on/off, **MIDI panic**, **MIDI out channel**, **theme**, **preset load/save**,
**maximize window**.

### Grid behaviour (all sections)

- Every note cell shows its **note name** (e.g. `E4`, or `Am` for chords), worked out
  from the notes currently held (or the key root when nothing is held).
- **Draw** mode: click to add a note and drag right to set its length.
  **Paint** mode: drag across steps to paint many notes.
  Right-click or drag erases. Mouse wheel on a note sets its velocity
  (shown as a brightness/velocity bar).
- Bar lines and beat lines follow the time signature. A playhead shows the step
  that is playing.

### 1. Arp section

- Rows are **tone indices** into the note pool (row 0 = lowest pool note, rows
  above wrap into higher octaves). Mode `Scale` makes rows scale degrees above the
  lowest pool note instead.
- **40+ arp presets**: Up, Down, Up-Down, Down-Up, Converge, Diverge, Cascade,
  Fantasy, Pinky, Thumb, Alberti, Broken, Waterfall, Spiral, Harp, Trance Gate,
  Gallop, Ripple, Mountain and more.
- **Generate** makes a random but musical arpeggio (random walk, rests, ties,
  occasional double notes).

### 2. Chord section

- Rows are **scale degrees I–VII across two octaves**. Each step plays the
  diatonic chord on that degree of the scale, rooted on the lowest held key, so a
  progression transposes with your hand.
- Chord type (triad, 7th, 9th, 6th, sus2, sus4, add9, power, 11th), inversion
  (0–3) and voicing spread (close, open, wide).
- Progression presets (Pop I–V–vi–IV, Jazz ii–V–I, Pachelbel, Andalusian, Royal Road,
  Epic Minor, Blues…) × rhythm (whole, half, stabs, offbeat, Charleston, pulse)
  and a **Generate** button.

### Arp / Chord interaction

| Arp | Chord | Follow | Result |
|-----|-------|--------|--------|
| on  | off   | –      | Arpeggiates the held notes |
| off | on    | –      | Plays the chord sequence |
| on  | on    | **on** (default) | **The chord plays through the arp sequence**: each chord becomes the arp's note pool |
| on  | on    | off    | Both play on their own: chords sound and the arp runs over the held notes |
| off | off   | –      | Held notes pass straight through (after scale lock) |

**Retrigger**: `Restart` starts the patterns from step 1 each time you press keys
after letting go; `Continue` picks up where it left off when you let go; `Host`
locks to the DAW timeline.

### 3. Record section

- Records the plugin's **final output** — what you hear, including arp + chord
  Follow output — into a clip up to 8 bars long. It waits for the first note, then
  records for the chosen number of bars.
- **Auto quantize** (grid + strength) and **lock to scale** tidy up the take.
- Overdub, loop playback, edit (draw/paint/erase), clear.

## I/O and files

- **MIDI in and MIDI out** (VST3 with MIDI output; channel selectable).
- **MIDI drag and drop**: drag a section's MIDI straight into the DAW; drop `.mid`
  files onto a section to import them.
- **MIDI export / import** for every section (Arp/Chord export renders the pattern
  played on the current notes).
- **Preset save/load** (`.cpgpreset` XML holding all settings, patterns and instrument
  state) and full DAW session recall.
- **MP3 export** of the Record clip (or the current sequence when the clip is
  empty), with WAV as a fallback. Windows uses Media Foundation's MP3 encoder.

## Sound

- **Built-in hybrid synth** (used by default when no VST is loaded): 2 oscillators
  (sine, saw, square/PWM, triangle, morphing wavetable, noise), sub oscillator, FM,
  unison detune, multimode filter with envelope, amp + filter ADSR, LFO, chorus,
  delay and reverb. **30+ presets**.
- **VST menu**: scan for VST3 instruments, load one, open its editor; Chordpeggio
  sends its MIDI into it and outputs its audio.
- **Instrument templates** dropdown: save the current state of the loaded VST or
  internal synth under a name and recall it later.
- **Sound off** switch for MIDI-out-only use.

## UI / UX

- Vector-drawn UI, **resizable** (corner drag, fixed aspect handling), **maximize**
  button, **8 colour themes** (Midnight, Neon, Sunset, Forest, Ocean, Candy, Mono
  Light, Ember).
- All controls have tooltips.

## Engineering rules

- Lock-free or tiny-critical-section audio thread; no allocation in the hot path
  where avoidable.
- Sample-accurate MIDI: events are timed inside the block.
- Deterministic offline rendering for tests and demos.
- No copyrighted assets, names or artwork from other products.
