# Chordpeggio

**A fantasy orchestral melody, arpeggio, chord and bass sequencer for Windows (VST3 + Standalone).**
It is made for symphonic, medieval and RPG video-game music: overworlds, taverns, elven
forests, royal courts, dungeons, battles and final bosses.

Hold a note or chord and Chordpeggio plays it back as a harp glissando, a lute pattern, a
string ostinato or a brass fanfare. It can play a modal chord progression too, or both
together: with **Follow** on, the chords play through the arp. It has a built-in
orchestral hybrid synth (plucked strings, choirs, brass, woodwinds, bells), can host your
own VST3 orchestral libraries, and records everything you hear.

The full build spec is in [`PROMPT.md`](PROMPT.md).

![Chordpeggio v5 - Melody | Arp, Chord | Bass, with the new Mixer tab](docs/screenshot-v5-mixer.png)

## What's new in v5: Mixer, a VST per section, Undo and no more stuck notes

- **Stuck notes fixed.** Note-offs now always go out on the channel the note started on,
  and same-time events keep their order (on, off, on stays on, off, on). Releasing the
  key ends every note it started, in every section, with Latch off. A fuzz test with
  thousands of random blocks checks that no note is ever left hanging.
- **Mute (M) and Solo (S)** on every section. The grid says *MUTED* or
  *SILENCED BY SOLO*. A muted Chord section still steers the Arp when Follow is on.
- **Quieter loud instruments.** Every built-in sound was measured and given a gain trim,
  so all of them now sit within about 7 dB of each other. Long releases and delay
  feedback are capped so pads and FX don't pile up.
- **MIXER tab** (next to RECORD):
  - A strip per section: volume fader, pan, M/S, a level meter and the current sound or
    VST.
  - **Master section**: Rumble (high-pass), Low, Mud (300 Hz cut), Presence, Air, Hiss
    (low-pass), Width, a Compressor (Threshold, Ratio, Attack, Release, Makeup, with a
    gain-reduction meter), Output, and a look-ahead **Limiter** with Ceiling.
  - Presets: *Glue & Balance*, *Clean & Clear*, *Cinematic Wide*, *Loud & Punchy*,
    *Soft Ambience*, *Bypass*. **Reset Mix** restores the faders and pans.
- **Bars − / +** in the top bar add or remove a bar in every section ("+" continues the
  loop into the new bar). The maximum length is now **16 bars** (it was 8).
- **Record timer**: `current / total` (e.g. `0:07.5 / 0:16.0`) in the Record header.
- **Record playback per section**: every recorded note remembers its section, so playback
  sends Melody notes to the Melody instrument, Bass notes to the Bass instrument, and so
  on. It used to play everything through one instrument.
- **A VST per section**: each section's sound menu has *VST for this section only*.
  **Edit VST** opens that plug-in's editor. Sessions save and restore each section's VST
  and its settings.
- **Song MIDI** exports one multi-track `.mid` (a named track per section, each on its
  own channel). **Stems** exports a `.mid` and a `.wav` for every section.
- **ROLL ALL keeps your VSTs**: the dice only change built-in sounds.
- **Knobs show what they do in the grid**: lower Density and dropped notes turn into
  dashed ghosts with an ×. Higher Density shows dashed "+" fill notes. Rests show as
  ghosts, Length shows the played length inside the drawn note, accents get a bright cap
  and ">", velocity sets the brightness, and Octave/Range shows as a badge. The preview
  uses the same code as playback, so what you see is what plays.
- **Undo / Redo** buttons (Ctrl+Z, Ctrl+Y, Ctrl+Shift+Z), up to 100 steps. A whole knob
  drag is one step.
- **More presets everywhere**:
  - 296 arps, 248 progressions, 127 melodies, 107 bass lines and 186 sounds.
  - New sounds include Heroic Lead, Tuba Section, Kantele, Elven Lute, Victory Brass,
    Frame Drum Deep, FX Lightning Crack and FX Secret Passage.
  - 28 new factory scenes, grouped by category.
- **New audio examples** (below). The old ones were removed.

## What's new in v4: Melody & Bass, the Dungeon Pack and Dice

- **Two rows of two sequencers**: a new **Melody** section in front of the Arp and a new
  **Bass** section after the Chord. The Record section sits below them.
  - **Melody**: rows are scale degrees from the key, so every melody fits every key.
    - Mode: *Scale*, *Chord Snap* (beats snap to the chord), *Chord Tones* or
      *Pentatonic*.
    - **88 melodies**: heroic themes, royal fanfares, battle calls, dungeon motifs,
      undead & haunted, monster lairs, treasure & victory, spells, laments, cutscenes
      and more.
  - **Bass**: rows are steps from the current chord's root, so the bass follows the
    chords.
    - *Follow Chord*, *Held Note* or *Pedal Tonic*.
    - Doubling: + Octave Up, + Fifth or + Octave Down.
    - **74 bass lines and drum patterns**: pedals, marches, battle ostinatos, gallops,
      folk walks, courtly dances, dungeon creeps, undead shuffles, **battle drums** and
      **percussion**.
- **Dice**:
  - A small die on every sequencer rolls a random preset, a fitting sound and random
    settings for that section.
  - The large **ROLL ALL** die rolls a key, a tempo and all four sequencers at once.
- **New knobs on every sequencer**:
  - **Length**: As Drawn, 1/32 … Bar, or *Random*, which gives each note its own length.
  - **Rests** turns a share of notes into rests, at random.
  - **Accents** accents a share of notes, at random.
  - **Range** shifts each loop pass up or down an octave (±3).
  - **Density** now runs 0–200 %. Above 100 % it **adds** notes.
  - **Seed** fixes the random choices.
  - **MIDI Ch** sets the section's own MIDI channel.
- **Every section has its own sound**: pick it from the section's sound menu. The synth
  editor has a section selector. The instrument bar's menu still sets every section.
- **The magical dungeon pack**: monsters, treasure, the undead and dungeon ambience.
  - **+76 arps** (now 241) and **+54 progressions** (now 200).
  - **+96 synth sounds** (now 165), including:
    - 18 *Dungeon Ambience* pads (Dungeon Depths, Crypt Wind, Catacomb Drone, Haunted
      Halls, Undead Choir, Lich Throne, Underground Lake, Vampire Castle Organ…)
    - 14 *Monster & Undead FX* (Dragon Roar, Skeleton Rattle, Ghost Wail, Banshee
      Shriek, Bat Swarm, Troll Stomp, Soul Drain…)
    - 13 *Treasure & Dungeon FX* (Gold Coins, Chest Open, Gem Sparkle, Trap Trigger,
      Stone Door, Lever Clank, Mimic Bite…)
    - 12 *Spells & Combat FX*
    - 10 *Royal & Battle* sounds
    - 15 *Percussion & Battle Drums* (Taiko, War Toms, Battle Snare, Timpani Roll,
      Tam-Tam, Anvil, Castanets…)
    - 8 *Melody Leads* and 6 *Orchestral Bass* sounds
  - **162 factory presets** (126 new), in menu groups: Full Band, Royal Court, Battle,
    Battle Drums & Percussion, Dungeon, Undead & Haunted, Monster Lairs, Treasure,
    Cutscenes & Ambience, and Dungeon & Spell Sound Effects.
- **Chord Notes view**: shows each note of every chord on a piano roll. Click to add a
  chord, drag to move it.
- **Zoom**: put the mouse over a sequencer and use **Ctrl + mouse wheel** or the
  **+ / -** keys.
  - The wheel and arrow keys scroll, and `0` resets.
  - When zoomed in, the view follows the playhead.
- **File names**: saved presets and exported MIDI and audio are named
  **`Style - Key Scale - BPM BPM`**, for example `Dungeon - A Natural Minor - 92 BPM.mid`.
  - Set *Style* in the top bar. Factory presets fill it in.
  - Templates default to the current VST or synth preset name.
- **Fixes**:
  - Changing presets no longer stops **PLAY**.
  - The arp no longer stalls when you switch to a slower rate.
  - **VST scanning runs in a separate helper process**: a plug-in that crashes during the
    scan no longer takes Chordpeggio or your DAW down, and Chordpeggio skips itself.
  - **Obsidian Rune** is the default theme.

## What's new in v3: Cutscenes, Ambience and Magic Sound Effects

- **Ambient & Cutscene sounds**: 12 slow, wide synth presets for story scenes, title
  screens and exploration. They include Cutscene Strings Swell, Misty Vale, Starlit Sky,
  Ancient Ruins Pad, Memory Flashback, Dream Sequence, Sunrise Over the Kingdom, Celestial
  Choir Pad, Underworld Drone, Sorrowful Wind, Fog Bells and Ocean of Stars.
- **Magic sound effects**: 15 synth presets for spells and game events. They include
  Spell Cast, Fairy Sparkle, Healing Light, Portal Swirl, Teleport Zap, Ice Shards,
  Fireball Whoosh, Thunder Strike, Magic Riser, Level Up Chime, Treasure Shimmer, Curse,
  Summoning Rumble, Wind Gust and Item Pickup.
  - They use a new **pitch envelope** (Pitch Env ±48 semitones, Pitch Time), which makes
    the swoops, zaps and risers.
- **26 new arp presets**:
  - *Ambient & Cutscene* (12): Slow Bloom, Distant Bells, Cutscene Swell, Memory Echo,
    Starfield, Dawn Breaks and more.
  - *Magic FX* (14): Spell Glissando Up, Sparkle Burst, Healing Cascade, Portal Spiral,
    Teleport Blips, Level Up, Treasure Chest, Item Get, Frost Shards, Fire Burst, Thunder
    Roll, Curse Wobble, Summon Circle and Wand Wave.
- **20 new chord progressions**:
  - *Cutscene & Ambient* (14): Prologue, Once Upon a Time, Flashback, Starlit Camp,
    Ancient Prophecy, The Gods Awaken, Misty Ruins, Hero's Farewell, World Map Reveal,
    Dark Omen, Eclipse, Ascension, Lost in Time and Credits Roll.
  - *Magic & Mystery* (6): Spell Chord, Portal Opens, Curse Chord, Enchantment, Arcane
    Ritual and Fairy Ring Chords.
- **18 new factory presets**, in their own sections of the preset menu:
  - *Cutscene*: Prologue, Flashback, Starlit Camp, The Gods Awaken.
  - *Ambient*: Misty Ruins, Underworld, Ocean of Stars.
  - *Magic FX*: Spell Cast, Fairy Sparkle, Healing Light, Portal, Level Up, Treasure,
    Ice Shards, Fireball, Thunder, Curse, Summoning.
- The synth preset menu is now grouped by family: Strings, Plucked, Mallets & Bells,
  Brass, Woodwinds, Voices & Choir, Keys, Organ & Folk, Pads & Atmospheres, Ambient &
  Cutscene, and Magic Sound Effects.

Totals: **165 arp presets**, **146 chord progressions**, **69 synth presets**, **36
factory presets**.

![Magic sound effects menu](docs/screenshot-magic-fx-menu.png)

## What's new in v2: Fantasy Orchestral Edition

- **139 fantasy arp presets** in 14 categories: Harp & Lyre, Lute & Bard,
  Strings Ostinato, Battle & Boss, Celesta & Music Box, Medieval Dances,
  Brass & Fanfare, Choir & Chant, Elven & Mystic, Dark & Dungeon,
  Overworld & Adventure, Town & Village, Sea, Sky & Ice, and Distant Lands.
- **126 fantasy chord progressions** in 14 categories: Heroic, Kingdom & Royal,
  Adventure, Battle, Boss, Mystic & Elven, Dark & Dungeon, Sorrow & Lament,
  Medieval & Modal, Distant Lands, Wonder & Magic, Peaceful & Village,
  Sea, Sky & Ice, and Drones.
  - Each progression has a **suggested mode**: Lydian, Dorian, Phrygian,
    Phrygian Dominant, Harmonic or Hungarian Minor, and so on. Loading the
    progression sets it.
  - Each progression also has a **default orchestral rhythm**. There are 16:
    Heroic March, Battle Drums, Fanfare, Gallop, Waltz, Choir Breath,
    Processional, Royal Dotted and more.
- **Invert** buttons (Arp and Chord):
  - On the Arp, bar 1 is the motif and the other bars get random inversions of it.
  - On the Chords, the first chord stays as it is and each following chord gets a
    random inversion with smooth voice leading. The grid then shows names like
    `Dm/F` and `Bb/D`.
- **Vary** buttons make a variation of the current sequence:
  - On the Arp: neighbour tones, octave leaps, splits, ties and passing notes.
  - On the Chords: third-relation substitutes, passing chords and pickups.
- **Bar select**: click a bar in the strip above any grid. From then on, only that bar
  changes: edits, presets, Generate, Invert, Vary and Clear. Click **ALL BARS**, or the
  bar again, to edit the whole pattern.
- **Orchestral synth**:
  - A Karplus-Strong **Pluck** oscillator for harp, lute, dulcimer, harpsichord and
    pizzicato.
  - A **vowel formant** filter for choirs and monks.
  - **Vibrato delay**, and a **room size** control (chamber to cathedral).
  - **42 instrument presets**.
- **Orchestral chord types and voicing**: Epic 5ths, Quartal and Octaves chords, plus
  an **Orchestral** voicing that doubles the bass an octave below.
- **18 fantasy factory presets**, **8 fantasy themes** (including a light
  **Parchment** theme), and note and chord names spelled for the key (Bb in D minor).
- **Removed**: swing, and all pop, jazz and blues presets, progressions, scales
  and sounds.

## Features

| Area | What you get |
|------|--------------|
| **Melody sequencer** | 127 melodies, scale-degree rows (fits any key), Scale / Chord Snap / Chord Tones / Pentatonic, **Generate**, **Invert**, **Vary**, own sound and MIDI channel |
| **Bass sequencer** | 107 bass lines and battle-drum/percussion patterns, rows follow the chord root, Follow Chord / Held Note / Pedal Tonic, octave/fifth doubling |
| **Dice** | A small die per sequencer and a big **ROLL ALL** die |
| **Arp sequencer** | Up to 16 bars, 296 fantasy presets (incl. Ambient & Cutscene and Magic FX) in categories, **Generate**, **Invert**, **Vary**, Chord Tones / Scale Steps modes |
| **Chord sequencer** | Rows are scale degrees over two octaves, or a **Notes** view showing every chord note. 248 progressions (incl. Cutscene & Ambient and Magic & Mystery) × 16 orchestral rhythms. Chord types: triad, 7th, 9th, sus2, sus4, add9, power, epic 5ths, quartal, octaves. Inversions per chord. Close, open, wide or orchestral voicing. **Generate**, **Invert**, **Vary** |
| **Mixer** | Volume, pan, mute, solo and meter per section, and a master section: rumble/hiss filters, low/mud/presence/air EQ, width, compressor, limiter, presets |
| **Bar select** | A strip above each grid: work on all bars, or on just one |
| **Record section** | Records the plugin's final output. Waits for the first note, then records 1–16 bars. Each note keeps its section, so playback uses each section's instrument. A `current / total` timer. Auto-quantize, lock to scale, overdub, loop playback, editable piano roll |
| **Per-section controls** | Enable, **Mute / Solo**, bars, rate (1/4 … 1/32, with triplets for jigs and gallops), **Length** (fixed or random), octave, **Range**, velocity, gate, **Density 0–200 %**, **Rests**, **Accents**, **Seed**, **MIDI channel**, own **sound** |
| **Global** | Key, 17 scales/modes, lock to scale, time signature, BPM with Host/Internal sync, Follow, Latch, Retrigger (Restart / Continue / Host), Play, MIDI out channel |
| **Editing** | Draw mode or Paint mode, right-click to erase, mouse wheel for velocity, **Shift + wheel** for a chord's inversion. Every note shows its name |
| **MIDI** | MIDI in and out, **drag-and-drop to the DAW**, drop `.mid` files onto a grid, MIDI import/export per section, **Panic** |
| **Sound** | Built-in **Orchestral Hybrid Synth**: VA, wavetable, FM, Karplus-Strong pluck, formant filter, pitch envelope, 2 envelopes, LFO with vibrato delay, chorus, delay and hall reverb. 186 level-matched presets, including ambient and dungeon pads, magic, monster, undead, treasure and spell sound effects, battle drums and percussion. Each section plays its own instance. Plus **VST3 hosting** (one shared VST, or a different VST in each section), **instrument templates**, and **Sound off** for MIDI-only use |
| **Files** | Presets (`.cpgpreset`) and 190 factory presets, file names in the form `Style - Key Scale - BPM BPM`, full DAW state recall, **MP3 export** (WAV fallback), **Song MIDI** (multi-track) and **Stems** (MIDI + WAV per section), **Undo / Redo** |
| **UI** | Two rows of two sequencers, Ctrl+wheel / +/- **zoom**, resizable, **Maximize**, 8 themes (Obsidian Rune is the default, Arcane Night, Dragon Dusk, Elven Forest, Sunken Sea, Fairy Court, Parchment, Forge Ember), tooltips everywhere |

![Parchment theme - bar 3 selected after Invert + Vary](docs/screenshot-parchment.png)

## How Arp and Chord work together

| Arp | Chord | Follow | Result |
|-----|-------|--------|--------|
| on  | off   | –      | Arpeggiates the notes you hold |
| off | on    | –      | Plays the chord progression, rooted on the lowest held key |
| on  | on    | **on** (default) | Each chord becomes the arp's note pool: **the chord plays through the arp pattern** |
| on  | on    | off    | Chords and arp play separately |
| off | off   | –      | Held notes pass straight through (scale lock still applies) |

**Melody** and **Bass** play along with all of the above. Their rows are relative: Melody
to the key's tonic and the current chord (Chord Snap), Bass to the current chord's root.
With the Chord section off, they follow the chord you hold.

**Retrigger** sets what happens when you play again after letting go:

- *Restart* starts the patterns from step 1.
- *Continue* picks up where they stopped.
- *Host* follows the DAW timeline.

## Invert, Vary and Bar select: quick workflow

1. Load a progression, for example *Battle → Clash of Armies*. The scale switches to its
   mode and the default rhythm is loaded.
2. Press **Invert** on the Chord section. The first chord stays as it is, and every other
   chord gets a smooth inversion. Press it again for a new set.
3. Click **Bar 3** in the strip above the chord grid, then press **Vary**. Only bar 3
   changes. Press **Vary** again until you like it.
4. On the Arp, load *Strings Ostinato → Epic Ostinato 3-3-2* and set Bars to 4. Press
   **Invert**: bar 1 stays as the motif and bars 2–4 become inversions of it.
5. Click **ALL BARS** to edit the whole pattern again.

## Audio examples

All of these are new for v5. Each one was rendered by `chordpeggio_render` with the
built-in Orchestral Hybrid Synth, every section through its own sound, through the
default mix (section faders, master EQ, compressor and limiter). Each has a multi-track
`.mid` file next to it in [`docs/audio`](docs/audio), one track per section, like the new
**Song MIDI** export.

| File | What it shows |
|------|---------------|
| `01_band_paladins_vow.mp3` | Melody *Paladin's Vow* (Heroic Lead), *Harp Moonlight* arp, *Oath of the Paladin*, *Royal Steps* bass (Tuba Section) |
| `02_band_wings_of_valor.mp3` | *Wings of Valor* on Horn Section Warm, *Pulsing Eighths* spiccato, *Grand Stairs* bass |
| `03_band_inn_by_the_river.mp3` | Tavern: *Inn by the River* fiddle, *Troubadour Picking* on Elven Lute, *Folk Two-Step* pizzicato bass |
| `04_band_silverwood_elves.mp3` | *Silverwood* on Elven Flute, *Moonwell* on Kantele, *Fifth Below Pedal* harp bass |
| `05_royal_coronation_trumpets.mp3` | *Coronation Trumpets* on Victory Brass, *Herald's Call*, *Crown Jewels*, Tuba Section |
| `06_royal_throne_room_waltz.mp3` | 3/4 *Royal Procession* violins, *Throne Room Waltz* harpsichords, *Minuet Bass* |
| `07_battle_rally_the_troops.mp3` | *Rally the Troops*, *Cavalry Charge* spiccato, *Charge of the Knights*, *Thundering Hooves* |
| `08_battle_final_boss.mp3` | *War Cry* on Heroic Lead, *Final Boss Run* tremolo strings, *The Dark Lord Rises*, *Boss Phase Two* |
| `09_drums_legion_march.mp3` | Battle drums: *Legion March* on Frame Drum Deep with *Doom Drums* on Taiko |
| `10_drums_orc_war_band.mp3` | *Orc War Drums* on War Toms with *Ritual War Drums* on Big Bass Drum |
| `11_dungeon_labyrinth.mp3` | *Labyrinth Turn* on Bassoon Reedy, *Torch-Lit Stair* pizzicato, *Crawling Dread* bass |
| `12_undead_lichs_phylactery.mp3` | *Necromancer's Litany* on Monks Low Chant, *Crypt Lantern* bone chimes, *Deep Below* drone |
| `13_undead_graveyard_waltz.mp3` | 3/4 *Graveyard Waltz* on glass harmonica, *Rattling Bones* marimba, *Zombie Shuffle* |
| `14_monster_spider_queen.mp3` | *Spider Queen* solo violin, *Creeping Shadow* pizzicato, *Lurking Horror* bass |
| `15_monster_troll_bridge.mp3` | *Ogre Stomp* bassoon, *Beast Awakens* war toms, *Giant's Footfall* on Tuba Section |
| `16_treasure_level_up.mp3` | *Level Up* on Victory Brass, *Chest Opens* on Crystal Chimes, *Gleaming Hoard* |
| `17_cutscene_the_prophecy.mp3` | Cutscene: *The Prophecy* boy soprano, *Slow Revelation* harp, *Slow Tide* choir bass |
| `18_cutscene_farewell_at_the_docks.mp3` | *Reunion* on Solo Cello Expressive, *Memories* music box, *Heartbeat Bass* |
| `19_ambient_echoing_abyss.mp3` | Dungeon ambience: *Dripping Cave* water drops, Aurora Veil, *Distant Thunder* sub drone |
| `20_fx_healing_glow.mp3` … `23_fx_skeleton_clatter.mp3` | New sound effects: Healing Glow, Secret Passage, Lightning Crack, Skeleton Clatter |
| `24_record_playback_each_section_its_own_instrument.mp3` | Example 1 recorded, then played back from the **Record section alone**: each note still plays on its own section's instrument |
| `25_mixer_before_master_bypassed.mp3` | Example 7 with the master section bypassed |
| `26_mixer_after_master_tamed.mp3` | The same with the master on (rumble cut, mud cut, hiss filter, compressor, limiter) |

## Install (Windows)

1. Download **[`release/Chordpeggio-Windows-x64.zip`](release/Chordpeggio-Windows-x64.zip)** and unzip it.
2. Copy the `Chordpeggio.vst3` folder to `C:\Program Files\Common Files\VST3\`. Copy the
   whole folder: it contains `ChordpeggioScanner.exe`, which the plugin uses to scan VSTs
   safely. Keep `ChordpeggioScanner.exe` next to `Chordpeggio.exe` as well.
3. Rescan plug-ins in your DAW and load **Chordpeggio** as an instrument.
   To send its MIDI to another track, route the plugin's MIDI output in your DAW
   (and switch **Sound** off if you only want MIDI).
4. Or run `Chordpeggio.exe` on its own; pick your audio and MIDI devices under *Options*.

The binaries are not code-signed, so Windows SmartScreen may warn the first time
(*More info → Run anyway*).

User files are kept in `Documents\Chordpeggio\` (`Presets`, `Templates`, `MIDI`, `Exports`).

### Different MIDI channels per section (e.g. FL Studio)

Each sequencer has a **MIDI Ch** knob (*Main* = the **Out Ch** setting).

1. Give Melody, Arp, Chord and Bass different channels.
2. Turn **Follow** off if you want the Chord section to play its own chords. With
   Follow on, the chords play *through* the arp, so all of those notes leave on the Arp's
   channel.

In **FL Studio** (not tested here; these are FL's standard MIDI-out steps):

1. Open the Chordpeggio wrapper's settings (the gear icon) and set a **MIDI output port**,
   for example 1.
2. On each instrument that should play a section, set its **MIDI input port** to the same
   number.
3. Set each instrument to receive only its channel, for example in its own MIDI-channel
   setting. Or load one multi-timbral instrument (Kontakt, for example) and put a
   different patch on each channel.

Switch **Sound** off if you only want MIDI out.

### Using your own VST instruments

Click **Scan VSTs** → *Options…* → *Scan for new or updated VST3 plug-ins*, then pick an
instrument from the **Instrument** list (your orchestral libraries work well here).
**Edit VST** opens its editor. **Save Tpl** saves
that instrument's current state as a template, which you can recall from the **Templates**
list. If no VST is loaded, the built-in Hybrid Synth plays.

## Build from source

Needs CMake 3.22+ and a C++17 compiler. JUCE 8 is fetched automatically.

**On Windows** (Visual Studio 2022 or newer):

```bash
cmake -B build -A x64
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
Source/Engine/    JUCE-free core: theory, patterns, fantasy preset libraries + Invert/Vary/bar tools, engine, orchestral synth, offline render
Source/Plugin/    JUCE plugin: processor, editor, grids, section panels, themes, VST host, audio export
Tools/            render_demos.cpp (CLI demos + checks), plugin_selftest.cpp (headless plugin test), vst_scanner.cpp (out-of-process VST scanner)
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
- VST scanning runs each plug-in in the separate `ChordpeggioScanner.exe` helper.
  - If a plug-in crashes or hangs (60 s) while it is scanned, it is listed as failed and
    Chordpeggio keeps running.
  - Chordpeggio's own files are skipped.
  - If the helper is missing, the scan runs inside the plugin, as in v3.
