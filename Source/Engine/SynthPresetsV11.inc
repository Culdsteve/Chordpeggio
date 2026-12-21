// v11 sounds: pads for the relaxing ambient and themed scenes, and a few creature / place effects.
        cat = "Synth Pads";
        add ("Witchlight Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.55f; p.waveB = (int) W::Saw; p.fineB = 0.14f; p.mixB = 0.35f; p.unison = 3; p.detune = 0.18f;
            p.cutoff = 0.4f; p.resonance = 0.25f; p.lfoFilter = 0.18f; p.lfoRate = 0.3f; p.lfoPitch = 0.04f;
            p.aA = 1.1f; p.aD = 1.5f; p.aS = 0.8f; p.aR = 2.2f; p.chorus = 0.55f; p.reverb = 0.75f; p.roomSize = 0.92f; p.gain = 0.5f; });
        add ("Swamp Mist Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Noise; p.mixB = 0.12f; p.unison = 3; p.detune = 0.12f; p.sub = 0.25f;
            p.cutoff = 0.28f; p.resonance = 0.3f; p.lfoFilter = 0.15f; p.lfoRate = 0.18f;
            p.aA = 1.4f; p.aD = 1.5f; p.aS = 0.85f; p.aR = 2.4f; p.chorus = 0.4f; p.reverb = 0.7f; p.roomSize = 0.9f; p.gain = 0.5f; });
        add ("Library Dust Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Triangle; p.waveB = (int) W::Sine; p.semiB = 12; p.mixB = 0.25f; p.unison = 2; p.detune = 0.08f;
            p.cutoff = 0.45f; p.aA = 0.9f; p.aD = 1.2f; p.aS = 0.85f; p.aR = 2.0f;
            p.chorus = 0.45f; p.delay = 0.2f; p.delayTime = 0.5f; p.delayFeedback = 0.35f; p.reverb = 0.65f; p.roomSize = 0.8f; p.gain = 0.55f; });
        add ("Faerie Glow Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Sine; p.semiB = 19; p.mixB = 0.18f; p.unison = 4; p.detune = 0.16f;
            p.cutoff = 0.52f; p.lfoFilter = 0.1f; p.lfoRate = 0.5f; p.aA = 1.0f; p.aD = 1.4f; p.aS = 0.8f; p.aR = 2.4f;
            p.chorus = 0.65f; p.delay = 0.3f; p.delayTime = 0.375f; p.delayFeedback = 0.45f; p.reverb = 0.85f; p.roomSize = 1.0f; p.gain = 0.45f; });
        add ("Hearthfire Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Square; p.pulseWidth = 0.4f; p.fineB = 0.06f; p.mixB = 0.35f; p.sub = 0.2f;
            p.unison = 3; p.detune = 0.1f; p.cutoff = 0.34f; p.resonance = 0.1f; p.aA = 0.7f; p.aD = 1.0f; p.aS = 0.9f; p.aR = 1.6f;
            p.chorus = 0.5f; p.reverb = 0.45f; p.roomSize = 0.55f; p.gain = 0.5f; });
        add ("Ancient Oak Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Table; p.tableA = 0.3f; p.waveB = (int) W::Saw; p.semiB = -12; p.mixB = 0.3f; p.unison = 3; p.detune = 0.1f;
            p.formant = 0.35f; p.vowel = 0.6f; p.cutoff = 0.36f; p.aA = 1.5f; p.aD = 1.8f; p.aS = 0.85f; p.aR = 2.5f;
            p.chorus = 0.35f; p.reverb = 0.7f; p.roomSize = 0.9f; p.gain = 0.5f; });
        add ("Desert Tomb Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Saw; p.waveB = (int) W::Saw; p.semiB = 7; p.fineB = 0.05f; p.mixB = 0.3f; p.unison = 3; p.detune = 0.14f;
            p.formant = 0.5f; p.vowel = 0.3f; p.cutoff = 0.33f; p.resonance = 0.2f; p.lfoFilter = 0.12f; p.lfoRate = 0.22f;
            p.aA = 1.2f; p.aD = 1.5f; p.aS = 0.8f; p.aR = 2.3f; p.chorus = 0.4f; p.reverb = 0.75f; p.roomSize = 0.95f; p.gain = 0.5f; });
        add ("Calm Horizon Pad", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Triangle; p.semiB = 12; p.mixB = 0.3f; p.unison = 3; p.detune = 0.09f;
            p.cutoff = 0.5f; p.aA = 1.6f; p.aD = 1.8f; p.aS = 0.9f; p.aR = 2.5f;
            p.chorus = 0.6f; p.reverb = 0.8f; p.roomSize = 0.95f; p.gain = 0.6f; });
        cat = "Monster & Undead FX";
        add ("FX Gorgon Hiss", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Saw; p.mixB = 0.1f; p.cutoff = 0.75f; p.resonance = 0.5f;
            p.filterEnv = -0.3f; p.fA = 0.05f; p.fD = 0.8f; p.fS = 0.3f; p.lfoFilter = 0.3f; p.lfoRate = 7.0f;
            p.aA = 0.05f; p.aD = 0.8f; p.aS = 0.4f; p.aR = 0.8f; p.reverb = 0.5f; p.roomSize = 0.7f; p.gain = 1.2f; });
        add ("FX Mummy Sand Wind", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.cutoff = 0.35f; p.resonance = 0.55f; p.lfoFilter = 0.35f; p.lfoRate = 0.25f; p.keyTrack = 0.6f;
            p.aA = 1.2f; p.aD = 2.0f; p.aS = 0.7f; p.aR = 2.5f; p.reverb = 0.8f; p.roomSize = 1.0f; p.gain = 0.6f; });
        add ("FX Witch Cauldron", [] (SynthParams& p) {
            p.waveA = (int) W::Sine; p.waveB = (int) W::Noise; p.mixB = 0.2f; p.pitchEnv = 14.0f; p.pitchTime = 0.08f;
            p.cutoff = 0.5f; p.resonance = 0.4f; p.lfoPitch = 0.5f; p.lfoRate = 9.0f;
            p.aA = 0.005f; p.aD = 0.25f; p.aS = 0.0f; p.aR = 0.25f; p.delay = 0.3f; p.delayTime = 0.17f; p.delayFeedback = 0.4f;
            p.reverb = 0.55f; p.roomSize = 0.7f; p.gain = 1.3f; });
        add ("FX Galloping Horse", [] (SynthParams& p) {
            p.waveA = (int) W::Noise; p.waveB = (int) W::Sine; p.semiB = -24; p.mixB = 0.5f; p.cutoff = 0.42f;
            p.filterEnv = 0.4f; p.fA = 0.001f; p.fD = 0.06f; p.fS = 0.0f;
            p.aA = 0.001f; p.aD = 0.12f; p.aS = 0.0f; p.aR = 0.1f; p.reverb = 0.35f; p.roomSize = 0.6f; p.gain = 2.0f; });
