// v9 additions. Melody / Counter degrees count from the tonic (7 = octave), Bass degrees from the
// chord root. "_" holds, "." rests, "|" separates bars (optional).
#if defined (CP_MELODY_V9)
        // ---- Rest & Respite
        { "Rest & Respite", "Fountain of Renewal",   R::Eighth, "4 _ _ _ 2 _ 4 _ | 7 _ _ _ _ _ . . | 5 _ _ _ 4 _ 2 _ | 4 _ _ _ _ _ _ ." },
        { "Rest & Respite", "Innkeeper's Lullaby",   R::Eighth, "2 _ 4 _ 5 _ 4 _ | 2 _ _ _ _ _ . . | 1 _ 2 _ 4 _ 2 _ | 0 _ _ _ _ _ _ ." },
        { "Rest & Respite", "Sanctuary Bells",       R::Quarter, "7 _ 4 _ | 5 _ 2 _ | 4 _ 0 _ | 2 _ _ _" },
        { "Rest & Respite", "Quiet Smithy",          R::Eighth, ". . 4 5 7 _ _ _ | 5 _ 4 _ 2 _ _ _ | . . 2 4 5 _ _ _ | 4 _ _ _ _ _ . ." },
        // ---- Elven Forest
        { "Elven Forest", "Elvenwood Flute",         R::Eighth, "4 _ 5 7 _ _ 9 _ | 7 _ _ _ 5 _ 4 _ | 2 _ 4 5 _ _ 7 _ | 4 _ _ _ _ _ _ ." },
        { "Elven Forest", "Leaves on the Wind",      R::Sixteenth, "7 _ 9 _ 11 _ 9 7 _ _ 6 _ 4 _ _ _ | 5 _ 7 _ 9 _ 7 5 _ _ 4 _ 2 _ _ _" },
        { "Elven Forest", "Moonlit Clearing",        R::Eighth, "9 _ _ _ 7 _ _ _ | 8 _ 7 _ 5 _ _ _ | 4 _ _ _ 5 _ _ _ | 7 _ _ _ _ _ _ _" },
        { "Elven Forest", "Silverbirch Song",        R::Eighth, "0 _ 2 4 _ _ 6 _ | 7 _ _ _ 6 4 _ _ | 5 _ 4 2 _ _ 1 _ | 2 _ _ _ _ _ _ ." },
        // ---- Baroque
        { "Baroque", "Court Gavotte",                R::Eighth, ". . 4 _ 5 4 3 2 | 3 _ 1 _ 4 _ _ _ | . . 2 _ 3 2 1 0 | 1 _ -1 _ 0 _ _ _" },
        { "Baroque", "Harpsichord Air",              R::Sixteenth, "7 _ 6 5 4 _ 5 _ 6 _ 5 4 3 _ 4 _ | 5 _ 4 3 2 _ 3 _ 4 _ _ _ _ _ . ." },
        { "Baroque", "Little Fugue",                 R::Sixteenth, "4 _ _ _ 7 _ _ _ 6 5 6 4 5 _ _ _ | 4 3 4 2 3 _ _ _ 2 1 2 0 1 _ 0 _" },
        // ---- Shops & Merchants
        { "Shops & Merchants", "Welcome, Traveler!", R::Eighth, "0 2 4 _ 2 4 7 _ | 5 4 2 _ 4 _ _ _ | 0 2 4 _ 2 4 7 _ | 9 _ 7 _ 4 _ _ ." },
        { "Shops & Merchants", "Potions and Charms", R::Sixteenth, "7 . 5 . 4 . 5 . 7 _ _ _ 9 _ _ _ | 7 . 5 . 4 . 2 . 4 _ _ _ . . . ." },
        { "Shops & Merchants", "Haggling Tune",      R::Eighth, "4 4 5 _ 4 2 0 _ | 2 2 4 _ 2 _ . . | 4 4 5 _ 7 5 4 _ | 2 _ 0 _ _ _ . ." },
        // ---- Tavern & Village
        { "Tavern & Village", "Brewer's Reel",       R::Sixteenth, "0 2 4 2 0 2 4 7 5 4 2 4 5 _ 4 _ | 0 2 4 2 0 2 4 7 9 7 5 4 2 _ 0 _" },
        { "Tavern & Village", "One More Round",      R::Eighth, "4 _ 4 5 4 _ 2 _ | 0 _ 2 _ 4 _ _ _ | 5 _ 5 7 5 _ 4 _ | 2 _ _ _ _ _ . ." },
        // ---- Royal Fanfares
        { "Royal Fanfares", "Fanfare for the Crown", R::Sixteenth, "0 . 0 0 4 . 4 4 7 _ _ _ 7 . 9 . | 7 _ _ _ 4 _ _ _ 7 _ _ _ _ _ . ." },
        { "Royal Fanfares", "Throne Room Herald",    R::Eighth, "0 _ 0 4 _ 4 7 _ | 7 _ _ _ 9 _ 7 _ | 5 _ 5 4 _ 4 2 _ | 0 _ _ _ _ _ . ." },
        // ---- Monster Intros
        { "Monster Intros", "Lizardman Warcry",      R::Sixteenth, "0 . 1 . 0 . . . 3 . 1 . 0 . . . | 4 . 3 . 1 . 0 . -1 _ _ _ 0 _ _ _" },
        { "Monster Intros", "The Golem Rises",       R::Quarter, "0 _ 0 1 | 0 _ _ _ | 3 _ 1 _ | 0 _ _ _" },
        { "Monster Intros", "Howl at the Moon",      R::Eighth, "4 _ _ 7 _ _ 6 _ | 4 _ _ _ _ _ . . | 3 _ _ 6 _ _ 5 _ | 4 _ _ _ _ _ . ." },
        { "Monster Intros", "Cyclops Charge",        R::Eighth, "0 0 . 0 1 _ 0 _ | 3 _ 1 _ 0 _ . . | 0 0 . 0 4 _ 3 _ | 1 _ 0 _ _ _ . ." },
        // ---- Undead & Haunted
        { "Undead & Haunted", "Ghoul's Dance",       R::EighthT, "0 1 0 3 _ 1 0 _ _ . . . | 4 3 1 0 _ _ 1 _ _ . . ." },
        { "Undead & Haunted", "Wight's Lament",      R::Eighth, "4 _ _ _ 3 _ _ _ | 1 _ _ _ 0 _ _ _ | 1 _ _ 3 4 _ _ _ | 5 _ 4 _ _ _ _ ." },
        { "Undead & Haunted", "Bones Rise Again",    R::Sixteenth, "0 . 0 . 1 . 0 . 3 _ 1 _ 0 _ . . | 4 . 4 . 5 . 4 . 3 _ 1 _ 0 _ . ." },
#elif defined (CP_BASS_V9)
        // ---- Rest & Respite
        { "Rest & Respite", "Resting Roots",         R::Quarter, "0 _ _ _ | 0 _ _ _ | 0 _ _ _ | 0 _ _ _" },
        { "Rest & Respite", "Soft Root Fifth",       R::Quarter, "0 _ 4 _ | 0 _ 4 _" },
        { "Rest & Respite", "Fountain Pulse",        R::Eighth, "0 _ _ 0 4 _ _ _ | 0 _ _ 0 2 _ _ _" },
        // ---- Baroque
        { "Baroque", "Walking Continuo",             R::Eighth, "0 2 4 2 0 -1 -3 -1 | 0 2 4 5 4 2 1 -1" },
        { "Baroque", "Ground Bass",                  R::Quarter, "0 -1 -2 -3 | -4 -5 -3 -4" },
        { "Baroque", "Harpsichord Octaves",          R::Eighth, "0 7 0 7 0 7 0 7" },
        // ---- Tavern & Village
        { "Tavern & Village", "Oompah Tavern",       R::Quarter, "0 . 4 . | 0 . 4 ." },
        { "Tavern & Village", "Barrel Roll Bass",    R::Eighth, "0 _ 4 _ 2 _ 4 _ | 0 _ 4 _ 7 _ 4 _" },
        // ---- Shops & Merchants
        { "Shops & Merchants", "Shopkeeper Stroll",  R::Eighth, "0 . 2 . 4 . 2 . | 0 . 4 . 7 . 4 ." },
        // ---- Battle Ostinato: low strings getting ready for battle
        { "Battle Ostinato", "Pre-Battle Pulse",     R::Sixteenth, "0 0 0 0 0 0 0 0 0 0 0 0 1 1 -1 -1" },
        { "Battle Ostinato", "Low Strings Resolve",  R::Eighth, "0 0 0 0 0 0 1 -1 | 0 0 0 0 0 0 2 1" },
        { "Battle Ostinato", "Marching Cellos",      R::Eighth, "0 . 0 0 . 0 0 . | 0 . 0 0 4 _ 2 _" },
        // ---- Monster Lair
        { "Monster Lair", "Golem Steps",             R::Quarter, "0 _ . 0 | 1 _ . 0" },
        { "Monster Lair", "Werewolf Chase Bass",     R::Sixteenth, "0 . 0 0 . 0 0 . 0 . 0 0 1 . 2 ." },
        { "Monster Lair", "Swamp Creep",             R::Eighth, "0 1 0 . 0 1 3 . | 0 1 0 . -1 . 0 ." },
        // ---- Undead & Haunted
        { "Undead & Haunted", "Crypt Pedal",         R::Quarter, "0 _ _ _ | 1 _ _ _ | 0 _ _ _ | -1 _ _ _" },
        { "Undead & Haunted", "Skeleton Shuffle",    R::Eighth, "0 . 4 . 1 . 4 . | 0 . 4 . 3 . 1 ." },
#elif defined (CP_COUNTER_V9)
        // ---- Rest & Respite
        { "Rest & Respite", "Pad Breath",            R::Quarter, "2 _ _ _ | 4 _ _ _ | 3 _ _ _ | 2 _ _ _" },
        { "Rest & Respite", "Fountain Echo",         R::Eighth, ". . . . 4 _ _ _ | 2 _ _ _ _ _ _ _ | . . . . 5 _ _ _ | 4 _ _ _ _ _ _ _" },
        // ---- Elven & Mystic
        { "Elven & Mystic", "Forest Strings Answer", R::Eighth, "7 _ _ _ _ _ 6 _ | 4 _ _ _ _ _ 5 _ | 6 _ _ _ _ _ 4 _ | 2 _ _ _ _ _ _ ." },
        { "Elven & Mystic", "Flute Descant Weave",   R::Eighth, "9 _ 7 _ 9 _ 11 _ | 9 _ _ _ _ _ _ _ | 8 _ 7 _ 6 _ 7 _ | 7 _ _ _ _ _ _ ." },
        // ---- Baroque
        { "Baroque", "Continuo Answer",              R::Eighth, "2 _ 1 _ 2 _ 0 _ | -1 _ 0 _ 1 _ _ _ | 2 _ 3 _ 4 _ 2 _ | 0 _ _ _ _ _ _ ." },
        { "Baroque", "Imitation at the Fifth",       R::Sixteenth, ". . . . . . . . 4 _ 3 4 2 _ 0 _ | 1 2 3 4 5 _ 4 _ 3 _ 2 _ 1 _ _ _" },
        // ---- Royal & Noble
        { "Royal & Noble", "Trombone Countertheme",  R::Eighth, "0 _ _ _ 2 _ _ _ | 4 _ _ _ 3 _ 2 _ | 0 _ _ _ 4 _ _ _ | 2 _ _ _ _ _ _ ." },
        { "Royal & Noble", "Horn Echo Fanfare",      R::Eighth, ". . . . 0 0 4 _ | . . . . 4 4 7 _ | . . . . 5 5 4 _ | 2 _ _ _ _ _ _ ." },
        // ---- Battle Counterlines
        { "Battle Counterlines", "Low Strings Brace", R::Eighth, "0 _ _ _ -1 _ _ _ | -2 _ _ _ -3 _ _ _ | -2 _ _ _ -1 _ _ _ | 0 _ _ _ _ _ _ ." },
        { "Battle Counterlines", "Monster Approaches", R::Quarter, "0 _ 1 _ | 0 _ -1 _ | 0 _ 1 _ | 3 _ _ _" },
        // ---- Tavern & Village
        { "Tavern & Village", "Squeezebox Answer",   R::Eighth, ". . 2 3 4 _ 2 _ | 0 _ _ _ _ _ . . | . . 4 5 7 _ 5 _ | 4 _ _ _ _ _ . ." },
#endif
