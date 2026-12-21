// Included inside synthPresets(): more fantasy sounds (royal, battle, percussion, leads, basses,
// dungeon ambience and dungeon / monster / undead / treasure / spell sound effects).
// Uses the `add`, `cat` and `W` helpers defined there.

        // ---------------- royal & battle
        cat = "Royal & Battle";
        add ("Royal Trumpets", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.06f; p.mixB = 0.45f; p.unison = 2; p.detune = 0.05f;
            p.cutoff = 0.42f; p.filterEnv = 0.42f; p.resonance = 0.12f; p.keyTrack = 0.5f; p.fA = 0.03f; p.fD = 0.25f; p.fS = 0.6f;
            p.aA = 0.015f; p.aD = 0.25f; p.aS = 0.85f; p.aR = 0.2f; p.lfoPitch = 0.05f; p.lfoRate = 5.5f; p.vibDelay = 0.45f;
            p.reverb = 0.5f; p.roomSize = 0.85f; p.gain = 0.5f; });
        add ("Herald Brass Section", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.08f; p.mixB = 0.4f; p.unison = 4; p.detune = 0.09f;
            p.cutoff = 0.34f; p.filterEnv = 0.45f; p.fA = 0.03f; p.fD = 0.35f; p.fS = 0.5f; p.drive = 0.25f;
            p.aA = 0.02f; p.aD = 0.3f; p.aS = 0.85f; p.aR = 0.3f; p.reverb = 0.5f; p.roomSize = 0.85f; p.gain = 0.5f; });
        add ("Epic Brass Stabs", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.mixB = 0.45f; p.unison = 4; p.detune = 0.1f; p.sub = 0.2f;
            p.cutoff = 0.3f; p.filterEnv = 0.55f; p.fA = 0.005f; p.fD = 0.22f; p.fS = 0.15f; p.drive = 0.35f;
            p.aA = 0.005f; p.aD = 0.35f; p.aS = 0.2f; p.aR = 0.25f; p.reverb = 0.5f; p.roomSize = 0.9f; p.gain = 0.6f; });
        add ("War Horns", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.pulseWidth = 0.4f; p.semiB = -12; p.mixB = 0.4f; p.unison = 3; p.detune = 0.12f; p.sub = 0.3f;
            p.cutoff = 0.22f; p.filterEnv = 0.35f; p.fA = 0.15f; p.fD = 0.6f; p.fS = 0.6f; p.drive = 0.45f;
            p.aA = 0.12f; p.aD = 0.5f; p.aS = 0.9f; p.aR = 0.6f; p.lfoPitch = 0.05f; p.lfoRate = 4.5f; p.vibDelay = 0.8f;
            p.reverb = 0.6f; p.roomSize = 0.95f; p.gain = 0.6f; });
        add ("Knight's Horn", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Triangle; p.mixB = 0.4f; p.unison = 2; p.detune = 0.05f;
            p.cutoff = 0.33f; p.filterEnv = 0.25f; p.keyTrack = 0.4f; p.fA = 0.1f; p.fD = 0.5f; p.fS = 0.65f;
            p.aA = 0.08f; p.aD = 0.4f; p.aS = 0.9f; p.aR = 0.5f; p.lfoPitch = 0.05f; p.lfoRate = 5.0f; p.vibDelay = 0.5f;
            p.delay = 0.15f; p.delayTime = 0.5f; p.reverb = 0.6f; p.roomSize = 0.9f; p.gain = 0.6f; });
        add ("Court Strings", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = 12; p.fineB = 0.08f; p.mixB = 0.3f; p.unison = 3; p.detune = 0.1f;
            p.cutoff = 0.6f; p.filterEnv = 0.08f; p.keyTrack = 0.5f; p.aA = 0.06f; p.aD = 0.4f; p.aS = 0.85f; p.aR = 0.35f;
            p.lfoPitch = 0.08f; p.lfoRate = 5.6f; p.vibDelay = 0.3f; p.chorus = 0.3f; p.reverb = 0.4f; p.roomSize = 0.6f; p.gain = 0.5f; });
        add ("Heroic Strings Octaves", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.1f; p.mixB = 0.5f; p.unison = 4; p.detune = 0.14f;
            p.cutoff = 0.5f; p.filterEnv = 0.15f; p.fA = 0.1f; p.fD = 0.6f; p.fS = 0.6f; p.aA = 0.08f; p.aD = 0.5f; p.aS = 0.9f; p.aR = 0.5f;
            p.lfoPitch = 0.07f; p.lfoRate = 5.2f; p.vibDelay = 0.4f; p.chorus = 0.4f; p.reverb = 0.55f; p.roomSize = 0.85f; p.gain = 0.45f; });
        add ("Coronation Organ", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.waveB = (int) W::Saw; p.semiB = 12; p.mixB = 0.4f; p.sub = 0.45f; p.unison = 2; p.detune = 0.04f;
            p.cutoff = 0.66f; p.filterEnv = 0; p.aA = 0.05f; p.aD = 0.1f; p.aS = 1.0f; p.aR = 0.6f;
            p.chorus = 0.25f; p.reverb = 0.75f; p.roomSize = 1.0f; p.gain = 0.45f; });
        add ("Battle Choir", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.1f; p.mixB = 0.45f; p.unison = 4; p.detune = 0.12f;
            p.cutoff = 0.6f; p.formant = 0.85f; p.vowel = 0.0f; p.drive = 0.2f; p.aA = 0.12f; p.aD = 0.5f; p.aS = 0.9f; p.aR = 0.6f;
            p.chorus = 0.45f; p.reverb = 0.65f; p.roomSize = 0.95f; p.gain = 0.65f; });
        add ("Court Harpsichord Duo", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.pluckDecay = 0.45f; p.pluckTone = 0.95f; p.unison = 2; p.detune = 0.05f; p.waveB = (int) W::Saw; p.semiB = 12; p.mixB = 0.15f;
            p.cutoff = 0.85f; p.filterEnv = 0.12f; p.fD = 0.2f; p.fS = 0; p.aA = 0.001f; p.aD = 1.2f; p.aS = 0.0f; p.aR = 0.2f;
            p.chorus = 0.15f; p.reverb = 0.35f; p.roomSize = 0.5f; p.gain = 0.65f; });

        // ---------------- percussion & battle drums
        cat = "Percussion & Battle Drums";
        // v10: the taiko is gone; a European medieval war drum (rope-tuned, calfskin, a little snare buzz)
        add ("Medieval War Drum", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Noise; p.mixB = 0.16f; p.sub = 0.35f; p.drive = 0.18f;
            p.pitchEnv = 7; p.pitchTime = 0.05f; p.cutoff = 0.33f; p.filterEnv = 0.22f; p.fA = 0.001f; p.fD = 0.12f; p.fS = 0.05f; p.keyTrack = 0.25f;
            p.aA = 0.001f; p.aD = 0.6f; p.aS = 0.0f; p.aR = 0.55f; p.reverb = 0.45f; p.roomSize = 0.8f; p.gain = 1.1f; });
        add ("Medieval Field Snare", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Triangle; p.mixB = 0.45f; p.drive = 0.12f; p.pitchEnv = 4; p.pitchTime = 0.03f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.6f; p.resonance = 0.25f; p.filterEnv = 0.1f; p.fD = 0.08f; p.fS = 0;
            p.aA = 0.001f; p.aD = 0.28f; p.aS = 0.0f; p.aR = 0.22f; p.reverb = 0.35f; p.roomSize = 0.6f; p.gain = 0.9f; });
        add ("Concert Timpani", [] (SynthParams& p) {
            // pitched kettle drum: the fundamental plus the 1.5x "fifth" partial that makes a timpani sing
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 7.02f; p.fineB = 0.0f; p.mixB = 0.28f; p.noise = 0.06f; p.sub = 0.1f;
            p.pitchEnv = 1.2f; p.pitchTime = 0.04f; p.cutoff = 0.36f; p.filterEnv = 0.25f; p.fA = 0.001f; p.fD = 0.2f; p.fS = 0.1f;
            p.aA = 0.002f; p.aD = 1.8f; p.aS = 0.0f; p.aR = 1.4f; p.reverb = 0.5f; p.roomSize = 0.85f; p.gain = 1.0f; });
        add ("Big Bass Drum", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Noise; p.mixB = 0.08f; p.sub = 0.7f; p.drive = 0.3f;
            p.pitchEnv = 24; p.pitchTime = 0.05f; p.cutoff = 0.2f; p.keyTrack = 0.0f;
            p.aA = 0.001f; p.aD = 0.55f; p.aS = 0.0f; p.aR = 0.5f; p.reverb = 0.4f; p.roomSize = 0.9f; p.gain = 1.3f; });
        add ("War Toms", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.mixB = 0.3f; p.noise = 0.12f; p.drive = 0.2f;
            p.pitchEnv = 9; p.pitchTime = 0.08f; p.cutoff = 0.4f; p.filterEnv = 0.2f; p.fD = 0.1f; p.fS = 0;
            p.aA = 0.001f; p.aD = 0.4f; p.aS = 0.0f; p.aR = 0.35f; p.reverb = 0.45f; p.roomSize = 0.85f; p.gain = 1.1f; });
        add ("Battle Snare", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Triangle; p.mixB = 0.35f; p.drive = 0.3f;
            p.pitchEnv = 7; p.pitchTime = 0.03f; p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.7f; p.resonance = 0.25f; p.keyTrack = 0.0f;
            p.aA = 0.001f; p.aD = 0.18f; p.aS = 0.0f; p.aR = 0.18f; p.reverb = 0.45f; p.roomSize = 0.8f; p.gain = 1.0f; });
        add ("Marching Snare", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Sine; p.mixB = 0.25f;
            p.filterMode = (int) FilterMode::HighPass; p.cutoff = 0.55f; p.resonance = 0.2f; p.keyTrack = 0.0f;
            p.aA = 0.001f; p.aD = 0.12f; p.aS = 0.0f; p.aR = 0.12f; p.reverb = 0.3f; p.roomSize = 0.6f; p.gain = 0.9f; });
        add ("Frame Drum", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Noise; p.mixB = 0.3f; p.pitchEnv = 5; p.pitchTime = 0.04f;
            p.cutoff = 0.35f; p.filterEnv = 0.25f; p.fD = 0.06f; p.fS = 0; p.keyTrack = 0.3f;
            p.aA = 0.001f; p.aD = 0.3f; p.aS = 0.0f; p.aR = 0.25f; p.reverb = 0.35f; p.roomSize = 0.6f; p.gain = 1.1f; });
        add ("Bodhran", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Noise; p.mixB = 0.2f; p.sub = 0.2f; p.pitchEnv = 8; p.pitchTime = 0.05f;
            p.cutoff = 0.3f; p.filterEnv = 0.3f; p.fD = 0.05f; p.fS = 0; p.aA = 0.001f; p.aD = 0.35f; p.aS = 0.0f; p.aR = 0.3f;
            p.reverb = 0.3f; p.roomSize = 0.5f; p.gain = 1.1f; });
        add ("Timpani Roll", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Noise; p.mixB = 0.15f; p.sub = 0.25f; p.pitchEnv = 2; p.pitchTime = 0.05f;
            p.cutoff = 0.3f; p.filterEnv = 0.2f; p.fD = 0.12f; p.fS = 0.0f; p.lfoPitch = 0.03f; p.lfoRate = 3.0f;
            p.aA = 0.002f; p.aD = 1.2f; p.aS = 0.0f; p.aR = 1.0f; p.reverb = 0.55f; p.roomSize = 0.9f; p.gain = 1.0f; });
        add ("Tam-Tam Gong", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 13.7f; p.fineB = 0.3f; p.mixB = 0.35f; p.fm = 0.8f; p.noise = 0.1f;
            p.pitchEnv = -1; p.pitchTime = 2.0f; p.cutoff = 0.55f; p.filterEnv = 0.2f; p.fA = 0.6f; p.fD = 2.0f; p.fS = 0.3f;
            p.lfoPitch = 0.05f; p.lfoRate = 1.5f; p.aA = 0.01f; p.aD = 6.0f; p.aS = 0.0f; p.aR = 5.0f;
            p.chorus = 0.3f; p.reverb = 0.7f; p.roomSize = 1.0f; p.gain = 0.75f; });
        add ("Crash Cymbal", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Square; p.semiB = 31; p.mixB = 0.15f; p.fm = 0.6f;
            p.filterMode = (int) FilterMode::HighPass; p.cutoff = 0.72f; p.resonance = 0.15f; p.keyTrack = 0.0f;
            p.aA = 0.001f; p.aD = 2.2f; p.aS = 0.0f; p.aR = 2.0f; p.reverb = 0.5f; p.roomSize = 0.85f; p.gain = 0.55f; });
        add ("Tambourine", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Square; p.semiB = 36; p.mixB = 0.2f; p.fm = 0.4f;
            p.filterMode = (int) FilterMode::HighPass; p.cutoff = 0.82f; p.keyTrack = 0.0f; p.lfoFilter = 0.15f; p.lfoRate = 18.0f;
            p.aA = 0.001f; p.aD = 0.18f; p.aS = 0.0f; p.aR = 0.15f; p.reverb = 0.3f; p.roomSize = 0.5f; p.gain = 0.55f; });
        add ("Anvil Strike", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 37.3f; p.mixB = 0.35f; p.fm = 0.9f;
            p.cutoff = 0.9f; p.filterEnv = 0; p.aA = 0.001f; p.aD = 0.9f; p.aS = 0.0f; p.aR = 0.8f;
            p.reverb = 0.45f; p.roomSize = 0.8f; p.gain = 0.6f; });
        add ("Castanets", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Sine; p.semiB = 24; p.mixB = 0.3f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.75f; p.resonance = 0.6f; p.keyTrack = 0.0f;
            p.aA = 0.001f; p.aD = 0.05f; p.aS = 0.0f; p.aR = 0.05f; p.reverb = 0.3f; p.roomSize = 0.5f; p.gain = 1.1f; });
        add ("Thunder Drum Ensemble", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Noise; p.mixB = 0.3f; p.sub = 0.6f; p.unison = 3; p.detune = 0.3f; p.drive = 0.5f;
            p.pitchEnv = 12; p.pitchTime = 0.1f; p.cutoff = 0.25f; p.filterEnv = 0.3f; p.fD = 0.15f; p.fS = 0; p.keyTrack = 0;
            p.aA = 0.001f; p.aD = 1.1f; p.aS = 0.0f; p.aR = 1.0f; p.reverb = 0.7f; p.roomSize = 1.0f; p.gain = 1.0f; });
        add ("Woodblock", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 17.5f; p.mixB = 0.3f; p.fm = 0.5f; p.pitchEnv = 3; p.pitchTime = 0.01f;
            p.cutoff = 0.8f; p.aA = 0.001f; p.aD = 0.08f; p.aS = 0.0f; p.aR = 0.08f; p.reverb = 0.3f; p.roomSize = 0.5f; p.gain = 0.9f; });

        // ---------------- melody leads
        cat = "Melody Leads";
        add ("Solo Violin", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.04f; p.mixB = 0.3f;
            p.filterMode = (int) FilterMode::LowPass; p.cutoff = 0.6f; p.resonance = 0.15f; p.keyTrack = 0.6f; p.filterEnv = 0.05f;
            p.aA = 0.08f; p.aD = 0.4f; p.aS = 0.9f; p.aR = 0.3f; p.lfoPitch = 0.16f; p.lfoRate = 5.8f; p.vibDelay = 0.25f;
            p.reverb = 0.45f; p.roomSize = 0.75f; p.gain = 0.5f; });
        add ("Solo Cello", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.pulseWidth = 0.3f; p.semiB = -12; p.mixB = 0.25f;
            p.cutoff = 0.42f; p.resonance = 0.2f; p.keyTrack = 0.5f; p.aA = 0.12f; p.aD = 0.5f; p.aS = 0.9f; p.aR = 0.4f;
            p.lfoPitch = 0.12f; p.lfoRate = 5.2f; p.vibDelay = 0.35f; p.reverb = 0.45f; p.roomSize = 0.75f; p.gain = 0.55f; });
        add ("Elven Flute", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.semiB = 12; p.mixB = 0.15f; p.noise = 0.08f;
            p.cutoff = 0.65f; p.lfoPitch = 0.12f; p.lfoRate = 5.2f; p.vibDelay = 0.3f; p.aA = 0.08f; p.aD = 0.3f; p.aS = 0.85f; p.aR = 0.4f;
            p.chorus = 0.2f; p.delay = 0.25f; p.delayTime = 0.375f; p.reverb = 0.6f; p.roomSize = 0.9f; p.gain = 0.8f; });
        add ("Tin Whistle", [] (SynthParams& p) {
            p.waveA = (int) W::Triangle; p.waveB = (int) W::Square; p.pulseWidth = 0.2f; p.mixB = 0.1f; p.noise = 0.05f;
            p.cutoff = 0.7f; p.aA = 0.02f; p.aD = 0.2f; p.aS = 0.85f; p.aR = 0.1f; p.lfoPitch = 0.1f; p.lfoRate = 6.0f; p.vibDelay = 0.2f;
            p.reverb = 0.3f; p.roomSize = 0.5f; p.gain = 0.6f; });
        add ("Ocarina", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.mixB = 0.2f; p.noise = 0.04f;
            p.cutoff = 0.5f; p.aA = 0.04f; p.aD = 0.2f; p.aS = 0.9f; p.aR = 0.2f; p.lfoPitch = 0.08f; p.lfoRate = 5.0f; p.vibDelay = 0.4f;
            p.reverb = 0.5f; p.roomSize = 0.8f; p.gain = 0.85f; });
        add ("Solo Horn Call", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Triangle; p.mixB = 0.4f; p.cutoff = 0.32f; p.filterEnv = 0.3f; p.fA = 0.08f; p.fD = 0.5f; p.fS = 0.6f;
            p.aA = 0.06f; p.aD = 0.4f; p.aS = 0.9f; p.aR = 0.4f; p.lfoPitch = 0.05f; p.lfoRate = 5.0f; p.vibDelay = 0.5f;
            p.delay = 0.2f; p.delayTime = 0.5f; p.reverb = 0.65f; p.roomSize = 0.95f; p.gain = 0.6f; });
        add ("Boy Soprano", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Triangle; p.mixB = 0.4f; p.cutoff = 0.65f; p.formant = 0.8f; p.vowel = 0.35f;
            p.aA = 0.15f; p.aD = 0.4f; p.aS = 0.9f; p.aR = 0.6f; p.lfoPitch = 0.1f; p.lfoRate = 5.0f; p.vibDelay = 0.45f;
            p.chorus = 0.2f; p.reverb = 0.7f; p.roomSize = 1.0f; p.gain = 0.7f; });
        add ("Bard's Fiddle", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.fineB = 0.1f; p.mixB = 0.35f; p.drive = 0.15f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.62f; p.resonance = 0.3f; p.keyTrack = 0.6f;
            p.aA = 0.03f; p.aD = 0.2f; p.aS = 0.85f; p.aR = 0.15f; p.lfoPitch = 0.12f; p.lfoRate = 6.0f; p.vibDelay = 0.2f;
            p.reverb = 0.3f; p.roomSize = 0.45f; p.gain = 0.8f; });

        // ---------------- basses
        cat = "Orchestral Bass";
        add ("Contrabass Pizzicato", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.pluckDecay = 0.25f; p.pluckTone = 0.3f; p.waveB = (int) W::Sine; p.mixB = 0.35f;
            p.cutoff = 0.4f; p.aA = 0.001f; p.aD = 0.9f; p.aS = 0.0f; p.aR = 0.3f; p.reverb = 0.4f; p.roomSize = 0.75f; p.gain = 1.0f; });
        add ("Cello & Bass Section", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.08f; p.mixB = 0.5f; p.unison = 3; p.detune = 0.1f;
            p.cutoff = 0.3f; p.filterEnv = 0.12f; p.keyTrack = 0.3f; p.aA = 0.06f; p.aD = 0.4f; p.aS = 0.9f; p.aR = 0.3f;
            p.lfoPitch = 0.05f; p.lfoRate = 4.8f; p.vibDelay = 0.6f; p.reverb = 0.4f; p.roomSize = 0.75f; p.gain = 0.6f; });
        add ("Tuba", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Sine; p.mixB = 0.4f; p.sub = 0.3f;
            p.cutoff = 0.22f; p.filterEnv = 0.25f; p.fA = 0.04f; p.fD = 0.4f; p.fS = 0.5f; p.drive = 0.15f;
            p.aA = 0.04f; p.aD = 0.3f; p.aS = 0.9f; p.aR = 0.2f; p.reverb = 0.35f; p.roomSize = 0.7f; p.gain = 0.8f; });
        add ("Low Choir Bass", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.mixB = 0.4f; p.unison = 3; p.detune = 0.07f;
            p.cutoff = 0.4f; p.formant = 0.85f; p.vowel = 1.0f; p.aA = 0.25f; p.aS = 0.9f; p.aR = 0.8f;
            p.chorus = 0.3f; p.reverb = 0.6f; p.roomSize = 0.95f; p.gain = 0.8f; });
        add ("Sub Drone Bass", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.mixB = 0.3f; p.sub = 0.5f;
            p.cutoff = 0.3f; p.aA = 0.3f; p.aD = 1.0f; p.aS = 0.95f; p.aR = 1.5f; p.lfoFilter = 0.1f; p.lfoRate = 0.2f;
            p.reverb = 0.4f; p.roomSize = 0.9f; p.gain = 0.9f; });
        add ("Harp Bass", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.pluckDecay = 0.6f; p.pluckTone = 0.4f; p.waveB = (int) W::Sine; p.mixB = 0.2f;
            p.cutoff = 0.5f; p.aA = 0.001f; p.aD = 2.0f; p.aS = 0.0f; p.aR = 0.8f; p.reverb = 0.5f; p.roomSize = 0.8f; p.gain = 0.95f; });

        // ---------------- dungeon ambience
        cat = "Dungeon Ambience";
        add ("Dungeon Depths", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Table; p.tableB = 0.7f; p.semiB = -12; p.mixB = 0.4f; p.unison = 4; p.detune = 0.22f; p.sub = 0.3f;
            p.cutoff = 0.2f; p.resonance = 0.3f; p.lfoFilter = 0.25f; p.lfoRate = 0.06f;
            p.aA = 2.5f; p.aD = 2.0f; p.aS = 0.9f; p.aR = 4.0f; p.chorus = 0.4f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.65f; });
        add ("Crypt Wind", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Sine; p.semiB = -12; p.mixB = 0.1f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.5f; p.resonance = 0.9f; p.keyTrack = 1.0f; p.lfoFilter = 0.45f; p.lfoRate = 0.13f;
            p.lfoPitch = 0.0f; p.aA = 2.5f; p.aS = 0.8f; p.aR = 3.5f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 1.3f; });
        add ("Catacomb Drone", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.3f; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.2f; p.mixB = 0.5f; p.unison = 3; p.detune = 0.25f; p.sub = 0.4f;
            p.cutoff = 0.25f; p.formant = 0.55f; p.vowel = 1.0f; p.drive = 0.35f; p.lfoFilter = 0.2f; p.lfoRate = 0.09f;
            p.aA = 3.0f; p.aS = 1.0f; p.aR = 4.0f; p.reverb = 0.8f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("Torchlit Corridor", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.35f; p.waveB = (int) W::Noise; p.mixB = 0.18f; p.unison = 2; p.detune = 0.1f;
            p.cutoff = 0.35f; p.lfoFilter = 0.15f; p.lfoRate = 7.5f; p.aA = 1.5f; p.aS = 0.85f; p.aR = 2.5f;
            p.delay = 0.2f; p.delayTime = 0.7f; p.reverb = 0.7f; p.roomSize = 0.85f; p.gain = 0.7f; });
        add ("Dripping Cavern", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 19; p.mixB = 0.15f; p.fm = 0.15f;
            p.pitchEnv = -14; p.pitchTime = 0.04f; p.cutoff = 0.85f; p.aA = 0.001f; p.aD = 0.35f; p.aS = 0.0f; p.aR = 0.4f;
            p.delay = 0.5f; p.delayTime = 0.43f; p.delayFeedback = 0.55f; p.reverb = 0.9f; p.roomSize = 1.0f; p.gain = 0.75f; });
        add ("Haunted Halls", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.6f; p.waveB = (int) W::Table; p.tableB = 0.2f; p.semiB = 0.3f; p.mixB = 0.5f; p.unison = 4; p.detune = 0.3f;
            p.cutoff = 0.45f; p.lfoPitch = 0.25f; p.lfoRate = 0.3f; p.formant = 0.3f; p.vowel = 0.7f;
            p.aA = 2.0f; p.aS = 0.85f; p.aR = 3.5f; p.chorus = 0.7f; p.delay = 0.3f; p.delayTime = 0.8f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("Undead Choir", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.25f; p.mixB = 0.5f; p.unison = 4; p.detune = 0.25f;
            p.cutoff = 0.5f; p.formant = 0.9f; p.vowel = 0.8f; p.lfoPitch = 0.15f; p.lfoRate = 0.4f;
            p.aA = 1.2f; p.aS = 0.9f; p.aR = 2.5f; p.chorus = 0.5f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("Lich Throne", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 6.5f; p.fineB = 0.2f; p.mixB = 0.3f; p.fm = 0.7f; p.sub = 0.3f;
            p.cutoff = 0.5f; p.aA = 0.6f; p.aD = 4.0f; p.aS = 0.5f; p.aR = 4.0f; p.lfoFilter = 0.2f; p.lfoRate = 0.1f;
            p.chorus = 0.4f; p.delay = 0.3f; p.delayTime = 1.0f; p.reverb = 0.9f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("Bone Chimes", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 19.4f; p.mixB = 0.3f; p.fm = 0.55f;
            p.cutoff = 0.7f; p.aA = 0.001f; p.aD = 0.3f; p.aS = 0.0f; p.aR = 0.35f;
            p.delay = 0.35f; p.delayTime = 0.33f; p.delayFeedback = 0.45f; p.reverb = 0.75f; p.roomSize = 0.95f; p.gain = 0.8f; });
        add ("Ghostly Whispers", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Saw; p.mixB = 0.15f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.62f; p.resonance = 0.5f; p.keyTrack = 0.8f;
            p.formant = 0.9f; p.vowel = 0.5f; p.lfoFilter = 0.35f; p.lfoRate = 1.1f;
            p.aA = 1.0f; p.aS = 0.7f; p.aR = 2.5f; p.chorus = 0.6f; p.delay = 0.35f; p.delayTime = 0.6f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 1.4f; });
        add ("Abyssal Rumble", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Sine; p.semiB = -24; p.mixB = 0.5f; p.sub = 0.7f; p.drive = 0.4f;
            p.cutoff = 0.1f; p.keyTrack = 0.0f; p.lfoFilter = 0.2f; p.lfoRate = 0.15f;
            p.aA = 3.0f; p.aS = 1.0f; p.aR = 4.0f; p.reverb = 0.8f; p.roomSize = 1.0f; p.gain = 1.0f; });
        add ("Cursed Tomb", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = 1; p.fineB = 0.1f; p.mixB = 0.5f; p.unison = 3; p.detune = 0.4f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.4f; p.resonance = 0.55f; p.lfoFilter = 0.3f; p.lfoRate = 0.2f;
            p.aA = 2.0f; p.aS = 0.9f; p.aR = 3.0f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.65f; });
        add ("Spider Den", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Square; p.pulseWidth = 0.1f; p.semiB = 24; p.mixB = 0.12f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.78f; p.resonance = 0.85f; p.keyTrack = 0.5f; p.lfoFilter = 0.3f; p.lfoRate = 9.0f;
            p.aA = 0.8f; p.aS = 0.6f; p.aR = 2.0f; p.delay = 0.3f; p.delayTime = 0.2f; p.reverb = 0.7f; p.roomSize = 0.9f; p.gain = 1.1f; });
        add ("Dragon Hoard Glimmer", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 24; p.fineB = 0.15f; p.mixB = 0.3f; p.fm = 0.35f; p.unison = 3; p.detune = 0.08f;
            p.lfoPitch = 0.15f; p.lfoRate = 7.0f; p.cutoff = 0.9f; p.aA = 1.0f; p.aD = 2.0f; p.aS = 0.5f; p.aR = 3.0f;
            p.chorus = 0.6f; p.delay = 0.55f; p.delayTime = 0.21f; p.delayFeedback = 0.65f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.5f; });
        add ("Forgotten Shrine", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.5f; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.3f; p.unison = 3; p.detune = 0.12f;
            p.cutoff = 0.6f; p.formant = 0.6f; p.vowel = 0.2f; p.aA = 1.8f; p.aS = 0.85f; p.aR = 3.5f;
            p.chorus = 0.5f; p.delay = 0.3f; p.delayTime = 0.9f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("Vampire Castle Organ", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.waveB = (int) W::Saw; p.semiB = -12; p.mixB = 0.45f; p.sub = 0.4f; p.unison = 2; p.detune = 0.06f;
            p.cutoff = 0.55f; p.aA = 0.05f; p.aD = 0.1f; p.aS = 1.0f; p.aR = 0.8f; p.lfoPitch = 0.04f; p.lfoRate = 6.0f;
            p.chorus = 0.35f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.45f; });
        add ("Underground Lake", [] (SynthParams& p) {
            p.waveA = (int) W::Triangle; p.waveB = (int) W::Sine; p.semiB = 7; p.mixB = 0.35f; p.unison = 3; p.detune = 0.15f;
            p.cutoff = 0.45f; p.lfoPitch = 0.06f; p.lfoRate = 0.2f; p.aA = 2.0f; p.aS = 0.85f; p.aR = 4.0f;
            p.chorus = 0.7f; p.delay = 0.45f; p.delayTime = 0.75f; p.delayFeedback = 0.6f; p.reverb = 0.9f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("Goblin Warrens", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.2f; p.waveB = (int) W::Noise; p.mixB = 0.2f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.5f; p.resonance = 0.6f; p.lfoFilter = 0.35f; p.lfoRate = 3.5f;
            p.aA = 0.6f; p.aS = 0.8f; p.aR = 1.5f; p.delay = 0.25f; p.delayTime = 0.3f; p.reverb = 0.7f; p.roomSize = 0.85f; p.gain = 0.6f; });

        // ---------------- monster & undead sound effects
        cat = "Monster & Undead FX";
        add ("FX Monster Growl", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.semiB = -12; p.fineB = 0.4f; p.mixB = 0.5f; p.sub = 0.5f; p.unison = 3; p.detune = 0.4f; p.drive = 0.7f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.3f; p.resonance = 0.5f; p.lfoFilter = 0.5f; p.lfoRate = 14.0f;
            p.formant = 0.6f; p.vowel = 0.9f; p.pitchEnv = -5; p.pitchTime = 0.6f;
            p.aA = 0.08f; p.aD = 0.8f; p.aS = 0.5f; p.aR = 0.6f; p.reverb = 0.55f; p.roomSize = 0.9f; p.gain = 0.8f; });
        add ("FX Dragon Roar", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Saw; p.semiB = -24; p.mixB = 0.45f; p.sub = 0.5f; p.drive = 0.8f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.35f; p.resonance = 0.45f; p.filterEnv = 0.3f; p.fA = 0.3f; p.fD = 1.2f; p.fS = 0.3f;
            p.formant = 0.5f; p.vowel = 0.2f; p.pitchEnv = 7; p.pitchTime = 1.5f; p.lfoPitch = 0.6f; p.lfoRate = 9.0f;
            p.aA = 0.2f; p.aD = 1.5f; p.aS = 0.3f; p.aR = 1.2f; p.reverb = 0.7f; p.roomSize = 1.0f; p.gain = 0.9f; });
        add ("FX Skeleton Rattle", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.pluckDecay = 0.05f; p.pluckTone = 1.0f; p.waveB = (int) W::Noise; p.mixB = 0.3f;
            p.filterMode = (int) FilterMode::HighPass; p.cutoff = 0.5f; p.keyTrack = 0.0f;
            p.aA = 0.001f; p.aD = 0.07f; p.aS = 0.0f; p.aR = 0.07f; p.reverb = 0.5f; p.roomSize = 0.8f; p.gain = 1.1f; });
        add ("FX Zombie Groan", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.3f; p.mixB = 0.5f; p.drive = 0.4f;
            p.cutoff = 0.35f; p.formant = 0.95f; p.vowel = 1.0f; p.lfoFilter = 0.3f; p.lfoRate = 0.8f; p.pitchEnv = 3; p.pitchTime = 1.5f;
            p.lfoPitch = 0.3f; p.lfoRate = 0.9f; p.aA = 0.4f; p.aD = 1.0f; p.aS = 0.6f; p.aR = 1.0f; p.reverb = 0.6f; p.roomSize = 0.9f; p.gain = 0.8f; });
        add ("FX Ghost Wail", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.semiB = 12; p.mixB = 0.3f; p.noise = 0.06f;
            p.formant = 0.5f; p.vowel = 0.6f; p.lfoPitch = 0.7f; p.lfoRate = 5.5f; p.pitchEnv = -12; p.pitchTime = 1.2f; p.cutoff = 0.7f;
            p.aA = 0.5f; p.aD = 1.0f; p.aS = 0.7f; p.aR = 2.0f; p.chorus = 0.5f; p.delay = 0.4f; p.delayTime = 0.5f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.8f; });
        add ("FX Banshee Shriek", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.3f; p.unison = 3; p.detune = 0.35f;
            p.formant = 0.7f; p.vowel = 0.0f; p.lfoPitch = 1.2f; p.lfoRate = 7.0f; p.pitchEnv = 14; p.pitchTime = 1.0f; p.cutoff = 0.8f;
            p.aA = 0.1f; p.aD = 1.0f; p.aS = 0.4f; p.aR = 1.5f; p.delay = 0.35f; p.reverb = 0.8f; p.roomSize = 1.0f; p.gain = 0.45f; });
        add ("FX Bat Swarm", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.15f; p.waveB = (int) W::Noise; p.semiB = 24; p.mixB = 0.25f; p.unison = 4; p.detune = 0.8f;
            p.filterMode = (int) FilterMode::HighPass; p.cutoff = 0.6f; p.lfoPitch = 2.5f; p.lfoRate = 16.0f;
            p.aA = 0.05f; p.aD = 0.4f; p.aS = 0.4f; p.aR = 0.4f; p.reverb = 0.6f; p.roomSize = 0.9f; p.gain = 0.35f; });
        add ("FX Spider Skitter", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.mixB = 0.0f; p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.8f; p.resonance = 0.8f; p.keyTrack = 0.6f;
            p.aA = 0.001f; p.aD = 0.03f; p.aS = 0.0f; p.aR = 0.03f; p.reverb = 0.4f; p.roomSize = 0.7f; p.gain = 1.6f; });
        add ("FX Troll Stomp", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Noise; p.mixB = 0.35f; p.sub = 0.8f; p.drive = 0.6f;
            p.pitchEnv = 20; p.pitchTime = 0.08f; p.cutoff = 0.18f; p.keyTrack = 0.0f;
            p.aA = 0.001f; p.aD = 0.6f; p.aS = 0.0f; p.aR = 0.5f; p.reverb = 0.6f; p.roomSize = 1.0f; p.gain = 1.3f; });
        add ("FX Soul Drain", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.8f; p.waveB = (int) W::Saw; p.semiB = -12; p.mixB = 0.4f; p.unison = 4; p.detune = 0.3f;
            p.pitchEnv = 24; p.pitchTime = 2.0f; p.formant = 0.6f; p.vowel = 1.0f; p.cutoff = 0.5f; p.resonance = 0.4f;
            p.aA = 0.3f; p.aS = 0.9f; p.aR = 2.0f; p.chorus = 0.5f; p.reverb = 0.8f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("FX Necrotic Blast", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Saw; p.semiB = -12; p.mixB = 0.5f; p.drive = 0.7f; p.sub = 0.3f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.45f; p.resonance = 0.6f; p.filterEnv = -0.3f; p.fD = 0.5f; p.fS = 0.2f;
            p.pitchEnv = -24; p.pitchTime = 0.3f; p.formant = 0.4f; p.vowel = 0.9f;
            p.aA = 0.005f; p.aD = 0.9f; p.aS = 0.0f; p.aR = 0.8f; p.reverb = 0.7f; p.roomSize = 1.0f; p.gain = 0.9f; });
        add ("FX Resurrection", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = 12; p.fineB = 0.1f; p.mixB = 0.4f; p.unison = 4; p.detune = 0.2f;
            p.pitchEnv = -24; p.pitchTime = 2.5f; p.cutoff = 0.2f; p.filterEnv = 0.6f; p.fA = 2.5f; p.fS = 0.9f; p.formant = 0.6f; p.vowel = 0.0f;
            p.aA = 1.5f; p.aS = 0.9f; p.aR = 3.0f; p.chorus = 0.6f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.5f; });
        add ("FX Poison Cloud", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Saw; p.semiB = -12; p.mixB = 0.3f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.4f; p.resonance = 0.75f; p.lfoFilter = 0.6f; p.lfoRate = 1.6f;
            p.aA = 0.3f; p.aD = 1.0f; p.aS = 0.6f; p.aR = 1.5f; p.chorus = 0.6f; p.reverb = 0.7f; p.roomSize = 0.9f; p.gain = 1.0f; });
        add ("FX Earthquake", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Sine; p.semiB = -24; p.mixB = 0.4f; p.sub = 0.9f; p.drive = 0.7f;
            p.cutoff = 0.12f; p.keyTrack = 0.0f; p.lfoFilter = 0.5f; p.lfoRate = 7.0f; p.lfoPitch = 0.5f;
            p.aA = 0.6f; p.aD = 2.0f; p.aS = 0.6f; p.aR = 2.5f; p.reverb = 0.7f; p.roomSize = 1.0f; p.gain = 1.1f; });

        // ---------------- treasure & dungeon sound effects
        cat = "Treasure & Dungeon FX";
        add ("FX Gold Coins", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 28.6f; p.mixB = 0.35f; p.fm = 0.6f; p.pitchEnv = 2; p.pitchTime = 0.02f;
            p.cutoff = 1.0f; p.aA = 0.001f; p.aD = 0.25f; p.aS = 0.0f; p.aR = 0.25f; p.delay = 0.2f; p.delayTime = 0.09f; p.reverb = 0.45f; p.roomSize = 0.8f; p.gain = 0.55f; });
        add ("FX Chest Open", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.1f; p.waveB = (int) W::Noise; p.semiB = -12; p.mixB = 0.25f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.45f; p.resonance = 0.7f; p.lfoPitch = 1.0f; p.lfoRate = 11.0f;
            p.pitchEnv = -7; p.pitchTime = 0.7f; p.aA = 0.05f; p.aD = 0.7f; p.aS = 0.0f; p.aR = 0.4f; p.reverb = 0.5f; p.roomSize = 0.8f; p.gain = 0.7f; });
        add ("FX Gem Sparkle", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 31; p.fineB = 0.25f; p.mixB = 0.3f; p.fm = 0.45f; p.pitchEnv = 5; p.pitchTime = 0.03f;
            p.cutoff = 1.0f; p.aA = 0.001f; p.aD = 0.6f; p.aS = 0.0f; p.aR = 0.8f; p.chorus = 0.4f; p.delay = 0.5f; p.delayTime = 0.14f; p.delayFeedback = 0.6f;
            p.reverb = 0.7f; p.roomSize = 1.0f; p.gain = 0.5f; });
        add ("FX Key Pickup", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.3f; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.3f;
            p.pitchEnv = -12; p.pitchTime = 0.06f; p.cutoff = 0.85f; p.aA = 0.001f; p.aD = 0.3f; p.aS = 0.0f; p.aR = 0.25f;
            p.delay = 0.25f; p.delayTime = 0.12f; p.reverb = 0.4f; p.gain = 0.45f; });
        add ("FX Trap Trigger", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Noise; p.semiB = -12; p.mixB = 0.4f; p.drive = 0.5f;
            p.pitchEnv = 24; p.pitchTime = 0.08f; p.cutoff = 0.5f; p.filterEnv = 0.3f; p.fD = 0.1f; p.fS = 0;
            p.aA = 0.001f; p.aD = 0.2f; p.aS = 0.0f; p.aR = 0.2f; p.reverb = 0.5f; p.roomSize = 0.8f; p.gain = 0.7f; });
        add ("FX Stone Door", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Saw; p.semiB = -24; p.mixB = 0.35f; p.sub = 0.5f; p.drive = 0.5f;
            p.cutoff = 0.2f; p.keyTrack = 0.0f; p.lfoFilter = 0.3f; p.lfoRate = 9.0f; p.pitchEnv = -2; p.pitchTime = 2.0f;
            p.aA = 0.4f; p.aD = 2.5f; p.aS = 0.3f; p.aR = 1.0f; p.reverb = 0.7f; p.roomSize = 1.0f; p.gain = 1.0f; });
        add ("FX Lever Clank", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Square; p.semiB = 17.2f; p.mixB = 0.4f; p.fm = 0.85f; p.noise = 0.2f;
            p.cutoff = 0.75f; p.aA = 0.001f; p.aD = 0.3f; p.aS = 0.0f; p.aR = 0.3f; p.reverb = 0.55f; p.roomSize = 0.9f; p.gain = 0.6f; });
        add ("FX Potion Bubble", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.mixB = 0.2f; p.pitchEnv = -10; p.pitchTime = 0.05f;
            p.cutoff = 0.7f; p.resonance = 0.3f; p.aA = 0.001f; p.aD = 0.09f; p.aS = 0.0f; p.aR = 0.08f;
            p.delay = 0.2f; p.delayTime = 0.11f; p.reverb = 0.45f; p.roomSize = 0.7f; p.gain = 0.9f; });
        add ("FX Torch Flicker", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.mixB = 0.0f; p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.35f; p.resonance = 0.3f; p.keyTrack = 0.3f;
            p.lfoFilter = 0.45f; p.lfoRate = 11.0f; p.aA = 0.3f; p.aS = 0.7f; p.aR = 0.8f; p.reverb = 0.5f; p.roomSize = 0.8f; p.gain = 1.3f; });
        add ("FX Water Drip", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.mixB = 0.0f; p.pitchEnv = -20; p.pitchTime = 0.03f; p.cutoff = 0.9f;
            p.aA = 0.001f; p.aD = 0.12f; p.aS = 0.0f; p.aR = 0.12f; p.delay = 0.4f; p.delayTime = 0.37f; p.delayFeedback = 0.5f;
            p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.9f; });
        add ("FX Secret Revealed", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.35f; p.fm = 0.3f; p.unison = 2; p.detune = 0.06f;
            p.pitchEnv = -3; p.pitchTime = 0.1f; p.cutoff = 0.95f; p.aA = 0.005f; p.aD = 1.5f; p.aS = 0.2f; p.aR = 1.8f;
            p.chorus = 0.4f; p.delay = 0.4f; p.delayTime = 0.25f; p.reverb = 0.75f; p.roomSize = 1.0f; p.gain = 0.55f; });
        add ("FX Mimic Bite", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Saw; p.semiB = -12; p.mixB = 0.4f; p.drive = 0.7f; p.sub = 0.4f;
            p.pitchEnv = -12; p.pitchTime = 0.12f; p.cutoff = 0.4f; p.filterEnv = 0.4f; p.fD = 0.15f; p.fS = 0;
            p.aA = 0.001f; p.aD = 0.25f; p.aS = 0.0f; p.aR = 0.2f; p.reverb = 0.5f; p.roomSize = 0.8f; p.gain = 0.9f; });
        add ("FX Footstep Echo", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Sine; p.semiB = -12; p.mixB = 0.4f; p.pitchEnv = 6; p.pitchTime = 0.02f;
            p.cutoff = 0.25f; p.keyTrack = 0.2f; p.aA = 0.001f; p.aD = 0.1f; p.aS = 0.0f; p.aR = 0.1f;
            p.delay = 0.45f; p.delayTime = 0.4f; p.delayFeedback = 0.5f; p.reverb = 0.8f; p.roomSize = 1.0f; p.gain = 1.4f; });

        // ---------------- spells & combat sound effects
        cat = "Spells & Combat FX";
        add ("FX Lightning Bolt", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Saw; p.semiB = 12; p.mixB = 0.35f; p.drive = 0.8f;
            p.filterMode = (int) FilterMode::HighPass; p.cutoff = 0.4f; p.pitchEnv = 24; p.pitchTime = 0.1f; p.lfoPitch = 1.5f; p.lfoRate = 30.0f;
            p.aA = 0.001f; p.aD = 0.6f; p.aS = 0.0f; p.aR = 0.6f; p.reverb = 0.7f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("FX Arcane Missile", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.3f; p.waveB = (int) W::Sine; p.semiB = 7; p.mixB = 0.4f; p.fm = 0.3f;
            p.pitchEnv = 24; p.pitchTime = 0.15f; p.cutoff = 0.7f; p.resonance = 0.4f; p.aA = 0.001f; p.aD = 0.35f; p.aS = 0.0f; p.aR = 0.3f;
            p.delay = 0.4f; p.delayTime = 0.15f; p.delayFeedback = 0.5f; p.reverb = 0.55f; p.roomSize = 0.9f; p.gain = 0.45f; });
        add ("FX Shield Up", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.3f; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.4f; p.unison = 3; p.detune = 0.15f;
            p.pitchEnv = -12; p.pitchTime = 0.4f; p.cutoff = 0.5f; p.filterEnv = 0.4f; p.fA = 0.3f; p.fS = 0.5f;
            p.aA = 0.05f; p.aD = 0.8f; p.aS = 0.5f; p.aR = 1.0f; p.chorus = 0.6f; p.reverb = 0.65f; p.roomSize = 0.9f; p.gain = 0.55f; });
        add ("FX Holy Smite", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = 12; p.fineB = 0.1f; p.mixB = 0.4f; p.unison = 4; p.detune = 0.15f;
            p.pitchEnv = 12; p.pitchTime = 0.2f; p.cutoff = 0.7f; p.formant = 0.6f; p.vowel = 0.0f;
            p.aA = 0.005f; p.aD = 1.5f; p.aS = 0.3f; p.aR = 2.0f; p.chorus = 0.5f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.45f; });
        add ("FX Dark Portal", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = -12; p.fineB = 0.35f; p.mixB = 0.5f; p.unison = 4; p.detune = 0.5f; p.sub = 0.4f;
            p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.35f; p.resonance = 0.6f; p.lfoFilter = 0.6f; p.lfoRate = 2.5f;
            p.pitchEnv = 12; p.pitchTime = 2.0f; p.aA = 0.4f; p.aS = 0.9f; p.aR = 2.0f; p.reverb = 0.8f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("FX Mana Restore", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Sine; p.semiB = 19; p.mixB = 0.25f; p.fm = 0.25f; p.unison = 2; p.detune = 0.08f;
            p.pitchEnv = -12; p.pitchTime = 0.8f; p.cutoff = 0.9f; p.aA = 0.2f; p.aD = 1.2f; p.aS = 0.3f; p.aR = 1.5f;
            p.chorus = 0.5f; p.delay = 0.4f; p.delayTime = 0.2f; p.reverb = 0.75f; p.roomSize = 1.0f; p.gain = 0.55f; });
        add ("FX Critical Hit", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Square; p.semiB = -12; p.mixB = 0.4f; p.drive = 0.8f; p.sub = 0.3f;
            p.pitchEnv = 12; p.pitchTime = 0.04f; p.cutoff = 0.6f; p.filterEnv = 0.3f; p.fD = 0.08f; p.fS = 0;
            p.aA = 0.001f; p.aD = 0.18f; p.aS = 0.0f; p.aR = 0.2f; p.reverb = 0.55f; p.roomSize = 0.9f; p.gain = 0.8f; });
        add ("FX Freeze Spell", [] (SynthParams& p) {
            p.waveA = (int) W::Pluck; p.pluckDecay = 0.5f; p.pluckTone = 1.0f; p.waveB = (int) W::Noise; p.mixB = 0.15f;
            p.filterMode = (int) FilterMode::HighPass; p.cutoff = 0.5f; p.pitchEnv = -5; p.pitchTime = 0.3f;
            p.aA = 0.001f; p.aD = 1.0f; p.aS = 0.0f; p.aR = 1.0f; p.chorus = 0.4f; p.delay = 0.45f; p.delayTime = 0.17f; p.delayFeedback = 0.55f;
            p.reverb = 0.8f; p.roomSize = 1.0f; p.gain = 0.9f; });
        add ("FX Teleport Out", [] (SynthParams& p) {
            p.waveA = (int) W::Square; p.pulseWidth = 0.25f; p.waveB = (int) W::Saw; p.semiB = 12; p.mixB = 0.3f; p.fm = 0.4f;
            p.pitchEnv = -36; p.pitchTime = 0.3f; p.cutoff = 0.75f; p.aA = 0.001f; p.aD = 0.4f; p.aS = 0.0f; p.aR = 0.3f;
            p.delay = 0.35f; p.delayTime = 0.1f; p.reverb = 0.6f; p.gain = 0.45f; });
        add ("FX Buff Aura", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.15f; p.waveB = (int) W::Sine; p.semiB = 7; p.mixB = 0.4f; p.unison = 4; p.detune = 0.12f;
            p.pitchEnv = -7; p.pitchTime = 1.0f; p.cutoff = 0.55f; p.lfoFilter = 0.2f; p.lfoRate = 3.0f;
            p.aA = 0.4f; p.aS = 0.8f; p.aR = 1.5f; p.chorus = 0.6f; p.reverb = 0.7f; p.roomSize = 0.95f; p.gain = 0.55f; });
        add ("FX Sword Slash", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.mixB = 0.0f; p.filterMode = (int) FilterMode::BandPass; p.cutoff = 0.5f; p.resonance = 0.5f;
            p.filterEnv = 0.4f; p.fA = 0.06f; p.fD = 0.12f; p.fS = 0.0f; p.keyTrack = 0.3f;
            p.aA = 0.04f; p.aD = 0.15f; p.aS = 0.0f; p.aR = 0.12f; p.reverb = 0.4f; p.roomSize = 0.7f; p.gain = 1.3f; });
        add ("FX Fire Spell Roar", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Saw; p.semiB = -12; p.mixB = 0.3f; p.sub = 0.3f; p.drive = 0.6f;
            p.cutoff = 0.25f; p.filterEnv = 0.5f; p.fA = 0.2f; p.fD = 1.0f; p.fS = 0.3f; p.lfoFilter = 0.3f; p.lfoRate = 12.0f;
            p.aA = 0.1f; p.aD = 1.2f; p.aS = 0.3f; p.aR = 1.0f; p.reverb = 0.6f; p.roomSize = 0.9f; p.gain = 0.9f; });
