// v5 sounds (each list is re-grouped by category afterwards)
        cat = "Strings";
        add ("Solo Cello Expressive", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.05f; p.mixB = 0.35f; p.unison = 2; p.detune = 0.06f;
            p.cutoff = 0.42f; p.resonance = 0.15f; p.filterEnv = 0.12f; p.keyTrack = 0.5f; p.formant = 0.25f; p.vowel = 0.4f;
            p.aA = 0.12f; p.aD = 0.5f; p.aS = 0.9f; p.aR = 0.45f; p.lfoPitch = 0.14f; p.lfoRate = 5.4f; p.vibDelay = 0.4f;
            p.reverb = 0.45f; p.roomSize = 0.7f; p.gain = 0.55f; });
        add ("Hall Strings Soft", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Triangle; p.fineB = 0.1f; p.mixB = 0.5f; p.unison = 4; p.detune = 0.16f;
            p.cutoff = 0.36f; p.filterEnv = 0.05f; p.keyTrack = 0.4f; p.aA = 0.6f; p.aD = 1.0f; p.aS = 0.9f; p.aR = 1.2f;
            p.lfoPitch = 0.06f; p.lfoRate = 4.6f; p.chorus = 0.5f; p.reverb = 0.6f; p.roomSize = 0.85f; p.gain = 0.5f; });
        cat = "Plucked";
        add ("Kantele", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.15f; p.pluckDecay = 0.55f; p.pluckTone = 0.75f;
            p.cutoff = 0.8f; p.aA = 0.001f; p.aD = 2.0f; p.aS = 0.0f; p.aR = 0.8f; p.reverb = 0.45f; p.roomSize = 0.7f; p.gain = 0.7f; });
        add ("Elven Lute", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.waveB = (int) W::Pluck; p.fineB = 0.08f; p.mixB = 0.4f; p.pluckDecay = 0.4f; p.pluckTone = 0.55f;
            p.cutoff = 0.7f; p.aA = 0.001f; p.aD = 1.4f; p.aS = 0.0f; p.aR = 0.6f; p.chorus = 0.3f; p.reverb = 0.5f; p.roomSize = 0.75f; p.gain = 0.7f; });
        cat = "Mallets & Bells";
        add ("Crystal Chimes", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 19; p.fineB = 0.03f; p.mixB = 0.35f; p.fm = 0.6f;
            p.cutoff = 0.9f; p.aA = 0.001f; p.aD = 1.6f; p.aS = 0.0f; p.aR = 1.2f; p.delay = 0.25f; p.delayTime = 0.33f;
            p.reverb = 0.6f; p.roomSize = 0.85f; p.gain = 0.55f; });
        cat = "Brass";
        add ("Horn Section Warm", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.pulseWidth = 0.4f; p.fineB = 0.06f; p.mixB = 0.3f; p.unison = 3; p.detune = 0.08f;
            p.cutoff = 0.3f; p.resonance = 0.1f; p.filterEnv = 0.35f; p.fA = 0.12f; p.fD = 0.5f; p.fS = 0.4f; p.keyTrack = 0.5f;
            p.aA = 0.09f; p.aD = 0.4f; p.aS = 0.85f; p.aR = 0.4f; p.lfoPitch = 0.05f; p.vibDelay = 0.5f;
            p.reverb = 0.45f; p.roomSize = 0.8f; p.gain = 0.5f; });
        cat = "Woodwinds";
        add ("Bassoon Reedy", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.3f; p.waveB = (int) W::Saw; p.mixB = 0.25f; p.semiB = -12;
            p.cutoff = 0.33f; p.resonance = 0.2f; p.filterEnv = 0.15f; p.keyTrack = 0.5f; p.formant = 0.3f; p.vowel = 0.7f;
            p.aA = 0.05f; p.aD = 0.3f; p.aS = 0.85f; p.aR = 0.25f; p.lfoPitch = 0.08f; p.lfoRate = 5.0f; p.vibDelay = 0.4f;
            p.reverb = 0.35f; p.roomSize = 0.6f; p.gain = 0.55f; });
        cat = "Voices & Choir";
        add ("Monks Low Chant", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.08f; p.mixB = 0.5f; p.unison = 4; p.detune = 0.12f;
            p.formant = 0.85f; p.vowel = 0.8f; p.cutoff = 0.4f; p.aA = 0.5f; p.aD = 1.0f; p.aS = 0.9f; p.aR = 1.2f;
            p.lfoPitch = 0.05f; p.lfoRate = 4.0f; p.chorus = 0.4f; p.reverb = 0.7f; p.roomSize = 0.95f; p.gain = 0.5f; });
        cat = "Keys, Organ & Folk";
        add ("Hurdy-Gurdy Drone", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.12f; p.mixB = 0.45f; p.noise = 0.05f;
            p.cutoff = 0.45f; p.resonance = 0.3f; p.formant = 0.4f; p.vowel = 0.2f; p.drive = 0.25f;
            p.aA = 0.06f; p.aD = 0.3f; p.aS = 0.9f; p.aR = 0.3f; p.lfoPitch = 0.1f; p.lfoRate = 6.5f;
            p.reverb = 0.3f; p.roomSize = 0.5f; p.gain = 0.5f; });
        cat = "Pads & Atmospheres";
        add ("Velvet Twilight Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.35f; p.waveB = (int) W::Table; p.tableB = 0.6f; p.fineB = 0.12f; p.mixB = 0.5f;
            p.unison = 4; p.detune = 0.18f; p.cutoff = 0.4f; p.lfoFilter = 0.15f; p.lfoRate = 0.3f;
            p.aA = 1.2f; p.aD = 1.5f; p.aS = 0.85f; p.aR = 2.0f; p.chorus = 0.6f; p.reverb = 0.7f; p.roomSize = 0.9f; p.gain = 0.5f; });
        cat = "Ambient & Cutscene";
        add ("Aurora Veil", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.semiB = 12; p.fineB = 0.07f; p.mixB = 0.4f; p.unison = 3; p.detune = 0.1f;
            p.cutoff = 0.55f; p.lfoFilter = 0.2f; p.lfoRate = 0.2f; p.aA = 2.0f; p.aD = 2.0f; p.aS = 0.8f; p.aR = 2.5f;
            p.delay = 0.35f; p.delayTime = 0.5f; p.delayFeedback = 0.45f; p.chorus = 0.5f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.5f; });
        cat = "Magic Sound Effects";
        add ("FX Healing Glow", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.4f; p.fm = 0.3f; p.unison = 3; p.detune = 0.08f;
            p.pitchEnv = -12; p.pitchTime = 0.8f; p.cutoff = 0.8f; p.aA = 0.3f; p.aD = 1.0f; p.aS = 0.5f; p.aR = 1.5f;
            p.chorus = 0.5f; p.reverb = 0.75f; p.roomSize = 0.95f; p.gain = 0.55f; });
        cat = "Royal & Battle";
        add ("Victory Brass", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.09f; p.mixB = 0.5f; p.unison = 3; p.detune = 0.1f;
            p.cutoff = 0.45f; p.filterEnv = 0.4f; p.fA = 0.04f; p.fD = 0.4f; p.fS = 0.5f; p.drive = 0.2f;
            p.aA = 0.03f; p.aD = 0.3f; p.aS = 0.8f; p.aR = 0.35f; p.reverb = 0.5f; p.roomSize = 0.8f; p.gain = 0.5f; });
        cat = "Percussion & Battle Drums";
        add ("Frame Drum Deep", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Noise; p.mixB = 0.25f; p.pitchEnv = 14; p.pitchTime = 0.05f;
            p.cutoff = 0.4f; p.filterEnv = 0.3f; p.fA = 0.001f; p.fD = 0.08f; p.fS = 0.0f;
            p.aA = 0.001f; p.aD = 0.35f; p.aS = 0.0f; p.aR = 0.2f; p.reverb = 0.35f; p.roomSize = 0.6f; p.gain = 1.0f; });
        add ("Anvil Forge Hit", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Square; p.semiB = 17; p.fineB = 0.3f; p.mixB = 0.4f; p.fm = 0.8f;
            p.cutoff = 0.85f; p.aA = 0.001f; p.aD = 0.9f; p.aS = 0.0f; p.aR = 0.6f; p.reverb = 0.4f; p.roomSize = 0.6f; p.gain = 0.6f; });
        cat = "Melody Leads";
        add ("Heroic Lead", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.pulseWidth = 0.35f; p.fineB = 0.05f; p.mixB = 0.3f;
            p.cutoff = 0.55f; p.filterEnv = 0.25f; p.fD = 0.4f; p.fS = 0.5f; p.keyTrack = 0.4f;
            p.aA = 0.02f; p.aD = 0.3f; p.aS = 0.85f; p.aR = 0.3f; p.lfoPitch = 0.12f; p.lfoRate = 5.5f; p.vibDelay = 0.35f;
            p.delay = 0.2f; p.delayTime = 0.375f; p.reverb = 0.4f; p.roomSize = 0.7f; p.gain = 0.5f; });
        cat = "Orchestral Bass";
        add ("Tuba Section", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Sine; p.semiB = -12; p.mixB = 0.4f; p.cutoff = 0.25f; p.filterEnv = 0.2f;
            p.fA = 0.05f; p.fD = 0.4f; p.fS = 0.4f; p.keyTrack = 0.3f; p.aA = 0.04f; p.aD = 0.3f; p.aS = 0.85f; p.aR = 0.25f;
            p.reverb = 0.35f; p.roomSize = 0.7f; p.gain = 0.6f; });
        cat = "Dungeon Ambience";
        add ("Torchlit Corridors", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Noise; p.semiB = -12; p.mixB = 0.12f; p.unison = 2; p.detune = 0.2f;
            p.cutoff = 0.25f; p.resonance = 0.35f; p.lfoFilter = 0.25f; p.lfoRate = 0.15f;
            p.aA = 1.5f; p.aD = 1.5f; p.aS = 0.8f; p.aR = 2.0f; p.reverb = 0.8f; p.roomSize = 0.95f; p.gain = 0.5f; });
        cat = "Monster & Undead FX";
        add ("FX Skeleton Clatter", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Square; p.semiB = 24; p.mixB = 0.3f; p.filterMode = (int) FilterMode::BandPass;
            p.cutoff = 0.65f; p.resonance = 0.6f; p.lfoFilter = 0.5f; p.lfoRate = 18.0f;
            p.aA = 0.005f; p.aD = 0.25f; p.aS = 0.0f; p.aR = 0.2f; p.reverb = 0.5f; p.roomSize = 0.8f; p.gain = 0.8f; });
        cat = "Treasure & Dungeon FX";
        add ("FX Secret Passage", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.semiB = 7; p.mixB = 0.4f; p.pitchEnv = 12; p.pitchTime = 1.5f;
            p.cutoff = 0.6f; p.aA = 0.2f; p.aD = 1.2f; p.aS = 0.3f; p.aR = 1.2f; p.delay = 0.3f; p.delayTime = 0.25f;
            p.reverb = 0.7f; p.roomSize = 0.9f; p.gain = 0.55f; });
        cat = "Spells & Combat FX";
        add ("FX Lightning Crack", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Saw; p.semiB = 12; p.mixB = 0.35f; p.drive = 0.5f;
            p.pitchEnv = 24; p.pitchTime = 0.15f; p.cutoff = 0.7f; p.filterEnv = 0.3f; p.fA = 0.001f; p.fD = 0.3f; p.fS = 0.1f;
            p.aA = 0.001f; p.aD = 0.5f; p.aS = 0.0f; p.aR = 0.6f; p.reverb = 0.6f; p.roomSize = 0.9f; p.gain = 0.7f; });
