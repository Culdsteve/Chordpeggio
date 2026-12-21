# Chordpeggio

**A fantasy orchestral melody, counter-melody, arpeggio, chord, bass and drum sequencer for Windows (VST3 + Standalone).**
It is made for symphonic, medieval and RPG video-game music: overworlds, taverns, elven
forests, royal courts, dungeons, battles and final bosses.

Hold a note or chord and Chordpeggio plays it back as a harp glissando, a lute pattern, a
string ostinato or a brass fanfare. It can play a modal chord progression too, or both
together: with **Thru** set, the chords play through the arp (or any other section). It has a built-in
orchestral hybrid synth (plucked strings, choirs, brass, woodwinds, bells), can host your
own VST3 orchestral libraries, and records everything you hear.

The full build spec is in [`PROMPT.md`](PROMPT.md).

## What's new in v10: SoundFonts, an FX section, and softer harps and bells

**Download:** [Chordpeggio-Windows-x64.zip](https://github.com/Culdsteve/Chordpeggio/releases/download/windows-build/Chordpeggio-Windows-x64.zip)
(the Visual Studio build from GitHub Actions; the SoundFont is inside).

- **Harps, lutes, dulcimers, harpsichords, celestas, glockenspiels, chimes and music boxes
  are quieter and less shrill.** Their attack is darker, the shrill FM partials are
  gentler, and every built-in sound is level-matched again by its loudest moment (not
  just its average), with plucks and bells sitting a further 3.5 dB back.
- **SoundFont player.** Every section can play from a General MIDI SoundFont instead of
  the built-in synth. The factory bank is **GeneralUser GS** by S. Christian Collins (free
  for any music, commercial included), bundled in the download: real harps, strings,
  brass, woodwinds, choirs, organs, percussion and 13 drum kits.
  - *Auto* picks the GM instrument that matches the section's sound (Concert Harp →
    Orchestral Harp, Lute → Nylon Guitar, Medieval War Drum → Timpani ...). Synth pads,
    fantasy instruments and magic FX stay on the built-in synth.
  - Or pick any of the 128 GM instruments, or load your own `.sf2` (**Load .sf2...**).
  - Factory presets, the dice and old sessions use the SoundFont for real instruments.
- **FX section** (the new **FX** tab): every instrument track (Melody, Arp, Chord, Bass,
  Counter, Drums, Record) has its own **EQ** (low/high cut, low/mid/high), **Unison**
  (1-4 voices, detune, mix), **Chorus**, tempo-synced ping-pong **Delay** and **Reverb**.
  There are 18 FX presets (Concert Hall, Cathedral, Tavern Room, Soft Harp & Bells, Elven
  Shimmer, Wide Unison, Dungeon Echo, Dreamy Delay, Ghostly ...), *Copy FX to all tracks*
  and *Reset FX*. The FX work on the built-in synth, the SoundFont and a section's own VST,
  and in every export.
- **No more taiko.** The synth's taiko is now a **Medieval War Drum**, with a **Medieval
  Field Snare** and **Concert Timpani**; the *Taiko Ensemble* kit is the **Medieval War
  Drums** kit. Old sessions load the new sounds.
- **25 new "SoundFont + FX" factory presets.**
- **All-new audio examples** (below); the old ones were deleted.

![Chordpeggio v10 - the FX tab: sound source, SoundFont instrument, EQ, Unison, Chorus, Delay, Reverb](docs/screenshot-v10-fx.png)

## What's new in v9: pattern squares, pattern order, and a huge fantasy library

**Download:** [Chordpeggio-Windows-x64.zip](https://github.com/Culdsteve/Chordpeggio/releases/download/windows-build/Chordpeggio-Windows-x64.zip), the Visual Studio build made by
GitHub Actions (this is the fix for the "virus detected" warning, see below).

- **Pattern squares 1 2 3 4** on every section (they replace the Pat button).
  - Click a number to see and edit that pattern. Drawing, Invert, Vary and Clear work on the
    pattern shown.
  - **Pattern 1 is always the generated one.** Gen, presets and Import write pattern 1 and
    jump back to it.
  - Patterns 2-4 are made from pattern 1 until you edit them; then they keep your notes (a
    dot in the square). Click a dim square to add it. Right-click for *make it from 1 again*,
    *copy 1 into it*, *clear* and *remove*.
  - The playing pattern gets a bright outline, so you can see the order play.
- **Var per pattern.** The Var switch belongs to the pattern shown, so pattern 1 can vary
  while pattern 2 always plays as written (a bar under a number = Var on).
- **Pattern order** on every section: type `1 2 1 3` (or `1 1 2 1`, up to 16 steps) in the
  **Order** box and the patterns play in that order, then repeat. Exports follow it too.
- **A big new content pack**: 97 factory presets, 69 sounds, 60 arps, 48 progressions, 25
  melodies, 17 bass lines, 11 counter melodies and 18 drum grooves.
  - **Rest, Respite & Fountains**: a soft pad with a simple arpeggio floating above it, for
    inns, save points, magical fountains and peaceful weapon shops.
  - **Monster Intros**: lizardmen, golem, werewolf, cyclops, troll, harpy, ogre, basilisk.
  - **Spooky Undead**: ghoul, ghast, wight, skeleton warriors, phantom ballroom, banshee.
  - **Royal Fanfares** (brass heavy), **Tavern**, **Before the Battle** (tough low strings),
    **Elven Forest** (flutes over pads or strings), **Baroque**, **Item, Potion & Weapon
    Shops**.
  - New sound categories **Synth Pads** (16) and **Fantasy Instruments** (Moon Harp,
    Dragonbone Flute, Wyrm Cello, Fairy Dulcimer, Titan Hammer Harp, Sylvan Panpipes ...).
  - New effects: **bubbling creek**, **magical aura**, **mysterious light**, **sirens
    singing**, fountain sparkle, wishing well, cavern wind, steam vents, and monster sounds
    (lizardman hiss, golem footsteps, werewolf howl, cyclops roar, ghoul moan, wight whisper).
- All-new audio examples (below).

## What's new in v8: phrases that breathe, and sounds that stay put

- **Generated phrases don't always fill the loop.**
  - Gen sometimes starts a melody, counter, bass or arp a beat or two late, or lets it come in
    at bar 2.
  - It sometimes ends a beat or two early, or leaves the last bar empty.
  - Chords can cut the last chord short, and drums can leave a break before the loop. Chords
    and drums always keep their downbeat.
- **Changing a section's sound changes only that section.**
  - Fixed: picking a built-in sound in one section used to remove the shared VST from every
    section.
  - A section's sound menu now offers its own VST, a built-in sound, or **Use the shared
    VST**. The **Edit** button opens that section's own synth.
  - The top bar's **Shared** VST and sound menu still set every section, but they leave
    sections that have their own VST alone.
- The Windows build now has proper version info (8.0.0), and the VST scanner no longer
  includes unused network code, which antivirus heuristics could flag.

## What's new in v7: Counter melodies, Thru and Follow between any sections, Octave

- **Counter replaces Pads.** A second melody that answers the Melody (tab **COUNTER +
  DRUMS**). Its **Mode** menu picks Scale, Chord Snap, Chord Tones or **Against Melody**
  (the default): it plays under the melody and steps away from any note that would clash
  with it. There are 34 counter presets, from Heroic Counterlines to Sorrow & Lament.
- **Chords can be pads or single notes.** The Chord section's **Style** menu offers Chords,
  **Pad** (each chord held to the next), **Root**, **Third**, **Fifth**, **Top Note** and
  **Power** (root + fifth + octave).
- **Var plays three variations.** The original plays once, then variation 1, 2, 3, 1, 2,
  3... With several patterns, every pattern gets its own three variations after its first
  pass.
- **You can see the playing pattern and variation**: the grid draws the notes that are
  actually playing, with a "Pattern 2/3  Variation 1" badge. Hover the grid to edit
  pattern 1.
- **Bass behaviour**: makes any section (an arp, a counter) act like a bass. It plays
  low, one note at a time, with accented downbeats.
- **Thru from any section**: a dropdown in front of **Thru** picks what plays through the
  Thru target: Chord, Melody, Arp, Bass, Counter or All. For example, the melody can play
  through the arp (with its chord added, so the arp has more than one note to work with), or
  the chords can harmonize the melody.
- **Follow any section**: a dropdown in front of **Follow** picks who follows the leader:
  All, or one section, e.g. *Melody follows the Chords*. It moves every pattern and
  variation of that section.
- **Octave** (after Key, -3 to +3) moves everything that plays and every export by
  octaves. Drums stay put.
- **Volume knob**: the first knob of every section is now its volume. Bars stay on the
  bar - / + buttons.
- **Saving and exporting stop playback** (and silence every note) before the dialog opens.
- **The app opens where you left it**: the standalone remembers every setting, pattern,
  sound and VST when it closes, and brings them back the next time.
- **The battle drum and percussion presets moved to the Drums section** (50 grooves, from
  *Field Drum Muster* to *Gong Hits*). They no longer take up the Arp and Bass sections.
- **18 new Ensemble scenes** that use Counter, Chord Styles, Thru, Follow, Octave, Var and
  patterns (221 factory presets).
- Fixed: a rare stuck note when a drum flam landed right on a note-off.
- **New audio examples** (below). The v6 ones were replaced.

![The top bar: Thru and Follow source / target, Octave after Key](docs/screenshot-v7-top-bar.png)

## What's new in v6: Pads, Drums, Patterns, Var, Behavior, Thru and Follow

- **Pads and Drums sections** take Record's old place (the **PADS + DRUMS** tab).
  - **Pads**: the rows are tones of the current chord (root, third, fifth, then the same
    an octave up), so a pad follows the progression. 31 pad presets: Sustained, Swells,
    Pulsing, Rhythmic, Royal & Battle, Ambient & Dungeon.
  - **Drums**: 12 kit rows (Kick, Stick, Snare, Clap, three Toms, Closed / Open Hat,
    Tambourine, Crash, Ride) sent as General MIDI drum notes on **channel 10**. 39 grooves
    in Battle & War, Marching & Royal, Tavern & Folk, Adventure, Dungeon & Undead,
    Cinematic and Percussion. There are 5 built-in kits: Orchestral Battle Kit, Medieval
    War Drums (was Taiko Ensemble), Medieval Folk Kit, Marching Army Kit and Dungeon Percussion. A drum VST works
    too.
- **RECORD is a tab** like MIXER, with more room for the piano roll.
- **Thru** (this was *Follow*): the chords play **through** another section instead of
  on their own. The choices are Arp, Melody, Bass, Pads or All. Thru is off by default.
  Older presets and sessions that had Follow on open with Thru Arp, so they sound the
  same.
- **Follow** (new; **off by default**): every section follows the section picked in the
  dropdown.
  - **Rhythm**: the others play only on the leader's notes.
  - **Harmony**: the others move with the leader's notes, within the scale.
  - **Both**: rhythm and harmony together.
- **Var** on every section: the loop plays **original, variation, original, variation…**
  The variation changes the end of the loop: the last bar of a line, the last chord, or a
  drum fill. It is the same variation every time, so long sequences don't get repetitive.
- **Pat 1-4** on every section: after each loop the section moves on to its next
  pattern, then wraps back to the first.
  - Patterns 2-4 are new sequences built from pattern 1. They move to other notes of the
    scale and fit the pattern before.
  - Drums get new grooves instead.
  - Var and Pat combine, and the grid shows what is playing ("Pattern 2/3  Variation").
- **Behavior** menu on every section: **Strings**, **Brass**, **Woodwinds** or
  **Drums / Perc**.
  - It shapes the MIDI the way real players play:
    - Strings: legato and late swells.
    - Brass: accented phrase starts and tongued short notes.
    - Woodwinds: one breath at a time, with breathy long notes.
    - Drums / Perc: accented downbeats, short hits and flams.
  - It keeps notes in the instrument's range and sends **CC1 / CC11 expression** to your
    VST.
  - The built-in synth responds too: attack, vibrato, breath and a brass scoop.
- **Templates bring back every VST.** *Save Tpl* stores the shared VST and **every
  section's own VST with its full state**, so the preset it was using comes back. It also
  stores the built-in sounds and the drum kit, and *loading* restores all of them.
- **Saving and exporting no longer stop playback.**
  - Audio and stem exports render on a background thread while you keep playing.
  - Saving or exporting never touches PLAY or Latch.
- **VST scanner window fixed**: it no longer disappears behind the main window when you
  move the mouse.
- **13 new Orchestra scenes** with Pads, Drums, patterns, Var and behaviours (203 factory
  presets in all). The dice and ROLL ALL roll Pads and Drums too.
- **New audio examples** (below). The v5 ones were replaced.

![The Record tab](docs/screenshot-v6-record-tab.png)
![The Mixer, with a strip for every section](docs/screenshot-v6-mixer.png)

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
    - 15 *Percussion & Battle Drums* (war drums, War Toms, Battle Snare, Timpani Roll,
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
| **Global** | Key, 17 scales/modes, lock to scale, time signature, BPM with Host/Internal sync, Thru, Follow, Latch, Retrigger (Restart / Continue / Host), Play, MIDI out channel |
| **Editing** | Draw mode or Paint mode, right-click to erase, mouse wheel for velocity, **Shift + wheel** for a chord's inversion. Every note shows its name |
| **MIDI** | MIDI in and out, **drag-and-drop to the DAW**, drop `.mid` files onto a grid, MIDI import/export per section, **Panic** |
| **Sound** | Built-in **Orchestral Hybrid Synth**: VA, wavetable, FM, Karplus-Strong pluck, formant filter, pitch envelope, 2 envelopes, LFO with vibrato delay, chorus, delay and hall reverb. 186 level-matched presets, including ambient and dungeon pads, magic, monster, undead, treasure and spell sound effects, battle drums and percussion. Each section plays its own instance. Plus **VST3 hosting** (one shared VST, or a different VST in each section), **instrument templates**, and **Sound off** for MIDI-only use |
| **Files** | Presets (`.cpgpreset`) and 190 factory presets, file names in the form `Style - Key Scale - BPM BPM`, full DAW state recall, **MP3 export** (WAV fallback), **Song MIDI** (multi-track) and **Stems** (MIDI + WAV per section), **Undo / Redo** |
| **UI** | Two rows of two sequencers, Ctrl+wheel / +/- **zoom**, resizable, **Maximize**, 8 themes (Obsidian Rune is the default, Arcane Night, Dragon Dusk, Elven Forest, Sunken Sea, Fairy Court, Parchment, Forge Ember), tooltips everywhere |

![Parchment theme - bar 3 selected after Invert + Vary](docs/screenshot-parchment.png)

## How Arp and Chord work together

| Arp | Chord | Thru | Result |
|-----|-------|------|--------|
| on  | off   | –    | Arpeggiates the notes you hold |
| off | on    | –    | Plays the chord progression, rooted on the lowest held key |
| on  | on    | **Arp** | Each chord becomes the arp's note pool: **the chord plays through the arp pattern** |
| on  | on    | Off (default) | Chords and arp play separately |
| –   | on    | Melody / Bass / Counter / All | The chords stop playing on their own and play through those sections |
| off | off   | –    | Held notes pass straight through (scale lock still applies) |

Since v7 the dropdown in front of **Thru** picks the source, so Melody, Arp, Bass, Counter
(or All of them) can play through another section too. **Follow** (off by default) makes
the section picked in front of it (or all of them) follow one leader: in *Rhythm* mode they play only on the leader's notes, in *Harmony*
mode they move with its notes, and *Both* does both.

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

All 50 are new for v10 (the older ones were deleted). Each was rendered by `chordpeggio_render`
with the **SoundFont player** (GeneralUser GS) for the real instruments and the built-in
synth for synth pads, fantasy instruments and effects, and every track through its own
**FX** (EQ, Unison, Chorus, Delay, Reverb). The instruments are listed after each line ("SF" =
from the SoundFont). Each has a multi-track `.mid` file next to it in
[`docs/audio`](docs/audio), with one track per section (Drums on channel 10), like the
**Song MIDI** export. They are also in the download zip, in `Audio Examples`.

| File | What it shows |
|------|---------------|
| `01_sf_concert_harp_soft_harp_and_bells_fx_over_unison_pad.mp3` | **SoundFont harp** (GeneralUser GS) with the *Soft Harp & Bells* FX over a synth pad with **Unison** — *SF Orchestral Harp, Fountain Mist Pad* |
| `02_fx_unison_4_voices_wide_synth_pad.mp3` | **Unison**: 4 detuned voices spread wide on the Moonlit Saw Pad — *SF Orchestral Harp, Moonlit Saw Pad* |
| `03_fx_dreamy_delay_harp.mp3` | **Delay**: tempo-synced ping-pong echoes on a SoundFont harp (*Dreamy Delay*) — *SF Orchestral Harp, Glass Choir Pad* |
| `04_fx_elven_shimmer_chorus_lute.mp3` | **Chorus**: the *Elven Shimmer* FX on a SoundFont lute (nylon guitar) — *SF Nylon Guitar, Elysian Fields Pad* |
| `05_sf_elven_flute_strings_harp_elven_shimmer.mp3` | SoundFont flute, harp, strings and piccolo, each track with its own FX — *SF Flute, SF Orchestral Harp, SF Fast Strings, SF Piccolo* |
| `06_fx_cathedral_reverb_choir.mp3` | **Reverb**: the *Cathedral* FX on a SoundFont choir and celesta — *SF Celeste, SF Concert Choir* |
| `07_fx_dungeon_echo_harp.mp3` | *Dungeon Echo*: a dark EQ, long delay and big reverb on a SoundFont harp — *SF Orchestral Harp, Dungeon Depths* |
| `08_fx_ghostly_unison_choir.mp3` | *Ghostly*: unison, chorus and reverb on a SoundFont choir over a music box — *SF Music Box, SF Voice Oohs* |
| `09_sf_celesta_and_glockenspiel_soft_bells.mp3` | SoundFont celesta and glockenspiel, softened by the *Soft Harp & Bells* EQ — *SF Glockenspiel, SF Celeste, SF Slow Strings* |
| `10_builtin_synth_harp_and_celesta_tamed_v10.mp3` | The **built-in synth** harp and celesta after the v10 fix: quieter and less shrill — *Celesta, Concert Harp, Hall Strings Soft* |
| `11_builtin_medieval_war_drums_and_timpani_synth_kit.mp3` | The built-in synth's new **Medieval War Drums** kit (war drum, field snare, timpani) in place of the taiko — *SF Cello, SF Slow Strings, SF Double Bass, SF Fast Strings, Medieval War Drums* |
| `12_respite_healing_fountain_pad_and_arp.mp3` | **Rest & Respite**: *Fountain Ripples* on the new **Moon Harp** over a **Fountain Mist Pad** (*Healing Fountain*, Lydian) — *Moon Harp, Fountain Mist Pad* |
| `13_respite_inn_at_twilight.mp3` | *Quiet Hearth* elven lute over a **Warm Analog Pad**, for an inn at night — *SF Nylon Guitar, Warm Analog Pad* |
| `14_respite_peaceful_weapon_shop.mp3` | *Peaceful Weapon Shop* arp on a bright lute, **Soft Square Pad** and a harp bass — *SF Nylon Guitar, Soft Square Pad, SF Orchestral Harp* |
| `15_respite_save_crystal.mp3` | Save point: *Save Point Glow* on the **Crystal Lyre** over a **Glass Choir Pad** — *Crystal Lyre, Glass Choir Pad* |
| `16_respite_wishing_well_with_counter.mp3` | *Wishing Well* on **Spirit Bells** over a **Shimmer Pad**, with a **Faerie Ocarina** counter echo — *Spirit Bells, Shimmer Pad, Faerie Ocarina* |
| `17_respite_temple_garden.mp3` | *Healing Spring* on the **Rune Kalimba** over the **Dreamweaver Pad** (major pentatonic) — *Rune Kalimba, Dreamweaver Pad* |
| `18_monster_intro_lizardmen_ambush.mp3` | **Monster Intro**: *Lizardman Warcry* on the **Dwarven Horn**, *Lizardmen Drums*; melody order `1 2 1 2` — *Dwarven Horn, SF Fast Strings, SF Slow Strings, SF Double Bass, SF Orchestral* |
| `19_monster_intro_golem_awakens.mp3` | *The Golem Rises*: **Titan Hammer Harp**, **Imperial Trombones**, power chords and *Golem Footfalls* — *SF Trombone, Titan Hammer Harp, Dark Matter Pad, SF Tuba, SF Orchestral* |
| `20_monster_intro_werewolf_moonrise.mp3` | *Werewolf Moonrise* spiccato arp in order `1 2 1 3` with Var, **Wyrm Cello** howl melody, *Werewolf Pounce* drums — *Wyrm Cello, SF Fast Strings, SF Tremolo Strings, SF Double Bass, SF Orchestral* |
| `21_monster_intro_cyclops_rampage.mp3` | *Cyclops Charge* war horns, power-chord brass stabs and *Cyclops Rampage* war drums — *SF French Horns, SF Trombone, SF Brass Section, SF Tuba, SF Orchestral* |
| `22_spooky_ghoul_feast.mp3` | **Spooky**: *Ghoul's Dance* waltz in 3/4, glass harmonica, castle organ, pizzicato — *SF Bowed Glass, SF Pizzicato Strings, Vampire Castle Organ, SF Pizzicato Strings* |
| `23_spooky_wight_barrow.mp3` | *Wight's Lament* on the new **Sirens Choir**, tubular bells, undead choir and a funeral toll — *SF Voice Oohs, SF Tubular Bells, Undead Choir, SF Concert Choir, SF Orchestral* |
| `24_spooky_skeleton_warriors.mp3` | *Bones Rise Again* marimba (order `1 1 2 1`), low strings and *Skeleton Warrior Drums* — *SF Marimba, SF Pizzicato Strings, SF Slow Strings, SF Pizzicato Strings, SF Orchestral* |
| `25_spooky_ghast_hollow.mp3` | *Ghast Lullaby* music box over the **Dark Matter Pad**, with an **FX Ghoul Moan** counter — *SF Music Box, Dark Matter Pad, FX Ghoul Moan* |
| `26_fanfare_throne_room_brass.mp3` | **Royal Fanfare**: *Throne Room Herald* on **Fanfare Trumpets Bright**, **Royal Brass Ensemble**, trombone counter, snare roll — *SF Trumpet, SF Brass Section, SF Brass Section, SF Tuba, SF Trombone, SF Orchestral* |
| `27_fanfare_for_the_crown.mp3` | *Fanfare for the Crown*: trumpets, herald brass, horn echo counter, throne-room timpani — *SF Trumpet, SF Brass Section, SF Brass Section, SF Tuba, SF French Horns, SF Orchestral* |
| `28_tavern_brewers_reel.mp3` | **Tavern**: *Brewer's Reel* on the **Tavern Fiddle**, **Tavern Accordion** chords, *Mead Hall Thump* — *SF Fiddle, SF Nylon Guitar, SF Accordion, SF Pizzicato Strings, SF Room* |
| `29_tavern_one_more_round.mp3` | *One More Round* on the accordion, oompah tuba, **Goblin Squeezebox** counter, stomps and claps — *SF Accordion, SF Steel Guitar, SF Fiddle, SF Tuba, Goblin Squeezebox, SF Room* |
| `30_pre_battle_low_strings_armies_gather.mp3` | **Before the Battle**: *Pre-Battle Cellos* (**Cello Ostinato Marcato**, order `1 1 2 1`), **Low Strings Ominous**, low toms — *SF Cello, SF Slow Strings, SF Double Bass, SF Fast Strings, SF Orchestral* |
| `31_pre_battle_war_council.mp3` | *Rally the Troops* horn over *War Council* cellos and a **Wyrm Cello** counter — *SF French Horns, SF Cello, SF Slow Strings, SF Double Bass, Wyrm Cello, SF Orchestral* |
| `32_elven_forest_flute_over_pad.mp3` | **Elven Forest**: *Elvenwood Flute* on the **Elven Alto Flute**, **Moon Harp**, **Elysian Fields Pad**, soft string counter — *SF Flute, Moon Harp, Elysian Fields Pad, SF Slow Strings* |
| `33_elven_silverbirch_flute_and_strings.mp3` | *Silverbirch Song* on **Sylvan Panpipes** with court strings and a **Forest Piccolo** descant — *Sylvan Panpipes, SF Orchestral Harp, SF Fast Strings, SF Piccolo* |
| `34_baroque_harpsichord_prelude.mp3` | **Baroque**: *Harpsichord Prelude* on the **Baroque Harpsichord**, *Circle of Fifths Prelude*, walking continuo — *SF Harpsichord, SF Reed Organ, SF Double Bass* |
| `35_baroque_court_gavotte.mp3` | *Court Gavotte* on the **Baroque Recorder**, Alberti harpsichord, **Baroque Strings**, bassoon continuo — *SF Recorder, SF Harpsichord, SF Fast Strings, SF Double Bass, SF Bassoon* |
| `36_shop_item_shop.mp3` | **Shops**: *Welcome, Traveler!* on the **Faerie Ocarina**, **Merchant's Music Box**, shop-bell shuffle — *Faerie Ocarina, SF Music Box, Soft Square Pad, SF Pizzicato Strings, SF Room* |
| `37_shop_potion_seller.mp3` | *Potions and Charms*: clarinet, **Starglass Marimba**, **Wisp Lantern Glass** pad — *SF Clarinet, Starglass Marimba, Wisp Lantern Glass, SF Pizzicato Strings* |
| `38_shop_weapon_smithy.mp3` | *Blacksmith's Rhythm* lute, hurdy-gurdy drone and the anvil groove — *SF Nylon Guitar, SF Fiddle, SF Pizzicato Strings, SF Room* |
| `39_synth_pad_dreamweaver.mp3` | **Synth Pads**: **Dreamweaver Pad** under *Starlit Respite* — *Wisp Lantern Glass, Dreamweaver Pad* |
| `40_synth_pad_moonlit_saw.mp3` | **Moonlit Saw Pad** with *Slow Bloom* crystal chimes — *SF Tinker Bell, Moonlit Saw Pad* |
| `41_synth_pad_dark_matter.mp3` | **Dark Matter Pad**, dark and wide, with glass harmonica — *SF Bowed Glass, Dark Matter Pad* |
| `42_synth_pad_sunbeam.mp3` | **Sunbeam Pad** with a *Healing Spring* celesta — *SF Celeste, Sunbeam Pad* |
| `43_fantasy_instruments_dragonbone_flute.mp3` | **Fantasy Instruments**: the **Dragonbone Flute** over an Elysian pad — *Dragonbone Flute, Elysian Fields Pad* |
| `44_fantasy_instruments_wyrm_cello_and_moon_harp.mp3` | The **Wyrm Cello** and the **Moon Harp** — *Wyrm Cello, Moon Harp, SF Slow Strings* |
| `45_fantasy_instruments_titan_hammer_harp.mp3` | The **Titan Hammer Harp** playing *Golem Awakens* over the Dark Matter Pad — *Titan Hammer Harp, Dark Matter Pad* |
| `46_fantasy_instruments_panpipes_and_zither.mp3` | **Sylvan Panpipes** and the **Elven Zither** — *Sylvan Panpipes, Elven Zither, Glass Choir Pad* |
| `47_pattern_order_1_2_1_3.mp3` | **Pattern order `1 2 1 3`**: a 2-bar shop melody, pattern 1 returning between patterns 2 and 3 — *Faerie Ocarina, Soft Square Pad, SF Pizzicato Strings* |
| `48_var_on_pattern_1_only_order_1_2_1_2.mp3` | **Var on pattern 1 only**, order `1 2 1 2`: pattern 1 varies each time, pattern 2 always plays as written — *SF Flute, SF Orchestral Harp, SF Fast Strings* |
| `49_hand_made_pattern_2_order_1_1_2_1.mp3` | **A hand-made pattern 2**: the arp plays *Item Shop Bounce* three times, then a different hand-drawn pattern 2 (order `1 1 2 1`) — *SF Nylon Guitar, SF Accordion, SF Pizzicato Strings* |
| `50_record_playback_each_section_its_own_instrument.mp3` | The tavern band recorded, then played back from the Record section alone, each note on its own section's instrument |

## Install (Windows)

1. Download **[Chordpeggio-Windows-x64.zip](https://github.com/Culdsteve/Chordpeggio/releases/download/windows-build/Chordpeggio-Windows-x64.zip)** and unzip it.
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

The factory SoundFont (`GeneralUser-GS.sf2`, 32 MB) is inside the plug-in folder, in
`Chordpeggio.vst3\Contents\Resources\`; the standalone app finds it there when it sits next
to the `Chordpeggio.vst3` folder (as in the zip) or once the folder is in Common Files\VST3.
You can also put `.sf2` files in `Documents\Chordpeggio\SoundFonts\`.

### "Virus detected" when downloading

Earlier downloads were built on Linux with a cross-compiler. Windows Defender's
machine-learning scan (*Trojan:Win32/Wacatac.B!ml* and similar) kept flagging them, because
those files look unusual to it, not because anything is in them.

From v9 the download is the **Visual Studio build made by GitHub Actions**, straight from
this repository's source, published on the
[windows-build release](https://github.com/Culdsteve/Chordpeggio/releases/tag/windows-build).
It is still not code-signed, so if Defender or SmartScreen complains anyway:

- **Windows Security > Virus & threat protection > Protection history**, open the
  Chordpeggio entry, then **Actions > Allow** (or **Restore**). In Chrome, open the
  Downloads page (Ctrl+J) and keep the file from there.
- SmartScreen: *More info → Run anyway*.
- You can submit the zip as a false positive at <https://www.microsoft.com/wdsi/filesubmission>.

### Different MIDI channels per section (e.g. FL Studio)

Each sequencer has a **MIDI Ch** knob (*Main* = the **Out Ch** setting).

1. Give Melody, Arp, Chord, Bass and Counter different channels. Drums send on channel 10
   by default (General MIDI drums).
2. Leave **Thru** off if you want the Chord section to play its own chords. With Thru
   set, the source plays *through* that section, so those notes leave on its channel.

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

- Credits: SoundFont playback by [TinySoundFont](https://github.com/schellingb/TinySoundFont)
  (MIT). Factory SoundFont: [GeneralUser GS](https://github.com/mrbumpy409/GeneralUser-GS)
  by S. Christian Collins (its licence, `GeneralUser-GS-LICENSE.txt`, is in the zip).

- MP3 export uses the Media Foundation encoder that ships with Windows. On Windows "N"
  editions without the Media Feature Pack, and on other systems without a `lame`
  executable, the export is saved as WAV instead.
- VST scanning runs each plug-in in the separate `ChordpeggioScanner.exe` helper.
  - If a plug-in crashes or hangs (60 s) while it is scanned, it is listed as failed and
    Chordpeggio keeps running.
  - Chordpeggio's own files are skipped.
  - If the helper is missing, the scan runs inside the plugin, as in v3.
