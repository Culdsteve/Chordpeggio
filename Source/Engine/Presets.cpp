#include "Presets.h"
#include <sstream>
#include <algorithm>
#include <cmath>
#include <map>
#include <deque>

namespace cp
{
// ---------------------------------------------------------------------------
// Arp library. Rows are chord-tone indices (0 = lowest held/chord note, rising through the
// chord and on into higher octaves); with Arp Mode = Scale Steps they are scale steps instead.
const std::vector<ArpPreset>& arpPresets()
{
    using R = Rate;
    static const std::vector<ArpPreset> p = [] { std::vector<ArpPreset> v = {
        // ---- Harp & Lyre
        { "Harp & Lyre", "Harp Glissando Up",    R::SixteenthT, "0 1 2 3 4 5 6 7 8 9 10 11 0 1 2 3 4 5 6 7 8 9 10 11" },
        { "Harp & Lyre", "Harp Glissando Down",  R::SixteenthT, "11 10 9 8 7 6 5 4 3 2 1 0 11 10 9 8 7 6 5 4 3 2 1 0" },
        { "Harp & Lyre", "Harp Rise & Fall",     R::SixteenthT, "0 1 2 3 4 5 6 7 8 9 10 11 10 9 8 7 6 5 4 3 2 1 0 1" },
        { "Harp & Lyre", "Lyre Rolled Chords",   R::ThirtySecond, "0 1 2 3 4 5 - - - - - - - - - - 1 2 3 4 5 6 - - - - - - - - - -" },
        { "Harp & Lyre", "Harp Waves",           R::Sixteenth,  "0 2 4 6 5 3 1 3 5 7 6 4 2 4 6 8" },
        { "Harp & Lyre", "Angel Harp",           R::SixteenthT, "0 3 6 9 6 3 1 4 7 10 7 4 2 5 8 11 8 5 1 4 7 10 7 4" },
        { "Harp & Lyre", "Harp Cascade",         R::Sixteenth,  "11 10 9 8 10 9 8 7 9 8 7 6 8 7 6 5" },
        { "Harp & Lyre", "Fountain Spray",       R::SixteenthT, "0 1 2 3 4 5 6 5 4 3 2 1 3 4 5 6 7 8 9 8 7 6 5 4" },
        { "Harp & Lyre", "Harp Pedal Bass",      R::Sixteenth,  "0 4 5 6 0 4 5 6 0 4 5 7 0 4 6 7" },
        { "Harp & Lyre", "Lullaby Harp",         R::Eighth,     "0 2 4 3 1 3 5 4" },
        // ---- Lute & Bard
        { "Lute & Bard", "Lute Fingerpicking",   R::Sixteenth,  "0 4 2 5 3 4 2 4 0 4 2 5 3 4 2 4" },
        { "Lute & Bard", "Lute Thumb Pattern",   R::Sixteenth,  "0 3 4 3 1 3 4 3 0 3 4 3 1 3 5 3" },
        { "Lute & Bard", "Minstrel Walk",        R::Eighth,     "0 1 2 3 4 3 2 1" },
        { "Lute & Bard", "Troubadour",           R::Sixteenth,  "0 . 2 3 4 . 3 2 1 . 3 4 5 . 4 3" },
        { "Lute & Bard", "Lute Strum",           R::ThirtySecond, "0 1 2 3 - - - - . . . . 1 2 3 4 - - - - . . . . 0 1 2 3 - - . ." },
        { "Lute & Bard", "Tavern Song",          R::Eighth,     "0 2 4 2 1 3 5 3" },
        { "Lute & Bard", "Campfire Tale",        R::EighthT,    "0 2 4 2 0 2 1 3 5 3 1 3" },
        { "Lute & Bard", "Courtly Love",         R::Sixteenth,  "4 3 2 3 4 5 4 3 2 1 0 1 2 3 4 -" },
        { "Lute & Bard", "Wandering Bard",       R::Sixteenth,  "0 2 4 - 3 2 1 - 2 4 6 - 5 4 3 -" },
        { "Lute & Bard", "Lute Pinch",           R::Sixteenth,  "0+4 . 2 3 1+4 . 2 3 0+5 . 2 3 1+4 . 3 2" },
        // ---- Strings Ostinato
        { "Strings Ostinato", "Epic Ostinato 3-3-2", R::Sixteenth, "0 0 0 1 1 1 2 2 0 0 0 1 1 1 3 3" },
        { "Strings Ostinato", "Spiccato Drive",  R::Sixteenth,  "0 0 3 0 0 3 0 3 0 0 3 0 0 4 0 4" },
        { "Strings Ostinato", "Tremolo Rise",    R::ThirtySecond, "0 0 0 0 1 1 1 1 2 2 2 2 3 3 3 3 4 4 4 4 5 5 5 5 6 6 6 6 7 7 7 7" },
        { "Strings Ostinato", "Cello Pulse",     R::Eighth,     "0 0 0 0 0 0 1 1" },
        { "Strings Ostinato", "Viola Motor",     R::Sixteenth,  "0 1 2 1 0 1 2 1 0 1 3 1 0 1 3 1" },
        { "Strings Ostinato", "Galloping Strings", R::Sixteenth, "0 . 0 0 0 . 0 0 1 . 1 1 2 . 2 2" },
        { "Strings Ostinato", "Violin Runs",     R::ThirtySecond, "0 1 2 3 4 5 6 7 8 9 10 11 . . . . 11 10 9 8 7 6 5 4 3 2 1 0 . . . ." },
        { "Strings Ostinato", "Pizzicato Steps", R::Eighth,     "0 . 2 4 . 2 3 1" },
        { "Strings Ostinato", "Minimal Strings", R::Eighth,     "0 3 1 3 0 3 2 3" },
        { "Strings Ostinato", "Swelling Octaves", R::Quarter,   "0+3 3+6 0+3 2+5" },
        // ---- Battle & Boss
        { "Battle & Boss", "Battle Charge",      R::Sixteenth,  "0 0 0 3 0 0 0 3 0 0 0 4 0 0 4 5" },
        { "Battle & Boss", "Boss Ostinato",      R::Sixteenth,  "0 0 1 0 0 2 0 0 3 0 0 2 0 1 0 2" },
        { "Battle & Boss", "War Drums",          R::Sixteenth,  "0+3 . . 0+3 . . 0+3 . 0+3 . . 0+3 . . 0+3 0+3" },
        { "Battle & Boss", "Dragon Fire",        R::ThirtySecond, "0 1 2 3 4 5 6 7 6 5 4 3 2 1 0 1 0 1 2 3 4 5 6 7 8 9 10 11 10 9 8 7" },
        { "Battle & Boss", "Clash of Steel",     R::Sixteenth,  "0 3 0 4 0 5 0 4 0 3 0 4 0 6 0 7" },
        { "Battle & Boss", "Siege Engine",       R::Eighth,     "0 0 . 0 1 1 . 2" },
        { "Battle & Boss", "Final Stand",        R::SixteenthT, "0 0 0 1 1 1 2 2 2 3 3 3 4 4 4 3 3 3 2 2 2 1 1 1" },
        { "Battle & Boss", "Doom March",         R::Sixteenth,  "0 - - 0 - - 0 - 1 - - 1 - - 2 -" },
        { "Battle & Boss", "Berserker",          R::ThirtySecond, "0 0 3 0 0 3 0 3 0 0 4 0 0 4 0 4 1 1 4 1 1 4 1 4 0 0 3 0 0 3 5 3" },
        { "Battle & Boss", "Sword Duel",         R::Sixteenth,  "0 4 3 4 0 4 3 4 1 5 4 5 1 5 4 5" },
        { "Battle & Boss", "Demon Lord",         R::Sixteenth,  "0 1 0 2 0 1 0 3 0 1 0 2 3 2 1 0" },
        // ---- Celesta & Music Box
        { "Celesta & Music Box", "Music Box",    R::Sixteenth,  "4 . 6 . 5 . 7 . 4 . 6 . 3 . 5 ." },
        { "Celesta & Music Box", "Twinkling Celesta", R::Sixteenth, "6 7 8 7 6 5 6 7 8 9 8 7 6 5 4 5" },
        { "Celesta & Music Box", "Snow Globe",   R::Eighth,     "3 5 7 9 8 6 4 2" },
        { "Celesta & Music Box", "Clockwork Toy", R::Sixteenth, "3 5 4 5 3 5 4 5 3 6 5 6 3 6 5 6" },
        { "Celesta & Music Box", "Glockenspiel Sparkle", R::Sixteenth, "9 . 7 . 8 . 6 . 10 . 8 . 7 . 5 ." },
        { "Celesta & Music Box", "Fairy Dust",   R::ThirtySecond, "11 10 9 8 7 6 5 4 . . . . . . . . 9 8 7 6 5 4 3 2 . . . . . . . ." },
        { "Celesta & Music Box", "Lullaby Box",  R::EighthT,    "3 5 7 5 3 5 4 6 8 6 4 6" },
        { "Celesta & Music Box", "Starlight",    R::Sixteenth,  "6 . . 9 . . 7 . 8 . . 10 . . 7 ." },
        { "Celesta & Music Box", "Wind-Up Waltz", R::Eighth,    "0 4 5 4 1 4 5 4" },
        { "Celesta & Music Box", "Crystal Chimes", R::Sixteenth, "7 9 11 9 7 9 11 9 6 8 10 8 6 8 10 8" },
        // ---- Medieval Dances
        { "Medieval Dances", "Jig",              R::EighthT,    "0 1 2 3 2 1 0 2 4 3 2 1" },
        { "Medieval Dances", "Reel",             R::Sixteenth,  "0 2 4 2 5 4 2 4 3 1 3 5 4 2 0 2" },
        { "Medieval Dances", "Estampie",         R::EighthT,    "0 - 2 4 - 2 3 - 1 2 - 0" },
        { "Medieval Dances", "Saltarello",       R::EighthT,    "0 . 2 3 . 2 4 . 3 2 . 1" },
        { "Medieval Dances", "Branle",           R::Eighth,     "0 0 2 2 3 2 1 ." },
        { "Medieval Dances", "Pavane",           R::Eighth,     "0 - 2 - 1 - 3 -" },
        { "Medieval Dances", "Galliard",         R::EighthT,    "0 2 4 3 - 1 2 4 5 4 - 2" },
        { "Medieval Dances", "Maypole Dance",    R::Sixteenth,  "0 2 4 5 4 2 0 2 1 3 5 6 5 3 1 3" },
        { "Medieval Dances", "Tarantella",       R::SixteenthT, "0 2 4 2 0 2 1 3 5 3 1 3 2 4 6 4 2 4 1 3 5 3 1 3" },
        { "Medieval Dances", "Morris Step",      R::Eighth,     "0 2 0 4 0 2 3 1" },
        // ---- Brass & Fanfare
        { "Brass & Fanfare", "Royal Fanfare",    R::SixteenthT, "0 0 0 2 . . 2 2 2 4 . . 4 4 4 6 - - 6 - - . . ." },
        { "Brass & Fanfare", "Horn Call",        R::Eighth,     "0 - 2 4 - - 3 ." },
        { "Brass & Fanfare", "Trumpet Herald",   R::Sixteenth,  "0 . 0 0 2 - - - 2 . 2 2 4 - - -" },
        { "Brass & Fanfare", "Victory",          R::SixteenthT, "0 0 0 3 - - - - - 2 - - 3 - - - - - . . . . . ." },
        { "Brass & Fanfare", "Knight's Call",    R::Eighth,     "0 2 4 - 3 4 5 -" },
        { "Brass & Fanfare", "Triplet Fanfare",  R::EighthT,    "0 0 0 2 - - 1 1 1 3 - -" },
        { "Brass & Fanfare", "Brass Swell",      R::Quarter,    "0+2 - 1+3 -" },
        { "Brass & Fanfare", "Coronation",       R::Eighth,     "0+2 . 0+2 1+3 2+4 - - ." },
        { "Brass & Fanfare", "Hunting Horns",    R::EighthT,    "0 - 1 2 - 1 0 - 1 2 - -" },
        { "Brass & Fanfare", "Heraldic Rise",    R::Sixteenth,  "0 - 1 - 2 - 3 - 4 - 5 - 6 - - -" },
        // ---- Choir & Chant
        { "Choir & Chant", "Monastery Chant",    R::Eighth,     "0 - 1 - 0 - 2 -" },
        { "Choir & Chant", "Gregorian Line",     R::Eighth,     "0 1 2 1 2 3 2 1" },
        { "Choir & Chant", "Choir Swell",        R::Quarter,    "0+1+2 - 1+2+3 -" },
        { "Choir & Chant", "Angelic Voices",     R::Eighth,     "4 - 5 - 6 - 5 -" },
        { "Choir & Chant", "Cathedral Echo",     R::Sixteenth,  "0 . . . 2 . . . 4 . . . 3 . . ." },
        { "Choir & Chant", "Plainsong",          R::Quarter,    "0 1 2 1" },
        { "Choir & Chant", "Choral Stack",       R::Eighth,     "0+2 - 1+3 - 2+4 - 1+3 -" },
        { "Choir & Chant", "Hymn",               R::Quarter,    "0+2+4 1+3+5 0+2+4 2+4+6" },
        { "Choir & Chant", "Requiem",            R::Eighth,     "0 - - 1 0 - - 2" },
        { "Choir & Chant", "Pilgrim's Chant",    R::Eighth,     "0 0 1 1 2 1 0 -" },
        // ---- Elven & Mystic
        { "Elven & Mystic", "Elven Shimmer",     R::SixteenthT, "0 3 6 9 3 6 9 11 6 9 11 9 6 3 6 9 3 6 3 0 3 6 9 6" },
        { "Elven & Mystic", "Moonlit Glade",     R::Sixteenth,  "0 4 7 4 1 5 8 5 2 6 9 6 1 5 8 5" },
        { "Elven & Mystic", "Ancient Ruins",     R::Eighth,     "0 3 1 4 2 5 3 1" },
        { "Elven & Mystic", "Enchanted Forest",  R::Sixteenth,  "0 2 5 2 1 3 6 3 0 2 5 2 4 6 9 6" },
        { "Elven & Mystic", "Spellcasting",      R::ThirtySecond, "0 2 4 6 8 10 8 6 4 2 0 2 4 6 8 10 11 9 7 5 3 1 3 5 7 9 11 9 7 5 3 1" },
        { "Elven & Mystic", "Mana Flow",         R::SixteenthT, "0 1 2 1 2 3 2 3 4 3 4 5 4 5 6 5 6 7 6 5 4 3 2 1" },
        { "Elven & Mystic", "Arcane Tower",      R::Sixteenth,  "0 6 1 7 2 8 3 9 2 8 1 7 0 6 1 7" },
        { "Elven & Mystic", "Sacred Spring",     R::Eighth,     "0 2 4 6 7 5 3 1" },
        { "Elven & Mystic", "Floating Isles",    R::Eighth,     "3 . 6 . 4 . 7 ." },
        { "Elven & Mystic", "Faerie Ring",       R::SixteenthT, "0 2 4 6 4 2 1 3 5 7 5 3 2 4 6 8 6 4 1 3 5 7 5 3" },
        // ---- Dark & Dungeon
        { "Dark & Dungeon", "Dungeon Crawl",     R::Eighth,     "0 . 0 1 . 0 2 ." },
        { "Dark & Dungeon", "Haunted Crypt",     R::Sixteenth,  "0 . . 1 . . 0 . . 2 . . 1 . . ." },
        { "Dark & Dungeon", "Shadow Creep",      R::Eighth,     "0 1 0 2 0 1 0 3" },
        { "Dark & Dungeon", "Necromancer",       R::SixteenthT, "0 1 2 0 1 2 1 2 3 1 2 3 0 1 2 0 1 2 2 3 4 2 3 4" },
        { "Dark & Dungeon", "Cursed Bells",      R::Quarter,    "0+3 . 1+4 ." },
        { "Dark & Dungeon", "Into the Abyss",    R::Eighth,     "3 2 1 0 3 2 1 0" },
        { "Dark & Dungeon", "Ghost Waltz",       R::Eighth,     "0 3 4 0 3 4 1 3" },
        { "Dark & Dungeon", "Spider Lair",       R::ThirtySecond, "0 1 0 1 0 1 0 1 . . . . . . . . 2 1 2 1 2 1 2 1 . . . . . . . ." },
        { "Dark & Dungeon", "Tomb Heartbeat",    R::Sixteenth,  "0 - 0 - . . . . 0 - 0 - . . 1 -" },
        { "Dark & Dungeon", "Witch's Brew",      R::SixteenthT, "0 2 1 3 2 4 3 5 4 3 2 1 0 2 1 3 2 4 5 4 3 2 1 0" },
        // ---- Overworld & Adventure
        { "Overworld & Adventure", "Overworld",  R::Sixteenth,  "0 2 4 7 4 2 0 2 1 3 5 8 5 3 1 3" },
        { "Overworld & Adventure", "Journey Begins", R::Eighth, "0 2 4 6 5 4 2 3" },
        { "Overworld & Adventure", "Open Fields", R::Eighth,    "0 4 2 5 3 6 4 7" },
        { "Overworld & Adventure", "Hero's Path", R::Sixteenth, "0 - 2 4 7 - 6 4 5 - 3 1 2 - 4 -" },
        { "Overworld & Adventure", "Mountain Pass", R::Sixteenth, "0 1 2 3 4 5 6 7 7 6 5 4 3 2 1 0" },
        { "Overworld & Adventure", "Riding Forth", R::SixteenthT, "0 1 2 0 1 2 3 4 5 3 4 5 6 7 8 6 7 8 5 4 3 2 1 0" },
        { "Overworld & Adventure", "Kingdom Gates", R::Eighth,  "0+2 4 3 2 1+3 5 4 3" },
        { "Overworld & Adventure", "Quest Theme", R::Sixteenth, "0 2 4 2 3 5 7 5 4 6 8 6 5 4 3 2" },
        { "Overworld & Adventure", "Airship Voyage", R::Sixteenth, "0 3 5 7 5 3 1 4 6 8 6 4 2 5 7 9" },
        { "Overworld & Adventure", "Treasure Found", R::SixteenthT, "0 1 2 3 4 5 6 7 8 9 10 11 11 - - - - - - - . . . ." },
        // ---- Town & Village
        { "Town & Village", "Village Morning",   R::Eighth,     "0 2 1 3 2 4 3 1" },
        { "Town & Village", "Market Square",     R::Sixteenth,  "0 . 2 4 . 2 1 . 3 5 . 3 2 . 4 ." },
        { "Town & Village", "Bakery Bustle",     R::EighthT,    "0 1 2 1 0 2 3 2 1 3 4 3" },
        { "Town & Village", "Windmill",          R::Sixteenth,  "0 1 2 3 0 1 2 3 1 2 3 4 1 2 3 4" },
        { "Town & Village", "Shepherd's Pipe",   R::Eighth,     "4 5 4 3 2 3 4 -" },
        { "Town & Village", "Inn Fireside",      R::EighthT,    "0 . 2 1 . 3 2 . 4 3 . 1" },
        { "Town & Village", "Harvest Festival",  R::Sixteenth,  "0 2 4 5 4 2 0 . 1 3 5 6 5 3 1 ." },
        { "Town & Village", "Blacksmith",        R::Sixteenth,  "0 . 0 . 3 . . . 0 . 0 . 4 . . ." },
        { "Town & Village", "Cozy Cottage",      R::Eighth,     "0 2 4 2 1 3 4 3" },
        { "Town & Village", "Harvest Song",      R::Eighth,     "0 1 2 4 3 2 1 2" },
        // ---- Sea, Sky & Ice
        { "Sea, Sky & Ice", "Ocean Swell",       R::SixteenthT, "0 1 2 3 4 5 6 5 4 3 2 1 1 2 3 4 5 6 7 6 5 4 3 2" },
        { "Sea, Sky & Ice", "Sailing",           R::EighthT,    "0 2 4 3 1 3 0 2 4 5 3 1" },
        { "Sea, Sky & Ice", "Sky Kingdom",       R::Eighth,     "4 6 8 6 5 7 9 7" },
        { "Sea, Sky & Ice", "Tidal Pull",        R::Sixteenth,  "0 1 2 3 4 3 2 1 1 2 3 4 5 4 3 2" },
        { "Sea, Sky & Ice", "Wind Spirits",      R::ThirtySecond, "0 2 4 6 8 10 . . . . . . . . . . 1 3 5 7 9 11 . . . . . . . . . ." },
        { "Sea, Sky & Ice", "Seabirds",          R::Eighth,     "6 . 4 . 7 . 5 ." },
        { "Sea, Sky & Ice", "Drifting Clouds",   R::Quarter,    "0+4 1+5 2+6 1+5" },
        { "Sea, Sky & Ice", "Lighthouse",        R::Sixteenth,  "0 . . . 7 . . . 0 . . . 6 . . ." },
        { "Sea, Sky & Ice", "Frozen Lake",       R::Sixteenth,  "8 6 4 2 9 7 5 3 8 6 4 2 7 5 3 1" },
        { "Sea, Sky & Ice", "Ice Palace",        R::SixteenthT, "6 9 11 9 6 3 6 9 11 9 6 3 5 8 10 8 5 2 5 8 10 8 5 2" },
        // ---- Distant Lands
        { "Distant Lands", "Desert Caravan",     R::Eighth,     "0 1 0 3 2 1 0 ." },
        { "Distant Lands", "Oasis",              R::Sixteenth,  "0 1 2 1 0 1 3 2 0 1 2 1 0 4 3 2" },
        { "Distant Lands", "Snake Charmer",      R::Sixteenth,  "4 5 4 3 4 5 6 5 4 3 2 1 2 3 4 -" },
        { "Distant Lands", "Sandstorm",          R::ThirtySecond, "0 1 2 1 0 1 2 1 1 2 3 2 1 2 3 2 2 3 4 3 2 3 4 3 3 4 5 4 3 2 1 0" },
        { "Distant Lands", "Eastern Temple",     R::Eighth,     "0 2 3 4 6 4 3 2" },
        { "Distant Lands", "Cherry Blossom",     R::Eighth,     "4 3 2 0 2 3 4 -" },
        { "Distant Lands", "Silk Road",          R::EighthT,    "0 1 2 4 2 1 0 1 3 4 3 1" },
        { "Distant Lands", "Jade Pagoda",        R::Sixteenth,  "5 . 4 2 . 4 5 . 7 . 5 4 . 2 0 ." },
        // ---- Ambient & Cutscene (slow, sparse, long notes)
        { "Ambient & Cutscene", "Slow Bloom",        R::Eighth,     "0 - - - 2 - - - 4 - - - 7 - - -" },
        { "Ambient & Cutscene", "Distant Bells",     R::Quarter,    "4 - - . 6 - - ." },
        { "Ambient & Cutscene", "Cutscene Swell",    R::Quarter,    "0+2+4 - - - 1+3+5 - - -" },
        { "Ambient & Cutscene", "Drifting Motes",    R::Eighth,     "7 . . 4 . . 9 . 5 . . 8 . . 6 ." },
        { "Ambient & Cutscene", "Memory Echo",       R::Eighth,     "0 . 4 . 7 - - . 4 . 0 . 2 - - ." },
        { "Ambient & Cutscene", "Starfield",         R::Sixteenth,  "9 . . . . . 6 . . . 11 . . . . ." },
        { "Ambient & Cutscene", "Ancient Pulse",     R::Eighth,     "0 - - - - - - - 3 - - - - - - -" },
        { "Ambient & Cutscene", "Mist Rising",       R::Eighth,     "0 - 1 - 2 - 3 - 4 - 5 - 6 - - -" },
        { "Ambient & Cutscene", "Prologue",          R::Eighth,     "0 - - 4 - - 7 - 5 - - 2 - - 4 -" },
        { "Ambient & Cutscene", "Lonely Tower",      R::Eighth,     "4 - - - . . 3 - 2 - - - . . . ." },
        { "Ambient & Cutscene", "Dawn Breaks",       R::Quarter,    "0 1 2 3 4 5 6 7" },
        { "Ambient & Cutscene", "Tidepool",          R::EighthT,    "0 . 3 . 6 . 3 . 0 . 4 ." },
        // ---- Magic FX (one-shot gestures that loop once per bar)
        { "Magic FX", "Spell Glissando Up",          R::ThirtySecond, "0 1 2 3 4 5 6 7 8 9 10 11 - - - - . . . . . . . . . . . . . . . ." },
        { "Magic FX", "Sparkle Burst",               R::ThirtySecond, "11 9 10 8 11 7 9 . . . . . . . . . 10 8 11 9 7 . . . . . . . . . . ." },
        { "Magic FX", "Healing Cascade",             R::SixteenthT, "11 10 9 8 7 6 5 4 3 2 1 0 - - - - - - - - - - - -" },
        { "Magic FX", "Portal Spiral",               R::ThirtySecond, "0 3 6 9 1 4 7 10 2 5 8 11 1 4 7 10 0 3 6 9 1 4 7 10 2 5 8 11 1 4 7 10" },
        { "Magic FX", "Teleport Blips",              R::Sixteenth,  "11 . 0 . . 11 . 0 . . . . . . . ." },
        { "Magic FX", "Level Up",                    R::SixteenthT, "0 1 2 3 4 5 6 - - - - - . . . . . . . . . . . ." },
        { "Magic FX", "Treasure Chest",              R::SixteenthT, "0 2 4 6 8 10 11 - - - - - - - - - - - . . . . . ." },
        { "Magic FX", "Item Get",                    R::Sixteenth,  "3 4 5 6 - - - - . . . . . . . ." },
        { "Magic FX", "Frost Shards",                R::ThirtySecond, "9 . 11 . . 8 . 10 . . . . . . . . 7 . 11 . . 9 . . . . . . . . . ." },
        { "Magic FX", "Fire Burst",                  R::ThirtySecond, "0 0 1 1 2 2 3 3 4 4 5 5 6 6 7 7 - - - - . . . . . . . . . . . ." },
        { "Magic FX", "Thunder Roll",                R::ThirtySecond, "0 . 0 0 . 0 0 0 1 - - - - - - - - - - - - - - - . . . . . . . ." },
        { "Magic FX", "Curse Wobble",                R::Sixteenth,  "0 1 0 1 0 1 0 1 0 1 0 1 0 1 0 1" },
        { "Magic FX", "Summon Circle",               R::SixteenthT, "0 4 8 0 4 8 1 5 9 1 5 9 2 6 10 2 6 10 3 7 11 3 7 11" },
        { "Magic FX", "Wand Wave",                   R::ThirtySecond, "4 5 6 7 8 9 8 7 6 5 4 3 2 3 4 5 . . . . . . . . . . . . . . . ." },
        { "Magic FX", "Mana Surge",                  R::ThirtySecond, "0 2 4 6 8 10 11 11 - - - - - - - - . . . . . . . . . . . . . . . ." },
        { "Magic FX", "Lightning Bolt",              R::ThirtySecond, "11 0 11 0 11 0 . . . . . . . . . . . . . . . . . . . . . . . . . ." },
        { "Magic FX", "Shield Spell",                R::SixteenthT, "0 3 6 9 6 3 - - - - - - . . . . . . . . . . . ." },
        { "Magic FX", "Holy Smite",                  R::Sixteenth,  "11 - - - 7 - - - 4 - - - 0 - - -" },
        { "Magic FX", "Poison Cloud",                R::Sixteenth,  "0 1 0 1 0 1 0 1 - - - - . . . ." },
        { "Magic FX", "Soul Drain",                  R::SixteenthT, "11 10 9 8 7 6 5 4 3 2 1 0 - - - - - - . . . . . ." },
        { "Magic FX", "Resurrection",                R::SixteenthT, "0 1 2 3 4 5 6 7 8 9 10 11 - - - - - - - - - - - -" },
        { "Magic FX", "Arcane Missiles",             R::ThirtySecond, "6 . 8 . 10 . . . . . . . . . . . 7 . 9 . 11 . . . . . . . . . . ." },
        { "Magic FX", "Dark Portal",                 R::ThirtySecond, "11 8 5 2 10 7 4 1 9 6 3 0 . . . . 11 8 5 2 10 7 4 1 9 6 3 0 . . . ." },
        { "Magic FX", "Critical Hit",                R::Sixteenth,  "0+4+7 - . . . . . . . . . . . . . ." },
        // ---- Dungeon & Undead
        { "Dungeon & Undead", "Crypt Crawl",         R::Sixteenth,  "0 . 1 . 0 . 1 . 2 . 1 . 0 . . ." },
        { "Dungeon & Undead", "Bone Rattle",         R::ThirtySecond, "0 1 0 1 0 1 . . . . . . . . . . 2 1 2 1 2 1 . . . . . . . . . ." },
        { "Dungeon & Undead", "Skeleton Xylophone",  R::Sixteenth,  "0 2 1 3 2 4 3 5 4 . . . 0 . . ." },
        { "Dungeon & Undead", "Ghostly Arpeggio",    R::Eighth,     "6 . . 4 . . 2 . 5 . . 3 . . 1 ." },
        { "Dungeon & Undead", "Necro Ritual",        R::SixteenthT, "0 1 2 0 1 2 0 1 2 3 4 5 0 1 2 0 1 2 0 1 2 5 4 3" },
        { "Dungeon & Undead", "Tomb Bells",          R::Quarter,    "0 . 2 ." },
        { "Dungeon & Undead", "Haunted Halls",       R::Eighth,     "0 - 3 - 2 - 6 -" },
        { "Dungeon & Undead", "Vampire Toccata",     R::Sixteenth,  "6 5 6 4 6 3 6 2 6 1 6 0 3 2 1 0" },
        { "Dungeon & Undead", "Wraith Swirl",        R::ThirtySecond, "0 2 4 6 8 10 8 6 4 2 0 2 4 6 8 10 . . . . . . . . . . . . . . . ." },
        { "Dungeon & Undead", "Grave Digger",        R::Eighth,     "0 . 0 . 1 . 0 ." },
        { "Dungeon & Undead", "Lich Chimes",         R::Sixteenth,  "8 . . 6 . . 7 . . 5 . . 4 . . ." },
        { "Dungeon & Undead", "Cursed Lullaby",      R::Eighth,     "4 2 0 2 3 1 0 1" },
        // ---- Monster Lair
        { "Monster Lair", "Beast Stalking",          R::Eighth,     "0 . . 0 1 . . 0" },
        { "Monster Lair", "Spider Legs",             R::ThirtySecond, "0 1 2 3 2 1 0 1 2 3 2 1 0 1 2 3 4 3 2 1 0 1 2 3 2 1 0 1 . . . ." },
        { "Monster Lair", "Troll Bridge",            R::Eighth,     "0 0 . 1 0 0 . 2" },
        { "Monster Lair", "Dragon's Breath",         R::ThirtySecond, "0 0 0 0 1 1 1 1 2 2 2 2 3 3 3 3 4 4 4 4 5 5 5 5 6 6 6 6 7 7 7 7" },
        { "Monster Lair", "Goblin Chatter",          R::Sixteenth,  "3 4 3 2 . . 3 4 5 4 . . 2 1 0 ." },
        { "Monster Lair", "Ogre Stomp",              R::Quarter,    "0 0 1 0" },
        { "Monster Lair", "Wyvern Dive",             R::Sixteenth,  "11 9 7 5 3 1 0 . . . . . . . . ." },
        { "Monster Lair", "Kraken Rising",           R::Sixteenth,  "0 . 0 1 . 1 2 . 2 3 . 3 4 5 6 7" },
        // ---- Treasure & Loot
        { "Treasure & Loot", "Coin Shower",          R::ThirtySecond, "11 10 11 9 11 8 11 7 . . . . . . . . 10 9 10 8 10 7 10 6 . . . . . . . ." },
        { "Treasure & Loot", "Gem Twinkle",          R::Sixteenth,  "9 . 11 . . 10 . . 8 . 11 . . 9 . ." },
        { "Treasure & Loot", "Chest Opening",        R::SixteenthT, "0 1 2 3 4 5 6 7 8 9 10 11 - - - - - - . . . . . ." },
        { "Treasure & Loot", "Golden Hoard",         R::Sixteenth,  "0 4 8 4 1 5 9 5 2 6 10 6 3 7 11 7" },
        { "Treasure & Loot", "Secret Found",         R::Sixteenth,  "0 2 4 6 8 10 11 - - - - - . . . ." },
        { "Treasure & Loot", "Key Pickup",           R::Sixteenth,  "6 8 - - . . . . . . . . . . . ." },
        { "Treasure & Loot", "Rare Drop",            R::ThirtySecond, "5 6 7 8 9 10 11 - - - - - - - - - . . . . . . . . . . . . . . . ." },
        { "Treasure & Loot", "Merchant's Jingle",    R::Eighth,     "4 3 4 5 4 3 2 -" },
        // ---- Royal Court
        { "Royal Court", "Court Harpsichord",        R::Sixteenth,  "0 4 2 4 1 4 2 4 0 4 2 4 1 5 3 5" },
        { "Royal Court", "Royal Alberti",            R::Sixteenth,  "0 2 1 2 0 2 1 2 1 3 2 3 1 3 2 3" },
        { "Royal Court", "Fanfare Triplets",         R::SixteenthT, "0 0 0 3 - - 1 1 1 4 - - 2 2 2 5 - - 3 3 3 6 - -" },
        { "Royal Court", "Throne Room Cascade",      R::Sixteenth,  "7 6 5 4 6 5 4 3 5 4 3 2 4 3 2 1" },
        { "Royal Court", "Noble Minuet",             R::Eighth,     "0 2 4 2 3 1 2 0" },
        { "Royal Court", "Herald Calls",             R::Sixteenth,  "0 . 0 0 3 - - - 0 . 0 0 4 - - -" },
        { "Royal Court", "Ballroom Glide",           R::EighthT,    "0 2 4 7 4 2 1 3 5 8 5 3" },
        { "Royal Court", "Crown Jewels",             R::Sixteenth,  "4 6 8 6 5 7 9 7 6 8 10 8 7 9 11 9" },
        // ---- Battle Rhythms
        { "Battle Rhythms", "Shield Bash",           R::Sixteenth,  "0 0 . 0 0 . 0 0 3 3 . 3 3 . 4 4" },
        { "Battle Rhythms", "Spear Line",            R::Sixteenth,  "0 3 0 3 0 3 0 4 0 3 0 3 0 4 5 4" },
        { "Battle Rhythms", "Arrow Volley",          R::ThirtySecond, "0 1 2 3 4 5 6 7 . . . . . . . . 0 1 2 3 4 5 6 7 . . . . . . . ." },
        { "Battle Rhythms", "Warhorse Charge",       R::Sixteenth,  "0 . 0 0 1 . 1 1 2 . 2 2 3 . 4 5" },
        { "Battle Rhythms", "Clashing Blades",       R::Sixteenth,  "0 5 0 5 1 6 1 6 0 5 0 5 2 7 2 7" },
        { "Battle Rhythms", "Battle Cry",            R::Sixteenth,  "0 - - - 3 - 4 - 7 - - - - - - -" },
        { "Battle Rhythms", "Orc Warband",           R::Sixteenth,  "0 0 1 0 0 1 0 1 0 0 1 0 0 2 1 0" },
        { "Battle Rhythms", "Victory Charge",        R::SixteenthT, "0 1 2 3 4 5 6 5 4 3 4 5 6 7 8 9 10 11 10 9 8 9 10 11" },
        // ---- Battle Drums (play them with a drum sound, an octave or two down)
        { "Battle Drums", "Timpani Ensemble",        R::Sixteenth,  "0 . . 0 . . 0 . 0 . 0 . 3 . 3 3" },
        { "Battle Drums", "War Drum Charge",         R::Sixteenth,  "0 0 3 0 0 3 0 3 0 0 3 0 3 3 3 3" },
        { "Battle Drums", "Marching Snares",         R::Sixteenth,  "3 . 3 3 3 . 3 . 3 . 3 3 3 3 3 ." },
        { "Battle Drums", "Thunder Drums",           R::ThirtySecond, "0 0 0 0 0 0 0 0 . . . . . . . . 0 . 0 . 3 . 3 . 0 0 0 0 3 3 3 3" },
        { "Battle Drums", "Siege Hits",              R::Eighth,     "0 . . . 0 . 3 ." },
        { "Battle Drums", "Tribal Toms",             R::Sixteenth,  "0 . 1 . 2 . 1 . 0 . 2 . 3 . 2 ." },
        { "Battle Drums", "Drum Fill",               R::Sixteenth,  "0 1 2 3 0 1 2 3 3 2 1 0 3 3 3 3" },
        { "Battle Drums", "Army Approaches",         R::Sixteenth,  "0 . . . . . . . 0 . . . 0 . 0 ." },
        // ---- Percussion
        { "Percussion", "Frame Drum",                R::Sixteenth,  "0 . 3 3 0 . 3 . 0 . 3 3 0 3 . 3" },
        { "Percussion", "Tambourine Shake",          R::Sixteenth,  "3 3 3 3 3 . 3 3 3 3 3 3 3 . 3 ." },
        { "Percussion", "Anvil Chorus",              R::Eighth,     "3 . 3 . 3 3 3 ." },
        { "Percussion", "Gong Strike",               R::Quarter,    "0 - - -" },
        { "Percussion", "Bell Tower",                R::Eighth,     "0 2 4 3 0 2 4 3" },
        { "Percussion", "Woodblock Clock",           R::Eighth,     "3 5 3 5 3 5 3 5" },
        // ---- Dungeon Ambience
        { "Dungeon Ambience", "Echoing Drips",       R::Sixteenth,  "9 . . . . . . . . . 6 . . . . ." },
        { "Dungeon Ambience", "Torch Flicker",       R::ThirtySecond, "3 4 3 . . . . . . . . . . . . . 2 3 2 . . . . . . . . . . . . ." },
        { "Dungeon Ambience", "Distant Chains",      R::Eighth,     "0 . . . . 1 . ." },
        { "Dungeon Ambience", "Cavern Wind",         R::Eighth,     "0 - - - - - - - 1 - - - - - - -" },
        { "Dungeon Ambience", "Forgotten Shrine",    R::Quarter,    "0 - 4 -" },
        { "Dungeon Ambience", "Glowing Crystals",    R::Sixteenth,  "7 . . 9 . . 8 . . 10 . . 11 . . ." },
        { "Dungeon Ambience", "Underground River",   R::EighthT,    "0 1 2 1 0 1 2 1 0 1 3 1" },
        { "Dungeon Ambience", "Sealed Chamber",      R::Quarter,    "0+1 - - -" },
#include "ArpPresetsV5.inc"
#include "ArpPresetsV9.inc"
#include "ArpPresetsV11.inc"
    }; movedToDrums (v, false); regroupByCategory (v); return v; }();
    return p;
}

std::vector<std::string> arpPresetNames()
{
    std::vector<std::string> n;
    for (auto& p : arpPresets()) n.push_back (p.name);
    return n;
}

// ---------------------------------------------------------------------------
// Orchestral chord rhythms. (offset, length) are fractions of one chord slot.
const std::vector<ChordRhythm>& chordRhythms()
{
    static const std::vector<ChordRhythm> r = {
        { "Sustained",      { { 0.0, 1.0 } } },
        { "Half Swells",    { { 0.0, 0.5 }, { 0.5, 0.5 } } },
        { "Heroic March",   { { 0.0, 0.1875 }, { 0.1875, 0.0625 }, { 0.25, 0.25 }, { 0.5, 0.1875 }, { 0.6875, 0.0625 }, { 0.75, 0.25 } } },
        { "Battle Drums",   { { 0.0, 0.1875 }, { 0.1875, 0.1875 }, { 0.375, 0.125 }, { 0.5, 0.1875 }, { 0.6875, 0.1875 }, { 0.875, 0.125 } } },
        { "Fanfare",        { { 0.0, 0.0625 }, { 0.0625, 0.0625 }, { 0.125, 0.125 }, { 0.25, 0.75 } } },
        { "Gallop",         { { 0.0, 0.125 }, { 0.125, 0.0625 }, { 0.1875, 0.0625 }, { 0.25, 0.125 }, { 0.375, 0.0625 }, { 0.4375, 0.0625 },
                              { 0.5, 0.125 }, { 0.625, 0.0625 }, { 0.6875, 0.0625 }, { 0.75, 0.125 }, { 0.875, 0.0625 }, { 0.9375, 0.0625 } } },
        { "Waltz 1-2-3",    { { 0.0, 0.3125 }, { 0.375, 0.125 }, { 0.6875, 0.125 } } },
        { "Choir Breath",   { { 0.0, 0.875 } } },
        { "Tremolo Pulse",  { { 0, .0625 }, { .125, .0625 }, { .25, .0625 }, { .375, .0625 }, { .5, .0625 }, { .625, .0625 }, { .75, .0625 }, { .875, .0625 } } },
        { "Processional",   { { 0.0, 0.375 }, { 0.375, 0.125 }, { 0.5, 0.5 } } },
        { "Lament",         { { 0.0, 0.75 }, { 0.75, 0.25 } } },
        { "Ceremonial",     { { 0.0, 0.25 }, { 0.25, 0.25 }, { 0.5, 0.5 } } },
        { "Royal Dotted",   { { 0.0, 0.375 }, { 0.375, 0.125 }, { 0.5, 0.375 }, { 0.875, 0.125 } } },
        { "Ostinato Pulse", { { 0.0, 0.1875 }, { 0.25, 0.1875 }, { 0.5, 0.1875 }, { 0.75, 0.1875 } } },
        { "Anticipation",   { { 0.0, 0.5 }, { 0.5, 0.375 }, { 0.875, 0.125 } } },
        { "Heartbeat",      { { 0.0, 0.125 }, { 0.1875, 0.125 }, { 0.5, 0.125 }, { 0.6875, 0.125 } } },
    };
    return r;
}

// Scale indices (see Theory.cpp)
namespace sc { enum { Maj, Min, HMin, MMin, Dor, Phr, Lyd, Mix, Loc, MajPent, MinPent, PhrDom, HungMin, DblHarm, Whole, Jap }; }
// Rhythm indices
namespace rh { enum { Sus, Half, March, Drums, Fan, Gallop, Waltz, Breath, Trem, Proc, Lament, Cere, Royal, Ost, Antic, Heart }; }

const std::vector<ChordProgression>& chordProgressions()
{
    using namespace sc;
    using namespace rh;
    static const std::vector<ChordProgression> p = [] { std::vector<ChordProgression> v = {
        // ---- Heroic
        { "Heroic", "Hero's Dawn",            Maj, Half,   { 0, 3, 4, 0 } },
        { "Heroic", "Rise of the Champion",   Min, March,  { 0, 5, 2, 6 } },
        { "Heroic", "Banner Unfurled",        Mix, Half,   { 0, 6, 3, 0 } },
        { "Heroic", "Oath of Knights",        Maj, Proc,   { 0, 4, 5, 2, 3, 0, 3, 4 } },
        { "Heroic", "Legend Reborn",          Min, Half,   { 5, 6, 0, 0 } },
        { "Heroic", "Valiant Heart",          Maj, March,  { 0, 2, 3, 4 } },
        { "Heroic", "Shield Wall",            Min, Ost,    { 0, 6, 5, 6 } },
        { "Heroic", "Chosen One",             Lyd, Sus,    { 0, 1, 0, 1 } },
        { "Heroic", "Triumphant Return",      Maj, Royal,  { 3, 4, 0, 5, 3, 4, 0, 0 } },
        { "Heroic", "Epic Ascent",            Min, Half,   { 0, 2, 6, 3, 5, 2, 6, 6 } },
        // ---- Kingdom & Royal
        { "Kingdom & Royal", "Royal Court",           Maj, Royal, { 0, 3, 1, 4 } },
        { "Kingdom & Royal", "Coronation Hymn",       Maj, Cere,  { 0, 4, 5, 3, 0, 1, 4, 0 } },
        { "Kingdom & Royal", "Castle Halls",          Maj, Proc,  { 0, 5, 1, 4 } },
        { "Kingdom & Royal", "Throne Room",           Mix, Royal, { 0, 3, 6, 0 } },
        { "Kingdom & Royal", "Queen's Garden",        Lyd, Waltz, { 0, 1, 6, 0 } },
        { "Kingdom & Royal", "Kingdom Anthem",        Maj, Fan,   { 0, 3, 0, 4, 5, 3, 4, 0 } },
        { "Kingdom & Royal", "Noble Procession",      Maj, Proc,  { 0, 0, 3, 3, 4, 4, 0, 0 } },
        { "Kingdom & Royal", "Knighting Ceremony",    Maj, Cere,  { 3, 0, 1, 4 } },
        { "Kingdom & Royal", "Fallen Kingdom",        Min, Lament,{ 0, 5, 3, 4 } },
        { "Kingdom & Royal", "Imperial March",        HMin, March,{ 0, 0, 5, 4 } },
        // ---- Adventure & Overworld
        { "Adventure & Overworld", "World Map",            Maj, Half,  { 0, 4, 3, 0, 5, 3, 4, 4 } },
        { "Adventure & Overworld", "Across the Plains",    Mix, Half,  { 0, 6, 0, 3 } },
        { "Adventure & Overworld", "Horizon Calls",        Lyd, Sus,   { 0, 1, 2, 1 } },
        { "Adventure & Overworld", "Highland Wind",        Dor, Half,  { 0, 3, 0, 6 } },
        { "Adventure & Overworld", "Journey Onward",       Maj, March, { 0, 3, 5, 4 } },
        { "Adventure & Overworld", "Forest Trail",         Dor, Ost,   { 0, 1, 6, 0 } },
        { "Adventure & Overworld", "Mountain Crossing",    Min, Half,  { 0, 6, 5, 6, 0, 3, 4, 0 } },
        { "Adventure & Overworld", "Distant Shores",       Maj, Breath,{ 0, 2, 3, 0 } },
        { "Adventure & Overworld", "Wayfarer",             Mix, Antic, { 0, 4, 6, 3 } },
        { "Adventure & Overworld", "New Lands",            Lyd, Half,  { 0, 1, 4, 0, 6, 1, 0, 0 } },
        // ---- Battle
        { "Battle", "Clash of Armies",        Min,  Drums, { 0, 5, 6, 0 } },
        { "Battle", "Steel and Blood",        HMin, Drums, { 0, 3, 4, 0 } },
        { "Battle", "Siege of the Keep",      Phr,  Ost,   { 0, 1, 0, 6 } },
        { "Battle", "Cavalry Charge",         Min,  Gallop,{ 0, 6, 5, 4 } },
        { "Battle", "Skirmish",               Dor,  Drums, { 0, 6, 3, 6 } },
        { "Battle", "War Council",            Min,  March, { 0, 3, 5, 4 } },
        { "Battle", "Last Bastion",           HMin, Trem,  { 0, 5, 3, 4 } },
        { "Battle", "Blades in the Rain",     Min,  Ost,   { 0, 0, 5, 5, 3, 3, 4, 4 } },
        { "Battle", "Orc Horde",              Phr,  Drums, { 0, 1, 2, 1 } },
        { "Battle", "Rallying Cry",           Min,  Fan,   { 5, 6, 0, 0, 5, 6, 2, 4 } },
        // ---- Boss
        { "Boss", "Dragon Awakens",           HMin,    Trem,  { 0, 1, 4, 0 } },
        { "Boss", "Dark Lord's Throne",       Phr,     Drums, { 0, 1, 0, 1 } },
        { "Boss", "Final Battle",             HMin,    Drums, { 0, 5, 1, 4 } },
        { "Boss", "Eldritch Horror",          Loc,     Trem,  { 0, 4, 0, 1 } },
        { "Boss", "Demon Gate",               HungMin, Ost,   { 0, 3, 4, 0 } },
        { "Boss", "Tyrant",                   PhrDom,  Drums, { 0, 1, 6, 0 } },
        { "Boss", "Fallen God",               Min,     Half,  { 0, 5, 2, 4, 0, 5, 3, 4 } },
        { "Boss", "Chaos Incarnate",          HMin,    Trem,  { 0, 2, 5, 6 } },
        { "Boss", "Lich King",                HungMin, Lament,{ 0, 5, 3, 4 } },
        { "Boss", "Second Form",              Phr,     Gallop,{ 0, 6, 5, 1 } },
        // ---- Mystic & Elven
        { "Mystic & Elven", "Elven City",              Lyd,  Sus,   { 0, 1, 0, 4 } },
        { "Mystic & Elven", "Moonlit Grove",           Dor,  Breath,{ 0, 3, 2, 3 } },
        { "Mystic & Elven", "Starfall",                Lyd,  Half,  { 0, 1, 2, 6 } },
        { "Mystic & Elven", "Ancient Magic",           Min,  Sus,   { 0, 2, 5, 6 } },
        { "Mystic & Elven", "Spirit Realm",            Whole,Sus,   { 0, 1, 2, 1 } },
        { "Mystic & Elven", "Enchanted Lake",          Maj,  Waltz, { 0, 5, 2, 3 } },
        { "Mystic & Elven", "Sacred Grove",            Mix,  Breath,{ 0, 4, 6, 0 } },
        { "Mystic & Elven", "Celestial Gate",          Lyd,  Sus,   { 0, 4, 1, 5 } },
        { "Mystic & Elven", "Druid Circle",            Dor,  Proc,  { 0, 6, 3, 0 } },
        { "Mystic & Elven", "Twilight Spell",          MMin, Sus,   { 0, 3, 1, 4 } },
        // ---- Dark & Dungeon
        { "Dark & Dungeon", "Dungeon Depths",          Phr,  Heart, { 0, 1, 0, 1 } },
        { "Dark & Dungeon", "Haunted Crypt",           HMin, Lament,{ 0, 5, 0, 4 } },
        { "Dark & Dungeon", "Catacombs",               Loc,  Sus,   { 0, 1, 0, 3 } },
        { "Dark & Dungeon", "Shadow Keep",             Min,  Heart, { 0, 5, 3, 0 } },
        { "Dark & Dungeon", "Cursed Swamp",            Phr,  Breath,{ 0, 6, 1, 0 } },
        { "Dark & Dungeon", "Vampire Castle",          HMin, Waltz, { 0, 3, 4, 0, 5, 1, 4, 4 } },
        { "Dark & Dungeon", "Forbidden Library",       HungMin, Sus,{ 0, 1, 3, 0 } },
        { "Dark & Dungeon", "Goblin Tunnels",          Phr,  Ost,   { 0, 1, 2, 1 } },
        { "Dark & Dungeon", "Bone Throne",             Min,  Proc,  { 0, 3, 5, 4 } },
        { "Dark & Dungeon", "Abyssal Descent",         Min,  Sus,   { 0, 6, 5, 4, 3, 2, 1, 0 } },
        // ---- Sorrow & Lament
        { "Sorrow & Lament", "Fallen Hero",            Min,  Lament,{ 0, 3, 5, 4 } },
        { "Sorrow & Lament", "Requiem",                Min,  Sus,   { 0, 5, 3, 0 } },
        { "Sorrow & Lament", "Farewell",               Maj,  Lament,{ 0, 2, 5, 3, 1, 4, 0, 0 } },
        { "Sorrow & Lament", "Ashes of the Village",   Dor,  Breath,{ 0, 3, 6, 0 } },
        { "Sorrow & Lament", "Lost Love",              Min,  Half,  { 0, 5, 2, 6 } },
        { "Sorrow & Lament", "Funeral Procession",     HMin, Proc,  { 0, 3, 0, 4 } },
        { "Sorrow & Lament", "Memories",               Maj,  Waltz, { 3, 4, 2, 5 } },
        { "Sorrow & Lament", "Ruined Temple",          Min,  Sus,   { 0, 2, 3, 0 } },
        { "Sorrow & Lament", "Weeping Willow",         MMin, Lament,{ 0, 3, 0, 4 } },
        { "Sorrow & Lament", "Last Goodbye",           Min,  Breath,{ 5, 3, 0, 4 } },
        // ---- Medieval & Modal
        { "Medieval & Modal", "Dorian Dance",          Dor,  Waltz, { 0, 3, 0, 3 } },
        { "Medieval & Modal", "Mixolydian Feast",      Mix,  Ost,   { 0, 6, 0, 6 } },
        { "Medieval & Modal", "Phrygian Monks",        Phr,  Sus,   { 0, 1, 6, 0 } },
        { "Medieval & Modal", "Abbey Bells",           Maj,  Cere,  { 0, 3, 0, 4 } },
        { "Medieval & Modal", "Minstrel's Lay",        Dor,  Half,  { 0, 6, 0, 4 } },
        { "Medieval & Modal", "Greensleeve Hills",     Min,  Waltz, { 0, 2, 6, 4, 0, 2, 4, 4 } },
        { "Medieval & Modal", "Tavern Round",          Mix,  Ost,   { 0, 3, 6, 0 } },
        { "Medieval & Modal", "Folia",                 Min,  Royal, { 0, 4, 0, 6, 2, 6, 0, 4 } },
        { "Medieval & Modal", "Romanesca",             Maj,  Half,  { 2, 6, 0, 4, 2, 6, 0, 4 } },
        { "Medieval & Modal", "Passamezzo",            Min,  Half,  { 0, 6, 0, 4, 2, 6, 0, 4 } },
        { "Medieval & Modal", "Drone & Fifth",         Dor,  Sus,   { 0, 0, 4, 0 } },
        { "Medieval & Modal", "Pilgrim Road",          Dor,  Proc,  { 0, 1, 2, 1 } },
        // ---- Distant Lands
        { "Distant Lands", "Desert Kingdom",           PhrDom, Ost,  { 0, 1, 0, 6 } },
        { "Distant Lands", "Sultan's Palace",          DblHarm, Royal,{ 0, 1, 0, 4 } },
        { "Distant Lands", "Sand Temple",              PhrDom, Sus,  { 0, 6, 5, 1 } },
        { "Distant Lands", "Eastern Shrine",           Jap,    Breath,{ 0, 3, 1, 0 } },
        { "Distant Lands", "Steppe Riders",            MinPent, Gallop,{ 0, 3, 4, 0 } },
        { "Distant Lands", "Gypsy Caravan",            HungMin, Waltz,{ 0, 3, 4, 0 } },
        { "Distant Lands", "Jade Mountains",           MajPent, Sus,  { 0, 3, 1, 4 } },
        { "Distant Lands", "Northern Fjords",          Dor,    Half, { 0, 6, 3, 6 } },
        { "Distant Lands", "Viking Saga",              Min,    Drums,{ 0, 6, 0, 5 } },
        { "Distant Lands", "Jungle Ruins",             Phr,    Heart,{ 0, 1, 3, 1 } },
        // ---- Wonder & Magic
        { "Wonder & Magic", "Magic Academy",           Lyd,  Waltz, { 0, 1, 4, 0 } },
        { "Wonder & Magic", "Floating Castle",         Lyd,  Sus,   { 0, 6, 1, 0 } },
        { "Wonder & Magic", "Crystal Cavern",          Maj,  Breath,{ 0, 5, 3, 1 } },
        { "Wonder & Magic", "Fairy Lights",            MajPent, Waltz,{ 0, 1, 3, 2 } },
        { "Wonder & Magic", "Alchemist's Tower",       MMin, Ost,   { 0, 1, 3, 4 } },
        { "Wonder & Magic", "Dreamscape",              Whole,Sus,   { 0, 2, 1, 3 } },
        { "Wonder & Magic", "Wishing Star",            Maj,  Half,  { 0, 2, 3, 3, 0, 2, 1, 4 } },
        { "Wonder & Magic", "Time Mage",               Lyd,  Trem,  { 0, 1, 2, 3 } },
        // ---- Peaceful & Village
        { "Peaceful & Village", "Village Square",      Maj,  Ost,   { 0, 3, 0, 4 } },
        { "Peaceful & Village", "Shire Morning",       Maj,  Waltz, { 0, 3, 1, 4 } },
        { "Peaceful & Village", "Hearth & Home",       Maj,  Sus,   { 0, 5, 3, 4 } },
        { "Peaceful & Village", "Meadow Breeze",       Mix,  Half,  { 0, 4, 6, 3 } },
        { "Peaceful & Village", "Healer's Hut",        Maj,  Breath,{ 3, 0, 3, 4 } },
        { "Peaceful & Village", "Inn at Dusk",         Dor,  Waltz, { 0, 3, 6, 3 } },
        { "Peaceful & Village", "Harvest Moon",        MajPent, Half,{ 0, 1, 3, 0 } },
        { "Peaceful & Village", "Fisherman's Cove",    Mix,  Waltz, { 0, 6, 3, 4 } },
        // ---- Sea, Sky & Ice
        { "Sea, Sky & Ice", "Open Sea",                Maj,  Half,  { 0, 3, 5, 4 } },
        { "Sea, Sky & Ice", "Sky Islands",             Lyd,  Sus,   { 0, 1, 4, 1 } },
        { "Sea, Sky & Ice", "Frozen Peaks",            Min,  Sus,   { 0, 2, 6, 3 } },
        { "Sea, Sky & Ice", "Ice Queen",               HMin, Waltz, { 0, 5, 3, 4 } },
        { "Sea, Sky & Ice", "Storm at Sea",            Min,  Trem,  { 0, 6, 5, 4 } },
        { "Sea, Sky & Ice", "Aurora",                  Lyd,  Breath,{ 0, 2, 1, 0 } },
        // ---- Cutscene & Ambient
        { "Cutscene & Ambient", "Prologue",                Min,  Sus,   { 0, 5, 2, 6 } },
        { "Cutscene & Ambient", "Once Upon a Time",        Maj,  Sus,   { 0, 3, 5, 4 } },
        { "Cutscene & Ambient", "Flashback",               Min,  Sus,   { 0, 5, 3, 4, 0, 5, 6, 6 } },
        { "Cutscene & Ambient", "Starlit Camp",            Lyd,  Breath,{ 0, 1, 5, 4 } },
        { "Cutscene & Ambient", "Ancient Prophecy",        Dor,  Sus,   { 0, 6, 3, 0 } },
        { "Cutscene & Ambient", "The Gods Awaken",         Whole,Sus,   { 0, 1, 2, 3 } },
        { "Cutscene & Ambient", "Misty Ruins",             Phr,  Sus,   { 0, 6, 5, 6 } },
        { "Cutscene & Ambient", "Hero's Farewell",         Maj,  Lament,{ 3, 0, 5, 4 } },
        { "Cutscene & Ambient", "World Map Reveal",        Lyd,  Half,  { 0, 1, 4, 1 } },
        { "Cutscene & Ambient", "Dark Omen",               HungMin, Sus,{ 0, 1, 0, 5 } },
        { "Cutscene & Ambient", "Eclipse",                 Loc,  Breath,{ 0, 6, 5, 0 } },
        { "Cutscene & Ambient", "Ascension",               Maj,  Breath,{ 0, 4, 5, 3, 0, 1, 3, 4 } },
        { "Cutscene & Ambient", "Lost in Time",            MMin, Sus,   { 0, 5, 3, 1 } },
        { "Cutscene & Ambient", "Credits Roll",            Maj,  Half,  { 0, 4, 5, 2, 3, 0, 3, 4 } },
        // ---- Magic & Mystery (chords that colour spell / sound-effect gestures)
        { "Magic & Mystery", "Spell Chord",                Lyd,  Sus,   { 0 } },
        { "Magic & Mystery", "Portal Opens",               Whole,Trem,  { 0, 2, 1, 3 } },
        { "Magic & Mystery", "Curse Chord",                HungMin, Trem,{ 0, 1 } },
        { "Magic & Mystery", "Enchantment",                Lyd,  Waltz, { 0, 1, 6, 1 } },
        { "Magic & Mystery", "Arcane Ritual",              PhrDom, Heart,{ 0, 1, 0, 1 } },
        { "Magic & Mystery", "Fairy Ring Chords",          MajPent, Breath,{ 0, 2, 1, 3 } },
        // ---- Dungeon & Undead
        { "Dungeon & Undead", "Crypt of Bones",           HMin, Heart, { 0, 1, 0, 4 } },
        { "Dungeon & Undead", "Necromancer's Tower",      PhrDom, Sus, { 0, 1, 6, 0 } },
        { "Dungeon & Undead", "Lich's Throne",            HungMin, Proc,{ 0, 1, 3, 4 } },
        { "Dungeon & Undead", "Haunted Halls",            Min,  Breath,{ 0, 5, 1, 4 } },
        { "Dungeon & Undead", "Graveyard Mist",           Phr,  Sus,   { 0, 6, 1, 0 } },
        { "Dungeon & Undead", "Undead Legion",            Min,  March, { 0, 6, 5, 4 } },
        { "Dungeon & Undead", "Ghost Ship",               HMin, Waltz, { 0, 3, 5, 4 } },
        { "Dungeon & Undead", "Restless Dead",            Loc,  Heart, { 0, 1, 0, 6 } },
        { "Dungeon & Undead", "Blood Moon",               HMin, Trem,  { 0, 5, 1, 4 } },
        { "Dungeon & Undead", "Tomb of Kings",            Dor,  Proc,  { 0, 3, 6, 0 } },
        { "Dungeon & Undead", "Wraith's Lament",          MMin, Lament,{ 0, 3, 5, 4 } },
        { "Dungeon & Undead", "Skeleton Dance",           HMin, Waltz, { 0, 4, 0, 4, 3, 4, 0, 0 } },
        { "Dungeon & Undead", "Catacomb Echoes",          Phr,  Sus,   { 0, 1, 2, 1 } },
        { "Dungeon & Undead", "Soul Prison",              HungMin, Sus,{ 0, 5, 1, 0 } },
        // ---- Dungeon Ambience
        { "Dungeon Ambience", "Endless Corridors",        Phr,  Sus,   { 0, 1, 0, 1 } },
        { "Dungeon Ambience", "Underground Lake",         Dor,  Sus,   { 0, 3, 0, 6 } },
        { "Dungeon Ambience", "Echoing Depths",           Min,  Sus,   { 0, 5, 6, 0 } },
        { "Dungeon Ambience", "Forgotten Shrine",         Lyd,  Breath,{ 0, 1, 2, 1 } },
        { "Dungeon Ambience", "Crystal Grotto",           Lyd,  Sus,   { 0, 4, 1, 4 } },
        { "Dungeon Ambience", "Abyss Gaze",               Loc,  Sus,   { 0, 1, 0, 4 } },
        // ---- Monster Lair
        { "Monster Lair", "Dragon's Lair",                Min,  Drums, { 0, 5, 6, 0 } },
        { "Monster Lair", "Troll Cave",                   Phr,  Ost,   { 0, 1, 0, 6 } },
        { "Monster Lair", "Spider Queen",                 HMin, Trem,  { 0, 1, 5, 4 } },
        { "Monster Lair", "Beast Awakens",                Min,  Antic, { 0, 0, 5, 6 } },
        { "Monster Lair", "Kraken's Deep",                Dor,  Sus,   { 0, 6, 5, 6 } },
        { "Monster Lair", "Hydra Battle",                 HMin, Drums, { 0, 5, 3, 4 } },
        { "Monster Lair", "Ogre Stronghold",              Phr,  March, { 0, 1, 0, 4 } },
        { "Monster Lair", "Wyvern Peaks",                 Mix,  Gallop,{ 0, 6, 3, 0 } },
        // ---- Treasure & Loot
        { "Treasure & Loot", "Treasure Vault",            Lyd,  Sus,   { 0, 1, 0, 1 } },
        { "Treasure & Loot", "Golden Hoard",              Maj,  Fan,   { 0, 4, 5, 3 } },
        { "Treasure & Loot", "Gem Mine",                  MajPent, Breath,{ 0, 2, 4, 1 } },
        { "Treasure & Loot", "Secret Room",               Lyd,  Half,  { 0, 4, 1, 0 } },
        { "Treasure & Loot", "Loot Shop",                 Maj,  Waltz, { 0, 3, 4, 0 } },
        { "Treasure & Loot", "Ancient Relic",             Dor,  Sus,   { 0, 6, 3, 4 } },
        // ---- Royal Pageantry
        { "Royal Pageantry", "Grand Coronation",          Maj,  Royal, { 0, 3, 4, 0, 5, 3, 1, 4 } },
        { "Royal Pageantry", "King's Banquet",            Maj,  Waltz, { 0, 4, 5, 3 } },
        { "Royal Pageantry", "Royal Wedding",             Maj,  Cere,  { 0, 3, 0, 4, 5, 3, 4, 0 } },
        { "Royal Pageantry", "Knights of the Realm",      Mix,  March, { 0, 6, 3, 4 } },
        { "Royal Pageantry", "Palace Ballroom",           Maj,  Waltz, { 0, 5, 1, 4 } },
        { "Royal Pageantry", "Imperial Anthem",           Maj,  Royal, { 0, 4, 5, 2, 3, 0, 1, 4 } },
        { "Royal Pageantry", "Queen's Procession",        Lyd,  Proc,  { 0, 1, 4, 0 } },
        { "Royal Pageantry", "Royal Hunt",                Mix,  Gallop,{ 0, 6, 0, 4 } },
        { "Royal Pageantry", "Throne of Gold",            Maj,  Fan,   { 0, 3, 4, 4 } },
        { "Royal Pageantry", "Kingdom Restored",          Maj,  Breath,{ 5, 3, 4, 0 } },
        // ---- War & Battle
        { "War & Battle", "Battle Hymn",                  Min,  March, { 0, 5, 6, 0 } },
        { "War & Battle", "Siege of the Fortress",        HMin, Drums, { 0, 5, 3, 4 } },
        { "War & Battle", "Clash of Titans",              Min,  Drums, { 0, 6, 5, 4 } },
        { "War & Battle", "Lancers Advance",              Min,  Gallop,{ 0, 6, 5, 6 } },
        { "War & Battle", "Orc Invasion",                 Phr,  Drums, { 0, 1, 0, 6 } },
        { "War & Battle", "Last Line of Defense",         Min,  Ost,   { 0, 3, 6, 5 } },
        { "War & Battle", "Duel at Dawn",                 Dor,  Antic, { 0, 6, 3, 4 } },
        { "War & Battle", "Army of Light",                Maj,  March, { 0, 4, 5, 3 } },
        { "War & Battle", "Dark Army Marches",            HMin, March, { 0, 1, 0, 4 } },
        { "War & Battle", "Victory at Last",              Maj,  Fan,   { 3, 4, 0, 0 } },
        // ---- Single chords / drones
        { "Drones", "Tonic Drone",                     Min,  Sus,   { 0 } },
        { "Drones", "Two-Chord Pendulum",              Min,  Half,  { 0, 5 } },
#include "ProgressionsV5.inc"
#include "ProgressionsV9.inc"
#include "ProgressionsV11.inc"
    }; regroupByCategory (v); return v; }();
    return p;
}

// ---------------------------------------------------------------------------
#include "PadDrumPresets.inc"

Pattern makeArpPattern (const ArpPreset& p, TimeSig ts, int bars)
{
    std::vector<std::string> tokens;
    { std::istringstream is (p.steps); std::string t; while (is >> t) tokens.push_back (t); }

    const int total = stepsPerBar (ts, p.rate) * std::max (1, bars);
    Pattern pat;
    std::vector<size_t> lastAdded;
    for (int s = 0; s < total; ++s)
    {
        auto& tok = tokens[(size_t) s % tokens.size()];
        if (tok == ".") { lastAdded.clear(); continue; }
        if (tok == "-")
        {
            for (auto i : lastAdded) pat.notes[i].length += 1;
            continue;
        }
        lastAdded.clear();
        std::istringstream rs (tok); std::string r;
        while (std::getline (rs, r, '+'))
        {
            SeqNote n; n.start = s; n.length = 1; n.row = std::clamp (std::stoi (r), 0, 11);
            n.velocity = (s % 4 == 0) ? 0.9f : 0.72f;
            lastAdded.push_back (pat.notes.size());
            pat.notes.push_back (n);
        }
    }
    pat.sortByTime();
    return pat;
}

Pattern generateArp (std::mt19937& rng, TimeSig ts, Rate rate, int bars)
{
    // Phrase-based: a contour motif (rising harp-like runs, neighbour figures, leaps of a chord
    // tone) for bar 1, then answered with inversions/variations on later bars.
    std::uniform_real_distribution<float> u (0.f, 1.f);
    const int perBar = stepsPerBar (ts, rate);
    Pattern base;
    int row = (int) (u (rng) * 3);
    int lastStart = -1;
    int dir = u (rng) < 0.6f ? 1 : -1;
    for (int s = 0; s < perBar; ++s)
    {
        float r = u (rng);
        bool strong = (s % 4 == 0);
        if (! strong && r < 0.10f) continue;                          // breath
        if (! strong && r < 0.20f && lastStart >= 0)                  // sustain
        {
            for (auto& n : base.notes) if ((int) n.start == lastStart) n.length += 1;
            continue;
        }
        if (u (rng) < 0.18f) dir = -dir;                              // turn of the contour
        int step = u (rng) < 0.75f ? 1 : 2;
        row += dir * step;
        if (row < 0) { row = -row; dir = 1; }
        if (row > 10) { row = 20 - row; dir = -1; }
        SeqNote n; n.start = s; n.row = std::clamp (row, 0, 11); n.length = 1;
        n.velocity = strong ? 0.92f : 0.62f + 0.22f * u (rng);
        base.notes.push_back (n);
        lastStart = s;
    }
    if (base.notes.empty()) { SeqNote n; n.start = 0; n.row = 0; base.notes.push_back (n); }

    Pattern out = base;
    for (int b = 1; b < std::max (1, bars); ++b)
    {
        static const int shifts[] = { 0, 1, 2, -1, 0, 3 };
        int shift = shifts[(size_t) (u (rng) * 6) % 6];
        for (auto n : base.notes)
        {
            n.start += b * perBar;
            n.row = std::clamp (n.row + shift, 0, 11);
            out.notes.push_back (n);
        }
    }
    out.sortByTime();
    { Pattern shaped = out; shapePhrase (shaped, rng, ts, rate, bars, PhraseKind::Arp); return shaped; }
}

Pattern makeChordPattern (const ChordProgression& prog, const ChordRhythm& rhythm,
                          TimeSig ts, Rate rate, int& barsOut, int maxBars)
{
    const int perBar = stepsPerBar (ts, rate);
    const int count = std::max (1, (int) prog.degrees.size());
    const double barsPerChord = count > maxBars ? 0.5 : 1.0;
    barsOut = std::max (1, std::min (maxBars, (int) std::ceil (count * barsPerChord)));
    const double slot = perBar * barsPerChord;

    Pattern p;
    for (int i = 0; i < (int) prog.degrees.size(); ++i)
    {
        double lastEnd = -1;
        for (auto [off, len] : rhythm.hits)
        {
            SeqNote n;
            n.start = std::floor (i * slot + off * slot + 1e-6);
            if (n.start < lastEnd) continue;                        // too fine for this rate
            n.length = std::max (1.0, std::round (len * slot));
            n.row = prog.degrees[(size_t) i];
            n.velocity = off == 0.0 ? 0.9f : 0.74f;
            lastEnd = n.start + n.length;
            if (n.start < barsOut * perBar) p.notes.push_back (n);
        }
    }
    p.sortByTime();
    return p;
}

Pattern generateChords (std::mt19937& rng, TimeSig ts, Rate rate, int bars)
{
    // Modal/cinematic harmony walk (minor-key thinking: i, III, iv, v, VI, VII and the
    // Phrygian bII), ending on a cadence chord.
    static const std::vector<std::vector<int>> next = {
        /*i*/   { 5, 6, 3, 2, 5, 1 }, /*ii*/ { 4, 6, 0 },   /*III*/ { 6, 5, 3 },
        /*iv*/  { 0, 4, 5, 6 },       /*v*/  { 0, 5, 3 },   /*VI*/  { 6, 2, 3, 4 }, /*VII*/ { 0, 2, 5 } };
    std::uniform_int_distribution<int> any (0, 1000);
    ChordProgression prog { "Generated", "Generated", 1, 0, {} };
    int n = std::clamp (bars, 1, kMaxBars);
    int d = any (rng) % 4 == 0 ? 5 : 0;
    for (int i = 0; i < n; ++i)
    {
        prog.degrees.push_back (d);
        auto& opts = next[(size_t) d];
        d = opts[(size_t) any (rng) % opts.size()];
    }
    if (n >= 4) prog.degrees.back() = (any (rng) % 2) ? 4 : 6;   // half cadence to loop
    static const int rhythms[] = { 0, 1, 2, 3, 7, 9, 10, 11, 12, 13, 14 };
    auto& r = chordRhythms()[(size_t) rhythms[(size_t) any (rng) % 11]];
    int b = 0;
    { Pattern shaped = makeChordPattern (prog, r, ts, rate, b, 8); shapePhrase (shaped, rng, ts, rate, b, PhraseKind::Chords); return shaped; }
}

// ---------------------------------------------------------------------------
StepRange barRange (int selBar, int perBar, int bars)
{
    if (selBar < 0 || selBar >= bars) return { 0.0, (double) perBar * std::max (1, bars) };
    return { (double) selBar * perBar, (double) (selBar + 1) * perBar };
}

Pattern mergeRange (const Pattern& base, const Pattern& src, StepRange r)
{
    Pattern out;
    for (auto& n : base.notes)
        if (n.start < r.from || n.start >= r.to) out.notes.push_back (n);
    for (auto n : src.notes)
        if (n.start >= r.from && n.start < r.to)
        {
            n.length = std::min (n.length, r.to - n.start);
            out.notes.push_back (n);
        }
    out.sortByTime();
    return out;
}

static bool samePattern (const Pattern& a, const Pattern& b)
{
    if (a.notes.size() != b.notes.size()) return false;
    for (size_t i = 0; i < a.notes.size(); ++i)
    {
        auto& x = a.notes[i]; auto& y = b.notes[i];
        if (std::abs (x.start - y.start) > 1e-9 || std::abs (x.length - y.length) > 1e-9
            || x.row != y.row || x.inversion != y.inversion)
            return false;
    }
    return true;
}

static int reflectRow (int r, int maxRow)
{
    if (maxRow <= 0) return 0;
    for (int guard = 0; guard < 4 && (r < 0 || r > maxRow); ++guard)
    {
        if (r < 0) r = -r;
        if (r > maxRow) r = 2 * maxRow - r;
    }
    return std::clamp (r, 0, maxRow);
}

Pattern invertArp (const Pattern& p, std::mt19937& rng, int perBar, int bars, int selBar, int maxRow)
{
    bars = std::max (1, bars);
    Pattern motif;
    p.forEachStartingIn (0, perBar, [&] (const SeqNote& n) { motif.notes.push_back (n); });
    if (motif.empty()) return p;

    std::vector<int> targets;
    if (selBar >= 0 && selBar < bars) targets.push_back (selBar);
    else if (bars == 1) targets.push_back (0);
    else for (int b = 1; b < bars; ++b) targets.push_back (b);

    // inversion offsets in chord-tone rows: +1 = 1st inversion, +2 = 2nd, +3 = octave-ish,
    // negative = inversion below the motif
    static const int offs[] = { 1, 2, -1, 3, -2, 1, 2 };
    std::uniform_int_distribution<int> pick (0, 6);

    for (int attempt = 0; attempt < 8; ++attempt)
    {
        Pattern out;
        for (auto& n : p.notes)
        {
            int b = (int) std::floor (n.start / perBar);
            if (std::find (targets.begin(), targets.end(), b) == targets.end()) out.notes.push_back (n);
        }
        int prev = 0;
        for (int b : targets)
        {
            int o = offs[pick (rng)];
            if (o == prev) o = offs[pick (rng)];
            prev = o;
            for (auto n : motif.notes)
            {
                n.start += (double) b * perBar;
                n.row = reflectRow (n.row + o, maxRow);
                out.notes.push_back (n);
            }
        }
        out.sortByTime();
        if (! samePattern (out, p) || attempt == 7) return out;
    }
    return p;
}

static double voiceDistance (const std::vector<int>& a, const std::vector<int>& b)
{
    if (a.empty() || b.empty()) return 0;
    double d = 0;
    for (int x : b)
    {
        int best = 1000;
        for (int y : a) best = std::min (best, std::abs (x - y));
        d += best;
    }
    double ca = 0, cb = 0;
    for (int x : a) ca += x;
    for (int x : b) cb += x;
    ca /= (double) a.size(); cb /= (double) b.size();
    return d / (double) b.size() + 0.5 * std::abs (ca - cb);
}

Pattern invertChords (const Pattern& p, std::mt19937& rng, int tonic, int degreeOffset, int scale,
                      ChordType type, Voicing voicing, int globalInversion,
                      int perBar, int bars, int selBar)
{
    if (p.empty()) return p;
    Pattern out = p;
    out.sortByTime();
    StepRange r = barRange (selBar, perBar, bars);

    // chord onsets in time order
    std::vector<double> onsets;
    for (auto& n : out.notes)
        if (onsets.empty() || std::abs (onsets.back() - n.start) > 1e-9) onsets.push_back (n.start);

    auto notesFor = [&] (const SeqNote& n, int inv)
    { return buildChord (tonic, scale, n.row + degreeOffset, type, inv < 0 ? globalInversion : inv, voicing); };

    std::uniform_real_distribution<float> u (0.f, 1.f);
    for (int attempt = 0; attempt < 6; ++attempt)
    {
        Pattern work = out;
        std::vector<int> prevNotes;
        bool changed = false;
        for (size_t oi = 0; oi < onsets.size(); ++oi)
        {
            double t = onsets[oi];
            for (auto& n : work.notes)
            {
                if (std::abs (n.start - t) > 1e-9) continue;
                bool first = (oi == 0);
                bool inRange = t >= r.from && t < r.to;
                if (first || ! inRange || prevNotes.empty())
                {
                    if (first && selBar >= 0 && inRange && onsets.size() == 1)
                    {
                        // single chord selected: just pick a different inversion
                        int nInv = (int) buildChord (tonic, scale, n.row + degreeOffset, type, 0, Voicing::Close).size();
                        int cur = n.inversion < 0 ? globalInversion : n.inversion;
                        n.inversion = (cur + 1 + (int) (u (rng) * (float) std::max (1, nInv - 1))) % std::max (1, nInv);
                        changed = true;
                    }
                    prevNotes = notesFor (n, n.inversion);
                    continue;
                }
                int nInv = std::max (1, (int) buildChord (tonic, scale, n.row + degreeOffset, type, 0, Voicing::Close).size());
                std::vector<std::pair<double, int>> cand;
                for (int inv = 0; inv < nInv; ++inv)
                    cand.push_back ({ voiceDistance (prevNotes, notesFor (n, inv)) + 0.35 * u (rng), inv });
                std::sort (cand.begin(), cand.end());
                int choice = cand[0].second;
                if (cand.size() > 1 && u (rng) < 0.3f) choice = cand[1].second;
                if (choice != (n.inversion < 0 ? globalInversion : n.inversion)) changed = true;
                n.inversion = choice;
                prevNotes = notesFor (n, choice);
            }
        }
        if (changed || attempt == 5) return work;
    }
    return out;
}

Pattern varyArp (const Pattern& p, std::mt19937& rng, int perBar, int bars, int selBar, int maxRow)
{
    if (p.empty()) return p;
    StepRange r = barRange (selBar, perBar, bars);
    std::uniform_real_distribution<float> u (0.f, 1.f);
    for (int attempt = 0; attempt < 10; ++attempt)
    {
        Pattern out;
        for (auto n : p.notes)
        {
            if (n.start < r.from || n.start >= r.to) { out.notes.push_back (n); continue; }
            bool strong = std::fmod (n.start, 4.0) < 1e-9;
            float x = u (rng);
            if (x < 0.22f)      n.row = reflectRow (n.row + (u (rng) < 0.5f ? 1 : -1), maxRow);   // neighbour tone
            else if (x < 0.30f) n.row = reflectRow (n.row + (u (rng) < 0.5f ? 3 : -3), maxRow);   // octave leap (triad)
            else if (x < 0.38f && n.length >= 2)                                                    // split into two
            {
                SeqNote a = n; a.length = std::floor (n.length / 2);
                SeqNote b = n; b.start = n.start + a.length; b.length = n.length - a.length;
                b.row = reflectRow (n.row + 1, maxRow); b.velocity *= 0.85f;
                out.notes.push_back (a); out.notes.push_back (b);
                continue;
            }
            else if (x < 0.44f && ! strong) continue;                                               // rest
            else if (x < 0.50f) n.length += 1;                                                       // tie on
            else if (x < 0.56f) n.velocity = std::clamp (n.velocity + (u (rng) - 0.5f) * 0.3f, 0.2f, 1.0f);
            out.notes.push_back (n);
        }
        // occasional passing note into an empty step
        if (u (rng) < 0.5f)
        {
            int span = (int) (r.to - r.from);
            int s = (int) r.from + (int) (u (rng) * (float) span);
            bool occupied = false;
            for (auto& n : out.notes) if (s >= n.start && s < n.start + n.length) occupied = true;
            if (! occupied && s < r.to)
            {
                SeqNote n; n.start = s; n.length = 1; n.velocity = 0.6f;
                n.row = reflectRow ((int) (u (rng) * (float) std::min (maxRow, 7)), maxRow);
                out.notes.push_back (n);
            }
        }
        // ties may now overlap the following note at the same row: trim
        out.sortByTime();
        for (size_t i = 0; i < out.notes.size(); ++i)
            for (size_t j = i + 1; j < out.notes.size(); ++j)
                if (out.notes[j].row == out.notes[i].row && out.notes[j].start < out.notes[i].start + out.notes[i].length
                    && out.notes[j].start > out.notes[i].start)
                    out.notes[i].length = out.notes[j].start - out.notes[i].start;
        // never extend past the range end (other bars stay untouched)
        for (auto& n : out.notes)
            if (n.start >= r.from && n.start < r.to) n.length = std::min (n.length, r.to - n.start);
        if (! samePattern (out, p)) return out;
    }
    // fall back to a guaranteed change: nudge the first note in range
    Pattern out = p;
    for (auto& n : out.notes)
        if (n.start >= r.from && n.start < r.to) { n.row = reflectRow (n.row + 1, maxRow); break; }
    return out;
}

Pattern varyChords (const Pattern& p, std::mt19937& rng, int perBar, int bars, int selBar, int maxRow, int scale)
{
    if (p.empty()) return p;
    StepRange r = barRange (selBar, perBar, bars);
    std::uniform_real_distribution<float> u (0.f, 1.f);
    // diminished triads rarely suit this style: step past them (e.g. vii° -> I, ii° -> III)
    auto isDim = [&] (int d)
    {
        int root = degreeToNote (60, scale, d);
        return degreeToNote (60, scale, d + 2) - root == 3 && degreeToNote (60, scale, d + 4) - root == 6;
    };
    auto wrapDeg = [&] (int d)
    {
        d %= 7; if (d < 0) d += 7;
        for (int k = 0; k < 7 && isDim (d); ++k) d = (d + 1) % 7;
        return std::min (d, maxRow);
    };
    for (int attempt = 0; attempt < 10; ++attempt)
    {
        Pattern out;
        bool firstKept = false;
        for (auto n : p.notes)
        {
            if (n.start < r.from || n.start >= r.to) { out.notes.push_back (n); continue; }
            bool isVeryFirst = n.start < 1e-9 && ! firstKept;
            if (isVeryFirst) { firstKept = true; out.notes.push_back (n); continue; }   // keep the home chord
            float x = u (rng);
            if (x < 0.30f)                                    // third-relation substitute (I->vi, IV->ii, V->iii...)
            {
                n.row = wrapDeg (n.row + (u (rng) < 0.5f ? 5 : 2));
                n.inversion = -1;
            }
            else if (x < 0.50f && n.length >= 4)            // split with a passing chord
            {
                SeqNote a = n; a.length = std::floor (n.length * 0.5);
                SeqNote b = n; b.start = n.start + a.length; b.length = n.length - a.length;
                b.row = wrapDeg (n.row + (u (rng) < 0.5f ? 3 : 6)); b.inversion = -1; b.velocity *= 0.9f;
                out.notes.push_back (a); out.notes.push_back (b);
                continue;
            }
            else if (x < 0.62f && n.length >= 2)            // pickup: anticipate the chord rhythmically
            {
                SeqNote a = n; a.length = n.length - 1;
                SeqNote b = n; b.start = n.start + a.length; b.length = 1;
                b.row = wrapDeg (n.row + 4); b.inversion = -1; b.velocity *= 0.8f;
                out.notes.push_back (a); out.notes.push_back (b);
                continue;
            }
            out.notes.push_back (n);
        }
        out.sortByTime();
        if (! samePattern (out, p)) return out;
    }
    Pattern out = p;
    for (auto& n : out.notes)
        if (n.start >= r.from && n.start < r.to && ! (n.start < 1e-9 && selBar < 0)) { n.row = wrapDeg (n.row + 5); return out; }
    for (auto& n : out.notes)
        if (n.start >= r.from && n.start < r.to) { n.row = wrapDeg (n.row + 5); break; }
    return out;
}
} // namespace cp
