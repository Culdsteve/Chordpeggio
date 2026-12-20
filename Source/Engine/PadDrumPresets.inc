// v6: Pads and Drums preset libraries (included by Presets.cpp).
// Pads rows are tones of the current chord climbing through octaves (0 root, 1 third, 2 fifth,
// 3 root an octave up ...). Drums rows: 0 Kick, 1 Stick, 2 Snare, 3 Clap, 4 Lo Tom, 5 Mid Tom,
// 6 Hi Tom, 7 Closed Hat, 8 Open Hat, 9 Tambourine, 10 Crash, 11 Ride.
const std::vector<ArpPreset>& padPresets()
{
    using R = Rate;
    static const std::vector<ArpPreset> p = [] { std::vector<ArpPreset> v = {
        { "Sustained", "Sustained Triad",       R::Quarter, "0+1+2 - - -" },
        { "Sustained", "Open Voicing",          R::Quarter, "0+2+4 - - -" },
        { "Sustained", "Wide Strings",          R::Quarter, "0+2+4+6 - - -" },
        { "Sustained", "Choir Ooh",             R::Quarter, "1+2+3 - - -" },
        { "Sustained", "High Shimmer",          R::Quarter, "3+4+5 - - -" },
        { "Sustained", "Mystic Cluster",        R::Quarter, "0+1+2+3 - - -" },
        { "Sustained", "Two-Bar Hold",          R::Quarter, "0+1+2 - - - - - - -" },
        { "Sustained", "Cathedral Wash",        R::Quarter, "0+2+4+6 - - - - - - -" },
        { "Swells", "Breathing Pad",            R::Quarter, "0+1+2 - - ." },
        { "Swells", "Rising Voicing",           R::Quarter, "0+1+2 - 1+2+3 -" },
        { "Swells", "Lament Swells",            R::Quarter, "1+2+3 - - - 0+1+2 - - -" },
        { "Swells", "Offbeat Swells",           R::Eighth,  ". 0+1+2 - - . 0+1+2 - -" },
        { "Swells", "Sunrise Bloom",            R::Quarter, "0+2 - 0+2+4 - 0+2+4+6 - - -" },
        { "Pulsing", "Half-Note Pulse",         R::Quarter, "0+1+2 - 0+1+2 -" },
        { "Pulsing", "Quarter Pulse",           R::Quarter, "0+1+2 0+1+2 0+1+2 0+1+2" },
        { "Pulsing", "Eighth Pulse",            R::Eighth,  "0+1+2 0+1+2 0+1+2 0+1+2 0+1+2 0+1+2 0+1+2 0+1+2" },
        { "Pulsing", "Tremolo Strings Pad",     R::Sixteenth, "0+1+2" },
        { "Pulsing", "Suspense Dyads",          R::Eighth,  "0+2 . 0+2 . 0+2 . 0+2 ." },
        { "Pulsing", "Ostinato Dyads",          R::Eighth,  "0+2 1+3 0+2 1+3 0+2 1+3 0+2 1+3" },
        { "Rhythmic", "Syncopated Stabs",       R::Eighth,  "0+1+2 . . 0+1+2 . . 0+1+2 ." },
        { "Rhythmic", "Gentle Broken Pad",      R::Eighth,  "0+1+2 - 3 - 0+1+2 - 4 -" },
        { "Rhythmic", "Waltz Pad",              R::Quarter, "0 1+2 1+2" },
        { "Royal & Battle", "Royal Fanfare Chords", R::Eighth, "0+1+2 . 0+1+2 0+1+2 0+1+2 - - -" },
        { "Royal & Battle", "Battle Stabs",     R::Sixteenth, "0+1+2 . . . 0+1+2 . . 0+1+2 . . 0+1+2 . 0+1+2 . . ." },
        { "Royal & Battle", "Brass Swells",     R::Quarter, "0+2+4 - - 0+2+4" },
        { "Royal & Battle", "War Chant Hits",   R::Eighth,  "0+2+3 . . . 0+2+3 . 0+2+3 ." },
        { "Ambient & Dungeon", "Dungeon Drone", R::Quarter, "0+2 - - - - - - -" },
        { "Ambient & Dungeon", "Low Root Drone", R::Quarter, "0 - - - - - - -" },
        { "Ambient & Dungeon", "Shimmering Octaves", R::Quarter, "3+6 - - -" },
        { "Ambient & Dungeon", "Haunted Fifths", R::Quarter, "0+2 - - . 3+5 - - ." },
        { "Ambient & Dungeon", "Starfield",     R::Quarter, "4+5+6 - - - 3+4+5 - - -" },
    }; regroupByCategory (v); return v; }();
    return p;
}

const std::vector<ArpPreset>& drumPresets()
{
    using R = Rate;
    static const std::vector<ArpPreset> p = [] { std::vector<ArpPreset> v = {
        { "Battle & War", "War March",          R::Sixteenth, "0 . . . 2 . . . 0 . 0 . 2 . 2 2" },
        { "Battle & War", "Battle Drive",       R::Sixteenth, "0+7 . 7 . 2+7 . 7 0 0+7 . 7 . 2+7 . 7 7" },
        { "Battle & War", "Charge!",            R::Sixteenth, "0+2 . 2 2 0+2 . 2 2 0+2 . 2 2 0+2 2 2 2" },
        { "Battle & War", "Taiko Thunder",      R::Sixteenth, "0 . . 4 0 . 4 . 0 . 5 . 6 5 4 0" },
        { "Battle & War", "Siege Pound",        R::Sixteenth, "0 . . . . . . . 0 . . . 4 . 4 ." },
        { "Battle & War", "Orc War Band",       R::Sixteenth, "0 . 0 . 4 . . . 0 0 . . 4 . 5 6" },
        { "Battle & War", "Cavalry Gallop",     R::Sixteenth, "0 . 2 2 0 . 2 2 0 . 2 2 0 . 2 2" },
        { "Battle & War", "Boss Battle",        R::Sixteenth, "0+7 7 2+7 7 0+7 0 2+7 7 0+7 7 2+7 0 0+7 7 2+3 7" },
        { "Battle & War", "Final Stand",        R::Sixteenth, "0+10 . 7 . 2 . 7 . 0 . 7 0 2 . 4 5" },
        { "Battle & War", "Shield Wall",        R::Sixteenth, "0+3 . . . 0+3 . . . 0+3 . . . 0+3 . 3 3" },
        { "Marching & Royal", "Royal Snare March",  R::Sixteenth, "0+2 . 2 2 2 . 2 . 0+2 . 2 2 2 . 2 ." },
        { "Marching & Royal", "Parade Drums",       R::Sixteenth, "0 . 2 . 2 2 2 . 0 . 2 . 2 2 2 2" },
        { "Marching & Royal", "Coronation Timpani", R::Sixteenth, "0 . . . 4 . . . 0 . . . 4 . 4 4" },
        { "Marching & Royal", "Herald Roll",        R::Sixteenth, "2 2 2 2 2 2 2 2 2 2 2 2 0+10 . . ." },
        { "Marching & Royal", "Legion Steps",       R::Sixteenth, "0 . . . 2 . . . 0 . . . 2 . 2 ." },
        { "Tavern & Folk", "Bodhran Reel",      R::Sixteenth, "0 1 1 0 1 1 0 1 0 1 1 0 1 1 0 1" },
        { "Tavern & Folk", "Folk Dance",        R::Sixteenth, "0+9 . 9 . 2+9 . 9 . 0+9 . 9 0 2+9 . 9 ." },
        { "Tavern & Folk", "Tambourine Shuffle", R::Sixteenth, "0+9 . 9 9 9 . 9 9 0+9 . 9 9 9 . 9 9" },
        { "Tavern & Folk", "Market Day",        R::Sixteenth, "0 . 1 . 2 . 1 . 0 0 1 . 2 . 1 1" },
        { "Tavern & Folk", "Jig in Triplets",   R::SixteenthT, "0 . 9 2 . 9 0 . 9 2 9 9" },
        { "Adventure", "Overworld Groove",      R::Sixteenth, "0+7 . 7 . 2+7 . 7 . 0+7 . 0+7 . 2+7 . 7 ." },
        { "Adventure", "Open Road",             R::Sixteenth, "0+7 . 7 7 3+7 . 7 . 0+7 7 0+7 . 3+7 . 7 7" },
        { "Adventure", "Airship Deck",          R::Sixteenth, "0+11 . 11 . 2+11 . 11 . 0+11 . 11 0 2+11 . 11 11" },
        { "Adventure", "Heroic Halftime",       R::Sixteenth, "0+7 . 7 . 7 . 7 . 2+7 . 7 . 7 . 0+7 ." },
        { "Dungeon & Undead", "Dungeon Heartbeat", R::Sixteenth, "0 . . 0 . . . . 0 . . 0 . . . ." },
        { "Dungeon & Undead", "Skeleton Clatter",  R::Sixteenth, "0+1 . 1 1 . 1 . 1 0+1 . 1 . 1 1 . 1" },
        { "Dungeon & Undead", "Crypt Ritual",      R::Sixteenth, "0 . . . 5 . . . 0 . . . 11 . . ." },
        { "Dungeon & Undead", "Monster Approach",  R::Sixteenth, "0 . . . . . . . 0 . . 0 . . 4 ." },
        { "Dungeon & Undead", "Chains & Anvils",   R::Sixteenth, "0 . . 3 . . 2 . 0 . . 3 . . 2 2" },
        { "Cinematic", "Cinematic Build",       R::Sixteenth, "0 . . . 0 . . . 0 . 0 . 0 0 0 0" },
        { "Cinematic", "Epic Toms",             R::Sixteenth, "4 . 4 . 5 . 5 . 6 . 6 . 5 4 0 ." },
        { "Cinematic", "Trailer Hits",          R::Sixteenth, "0+10 . . . . . . . . . . . 0+2 . . ." },
        { "Cinematic", "Suspense Pulse",        R::Sixteenth, "0 . . . . . 0 . . . . . 0 . . ." },
        { "Cinematic", "Tom Fill Ending",       R::Sixteenth, "0+7 . 7 . 2+7 . 7 . 6 6 5 5 4 4 2 2" },
        { "Percussion", "Woodblock Clock",      R::Sixteenth, "1 . . . 1 . . . 1 . . . 1 . . ." },
        { "Percussion", "Shaker Eighths",       R::Sixteenth, "7 . 7 . 7 . 7 . 7 . 7 . 7 . 7 ." },
        { "Percussion", "Hand Drums",           R::Sixteenth, "4 . 5 4 . 5 4 . 4 . 5 4 . 5 6 5" },
        { "Percussion", "Gong & Ride",          R::Sixteenth, "10 . . . 11 . 11 . 11 . 11 . 11 . 11 ." },
        { "Percussion", "Tambourine on 2 & 4",  R::Sixteenth, ". . . . 9 . . . . . . . 9 . . ." },
    }; regroupByCategory (v); return v; }();
    return p;
}

int presetBars (const ArpPreset& p, TimeSig ts)
{
    std::istringstream is (p.steps); std::string t; int n = 0;
    while (is >> t) ++n;
    const int per = stepsPerBar (ts, p.rate);
    return std::clamp ((n + per - 1) / std::max (1, per), 1, kMaxBars);
}
