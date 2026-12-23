# Chordpeggio v9: Build Prompt (Fantasy Orchestral Edition: Pattern Squares & Order, Huge Fantasy Library)

> Give this prompt to an AI coding assistant, or to a developer, to build Chordpeggio
> from scratch. The code in this repository is one implementation of it.
> v2 aims the whole plugin at **fantasy, symphonic, orchestral RPG video-game music**.
> v3 adds **fantasy ambience for cutscenes** and **magical sound effects** (spells,
> portals, sparkles, level-ups, thunder) to the presets, arps, progressions and sounds.
> v4 adds a **Melody** and a **Bass** sequencer (two rows of two sequencers), **dice**
> that randomize sections, per-note **Length / Rests / Accents / Range / Density**,
> **per-section MIDI channels and sounds**, a big **magical dungeon** content pack
> (monsters, treasure, the undead, ambience, sound effects), more **royal**, **battle**
> and **battle-drum / percussion** presets, a safe **out-of-process VST scanner**,
> **zoom**, a chord **Notes** view and several workflow fixes. See
> [v4 additions](#v4-additions) at the end: where it differs from the sections
> above, v4 wins.
> v5 fixes **stuck notes**, adds **Mute / Solo**, a **Mixer** with a mastering-style
> **master section**, **one VST per section**, **song MIDI and stem export**,
> **per-section record playback**, **Undo / Redo**, **Bars + / −**, **16 bars**, a
> **record timer**, knobs that **show their effect in the grid**, level-matched sounds
> and more presets everywhere. See [v5 additions](#v5-additions): where it differs from
> anything above, v5 wins.
> v6 adds **Pads** and **Drums** sequencers, turns Follow into **Thru** (chords through
> any section) plus a new **Follow** (every section follows a leader), a **Var** (variation
> after each loop) and **Pat 1-4** (patterns that take turns) on every section, a
> **Behavior** menu that plays the MIDI like real strings, brass, woodwinds or drums,
> **templates that bring back every section's VST and preset**, a **Record tab**,
> background exports, and a fix for the VST scanner window. See
> [v6 additions](#v6-additions): where it differs from anything above, v6 wins.
> v7 replaces Pads with a **Counter** melody section, gives Chords **single-note and pad
> styles**, makes **Var** play three variations after the original, adds a **Bass**
> behaviour, lets **any section play Thru or Follow any other**, adds a global **Octave**,
> moves the old battle-drum presets to the **Drums** section, shows the playing pattern
> and variation in the grid, stops playback on save / export and reopens the last
> session. See [v7 additions](#v7-additions): where it differs from anything above, v7 wins.
> v8 lets generated phrases **start late and end early** instead of always filling the loop
> from the first bar to the last, and makes a **section's sound choice change only that
> section** (per-section "use the shared VST"). See [v8 additions](#v8-additions).
> v9 adds **numbered pattern squares** (click 1-4 to see and edit that pattern, pattern 1 is
> always the generated one), a **Var switch per pattern**, a **pattern order** box
> (e.g. `1 2 1 3`) on every section, and a big **fantasy content pack**: rest-area pads with
> simple arps, monster intros, spooky undead themes, brass fanfares, taverns, low-strings
> pre-battle themes, elven forests, baroque, shops, synth pads, new fantasy instruments and
> magic / dungeon / monster sound effects. See [v9 additions](#v9-additions).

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

---

## v4 additions

### Layout: two rows of two sequencers

Five sections. Section indices stay backward compatible (Arp 0, Chord 1, Record 2,
Melody 3, Bass 4) so old sessions and presets load unchanged.

```
+------------------+------------------+
|  MELODY (new)    |  ARP             |   row 1
+------------------+------------------+
|  CHORD           |  BASS (new)      |   row 2
+------------------+------------------+
|  RECORD (full width)                |
+-------------------------------------+
```

Each sequencer panel has two header rows:

1. Enable/name, **preset menu** (Chord: plus the rhythm menu), the section's **sound
   menu**, a **small die**, **Gen**, **Invert**, **Vary**.
2. **Paint** (Chord: plus **Notes**), then **Clear**, **Import**, **Export** and **Drag**.

Below the headers, a left column holds combos (Rate, Length, mode menus) and the knobs;
the grid fills the rest.

### Melody section

- Rows are **scale degrees from the key's tonic**, from -4 to +15 (20 rows). The tonic
  sits between C4 and B4, so a melody fits any key and scale.
- **Mode** menu:
  - *Scale*: rows are plain scale degrees.
  - *Chord Snap* (default): notes on strong beats snap to the nearest note of the chord
    that is playing.
  - *Chord Tones*: every note snaps to the chord.
  - *Pentatonic*: rows walk the five-note scale (1 2 3 5 6).
- **80+ melody presets** in categories: Heroic Themes, Royal Fanfares, Battle Calls,
  Tavern & Village, Elven & Mystic, Dungeon Motifs, Undead & Haunted, Monster Lair,
  Treasure & Victory, Magic & Spells, Laments & Lullabies, Cutscene Themes, Sea & Travel.
  - Write presets as compact step strings. A number is a degree (negative allowed),
    `a+b` is a dyad, `_` ties the previous note, `.` is a rest and `|` is only a visual
    bar line.
- **Generate** writes a random, singable melody: mostly stepwise, a few leaps, phrase
  endings on chord tones.

### Bass section

- Rows are **scale steps from the root of the current chord**, from -7 to +10
  (18 rows; R, 2, 3 … 7, with `+`/`-` for the octave above or below). The root stays in
  the low register (at or below D3).
- **Follow** menu:
  - *Follow Chord* (default): the root moves with the Chord sequencer.
  - *Held Note*: uses the root of the held chord.
  - *Pedal Tonic*: stays on the key's tonic.
- **Double** menu: Single, + Octave Up, + Fifth, + Octave Down.
- **70+ bass presets**: Sustained & Pedal, Marching & Royal, Battle Ostinato, Gallop &
  Chase, Walking & Folk, Courtly Dances, Dungeon & Dark, Undead & Monsters, Ambient &
  Cutscene, **Battle Drums** and **Percussion**. The drum patterns sound like drums when
  the section's sound is a drum, for example a taiko or a bass drum.

### New per-section knobs and menus (Melody, Arp, Chord, Bass)

| Control | Behaviour |
|---------|-----------|
| **Length** | *As Drawn*, 1/32, 1/16, 1/8, 1/4, 1/2, Bar, or *Random*. A fixed value sets **every** note to that length (× Gate). *Random* gives each note its own length from {1/16, 1/8, 1/4, 1/2}, fixed by the Seed |
| **Rests** | 0–100 %: that share of notes, picked at random, becomes rests |
| **Accents** | 0–100 %: that share of notes, picked at random, gets accented (louder) |
| **Range** | -3 … +3: each loop pass climbs (or falls) an octave, up to the set number of octaves, then starts over |
| **Density** | 0–200 %. Below 100 %, notes drop out at random. Above 100 %, extra notes are **added** on empty steps (a neighbour of the previous note) |
| **Seed** | Fixes the random choices of Rests, Accents and Random Length, so a pattern keeps its feel |
| **MIDI Ch** | Main (= Out Ch) or 1–16 |

Use a stable hash of (seed, section, note) for these choices, so loops repeat exactly.

### Dice

- Each sequencer has a **small die** button that rolls a random preset, a fitting sound
  and random settings for that section. For example, drum patterns get drum sounds and
  dungeon arps get dungeon or FX sounds.
- A **large ROLL ALL die** above the sequencers rolls a key, a tempo and all four
  sequencers at once. It rolls the chords first, because the progression sets the scale.
- Draw the dice as small tilted dice with pips; the face changes on every roll.

### Per-section sounds and MIDI channels

- Every section has **its own built-in synth instance and sound**.
  - Defaults: Melody *Elven Flute*, Arp *Concert Harp*, Chord *String Ensemble*,
    Bass *Cello & Bass Section*.
  - The instrument bar's synth menu sets all sections at once.
  - The synth editor has a section selector.
- Every section has a **MIDI channel** setting. Notes carry their source section, and
  retriggering only cuts the same pitch on the same channel.
- Answer to "can Arp and Chord go to different MIDI channels in FL Studio?":
  1. Give each section its own channel.
  2. Turn **Follow** off if the chords should play by themselves rather than through
     the arp.
  3. In FL, set the plugin wrapper's MIDI *output port*.
  4. Give one or more instruments the same *input port*, and filter by channel in each
     instrument (or use one multi-timbral instrument).

### Content pack: a magical dungeon full of magic, monsters, treasure and the undead

- **Arps (+76)**: Dungeon & Undead, Monster Lair, Treasure & Loot, Dungeon Ambience,
  Royal Court, Battle Rhythms, Battle Drums, Percussion, and more Magic FX.
- **Progressions (+54)**: Dungeon & Undead, Dungeon Ambience, Monster Lair, Treasure &
  Loot, Royal Pageantry, War & Battle.
- **Synth sounds (+96)**:
  - Dungeon Ambience pads and drones: Dungeon Depths, Crypt Wind, Catacomb Drone,
    Haunted Halls, Undead Choir, Lich Throne, Underground Lake and more.
  - **Monster & Undead FX**: growls, a dragon roar, a skeleton rattle, a ghost wail,
    a banshee shriek, a bat swarm, a troll stomp, a soul drain and more.
  - **Treasure & Dungeon FX**: gold coins, a chest opening, a gem sparkle, a trap,
    a stone door, a lever, a potion, torches, dripping water, a mimic and more.
  - **Spells & Combat FX**.
  - **Royal & Battle** brass and choir.
  - **Percussion & Battle Drums**: taiko, bass drum, war toms, snares, frame drum,
    bodhran, timpani roll, tam-tam, cymbal, tambourine, anvil, castanets, woodblock.
  - **Melody Leads** and **Orchestral Bass**.
- **Factory presets (160+)**, grouped in the menu:
  - Full Band (Melody + Arp + Chord + Bass)
  - Royal Court
  - Battle
  - Battle Drums & Percussion
  - Dungeon
  - Undead & Haunted
  - Monster Lairs
  - Treasure
  - Cutscenes & Ambience
  - Magic, Dungeon & Spell Sound Effects

  The classic v3 presets keep their sound: they turn Melody and Bass off.

### Files

- Saved presets, MIDI exports and drags, and audio exports default to the name
  **`Style - Key Scale - BPM BPM`**, for example `Dungeon - A Natural Minor - 92 BPM`.
  - *Style* is an editable field in the top bar. Loading a factory preset fills it
    from the preset's group.
- The default name for an **instrument template** is the loaded VST's name, or the
  current synth preset's name.
- The session state stores each section's sound (`synth0..4`, `synthPreset0..4`). An old
  single `synth` attribute applies to all sections.

### Grid: chord Notes view and zoom

- **Notes** (Chord section): shows **every note of every chord** on a piano roll fitted
  to the pattern's range, with the chord's own inversion and voicing.
  - Click to add a chord whose root is nearest the clicked pitch.
  - Drag a chord up or down to move it by scale degrees.
  - Right-click erases. Use the wheel to scroll the range.
- **Zoom**: with the mouse over any sequencer, **Ctrl + mouse wheel** or the **+ / -**
  keys zoom the time axis (1× to 16×), centred on the mouse.
  - While zoomed, the wheel or the arrow keys scroll, and `0` resets.
  - A scroll bar shows the visible part, and the view pages along with the playhead.
  - The editor must request keyboard focus.

### Fixes

- **Changing preset never stops PLAY**: Play and Latch are transport state. A preset
  load (factory or file) keeps them as they are.
- **Slower rate change**: when a section's step length changes, the next step is
  recalculated from the current position. The arp must keep playing instead of waiting
  for the old step index to come round.
- **Default theme**: Obsidian Rune.
- **VST scan crash**: scan each plug-in file in a separate helper process,
  `ChordpeggioScanner.exe`, through a `KnownPluginList::CustomScanner`.
  - A crash or hang (60 s timeout) only marks that file as failed.
  - Skip Chordpeggio's own files.
  - Ship the helper next to `Chordpeggio.exe` and inside
    `Chordpeggio.vst3/Contents/x86_64-win/`.
  - Fall back to in-process scanning if the helper is missing.
  - The scanner window must not be always-on-top, so error dialogs can show.

### Tests to add

- Engine:
  - preset counts, and every melody and bass preset staying inside its grid
  - melody degree mapping
  - bass following the chord root, doubling and Pedal Tonic
  - Rests 100 % silencing every note, Accents, Range +1, Length 1/4 and Random
  - Density 0 % and 200 %
  - per-section channels
  - the rate-change resync
- Plugin self-test:
  - per-section MIDI channels
  - density and rests changing the note count
  - PLAY surviving all factory presets
  - a band preset setting a sound per section
  - the file-name format
  - ROLL ALL producing a playable song
  - the scanner skipping Chordpeggio
- Demos: full-band renders (each section through its own synth), dungeon, undead,
  monster, treasure, royal, battle, battle drums, dungeon ambience and dungeon FX.


---

## v5 additions

The user's v5 request, as given:

> The notes are getting stuck, when I release the key it keeps playing the note even with
> latch disabled. Add solo and mute buttons to each section. Some of the instruments are
> too loud. Make the loud instruments quieter. Add a mixer section with volume on each
> section and a master section with stuff like compression, eq, limiter, etc. normal stuff
> to tame the mix, getting rid of the hiss, rumble, muddiness, uneven volumes, etc. Add +
> and - buttons that add or remove bars to all sections. Increase the maximum number of
> bars to double whatever it is now. Add timer to recording it shows the current playhead
> time and the total time (Current time/total time). When I use the playback in the
> recording section it plays out all through one instrument; record the tracks separately
> so they all play the instruments from their sections. Make it where you can load
> different VSTs into each section. Export 1 MIDI file that contains all tracks like a
> song and an option to export them like individual stems. Roll all shouldn't change the
> instruments when you have VSTs loaded. Add more presets to each category. All the knobs
> should give a visual representation of how they affect the notes. Add undo and redo
> buttons. Delete old audio examples, add new audio examples and a download link.

### 1. Stuck notes (bug fix, highest priority)

- Every sounding voice remembers the **MIDI channel** it started on. Its note-off goes
  out on that same channel, even if the section's channel knob changed while it played.
  Retrigger checks for an existing voice by pitch **and** channel.
- Output events in a block are sorted **stably by sample offset only**. Never move all
  note-offs in front of all note-ons at the same offset: "on A, off A, on A" must stay in
  that order. Reordering it to "off, on, on" leaves a hanging note in hosted instruments.
- Releasing the last key with Latch off ends every voice the key started, in every
  section.
- When a section is muted, soloed away or switched off, its sounding notes stop at once.
- Test: a fuzz test with thousands of random note-on/off blocks at random offsets, rates
  and settings. Every note-on must have exactly one matching note-off and nothing may be
  left hanging after release.

### 2. Mute and Solo

- **M** and **S** buttons on every section header (Melody, Arp, Chord, Bass, Record),
  saved as host-automatable parameters (`<sec>Mute`, `<sec>Solo`).
- Audible = not muted, and (no section soloed, or this section soloed).
- A muted section still feeds the chord pool: muting the Chord section while Follow is
  on keeps the Arp following the chords.
- The grid shows **MUTED** or **SILENCED BY SOLO** over a silent section.
- The mixer strips have the same M / S buttons (the same parameters).

### 3. Loudness: quieter loud instruments

- Measure every built-in sound: the louder of a held triad and a staccato triad, through
  an 80 Hz high-pass, as RMS. Store a gain trim per preset in a generated table
  (`SynthLoudness.inc`, made by `Tools/measure_loudness`), aiming at -21 dB RMS.
  Trims are clamped to 0.15 to 1.6.
- Also cap release at 2.5 s and delay feedback at 0.55, so pads and FX can't build up.
- Test: the loudness spread across all factory sounds must stay under 12 dB.

### 4. Mixer and master section

A **MIXER** tab next to **RECORD** at the bottom of the window.

- **Strips** for Melody, Arp, Chord, Bass and Record: name, current sound / VST, a
  vertical **volume fader** (-60 dB = off .. +6 dB), a **pan** knob (constant power), M,
  S and a level meter. Defaults leave headroom: Arp -3, Chord -4, Melody -1, Bass -2,
  Record 0 dB.
- **Master section** (on by default; one toggle bypasses it), in this order:
  1. **Rumble**: a 4th-order high-pass (20 = off .. 200 Hz, default 35 Hz).
  2. **Low**: a low shelf at 120 Hz (±12 dB).
  3. **Mud**: a bell at 300 Hz (-12 .. +6 dB, default -2).
  4. **Presence**: a bell at 3 kHz (±12 dB).
  5. **Air**: a high shelf at 9 kHz (±12 dB).
  6. **Hiss**: a 4th-order low-pass (2 kHz .. 20 kHz = off, default 16 kHz).
  7. **Width**: mid/side, 0 .. 200 %.
  8. **Compressor**: soft knee, Threshold, Ratio, Attack, Release, Makeup, and a
     gain-reduction meter.
  9. **Output** gain.
  10. **Limiter**: 64-sample look-ahead brickwall with a Ceiling (default -1 dBFS) and a
      final safety clamp.
- **Master presets**: Default, Glue & Balance, Clean & Clear, Cinematic Wide,
  Loud & Punchy, Soft Ambience, Bypass. **Reset Mix** restores all faders and pans.
- The mix applies to the internal synths, to section VSTs and to exported audio.
  A shared VST gets the section volume as velocity scaling.
- Tests: the limiter holds a hot mix under the ceiling, and the rumble filter removes a
  25 Hz tone by at least 14 dB.

### 5. Bars: + / − and 16 bars

- The maximum loop length doubles from 8 to **16 bars** in every section (`kMaxBars`).
- **Bars −** and **Bars +** in the top bar change every section's length by one bar.
  "+" repeats the existing loop into the new bar(s) so the music continues; "−" trims
  the last bar. Each change is one undo step.

### 6. Record section

- **Timer** in the Record header: `current / total`, as `m:ss.s / m:ss.s`. The current
  time counts while recording or playing back; the total is the clip length.
- **Per-section recording**: each recorded note keeps the **section it came from**
  (Melody, Arp, Chord, Bass, or live input) and its channel. Playback sends each note to
  that section's instrument (its own VST, the shared VST or its built-in sound) and
  channel. Saved with the session (a 6th field in the note text).

### 7. A VST per section

- Every section's **sound menu** lists "VST for this section only": every scanned
  instrument, plus **Remove VST**. A section with its own VST plays through it; otherwise
  through the shared VST (the top **Instrument** box); otherwise through its built-in
  sound.
- **Edit VST** on the section opens that plug-in's editor in its own window.
- Section VSTs and their state are saved in the session and restored when it loads.
- When a section's route changes, all-notes-off goes to the old route.
- **ROLL ALL** and the section dice **keep** any loaded VST ("keeps <name>"). They only
  pick new built-in sounds for sections without a VST.

### 8. Export

- **Song MIDI**: one format-1 `.mid` with a tempo / time-signature track and one named
  track per audible section (Melody, Arp, Chord, Bass, Record), each on its own channel,
  with the instrument name as a meta event.
- **Stems**: one `.mid` **and** one `.wav` per audible section, rendered with that
  section's own instrument (VST or built-in) through the mixer.
- If Record playback is on and the clip has notes, the recording is the song.
- Mute / Solo apply to exports.

### 9. Knobs show their effect in the grid

Use one shared function for both playback and the grid preview, so what you see is what
plays:

- **Density** below 100 % removes notes in a stable, repeatable order. Removed notes show
  as dashed ghosts with an ×. Above 100 % added fill notes show as dashed "+" notes.
- **Rests**: rested notes show as dashed ghosts.
- **Length**: the filled part of a note shows the length that plays, with an outline at
  the drawn length.
- **Velocity / Accents**: brightness follows the velocity that plays; accented notes get
  a bright cap and ">".
- **Octave / Range**: a badge in the corner ("Octave +1", "Range +1").
- Test: the preview equals the notes the engine plays for several knob settings.

### 10. Undo / Redo

- **Undo** and **Redo** buttons, plus Ctrl+Z, Ctrl+Y and Ctrl+Shift+Z.
- A snapshot holds all parameters (except Play, Latch and Sound), every pattern, the
  section sounds, names and style. Up to 100 steps.
- A snapshot is taken after each change once the mouse is released, so a whole knob
  drag is one step.

### 11. More presets in every category

v5 adds about 55 arps, 48 progressions, 39 melodies, 33 bass lines, 21 sounds
(including Heroic Lead, Tuba Section, Kantele, Elven Lute, Victory Brass, Frame Drum
Deep, FX Lightning Crack, FX Secret Passage) and 28 factory scenes. Every list stays
grouped by category, and every name is unique.

### 12. Tests and demos

- Engine checks: the stuck-note fuzz, same-pitch ordering, mute / solo, preview equals
  playback, 16 bars, record sources surviving save/load, multi-track MIDI, the limiter,
  the rumble filter and the loudness spread.
- Plugin self-test: release stops sound, mute / solo, mixer fader, master volume and
  limiter, Bars ±, undo / redo, the song MIDI tracks, stem files, record sources and
  channels, and the record timer.
- Demos: replace the old audio. Add new full-band demos through the default mix, one
  record-playback demo (each section on its own instrument) and a mixer before/after
  pair.


---

## v6 additions

The user's v6 request, as given:

> Scan vst window disappears when you move the mouse now
> Follow gets renamed to Thru and chords can also play thru the other sections.
> The new Follow button behaves differently now, it can make everything follow whatever section is selected in the dropdown now.
> Add a variation after loop button to each section. It creates a variation at the end after a loop is completed. Then it returns to the original state, then back to the same variation that was created after another loop and this process repeats. Useful for making non repetitive sequences.
> Add pads and drums sections
> Record section can becomes a tab like mixer, this gives it more room.
> Pads and Drums take it's spot.
> When I loaded a template it didn't load any of the vsts I had on each section. It needs to load the vst and the current state of the vst, which would include the preset it was using when the template was saved.
> Follow is off by default
> Saving and exporting stops the playback
> Add behavior dropdown to each section.
> This makes the midi behave like strings, brass, woodwinds, or drums/percussion so it sounds and behaves the same way the real instruments do. This should make the instruments sound more like the real thing when enabled on the section.
> Each section has a pattern button. A pattern plays a new MIDI sequence that often plays in a different note while staying in scale. Patterns should fit well with the previous sequence. After one loop there sequence moves to the next pattern, then the next, until it loops to the beginning. Max of 4 patterns. This makes longer melodic sequences.
> Add new audio examples and download link when finish

### 1. Layout: Pads and Drums take Record's place

- Seven sections: Arp, Chord, Record, Melody, Bass, **Pads**, **Drums** (keep the old
  indices so old sessions load; Pads = 5, Drums = 6).
- Rows: Melody | Arp, Chord | Bass, then a tab bar: **PADS + DRUMS** (default) shows
  Pads | Drums; **RECORD** shows the Record roll; **MIXER** shows the mixer. Record and
  Mixer get more height than a sequencer row. The chosen tab is remembered.
- The Mixer has a strip for every section (7).

### 2. Pads section

- Rows are **tones of the current chord** climbing through octaves (R, 3, 5, R+, 3+, ...,
  labelled with the note that sounds). Pads always take the chord from the Chord section
  when it is on, else the held notes.
- About 30 pad presets: Sustained, Swells, Pulsing, Rhythmic, Royal & Battle, Ambient &
  Dungeon. Gen makes random held voicings. Default: "Sustained Triad", 4 bars, quarter
  rate, gate 100 %, a soft string sound.

### 3. Drums section

- 12 rows, one per kit piece, sent as **General MIDI drum notes on channel 10**: Kick 36,
  Stick 37, Snare 38, Clap 39, Lo Tom 41, Mid Tom 45, Hi Tom 48, Closed Hat 42, Open Hat
  46, Tambourine 54, Crash 49, Ride 51. No transpose, no scale.
- About 40 grooves: Battle & War, Marching & Royal, Tavern & Folk, Adventure, Dungeon &
  Undead, Cinematic, Percussion. Gen makes a random groove with a fill.
- The sound menu lists **built-in drum kits** (Orchestral Battle Kit, Taiko Ensemble (Medieval War Drums from v10),
  Medieval Folk Kit, Marching Army Kit, Dungeon Percussion: each row is played by a
  built-in sound at its own pitch and level) or a VST for the section.

### 4. Thru (was Follow)

- **Thru** menu: Off, Arp, Melody, Bass, Pads, All. The chords stop playing on their own
  and play through the chosen section(s): the Arp steps through the chord notes; Melody
  snaps to chord tones; Bass follows the chord root; Pads voice the chord; All does all.
- **Off is the default.** Presets and sessions from before v6 open with Thru Arp when
  their old Follow switch was on (it was on by default), so they sound the same.

### 5. Follow (new)

- **Follow** menu: Off (default), Melody, Arp, Chord, Bass, Pads, Drums, plus a mode:
  - **Rhythm**: the other sections play only when the leader plays a note. They keep
    their own notes but take the leader's timing.
  - **Harmony**: the others move with the leader's notes: the leader's scale degree
    (the chord degree for Chord) transposes them within the scale.
  - **Both**.
- Drums never transpose. The mode menu is disabled while Follow is Off.

### 6. Var: variation after each loop

- A **Var** toggle on every section. When on, the loop plays **original, variation,
  original, variation...**: the same variation each time (it only changes when the
  pattern or settings change).
- The variation changes the end of the loop: the last bar of a melody, arp or bass, the
  last chord, a drum fill (tom roll and a crash) for Drums. It stays in the scale.

### 7. Pat 1-4: patterns that take turns

- A **Pat** button on every section cycles 1-4. With N patterns, each loop plays the next
  pattern, then wraps to the first. Pattern 1 is the one you edit.
- Patterns 2-4 are new sequences made from pattern 1 that fit it: moved to other scale
  degrees (for example up a third, down a step, up a fifth for a melody; root moves for
  bass; other inversions for chords), with some re-phrasing, always in scale. Drums get
  new grooves instead (extra kicks and open hats, eighth hats and tambourine, half-time).
- Var and Pat combine: each pattern gets its own loop variation.
- The grid shows a badge while playing: "Pattern 2/3  Variation".
- Song MIDI, stems and audio exports are long enough for every section's whole cycle (up
  to 64 bars).

### 8. Behavior menu

On every section: Off, Strings, Brass, Woodwinds, Drums / Perc. It shapes the MIDI the
way real players do, and the built-in synth plays it that way too:

- **Strings**: slightly late, soft attacks; legato overlap; swells (CC1 and CC11) on long
  notes; delayed vibrato; range kept to E1-G7.
- **Brass**: accented phrase starts, short notes tongued shorter, a little timing spread,
  a brighter attack with a small pitch scoop; range kept to a brass range.
- **Woodwinds**: one note at a time (a new note ends the last), breath on long notes,
  delayed vibrato, a little breath noise in the synth; woodwind range.
- **Drums / Perc**: accented downbeats, softer off-beats, short hits, a flam on very
  loud notes; no CCs.
- Expression goes to VSTs as CC1 (dynamics) and CC11 (expression), only to that section.

### 9. Templates bring back every VST and its preset

- **Save Tpl** stores the shared VST, **every section's own VST with its full state** (so
  the preset it was using comes back), and every built-in sound, including the drum kit.
- Loading a template loads all of them; a section with no VST in the template goes back
  to its built-in sound. If a VST's file moved, it is found again in the scanned list by
  name. A VST that cannot be loaded is named in the message.

### 10. Saving and exporting never stop playback

- Audio exports (Export MP3, Stems) are prepared on the message thread (notes, sounds,
  offline copies of the VSTs) and **rendered on a background thread**. The UI and the
  audio thread keep running; the export buttons are disabled until it finishes.
- Saving or exporting never touches PLAY or Latch (they are put back if anything changed
  them), and the top toggle buttons never take keyboard focus, so Enter or Space closing
  a dialog cannot switch PLAY off.

### 11. VST scanner window stays in front

The sequencer grids took keyboard focus when the mouse entered them, which brought the
main window in front of the scanner. A grid now only takes focus when the main window
is already the active window.

### 12. Presets, dice, tests, demos

- 13 new **Orchestra** scenes with Pads, Drums, patterns, Var and behaviours, including
  "Chords Thru Everything", "Follow the Drums" and "Follow the Melody".
- Section dice and ROLL ALL roll Pads (pad presets and sounds) and Drums (grooves and a
  matching kit), and sometimes switch on Var and 2-4 patterns.
- Plugin self-test: Follow and Thru off by default, Drums on channel 10 with GM notes,
  Pads play, Thru Pads / Melody, Follow rhythm and harmony, Var alternates A V A V,
  3 patterns cycle 1 2 3 1, patterns stay in scale, Strings send CCs, Percussion
  shortens notes, templates restore sounds and kits, v5 sessions migrate, an export on
  another thread while playback continues, PLAY survives save and export, Orchestra
  presets and ROLL ALL use Pads and Drums.
- Demos: replace the old audio with full-orchestra demos (Pads and Drums on), Thru, Follow,
  patterns, Var on/off and Behavior on/off pairs, a drum kit and an ambient pad demo.

## v7 additions

The user's v7 request, as given:

> Chordpeggio update
>
> Patterns and variations appear in the sequencer when they are playing.
> Stop playback when saving and exporting
> Replace pads with counter which is counter melody
> Chords can behave like pads, giving them single note options too
> Variation adds variations to every pattern after the first original generation now.
> New behavior, bass that makes an instrument behave like a bass.
> Program opens with the last settings when it closed.
> The old battle drums and percussion presets use the bass, they should not use the drums section
> Create more presets utilizing the new sections and features like patterns.
> Add a dropdown in front of follow. It has all the instruments plus an All option. Makes it where you can have the melody for example follow the chords, this affects the notes of the patterns too.
> Do the same for Thru so you can make other sections play through each other, not just chords.
> For the play option at the top, add octave after Key so you can play and export everything in different octaves.
> The bars knob in every section can be made into volume instead
> Delete old audio examples
> Add new audio examples and download link when finish

(The battle-drum line is read as "they should **now** use the Drums section".)

### 1. Counter replaces Pads

- Section 5 is now **Counter**: a second melody that answers and harmonizes the Melody.
  Tab: **COUNTER + DRUMS**. Its rows are scale degrees like Melody (20 rows, starting a
  little lower), default sound French Horns, default pattern "Rising Answer".
- **Mode** menu on the section:
  - **Scale**: plays the drawn scale degrees.
  - **Chord Snap**: moves each note to the nearest tone of the current chord.
  - **Chord Tones**: rows are chord tones.
  - **Against Melody** (default): plays below the melody and moves any note that would
    clash with the melody note sounding at that moment (unison, a second, a tritone, a
    seventh) to the nearest scale note that doesn't, within a third.
- 34 counter presets: Heroic Counterlines, Royal & Noble, Battle Counterlines, Elven &
  Mystic, Tavern & Village, Dungeon & Dark, Ambient & Cutscene, Sorrow & Lament, Wonder &
  Adventure. Gen writes a new counterline.
- Old sessions: the Pads section loads switched off with an empty pattern, so they sound
  as before; Thru "Pads" becomes Thru "All".

### 2. Chord Style: pads and single notes

A **Style** menu on the Chord section: **Chords** (as before), **Pad** (each chord held
until the next one, softer, for sustained pads), and single-note options **Root**,
**Third**, **Fifth**, **Top Note**, plus **Power** (root, fifth, octave). Single notes
stay near the register of the voiced chord.

### 3. Var: three variations after the original

With Var on, the loop plays the **original once, then variation 1, 2, 3, 1, 2, 3...**
With several patterns, each pattern plays as written the first time round and then cycles
through its own three variations: P1 P2 P1V1 P2V1 P1V2 P2V2... Variations change the end
of the loop differently each time (another bar, the arp varied twice, a drum fill or
ghost notes).

### 4. The grid shows what plays

While a section plays a later pattern or a variation, its grid draws **those notes**
(not pattern 1), with a badge "Pattern 2/3  Variation 1". Hovering or editing the grid
shows pattern 1 again ("editing Pattern 1").

### 5. Bass behaviour

Behavior gets **Bass**: notes fold into the bass register (E1-G3), only one note sounds
at a time (the lowest of a stack wins, a new note ends the last), downbeats are accented.
It turns any section, an arp for example, into a bass line.

### 6. Thru and Follow between any sections

- A **source dropdown in front of Thru**: Chord, Melody, Arp, Bass, Counter or All. The
  source goes silent and plays through the Thru target (Arp, Melody, Bass, Counter,
  Chord or All):
  - Arp: steps through the source's sounding notes. A one- or two-note source (a melody)
    gets the current chord's tones added in the octave above it, so the arp does not just
    climb in octaves.
  - Melody / Counter: snap to the source's notes.
  - Bass: follows the source's lowest note.
  - Chord: harmonizes the source's top note with a chord from the scale.
  - **All** as source: every other section plays through the target.
- A **target dropdown in front of Follow**: All, Melody, Arp, Chord, Bass, Counter or
  Drums. Only the picked section follows the leader; for example Melody follows Chord.
  Harmony following moves **every pattern and variation** of that section.

### 7. Octave after Key

An **Oct** control (-3 to +3) next to Key moves everything Chordpeggio plays (and every
export, song MIDI and stems) by octaves. Drums and played-through input are not moved.

### 8. Volume knob instead of Bars

The first knob on every section is now **Volume** (the section's mixer fader). Bars is
still set with the bar - / + buttons.

### 9. Saving and exporting stop playback

Save preset, Save template, Export MP3, Song MIDI and Stems now **stop PLAY** and send
all-notes-off first (this replaces v6's "keep playing").

### 10. Opens with the last session

The standalone app saves its whole state (every section, pattern, sound, VST and mixer)
to `Session/LastSession.xml` in the user folder a couple of seconds after each change and
on exit, and loads it on start, with PLAY off. If loading crashed last time it is skipped.
The VST3 keeps using the host's saved state.

### 11. Battle drums use the Drums section

The 20 "Battle Drums" / "Percussion" arp presets and 25 bass presets are gone from Arp
and Bass and are now **Drums grooves** (kit pieces mapped by name: taiko, timpani, gong,
frame drum, tambourine, anvil...), 50 in the Battle Drums and Percussion categories.
Factory scenes that used them now use the Drums section.

### 12. Presets, tests, demos

- 18 new **Ensemble** scenes: Hero's Duet, Knight's Descant, Melody Thru Arp, Chords
  Harmonize the Melody, Counter Thru Bass, Melody Follows the Chords, Bass Follows the
  Drums, Low Octave Siege, High Fairy Court, Tavern Fiddles, Crypt Canon, All Thru the
  Arp, Requiem Pads, Cavalry Variations, Victory Power Chords, Desert Answer, Everyone
  Follows the Bass, Cello Bass Behavior (221 factory presets).
- Dice roll Counter and Chord Style.
- Tests: counter plays in key and under the melody with no clashes, every Thru pairing,
  Follow target, Var order, Chord Styles, Bass behaviour, Octave, stop on save / export,
  last-session restore, migration, moved drum grooves, a stuck-note fuzz over all the new
  options.
- Demos: replace the old audio with v7 demos.

## v8 additions

The user's v8 request, as given:

> Chordpeggio update
>
> MIDI generations don't always have to start and end with notes in the first and last bars.
> Changing vst instruments in one section changed it for all of them. That needs fixed.
> Post download link when finished

### 1. Generated phrases breathe at the edges

After a generator (Gen on any section) builds its pattern, a phrase-shaping step can:

- **enter late**: the first beat or two is a rest (a pickup feel), or the line only comes in
  at bar 2;
- **stop early**: the line ends a beat or two before the loop ends (its last note held up to
  a beat), or the whole last bar rests.

Odds per section (start late / enter in bar 2 / end early / empty last bar):

| Section | Late | Bar 2 | Early | Empty last bar |
|---------|------|-------|-------|----------------|
| Melody, Counter | 30 % | 15 % | 35 % | 20 % (3+ bars) |
| Bass | 25 % | - | 35 % | - |
| Arp | 25 % | 10 % | 30 % | 12 % (3+ bars) |
| Chord | - | - | 35 % (the last chord cut short, at most half a bar) | - |
| Drums | - | - | 30 % (a break before the loop; the step-1 hit and a crash stay) | - |

A shaped pattern always keeps at least two notes, every note stays in the grid, and chords
and drums always keep their downbeat. Patterns 2-4 and Var variations grow from the shaped
pattern 1, so they keep its shape.

### 2. A section's sound changes only that section

The bug: picking a built-in sound (or a drum kit) in one section **unloaded the shared VST**,
so every other section using it changed too. A section's Edit button opened the shared
synth, so editing it changed several sections. And the top bar's sound menu removed every
section's own VST.

The fix:

- Every section has its own **"use the shared VST"** switch. Its sound menu has a new item
  **"Use the shared VST: <name>"** when a shared VST is loaded.
  - Picking a built-in sound or kit moves **only that section** off the shared VST. The
    shared VST stays loaded for the others.
  - Picking a VST loads it into that section only, as before.
  - "Use the shared VST" brings that section back to it.
- A section's **Edit** button opens that section's own synth editor, or the VST it plays.
- Top bar:
  - The **Shared** box (was "Instrument") loads the shared VST for every section without its
    own VST.
  - The top bar's sound menu sets the built-in sound of every section **without its own
    VST**. Section VSTs are kept.
- The switches are saved with sessions, templates and undo. Older sessions open with every
  section on the shared VST, as before.
- Exports (MP3, stems) use the same routing as live playback.
- Self-test: loads a real VST3 as the shared instrument (`CHORDPEGGIO_TEST_VST3`), changes
  the Melody's sound and checks every other section stays on the shared VST; gives the Arp
  its own VST and checks nothing else changes.

## v9 additions

The user's v9 request, as given:

> Chordpeggio update
>
> Add more presets, need pads with simple arpeggios above them creating relaxing magical
> fantasy ambient themes for resting areas or respite or magical fountains or peaceful weapon
> shop scenes. Add some more battle or monster intro theme music for lizard men, golem,
> werewolf, cyclops, etc. spooky themes for ghoul, ghast, wight, skeleton warrior, etc. more
> magical sound effects and dungeon effects like bubbling creek, magical aura, mysterious
> light, sirens singing, etc. need more royal fanfare brass heavy presets, add some more
> tavern music presets, some low strings tough sounding getting ready for battle presets. Add
> more peaceful elven forest themes with flutes and pads or strings. Add some baroque themes.
> More item shop themes. Really add lots of fantasy presets to all the preset categories. Even
> add some new fantasy instrument presets as well. More synth pads for sure.
> Add squares with numbers inside them that signify the pattern numbers so you can click on
> those to Jump to that pattern to edit it or see it. With this variation button can be turned
> on or off for each pattern. Pattern 1 takes you back to the original generated MIDI so
> anything generated now will always be considered pattern 1. Add progressions next to
> patterns. Like 1, 2, 1, 3 for example so you can make patterns repeat now for every section.
> Delete the old audio examples and Add lots of new audio examples and download link when
> finish

(It also reported that Windows Defender flagged the download again; see section 4.)

### 1. Pattern squares

The **Pat** button is replaced by four numbered squares, **1 2 3 4**, on every section
(next to **Var** and the new **Order** box).

- **Click a square** to show that pattern in the grid. Everything you draw, erase, Invert,
  Vary or Clear then applies to that pattern.
- **Pattern 1** is the generated / drawn pattern. **Gen**, section presets, Import and
  factory presets always write pattern 1 and jump back to it.
- Patterns 2-4 are **made from pattern 1** (as in v6) until you edit one. Once edited it is
  **your own** (a dot in its square) and keeps your notes even when pattern 1 changes.
- A **dim square** is beyond the section's pattern count: clicking it adds patterns up to it.
- **Right-click** a square (2-4): *Make it from pattern 1 again*, *Copy pattern 1 into it*,
  *Clear it (draw from scratch)*, *Remove pattern N and above*.
- The square that is **playing** gets a bright outline; a small bar under a number means its
  Var is on.
- The grid badge says which pattern is shown, whether it is made from pattern 1, the
  variation playing and which pattern plays if it isn't the shown one. While the shown
  pattern plays one of its variations the grid shows that variation, except under the mouse.

### 2. Var per pattern

**Var** now belongs to the shown pattern: each pattern has its own switch (parameters
`<sec>_varLoop` for pattern 1, `<sec>_var2..4`). A pattern with Var on plays as written the
first time it comes round, then variations 1, 2, 3 in turn; a pattern with Var off always
plays as written. Sessions from v8 and older (one Var switch) open with Var on every pattern
when it was on.

### 3. Pattern order

An **Order** box next to the squares takes the order the patterns play in, one per loop, e.g.
`1 2 1 3` (commas or spaces; up to 16 steps; empty = 1, 2, .., N in turn). A number above
the pattern count raises the count. Variations count per pattern: with Var on pattern 1
only, `1 2 1 3` plays 1, 2, 1·V1, 3, 1·V2, 2, 1·V3, 3, 1·V1 ...

- Stored per section (packed into an atomic, so the audio thread reads it without locks) and
  saved with sessions, presets and undo. Factory presets and section dice reset it (the dice
  sometimes roll an order such as `1 2 1 3`).
- Song MIDI, stems, MP3 and section MIDI exports render the whole order (with variations)
  and the hand-made patterns.

### 4. Downloads without the "virus detected" warning

The zip built by the cross-compiler (clang-cl + lld, no Rich header) kept tripping Windows
Defender's machine-learning heuristics. The download is now the **Visual Studio (MSVC)
build from GitHub Actions**, published as the GitHub release `windows-build` on every push:
`https://github.com/Culdsteve/Chordpeggio/releases/download/windows-build/Chordpeggio-Windows-x64.zip`.
The zip carries the VST3 (scanner inside), the standalone app, the scanner, README, INSTALL
and the audio examples.

### 5. Content pack

New sounds (69), in two new categories and the existing ones:

- **Synth Pads**: Moonlit Saw, Glass Choir, Warm Analog, Shimmer, Dreamweaver, Starfall,
  Crystal Cavern, Sorcerer's Haze, Soft Square, Fountain Mist, Twilight Synth Strings, Dark
  Matter, Sunbeam, PWM Dusk, Elysian Fields, Frost Bloom.
- **Fantasy Instruments**: Moon Harp, Fairy Dulcimer, Dragonbone Flute, Crystal Lyre, Elven
  Zither, Dwarven Horn, Spirit Bells, Wyrm Cello, Faerie Ocarina, Starglass Marimba, Goblin
  Squeezebox, Rune Kalimba, Sylvan Panpipes, Titan Hammer Harp, Wisp Lantern Glass.
- Strings (Low Strings Ominous, Cello Ostinato Marcato, Baroque Strings, Tavern Fiddle),
  brass (Royal Brass Ensemble, Fanfare Trumpets Bright, Imperial Trombones, Brass Swell),
  woodwinds (Elven Alto Flute, Forest Piccolo, Baroque Recorder), keys (Baroque
  Harpsichord, Chamber Organ, Tavern Accordion, Merchant's Music Box, Bard's Lute Bright),
  Sirens Choir.
- Effects: FX Magical Aura, Mysterious Light, Sirens Singing, Fountain Sparkle, Wishing Well,
  Enchantment, Fairy Dust Trail, Rune Glow; dungeon ambience Bubbling Creek, Underground
  Waterfall, Steam Vents, Echoing Cavern Wind, Glowing Moss Grotto; monster FX Lizardman
  Hiss, Golem Footsteps, Werewolf Howl, Cyclops Roar, Ghoul Moan, Wight Whisper, Ghast
  Shriek, Bone March Rattle.
- Every new sound is loudness-matched with `measure_loudness`.

New patterns: 60 arps (new categories **Rest & Respite**, **Baroque**, **Shops &
Merchants**, **Tavern**, **Monster Intros**, **Spooky & Undead**, plus elven, fanfare and
low-strings ostinatos), 48 progressions, 25 melodies, 17 bass lines, 11 counter melodies and
18 drum grooves.

New factory presets (97), in new menu groups:

- **Rest, Respite & Fountains**: a Pad-style chord on a synth pad with a simple arp above it
  (Healing Fountain, Inn at Twilight, Save Crystal, Peaceful Weapon Shop, Sanctuary, Moonlit
  Campfire, Wishing Well, Gentle Waters ...).
- **Monster Intros** (Lizardmen Ambush, Golem Awakens, Werewolf Moonrise, Cyclops Rampage,
  Troll Bridge, Harpy Nest, Ogre Warlord, Basilisk Gaze), **Spooky Undead** (Ghoul Feast,
  Ghast Hollow, Wight Barrow, Skeleton Warriors, Phantom Ballroom ...).
- **Royal Fanfares (brass)**, **Tavern**, **Before the Battle (low strings)**, **Elven
  Forest** (flutes over pads or strings), **Baroque**, **Item, Potion & Weapon Shops**,
  **Synth Pads**, **Fantasy Instruments**, and more **Magic FX**, **Dungeon FX** and
  **Monster FX**.
- Several use the new pattern order (e.g. `1 2 1 3`) and per-pattern Var.

### 6. Tests and demos

- Engine checks: order `1 2 1 3` with Var on pattern 1 only gives `0 4 1 8 2 4 3 8 1`
  (pattern × 4 + variation); Var on pattern 3 only; a hand-made pattern 2 plays as drawn;
  order `1 2` plays pattern 1 then the hand-made pattern; the stuck-note fuzz also rolls
  orders, per-pattern Var and hand-made patterns.
- Plugin self-test: the order text is cleaned and raises the pattern count; playback follows
  the order; edited patterns survive save / load and undo; v8 sessions get Var on every
  pattern; factory presets clear the order and hand-made patterns.
- The audio examples are all new (50), covering the new presets and the pattern features.

## v10 additions

The user's v10 request, as given:

> Chordpeggio update
>
> The harps, lutes, chimes, celestas, basically all the plucked and high pitch percussion
> instruments are way too loud and shrill, so fix that. Add fx section. Add EQ, Unison,
> chorus, delay, and reverb to each of the instrument tracks. Can you add sound fonts as an
> option too? Harps, drums, percussion, and most real instruments sound better as sound
> fonts. Just make a sound font player and download a royalty free commercial free general
> MIDI sound font bank and use that. Replace taiko drums with timpani or European medieval
> times drums for the hybrid synth. Delete or Audio examples to free up space and Post lots
> of new audio examples with the new sound font player and effects on each track. Post
> download link when finished.

### 1. Plucked strings and bells: quieter and softer

- The built-in synth's plucked sounds (harps, lutes, dulcimers, harpsichords, mandolins,
  kantele, zithers) start with a darker pluck (pluck tone 0.12 + 0.6 x old tone), a filter
  no brighter than 0.7, and a softer second oscillator. Bells, mallets, celestas, music
  boxes, chimes and glass sounds get a filter no brighter than 0.76, 30 % less FM and a
  quieter high partial. Effects (FX ...) are left alone.
- The level-matching table (`SynthLoudness.inc`) is measured again with a loudness that
  hears like an ear does: the 2 kHz and up band counts double, and a sound is scored by its
  **loudest 100 ms** as well as its average, so a sharp pluck attack is no longer "quiet on
  average" and turned up. Every sound is matched to -19 dB.
- An engine check keeps every pluck and bell within 6.5 dB of a string pad's peak on the
  same chord.

### 2. SoundFont player

- **TinySoundFont** (MIT, `Source/ThirdParty/tsf.h`) plays `.sf2` banks. The factory bank
  is **GeneralUser GS 2.0.3 by S. Christian Collins** (free for any use, commercial
  included; 287 instruments incl. 13 drum kits, 32 MB). It ships inside the VST3 bundle
  (`Chordpeggio.vst3/Contents/Resources/GeneralUser-GS.sf2`) with its licence; the
  Standalone next to it finds it there. Other places searched: `CHORDPEGGIO_SOUNDFONT`,
  folders next to the plug-in, `Documents/Chordpeggio/SoundFonts`, the Common Files VST3
  bundle.
- Every section has a **Sound source**: *Built-in Synth* or *SoundFont*, and an
  **Instrument**: *Auto* (the General MIDI instrument that matches the section's built-in
  sound: Concert Harp -> Orchestral Harp, Lute -> Nylon Guitar, Medieval War Drum ->
  Timpani...) or any of the 128 GM programs. Drums pick a kit (Orchestral by default; the
  Medieval Folk kit -> Room kit).
- **Auto source**: a sound that is a real instrument (harps, lutes, strings, brass,
  woodwinds, choirs, organs, percussion, drums) plays from the SoundFont; synth pads,
  fantasy instruments and FX stay on the built-in synth. Factory presets, section dice and
  sessions from v9 and older are set up this way, with a matching FX preset.
- Loading runs on a background thread; the audio thread swaps the new bank in without
  locks. **Load .sf2...** picks any bank (saved with the session); **Factory bank** goes
  back. A missing bank falls back to the built-in synth.
- Per-program level trims for GeneralUser GS (`SoundFontLoudness.inc`, measured the same way
  as the synth) keep every instrument level; the orchestra kit's missing cymbals and hats are
  mapped to ones it has.

### 3. FX section (the **FX** tab)

Every instrument track (Melody, Arp, Chord, Bass, Counter, Drums, Record) has its own FX
chain, saved as parameters (`<sec>_fxOn`, `_fxLowCut`, `_fxHighCut`, `_fxLow`, `_fxMid`,
`_fxMidHz`, `_fxHigh`, `_fxUniVoices`, `_fxUniCents`, `_fxUniMix`, `_fxChoMix`, `_fxChoRate`,
`_fxChoDepth`, `_fxDlyMix`, `_fxDlyTime`, `_fxDlyFb`, `_fxRevMix`, `_fxRevSize`,
`_fxRevTone`) so hosts can automate them:

1. **EQ**: low cut, high cut, low shelf (200 Hz), mid peak (frequency knob), high shelf
   (5 kHz).
2. **Unison**: 1-4 voices, detune in cents, mix; slowly drifting pitch-shifted copies
   spread across the stereo field.
3. **Chorus**: mix, rate, depth.
4. **Delay**: tempo-synced ping-pong (1/16 to 1/2, dotted and triplet), feedback, mix.
5. **Reverb**: stereo hall with predelay; mix, size, tone.

The tab also has the track's sound source and instrument, the bank's status and buttons,
18 FX presets (Concert Hall, Cathedral, Tavern Room, Soft Harp & Bells, Elven Shimmer, Wide
Unison, Battle Drums, Dungeon Echo, Dreamy Delay, Ghostly, Lo-Fi Music Box ...), *Copy FX to
all tracks* and *Reset FX*. The FX run on the built-in synth, the SoundFont and a section's
own VST (not on the shared VST). Exports (stems, MP3, WAV) render the SoundFont and FX too.

### 4. No more taiko

The hybrid synth's taiko is replaced by European medieval drums and orchestral timpani:
**Medieval War Drum** (a deep rope-tensioned field drum), **Medieval Field Snare** and
**Concert Timpani**. The *Taiko Ensemble* kit is now **Medieval War Drums** (war drum kick,
field snares, timpani toms, castanets, tambourines, tam-tam, timpani roll). Presets and
grooves that said taiko were renamed (*Field Drum Muster*, *Timpani Siege*, *Timpani
Thunder* ...); old sessions that name the taiko sound or kit load the new ones.

### 5. Presets and audio

- 25 new **SoundFont + FX** factory presets (harp by the fountain, royal brass hall, tavern
  night live, medieval war drums, timpani siege, cathedral choir, dungeon echo harp, ghostly
  unison, wide unison synth pad, moonlit pond delay ...).
- The old audio examples are deleted; all new ones are rendered with the SoundFont player
  and per-track FX.

## v11 additions

The user's v11 request, as given:

> Chordpeggio update
>
> Add more presets
> Mummy theme, witch's hut, graveyard, haunted forest, comfy wizards cottage, trumpeting
> charge, barbarian battle, noble knight, fairie forest, swamp creature, oaken treant, scary
> gorgon, headless horseman chases, magical library, and more relaxing ambient themes that
> use pads. Make effect presets for brass, strings, bass, woodwinds, and percussion/drums
> that match the eq and effect settings for those kind of interments. Add rhythm and harmony
> buttons to each track that make them behave that way. Add different rhythm types. Add a
> plugin like fl studio soungoodizer to the master track to make things sound better, add a
> free preset settings to it. Add panning if it's not already there to each section so
> things get spread out. Make the audio demos page shareable so my bother can hear them.
> Delete old Audio examples to free up space and Post lots of new audio examples, add a few
> audio examples that use the big dice. Post download link when finished.

### 1. Rhythm and Harmony per track

- Every section has `rhy` (Rhythm on/off), `rhyType` (20 types), `harm` (Harmony on/off)
  and `harmType` (10 types). The UI shows them as a third header row on Melody, Arp, Chord,
  Bass and Counter (Drums and Record ignore them).
- A rhythm type is a period in quarters and a list of hits (position, accent). With Rhythm
  on, each note is re-played on the hits that fall inside it, on the grid aligned to the
  song clock; each hit lasts 82 % of the gap to the next one; unaccented hits play at 80 %
  velocity. A note with no hit inside plays unchanged. Behaviour (strings, brass...) is then
  applied to each hit.
- Harmony adds notes in the key at 80 % velocity: 3rd above/below, 6th below, triad, octave
  up/down, 5th above, the chord tone above, choir (3rd up + 6th down), 10th below. Chords
  harmonize only their top note; the bass double is not harmonized.

### 2. Sound Enhancer (master)

- `mEnhOn` (default on), `mEnhPreset` (10 presets), `mEnhAmt` (0-1, default 0.4). It runs
  after the clean-up EQ, before width, compressor and limiter.
- Linkwitz-Riley 4th-order 3-band split at 220 Hz and 3.2 kHz (allpass-compensated low
  band). Per band: compressor with automatic makeup, tanh drive and mid/side width, then a
  10 kHz air shelf. *Amount* scales every preset value from neutral, so 0 is exactly flat.
- Presets: Polish, Warm & Full, Bright & Clear, Punchy, Wide Cinematic, Epic Loud, Soft
  Ambient, Vintage Tape, Dungeon Depth, Crystal Shimmer.
- Sessions saved before v11 load with the enhancer off so they sound as they did.

### 3. Instrument-family FX presets and panning

- 13 new FX presets: Brass Section, Brass Fanfare Bright, Low Brass Power, Strings Section,
  Strings Lush, Strings Pizzicato, Bass Tight, Bass Deep Orchestral, Woodwinds Breath,
  Woodwinds Pastoral, Percussion Punch, Drums Big Room, Timpani & Toms Thunder.
- `autoFxPreset(program, sound, section)` maps GM programs and built-in sound categories /
  names to the family preset (synth pads and FX stay dry).
- Default pans: Arp +0.35, Chord -0.3, Melody -0.1, Counter +0.4, Bass/Drums/Record 0.

### 4. Content

- 32 factory presets: the requested themes, 9 relaxing ambient pad scenes, 4 Rhythm and 4
  Harmony showcases. 16 melodies, 15 bass lines, 6 counters, 20 arps, 20 progressions, 14
  drum grooves, 8 pads and 4 effects (level-matched).
- ROLL ALL: Chord/Bass get a random rhythm 25 % of the time, Melody/Counter/Arp a safe
  harmony 20 % of the time, and the enhancer gets a random preset at 30-60 %.

### 5. Demos and sharing

- `ChordpeggioSelfTest --preset-demo "<preset>" out.wav [param=value...]` and
  `--dice-demo <seed> out.wav` render through the real plugin (looped to at least ~24 s).
- The demo page is also served by GitHub Pages from `docs/` (`docs/index.html`), so it can
  be shared as a public link.

## v12 additions

The user's v12 request, as given (after asking which kinds of synthesis the built-in synth
uses, and whether another kind would make a difference — the answer was granular plus modal
synthesis, about 20 presets, with before/after demos against the current bells and pads):

> Yes, build that and also add a new feature. These sequences that are created all start
> with the arps, melodies, bass, etc. in real music those things often get added as the track
> builds. For example, maybe add an arp that only plays on pattern 2 and pattern 4. Or maybe
> start the melody on pattern 2. Maybe increase the number of patterns to 6 to allow for an
> intro and ending with patterns 2 through 5 running the chorus, verse, etc. please provide
> audio demos of the new synth and this new feature where melodies and things start and end
> on certain patterns. It would basically work the same as temporarily muting and unmuting
> the section. I'll change the settings on the GitHub after you make this update. Also
> download link to the app, Thanks

### Synth

- **Modal synthesis** (new Osc A wave `Modal`): 12 two-pole resonators per voice, tuned to
  the ratios and amplitudes of a material table (Wood Bar, Bell, Glass, Gong, Timpani,
  Tine). Excited by a half-sine mallet 0.4-7.4 ms long (`modalHardness`). Decay 0.15-14 s
  (`modalDecay`), higher modes decay faster (`modalDamp`), ratios stretched by
  `modalSpread`. The voice rings on after note-off (release up to 6 s).
- **Granular synthesis** (new wave `Grain`): up to 24 grains per voice, 4-90 grains/s
  (`grainDensity`), 15-400 ms long (`grainSize`), Hann-squared window, read from the table-morph
  oscillator; `grainSpray` adds up to ±60 cents and timing jitter; `grainShimmer` adds +12,
  +19 and -12 grains; each grain gets a random pan. Output normalised by density × length.
- 14 modal and 10 granular presets, level-matched (SynthLoudness.inc); the synth editor gets
  a Material menu and 8 knobs.

### Songs: 6 patterns and Plays in

- `kMaxPatterns = 6`: pattern squares, order text (`1`-`6`), user patterns 2-6, variation
  shifts for patterns 5 and 6.
- Per track `in1`..`in6` ("Plays in"): when the current song pattern is switched off, the
  track's steps are silent (like a mute), and Follow/Thru followers stay silent with it.
- Global `songSync` (Song, default on) and `songParts` (Length: Auto or 1-6). With Song on,
  a song pattern lasts as long as the longest enabled loop; every track starts its loop again
  at each song pattern and moves to the next entry of its order together. Variations still
  count each track's own loop repeats.
- Arrange menu with 9 arrangements plus "Give every track 6 patterns"; ROLL ALL picks a random
  arrangement 30% of the time.
- Song MIDI / Export MP3 render one full pass of an arranged song (up to 64 bars).
- State version 12; older sessions load with Song off.
- Tests: engine checks (song pattern length, sync, Plays in silence, patterns 5/6, modal and
  granular sounds ring, stereo width, no clipping) and plugin checks (params, presets, song
  export starts the melody on pattern 2, arp only in patterns 2 and 4, state round trip, old
  sessions, dice arrangements).

## v13 additions

The user's v13 request, as given:

> New synthesis sounds much better for bells and plucks. I want to always use that synth for the
> bells, plucks, shrill percussion instruments over the other synth. I really like how the plugin is
> working now. One more feature though, category select for the big dice. It'll create something in
> the selected style, for instance undead, during fx, or any of the other categories. It'll create
> sequences that match that style then. You can also leave it at random too for style. Can you make
> new presets based off the old ones that really demonstrate what it can do? Like make new themes for
> all the monsters, dungeon fx, ambient scenes, royal stuff, all the categories basically. You can
> delete the old audio examples and post new ones with these new presets. Post audio examples and
> Download link.

(and a correction sent while it was being built: "Dungeon not during" — the style is *Dungeon FX*.)

### Bells, plucks and bright percussion on the modal synth

- New modal material **String** (12 harmonic partials, plucked near the end; higher partials fade
  faster) for plucked strings. 16 new modal plucks (Concert Harp, Moon Harp, Titan Harp, Harp Bass,
  Lute, Lute Bright, Elven Lute, Mandolin, Hammered Dulcimer, Fairy Dulcimer, Harpsichord, Kantele,
  Crystal Lyre, Elven Zither, Pizzicato, Contrabass Pizzicato) and 10 new modal bells/percussion
  (Glockenspiel, Starglass Marimba, Rune Kalimba, Spirit Bells, Fog Bells, Bone Chimes, Crystal Cave,
  Anvil, Woodblock, Triangle).
- `modalVersionOf(name)` maps 37 older bell / pluck / mallet / bright percussion sounds to their modal
  versions. With the **Modal Bells & Plucks** switch (parameter `preferModal`, default on) presets,
  both dice and the sound menus use the modal version, so those sounds stay on the built-in synth
  instead of the SoundFont. Saved sessions load as saved. Drum kits play their woodblock, anvil and
  gong pieces on the modal synth.
- Every modal sound is level-matched and its strike peaks no more than 5 dB over the strings.

### Dice styles

- Parameter `diceStyle` (menu beside ROLL ALL): Random, or one of 19 styles: Undead & Haunted, Dungeon
  FX, Monster Lair, Spooky & Cursed, Royal Court, Battle & War, Boss Fight, Heroic Adventure, Tavern &
  Village, Elven & Mystic, Magic & Spells, Cutscene & Cinematic, Relaxing Ambient, Cozy & Magical,
  Treasure & Victory, Sea Sky & Travel, Sorrow & Lament, Baroque & Court Dance, Distant Lands & Desert.
- Each style lists the categories each track's patterns come from, the sounds for each track, the
  drum kits, a tempo range, enhancer presets, how likely the melody / counter / bass / drums are to
  play, and how often the chords are a held pad. ROLL ALL and each track's die use it. Preferences
  (style, modal switch) survive loading presets.

### Style themes

- 50 new presets, one or more per style: 15 monsters, 5 dungeon FX, 4 undead, 4 royal, 5 ambient
  scenes and one or two each for battle, boss, heroic, tavern, village, elven, magic, cutscene, cozy,
  treasure, sea, sorrow, baroque, desert and spooky. Most are songs (intro, verse, chorus, ending
  patterns) with tracks coming in and dropping out.

### Tests

- Engine: all modal sounds render cleanly and peak at most 6.5 dB over the strings; every mapping
  points at a real sound; the modal harp has a plucked attack and a ringing decay.
- Plugin: the switch maps (and can be turned off); every style's categories, sounds, kits and enhancer
  presets exist; 57 styled rolls use only their style's sounds and tempo, with no drums in ambient and
  laments; the 50 themes load; every factory preset name is unique.

## Web version

The request, verbatim:

> Can you make a web version of this app?

- `docs/app` (GitHub Pages `/app/`): the plug-in's engine, presets, dice and dice styles compiled to
  WebAssembly with Emscripten and run in an AudioWorklet. FactoryPresets.cpp is compiled unchanged against a
  small JUCE stand-in (`Web/shim`), and the processor's parameter / pattern / sound / export functions are
  copied from PluginProcessor.cpp at build time (`Web/extract.py`), so both versions stay the same.
- The page: PLAY, Latch, Panic, Key, Scale, BPM, presets by category, ROLL ALL with a dice Style, Modal
  Bells & Plucks, Song length and arrangements, Enhancer, master volume; six track panels (on, mute, solo,
  volume, die, sound or SoundFont instrument, pattern presets, Generate / Vary / Invert / Clear, patterns 1-6
  with Var, Plays in 1-6, a clickable grid with a play head, every other knob and the FX rack under "More");
  harmony and master settings; on-screen piano, computer keys and Web MIDI input; Undo / Redo; last song
  remembered; Save / Open; Share link; MIDI and WAV export in a Worker.
- The GeneralUser GS SoundFont is downloaded from its pinned release (and cached).
- Engine speed-ups that also help the plug-in: modal modes that have died away are skipped, the track FX and
  master add noise far below hearing so filters never decay into slow denormal numbers (WebAssembly
  can't flush them), and the unison crossfade uses sin² without pow().
