// Drums preset library (included by Presets.cpp). Drums rows: 0 Kick, 1 Stick, 2 Snare, 3 Clap, 4 Lo Tom, 5 Mid Tom,
// 6 Hi Tom, 7 Closed Hat, 8 Open Hat, 9 Tambourine, 10 Crash, 11 Ride.
std::vector<MovedDrumLine>& movedDrumLines()
{
    static std::vector<MovedDrumLine> m;
    return m;
}

/** Turns an old arp (chord-tone rows) or bass (degree) drum line into kit pieces. */
static void appendMovedDrumLines (std::vector<ArpPreset>& v)
{
    (void) arpPresets(); (void) bassPresets();   // makes sure both lists have handed over their drum lines
    static std::deque<std::string> store;        // keeps the converted strings alive
    for (auto& m : movedDrumLines())
    {
        bool dup = false;
        for (auto& x : v) if (m.name == x.name) dup = true;
        if (dup) continue;
        // the main hit of percussion lines becomes the matching kit piece
        int hiRow = 2, midRow = 5, loRow = 4;
        auto has = [&] (const char* w) { return m.name.find (w) != std::string::npos; };
        if (has ("Tambourine")) hiRow = 9;
        else if (has ("Castanet") || has ("Woodblock") || has ("Temple") || has ("Anvil") || has ("Clock")) hiRow = 1;
        else if (has ("Gong") || has ("Cymbal")) hiRow = 10;
        else if (has ("Bell")) hiRow = 11;
        else if (has ("Timpani")) { hiRow = 5; midRow = 4; }
        else if (has ("Frame") || has ("Hand") || has ("Bodhran")) { hiRow = 6; midRow = 5; }
        auto mapRow = [&] (int r) -> int
        {
            if (m.fromBass)
            {
                if (r <= -3) return loRow;
                if (r == 0) return has ("Gong") || has ("Cymbal") ? hiRow : (has ("Timpani") ? 4 : 0);
                if (r >= 7) return hiRow;
                if (r >= 4) return midRow;
                return 6;
            }
            switch (r)
            {
                case 0: return has ("Gong") ? hiRow : 0;
                case 1: return loRow;
                case 2: return midRow;
                case 3: return hiRow;
                case 4: return 6;
                default: return 3;
            }
        };
        std::string out, tok;
        std::istringstream is (m.steps);
        while (is >> tok)
        {
            if (tok == "|") continue;
            std::string t;
            if (tok == "." || tok == "_" || tok == "-") t = ".";
            else
            {
                std::istringstream rs (tok);
                std::string r;
                std::vector<int> rows;
                while (std::getline (rs, r, '+'))
                {
                    int x = mapRow (std::stoi (r));
                    if (std::find (rows.begin(), rows.end(), x) == rows.end()) rows.push_back (x);
                }
                for (int x : rows) t += (t.empty() ? "" : "+") + std::to_string (x);
            }
            out += (out.empty() ? "" : " ") + t;
        }
        store.push_back (m.category);
        const char* cat = store.back().c_str();
        store.push_back (m.name);
        const char* name = store.back().c_str();
        store.push_back (out);
        v.push_back ({ cat, name, m.rate, store.back().c_str() });
    }
}

const std::vector<ArpPreset>& drumPresets()
{
    using R = Rate;
    static const std::vector<ArpPreset> p = [] { std::vector<ArpPreset> v = {
        { "Battle & War", "War March",          R::Sixteenth, "0 . . . 2 . . . 0 . 0 . 2 . 2 2" },
        { "Battle & War", "Battle Drive",       R::Sixteenth, "0+7 . 7 . 2+7 . 7 0 0+7 . 7 . 2+7 . 7 7" },
        { "Battle & War", "Charge!",            R::Sixteenth, "0+2 . 2 2 0+2 . 2 2 0+2 . 2 2 0+2 2 2 2" },
        { "Battle & War", "Timpani Thunder",      R::Sixteenth, "0 . . 4 0 . 4 . 0 . 5 . 6 5 4 0" },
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
    };
    // v9 grooves
    std::vector<ArpPreset> v9 = {
        { "Monster Intros", "Lizardmen Drums",      R::Sixteenth, "0 . 4 . 0 0 5 . 0 . 4 . 6 5 4 ." },
        { "Monster Intros", "Golem Footfalls",      R::Eighth,    "0+10 . . . 0 . . . 0+4 . . . 0 . 4 4" },
        { "Monster Intros", "Werewolf Pounce",      R::Sixteenth, "0 . . 0 2 . 0 . 0 0 . 0 2 . 2 2" },
        { "Monster Intros", "Cyclops Rampage",      R::Sixteenth, "0+10 . 0 . 2 . 0 . 0 . 0 0 2 . 4 4" },
        { "Spooky & Undead", "Skeleton Warrior Drums", R::Sixteenth, "0 . 1 . 2 . 1 . 0 . 1 1 2 . 1 ." },
        { "Spooky & Undead", "Ghoul Heartbeat",     R::Eighth,    "0 0 . . . . . . 0 0 . . . . . ." },
        { "Spooky & Undead", "Wight Funeral Toll",  R::Quarter,   "0+11 . . . 0 . . ." },
        { "Tavern", "Tavern Stomp & Clap",          R::Eighth,    "0 3 0 3 0 3 0 3+9" },
        { "Tavern", "Jig Tambourine",               R::EighthT,   "0 9 9 2 9 9 0 9 9 2 9 9" },
        { "Tavern", "Mead Hall Thump",              R::Sixteenth, "0 . 9 . 2 . 9 . 0 0 9 . 2 . 9 9" },
        { "Royal & Ceremonial", "Fanfare Snare Roll", R::Sixteenth, "0+10 . 2 2 2 2 2 2 0 . 2 . 2 2 2 2" },
        { "Royal & Ceremonial", "Throne Room Timpani", R::Eighth,  "4 . 4 5 4 . . . 4 . 4 5 6 . 4 ." },
        { "Rest & Respite", "Soft Fountain Chimes", R::Eighth,    "11 . . . . . 9 . . . 11 . . . . ." },
        { "Rest & Respite", "Hearth Brushes",       R::Eighth,    "0 7 . 7 1 7 . 7" },
        { "Battle & War", "Gathering Armies",       R::Sixteenth, "0 . . . 0 . . . 0 . 0 . 4 4 5 5" },
        { "Battle & War", "Low Toms Before Battle", R::Sixteenth, "4 . . 4 . . 4 . 5 . . 5 . . 4 4" },
        { "Baroque", "Baroque Timpani Cadence",     R::Eighth,    "4 . 5 . 4 . . . 4 4 5 . 4 . . ." },
        { "Shops & Merchants", "Shop Bell Shuffle", R::EighthT,   "0 . 1 2 . 1 0 . 1 2 . 11" },
        // v11
        { "Spooky & Cursed", "Mummy Procession",    R::Sixteenth, "0 . . 4 . . 5 . 0 . . 4 . 1 5 ." },
        { "Spooky & Cursed", "Witch's Hut Knocks",  R::Eighth,    "1 . . 1 . 1 . . 1 . . 1 . 1 9 ." },
        { "Spooky & Cursed", "Graveyard Toll",      R::Quarter,   "0+11 . . . 4 . . ." },
        { "Spooky & Cursed", "Haunted Forest Steps", R::Eighth,   "0 . . . 4 . . 1 0 . . . 5 . 1 ." },
        { "Spooky & Cursed", "Horseman Gallop",     R::Sixteenth, "0 . 4 4 0 . 4 4 0 . 4 4 0 . 5 5" },
        { "Monster Intros", "Swamp Thump",          R::Eighth,    "0 . . 0 . . 4 . 0 . . 0 . 4 4 ." },
        { "Monster Intros", "Treant Footsteps",     R::Quarter,   "0+4 . 4 . 0+4 . 5 4" },
        { "Monster Intros", "Gorgon Rattle",        R::Sixteenth, "1 1 . 1 . . 1 1 . 1 . . 9 . 1 ." },
        { "Battle & War", "Charge Gallop",          R::Sixteenth, "0+10 . 2 2 0 . 2 2 0 . 2 2 0 2 2 2" },
        { "Battle & War", "Barbarian War Drums",    R::Sixteenth, "0 . 4 4 0 . 5 5 0 0 4 4 6 5 4 0" },
        { "Royal & Ceremonial", "Knight's Tournament", R::Sixteenth, "0 . 2 . 2 2 2 . 0 . 2 . 2 2 2 2" },
        { "Rest & Respite", "Faerie Tambourine",    R::Sixteenth, "9 . . 9 . . 9 . 9 . . 9 . 9 . ." },
        { "Rest & Respite", "Library Clock",        R::Eighth,    "1 . 1 . 1 . 1 ." },
        { "Rest & Respite", "Ambient Mallet Pulse", R::Quarter,   "11 . . . 4 . . ." },
    };
    v.insert (v.end(), v9.begin(), v9.end());
    appendMovedDrumLines (v);
    regroupByCategory (v); return v; }();
    return p;
}

int presetBars (const ArpPreset& p, TimeSig ts)
{
    std::istringstream is (p.steps); std::string t; int n = 0;
    while (is >> t) ++n;
    const int per = stepsPerBar (ts, p.rate);
    return std::clamp ((n + per - 1) / std::max (1, per), 1, kMaxBars);
}
