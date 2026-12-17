# Chordpeggio v3: Build Prompt (Fantasy Orchestral Edition + Cutscenes & Magic FX)

> Give this prompt to an AI coding assistant, or to a developer, to build Chordpeggio
> from scratch. The code in this repository is one implementation of it.
> v2 aims the whole plugin at **fantasy, symphonic, orchestral RPG video-game music**.
> v3 adds **fantasy ambience for cutscenes** and **magical sound effects** (spells,
> portals, sparkles, level-ups, thunder) to the presets, arps, progressions and sounds.

---

## Role

You are a senior audio-plugin engineer who knows C++17, JUCE 8 and the VST3 SDK well,
and you also understand orchestral and game-music writing. Build **Chordpeggio**, an
original chord-and-arpeggio MIDI instrument plugin for Windows. Ship it as a VST3 and
a Standalone app; Linux and macOS builds are a bonus. It belongs to the same family as
chord-memory and arpeggiator plugins, but its name, look, presets and workflow are
its own.

Every preset, chord progression, arp, sound and default must fit **fantasy RPG
scores**. Think overworlds, taverns, elven forests, royal courts, dungeons, battles,
final bosses, laments, deserts, oceans and ice caves, plus **cutscenes, title screens,
flashbacks and ambient exploration**, and **magic sound effects** for spells and game
events. **There is no pop, jazz or blues
content and no swing control.**

## Deliverables

1. A CMake project that fetches JUCE with `FetchContent` and builds `Chordpeggio.vst3`
   and `Chordpeggio.exe` on Windows (MSVC, or clang-cl with an xwin SDK when
   cross-compiling).
2. A core engine in `Source/Engine` that does not use JUCE. It holds all the musical
   logic, the preset libraries, the Invert/Vary tools and the synth, so they can be
   unit-tested and rendered offline.
3. A command-line renderer and test tool that renders the demos (WAV, MP3, MIDI) and
   checks the engine. Add a headless plugin self-test as well.
4. A GitHub Actions workflow that builds the Windows binaries, runs both test tools
   and uploads a zip.
5. A README that covers installing and using the plugin.

## Main screen

The window has a top bar and an instrument bar. Below them are **three sequencer
sections**, stacked:

| # | Section | Purpose |
|---|---------|---------|
| 1 | **Arp** | Arpeggio step sequencer |
| 2 | **Chord** | Chord-progression step sequencer, laid out like the Arp |
| 3 | **Record** | Records what you hear and shows it as a piano roll |

Each section holds up to **8 bars**. It has controls for:

- **enable**
- **bars** (1–8)
- **rate / note length** (1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32)
- **octave** (±3)
- **velocity**
- **gate**
- **density**: the chance that each step plays

It also has **Clear**, **Import**, **Export** and **Drag** (drag the MIDI out into the DAW).

There is **no swing**, because orchestral writing uses straight and triplet grids.
For a lilt, use the 1/8T and 1/16T rates (jigs, gallops, 6/8 feels).

The top bar holds the global controls:

- **key** (spelled Eb, Ab and Bb, not D#, G# and A#)
- **scale/mode**: Major, Natural/Harmonic/Melodic Minor, Dorian, Phrygian, Lydian,
  Mixolydian, Locrian, Major/Minor Pentatonic, Phrygian Dominant, Hungarian Minor,
  Double Harmonic, Whole Tone, Japanese (In), Chromatic. There is no blues scale.
- **time signature** and **BPM** with Host/Internal sync
- **lock to scale**, **Follow**, **Latch**
- **Retrigger**: Restart, Continue or Host
- **Play**, to preview without a keyboard
- **Sound** on/off, **MIDI panic** and the **MIDI out channel**
- **theme**, **preset load/save** and **maximize**

### Bar select (all sections)

The top of every grid has a **bar selector strip**: an **ALL BARS** cell, then one
cell per bar.

- Clicking a bar selects it. The other bars dim and are locked.
- While a bar is selected, **only that bar changes**. This applies to drawing,
  painting, erasing, moving, resizing and velocity edits, and also to **presets**,
  **Generate**, **Invert**, **Vary** and **Clear**.
- A preset or Generate fills only the selected bar. An arp preset puts its first bar
  there. A progression puts in its matching bar.
- Clicking the selected bar again, or ALL BARS, goes back to whole-pattern editing.

### Grid behaviour

- Every note shows its **name**, spelled for the key: `Bb4` in D minor, `G#4` in
  E major. Chords show their name **with the bass note of their inversion**, for
  example `Dm/F` or `Bb/D`.
- **Draw** mode: click to add a note and drag right to set its length.
  **Paint** mode: drag across steps to paint many notes.
  Right-click erases. The mouse wheel on a note sets its velocity.
  **Shift + wheel** on a chord changes that chord's inversion.
- Bar and beat lines follow the time signature, and a playhead shows the current step.

### 1. Arp section

- The rows are **tone indices** into the note pool. Row 0 is the lowest note, and
  higher rows wrap into higher octaves. In `Scale Steps` mode the rows are scale
  degrees instead.
- **At least 100 fantasy arp presets** in categories, with a heading for each
  category in the dropdown:
  - **Harp & Lyre**: glissandi, rolled lyre chords, angel harp
  - **Lute & Bard**: fingerpicking, minstrel walks, lute strums
  - **Strings Ostinato**: 3-3-2 epic ostinato, spiccato drive, tremolo rise, violin runs
  - **Battle & Boss**: battle charge, war drums, dragon fire, berserker, sword duel
  - **Celesta & Music Box**: music box, snow globe, fairy dust, crystal chimes
  - **Medieval Dances**: jig, reel, estampie, saltarello, branle, pavane, galliard, tarantella
  - **Brass & Fanfare**: royal fanfare, horn calls, trumpet herald, hunting horns
  - **Choir & Chant**: Gregorian line, choir swells, hymn, requiem
  - **Elven & Mystic**, **Dark & Dungeon**, **Overworld & Adventure**,
    **Town & Village**, **Sea, Sky & Ice**, **Distant Lands**
- **Generate** builds a random phrase motif with a contour (runs, turns, neighbour
  tones, sustains). Later bars answer it with inversions.
- **Invert**: bar 1 is the motif. Every later bar gets a **random inversion** of it:
  the motif shifted up or down by chord tones, as in first inversion, second
  inversion, or an octave shape. With one bar, or with a bar selected, only that
  bar is inverted.
- **Vary**: makes a **variation of the current sequence**. It uses neighbour tones,
  octave leaps, split notes, ties, small rests away from the downbeats, velocity
  accents and passing notes. It always changes something.

### 2. Chord section

- The rows are **scale degrees across two octaves**. Each step plays the chord built
  on that degree of the current mode, rooted on the lowest held key.
- Chord types: Triad, 7th, 9th, Sus2, Sus4, Add9, Power, **Epic 5ths** (root-5-8-12),
  **Quartal**, **Octaves**.
- Voicings: Close, Open, Wide, **Orchestral** (contrabass doubling an octave below,
  upper voices opened out).
- A global inversion knob, plus a **per-chord inversion** stored in the pattern.
- **At least 100 fantasy progressions** in categories: Heroic, Kingdom & Royal,
  Adventure & Overworld, Battle, Boss, Mystic & Elven, Dark & Dungeon,
  Sorrow & Lament, Medieval & Modal (folia, romanesca, passamezzo), Distant Lands,
  Wonder & Magic, Peaceful & Village, Sea, Sky & Ice, and Drones.
  - Each progression has a **suggested mode** (Lydian wonder, Dorian folk,
    Phrygian/Phrygian Dominant menace and desert, Harmonic/Hungarian minor villains,
    and so on). Loading one sets the scale.
  - Each progression also has a **default orchestral rhythm**.
- **Orchestral rhythms**: Sustained, Half Swells, Heroic March, Battle Drums (3-3-2),
  Fanfare, Gallop, Waltz 1-2-3, Choir Breath, Tremolo Pulse, Processional, Lament,
  Ceremonial, Royal Dotted, Ostinato Pulse, Anticipation, Heartbeat.
- **Generate** walks through cinematic modal harmony (i, III, iv, v, VI, VII and
  the Phrygian bII) and ends on a half cadence so the loop repeats smoothly.
- **Invert**: keeps the **first chord** as it is. For each following chord it picks
  a random inversion that keeps the **voice leading smooth**: it takes the best or
  second-best candidate, in roughly a 70/30 split. Each chord's inversion is stored
  with that chord. With a bar selected, only that bar's chords are re-voiced.
- **Vary**: keeps the home chord and makes a related progression using:
  - third-relation substitutes (I→vi, IV→ii, V→iii…)
  - passing chords that split long chords
  - pickup chords
  It skips over diminished triads, because they rarely suit this style. It always
  changes something.

### Arp / Chord interaction

| Arp | Chord | Follow | Result |
|-----|-------|--------|--------|
| on  | off   | –      | Arpeggiates the held notes |
| off | on    | –      | Plays the chord sequence |
| on  | on    | **on** (default) | **The chords play through the arp**: each chord becomes the arp's note pool |
| on  | on    | off    | Both play on their own |
| off | off   | –      | Held notes pass straight through (after scale lock) |

**Retrigger**:

- `Restart` begins from step 1 each time you press keys again after letting go.
- `Continue` resumes from where the pattern stopped.
- `Host` locks to the DAW timeline.

### 3. Record section

- Records the plugin's **final output** (what you hear) into a clip up to 8 bars long.
  It waits for the first note, then records for the chosen number of bars.
- **Auto quantize** (grid and strength) and lock to scale tidy up the take.
- Also supports overdub, loop playback, editing, bar select and Clear.

## I/O and files

- MIDI in and MIDI out (VST3 with MIDI output; the channel can be chosen).
- MIDI drag and drop in both directions, plus MIDI import and export for each section.
- Preset save/load (`.cpgpreset` XML) and full DAW session recall, including each
  chord's inversion.
- **MP3 export** of the Record clip, or of the current sequence when the clip is
  empty. Windows uses Media Foundation; WAV is the fallback.
- **18 fantasy factory presets**: Kingdom Overworld, Tavern Jig, Elven Forest,
  Dragon's Lair Battle, Royal Coronation, Final Boss, Haunted Crypt,
  Mystic Library, Frozen Peaks, Desert Kingdom, Sea Voyage, Village Morning,
  Monastery Chant, Fallen Hero Lament, Cathedral Organ, Music Box Lullaby,
  Medieval Estampie, and Init.
- **18 more factory presets for cutscenes, ambience and magic FX**, in their own
  headed sections of the preset menu:
  - *Cutscene*: Prologue, Flashback, Starlit Camp, The Gods Awaken.
  - *Ambient*: Misty Ruins, Underworld, Ocean of Stars.
  - *Magic FX*: Spell Cast, Fairy Sparkle, Healing Light, Portal, Level Up,
    Treasure, Ice Shards, Fireball, Thunder, Curse, Summoning.

### Cutscene, ambient and magic FX content

- **Arp categories**: *Ambient & Cutscene* (at least 10: slow blooms, distant bells,
  drifting motes, dawn breaks) and *Magic FX* (at least 12: spell glissandi, sparkle
  bursts, healing cascades, portal spirals, teleport blips, level-up and treasure
  jingles, frost shards, fire bursts, thunder rolls, curse wobbles, summoning circles,
  wand waves). Fast FX arps use 1/32 and 1/64 rates and wide octave leaps.
- **Progression categories**: *Cutscene & Ambient* (at least 10: Prologue, Once Upon a
  Time, Flashback, Ancient Prophecy, The Gods Awaken, Hero's Farewell, World Map Reveal,
  Dark Omen, Eclipse, Credits Roll…) and *Magic & Mystery* (at least 5: Spell Chord,
  Portal Opens, Curse Chord, Enchantment, Arcane Ritual, Fairy Ring Chords). Each sets a
  fitting mode (Lydian, whole tone, Hungarian minor…) and a slow, sustained rhythm.

## Sound: the built-in Orchestral Hybrid Synth

The built-in synth is the default whenever no VST is loaded. It has:

- **Two oscillators**: sine, saw, square/PWM, triangle, morphing wavetable, noise,
  and **Pluck**, a Karplus-Strong plucked string with **ring time** and **tone**
  controls for harps, lutes, dulcimers, harpsichords and pizzicato.
- A sub oscillator, FM, and unison detune.
- A multimode filter with an envelope and key tracking.
- Amp and filter ADSRs.
- An LFO with **vibrato delay**, so vibrato fades in like a real player's.
- A **vowel formant filter** (amount, plus a morph from A to O to U) for choirs,
  monks and elven voices.
- A **pitch envelope** (±48 semitones that glide back to the played pitch over a set
  time) for swoops, zaps, risers and falling thunder.
- Chorus, ping-pong delay, and a hall reverb with **room size** (chamber to cathedral).

There are **at least 36 orchestral, medieval and fantasy instrument presets**:

- **Strings**: String Ensemble, Violins Legato, Low Strings, Spiccato Strings,
  Tremolo Strings, Pizzicato.
- **Plucked**: Concert Harp, Lute, Hammered Dulcimer, Harpsichord, Bard's Mandolin,
  Kalimba.
- **Mallets and bells**: Celesta, Glockenspiel, Music Box, Tubular Bells,
  Crystal Cave, Glass Harmonica, Marimba.
- **Brass**: French Horns, Brass Fanfare, Trumpet Herald, Low Brass.
- **Woodwinds**: Flute, Recorder, Shepherd's Pipe, Oboe, Clarinet, Bassoon.
- **Voices**: Cathedral Choir, Ethereal Choir, Monks' Chant, Elven Voices.
- **Keys and folk**: Pipe Organ, Hurdy-Gurdy, Bagpipe Drone, Fireside Piano.
- **Atmospheres**: Elven Pad, Dark Cathedral, Frozen Wastes, Ancient Drone, Timpani.
- **Ambient & Cutscene** (at least 10): Cutscene Strings Swell, Misty Vale, Starlit Sky,
  Ancient Ruins Pad, Memory Flashback, Dream Sequence, Sunrise Over the Kingdom,
  Celestial Choir Pad, Underworld Drone, Sorrowful Wind, Fog Bells, Ocean of Stars.
- **Magic Sound Effects** (at least 12): Spell Cast, Fairy Sparkle, Healing Light,
  Portal Swirl, Teleport Zap, Ice Shards, Fireball Whoosh, Thunder Strike, Magic Riser,
  Level Up Chime, Treasure Shimmer, Curse, Summoning Rumble, Wind Gust, Item Pickup.

The synth preset menu groups sounds under a heading for each family.

Other sound features:

- **VST menu**: scan for, load and edit VST3 instruments (for example your orchestral
  libraries). Chordpeggio sends its MIDI into the loaded instrument.
- **Instrument templates**: save and recall the state of the internal synth or of a
  loaded VST.
- **Sound off** switch, for using the plugin as a MIDI generator only.

## UI / UX

- Vector-drawn and resizable, with a **maximize** button.
- **8 fantasy themes**: Arcane Night, Obsidian Rune, Dragon Dusk, Elven Forest,
  Sunken Sea, Fairy Court, **Parchment** (light), and Forge Ember.
- Every control has a tooltip, and the status line explains each action.

## Engineering rules

- Keep the audio thread lock-free or use only tiny critical sections. Allocate up
  front, including the Karplus-Strong string buffers.
- MIDI must be sample-accurate. Rendering must be deterministic offline.
- Tests must cover:
  - preset counts (at least 100 arps, at least 100 progressions)
  - that no pop, jazz or blues content remains
  - that Invert keeps the first chord and makes the voice leading smoother
  - that Vary always changes the pattern
  - that bar-limited operations leave the other bars untouched
  - that per-chord inversions reach the engine and survive a session save
  - that the pluck rings and decays, and the formant filter stays stable
  - the ambient and magic FX counts for arps, progressions and sounds
  - that the pitch envelope really bends the pitch, and that every ambient and FX
    sound renders a finite, audible signal
- Use no copyrighted assets, names or artwork from other products.
