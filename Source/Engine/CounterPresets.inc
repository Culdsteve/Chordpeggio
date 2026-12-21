// v7 Counter melodies (included by LinePresets.cpp). Degrees count from the tonic like the
// Melody (0 tonic, 2 third, 4 fifth, 7 octave); the Counter plays them an octave lower and, in
// "Against Melody" mode, moves any note that clashes with the tune to a 3rd or 6th.
// Counter lines move where a tune holds and hold where it moves.
const std::vector<LinePreset>& counterPresets()
{
    using R = Rate;
    static const std::vector<LinePreset> c = [] { std::vector<LinePreset> v = {
        // ---- Heroic Counterlines
        { "Heroic Counterlines", "Rising Answer",        R::Eighth, "2 _ _ _ _ _ 4 5 | 4 _ _ _ _ _ 2 3 | 4 _ _ _ _ _ 5 6 | 7 _ _ _ _ _ _ ." },
        { "Heroic Counterlines", "Knightly Descant",     R::Eighth, "7 _ _ _ 6 _ _ _ | 5 _ _ _ 4 _ _ _ | 3 _ _ _ 4 _ _ _ | 2 _ _ _ _ _ _ ." },
        { "Heroic Counterlines", "Brass Countertheme",   R::Eighth, "4 _ _ _ _ 4 5 _ | 2 _ _ _ _ _ _ _ | 3 _ _ _ _ 3 4 _ | 4 _ _ _ _ _ _ ." },
        { "Heroic Counterlines", "Horns Against",        R::Eighth, "0 _ _ 1 2 _ _ _ | 4 _ _ 3 2 _ _ _ | 1 _ _ 2 3 _ _ _ | 4 _ _ _ _ _ _ ." },
        { "Heroic Counterlines", "Victory Descant",      R::Eighth, "9 _ _ _ 8 _ 7 _ | 6 _ _ _ 7 _ _ _ | 8 _ _ _ 7 _ 6 _ | 7 _ _ _ _ _ _ ." },
        // ---- Royal & Noble
        { "Royal & Noble", "Court Cello Line",          R::Eighth, "0 _ _ _ -1 _ _ _ | -2 _ _ _ -3 _ _ _ | -2 _ _ _ -1 _ _ _ | 0 _ _ _ _ _ _ ." },
        { "Royal & Noble", "Processional Bassoon",      R::Eighth, "4 _ 3 _ 2 _ 1 _ | 0 _ _ _ 1 _ 2 _ | 3 _ 2 _ 1 _ 0 _ | -1 _ _ _ 0 _ _ ." },
        { "Royal & Noble", "Queen's Viola",             R::Eighth, "2 _ _ _ _ _ 1 _ | 0 _ _ _ _ _ 1 _ | 2 _ _ _ 3 _ _ _ | 1 _ _ _ _ _ _ ." },
        { "Royal & Noble", "Herald's Answer",           R::Sixteenth, ". . . . . . . . 4 . 4 4 7 _ _ _ | . . . . . . . . 5 . 5 4 2 _ _ _" },
        // ---- Battle Counterlines
        { "Battle Counterlines", "Low Strings Ostinato", R::Sixteenth, "0 . 0 1 2 . 2 1 0 . 0 1 2 . 4 . | -1 . -1 0 1 . 1 0 -1 . -1 0 1 . 2 ." },
        { "Battle Counterlines", "Horn Stabs Against",   R::Eighth, ". . 4 _ . . 4 _ | . . 3 _ . . 3 _ | . . 4 _ . . 5 _ | 4 _ _ _ _ _ . ." },
        { "Battle Counterlines", "Charging Cellos",      R::Sixteenth, "0 1 2 3 4 _ _ _ 4 3 2 1 0 _ _ _ | 0 1 2 3 4 _ 5 _ 6 _ _ _ 7 _ _ _" },
        { "Battle Counterlines", "War Choir Counter",    R::Eighth, "0 _ _ _ _ _ _ _ | 1 _ _ _ _ _ _ _ | 2 _ _ _ _ _ _ _ | 1 _ _ _ -1 _ _ _" },
        // ---- Elven & Mystic
        { "Elven & Mystic", "Moonlight Descant",        R::Eighth, "11 _ _ _ _ _ 9 _ | 8 _ _ _ _ _ 7 _ | 9 _ _ _ _ _ 8 _ | 7 _ _ _ _ _ _ ." },
        { "Elven & Mystic", "Silver Flute Answer",      R::Sixteenth, ". . . . 7 8 9 _ _ _ 8 7 6 _ _ _ | . . . . 4 5 6 _ _ _ 5 4 2 _ _ _" },
        { "Elven & Mystic", "Glade Echo",               R::Eighth, ". . . . 4 _ 5 _ | 4 _ _ _ _ _ _ _ | . . . . 2 _ 3 _ | 2 _ _ _ _ _ _ _" },
        { "Elven & Mystic", "Starlit Harmony",          R::Eighth, "2 _ _ _ 4 _ _ _ | 3 _ _ _ 2 _ _ _ | 1 _ _ _ 2 _ _ _ | 0 _ _ _ _ _ _ ." },
        // ---- Tavern & Village
        { "Tavern & Village", "Fiddle Harmony",         R::Eighth, "2 _ 4 2 0 _ 2 _ | 4 _ 2 _ 1 _ _ _ | 2 _ 4 2 0 _ 2 _ | 0 _ _ _ _ _ _ ." },
        { "Tavern & Village", "Drone & Turn",           R::Eighth, "0 _ _ _ _ _ 1 0 | -1 _ _ _ _ _ 0 _ | 0 _ _ _ _ _ 1 2 | 0 _ _ _ _ _ _ ." },
        { "Tavern & Village", "Second Recorder",        R::Eighth, "4 _ 3 _ 2 _ 3 _ | 4 _ _ _ 2 _ _ _ | 3 _ 2 _ 1 _ 2 _ | 0 _ _ _ _ _ . ." },
        { "Tavern & Village", "Lute Countersong",       R::EighthT, "2 _ 4 _ 2 _ 0 _ 2 _ _ _ | 1 _ 2 _ 1 _ -1 _ 0 _ _ ." },
        // ---- Dungeon & Dark
        { "Dungeon & Dark", "Creeping Cellos",          R::Eighth, "0 _ _ _ -1 _ _ _ | 0 _ _ _ 1 _ _ _ | 0 _ _ _ -1 _ _ _ | -2 _ _ _ _ _ _ ." },
        { "Dungeon & Dark", "Chromatic Shadow",         R::Eighth, "4 _ _ _ 3 _ _ _ | 2 _ _ _ 1 _ _ _ | 0 _ _ _ 1 _ _ _ | 0 _ _ _ _ _ _ ." },
        { "Dungeon & Dark", "Necromancer's Chant",      R::Eighth, "0 _ 0 _ 1 _ 0 _ | -1 _ _ _ 0 _ _ _ | 0 _ 0 _ 1 _ 2 _ | 1 _ _ _ 0 _ _ ." },
        // ---- Ambient & Cutscene
        { "Ambient & Cutscene", "Slow Answer",          R::Quarter, "4 _ _ _ 2 _ _ _ | 3 _ _ _ 1 _ _ _" },
        { "Ambient & Cutscene", "Drifting Thirds",      R::Quarter, "2 _ 4 _ 3 _ 2 _ | 1 _ 0 _ 1 _ _ _" },
        { "Ambient & Cutscene", "Distant Horn",         R::Quarter, ". . 4 _ _ _ _ _ | . . 2 _ _ _ _ _" },
        { "Ambient & Cutscene", "Memory Theme",         R::Eighth, "7 _ _ _ _ _ _ _ | 6 _ _ _ 4 _ _ _ | 5 _ _ _ _ _ _ _ | 4 _ _ _ _ _ _ ." },
        // ---- Sorrow & Lament
        { "Sorrow & Lament", "Weeping Viola",           R::Eighth, "4 _ _ _ 3 _ 2 _ | 1 _ _ _ _ _ 0 _ | 2 _ _ _ 1 _ 0 _ | -1 _ _ _ _ _ _ ." },
        { "Sorrow & Lament", "Fallen Hero Counter",     R::Eighth, "2 _ _ _ _ _ _ _ | 1 _ _ _ _ _ _ _ | 0 _ _ _ _ _ _ _ | -1 _ _ _ 0 _ _ ." },
        { "Sorrow & Lament", "Requiem Line",            R::Eighth, "0 _ _ 1 2 _ _ _ | 1 _ _ 0 -1 _ _ _ | 0 _ _ 1 2 _ 3 _ | 2 _ _ _ _ _ _ ." },
        // ---- Wonder & Adventure
        { "Wonder & Adventure", "Sky Ship Descant",     R::Eighth, "7 _ 9 _ 7 _ _ _ | 6 _ 7 _ 4 _ _ _ | 5 _ 7 _ 5 _ _ _ | 4 _ _ _ _ _ _ ." },
        { "Wonder & Adventure", "Overworld Answer",     R::Eighth, ". . . . 2 3 4 _ | 2 _ _ _ _ _ _ _ | . . . . 3 4 5 _ | 4 _ _ _ _ _ _ _" },
        { "Wonder & Adventure", "Treasure Shimmer",     R::Sixteenth, "7 . 9 . 11 _ _ _ 9 . 7 . 9 _ _ _ | 6 . 7 . 9 _ _ _ 7 . 6 . 4 _ _ _" },
#define CP_COUNTER_V9
#include "LinePresetsV9.inc"
#undef CP_COUNTER_V9
#define CP_COUNTER_V11
#include "LinePresetsV11.inc"
#undef CP_COUNTER_V11
    }; regroupByCategory (v); return v; }();
    return c;
}
