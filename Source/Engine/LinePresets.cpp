// Melody and Bass preset libraries plus their generators.
#include "Presets.h"
#include "Engine.h"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace cp
{
// ---------------------------------------------------------------------------
// Melodies: scale degrees from the tonic. "|" is only a visual bar marker.
const std::vector<LinePreset>& melodyPresets()
{
    using R = Rate;
    static const std::vector<LinePreset> m = [] { std::vector<LinePreset> v = {
        // ---- Heroic Themes
        { "Heroic Themes", "Hero's Call",          R::Eighth, "0 _ _ 4 7 _ 6 5 | 4 _ _ 2 4 _ _ _ | 5 _ _ 4 3 _ 2 1 | 2 _ _ _ _ _ . ." },
        { "Heroic Themes", "Rise of the Champion", R::Eighth, "0 _ 2 4 _ 4 5 4 | 7 _ _ _ 6 _ 4 _ | 5 _ 4 3 _ 2 3 4 | 0 _ _ _ _ _ _ ." },
        { "Heroic Themes", "Knight's Oath",        R::Eighth, "4 _ _ 4 7 _ 4 _ | 5 _ 4 _ 2 _ _ _ | 3 _ _ 3 6 _ 3 _ | 4 _ _ _ _ _ _ _" },
        { "Heroic Themes", "Dragon Slayer",        R::Eighth, "0 0 4 _ 7 _ 9 _ | 7 _ 4 _ 5 _ _ _ | 0 0 4 _ 7 _ 11 _ | 9 _ 7 _ 7 _ _ _" },
        { "Heroic Themes", "Banner of Light",      R::Eighth, "7 _ _ 6 7 _ 9 _ | 8 _ 7 _ 4 _ _ _ | 5 _ _ 4 5 _ 7 _ | 6 _ _ _ _ _ _ _" },
        { "Heroic Themes", "Legend Begins",        R::Eighth, "0 _ _ _ 4 _ _ _ | 7 _ _ _ 6 _ 5 _ | 4 _ _ _ 5 _ 2 _ | 4 _ _ _ _ _ _ _" },
        { "Heroic Themes", "Valor",                R::Eighth, "0 _ 1 2 _ 4 _ 2 | 3 _ 2 1 _ -1 _ _ | 0 _ 1 2 _ 4 _ 7 | 6 _ _ _ 4 _ _ _" },
        { "Heroic Themes", "Chosen One's Theme",   R::Eighth, "2 _ 4 _ 7 _ _ 6 | 7 _ 8 _ 9 _ _ _ | 8 _ 7 _ 4 _ 5 _ | 6 _ _ _ _ _ _ _" },
        // ---- Royal Fanfares
        { "Royal Fanfares", "Herald Trumpets",       R::Sixteenth, "0 . 0 0 4 _ _ _ 4 . 4 4 7 _ _ _ | 7 . 6 4 5 _ 4 _ 2 _ _ _ 0 _ _ _" },
        { "Royal Fanfares", "Royal Entrance",        R::Eighth, "0 _ _ 0 4 _ 4 _ | 7 _ _ _ 4 _ _ _ | 5 _ _ 5 4 _ 2 _ | 0 _ _ _ _ _ _ _" },
        { "Royal Fanfares", "Coronation Theme",      R::Eighth, "4 _ _ 5 4 _ 2 _ | 7 _ _ _ 6 _ _ _ | 5 _ _ 4 3 _ 2 _ | 4 _ _ _ _ _ _ _" },
        { "Royal Fanfares", "King's Procession",     R::Eighth, "0 _ _ _ 2 _ 4 _ | 5 _ _ _ 4 _ _ _ | 3 _ _ _ 2 _ 1 _ | 0 _ _ _ _ _ _ _" },
        { "Royal Fanfares", "Queen's Grace",         R::Eighth, "4 _ _ 6 5 _ 4 _ | 2 _ _ _ 4 _ _ _ | 3 _ _ 5 4 _ 3 _ | 1 _ _ _ _ _ _ _" },
        { "Royal Fanfares", "Castle Gates",          R::Sixteenth, "0 0 0 . 4 4 4 . 7 _ _ _ _ _ _ _ | 5 5 5 . 4 4 2 . 4 _ _ _ _ _ _ _" },
        { "Royal Fanfares", "Noble Court Dance",     R::Eighth, "0 _ 2 _ 4 _ 2 _ | 3 _ 5 _ 4 _ _ _ | 2 _ 4 _ 3 _ 1 _ | 2 _ 0 _ 0 _ _ _" },
        { "Royal Fanfares", "Royal Victory Fanfare", R::Sixteenth, "0 . 2 . 4 _ _ _ 7 _ _ _ 4 _ 7 _ | 9 _ _ _ 8 _ 9 _ 11 _ _ _ _ _ _ _" },
        // ---- Battle Calls
        { "Battle Calls", "Call to Arms",      R::Sixteenth, "0 . 0 0 3 . 4 . 7 _ _ _ 6 . 4 . | 3 . 3 3 2 . 1 . 0 _ _ _ _ _ . ." },
        { "Battle Calls", "Charge!",           R::Eighth, "0 _ 4 _ 7 _ 7 7 | 6 _ 4 _ 5 _ _ _ | 0 _ 4 _ 7 _ 9 _ | 7 _ _ _ _ _ _ _" },
        { "Battle Calls", "Clash of Armies",   R::Sixteenth, "0 0 2 0 3 0 4 3 2 0 2 3 4 _ 7 _ | 6 6 4 6 5 4 3 2 1 2 3 1 0 _ _ _" },
        { "Battle Calls", "War Horn",          R::Eighth, "0 _ _ _ _ _ 4 _ | 3 _ _ _ _ _ _ _ | 0 _ _ _ _ _ 6 _ | 4 _ _ _ _ _ _ _" },
        { "Battle Calls", "Boss Theme",        R::Eighth, "0 _ 1 _ 0 _ -1 _ | 0 _ 3 _ 2 _ 1 _ | 0 _ 1 _ 4 _ 3 _ | 1 _ _ _ -1 _ _ _" },
        { "Battle Calls", "Dragon's Fury",     R::Sixteenth, "7 6 7 4 7 6 7 3 7 6 7 2 1 2 3 4 | 7 6 7 4 7 6 7 3 2 1 0 -1 0 _ _ _" },
        { "Battle Calls", "Last Stand",        R::Eighth, "4 _ _ 3 4 _ 7 _ | 6 _ _ 4 3 _ _ _ | 2 _ _ 1 2 _ 4 _ | 0 _ _ _ _ _ _ _" },
        { "Battle Calls", "Siege March",       R::Eighth, "0 _ 0 _ 0 _ 3 _ | 2 _ 2 _ 1 _ _ _ | 0 _ 0 _ 0 _ 4 _ | 3 _ 2 _ 1 _ _ _" },
        // ---- Tavern & Village
        { "Tavern & Village", "Tavern Jig",      R::Eighth, "0 1 2 0 4 _ 2 _ | 3 4 5 3 2 _ 1 _ | 0 1 2 0 4 _ 7 _ | 6 4 2 1 0 _ _ _" },
        { "Tavern & Village", "Village Morning", R::Eighth, "0 _ 2 _ 4 _ 5 4 | 2 _ 0 _ 1 _ _ _ | 2 _ 4 _ 5 _ 7 5 | 4 _ 2 _ 0 _ _ _" },
        { "Tavern & Village", "Merry Minstrel",  R::Eighth, "0 2 4 2 5 4 2 0 | 1 3 5 3 4 _ _ _ | 0 2 4 2 5 4 2 0 | 1 _ -1 _ 0 _ _ _" },
        { "Tavern & Village", "Market Square",   R::Eighth, "4 _ 4 5 4 2 0 _ | 1 _ 1 2 1 -1 -3 _ | 4 _ 4 5 4 2 0 _ | 1 _ 2 _ 0 _ _ _" },
        { "Tavern & Village", "Shepherd's Air",  R::Eighth, "0 _ _ 4 3 _ 2 _ | 1 _ _ _ 0 _ _ _ | 2 _ _ 5 4 _ 3 _ | 2 _ _ _ _ _ _ _" },
        { "Tavern & Village", "Harvest Dance",   R::Eighth, "0 0 2 2 4 4 2 _ | 3 3 1 1 2 _ _ _ | 0 0 2 2 4 4 7 _ | 6 4 1 2 0 _ _ _" },
        // ---- Elven & Mystic
        { "Elven & Mystic", "Elven Air",       R::Eighth, "4 _ _ 5 7 _ _ _ | 6 _ 5 _ 4 _ _ _ | 2 _ _ 4 5 _ _ _ | 4 _ _ _ _ _ _ _" },
        { "Elven & Mystic", "Moonlit Grove",   R::Eighth, "7 _ _ _ 6 _ 4 _ | 5 _ _ _ _ _ _ _ | 4 _ _ _ 2 _ 1 _ | 2 _ _ _ _ _ _ _" },
        { "Elven & Mystic", "Starlight Song",  R::Eighth, "0 _ 4 _ 8 _ 7 _ | 6 _ _ _ 4 _ _ _ | 1 _ 5 _ 8 _ 7 _ | 4 _ _ _ _ _ _ _" },
        { "Elven & Mystic", "Fairy Dance",     R::Sixteenth, "7 8 9 8 7 4 5 4 2 _ 4 _ 7 _ _ _ | 9 8 7 8 9 11 9 7 8 _ 7 _ 4 _ _ _" },
        { "Elven & Mystic", "Ancient Forest",  R::Eighth, "0 _ _ 2 1 _ _ 0 | -1 _ _ _ 0 _ _ _ | 2 _ _ 4 3 _ _ 2 | 1 _ _ _ _ _ _ _" },
        { "Elven & Mystic", "Spirit Lights",   R::Eighth, "11 _ 9 _ 7 _ _ _ | 8 _ 6 _ 4 _ _ _ | 9 _ 7 _ 5 _ _ _ | 4 _ _ _ _ _ _ _" },
        // ---- Dungeon Motifs
        { "Dungeon Motifs", "Dungeon Crawl",     R::Eighth, "0 _ . 1 0 _ . . | 0 _ . 1 3 _ 2 _ | 0 _ . 1 0 _ . . | -1 _ _ _ 0 _ _ _" },
        { "Dungeon Motifs", "Torchlit Corridor", R::Eighth, "0 _ _ _ 2 _ 1 _ | 0 _ _ _ -1 _ _ _ | 0 _ _ _ 3 _ 2 _ | 1 _ _ _ _ _ _ _" },
        { "Dungeon Motifs", "Dripping Cavern",   R::Sixteenth, "7 . . . . . 4 . . . . . 8 . . . | . . 5 . . . . . 7 . . . . . . ." },
        { "Dungeon Motifs", "Trap Room",         R::Sixteenth, "0 1 0 1 0 1 0 1 3 _ 2 _ 1 _ 0 _ | 0 1 0 1 0 1 0 1 4 _ 3 _ 1 _ -1 _" },
        { "Dungeon Motifs", "Labyrinth",         R::Eighth, "0 _ 2 _ 1 _ 3 _ | 2 _ 4 _ 3 _ 1 _ | 0 _ 2 _ 1 _ -1 _ | 0 _ _ _ _ _ _ _" },
        { "Dungeon Motifs", "Sealed Door",       R::Eighth, "0 _ _ _ _ _ _ _ | 1 _ _ _ _ _ _ _ | 0 _ _ _ _ _ _ _ | 4 _ _ _ 3 _ _ _" },
        { "Dungeon Motifs", "Goblin Scurry",     R::Sixteenth, "0 2 1 3 2 4 3 1 0 . . . 0 . . . | 4 3 2 1 0 -1 0 1 0 . . . . . . ." },
        { "Dungeon Motifs", "Deeper Down",       R::Eighth, "4 _ 3 _ 2 _ 1 _ | 0 _ _ _ -1 _ _ _ | 3 _ 2 _ 1 _ 0 _ | -1 _ _ _ -3 _ _ _" },
        { "Dungeon Motifs", "Treasure Room Door",R::Eighth, "0 _ 2 _ 4 _ _ _ | 3 _ 1 _ 2 _ _ _ | 0 _ 2 _ 4 _ 6 _ | 7 _ _ _ _ _ _ _" },
        // ---- Undead & Haunted
        { "Undead & Haunted", "Skeleton Waltz",      R::Eighth, "0 _ 4 4 . 4 4 . | 1 _ 4 4 . 4 4 . | -1 _ 4 4 . 4 4 . | 0 _ 3 _ 2 _ 1 _" },
        { "Undead & Haunted", "Graveyard Mist",      R::Eighth, "4 _ _ _ _ _ 3 _ | 4 _ _ _ _ _ _ _ | 5 _ _ _ 4 _ 1 _ | 0 _ _ _ _ _ _ _" },
        { "Undead & Haunted", "Lich King",           R::Eighth, "0 _ _ 0 1 _ _ _ | 0 _ _ 0 -1 _ _ _ | 0 _ _ 0 3 _ 2 _ | 1 _ _ _ _ _ _ _" },
        { "Undead & Haunted", "Haunted Music Box",   R::Sixteenth, "7 _ 9 _ 8 _ 7 _ 4 _ 5 _ 4 _ _ _ | 7 _ 9 _ 8 _ 11 _ 10 _ 8 _ 7 _ _ _" },
        { "Undead & Haunted", "Restless Spirits",    R::Eighth, "0 _ 1 _ 0 _ 1 _ | 4 _ _ _ 3 _ _ _ | 0 _ 1 _ 0 _ 1 _ | -1 _ _ _ _ _ _ _" },
        { "Undead & Haunted", "Necromancer's Chant", R::Eighth, "0 _ 0 _ 0 _ 1 _ | 0 _ 0 _ -1 _ _ _ | 0 _ 0 _ 0 _ 2 _ | 1 _ 0 _ 0 _ _ _" },
        { "Undead & Haunted", "Crypt Lullaby",       R::Eighth, "4 _ 2 _ 0 _ 2 _ | 1 _ _ _ -1 _ _ _ | 4 _ 2 _ 0 _ 3 _ | 2 _ _ _ _ _ _ _" },
        { "Undead & Haunted", "Ghost Ship",          R::Eighth, "0 _ _ 2 3 _ 2 _ | 0 _ _ _ -1 _ _ _ | 0 _ _ 2 3 _ 5 _ | 4 _ _ _ _ _ _ _" },
        { "Undead & Haunted", "Vampire's Ball",      R::Eighth, "4 _ 3 4 5 _ 4 _ | 3 _ 2 3 4 _ 3 _ | 2 _ 1 2 3 _ 2 _ | 1 _ -1 _ 0 _ _ _" },
        // ---- Monster Lair
        { "Monster Lair", "Troll Stomp",       R::Eighth, "0 _ 0 _ . . 0 _ | 1 _ 0 _ . . -1 _ | 0 _ 0 _ . . 0 _ | 3 _ 2 _ 1 _ _ _" },
        { "Monster Lair", "Beast Approaches",  R::Eighth, "0 _ _ _ 1 _ _ _ | 0 _ _ _ 2 _ _ _ | 0 _ _ _ 3 _ _ _ | 4 _ _ _ _ _ _ _" },
        { "Monster Lair", "Spider Nest",       R::Sixteenth, "0 1 2 1 0 1 2 1 0 1 3 1 0 1 3 1 | 0 1 2 1 0 1 2 1 4 3 2 1 0 _ _ _" },
        { "Monster Lair", "Ogre's Den",        R::Eighth, "0 _ _ -1 0 _ _ -1 | 0 _ 1 _ 2 _ _ _ | 0 _ _ -1 0 _ _ -1 | -3 _ _ _ _ _ _ _" },
        { "Monster Lair", "Wyvern Flight",     R::Sixteenth, "0 2 4 7 _ _ 4 _ 0 2 4 8 _ _ 4 _ | 0 2 4 9 _ _ 7 _ 6 _ 4 _ 2 _ _ _" },
        { "Monster Lair", "Minotaur Maze",     R::Eighth, "0 _ 3 _ 2 _ 1 _ | 0 _ -1 _ 0 _ _ _ | 0 _ 3 _ 2 _ 4 _ | 3 _ _ _ _ _ _ _" },
        // ---- Treasure & Victory
        { "Treasure & Victory", "Treasure Found",  R::Sixteenth, "0 2 4 7 9 7 9 11 14 _ _ _ _ _ _ _" },
        { "Treasure & Victory", "Victory Fanfare", R::Sixteenth, "0 . 2 . 4 _ _ _ 7 _ _ _ 4 _ 7 _ | 9 _ _ _ 8 _ 9 _ 11 _ _ _ _ _ _ _" },
        { "Treasure & Victory", "Gold Hoard",      R::Eighth, "7 _ 9 _ 11 _ 9 _ | 7 _ 4 _ 7 _ _ _ | 8 _ 10 _ 12 _ 10 _ | 9 _ _ _ _ _ _ _" },
        { "Treasure & Victory", "Quest Complete",  R::Eighth, "0 _ 4 _ 7 _ 4 _ | 5 _ 7 _ 9 _ _ _ | 7 _ 6 _ 7 _ 8 _ | 7 _ _ _ _ _ _ _" },
        { "Treasure & Victory", "Gem Glitter",     R::Sixteenth, "11 9 11 9 7 . . . 12 10 12 10 8 . . . | 13 11 13 11 9 . . . 14 _ _ _ _ _ _ _" },
        { "Treasure & Victory", "Royal Reward",    R::Eighth, "0 _ _ 2 4 _ 7 _ | 5 _ _ 4 5 _ 9 _ | 7 _ _ 6 7 _ 11 _ | 9 _ _ _ _ _ _ _" },
        // ---- Magic & Spells
        { "Magic & Spells", "Arcane Theme",   R::Eighth, "0 _ 1 _ 4 _ 3 _ | 6 _ _ _ 4 _ _ _ | 0 _ 1 _ 4 _ 3 _ | 8 _ _ _ 7 _ _ _" },
        { "Magic & Spells", "Spellbook",      R::Eighth, "4 _ 5 4 2 _ 0 _ | 1 _ _ 3 2 _ _ _ | 4 _ 5 4 2 _ 0 _ | -1 _ _ _ 0 _ _ _" },
        { "Magic & Spells", "Enchanted",      R::Eighth, "7 _ _ 8 7 _ 4 _ | 6 _ _ _ 5 _ _ _ | 4 _ _ 5 4 _ 1 _ | 2 _ _ _ _ _ _ _" },
        { "Magic & Spells", "Wizard's Tower", R::Eighth, "0 _ 3 _ 6 _ 9 _ | 8 _ _ _ 6 _ _ _ | 1 _ 4 _ 7 _ 10 _ | 9 _ _ _ _ _ _ _" },
        { "Magic & Spells", "Potion Brewing", R::Sixteenth, "0 2 1 3 2 4 3 5 4 _ _ _ 2 _ _ _ | 0 2 1 3 2 4 3 5 7 _ _ _ _ _ _ _" },
        { "Magic & Spells", "Rune Glow",      R::Eighth, "4 _ _ _ _ _ _ _ | 5 _ _ _ 4 _ _ _ | 7 _ _ _ _ _ _ _ | 6 _ _ _ _ _ _ _" },
        // ---- Laments & Lullabies
        { "Laments & Lullabies", "Fallen Hero's Lament", R::Eighth, "4 _ _ 3 2 _ _ _ | 0 _ _ 2 1 _ _ _ | 2 _ _ 1 0 _ _ _ | -1 _ _ _ 0 _ _ _" },
        { "Laments & Lullabies", "Lullaby",              R::Eighth, "4 _ 4 _ 2 _ _ _ | 4 _ 5 _ 4 _ _ _ | 2 _ 2 _ 1 _ 0 _ | 1 _ _ _ _ _ _ _" },
        { "Laments & Lullabies", "Farewell Song",        R::Eighth, "7 _ _ 6 4 _ _ _ | 5 _ _ 4 2 _ _ _ | 3 _ _ 2 0 _ 1 _ | 0 _ _ _ _ _ _ _" },
        { "Laments & Lullabies", "Weeping Willow",       R::Eighth, "0 _ 2 _ 3 _ _ _ | 4 _ 3 _ 2 _ _ _ | 1 _ 2 _ 0 _ _ _ | -1 _ _ _ _ _ _ _" },
        { "Laments & Lullabies", "Memories",             R::Eighth, "2 _ _ _ 4 _ 5 _ | 4 _ _ _ 2 _ _ _ | 3 _ _ _ 2 _ 1 _ | 2 _ _ _ _ _ _ _" },
        { "Laments & Lullabies", "Ashes",                R::Eighth, "0 _ _ _ -1 _ _ _ | -3 _ _ _ -2 _ _ _ | -1 _ _ _ 0 _ _ _ | 1 _ _ _ _ _ _ _" },
        // ---- Cutscene Themes
        { "Cutscene Themes", "Prologue Theme",   R::Quarter, "0 _ 4 _ | 7 _ _ 6 | 5 _ 4 _ | 2 _ _ _" },
        { "Cutscene Themes", "Once Upon a Time", R::Quarter, "4 _ 2 4 | 5 _ 4 _ | 7 _ 6 5 | 4 _ _ _" },
        { "Cutscene Themes", "World Map",        R::Eighth, "0 _ _ 4 7 _ _ _ | 9 _ 8 _ 7 _ _ _ | 5 _ _ 4 2 _ _ _ | 4 _ _ _ _ _ _ _" },
        { "Cutscene Themes", "The Gods Awaken",  R::Quarter, "0 _ _ _ | 4 _ _ _ | 8 _ _ _ | 7 _ _ _" },
        { "Cutscene Themes", "Flashback Motif",  R::Eighth, "4 _ 2 _ 0 _ _ _ | 4 _ 2 _ -1 _ _ _ | 3 _ 1 _ -1 _ _ _ | 0 _ _ _ _ _ _ _" },
        { "Cutscene Themes", "Credits Theme",    R::Eighth, "0 _ 2 4 _ 7 _ 4 | 5 _ _ 4 _ 2 _ _ | 3 _ 4 5 _ 7 _ 9 | 7 _ _ _ _ _ _ _" },
        // ---- Sea & Travel
        { "Sea & Travel", "Sea Shanty",     R::Eighth, "0 _ 0 2 4 _ 4 _ | 3 _ 3 5 4 _ _ _ | 0 _ 0 2 4 _ 7 _ | 6 _ 4 _ 2 _ _ _" },
        { "Sea & Travel", "Sailing Away",   R::Eighth, "4 _ _ 5 4 _ 2 _ | 0 _ _ _ 2 _ 4 _ | 5 _ _ 6 5 _ 4 _ | 2 _ _ _ _ _ _ _" },
        { "Sea & Travel", "Desert Caravan", R::Eighth, "0 1 2 _ 1 0 -1 _ | 0 _ _ _ . . . . | 3 2 1 _ 2 1 0 _ | 1 _ _ _ _ _ _ _" },
        { "Sea & Travel", "Frozen Path",    R::Eighth, "7 _ _ _ 4 _ _ _ | 5 _ _ 4 2 _ _ _ | 7 _ _ _ 9 _ _ _ | 8 _ _ _ _ _ _ _" },
#define CP_MELODY_V5
#include "LinePresetsV5.inc"
#undef CP_MELODY_V5
#define CP_MELODY_V9
#include "LinePresetsV9.inc"
#undef CP_MELODY_V9
#define CP_MELODY_V11
#include "LinePresetsV11.inc"
#undef CP_MELODY_V11
    }; regroupByCategory (v); return v; }();
    return m;
}

// ---------------------------------------------------------------------------
// Basses: scale degrees from the current chord's root (0 root, 4 fifth, 7 octave, -3 fifth below).
const std::vector<LinePreset>& bassPresets()
{
    using R = Rate;
    static const std::vector<LinePreset> b = [] { std::vector<LinePreset> v = {
        // ---- Sustained & Pedal
        { "Sustained & Pedal", "Whole-Note Roots",     R::Eighth, "0 _ _ _ _ _ _ _" },
        { "Sustained & Pedal", "Half-Note Roots",      R::Eighth, "0 _ _ _ 0 _ _ _" },
        { "Sustained & Pedal", "Root & Fifth Halves",  R::Eighth, "0 _ _ _ 4 _ _ _" },
        { "Sustained & Pedal", "Pedal Pulse",          R::Eighth, "0 0 0 0 0 0 0 0" },
        { "Sustained & Pedal", "Octave Pedal",         R::Eighth, "-7 _ _ _ 0 _ _ _" },
        { "Sustained & Pedal", "Root + Fifth Drone",   R::Eighth, "0+4 _ _ _ _ _ _ _" },
        // ---- Marching & Royal
        { "Marching & Royal", "Royal March",       R::Sixteenth, "0 _ _ 0 4 _ _ _ 0 _ _ 0 4 _ _ _" },
        { "Marching & Royal", "Processional Bass", R::Eighth, "0 _ _ _ 4 _ 2 _" },
        { "Marching & Royal", "Herald Bass",       R::Sixteenth, "0 . 0 0 0 _ _ _ 4 . 4 4 4 _ _ _" },
        { "Marching & Royal", "Coronation Steps",  R::Eighth, "0 _ 4 _ 7 _ 4 _" },
        { "Marching & Royal", "Castle March",      R::Eighth, "0 _ 0 _ -3 _ -3 _" },
        { "Marching & Royal", "Stately Walk",      R::Eighth, "0 _ 1 _ 2 _ 4 _" },
        // ---- Battle Ostinato
        { "Battle Ostinato", "Battle Ostinato", R::Sixteenth, "0 0 0 0 0 0 0 0 0 0 0 0 1 1 -1 -1" },
        { "Battle Ostinato", "War Pulse",       R::Sixteenth, "0 . 0 0 . 0 0 . 0 0 . 0 0 . 7 7" },
        { "Battle Ostinato", "Epic 3-3-2",      R::Sixteenth, "0 . . 0 . . 0 . 0 . . 0 . . 4 ." },
        { "Battle Ostinato", "Driving Eighths", R::Eighth, "0 0 0 0 0 0 4 4" },
        { "Battle Ostinato", "Octave Hammer",   R::Sixteenth, "0 7 0 7 0 7 0 7 0 7 0 7 1 8 1 8" },
        { "Battle Ostinato", "Doom Chug",       R::Sixteenth, "0 0 . 0 0 . 0 . 0 0 . 0 1 . 0 ." },
        { "Battle Ostinato", "Boss Riff",       R::Sixteenth, "0 0 1 0 0 2 0 0 3 0 0 2 0 1 0 -1" },
        { "Battle Ostinato", "Siege Hammer",    R::Eighth, "0 _ 0 _ 0 0 0 _" },
        // ---- Gallop & Chase
        { "Gallop & Chase", "Gallop",       R::Sixteenth, "0 . 0 0 0 . 0 0 0 . 0 0 0 . 4 4" },
        { "Gallop & Chase", "Cavalry",      R::Sixteenth, "0 0 0 . 0 0 0 . 0 0 0 . 4 4 4 ." },
        { "Gallop & Chase", "Chase Scene",  R::Sixteenth, "0 0 7 0 0 7 0 7 0 0 7 0 4 4 7 4" },
        { "Gallop & Chase", "Running Bass", R::Sixteenth, "0 1 2 1 0 1 2 1 0 1 2 4 2 1 0 -1" },
        { "Gallop & Chase", "Hoofbeats",    R::Sixteenth, "0 0 . 0 0 . 0 0 . 0 0 . 0 0 . ." },
        // ---- Walking & Folk
        { "Walking & Folk", "Lute Bass",         R::Eighth, "0 _ 4 _ 7 _ 4 _" },
        { "Walking & Folk", "Tavern Walk",       R::Eighth, "0 _ 2 _ 4 _ 5 _" },
        { "Walking & Folk", "Folk Bounce",       R::Eighth, "0 _ 4 0 _ 4 0 4" },
        { "Walking & Folk", "Bard's Stroll",     R::Eighth, "0 _ -3 _ 0 _ -3 _" },
        { "Walking & Folk", "Jig Bass",          R::EighthT, "0 _ 4 0 _ 4 0 _ 4 -3 _ -1" },
        { "Walking & Folk", "Village Oom-pah",   R::Eighth, "0 . 4 . 0 . 4 ." },
        // ---- Courtly Dances
        { "Courtly Dances", "Courtly Dance",  R::Eighth, "0 _ _ 4 _ _ 7 _" },
        { "Courtly Dances", "Pavane",         R::Eighth, "0 _ _ _ 0 _ 4 _" },
        { "Courtly Dances", "Estampie",       R::Sixteenth, "0 . 4 . 7 . 4 . 0 . 4 . 7 4 2 1" },
        { "Courtly Dances", "Minuet Steps",   R::Eighth, "0 _ 2 _ 4 _ 2 _" },
        // ---- Dungeon & Dark
        { "Dungeon & Dark", "Dungeon Heartbeat", R::Sixteenth, "0 . 0 . . . . . 0 . 0 . . . . ." },
        { "Dungeon & Dark", "Creeping Bass",     R::Eighth, "0 _ _ 1 0 _ _ -1" },
        { "Dungeon & Dark", "Half-Step Dread",   R::Eighth, "0 _ _ _ 1 _ _ _" },
        { "Dungeon & Dark", "Dripping Low",      R::Eighth, "0 . . . . . -3 ." },
        { "Dungeon & Dark", "Labyrinth Walk",    R::Eighth, "0 1 2 1 0 -1 -2 -1" },
        { "Dungeon & Dark", "Abyss Rumble",      R::Eighth, "-7 _ _ _ _ _ _ _" },
        // ---- Undead & Monsters
        { "Undead & Monsters", "Skeleton Shuffle",  R::Eighth, "0 . 4 . 1 . 4 ." },
        { "Undead & Monsters", "Zombie March",      R::Eighth, "0 _ _ 0 -1 _ _ -1" },
        { "Undead & Monsters", "Troll Steps",       R::Eighth, "0 _ . . 0 _ . ." },
        { "Undead & Monsters", "Giant's Footsteps", R::Eighth, "-7 _ _ _ . . . ." },
        { "Undead & Monsters", "Vampire Waltz",     R::Eighth, "0 _ 4 4 _ 4 4 _" },
        { "Undead & Monsters", "Ghoul Crawl",       R::Sixteenth, "0 . . 1 0 . . -1 0 . . 1 3 2 1 0" },
        // ---- Ambient & Cutscene
        { "Ambient & Cutscene", "Cutscene Swell",   R::Eighth, "0 _ _ _ _ _ _ _" },
        { "Ambient & Cutscene", "Distant Tolling",  R::Eighth, "0 _ _ _ . . . ." },
        { "Ambient & Cutscene", "Floating Fifths",  R::Eighth, "0+4 _ _ _ _ _ _ _" },
        { "Ambient & Cutscene", "Deep Tide",        R::Eighth, "0 _ _ _ -3 _ _ _" },
        { "Ambient & Cutscene", "Dream Bass",       R::Eighth, "0 _ _ 4 _ _ 7 _" },
        // ---- Battle Drums (use a drum sound and Bass Mode = Pedal Tonic)
        { "Battle Drums", "Field Drum Muster",     R::Sixteenth, "0 . . 0 . . 0 . 0 . 0 . 7 . 7 7" },
        { "Battle Drums", "Battle March Drums",  R::Sixteenth, "0 . 4 4 0 . 4 . 0 . 4 4 0 4 4 4" },
        { "Battle Drums", "Siege Drums",         R::Sixteenth, "0 . . . 0 . . . 0 . 0 . 0 . 7 ." },
        { "Battle Drums", "Epic Drum Ensemble",  R::Sixteenth, "0 . 0 7 . 7 0 . 0 . 7 . 7 7 7 7" },
        { "Battle Drums", "War Drum Roll",       R::Sixteenth, "0 0 0 0 0 0 0 0 4 4 4 4 7 7 7 7" },
        { "Battle Drums", "Orc Horde Drums",     R::Sixteenth, "0 . 0 0 . 0 0 . 0 . 0 0 . 0 7 7" },
        { "Battle Drums", "Dragon Attack Drums", R::Sixteenth, "0 7 0 7 0 0 7 . 0 7 0 7 7 7 7 7" },
        { "Battle Drums", "Viking Stomp",        R::Eighth, "0 . 0 . 7 . . ." },
        { "Battle Drums", "Heartbeat Drum",      R::Sixteenth, "0 . 0 . . . . . . . . . . . . ." },
        { "Battle Drums", "Charge Drums",        R::Sixteenth, "0 0 7 0 0 7 0 7 0 0 7 0 7 7 7 7" },
        { "Battle Drums", "Boss Battle Drums",   R::Sixteenth, "0 . 7 . 0 0 7 . 0 . 7 . 0 7 7 7" },
        { "Battle Drums", "Ambush Drums",        R::Sixteenth, "0 . . 0 . . 7 . . . 0 . . 7 . ." },
        // ---- Percussion
        { "Percussion", "Frame Drum Dance",   R::Sixteenth, "0 . 7 7 0 . 7 . 0 . 7 7 0 7 . 7" },
        { "Percussion", "Tambourine Jig",     R::EighthT, "7 . 7 7 . 7 7 . 7 7 7 7" },
        { "Percussion", "Bodhran Reel",       R::Sixteenth, "0 7 7 0 7 7 0 7 0 7 7 0 7 7 0 7" },
        { "Percussion", "Castanet Flourish",  R::Sixteenth, "7 . 7 7 . 7 . 7 7 . 7 7 7 . 7 ." },
        { "Percussion", "Gong Hits",          R::Eighth, "0 _ _ _ _ _ _ _" },
        { "Percussion", "Anvil Forge",        R::Eighth, "7 . 7 . 7 7 7 ." },
        { "Percussion", "Timpani Roll",       R::Sixteenth, "0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0" },
        { "Percussion", "Timpani Fifths",     R::Eighth, "0 . -3 . 0 . -3 ." },
        { "Percussion", "Cymbal Swells",      R::Eighth, "0 _ _ _ _ _ _ _" },
        { "Percussion", "Processional Drums", R::Sixteenth, "0 . . 0 0 . . . 0 . . 0 4 . 4 ." },
#define CP_BASS_V5
#include "LinePresetsV5.inc"
#undef CP_BASS_V5
#define CP_BASS_V9
#include "LinePresetsV9.inc"
#undef CP_BASS_V9
#define CP_BASS_V11
#include "LinePresetsV11.inc"
#undef CP_BASS_V11
    }; movedToDrums (v, true); regroupByCategory (v); return v; }();
    return b;
}

#include "CounterPresets.inc"

// ---------------------------------------------------------------------------
static std::vector<std::string> lineTokens (const char* steps)
{
    std::vector<std::string> t;
    std::istringstream is (steps);
    std::string s;
    while (is >> s) if (s != "|") t.push_back (s);
    return t;
}

int linePresetBars (const LinePreset& p, TimeSig ts)
{
    const int perBar = stepsPerBar (ts, p.rate);
    const int n = (int) lineTokens (p.steps).size();
    return std::clamp ((n + perBar - 1) / perBar, 1, kMaxBars);
}

Pattern makeLinePattern (const LinePreset& p, TimeSig ts, int bars, int rowOffset, int numRows)
{
    auto tokens = lineTokens (p.steps);
    Pattern pat;
    if (tokens.empty()) return pat;
    const int perBar = stepsPerBar (ts, p.rate);
    const int total = perBar * std::clamp (bars, 1, kMaxBars);
    std::vector<size_t> last;
    for (int s = 0; s < total; ++s)
    {
        auto& tok = tokens[(size_t) s % tokens.size()];
        if (tok == ".") { last.clear(); continue; }
        if (tok == "_")
        {
            // a tie at the start of a repeat has nothing to extend
            for (auto i : last) pat.notes[i].length += 1;
            continue;
        }
        last.clear();
        std::istringstream rs (tok);
        std::string r;
        while (std::getline (rs, r, '+'))
        {
            SeqNote n;
            n.start = s;
            n.length = 1;
            n.row = std::clamp (std::stoi (r) + rowOffset, 0, numRows - 1);
            n.velocity = (s % perBar == 0) ? 0.92f : (s % 2 == 0 ? 0.8f : 0.7f);
            last.push_back (pat.notes.size());
            pat.notes.push_back (n);
        }
    }
    pat.sortByTime();
    return pat;
}

Pattern generateMelody (std::mt19937& rng, TimeSig ts, Rate rate, int bars)
{
    std::uniform_real_distribution<float> u (0.f, 1.f);
    const int perBar = stepsPerBar (ts, rate);
    const int total = perBar * std::clamp (bars, 1, kMaxBars);
    const int beat = std::max (1, perBar / std::max (1, ts.num));
    static const int chordTones[] = { 0, 2, 4, 7 };
    int deg = chordTones[(int) (u (rng) * 3.99f)];
    Pattern p;
    int pendingLeap = 0;
    for (int s = 0; s < total; )
    {
        const bool phraseEnd = (s % (perBar * 2)) >= perBar * 2 - beat * 2;
        const bool strong = s % beat == 0;
        // note length: mostly a beat or half beat, long notes at phrase ends
        int len = phraseEnd ? std::min (total - s, beat * 2)
                            : (u (rng) < 0.55f ? std::max (1, beat / 2) : beat);
        if (len <= 0) len = 1;
        if (! strong && u (rng) < 0.12f) { s += len; continue; }   // breath
        if (pendingLeap != 0) { deg -= pendingLeap > 0 ? 1 : -1; pendingLeap = 0; }  // leaps resolve by step
        else if (u (rng) < 0.18f) { int leap = u (rng) < 0.5f ? 3 : -3; deg += leap; pendingLeap = leap; }
        else deg += u (rng) < 0.5f ? 1 : -1;
        deg = std::clamp (deg, -3, 11);
        if (phraseEnd || s % perBar == 0)
        {
            // land on the nearest chord tone
            int best = deg, bd = 99;
            for (int c : { -3, 0, 2, 4, 7, 9, 11 }) if (std::abs (c - deg) < bd) { bd = std::abs (c - deg); best = c; }
            deg = best;
        }
        SeqNote n;
        n.start = s;
        n.length = len;
        n.row = std::clamp (deg + kMelodyRowOffset, 0, kMelodyRows - 1);
        n.velocity = strong ? 0.9f : 0.74f;
        p.notes.push_back (n);
        s += len;
    }
    p.sortByTime();
    { Pattern shaped = p; shapePhrase (shaped, rng, ts, rate, bars, PhraseKind::Line); return shaped; }
}

Pattern generateBass (std::mt19937& rng, TimeSig ts, Rate rate, int bars)
{
    std::uniform_real_distribution<float> u (0.f, 1.f);
    const int perBar = stepsPerBar (ts, rate);
    const int beat = std::max (1, perBar / std::max (1, ts.num));
    // pick one feel for the whole line
    int feel = (int) (u (rng) * 4.99f);   // 0 sustained, 1 root-fifth, 2 pulse, 3 walking, 4 gallop
    if (feel == 4 && beat < 4) feel = 2;   // a gallop needs 16th steps
    Pattern bar;
    auto add = [&] (int s, int len, int deg, float vel)
    {
        if (s >= perBar) return;
        SeqNote n; n.start = s; n.length = std::max (1, std::min (len, perBar - s));
        n.row = std::clamp (deg + kBassRowOffset, 0, kBassRows - 1); n.velocity = vel;
        bar.notes.push_back (n);
    };
    switch (feel)
    {
        case 0: add (0, perBar, 0, 0.9f); break;
        case 1: add (0, perBar / 2, 0, 0.9f); add (perBar / 2, perBar / 2, u (rng) < 0.5f ? 4 : -3, 0.8f); break;
        case 2: for (int s = 0; s < perBar; s += std::max (1, beat / 2)) add (s, std::max (1, beat / 2), (s == perBar - beat / 2 && u (rng) < 0.5f) ? 4 : 0, s % beat == 0 ? 0.88f : 0.7f); break;
        case 3: { static const int walk[][4] = { { 0, 2, 4, 5 }, { 0, 4, 7, 4 }, { 0, 1, 2, 4 }, { 0, -3, -2, -1 } };
                  int w = (int) (u (rng) * 3.99f);
                  for (int i = 0; i < ts.num && i < 4; ++i) add (i * beat, beat, walk[w][i], i == 0 ? 0.9f : 0.76f);
                  break; }
        default: for (int s = 0; s < perBar; s += beat)
                 { int q = std::max (1, beat / 4); add (s, q * 2, 0, 0.9f); add (s + q * 2, q, 0, 0.7f); add (s + q * 3, q, 0, 0.72f); }
                 break;
    }
    Pattern out;
    for (int b = 0; b < std::clamp (bars, 1, kMaxBars); ++b)
        for (auto n : bar.notes) { n.start += b * perBar; out.notes.push_back (n); }
    out.sortByTime();
    { Pattern shaped = out; shapePhrase (shaped, rng, ts, rate, bars, PhraseKind::Bass); return shaped; }
}
Pattern generateCounter (std::mt19937& rng, TimeSig ts, Rate rate, int bars)
{
    // half and whole notes moving by step, a pickup run into some bars, phrase ends on a chord tone
    std::uniform_real_distribution<float> u (0.f, 1.f);
    const int perBar = stepsPerBar (ts, rate);
    const int total = perBar * std::clamp (bars, 1, kMaxBars);
    const int beat = std::max (1, perBar / std::max (1, ts.num));
    int deg = u (rng) < 0.5f ? 2 : 4;
    int dir = u (rng) < 0.5f ? -1 : 1;
    Pattern p;
    for (int s = 0; s < total; )
    {
        const int inBar = s % perBar;
        int len = inBar == 0 ? (u (rng) < 0.5f ? perBar : perBar / 2) : perBar - inBar;
        len = std::max (1, std::min (len, total - s));
        const bool run = inBar + len == perBar && len >= beat * 2 && u (rng) < 0.3f;
        if (run) len -= beat;   // leave a beat for a short run into the next bar
        SeqNote n; n.start = s; n.length = len; n.velocity = inBar == 0 ? 0.82f : 0.72f;
        n.row = std::clamp (deg + kCounterRowOffset, 0, kCounterRows - 1);
        p.notes.push_back (n);
        s += len;
        if (run)
        {
            const int k = std::max (1, beat / 2);
            for (int i = 0; i < beat / k && s < total; ++i, s += k)
            {
                deg += dir;
                SeqNote r; r.start = s; r.length = k; r.velocity = 0.66f;
                r.row = std::clamp (deg + kCounterRowOffset, 0, kCounterRows - 1);
                p.notes.push_back (r);
            }
        }
        deg += dir * (u (rng) < 0.7f ? 1 : 2);
        if (deg > 7 || deg < -2 || u (rng) < 0.2f) dir = -dir;
        deg = std::clamp (deg, -3, 9);
        if (s % (perBar * 2) == 0 || s >= total - perBar)
        {
            int best = deg, bd = 99;
            for (int c : { -3, 0, 2, 4, 7, 9 }) if (std::abs (c - deg) < bd) { bd = std::abs (c - deg); best = c; }
            deg = best;
        }
    }
    p.sortByTime();
    { Pattern shaped = p; shapePhrase (shaped, rng, ts, rate, bars, PhraseKind::Line); return shaped; }
}
} // namespace cp
