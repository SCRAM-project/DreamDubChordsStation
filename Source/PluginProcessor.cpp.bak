#include "PluginProcessor.h"
#include "PluginEditor.h"

DreamDubChordsProcessor::DreamDubChordsProcessor()
    : AudioProcessor(BusesProperties()
          .withOutput("Main Stereo Mix", juce::AudioChannelSet::stereo(), true)
          .withOutput("1 Chords",        juce::AudioChannelSet::stereo(), false)
          .withOutput("2 Sub Bass",      juce::AudioChannelSet::stereo(), false)
          .withOutput("3 Rain / Hiss",   juce::AudioChannelSet::stereo(), false)
          .withOutput("4 Vinyl Crackle", juce::AudioChannelSet::stereo(), false)
          .withOutput("5 Dub Perc",      juce::AudioChannelSet::stereo(), false)
          .withOutput("6 Hi-Hats",       juce::AudioChannelSet::stereo(), false)
          .withOutput("7 Tape Delay",    juce::AudioChannelSet::stereo(), false)
          .withOutput("8 Dub Reverb",    juce::AudioChannelSet::stereo(), false)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout()) {
    loadFactoryPreset(0);
}

juce::AudioProcessorValueTreeState::ParameterLayout DreamDubChordsProcessor::createParameterLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    const char* eqNames[8] = { "60 Hz", "120 Hz", "250 Hz", "500 Hz", "1 kHz", "2.5 kHz", "6 kHz", "12 kHz" };
    const float eqDefs[8]  = { -3.0f, -1.5f, 0.0f, 1.0f, 1.5f, 2.0f, 2.5f, 3.0f };
    for (int b = 0; b < 8; ++b) {
        params.push_back(std::make_unique<juce::AudioParameterFloat>("eqBand" + juce::String(b), "EQ " + juce::String(eqNames[b]), -24.0f, 18.0f, eqDefs[b]));
    }
    params.push_back(std::make_unique<juce::AudioParameterBool>("intPlay", "Internal Play", false));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("syncMode", "Sync Source", juce::StringArray{ "SYNC: DAW", "SYNC: INT" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("bpm", "Internal BPM", 60.0f, 160.0f, 122.0f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("playMode", "Play Mode", juce::StringArray{ "DAW Clock (Auto)", "MIDI Trig / Arp" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("chordRate", "Chord Rate", juce::StringArray{ "1/16 (Normal)", "1/8 (Half)", "1/4 (Slow)", "1/2 (Deep)" }, 1));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("seqLen", "Seq Length", juce::StringArray{ "128 Steps (8 Bars)", "64 Steps (4 Bars)", "32 Steps (2 Bars)", "16 Steps (1 Bar)" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("storyMode", "Bar Mode", juce::StringArray{ "8-Bar Unique Story", "1-Bar Loop Copy" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("autoEvolve", "Auto Evolve", juce::StringArray{ "EVOLVE: OFF", "EVOLVE: BAR", "EVOLVE: LOOP" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("scale", "Scale", juce::StringArray{ "Natural Minor (Aeolian)", "Dorian Minor" }, 1));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("voicing", "Voicing", juce::StringArray{ "Classic Min7", "Deep Min9", "Open Dub", "Melodic Mix" }, 3));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("wtBank", "Synth Wavetable", juce::StringArray{ "WT: Heavenchord Warm", "WT: Giriu Dvasios", "WT: Basicnoise Deep", "WT: Dive Craft Sub", "WT: Splnch Tape", "WT: Juno-106 Pad", "WT: Raw Hybrid", "WT: Random Dub Drift" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("wtLimit", "WT Limiter Mode", juce::StringArray{ "DUB SAFE LIMIT", "UNLIMITED (RAW)" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("percStyle", "Perc Groove", juce::StringArray{ "Minimal Dub", "Melodic Echo Toms", "Hypnotic Pulse", "Sparse Dub Rim" }, 1));

    params.push_back(std::make_unique<juce::AudioParameterFloat>("morph", "WT Morph (A-B)", 0.0f, 1.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>("mpeOut", "MPE MIDI Output", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("velRnd", "Velocity Random", 0.0f, 1.0f, 0.35f));

    params.push_back(std::make_unique<juce::AudioParameterInt>("rootNote", "Root Note", 24, 60, 36));
    params.push_back(std::make_unique<juce::AudioParameterInt>("transpose", "Chord Transpose", -24, 24, 0));
    params.push_back(std::make_unique<juce::AudioParameterInt>("percTrans", "Perc Transpose", -24, 24, 0));
    params.push_back(std::make_unique<juce::AudioParameterInt>("vinylTrans", "Vinyl Pitch", -24, 24, 0));
    params.push_back(std::make_unique<juce::AudioParameterInt>("density", "Chord Density", 1, 10, 3));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("melodic", "Melodic Drift", 0.0f, 1.0f, 0.70f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("variation", "Filter/Vel Var", 0.0f, 1.0f, 0.80f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("swing", "Swing", 0.0f, 0.45f, 0.14f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>("cutoff", "Cutoff", juce::NormalisableRange<float>(60.0f, 14000.0f, 1.0f, 0.35f), 850.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("resonance", "Resonance", 0.0f, 0.92f, 0.45f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("envAmt", "Env Amount", 0.0f, 5000.0f, 2200.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("decay", "Pluck Decay", 0.04f, 1.2f, 0.25f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("detune", "Analog Detune", 0.0f, 1.0f, 0.30f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>("rainStorm", "Rain Sample Tone", 0.0f, 1.0f, 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("chorus", "Juno Chorus", 0.0f, 1.0f, 0.48f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("chordSat", "Chord Saturator (Mod)", 0.0f, 1.0f, 0.25f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("flangerMix", "Chord Flanger Mix (Mod)", 0.0f, 1.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("flangerRate", "Chord Flanger Rate (Mod)", juce::NormalisableRange<float>(0.05f, 4.0f, 0.01f, 0.45f), 0.35f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("delaySync", "Delay Sync", juce::StringArray{ "3/16 (Dub)", "1/8 Dotted", "1/4", "1/8" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("delayFb", "Delay Feedback", 0.0f, 0.92f, 0.70f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("gain", "Master Gain", 0.0f, 1.0f, 0.80f));

    const float defGains[8] = { 0.85f, 0.45f, 0.12f, 0.18f, 0.55f, 0.38f, 0.58f, 0.42f };
    const char* chLabels[8] = { "1 Chords", "2 Sub", "3 Rain", "4 Vinyl", "5 Perc", "6 Hats", "7 Delay", "8 Reverb" };
    for (int i = 0; i < 8; ++i) {
        params.push_back(std::make_unique<juce::AudioParameterFloat>("chGain" + juce::String(i), juce::String(chLabels[i]) + " Level", 0.0f, 1.0f, defGains[i]));
        params.push_back(std::make_unique<juce::AudioParameterBool>("chMute" + juce::String(i), juce::String(chLabels[i]) + " Mute (Mod)", false));
    }
    for (int l = 0; l < 3; ++l) {
        juce::String pfx = "lfo" + juce::String(l + 1);
        params.push_back(std::make_unique<juce::AudioParameterChoice>(pfx + "Shape", "LFO " + juce::String(l + 1) + " Shape",
            juce::StringArray{ "Sine", "Triangle", "Saw Down", "Ramp Up", "Dub S&H", "Pulse" }, l == 0 ? 0 : (l == 1 ? 1 : 2)));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(pfx + "Rate", "LFO " + juce::String(l + 1) + " Rate",
            juce::StringArray{ "1/16", "1/8", "1/4", "1/2", "1 Bar", "2 Bars", "4 Bars" }, l == 0 ? 4 : (l == 1 ? 5 : 2)));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(pfx + "Target", "LFO " + juce::String(l + 1) + " Target",
            juce::StringArray{ "Off", "Cutoff", "Resonance", "Pluck Env", "Decay", "Detune", "Chorus", "Delay FB", "WT Morph", "Rain/Hiss", "Master Gain" }, l == 0 ? 1 : (l == 1 ? 8 : 6)));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(pfx + "Depth", "LFO " + juce::String(l + 1) + " Depth", -1.0f, 1.0f, l == 0 ? 0.35f : (l == 1 ? 0.45f : 0.30f)));
    }
    return { params.begin(), params.end() };
}

const juce::String DreamDubChordsProcessor::getProgramName(int index) {
    static const char* names[20] = {
        "01. Kingston Rain & Roots",
        "02. Basic Channel Berlin Abyss",
        "03. King Tubby Tape Echo",
        "04. DeepChord Sub Fog",
        "05. Midnight Sensi Meditation",
        "06. Acid Dub Stab (DreamACiD)",
        "07. Tropical Storm & Chords",
        "08. Minimal 1-Chord Hypnosis",
        "09. Analog Dubplate 33 RPM",
        "10. Echo Chamber Melodic Toms",
        "11. Rhythm & Sound Slow Dub",
        "12. Maurizio M4.5 Deep Pluck",
        "13. Prince Jammy Digital Roots",
        "14. Scientist Space Invaders",
        "15. Lee Scratch Black Ark Tape",
        "16. Subterranean Drone Chords",
        "17. Heavy Monsoon & Min9",
        "18. Hypnotic Triplet Delay",
        "19. Vintage Acetate 45 RPM",
        "20. Infinite Dub Horizon"
    };
    return names[std::clamp(index, 0, 19)];
}

void DreamDubChordsProcessor::setCurrentProgram(int index) {
    loadFactoryPreset(index);
}

void DreamDubChordsProcessor::loadFactoryPreset(int index) {
    currentPresetIdx = std::clamp(index, 0, 19);
    auto setP = [&](const juce::String& id, float val) {
        if (auto* p = apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(val));
    };

    struct PresetDef {
        int rate, scale, voicing, percStyle, root, density, percTr, vinylTr, delSync;
        float melodic, var, cut, res, env, dec, detune, rain, chorus, fb;
        float gRain, gVinyl, gPerc, gDel, gRev;
    };

    static const PresetDef presets[20] = {
        { 1, 1, 3, 1, 36, 3,  0,  0, 0,  0.70f, 0.80f,  520.0f, 0.45f, 2200.0f, 0.25f, 0.30f, 0.55f, 0.48f, 0.72f,  0.42f, 0.32f, 0.55f, 0.60f, 0.45f },
        { 2, 0, 1, 3, 33, 2, -7, -5, 0,  0.55f, 0.85f,  340.0f, 0.52f, 1800.0f, 0.22f, 0.42f, 0.30f, 0.55f, 0.78f,  0.25f, 0.38f, 0.40f, 0.68f, 0.55f },
        { 1, 1, 0, 0, 38, 4,  5,  3, 1,  0.65f, 0.75f,  680.0f, 0.38f, 2600.0f, 0.19f, 0.25f, 0.20f, 0.35f, 0.75f,  0.18f, 0.45f, 0.62f, 0.65f, 0.48f },
{ 2, 0, 2, 2, 31, 2, -12,-8, 2,  0.80f, 0.70f,  290.0f, 0.48f, 1500.0f, 0.34f, 0.48f, 0.75f, 0.65f, 0.70f,  0.52f, 0.28f, 0.48f, 0.58f, 0.60f },
{ 1, 1, 3, 1, 36, 3,  7, -3, 0,  0.85f, 0.85f,  460.0f, 0.44f, 2100.0f, 0.28f, 0.35f, 0.65f, 0.52f, 0.74f,  0.48f, 0.35f, 0.52f, 0.62f, 0.50f },
{ 0, 1, 0, 1, 36, 5,  0,  6, 0,  0.60f, 0.90f,  740.0f, 0.68f, 3400.0f, 0.16f, 0.22f, 0.15f, 0.40f, 0.66f,  0.15f, 0.25f, 0.65f, 0.55f, 0.35f },
{ 2, 0, 1, 3, 34, 2, -5, -6, 1,  0.75f, 0.80f,  410.0f, 0.40f, 1900.0f, 0.30f, 0.38f, 0.92f, 0.58f, 0.72f,  0.68f, 0.30f, 0.45f, 0.60f, 0.55f },
{ 2, 1, 2, 0, 36, 1,  0, -4, 0,  0.20f, 0.85f,  490.0f, 0.50f, 2500.0f, 0.21f, 0.32f, 0.45f, 0.50f, 0.80f,  0.35f, 0.35f, 0.50f, 0.72f, 0.52f },
{ 1, 0, 1, 0, 35, 3, -3, -12,2,  0.65f, 0.75f,  430.0f, 0.42f, 2000.0f, 0.26f, 0.45f, 0.35f, 0.44f, 0.68f,  0.25f, 0.58f, 0.55f, 0.56f, 0.42f },
{ 1, 1, 3, 1, 38, 4, 12,  2, 0,  0.90f, 0.85f,  580.0f, 0.46f, 2400.0f, 0.23f, 0.28f, 0.50f, 0.48f, 0.73f,  0.38f, 0.30f, 0.68f, 0.64f, 0.48f },
{ 3, 0, 2, 3, 32, 2, -9, -7, 2,  0.60f, 0.75f,  310.0f, 0.44f, 1650.0f, 0.36f, 0.40f, 0.50f, 0.60f, 0.76f,  0.40f, 0.35f, 0.42f, 0.66f, 0.58f },
{ 1, 1, 0, 0, 36, 4,  3,  0, 0,  0.50f, 0.82f,  620.0f, 0.58f, 2900.0f, 0.18f, 0.24f, 0.25f, 0.42f, 0.71f,  0.22f, 0.28f, 0.60f, 0.62f, 0.40f },
{ 1, 1, 3, 2, 39, 5,  7,  5, 3,  0.75f, 0.78f,  710.0f, 0.40f, 2700.0f, 0.20f, 0.26f, 0.30f, 0.38f, 0.69f,  0.24f, 0.32f, 0.66f, 0.58f, 0.44f },
{ 2, 0, 1, 1, 33, 3, 14, -4, 1,  0.88f, 0.90f,  480.0f, 0.62f, 3100.0f, 0.24f, 0.36f, 0.45f, 0.54f, 0.79f,  0.34f, 0.40f, 0.64f, 0.70f, 0.54f },
{ 1, 0, 3, 2, 35, 4, -5, -9, 0,  0.92f, 0.92f,  550.0f, 0.55f, 2800.0f, 0.27f, 0.50f, 0.60f, 0.62f, 0.82f,  0.44f, 0.52f, 0.58f, 0.74f, 0.62f },
{ 3, 0, 1, 3, 28, 1, -14,-10,2,  0.40f, 0.70f,  240.0f, 0.46f, 1300.0f, 0.45f, 0.52f, 0.70f, 0.68f, 0.75f,  0.50f, 0.35f, 0.38f, 0.65f, 0.65f },
{ 2, 1, 1, 3, 36, 2,  0, -2, 1,  0.72f, 0.78f,  390.0f, 0.42f, 1850.0f, 0.32f, 0.35f, 0.98f, 0.56f, 0.73f,  0.72f, 0.25f, 0.44f, 0.61f, 0.56f },
{ 1, 1, 2, 1, 37, 4,  5,  4, 0,  0.80f, 0.84f,  590.0f, 0.49f, 2450.0f, 0.22f, 0.29f, 0.35f, 0.46f, 0.77f,  0.30f, 0.30f, 0.60f, 0.69f, 0.47f },
{ 0, 1, 0, 0, 41, 4,  0, 12, 3,  0.62f, 0.74f,  660.0f, 0.39f, 2550.0f, 0.18f, 0.25f, 0.20f, 0.36f, 0.67f,  0.18f, 0.55f, 0.58f, 0.55f, 0.38f },
{ 3, 1, 3, 1, 36, 2,  7,  0, 1,  0.85f, 0.85f,  450.0f, 0.48f, 2200.0f, 0.35f, 0.42f, 0.65f, 0.60f, 0.84f,  0.48f, 0.36f, 0.54f, 0.76f, 0.64f }
};
const auto& pr = presets[size_t(currentPresetIdx)];
setP("chordRate", float(pr.rate)); setP("scale", float(pr.scale)); setP("voicing", float(pr.voicing));
setP("percStyle", float(pr.percStyle)); setP("rootNote", float(pr.root)); setP("density", float(pr.density));
setP("percTrans", float(pr.percTr)); setP("vinylTrans", float(pr.vinylTr)); setP("delaySync", float(pr.delSync));
setP("melodic", pr.melodic); setP("variation", pr.var); setP("cutoff", pr.cut); setP("resonance", pr.res);
setP("envAmt", pr.env); setP("decay", pr.dec); setP("detune", pr.detune); setP("rainStorm", pr.rain);
setP("chorus", pr.chorus); setP("delayFb", pr.fb);
setP("chGain2", pr.gRain); setP("chGain3", pr.gVinyl); setP("chGain4", pr.gPerc);
setP("chGain6", pr.gDel); setP("chGain7", pr.gRev);
triggerGenerate();
}
void DreamDubChordsProcessor::prepareToPlay(double sampleRate, int) {
currentSampleRate = sampleRate;
synth.prepare(sampleRate);
    engineActive.store(true);
stepPhase = 0.0;
internalStep = 0;
}
bool DreamDubChordsProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
for (int i = 1; i < layouts.outputBuses.size(); ++i) {
const auto& bus = layouts.outputBuses.getReference(i);
if ((not bus.isDisabled()) && bus != juce::AudioChannelSet::stereo()) return false;
}
return true;
}
void DreamDubChordsProcessor::triggerGenerate() {
bool loopOneBar = (int(*apvts.getRawParameterValue("storyMode")) == 1);
generator.generatePattern(int(*apvts.getRawParameterValue("scale")), int(*apvts.getRawParameterValue("voicing")),
int(*apvts.getRawParameterValue("density")), *apvts.getRawParameterValue("melodic"),
*apvts.getRawParameterValue("variation"), int(*apvts.getRawParameterValue("percStyle")), loopOneBar);
}
void DreamDubChordsProcessor::triggerGenerateBar(int barIdx) {
generator.generateSingleBar(barIdx, int(*apvts.getRawParameterValue("scale")), int(*apvts.getRawParameterValue("voicing")),
int(*apvts.getRawParameterValue("density")), *apvts.getRawParameterValue("melodic"),
*apvts.getRawParameterValue("variation"), int(*apvts.getRawParameterValue("percStyle")));
}
void DreamDubChordsProcessor::triggerMutate() {
int scale = int(*apvts.getRawParameterValue("scale"));
float var = *apvts.getRawParameterValue("variation");
for (int i = 0; i < 28; ++i) generator.mutateStep(std::rand() % DubChordGenerator::NUM_STEPS, scale, var);
}
void DreamDubChordsProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
juce::ScopedNoDenormals noDenormals;
    if (!engineActive.load(std::memory_order_acquire)) { buffer.clear(); return; }
buffer.clear();
int playMode = int(*apvts.getRawParameterValue("playMode"));
int rateIdx = int(*apvts.getRawParameterValue("chordRate"));
double rateDiv = (rateIdx == 0) ? 1.0 : (rateIdx == 1 ? 2.0 : (rateIdx == 2 ? 4.0 : 8.0));
int lenIdx = int(*apvts.getRawParameterValue("seqLen"));
int maxSteps = (lenIdx == 0) ? 128 : (lenIdx == 1 ? 64 : (lenIdx == 2 ? 32 : 16));
int evolveMode = int(*apvts.getRawParameterValue("autoEvolve"));
int baseRoot = int(*apvts.getRawParameterValue("rootNote"));
int transpose = int(*apvts.getRawParameterValue("transpose"));
float swing = *apvts.getRawParameterValue("swing");
for (const auto metadata : midiMessages) {
const auto msg = metadata.getMessage();
if (msg.isNoteOn()) {
if (heldMidiNotes == 0 && playMode == 1) { stepPhase = 0.0; internalStep = 0; }
heldMidiNotes++;
activeRootNote = msg.getNoteNumber();
} else if (msg.isNoteOff()) {
heldMidiNotes = std::max(0, heldMidiNotes - 1);
}
}
int effectiveRoot = (playMode == 1 || heldMidiNotes > 0) ? activeRootNote : baseRoot;
int syncSrc = int(*apvts.getRawParameterValue("syncMode"));
    double bpm = double(*apvts.getRawParameterValue("bpm"));
    bool intPlay = (*apvts.getRawParameterValue("intPlay") > 0.5f);
    bool dawPlaying = false;
    bool hasDaw = false;
    if (auto* ph = getPlayHead()) {
        if (auto pos = ph->getPosition()) {
            hasDaw = true;
            if (syncSrc == 0 && pos->getBpm().hasValue()) bpm = *pos->getBpm();
            dawPlaying = pos->getIsPlaying();
        }
    }
    bool transportOn = (syncSrc == 0 && hasDaw) ? (dawPlaying || intPlay) : intPlay;
    bool shouldRun = (playMode == 0 && transportOn) || (playMode == 1 && heldMidiNotes > 0);
int numSamples = buffer.getNumSamples();
midiMessages.clear();
static std::array<int, 4> heldOutNotes { -1, -1, -1, -1 };
static int outNoteTimer = 0;
if (outNoteTimer > 0) {
outNoteTimer -= numSamples;
if (outNoteTimer <= 0) {
auto* pMpe = apvts.getRawParameterValue("mpeOut");
bool mpeOn = (pMpe == nullptr) || (pMpe->load() > 0.5f);
for (int v = 0; v < 4; ++v) {
if (heldOutNotes[size_t(v)] >= 0) {
int ch = mpeOn ? (v + 2) : 1;
midiMessages.addEvent(juce::MidiMessage::noteOff(ch, heldOutNotes[size_t(v)]), 0);
heldOutNotes[size_t(v)] = -1;
}
}
}
}
auto triggerStepEvents = [&](int stIdx, int sampleOffset = 0) {
const auto& st = generator.getStep(stIdx);
auto* pVr = apvts.getRawParameterValue("velRnd");
float velRndAmt = pVr ? pVr->load() : 0.35f;
float jit = ((float(std::rand()) / float(RAND_MAX)) * 2.0f - 1.0f) * velRndAmt * 0.42f;
float fVel = std::clamp(st.velocity + jit, 0.18f, 1.0f);
if (st.active) {
auto* pWt = apvts.getRawParameterValue("wtBank");
int wtMode = pWt ? int(pWt->load()) : 0;
auto outNotes = generator.getTransposedNotes(stIdx, effectiveRoot, transpose);
synth.triggerChord(outNotes, fVel, st.filterMod, wtMode, stIdx);
auto* pMpe = apvts.getRawParameterValue("mpeOut");
bool mpeOn = (pMpe == nullptr) || (pMpe->load() > 0.5f);
int safeOff = std::clamp(sampleOffset, 0, std::max(0, numSamples - 1));
for (int v = 0; v < 4; ++v) {
int ch = mpeOn ? (v + 2) : 1;
if (heldOutNotes[size_t(v)] >= 0)
midiMessages.addEvent(juce::MidiMessage::noteOff(ch, heldOutNotes[size_t(v)]), safeOff);
if (mpeOn) {
int slide = std::clamp(int(64.0f + st.filterMod * 45.0f), 0, 127);
midiMessages.addEvent(juce::MidiMessage::controllerEvent(ch, 74, slide), safeOff);
midiMessages.addEvent(juce::MidiMessage::channelPressureChange(ch, int(fVel * 115.0f)), safeOff);
}
float vJit = ((float(std::rand()) / float(RAND_MAX)) * 2.0f - 1.0f) * velRndAmt * 0.35f;
float voiceVel = std::clamp(fVel + vJit, 0.16f, 1.0f);
midiMessages.addEvent(juce::MidiMessage::noteOn(ch, outNotes[size_t(v)], uint8_t(voiceVel * 127.0f)), safeOff);
heldOutNotes[size_t(v)] = outNotes[size_t(v)];
}
outNoteTimer = int(currentSampleRate * 0.22);
}
if (st.percType > 0 || st.hatType > 0)
synth.triggerPerc(st.percType, st.hatType, effectiveRoot + 12, st.percSemitone, fVel);
};
if (shouldRun) {
double inc = 1.0 / ((60.0 / bpm / 4.0) * currentSampleRate * rateDiv);
for (int s = 0; s < numSamples; ++s) {
double threshold = ((internalStep % 2) == 1) ? (1.0 + swing) : (1.0 - swing);
if (stepPhase == 0.0) { currentStep.store(internalStep); triggerStepEvents(internalStep, s); }
stepPhase += inc;
if (stepPhase >= threshold) {
stepPhase -= threshold;
if (stepPhase < 0.0) stepPhase = 0.00001;
internalStep = (internalStep + 1) % maxSteps;
if (evolveMode == 1 && (internalStep % 16) == 0) {
generator.evolveBar(internalStep / 16,
int(*apvts.getRawParameterValue("scale")),
*apvts.getRawParameterValue("melodic"),
*apvts.getRawParameterValue("variation"));
} else if (evolveMode == 2 && internalStep == 0) {
generator.evolveLoop(maxSteps,
int(*apvts.getRawParameterValue("scale")),
*apvts.getRawParameterValue("melodic"),
*apvts.getRawParameterValue("variation"));
}
currentStep.store(internalStep);
triggerStepEvents(internalStep, s);
}
}
} else {
currentStep.store(-1); stepPhase = 0.0; internalStep = 0;
}
int syncIdx = int(*apvts.getRawParameterValue("delaySync"));
double beatMs = 60000.0 / bpm;
float delayMs = float(beatMs * (syncIdx == 2 ? 1.0 : (syncIdx == 3 ? 0.5 : 0.75)));
DubSynthEngine::Params sp;
sp.cutoff = *apvts.getRawParameterValue("cutoff");
sp.resonance = *apvts.getRawParameterValue("resonance");
sp.envAmount = *apvts.getRawParameterValue("envAmt");
sp.decay = *apvts.getRawParameterValue("decay");
sp.detune = *apvts.getRawParameterValue("detune");
sp.chorusMix = *apvts.getRawParameterValue("chorus");
sp.chordSat = *apvts.getRawParameterValue("chordSat");
sp.flangerMix = *apvts.getRawParameterValue("flangerMix");
sp.flangerRate = *apvts.getRawParameterValue("flangerRate");
sp.morphAmount = *apvts.getRawParameterValue("morph");
sp.wtBank = int(*apvts.getRawParameterValue("wtBank"));
sp.wtUnlimited = (int(*apvts.getRawParameterValue("wtLimit")) == 1);
sp.delayTimeMs = delayMs;
sp.delayFeedback = *apvts.getRawParameterValue("delayFb");
sp.masterGain = *apvts.getRawParameterValue("gain");
sp.percTranspose = int(*apvts.getRawParameterValue("percTrans"));
sp.vinylTranspose = int(*apvts.getRawParameterValue("vinylTrans"));
sp.rainStorm = *apvts.getRawParameterValue("rainStorm");
for (int i = 0; i < 8; ++i) {
sp.chGain[size_t(i)] = *apvts.getRawParameterValue("chGain" + juce::String(i));
sp.chMute[size_t(i)] = (*apvts.getRawParameterValue("chMute" + juce::String(i)) > 0.5f);
}
std::array<std::pair<float*, float*>, 8> stemOuts;
for (int b = 0; b < 8; ++b) {
stemOuts[size_t(b)] = { nullptr, nullptr };
int busIdx = b + 1;
if (busIdx < getBusCount(false) && getBus(false, busIdx)->isEnabled()) {
auto busBuf = getBusBuffer(buffer, false, busIdx);
if (busBuf.getNumChannels() >= 2)
stemOuts[size_t(b)] = { busBuf.getWritePointer(0), busBuf.getWritePointer(1) };
}
}
for (int l = 0; l < 3; ++l) {
juce::String pfx = "lfo" + juce::String(l + 1);
synth.lfos[size_t(l)].shape   = int(*apvts.getRawParameterValue(pfx + "Shape"));
synth.lfos[size_t(l)].rateIdx = int(*apvts.getRawParameterValue(pfx + "Rate"));
synth.lfos[size_t(l)].target  = int(*apvts.getRawParameterValue(pfx + "Target"));
synth.lfos[size_t(l)].depth   = *apvts.getRawParameterValue(pfx + "Depth");
}
auto mainBuf = getBusBuffer(buffer, false, 0);
synth.processBlockMulti(mainBuf.getWritePointer(0), mainBuf.getWritePointer(1), stemOuts, numSamples, sp);
}
void DreamDubChordsProcessor::getStateInformation(juce::MemoryBlock& destData) {
auto state = apvts.copyState();
auto xml = state.createXml();
copyXmlToBinary(*xml, destData);
}
void DreamDubChordsProcessor::setStateInformation(const void* data, int sizeInBytes) {
auto xmlState = getXmlFromBinary(data, sizeInBytes);
if (xmlState && xmlState->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}
juce::AudioProcessorEditor* DreamDubChordsProcessor::createEditor() { return new DreamDubChordsEditor(*this); }
juce::File DreamDubChordsProcessor::exportMidiClipToFile() {
auto exportDir = juce::File::getSpecialLocation(juce::File::userMusicDirectory)
.getChildFile("DreamDubChords_Exports");
exportDir.createDirectory();
auto outFile = exportDir.getNonexistentChildFile("DreamDub_Chords_MPE", ".mid");
juce::MidiFile mf;
mf.setTicksPerQuarterNote(480);
juce::MidiMessageSequence seq;
auto* pLen  = apvts.getRawParameterValue("seqLen");
auto* pRate = apvts.getRawParameterValue("chordRate");
auto* pRoot = apvts.getRawParameterValue("rootNote");
auto* pTr   = apvts.getRawParameterValue("transpose");
auto* pVr   = apvts.getRawParameterValue("velRnd");
auto* pMpe  = apvts.getRawParameterValue("mpeOut");
int lenIdx   = pLen ? int(pLen->load()) : 0;
int maxSteps = (lenIdx == 1) ? 64 : (lenIdx == 2 ? 32 : (lenIdx == 3 ? 16 : 128));
int rateIdx  = pRate ? int(pRate->load()) : 1;
double stepTicks = (rateIdx == 0) ? 120.0 : (rateIdx == 1 ? 240.0 : 480.0);
int rootNote    = pRoot ? int(pRoot->load()) : 36;
int transpose   = pTr ? int(pTr->load()) : 0;
float velRndAmt = pVr ? pVr->load() : 0.35f;
bool mpeEnabled = (pMpe == nullptr) || (pMpe->load() > 0.5f);
if (mpeEnabled) {
seq.addEvent(juce::MidiMessage::controllerEvent(1, 101, 0), 0.0);
seq.addEvent(juce::MidiMessage::controllerEvent(1, 100, 6), 0.0);
seq.addEvent(juce::MidiMessage::controllerEvent(1, 6, 15), 0.0);
}
for (int s = 0; s < maxSteps; ++s) {
const auto& st = generator.getStep(s);
if (not st.active) continue;
double tOn  = double(s) * stepTicks;
double tOff = tOn + stepTicks * 0.85;
float rndJit = ((float(std::rand()) / float(RAND_MAX)) * 2.0f - 1.0f) * velRndAmt * 0.42f;
uint8_t vel = uint8_t(std::clamp(st.velocity + rndJit, 0.18f, 1.0f) * 127.0f);
auto notes = generator.getTransposedNotes(s, rootNote, transpose);
for (int v = 0; v < 4; ++v) {
int ch = mpeEnabled ? (v + 2) : 1;
if (mpeEnabled) {
int slideVal = std::clamp(int(64.0f + st.filterMod * 45.0f), 0, 127);
seq.addEvent(juce::MidiMessage::controllerEvent(ch, 74, slideVal), tOn);
}
seq.addEvent(juce::MidiMessage::noteOn(ch, notes[size_t(v)], vel), tOn);
seq.addEvent(juce::MidiMessage::noteOff(ch, notes[size_t(v)]), tOff);
}
}
seq.sort();
mf.addTrack(seq);
juce::MemoryOutputStream mos;
if (mf.writeTo(mos, 0)) {
outFile.replaceWithData(mos.getData(), mos.getDataSize());
}
return outFile;
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DreamDubChordsProcessor(); }
