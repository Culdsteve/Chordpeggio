// v12 sounds: modal synthesis (struck bells, bars, glass, tines, drums and gongs that ring the way
// real ones do) and granular clouds (evolving pads, frozen choirs, sparkling dust, spirit swarms).
        cat = "Modal Bells & Percussion";
        auto modal = [] (SynthParams& p, ModalMaterial m, float decay, float damp, float hard, float spread)
        {
            p.waveA = (int) W::Modal; p.mixB = 0; p.modalMaterial = (int) m; p.modalDecay = decay; p.modalDamp = damp;
            p.modalHardness = hard; p.modalSpread = spread;
            p.cutoff = 1.0f; p.resonance = 0; p.filterEnv = 0; p.keyTrack = 0; p.drive = 0;
            p.aA = 0.001f; p.aD = 6.0f; p.aS = 0.9f; p.aR = 4.0f; p.chorus = 0; p.delay = 0; p.reverb = 0.35f; p.roomSize = 0.7f;
        };
        add ("Modal Church Bell", [=] (SynthParams& p) { modal (p, ModalMaterial::Bell, 0.85f, 0.35f, 0.55f, 0.0f); p.aR = 6.0f; p.reverb = 0.5f; p.roomSize = 0.9f; p.gain = 0.6f; });
        add ("Modal Tubular Bells", [=] (SynthParams& p) { modal (p, ModalMaterial::Bell, 0.7f, 0.42f, 0.65f, 0.02f); p.gain = 0.6f; });
        add ("Modal Handbell Choir", [=] (SynthParams& p) { modal (p, ModalMaterial::Bell, 0.52f, 0.5f, 0.45f, 0.0f); p.chorus = 0.3f; p.reverb = 0.45f; p.gain = 0.6f; });
        add ("Modal Celesta", [=] (SynthParams& p) { modal (p, ModalMaterial::Glass, 0.36f, 0.6f, 0.35f, 0.0f); p.aR = 2.0f; p.gain = 0.6f; });
        add ("Modal Glass Bowl", [=] (SynthParams& p) { modal (p, ModalMaterial::Glass, 0.8f, 0.3f, 0.12f, 0.0f); p.reverb = 0.6f; p.roomSize = 0.85f; p.gain = 0.6f; });
        add ("Modal Crystal Chimes", [=] (SynthParams& p) { modal (p, ModalMaterial::Glass, 0.62f, 0.42f, 0.8f, 0.3f); p.delay = 0.2f; p.delayTime = 0.375f; p.gain = 0.55f; });
        add ("Modal Marimba", [=] (SynthParams& p) { modal (p, ModalMaterial::WoodBar, 0.34f, 0.6f, 0.35f, 0.0f); p.aR = 1.2f; p.reverb = 0.25f; p.gain = 0.65f; });
        add ("Modal Rosewood Xylophone", [=] (SynthParams& p) { modal (p, ModalMaterial::WoodBar, 0.2f, 0.5f, 0.85f, 0.0f); p.aR = 0.8f; p.reverb = 0.25f; p.gain = 0.6f; });
        add ("Modal Kalimba", [=] (SynthParams& p) { modal (p, ModalMaterial::Tine, 0.4f, 0.5f, 0.5f, 0.0f); p.aR = 1.6f; p.reverb = 0.3f; p.gain = 0.65f; });
        add ("Modal Music Box", [=] (SynthParams& p) { modal (p, ModalMaterial::Tine, 0.45f, 0.45f, 0.85f, 0.04f); p.aR = 1.8f; p.reverb = 0.4f; p.gain = 0.55f; });
        add ("Modal Concert Timpani", [=] (SynthParams& p) { modal (p, ModalMaterial::Timpani, 0.46f, 0.65f, 0.3f, 0.0f); p.aR = 2.0f; p.reverb = 0.4f; p.roomSize = 0.8f; p.gain = 0.7f; });
        add ("Modal Temple Gong", [=] (SynthParams& p) { modal (p, ModalMaterial::Gong, 0.9f, 0.25f, 0.4f, 0.2f); p.aR = 6.0f; p.reverb = 0.5f; p.roomSize = 0.9f; p.gain = 0.55f; });
        add ("Modal Singing Bowl", [=] (SynthParams& p) { modal (p, ModalMaterial::Glass, 0.95f, 0.2f, 0.08f, 0.0f); p.lfoPitch = 0.03f; p.lfoRate = 4.5f; p.aR = 6.0f; p.reverb = 0.55f; p.gain = 0.6f; });
        add ("Modal Steel Plate Clang", [=] (SynthParams& p) { modal (p, ModalMaterial::Gong, 0.55f, 0.4f, 0.9f, 0.5f); p.aR = 3.0f; p.reverb = 0.45f; p.gain = 0.5f; });

        cat = "Granular Textures";
        auto grains = [] (SynthParams& p, float table, float size, float dens, float spray, float shimmer)
        {
            p.waveA = (int) W::Grain; p.mixB = 0; p.tableA = table; p.grainSize = size; p.grainDensity = dens;
            p.grainSpray = spray; p.grainShimmer = shimmer; p.unison = 1;
            p.cutoff = 0.62f; p.resonance = 0.1f; p.filterEnv = 0; p.keyTrack = 0.2f;
            p.aA = 1.2f; p.aD = 1.5f; p.aS = 0.9f; p.aR = 2.5f; p.chorus = 0.25f; p.reverb = 0.7f; p.roomSize = 0.9f;
        };
        add ("Granular Aurora Pad", [=] (SynthParams& p) { grains (p, 0.1f, 0.55f, 0.7f, 0.35f, 0.3f); p.gain = 0.55f; });
        add ("Granular Frozen Choir", [=] (SynthParams& p) { grains (p, 0.35f, 0.6f, 0.8f, 0.25f, 0.1f); p.formant = 0.6f; p.vowel = 0.3f; p.reverb = 0.75f; p.gain = 0.55f; });
        add ("Granular Shimmer Cloud", [=] (SynthParams& p) { grains (p, 0.2f, 0.45f, 0.85f, 0.4f, 0.7f); p.delay = 0.3f; p.delayTime = 0.5f; p.delayFeedback = 0.4f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.5f; });
        add ("Granular Dust Motes", [=] (SynthParams& p) { grains (p, 0.08f, 0.08f, 0.35f, 0.7f, 0.35f); p.cutoff = 0.75f; p.aA = 0.4f; p.aS = 0.8f; p.gain = 0.8f; });
        add ("Granular Ghost Whispers", [=] (SynthParams& p) { grains (p, 0.6f, 0.35f, 0.6f, 0.9f, 0.0f); p.noise = 0.2f; p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.55f; p.resonance = 0.4f; p.lfoFilter = 0.2f; p.lfoRate = 0.3f; p.reverb = 0.8f; p.gain = 0.6f; });
        add ("Granular Dark Nebula", [=] (SynthParams& p) { grains (p, 0.72f, 0.7f, 0.7f, 0.5f, 0.15f); p.cutoff = 0.36f; p.reverb = 0.8f; p.gain = 0.75f; });
        add ("Granular Glass Rain", [=] (SynthParams& p) { grains (p, 0.05f, 0.05f, 0.55f, 0.6f, 0.5f); p.cutoff = 0.8f; p.aA = 0.3f; p.delay = 0.35f; p.delayTime = 0.375f; p.delayFeedback = 0.45f; p.gain = 0.6f; });
        add ("Granular Elven Breath", [=] (SynthParams& p) { grains (p, 0.25f, 0.5f, 0.65f, 0.3f, 0.2f); p.noise = 0.08f; p.formant = 0.3f; p.vowel = 0.8f; p.lfoFilter = 0.15f; p.lfoRate = 0.2f; p.gain = 0.55f; });
        add ("Granular Time Stop", [=] (SynthParams& p) { grains (p, 0.4f, 0.92f, 0.9f, 0.15f, 0.2f); p.aA = 2.0f; p.reverb = 0.9f; p.roomSize = 1.0f; p.gain = 0.5f; });
        add ("Granular Spirit Swarm", [=] (SynthParams& p) { grains (p, 0.5f, 0.2f, 0.9f, 0.8f, 0.4f); p.cutoff = 0.5f; p.lfoFilter = 0.3f; p.lfoRate = 0.6f; p.aA = 0.6f; p.gain = 0.7f; });
        // ---- v13: modal versions of the plucked strings, bells, mallets and bright percussion.
        // With "Modal bells & plucks" on (the default), presets, the dice and the sound menus use these.
        cat = "Modal Strings & Plucks";
        auto pluck = [=] (SynthParams& p, float decay, float damp, float hard, float spread)
        {
            modal (p, ModalMaterial::String, decay, damp, hard, spread);
            p.aD = 4.0f; p.aS = 0.85f; p.aR = 5.0f; p.reverb = 0.3f; p.roomSize = 0.6f;   // a plucked string rings on after the finger leaves
        };
        add ("Modal Concert Harp", [=] (SynthParams& p) { pluck (p, 0.72f, 0.5f, 0.3f, 0.0f); p.reverb = 0.4f; p.roomSize = 0.75f; p.gain = 0.6f; });
        add ("Modal Moon Harp", [=] (SynthParams& p) { pluck (p, 0.78f, 0.45f, 0.25f, 0.0f); p.chorus = 0.3f; p.delay = 0.2f; p.delayTime = 0.375f; p.reverb = 0.55f; p.roomSize = 0.9f; p.gain = 0.6f; });
        add ("Modal Titan Harp", [=] (SynthParams& p) { pluck (p, 0.80f, 0.42f, 0.55f, 0.03f); p.reverb = 0.5f; p.roomSize = 0.9f; p.gain = 0.6f; });
        add ("Modal Harp Bass", [=] (SynthParams& p) { pluck (p, 0.65f, 0.7f, 0.25f, 0.0f); p.reverb = 0.2f; p.gain = 0.7f; });
        add ("Modal Lute", [=] (SynthParams& p) { pluck (p, 0.55f, 0.68f, 0.55f, 0.0f); p.aR = 3.0f; p.reverb = 0.25f; p.gain = 0.6f; });
        add ("Modal Lute Bright", [=] (SynthParams& p) { pluck (p, 0.55f, 0.55f, 0.75f, 0.0f); p.aR = 3.0f; p.reverb = 0.25f; p.gain = 0.6f; });
        add ("Modal Elven Lute", [=] (SynthParams& p) { pluck (p, 0.62f, 0.6f, 0.5f, 0.0f); p.chorus = 0.35f; p.reverb = 0.45f; p.roomSize = 0.85f; p.gain = 0.6f; });
        add ("Modal Mandolin", [=] (SynthParams& p) { pluck (p, 0.50f, 0.6f, 0.85f, 0.0f); p.chorus = 0.3f; p.aR = 2.0f; p.gain = 0.6f; });
        add ("Modal Hammered Dulcimer", [=] (SynthParams& p) { pluck (p, 0.68f, 0.45f, 0.82f, 0.05f); p.chorus = 0.3f; p.reverb = 0.35f; p.gain = 0.55f; });
        add ("Modal Fairy Dulcimer", [=] (SynthParams& p) { pluck (p, 0.72f, 0.4f, 0.8f, 0.04f); p.chorus = 0.4f; p.delay = 0.25f; p.delayTime = 0.375f; p.reverb = 0.5f; p.gain = 0.55f; });
        add ("Modal Harpsichord", [=] (SynthParams& p) { pluck (p, 0.58f, 0.32f, 0.97f, 0.0f); p.aR = 0.9f; p.reverb = 0.25f; p.gain = 0.5f; });
        add ("Modal Kantele", [=] (SynthParams& p) { pluck (p, 0.74f, 0.5f, 0.5f, 0.02f); p.reverb = 0.4f; p.gain = 0.6f; });
        add ("Modal Crystal Lyre", [=] (SynthParams& p) { pluck (p, 0.74f, 0.35f, 0.6f, 0.0f); p.chorus = 0.25f; p.reverb = 0.5f; p.roomSize = 0.85f; p.gain = 0.55f; });
        add ("Modal Elven Zither", [=] (SynthParams& p) { pluck (p, 0.72f, 0.42f, 0.7f, 0.02f); p.chorus = 0.35f; p.reverb = 0.45f; p.gain = 0.55f; });
        add ("Modal Pizzicato", [=] (SynthParams& p) { pluck (p, 0.30f, 0.78f, 0.4f, 0.0f); p.aR = 0.5f; p.reverb = 0.35f; p.roomSize = 0.75f; p.gain = 0.65f; });
        add ("Modal Contrabass Pizzicato", [=] (SynthParams& p) { pluck (p, 0.38f, 0.85f, 0.3f, 0.0f); p.aR = 0.6f; p.reverb = 0.2f; p.gain = 0.75f; });
        cat = "Modal Bells & Percussion";
        add ("Modal Glockenspiel", [=] (SynthParams& p) { modal (p, ModalMaterial::Glass, 0.5f, 0.38f, 0.95f, 0.0f); p.aR = 2.5f; p.gain = 0.5f; });
        add ("Modal Starglass Marimba", [=] (SynthParams& p) { modal (p, ModalMaterial::WoodBar, 0.42f, 0.5f, 0.55f, 0.0f); p.chorus = 0.3f; p.delay = 0.2f; p.delayTime = 0.375f; p.reverb = 0.45f; p.gain = 0.65f; });
        add ("Modal Rune Kalimba", [=] (SynthParams& p) { modal (p, ModalMaterial::Tine, 0.48f, 0.45f, 0.55f, 0.02f); p.chorus = 0.3f; p.reverb = 0.45f; p.gain = 0.6f; });
        add ("Modal Spirit Bells", [=] (SynthParams& p) { modal (p, ModalMaterial::Bell, 0.62f, 0.5f, 0.4f, 0.0f); p.chorus = 0.35f; p.reverb = 0.6f; p.roomSize = 0.9f; p.gain = 0.55f; });
        add ("Modal Fog Bells", [=] (SynthParams& p) { modal (p, ModalMaterial::Bell, 0.75f, 0.6f, 0.25f, 0.0f); p.cutoff = 0.6f; p.reverb = 0.7f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("Modal Bone Chimes", [=] (SynthParams& p) { modal (p, ModalMaterial::WoodBar, 0.3f, 0.4f, 0.9f, 0.35f); p.reverb = 0.55f; p.roomSize = 0.9f; p.gain = 0.55f; });
        add ("Modal Crystal Cave", [=] (SynthParams& p) { modal (p, ModalMaterial::Glass, 0.7f, 0.35f, 0.7f, 0.1f); p.delay = 0.3f; p.delayTime = 0.5f; p.delayFeedback = 0.45f; p.reverb = 0.6f; p.gain = 0.5f; });
        add ("Modal Anvil", [=] (SynthParams& p) { modal (p, ModalMaterial::Gong, 0.42f, 0.55f, 1.0f, 0.6f); p.aR = 2.0f; p.reverb = 0.3f; p.gain = 0.5f; });
        add ("Modal Woodblock", [=] (SynthParams& p) { modal (p, ModalMaterial::WoodBar, 0.05f, 0.7f, 0.9f, 0.2f); p.aR = 0.3f; p.reverb = 0.2f; p.gain = 0.7f; });
        add ("Modal Triangle", [=] (SynthParams& p) { modal (p, ModalMaterial::Gong, 0.55f, 0.15f, 1.0f, 0.15f); p.aR = 3.0f; p.reverb = 0.35f; p.gain = 0.4f; });
