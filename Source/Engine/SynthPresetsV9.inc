// v9 sounds (each list is re-grouped by category afterwards): synth pads, fantasy instruments,
// royal brass, low strings, elven woodwinds, baroque and tavern keys, magic / dungeon / monster FX.
        cat = "Synth Pads";
        add ("Moonlit Saw Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.11f; p.mixB = 0.5f; p.unison = 4; p.detune = 0.2f;
            p.cutoff = 0.38f; p.resonance = 0.15f; p.filterEnv = 0.08f; p.keyTrack = 0.4f; p.lfoFilter = 0.1f; p.lfoRate = 0.25f;
            p.aA = 1.0f; p.aD = 1.5f; p.aS = 0.85f; p.aR = 2.0f; p.chorus = 0.6f; p.reverb = 0.7f; p.roomSize = 0.9f; p.gain = 0.5f; });
        add ("Glass Choir Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.75f; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.3f; p.unison = 3; p.detune = 0.1f;
            p.formant = 0.5f; p.vowel = 0.15f; p.cutoff = 0.6f; p.aA = 0.9f; p.aD = 1.2f; p.aS = 0.85f; p.aR = 2.2f;
            p.chorus = 0.5f; p.reverb = 0.75f; p.roomSize = 0.95f; p.gain = 0.5f; });
        add ("Warm Analog Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.pulseWidth = 0.45f; p.fineB = 0.08f; p.mixB = 0.4f; p.sub = 0.2f;
            p.unison = 3; p.detune = 0.14f; p.cutoff = 0.32f; p.resonance = 0.2f; p.filterEnv = 0.15f; p.fA = 0.8f; p.fD = 1.5f; p.fS = 0.5f;
            p.aA = 0.7f; p.aD = 1.0f; p.aS = 0.9f; p.aR = 1.6f; p.chorus = 0.55f; p.reverb = 0.55f; p.roomSize = 0.75f; p.gain = 0.5f; });
        add ("Shimmer Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Sine; p.semiB = 12; p.fineB = 0.05f; p.mixB = 0.45f; p.unison = 4; p.detune = 0.15f;
            p.cutoff = 0.55f; p.lfoFilter = 0.12f; p.lfoRate = 0.4f; p.aA = 1.2f; p.aD = 1.5f; p.aS = 0.8f; p.aR = 2.5f;
            p.delay = 0.35f; p.delayTime = 0.5f; p.delayFeedback = 0.5f; p.chorus = 0.6f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.45f; });
        add ("Dreamweaver Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.4f; p.waveB = (int) W::Table; p.tableB = 0.85f; p.fineB = 0.15f; p.mixB = 0.5f;
            p.unison = 4; p.detune = 0.22f; p.cutoff = 0.45f; p.lfoFilter = 0.25f; p.lfoRate = 0.18f; p.lfoPitch = 0.03f;
            p.aA = 1.8f; p.aD = 2.0f; p.aS = 0.8f; p.aR = 2.8f; p.chorus = 0.7f; p.delay = 0.2f; p.delayTime = 0.6f;
            p.reverb = 0.8f; p.roomSize = 0.95f; p.gain = 0.5f; });
        add ("Starfall Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Triangle; p.waveB = (int) W::Sine; p.semiB = 19; p.fineB = 0.04f; p.mixB = 0.25f; p.fm = 0.15f;
            p.unison = 3; p.detune = 0.09f; p.cutoff = 0.7f; p.aA = 0.6f; p.aD = 2.5f; p.aS = 0.6f; p.aR = 2.5f;
            p.delay = 0.4f; p.delayTime = 0.375f; p.delayFeedback = 0.55f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.5f; });
        add ("Crystal Cavern Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.semiB = 24; p.mixB = 0.2f; p.fm = 0.35f; p.unison = 3; p.detune = 0.07f;
            p.cutoff = 0.75f; p.aA = 0.8f; p.aD = 2.0f; p.aS = 0.7f; p.aR = 2.4f; p.lfoPitch = 0.02f; p.lfoRate = 0.3f;
            p.delay = 0.3f; p.delayTime = 0.66f; p.delayFeedback = 0.5f; p.reverb = 0.9f; p.roomSize = 1.0f; p.gain = 0.45f; });
        add ("Sorcerer's Haze", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Noise; p.mixB = 0.12f; p.unison = 4; p.detune = 0.25f; p.filterMode = (int) FilterMode::BandPass;
            p.cutoff = 0.42f; p.resonance = 0.45f; p.lfoFilter = 0.35f; p.lfoRate = 0.12f; p.aA = 2.0f; p.aD = 2.0f; p.aS = 0.85f; p.aR = 3.0f;
            p.chorus = 0.6f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.55f; });
        add ("Soft Square Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.5f; p.waveB = (int) W::Square; p.fineB = 0.09f; p.mixB = 0.5f; p.unison = 2; p.detune = 0.1f;
            p.cutoff = 0.3f; p.resonance = 0.1f; p.keyTrack = 0.5f; p.aA = 0.6f; p.aD = 1.0f; p.aS = 0.85f; p.aR = 1.5f;
            p.chorus = 0.5f; p.reverb = 0.6f; p.roomSize = 0.8f; p.gain = 0.5f; });
        add ("Fountain Mist Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Noise; p.mixB = 0.08f; p.unison = 4; p.detune = 0.12f; p.sub = 0.1f;
            p.cutoff = 0.6f; p.lfoFilter = 0.15f; p.lfoRate = 0.5f; p.aA = 1.4f; p.aD = 1.5f; p.aS = 0.85f; p.aR = 2.5f;
            p.chorus = 0.65f; p.delay = 0.2f; p.delayTime = 0.5f; p.reverb = 0.85f; p.roomSize = 0.95f; p.gain = 0.55f; });
        add ("Twilight Synth Strings", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.18f; p.mixB = 0.5f; p.unison = 4; p.detune = 0.18f;
            p.cutoff = 0.46f; p.filterEnv = 0.1f; p.keyTrack = 0.5f; p.aA = 0.45f; p.aD = 0.8f; p.aS = 0.9f; p.aR = 1.2f;
            p.lfoPitch = 0.05f; p.lfoRate = 5.0f; p.vibDelay = 0.6f; p.chorus = 0.7f; p.reverb = 0.6f; p.roomSize = 0.8f; p.gain = 0.5f; });
        add ("Dark Matter Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.1f; p.mixB = 0.5f; p.sub = 0.3f; p.unison = 4; p.detune = 0.2f;
            p.cutoff = 0.24f; p.resonance = 0.35f; p.lfoFilter = 0.2f; p.lfoRate = 0.1f; p.drive = 0.3f;
            p.aA = 1.6f; p.aD = 2.0f; p.aS = 0.9f; p.aR = 2.8f; p.chorus = 0.4f; p.reverb = 0.75f; p.roomSize = 0.95f; p.gain = 0.55f; });
        add ("Sunbeam Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Triangle; p.semiB = 7; p.fineB = 0.05f; p.mixB = 0.3f; p.unison = 4; p.detune = 0.13f;
            p.cutoff = 0.58f; p.filterEnv = 0.2f; p.fA = 1.0f; p.fD = 2.0f; p.fS = 0.6f; p.aA = 0.8f; p.aD = 1.2f; p.aS = 0.85f; p.aR = 1.8f;
            p.chorus = 0.55f; p.reverb = 0.7f; p.roomSize = 0.85f; p.gain = 0.45f; });
        add ("PWM Dusk Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.3f; p.waveB = (int) W::Square; p.tableB = 0.5f; p.fineB = 0.2f; p.mixB = 0.5f;
            p.unison = 4; p.detune = 0.16f; p.cutoff = 0.36f; p.lfoFilter = 0.18f; p.lfoRate = 0.35f;
            p.aA = 0.9f; p.aD = 1.2f; p.aS = 0.85f; p.aR = 2.0f; p.chorus = 0.75f; p.reverb = 0.65f; p.roomSize = 0.85f; p.gain = 0.5f; });
        add ("Elysian Fields Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.2f; p.waveB = (int) W::Sine; p.semiB = 12; p.fineB = 0.03f; p.mixB = 0.35f;
            p.unison = 4; p.detune = 0.14f; p.formant = 0.25f; p.vowel = 0.05f; p.cutoff = 0.55f;
            p.aA = 1.5f; p.aD = 2.0f; p.aS = 0.85f; p.aR = 2.6f; p.chorus = 0.6f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.5f; });
        add ("Frost Bloom Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Triangle; p.waveB = (int) W::Saw; p.semiB = 12; p.fineB = 0.12f; p.mixB = 0.25f; p.unison = 4; p.detune = 0.1f;
            p.filterMode = (int) FilterMode::HighPass; p.cutoff = 0.25f; p.aA = 1.2f; p.aD = 1.8f; p.aS = 0.75f; p.aR = 2.4f;
            p.lfoPitch = 0.02f; p.lfoRate = 0.25f; p.chorus = 0.6f; p.delay = 0.25f; p.delayTime = 0.5f;
            p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.5f; });
        cat = "Fantasy Instruments";
        add ("Moon Harp", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.25f; p.pluckDecay = 0.7f; p.pluckTone = 0.65f;
            p.cutoff = 0.75f; p.aA = 0.001f; p.aD = 2.5f; p.aS = 0.0f; p.aR = 1.2f; p.chorus = 0.35f;
            p.delay = 0.25f; p.delayTime = 0.5f; p.reverb = 0.7f; p.roomSize = 0.9f; p.gain = 0.65f; });
        add ("Fairy Dulcimer", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.waveB = (int) W::Pluck; p.fineB = 0.15f; p.semiB = 12; p.mixB = 0.35f; p.pluckDecay = 0.5f; p.pluckTone = 0.9f;
            p.cutoff = 0.9f; p.aA = 0.001f; p.aD = 1.5f; p.aS = 0.0f; p.aR = 0.9f; p.chorus = 0.4f;
            p.delay = 0.2f; p.delayTime = 0.25f; p.reverb = 0.55f; p.roomSize = 0.8f; p.gain = 0.6f; });
        add ("Dragonbone Flute", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Noise; p.mixB = 0.15f; p.waveB = (int) W::Noise; p.sub = 0.1f;
            p.formant = 0.35f; p.vowel = 0.6f; p.cutoff = 0.5f; p.resonance = 0.25f; p.aA = 0.12f; p.aD = 0.4f; p.aS = 0.85f; p.aR = 0.5f;
            p.lfoPitch = 0.12f; p.lfoRate = 4.8f; p.vibDelay = 0.4f; p.pitchEnv = -1.0f; p.pitchTime = 0.12f;
            p.reverb = 0.65f; p.roomSize = 0.9f; p.gain = 0.6f; });
        add ("Crystal Lyre", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.waveB = (int) W::Sine; p.semiB = 19; p.mixB = 0.3f; p.fm = 0.2f; p.pluckDecay = 0.6f; p.pluckTone = 0.8f;
            p.cutoff = 0.85f; p.aA = 0.001f; p.aD = 2.0f; p.aS = 0.0f; p.aR = 1.0f; p.delay = 0.3f; p.delayTime = 0.375f;
            p.reverb = 0.7f; p.roomSize = 0.9f; p.gain = 0.6f; });
        add ("Elven Zither", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.waveB = (int) W::Pluck; p.fineB = 0.06f; p.semiB = 7; p.mixB = 0.3f; p.pluckDecay = 0.65f; p.pluckTone = 0.7f;
            p.cutoff = 0.8f; p.aA = 0.001f; p.aD = 2.2f; p.aS = 0.0f; p.aR = 1.0f; p.chorus = 0.45f; p.reverb = 0.6f; p.roomSize = 0.85f; p.gain = 0.6f; });
        add ("Dwarven Horn", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.semiB = -12; p.mixB = 0.35f; p.sub = 0.2f; p.unison = 2; p.detune = 0.06f;
            p.cutoff = 0.26f; p.resonance = 0.2f; p.filterEnv = 0.4f; p.fA = 0.15f; p.fD = 0.6f; p.fS = 0.35f; p.drive = 0.35f;
            p.aA = 0.12f; p.aD = 0.5f; p.aS = 0.85f; p.aR = 0.5f; p.reverb = 0.55f; p.roomSize = 0.9f; p.gain = 0.5f; });
        add ("Spirit Bells", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 15; p.fineB = 0.05f; p.mixB = 0.4f; p.fm = 0.7f;
            p.cutoff = 0.9f; p.aA = 0.002f; p.aD = 2.5f; p.aS = 0.0f; p.aR = 2.0f; p.lfoPitch = 0.04f; p.lfoRate = 3.0f;
            p.delay = 0.35f; p.delayTime = 0.5f; p.delayFeedback = 0.45f; p.reverb = 0.8f; p.roomSize = 1.0f; p.gain = 0.5f; });
        add ("Wyrm Cello", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.07f; p.mixB = 0.4f; p.unison = 2; p.detune = 0.08f;
            p.cutoff = 0.36f; p.resonance = 0.25f; p.formant = 0.3f; p.vowel = 0.75f; p.drive = 0.25f; p.filterEnv = 0.15f;
            p.aA = 0.15f; p.aD = 0.5f; p.aS = 0.9f; p.aR = 0.6f; p.lfoPitch = 0.16f; p.lfoRate = 5.2f; p.vibDelay = 0.5f;
            p.reverb = 0.55f; p.roomSize = 0.85f; p.gain = 0.5f; });
        add ("Faerie Ocarina", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.semiB = 12; p.mixB = 0.15f; p.noise = 0.03f;
            p.cutoff = 0.65f; p.aA = 0.06f; p.aD = 0.3f; p.aS = 0.85f; p.aR = 0.35f; p.lfoPitch = 0.1f; p.lfoRate = 5.5f; p.vibDelay = 0.3f;
            p.delay = 0.2f; p.delayTime = 0.375f; p.reverb = 0.6f; p.roomSize = 0.85f; p.gain = 0.6f; });
        add ("Starglass Marimba", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 24; p.mixB = 0.25f; p.fm = 0.45f;
            p.cutoff = 0.8f; p.aA = 0.001f; p.aD = 0.9f; p.aS = 0.0f; p.aR = 0.8f; p.chorus = 0.3f;
            p.delay = 0.25f; p.delayTime = 0.25f; p.reverb = 0.6f; p.roomSize = 0.85f; p.gain = 0.6f; });
        add ("Goblin Squeezebox", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.3f; p.waveB = (int) W::Square; p.pulseWidth = 0.35f; p.fineB = 0.25f; p.mixB = 0.5f;
            p.formant = 0.4f; p.vowel = 0.3f; p.cutoff = 0.5f; p.resonance = 0.2f; p.aA = 0.04f; p.aD = 0.3f; p.aS = 0.85f; p.aR = 0.2f;
            p.lfoPitch = 0.06f; p.lfoRate = 6.0f; p.reverb = 0.3f; p.roomSize = 0.5f; p.gain = 0.5f; });
        add ("Rune Kalimba", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.semiB = 12; p.mixB = 0.2f; p.fm = 0.3f; p.noise = 0.02f;
            p.cutoff = 0.7f; p.aA = 0.001f; p.aD = 1.2f; p.aS = 0.0f; p.aR = 0.7f; p.delay = 0.3f; p.delayTime = 0.375f; p.delayFeedback = 0.4f;
            p.reverb = 0.55f; p.roomSize = 0.8f; p.gain = 0.65f; });
        add ("Sylvan Panpipes", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Noise; p.mixB = 0.2f; p.cutoff = 0.55f; p.resonance = 0.3f;
            p.formant = 0.2f; p.vowel = 0.5f; p.aA = 0.05f; p.aD = 0.3f; p.aS = 0.8f; p.aR = 0.4f; p.pitchEnv = -0.7f; p.pitchTime = 0.08f;
            p.lfoPitch = 0.08f; p.lfoRate = 5.0f; p.vibDelay = 0.35f; p.reverb = 0.6f; p.roomSize = 0.85f; p.gain = 0.6f; });
        add ("Titan Hammer Harp", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.waveB = (int) W::Saw; p.semiB = -12; p.mixB = 0.2f; p.pluckDecay = 0.8f; p.pluckTone = 0.4f;
            p.sub = 0.25f; p.cutoff = 0.5f; p.drive = 0.3f; p.aA = 0.001f; p.aD = 2.5f; p.aS = 0.0f; p.aR = 1.4f;
            p.reverb = 0.65f; p.roomSize = 0.95f; p.gain = 0.6f; });
        add ("Wisp Lantern Glass", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.9f; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.4f; p.fm = 0.2f;
            p.cutoff = 0.7f; p.aA = 0.2f; p.aD = 1.5f; p.aS = 0.5f; p.aR = 1.6f; p.lfoPitch = 0.05f; p.lfoRate = 4.0f;
            p.chorus = 0.5f; p.reverb = 0.75f; p.roomSize = 0.95f; p.gain = 0.5f; });
        cat = "Strings";
        add ("Low Strings Ominous", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.08f; p.mixB = 0.45f; p.unison = 3; p.detune = 0.1f;
            p.cutoff = 0.3f; p.resonance = 0.2f; p.filterEnv = 0.2f; p.fA = 0.2f; p.fD = 0.8f; p.fS = 0.4f; p.drive = 0.2f;
            p.aA = 0.25f; p.aD = 0.8f; p.aS = 0.9f; p.aR = 0.8f; p.lfoPitch = 0.08f; p.lfoRate = 5.0f; p.vibDelay = 0.6f;
            p.reverb = 0.55f; p.roomSize = 0.85f; p.gain = 0.5f; });
        add ("Cello Ostinato Marcato", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.1f; p.mixB = 0.35f; p.unison = 3; p.detune = 0.08f;
            p.cutoff = 0.4f; p.resonance = 0.15f; p.filterEnv = 0.45f; p.fA = 0.005f; p.fD = 0.18f; p.fS = 0.2f; p.drive = 0.25f;
            p.aA = 0.008f; p.aD = 0.25f; p.aS = 0.45f; p.aR = 0.18f; p.reverb = 0.45f; p.roomSize = 0.8f; p.gain = 0.55f; });
        add ("Baroque Strings", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Triangle; p.fineB = 0.06f; p.mixB = 0.35f; p.unison = 2; p.detune = 0.07f;
            p.cutoff = 0.5f; p.filterEnv = 0.25f; p.fA = 0.02f; p.fD = 0.3f; p.fS = 0.5f; p.formant = 0.15f; p.vowel = 0.3f;
            p.aA = 0.04f; p.aD = 0.4f; p.aS = 0.75f; p.aR = 0.3f; p.lfoPitch = 0.03f; p.lfoRate = 5.5f;
            p.reverb = 0.45f; p.roomSize = 0.7f; p.gain = 0.55f; });
        add ("Tavern Fiddle", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.pulseWidth = 0.25f; p.fineB = 0.12f; p.mixB = 0.25f;
            p.cutoff = 0.55f; p.resonance = 0.3f; p.formant = 0.35f; p.vowel = 0.2f; p.filterEnv = 0.2f;
            p.aA = 0.02f; p.aD = 0.25f; p.aS = 0.7f; p.aR = 0.15f; p.lfoPitch = 0.12f; p.lfoRate = 6.0f; p.vibDelay = 0.25f;
            p.reverb = 0.3f; p.roomSize = 0.5f; p.gain = 0.55f; });
        cat = "Brass";
        add ("Royal Brass Ensemble", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.06f; p.mixB = 0.4f; p.unison = 4; p.detune = 0.09f;
            p.cutoff = 0.36f; p.resonance = 0.15f; p.filterEnv = 0.5f; p.fA = 0.06f; p.fD = 0.5f; p.fS = 0.45f; p.drive = 0.2f; p.keyTrack = 0.5f;
            p.aA = 0.05f; p.aD = 0.4f; p.aS = 0.85f; p.aR = 0.45f; p.lfoPitch = 0.04f; p.vibDelay = 0.5f;
            p.reverb = 0.55f; p.roomSize = 0.9f; p.gain = 0.5f; });
        add ("Fanfare Trumpets Bright", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.pulseWidth = 0.35f; p.fineB = 0.08f; p.mixB = 0.3f; p.unison = 3; p.detune = 0.07f;
            p.cutoff = 0.45f; p.resonance = 0.2f; p.filterEnv = 0.55f; p.fA = 0.03f; p.fD = 0.35f; p.fS = 0.5f; p.drive = 0.25f;
            p.aA = 0.02f; p.aD = 0.3f; p.aS = 0.8f; p.aR = 0.3f; p.pitchEnv = -1.0f; p.pitchTime = 0.05f;
            p.reverb = 0.5f; p.roomSize = 0.85f; p.gain = 0.5f; });
        add ("Imperial Trombones", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.05f; p.mixB = 0.5f; p.sub = 0.2f; p.unison = 3; p.detune = 0.06f;
            p.cutoff = 0.27f; p.resonance = 0.2f; p.filterEnv = 0.45f; p.fA = 0.1f; p.fD = 0.6f; p.fS = 0.35f; p.drive = 0.35f;
            p.aA = 0.08f; p.aD = 0.5f; p.aS = 0.85f; p.aR = 0.5f; p.reverb = 0.5f; p.roomSize = 0.9f; p.gain = 0.5f; });
        add ("Brass Swell", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.09f; p.mixB = 0.5f; p.unison = 4; p.detune = 0.1f;
            p.cutoff = 0.22f; p.filterEnv = 0.6f; p.fA = 1.2f; p.fD = 1.0f; p.fS = 0.6f; p.drive = 0.2f;
            p.aA = 0.9f; p.aD = 0.6f; p.aS = 0.9f; p.aR = 0.8f; p.reverb = 0.6f; p.roomSize = 0.9f; p.gain = 0.5f; });
        cat = "Woodwinds";
        add ("Elven Alto Flute", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.mixB = 0.3f; p.noise = 0.06f; p.cutoff = 0.5f;
            p.formant = 0.2f; p.vowel = 0.55f; p.aA = 0.1f; p.aD = 0.4f; p.aS = 0.85f; p.aR = 0.6f;
            p.lfoPitch = 0.09f; p.lfoRate = 4.8f; p.vibDelay = 0.45f; p.chorus = 0.2f; p.reverb = 0.65f; p.roomSize = 0.9f; p.gain = 0.6f; });
        add ("Forest Piccolo", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.semiB = 12; p.mixB = 0.2f; p.noise = 0.04f; p.cutoff = 0.7f;
            p.aA = 0.03f; p.aD = 0.25f; p.aS = 0.8f; p.aR = 0.3f; p.lfoPitch = 0.1f; p.lfoRate = 5.8f; p.vibDelay = 0.3f;
            p.reverb = 0.55f; p.roomSize = 0.8f; p.gain = 0.55f; });
        add ("Baroque Recorder", [] (SynthParams& p) {
            p.waveA = (int) W::Triangle; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.15f; p.noise = 0.03f; p.cutoff = 0.55f;
            p.formant = 0.15f; p.vowel = 0.4f; p.aA = 0.03f; p.aD = 0.2f; p.aS = 0.85f; p.aR = 0.2f;
            p.lfoPitch = 0.04f; p.lfoRate = 5.0f; p.vibDelay = 0.5f; p.reverb = 0.45f; p.roomSize = 0.7f; p.gain = 0.6f; });
        cat = "Keys, Organ & Folk";
        add ("Baroque Harpsichord", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.waveB = (int) W::Saw; p.semiB = 12; p.mixB = 0.2f; p.pluckDecay = 0.35f; p.pluckTone = 0.95f;
            p.cutoff = 0.85f; p.filterEnv = 0.2f; p.fA = 0.001f; p.fD = 0.3f; p.fS = 0.2f;
            p.aA = 0.001f; p.aD = 1.0f; p.aS = 0.0f; p.aR = 0.25f; p.reverb = 0.4f; p.roomSize = 0.65f; p.gain = 0.6f; });
        add ("Chamber Organ", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.4f; p.sub = 0.25f; p.fm = 0.05f;
            p.cutoff = 0.6f; p.aA = 0.03f; p.aD = 0.2f; p.aS = 0.95f; p.aR = 0.25f; p.chorus = 0.25f;
            p.reverb = 0.55f; p.roomSize = 0.85f; p.gain = 0.5f; });
        add ("Tavern Accordion", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.pulseWidth = 0.4f; p.fineB = 0.18f; p.mixB = 0.45f;
            p.formant = 0.3f; p.vowel = 0.25f; p.cutoff = 0.48f; p.resonance = 0.15f;
            p.aA = 0.05f; p.aD = 0.3f; p.aS = 0.9f; p.aR = 0.25f; p.lfoPitch = 0.05f; p.lfoRate = 6.5f;
            p.reverb = 0.3f; p.roomSize = 0.5f; p.gain = 0.5f; });
        add ("Merchant's Music Box", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 24; p.fineB = 0.02f; p.mixB = 0.3f; p.fm = 0.5f;
            p.cutoff = 0.85f; p.aA = 0.001f; p.aD = 1.3f; p.aS = 0.0f; p.aR = 0.9f; p.chorus = 0.2f;
            p.reverb = 0.45f; p.roomSize = 0.6f; p.gain = 0.6f; });
        add ("Bard's Lute Bright", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.waveB = (int) W::Pluck; p.fineB = 0.1f; p.mixB = 0.35f; p.pluckDecay = 0.42f; p.pluckTone = 0.75f;
            p.cutoff = 0.75f; p.aA = 0.001f; p.aD = 1.2f; p.aS = 0.0f; p.aR = 0.5f; p.chorus = 0.2f;
            p.reverb = 0.35f; p.roomSize = 0.55f; p.gain = 0.7f; });
        cat = "Voices & Choir";
        add ("Sirens Choir", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.35f; p.unison = 4; p.detune = 0.12f;
            p.formant = 0.85f; p.vowel = 0.05f; p.cutoff = 0.55f; p.aA = 0.6f; p.aD = 1.0f; p.aS = 0.85f; p.aR = 2.0f;
            p.lfoPitch = 0.12f; p.lfoRate = 4.5f; p.vibDelay = 0.7f; p.chorus = 0.5f;
            p.delay = 0.25f; p.delayTime = 0.5f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.5f; });
        cat = "Magic Sound Effects";
        add ("FX Magical Aura", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 7; p.fineB = 0.08f; p.mixB = 0.5f; p.fm = 0.25f; p.unison = 4; p.detune = 0.2f;
            p.cutoff = 0.65f; p.lfoFilter = 0.3f; p.lfoRate = 0.6f; p.lfoPitch = 0.08f; p.aA = 1.5f; p.aD = 2.0f; p.aS = 0.85f; p.aR = 3.0f;
            p.chorus = 0.8f; p.delay = 0.3f; p.delayTime = 0.5f; p.reverb = 0.9f; p.roomSize = 1.0f; p.gain = 0.5f; });
        add ("FX Mysterious Light", [] (SynthParams& p) {
            p.waveA = (int) W::Triangle; p.waveB = (int) W::Sine; p.semiB = 31; p.mixB = 0.3f; p.fm = 0.5f; p.unison = 3; p.detune = 0.15f;
            p.pitchEnv = 5.0f; p.pitchTime = 1.5f; p.cutoff = 0.75f; p.lfoPitch = 0.15f; p.lfoRate = 7.0f;
            p.aA = 0.8f; p.aD = 2.0f; p.aS = 0.6f; p.aR = 3.0f; p.delay = 0.4f; p.delayTime = 0.33f; p.delayFeedback = 0.55f;
            p.reverb = 0.9f; p.roomSize = 1.0f; p.gain = 0.45f; });
        add ("FX Sirens Singing", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = 12; p.fineB = 0.15f; p.mixB = 0.4f; p.unison = 3; p.detune = 0.15f;
            p.formant = 0.9f; p.vowel = 0.1f; p.cutoff = 0.5f; p.pitchEnv = -3.0f; p.pitchTime = 0.6f;
            p.lfoPitch = 0.35f; p.lfoRate = 4.2f; p.vibDelay = 0.8f; p.aA = 0.9f; p.aD = 1.0f; p.aS = 0.8f; p.aR = 2.5f;
            p.delay = 0.35f; p.delayTime = 0.66f; p.delayFeedback = 0.5f; p.reverb = 0.9f; p.roomSize = 1.0f; p.gain = 0.45f; });
        add ("FX Fountain Sparkle", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Noise; p.mixB = 0.2f; p.fm = 0.4f; p.semiB = 0;
            p.filterMode = (int) FilterMode::HighPass; p.cutoff = 0.55f; p.aA = 0.001f; p.aD = 0.4f; p.aS = 0.0f; p.aR = 0.6f;
            p.pitchEnv = 7.0f; p.pitchTime = 0.08f; p.delay = 0.45f; p.delayTime = 0.125f; p.delayFeedback = 0.6f;
            p.reverb = 0.75f; p.roomSize = 0.9f; p.gain = 0.5f; });
        add ("FX Wishing Well", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.35f; p.fm = 0.35f;
            p.pitchEnv = -5.0f; p.pitchTime = 0.3f; p.cutoff = 0.7f; p.aA = 0.001f; p.aD = 1.5f; p.aS = 0.0f; p.aR = 1.5f;
            p.delay = 0.55f; p.delayTime = 0.4f; p.delayFeedback = 0.65f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.5f; });
        add ("FX Enchantment", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.8f; p.waveB = (int) W::Sine; p.semiB = 19; p.mixB = 0.4f; p.fm = 0.3f; p.unison = 3; p.detune = 0.1f;
            p.pitchEnv = -12.0f; p.pitchTime = 1.2f; p.cutoff = 0.7f; p.lfoFilter = 0.2f; p.lfoRate = 3.0f;
            p.aA = 0.5f; p.aD = 1.5f; p.aS = 0.5f; p.aR = 2.0f; p.chorus = 0.6f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.45f; });
        add ("FX Fairy Dust Trail", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 24; p.mixB = 0.4f; p.fm = 0.6f;
            p.pitchEnv = 12.0f; p.pitchTime = 0.15f; p.cutoff = 0.9f; p.aA = 0.001f; p.aD = 0.6f; p.aS = 0.0f; p.aR = 0.8f;
            p.delay = 0.5f; p.delayTime = 0.166f; p.delayFeedback = 0.6f; p.reverb = 0.8f; p.roomSize = 0.95f; p.gain = 0.45f; });
        add ("FX Rune Glow", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Sine; p.semiB = -12; p.mixB = 0.5f; p.unison = 4; p.detune = 0.18f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.45f; p.resonance = 0.6f; p.lfoFilter = 0.35f; p.lfoRate = 0.8f;
            p.aA = 1.0f; p.aD = 1.5f; p.aS = 0.8f; p.aR = 2.5f; p.chorus = 0.5f; p.reverb = 0.8f; p.roomSize = 0.95f; p.gain = 0.55f; });
        cat = "Dungeon Ambience";
        add ("Bubbling Creek", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Noise; p.mixB = 0.35f; p.fm = 0.2f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.62f; p.resonance = 0.55f; p.lfoFilter = 0.4f; p.lfoRate = 9.0f;
            p.pitchEnv = 9.0f; p.pitchTime = 0.05f; p.aA = 0.001f; p.aD = 0.18f; p.aS = 0.0f; p.aR = 0.25f;
            p.delay = 0.35f; p.delayTime = 0.11f; p.delayFeedback = 0.45f; p.reverb = 0.6f; p.roomSize = 0.8f; p.gain = 0.55f; });
        add ("Underground Waterfall", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Sine; p.semiB = -12; p.mixB = 0.2f; p.cutoff = 0.4f; p.resonance = 0.1f;
            p.lfoFilter = 0.15f; p.lfoRate = 0.3f; p.aA = 1.5f; p.aD = 1.0f; p.aS = 0.9f; p.aR = 2.5f;
            p.chorus = 0.4f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.5f; });
        add ("Steam Vents", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Noise; p.mixB = 0.5f; p.filterMode = (int) FilterMode::HighPass;
            p.cutoff = 0.5f; p.resonance = 0.3f; p.filterEnv = -0.3f; p.fA = 0.01f; p.fD = 1.0f; p.fS = 0.2f;
            p.aA = 0.05f; p.aD = 1.2f; p.aS = 0.3f; p.aR = 1.0f; p.reverb = 0.7f; p.roomSize = 0.9f; p.gain = 0.45f; });
        add ("Echoing Cavern Wind", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Saw; p.semiB = -24; p.mixB = 0.15f; p.filterMode = (int) FilterMode::BandPass;
            p.cutoff = 0.35f; p.resonance = 0.7f; p.lfoFilter = 0.45f; p.lfoRate = 0.15f; p.aA = 2.0f; p.aD = 2.0f; p.aS = 0.8f; p.aR = 3.0f;
            p.delay = 0.3f; p.delayTime = 0.7f; p.delayFeedback = 0.5f; p.reverb = 0.9f; p.roomSize = 1.0f; p.gain = 0.55f; });
        add ("Glowing Moss Grotto", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.semiB = 12; p.fineB = 0.2f; p.mixB = 0.3f; p.unison = 3; p.detune = 0.25f;
            p.cutoff = 0.5f; p.lfoFilter = 0.2f; p.lfoRate = 0.2f; p.lfoPitch = 0.05f;
            p.aA = 2.0f; p.aD = 2.0f; p.aS = 0.8f; p.aR = 3.0f; p.delay = 0.35f; p.delayTime = 0.6f; p.delayFeedback = 0.5f;
            p.reverb = 0.9f; p.roomSize = 1.0f; p.gain = 0.5f; });
        cat = "Monster & Undead FX";
        add ("FX Lizardman Hiss", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Saw; p.mixB = 0.2f; p.filterMode = (int) FilterMode::HighPass;
            p.cutoff = 0.6f; p.resonance = 0.4f; p.filterEnv = -0.3f; p.fA = 0.01f; p.fD = 0.6f; p.fS = 0.3f;
            p.lfoFilter = 0.3f; p.lfoRate = 14.0f; p.aA = 0.02f; p.aD = 0.7f; p.aS = 0.3f; p.aR = 0.5f;
            p.reverb = 0.45f; p.roomSize = 0.7f; p.gain = 0.5f; });
        add ("FX Golem Footsteps", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Noise; p.mixB = 0.3f; p.sub = 0.5f; p.drive = 0.5f;
            p.pitchEnv = 12.0f; p.pitchTime = 0.08f; p.cutoff = 0.25f; p.filterEnv = 0.3f; p.fA = 0.001f; p.fD = 0.2f; p.fS = 0.0f;
            p.aA = 0.001f; p.aD = 0.8f; p.aS = 0.0f; p.aR = 0.8f; p.reverb = 0.7f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("FX Werewolf Howl", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Noise; p.mixB = 0.15f; p.formant = 0.8f; p.vowel = 0.9f;
            p.pitchEnv = -7.0f; p.pitchTime = 0.9f; p.cutoff = 0.45f; p.resonance = 0.3f; p.lfoPitch = 0.3f; p.lfoRate = 5.0f; p.vibDelay = 1.0f;
            p.aA = 0.3f; p.aD = 1.5f; p.aS = 0.6f; p.aR = 2.0f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.5f; });
        add ("FX Cyclops Roar", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.semiB = -12; p.mixB = 0.5f; p.sub = 0.4f; p.noise = 0.2f; p.drive = 0.8f;
            p.formant = 0.6f; p.vowel = 0.6f; p.pitchEnv = -5.0f; p.pitchTime = 0.6f; p.cutoff = 0.35f; p.resonance = 0.35f;
            p.lfoPitch = 0.4f; p.lfoRate = 9.0f; p.aA = 0.05f; p.aD = 1.2f; p.aS = 0.4f; p.aR = 1.0f;
            p.reverb = 0.65f; p.roomSize = 0.95f; p.gain = 0.5f; });
        add ("FX Ghoul Moan", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.3f; p.mixB = 0.4f; p.formant = 0.85f; p.vowel = 0.95f;
            p.pitchEnv = 3.0f; p.pitchTime = 1.0f; p.cutoff = 0.35f; p.lfoPitch = 0.4f; p.lfoRate = 2.5f;
            p.aA = 0.6f; p.aD = 1.5f; p.aS = 0.7f; p.aR = 2.0f; p.reverb = 0.8f; p.roomSize = 0.95f; p.gain = 0.5f; });
        add ("FX Wight Whisper", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Sine; p.mixB = 0.1f; p.formant = 0.9f; p.vowel = 0.2f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.55f; p.resonance = 0.5f; p.lfoFilter = 0.5f; p.lfoRate = 3.5f;
            p.aA = 0.4f; p.aD = 1.2f; p.aS = 0.5f; p.aR = 1.8f; p.delay = 0.4f; p.delayTime = 0.45f; p.delayFeedback = 0.5f;
            p.reverb = 0.9f; p.roomSize = 1.0f; p.gain = 0.55f; });
        add ("FX Ghast Shriek", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Noise; p.mixB = 0.25f; p.semiB = 12; p.formant = 0.7f; p.vowel = 0.05f;
            p.pitchEnv = 12.0f; p.pitchTime = 0.25f; p.cutoff = 0.6f; p.resonance = 0.5f; p.lfoPitch = 0.8f; p.lfoRate = 11.0f;
            p.aA = 0.02f; p.aD = 0.9f; p.aS = 0.3f; p.aR = 1.2f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.4f; });
        add ("FX Bone March Rattle", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Square; p.semiB = 24; p.mixB = 0.3f; p.filterMode = (int) FilterMode::BandPass;
            p.cutoff = 0.7f; p.resonance = 0.6f; p.lfoFilter = 0.3f; p.lfoRate = 20.0f; p.aA = 0.001f; p.aD = 0.15f; p.aS = 0.0f; p.aR = 0.15f;
            p.reverb = 0.55f; p.roomSize = 0.8f; p.gain = 0.55f; });
