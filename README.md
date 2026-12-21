# Chordpeggio

**A fantasy orchestral melody, counter-melody, arpeggio, chord, bass and drum sequencer for Windows (VST3 + Standalone).**
It is made for symphonic, medieval and RPG video-game music: overworlds, taverns, elven
forests, royal courts, dungeons, battles and final bosses.

Hold a note or chord and Chordpeggio plays it back as a harp glissando, a lute pattern, a
string ostinato or a brass fanfare. It can play a modal chord progression too, or both
together: with **Thru** set, the chords play through the arp (or any other section). It has a built-in
orchestral hybrid synth (plucked strings, choirs, brass, woodwinds, struck modal bells and granular pads), can host your
own VST3 orchestral libraries, and records everything you hear.

The full build spec is in [`PROMPT.md`](PROMPT.md).

## What's new in v12: modal and granular synthesis, and songs that build

**Two new kinds of synthesis in the built-in synth.** Until now the synth used
subtractive (virtual analog), 2-operator FM, Karplus-Strong plucks, formant filters and a
table morph. v12 adds:

- **Modal synthesis** — Osc A "Modal (struck)". A short mallet strikes a bank of 12 tuned
  resonators whose frequencies and decays copy a real object, so bells, bars and gongs ring
  with real inharmonic partials and keep ringing after you let go. Choose the **Material**
  (Wood Bar, Bell, Glass, Gong, Timpani, Tine) and shape it with **Ring** (decay), **Hi Damp**
  (high partials die faster), **Mallet** (soft to hard) and **Inharm** (stretch the partials).
  14 sounds in *Modal Bells & Percussion*: Church Bell, Tubular Bells, Handbell Choir,
  Celesta, Glass Bowl, Crystal Chimes, Marimba, Rosewood Xylophone, Kalimba, Music Box,
  Concert Timpani, Temple Gong, Singing Bowl, Steel Plate Clang.
- **Granular synthesis** — Osc A "Granular (cloud)". The sound is built from 4-90 short
  overlapping grains a second, each slightly detuned, delayed and panned, some an octave or
  a fifth up (**Shimmer**). Knobs: **Grain Size**, **Grain Dens**, **Grain Spray**, **Shimmer**.
  10 pads in *Granular Textures*: Aurora Pad, Frozen Choir, Shimmer Cloud, Dust Motes, Ghost
  Whispers, Dark Nebula, Glass Rain, Elven Breath, Time Stop, Spirit Swarm.

All 24 are level-matched with the other sounds and stay on the built-in synth (Auto doesn't
swap them for SoundFont instruments).

**Songs that build: tracks start and stop on certain patterns.**

- **6 patterns** per track (was 4). The order box takes 1-6, e.g. `1 2 3 2 3 4` for
  intro, verse, chorus, verse, chorus, ending.
- **Plays in 1-6** — a row of six switches on every track. Switch a pattern off and the
  track is silent for that pattern, just like muting it there and unmuting it after. The
  pattern that is playing lights up.
- **Song** (top bar, on by default) moves every track to its next pattern at the same
  moment, once per song pattern (as long as the longest loop), so "pattern 2" means the same
  part of the song on every track. **Length** sets the song to Auto or 1-6 patterns.
- **Arrange** menu: intro/verse/chorus/ending, build-up (a new track every pattern), intro
  and ending without bass and drums, breakdown in pattern 4, call and answer, arp only in
  patterns 2 and 4, melody starts in pattern 2, fade out — plus "Give every track 6
  patterns". Undo works. ROLL ALL sometimes arranges a song too.
- **Song MIDI** and **Export MP3** render the whole arranged song.
- Sessions from v11 and older load with Song off, so they play exactly as before.

**20 new presets**: Modal - Bell Tower, Marimba Village, Music Box Lullaby, Temple of the
Gong, Kalimba Glade, Timpani Charge; Granular - Aurora, Frozen Time, Spirit Swarm, Frozen
Choir, Ghost Whispers, Shimmer Faerie Forest; and 8 *Song -* presets (Noble Knight intro to
ending, Faerie Forest build-up, Barbarian Battle breakdown, Wizard's Cottage melody from 2,
Mummy's Tomb arp in 2 and 4, Trumpeting Charge fade out, Witch's Hut call and answer,
Magical Library quiet intro).

![Song arrangement: Song, Length and Arrange in the top bar, 6 pattern squares and Plays in 1-6 on every track](docs/screenshot-v12-song-plays-in.png)

![The synth editor with Osc A set to Modal (struck), the Material menu and the new grain and modal knobs](docs/screenshot-v12-modal-granular-synth.png)

## What's new in v11: Rhythm & Harmony buttons, a Sound Enhancer, and spooky, cozy and ambient themes

**Download:** [Chordpeggio-Windows-x64.zip](https://github.com/Culdsteve/Chordpeggio/releases/download/windows-build/Chordpeggio-Windows-x64.zip)
· **Listen:** [the audio demo page](https://culdsteve.github.io/Chordpeggio/) (shareable, no sign-in)

- **Rhythm button** on every pitched track (Melody, Arp, Chord, Bass, Counter), with a
  menu of **20 rhythm types**: Straight 8ths, Straight 16ths, Pulsing Quarters, Gallop,
  Reverse Gallop, Dotted 8th + 16th, Triplets, Shuffle, Tresillo 3+3+2, Cinematic
  Ostinato, Syncopated, Offbeats, March, Waltz Oom-Pah-Pah, Jig 6/8, Heartbeat, Battle
  Charge, Half-Note Swells, Sparkle 32nds, Habanera. The track keeps its notes and plays
  them in that rhythm (a held chord becomes a gallop, a pad becomes an ostinato).
- **Harmony button** on the same tracks, with **10 harmony types**: 3rd Above, 3rd Below,
  6th Below, Triad (3rd + 5th), Octave Up, Octave Down, 5th Above (Power), Chord Tone
  Above, Choir (3rd Up + 6th Down), 10th Below. Harmony notes stay in the key; chords
  harmonize only their top note.
- **Sound Enhancer** on the master (Mixer tab): a one-knob "make it sound better" stage
  with 3-band compression, saturation, stereo width and an air lift. **10 presets**: Polish,
  Warm & Full, Bright & Clear, Punchy, Wide Cinematic, Epic Loud, Soft Ambient, Vintage
  Tape, Dungeon Depth, Crystal Shimmer. *Amount* goes from 0 (nothing) to 100 %. On by
  default for new sessions (Polish, 40 %); sessions from v10 and older load with it off.
- **Instrument-family FX presets** (13 new, 31 in all) with the EQ and effects those
  instruments want: Brass Section, Brass Fanfare Bright, Low Brass Power, Strings Section,
  Strings Lush, Strings Pizzicato, Bass Tight, Bass Deep Orchestral, Woodwinds Breath,
  Woodwinds Pastoral, Percussion Punch, Drums Big Room, Timpani & Toms Thunder. *Auto*
  picks the family preset from each track's instrument.
- **Panning**: every track already had a pan knob in the Mixer; now they start spread out
  (Arp 35 % right, Counter 40 % right, Chords 30 % left, Melody 10 % left, Bass and Drums
  centre).
- **New themes** (factory presets): Spooky - Mummy's Tomb, Witch's Hut, Graveyard at
  Midnight, Haunted Forest, Headless Horseman Chase; Monster Intro - Swamp Creature, Oaken
  Treant, Scary Gorgon; Battle - Trumpeting Charge, Barbarian Battle; Royal - Noble Knight;
  Elven - Faerie Forest; Cozy - Wizard's Cottage, Magical Library.
- **Relaxing ambient pads**: Ambient - Calm Horizon, Floating Isles, Mist over the Lake,
  Evening Bells, Sleepy Meadow, Moonbeam Drift, Lantern Festival, Ancient Grove,
  Shimmering Shallows, plus 8 new pads (Witchlight, Swamp Mist, Library Dust, Faerie Glow,
  Hearthfire, Ancient Oak, Desert Tomb, Calm Horizon) and 4 effects (Gorgon Hiss, Mummy
  Sand Wind, Witch Cauldron, Galloping Horse).
- **Rhythm and Harmony showcase presets** (Gallop Low Strings, Cinematic Ostinato Pad,
  Tavern Jig Chords, Heartbeat Dread, Twin Flutes in 3rds, Choir of 3rds and 6ths, Power
  Fifths Brass, Chord Tone Arp).
- More lines: 16 melodies, 15 bass lines, 6 counter lines, 20 arps, 20 progressions and 14
  drum grooves for the new themes.
- **The big dice** (ROLL ALL) sometimes turns on Rhythm (Chord, Bass) or a safe Harmony
  (Melody, Counter, Arp) and always picks a Sound Enhancer preset.
- All-new audio examples (the old ones are deleted), including six untouched big-dice rolls.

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

**Listen in a browser:** <https://culdsteve.github.io/Chordpeggio/> (a public page you can
send to anyone).

All 26 are new for v12 (the older ones were deleted). Each was rendered by the real
plugin (`ChordpeggioSelfTest --preset-demo`) from a factory preset. The **before / after**
pairs play the same notes on an older sound and then on a new modal or granular one. The
**Song** examples each run through 6 song patterns where tracks come in and drop out. They are
also in the download zip, in `Audio Examples`.

| File | What it shows |
|------|---------------|
| `01_before_fm_bells_evening.mp3` | **New synth: before / after: Before: FM bells (Evening Bells)** — The old FM "Spirit Bells" arp over a subtractive pad. Same notes as the next track. (preset: Ambient - Evening Bells) |
| `02_after_modal_bell_tower.mp3` | **New synth: before / after: After: Modal church bell + granular pad** — The same arp and chords on the new struck-bell (modal) sound with the granular Aurora pad underneath. (preset: Modal - Bell Tower) |
| `03_before_pad_calm_horizon.mp3` | **New synth: before / after: Before: subtractive pad (Calm Horizon)** — Harp over the old "Calm Horizon" subtractive pad. (preset: Ambient - Calm Horizon) |
| `04_after_granular_aurora.mp3` | **New synth: before / after: After: granular Aurora pad + crystal chimes** — Same arp and chords: modal crystal chimes over a granular cloud pad. (preset: Granular - Aurora) |
| `05_before_pizzicato_overworld.mp3` | **New synth: before / after: Before: pizzicato (Kingdom Overworld)** — The original overworld arp on pizzicato strings. (preset: Kingdom Overworld) |
| `06_after_modal_marimba_village.mp3` | **New synth: before / after: After: modal marimba + rosewood xylophone** — The same arp and chords played on struck wooden bars. (preset: Modal - Marimba Village) |
| `07_before_witchs_hut.mp3` | **New synth: before / after: Before: Witch's Hut** — The v11 theme, unchanged. (preset: Spooky - Witch's Hut) |
| `08_after_granular_ghost_whispers.mp3` | **New synth: before / after: After: Witch's Hut with granular whispers** — Same theme with the pad swapped for granular "Ghost Whispers" and the arp for a modal glass bowl. (preset: Granular - Ghost Whispers) |
| `09_before_trumpeting_charge.mp3` | **New synth: before / after: Before: Trumpeting Charge** — The v11 battle theme with its original bass. (preset: Battle - Trumpeting Charge) |
| `10_after_modal_timpani_charge.mp3` | **New synth: before / after: After: modal timpani on the bass line** — Same battle theme with the bass played by the new modal Concert Timpani. (preset: Modal - Timpani Charge) |
| `11_before_faerie_forest.mp3` | **New synth: before / after: Before: Faerie Forest** — The v11 faerie theme. (preset: Elven - Faerie Forest) |
| `12_after_granular_shimmer_faerie.mp3` | **New synth: before / after: After: Faerie Forest with shimmer cloud** — Granular "Shimmer Cloud" pad and modal celesta in place of the old pad and arp. (preset: Granular - Shimmer Faerie Forest) |
| `13_modal_music_box_lullaby.mp3` | **Modal and granular showcase: Modal music box lullaby** — A struck-tine music box over a breathy granular pad. (preset: Modal - Music Box Lullaby) |
| `14_modal_temple_of_the_gong.mp3` | **Modal and granular showcase: Temple of the gong** — Singing bowl arp over the dark granular "Nebula" cloud. (preset: Modal - Temple of the Gong) |
| `15_modal_kalimba_glade.mp3` | **Modal and granular showcase: Kalimba glade** — Modal kalimba over the granular "Frozen Choir". (preset: Modal - Kalimba Glade) |
| `16_granular_frozen_time.mp3` | **Modal and granular showcase: Frozen time** — Glass bowl strikes over the slow "Time Stop" grain cloud. (preset: Granular - Frozen Time) |
| `17_granular_spirit_swarm.mp3` | **Modal and granular showcase: Spirit swarm** — Granular glass rain over a swarming grain pad. (preset: Granular - Spirit Swarm) |
| `18_granular_frozen_choir.mp3` | **Modal and granular showcase: Frozen choir and handbells** — Modal handbell choir over a frozen granular choir. (preset: Granular - Frozen Choir) |
| `19_song_noble_knight_intro_to_ending.mp3` | **Songs: tracks start and stop on patterns: Song: intro, verse, chorus, verse, chorus, ending** — Pattern 1 is a quiet intro (no melody, bass or drums), patterns 2-5 run verse/chorus with the counter-line only in the choruses, pattern 6 is the ending. (preset: Song - Noble Knight (intro to ending)) |
| `20_song_faerie_forest_build_up.mp3` | **Songs: tracks start and stop on patterns: Song: build-up, a new track every pattern** — Chords alone, then the arp joins, then bass, drums, melody and finally the counter-line. (preset: Song - Faerie Forest Build-up) |
| `21_song_wizards_cottage_melody_from_2.mp3` | **Songs: tracks start and stop on patterns: Song: the melody starts on pattern 2** — Everything plays from the start except the melody, which comes in on pattern 2. (preset: Song - Wizard's Cottage, Melody from 2) |
| `22_song_mummys_tomb_arp_in_2_and_4.mp3` | **Songs: tracks start and stop on patterns: Song: the arp only plays on patterns 2 and 4** — The arp drops in for patterns 2 and 4 only; the rest of the band plays throughout. (preset: Song - Mummy's Tomb, Arp in 2 and 4) |
| `23_song_barbarian_battle_breakdown.mp3` | **Songs: tracks start and stop on patterns: Song: breakdown on pattern 4** — Melody, bass, counter and drums drop out for pattern 4, then crash back in. (preset: Song - Barbarian Battle Breakdown) |
| `24_song_trumpeting_charge_fade_out.mp3` | **Songs: tracks start and stop on patterns: Song: tracks drop away at the end** — Counter-line and drums stop after pattern 4, melody and bass after pattern 5. (preset: Song - Trumpeting Charge Fade Out) |
| `25_song_witchs_hut_call_and_answer.mp3` | **Songs: tracks start and stop on patterns: Song: call and answer** — Melody on patterns 1, 3, 5; the counter-line answers on 2, 4, 6. (preset: Song - Witch's Hut Call and Answer) |
| `26_song_magical_library_quiet_intro.mp3` | **Songs: tracks start and stop on patterns: Song: intro and ending without bass and drums** — Bass and drums sit out the first and last pattern. (preset: Song - Magical Library, Quiet Intro) |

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
