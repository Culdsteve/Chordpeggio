// v11 additions. Melody / Counter degrees count from the tonic (7 = octave), Bass degrees from the
// chord root. "_" holds, "." rests, "|" separates bars (optional).
#if defined (CP_MELODY_V11)
        // ---- Spooky & Cursed
        { "Spooky & Cursed", "Mummy's Curse",        R::Eighth, "0 1 _ 0 4 _ 3 _ | 1 _ 0 _ _ _ . . | 4 5 _ 4 3 _ 1 _ | 0 _ _ _ _ _ _ ." },
        { "Spooky & Cursed", "Witch's Brew",         R::Eighth, "4 _ 3 2 _ 1 0 _ | 2 _ _ 1 0 _ -1 _ | 0 _ 2 4 _ 6 7 _ | 6 _ _ _ 4 _ _ ." },
        { "Spooky & Cursed", "Graveyard Lament",     R::Quarter, "4 _ 3 _ | 2 _ _ _ | 1 _ 2 _ | 0 _ _ _" },
        { "Spooky & Cursed", "Whispering Branches",  R::Eighth, "7 _ _ 6 4 _ _ _ | 5 _ 4 _ 2 _ _ _ | 3 _ _ 2 0 _ _ _ | 1 _ _ _ _ _ . ." },
        { "Spooky & Cursed", "Midnight Ride",        R::Sixteenth, "0 . 0 1 3 . 1 0 -1 . 0 . 1 . 3 . | 4 . 3 1 0 . -1 . 0 _ _ _ . . . ." },
        // ---- Monster Intros
        { "Monster Intros", "Bog Lurker",            R::Eighth, "0 _ _ 1 0 _ . . | -2 _ _ _ -1 _ 0 _ | 0 _ _ 1 3 _ 1 _ | 0 _ _ _ _ _ _ ." },
        { "Monster Intros", "Gorgon's Stare",        R::Eighth, "4 _ 5 _ 4 _ 1 _ | 0 _ _ _ . . . . | 4 _ 5 _ 7 _ 8 _ | 7 _ _ _ _ _ . ." },
        { "Monster Intros", "Treant's Slow Song",    R::Quarter, "0 _ 2 _ | 4 _ _ _ | 3 _ 2 _ | 0 _ _ _" },
        // ---- Heroes & Battle
        { "Heroes & Battle", "Sound the Charge",     R::Sixteenth, "0 . 0 0 4 _ _ . 4 . 4 4 7 _ _ _ | 7 . 7 7 9 _ 7 _ 4 _ _ _ 0 _ _ ." },
        { "Heroes & Battle", "Barbarian Warcry",     R::Eighth, "0 _ 0 3 4 _ 3 _ | 0 _ _ _ -1 _ _ _ | 0 _ 0 3 4 _ 6 _ | 7 _ _ _ _ _ . ." },
        { "Heroes & Battle", "Oath of the Knight",   R::Eighth, "0 _ _ 4 7 _ _ _ | 6 _ 5 _ 4 _ _ _ | 5 _ _ 4 2 _ 4 _ | 0 _ _ _ _ _ _ ." },
        // ---- Cozy & Magical
        { "Cozy & Magical", "Wizard's Kettle",       R::Eighth, "0 2 4 7 _ 6 4 _ | 5 _ 4 _ 2 _ _ _ | 3 4 5 _ 4 3 2 _ | 0 _ _ _ _ _ . ." },
        { "Cozy & Magical", "Faerie Ring Dance",     R::Sixteenth, "7 9 11 9 7 . 4 . 5 7 9 7 5 . 2 . | 4 5 7 5 4 . 2 . 0 _ _ _ . . . ." },
        { "Cozy & Magical", "Tomes and Candlelight", R::Eighth, "4 _ 5 4 2 _ 0 _ | 1 _ 2 _ 4 _ _ _ | 5 _ 4 _ 2 _ 1 _ | 0 _ _ _ _ _ _ ." },
        // ---- Relaxing Ambient
        { "Relaxing Ambient", "Drifting Clouds",     R::Quarter, "4 _ _ _ | 2 _ _ _ | 3 _ _ _ | 1 _ _ _" },
        { "Relaxing Ambient", "Lantern Glow",        R::Eighth, "7 _ _ _ _ _ 4 _ | 5 _ _ _ _ _ _ _ | 4 _ _ _ _ _ 2 _ | 4 _ _ _ _ _ _ ." },
#elif defined (CP_BASS_V11)
        { "Spooky & Cursed", "Mummy Sand Pulse",     R::Eighth, "0 . 0 . 1 . 0 . | 0 . 0 . -1 . 0 ." },
        { "Spooky & Cursed", "Cauldron Bubble Bass", R::Eighth, "0 _ . 0 4 _ . 4 | 0 _ . 0 3 _ 1 ." },
        { "Spooky & Cursed", "Graveyard Pedal",      R::Quarter, "0 _ _ _ | -3 _ _ _" },
        { "Spooky & Cursed", "Haunted Root Creep",   R::Quarter, "0 _ -1 _ | 0 _ 1 _" },
        { "Spooky & Cursed", "Horseman Gallop Bass", R::Sixteenth, "0 . 0 0 0 . 0 0 1 . 1 1 0 . 0 0" },
        { "Monster Lair", "Swamp Slither Bass",      R::Eighth, "0 _ _ -1 0 _ _ 1" },
        { "Monster Lair", "Treant Roots",            R::Quarter, "0 _ _ _ | -3 _ _ _ | -2 _ _ _ | 0 _ _ _" },
        { "Monster Lair", "Gorgon Coil Bass",        R::Eighth, "0 1 0 . 0 1 3 1" },
        { "Heroes & Battle", "Charge Gallop Bass",   R::Sixteenth, "0 . 0 0 0 . 0 0 0 . 0 0 4 . 4 4" },
        { "Heroes & Battle", "Barbarian Pound",      R::Eighth, "0 0 . 0 0 . 0 ." },
        { "Heroes & Battle", "Knight's March Bass",  R::Quarter, "0 _ 4 _" },
        { "Cozy & Magical", "Cottage Walking Bass",  R::Quarter, "0 2 4 2" },
        { "Cozy & Magical", "Faerie Skip Bass",      R::Eighth, "0 . 4 . 7 . 4 ." },
        { "Cozy & Magical", "Library Steps Bass",    R::Quarter, "0 _ 2 4" },
        { "Relaxing Ambient", "Ambient Root Swell",  R::Quarter, "0 _ _ _ | _ _ _ _" },
#elif defined (CP_COUNTER_V11)
        { "Spooky & Cursed", "Witch's Cackle Answer", R::Eighth, ". . . . 7 6 4 _ | . . . . 6 4 2 _ | . . . . 5 4 3 _ | 2 _ _ _ _ _ . ." },
        { "Spooky & Cursed", "Graveyard Toll Answer", R::Quarter, ". _ 0 _ | . _ -1 _ | . _ 0 _ | -3 _ _ _" },
        { "Heroes & Battle", "Knight's Horn Answer",  R::Eighth, ". . . . 4 _ 7 _ | 6 _ _ _ _ _ . . | . . . . 2 _ 4 _ | 2 _ _ _ _ _ . ." },
        { "Cozy & Magical", "Faerie Echo",            R::Eighth, ". . 9 _ 7 _ . . | . . 7 _ 5 _ . . | . . 6 _ 4 _ . . | 4 _ _ _ _ _ . ." },
        { "Cozy & Magical", "Library Whisper",        R::Quarter, "2 _ _ _ | 3 _ _ _ | 2 _ _ _ | 1 _ _ _" },
        { "Relaxing Ambient", "Soft Swell Answer",    R::Quarter, "_ _ 4 _ | _ _ 5 _ | _ _ 4 _ | 2 _ _ _" },
#endif
