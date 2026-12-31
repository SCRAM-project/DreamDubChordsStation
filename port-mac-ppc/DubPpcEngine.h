#ifndef DUB_PPC_ENGINE_H
#define DUB_PPC_ENGINE_H

#include <cmath>
#include <cstring>
#include <cstdlib>
#include <vector>
#include <algorithm>

struct PpcDubStep {
    bool active, locked;
    int degree, chordType, percType, hatType, percSemitone;
    float velocity, filterMod;
    int notes[4];
    PpcDubStep() : active(false), locked(false), degree(0), chordType(0),
                   percType(0), hatType(0), percSemitone(0), velocity(0.8f), filterMod(0.0f) {
        notes[0] = 36; notes[1] = 43; notes[2] = 46; notes[3] = 52;
    }
};

enum PpcParamId {
    kParamIntPlay = 0, kParamSyncMode, kParamBpm, kParamChordRate, kParamSeqLen, kParamAutoEvolve,
    kParamScale, kParamVoicing, kParamWtBank, kParamWtLimit, kParamMorph, kParamRootNote,
    kParamTranspose, kParamDensity, kParamMelodic, kParamVariation, kParamSwing, kParamCutoff,
    kParamResonance, kParamEnvAmt, kParamDecay, kParamDetune, kParamChorus, kParamDelaySync,
    kParamDelayFb, kParamRainStorm, kParamChChords, kParamChSub, kParamChRain, kParamChVinyl,
    kParamChPerc, kParamChHats, kParamChDelay, kParamChReverb, kParamMasterGain, kNumParams
};

class DubPpcEngine {
public:
    static const int NUM_STEPS = 128;
    static const int WT_SIZE = 1024;
    PpcDubStep steps[NUM_STEPS];
    bool barLocked[8];
    float params[kNumParams];
    float chPeaks[8];
    bool chMute[8];
    float eqDb[8];
    float eqB0[8], eqB1[8], eqB2[8], eqA1[8], eqA2[8];
    float eqZ1L[8], eqZ2L[8], eqZ1R[8], eqZ2R[8];
    int currentStep, currentPreset;

    DubPpcEngine() : sampleRate(44100.0), stepPhase(0.0), internalStep(0), currentStep(-1), currentPreset(0), rngState(20261231u) {
        for (int i = 0; i < 8; ++i) {
            barLocked[i] = false; chPeaks[i] = 0.0f; chMute[i] = false; eqDb[i] = 0.0f;
            eqZ1L[i] = eqZ2L[i] = eqZ1R[i] = eqZ2R[i] = 0.0f;
        }
        updateAllEq();
        initDefaults();
        buildTanhLut();
        buildWavetables();
        loadPreset(0);
    }

    unsigned int nextRand() { rngState = rngState * 1664525u + 1013904223u; return rngState; }
    float rand01() { return float(nextRand() & 0x00FFFFFFu) / float(0x01000000u); }
    int randRange(int lo, int hi) { return (hi <= lo) ? lo : (lo + int(nextRand() % unsigned(hi - lo + 1))); }

    void initDefaults() {
        float d[kNumParams] = {
            0.0f, 0.0f, 0.60f, 0.35f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.25f, 0.33f,
            0.50f, 0.30f, 0.65f, 0.75f, 0.28f, 0.28f, 0.62f, 0.52f, 0.30f, 0.18f, 0.42f, 0.0f,
            0.68f, 0.45f, 0.88f, 0.42f, 0.22f, 0.20f, 0.52f, 0.35f, 0.62f, 0.56f, 0.82f
        };
        for (int i = 0; i < kNumParams; ++i) params[i] = d[i];
    }


    void setEqBand(int band, float db) {
        if (band < 0 || band >= 8) return;
        eqDb[band] = clampf(db, -24.0f, 18.0f);
        updateEqBand(band);
    }

    void updateAllEq() {
        for (int b = 0; b < 8; ++b) updateEqBand(b);
    }

    void updateEqBand(int b) {
        static const float freqs[8] = { 60.0f, 120.0f, 250.0f, 500.0f, 1000.0f, 2500.0f, 6000.0f, 12000.0f };
        float sr = float(sampleRate > 8000.0 ? sampleRate : 44100.0);
        float f0 = std::min(freqs[b], sr * 0.45f);
        float A = std::pow(10.0f, eqDb[b] / 40.0f);
        float w0 = 6.2831853f * f0 / sr;
        float cosW = std::cos(w0);
        float alpha = std::sin(w0) / (2.0f * 1.15f);
        float a0 = 1.0f + alpha / A;
        eqB0[b] = (1.0f + alpha * A) / a0;
        eqB1[b] = (-2.0f * cosW) / a0;
        eqB2[b] = (1.0f - alpha * A) / a0;
        eqA1[b] = (-2.0f * cosW) / a0;
        eqA2[b] = (1.0f - alpha / A) / a0;
    }

    void prepare(double sr) {
        sampleRate = (sr > 8000.0) ? sr : 44100.0;
        int maxDel = int(sampleRate * 2.2);
        cDelayL.assign(size_t(maxDel), 0.0f); cDelayR.assign(size_t(maxDel), 0.0f);
        pDelayL.assign(size_t(maxDel), 0.0f); pDelayR.assign(size_t(maxDel), 0.0f);
        chorusL.assign(size_t(sampleRate * 0.05), 0.0f); chorusR.assign(size_t(sampleRate * 0.05), 0.0f);
        const int rLens[4] = { 1687, 2053, 2411, 2803 };
        for (int i = 0; i < 4; ++i) {
            revBuf[i].assign(size_t(rLens[i] * (sampleRate / 44100.0)), 0.0f);
            revPos[i] = 0; revLp[i] = 0.0f;
        }
        updateAllEq();
        delWrite = 0; chWrite = 0; chordSlot = 0; percEnv = 0.0f; hatEnv = 0.0f;
        for (int v = 0; v < 8; ++v) voices[v] = Voice();
    }

    void toggleBarLock(int bar) {
        if (bar < 0 || bar >= 8) return;
        barLocked[bar] = !barLocked[bar];
        for (int s = 0; s < 16; ++s) steps[bar * 16 + s].locked = barLocked[bar];
    }
    void toggleStepActive(int idx) { if (idx >= 0 && idx < NUM_STEPS) steps[idx].active = !steps[idx].active; }
    void toggleStepLock(int idx)   { if (idx >= 0 && idx < NUM_STEPS) steps[idx].locked = !steps[idx].locked; }

    void generateSingleBar(int bar) {
        if (bar < 0 || bar >= 8) return;
        bool was = barLocked[bar];
        barLocked[bar] = false;
        for (int s = 0; s < 16; ++s) steps[bar * 16 + s].locked = false;
        generateBarAlgo(bar, curProg[bar], getLastActiveTopNote((bar + 7) % 8, 53));
        if (was) toggleBarLock(bar);
    }

    void generatePattern() {
        static const int progs[12][8] = {
            { 0, 5, 3, 4, 0, 2, 6, 4 }, { 0, 3, 5, 4, 0, 6, 3, 4 }, { 0, 0, 5, 3, 0, 4, 6, 0 },
            { 0, 6, 5, 3, 2, 3, 6, 4 }, { 0, 1, 0, 6, 0, 3, 1, 0 }, { 5, 6, 0, 2, 5, 3, 4, 0 },
            { 0, 2, 3, 5, 0, 4, 6, 0 }, { 3, 4, 0, 5, 2, 6, 4, 0 }, { 0, 4, 3, 5, 0, 6, 3, 4 },
            { 0, 5, 6, 4, 0, 3, 5, 4 }, { 0, 6, 2, 5, 3, 0, 6, 4 }, { 0, 3, 5, 6, 4, 2, 6, 0 }
        };
        int pIdx = randRange(0, 11);
        for (int b = 0; b < 8; ++b) curProg[b] = progs[pIdx][b];
        int prevTop = 53;
        for (int b = 0; b < 8; ++b) {
            if (barLocked[b]) { prevTop = getLastActiveTopNote(b, prevTop); continue; }
            prevTop = generateBarAlgo(b, curProg[b], prevTop);
        }
    }

    void mutatePattern() {
        float var = params[kParamVariation];
        for (int i = 0; i < 24; ++i) {
            int idx = randRange(0, NUM_STEPS - 1);
            if (steps[idx].locked) continue;
            static const int dubInt[7] = { 0, 2, 3, 4, 6, 7, 9 };
            steps[idx].filterMod = clampf((rand01() * 1.4f - 0.5f) * var, -0.85f, 1.05f);
            steps[idx].velocity = clampf(0.68f + rand01() * 0.32f, 0.48f, 1.0f);
            buildVoiceLedChord(steps[idx], steps[idx].degree + dubInt[randRange(0, 6)], 53);
        }
    }

    void evolveBar(int bar) {
        if (bar < 0 || bar >= 8 || barLocked[bar]) return;
        float mel = params[kParamMelodic], var = params[kParamVariation];
        int prevTop = getLastActiveTopNote((bar + 7) % 8, 53), activeCount = 0;
        for (int s = 0; s < 16; ++s) {
            int idx = bar * 16 + s;
            PpcDubStep& st = steps[idx];
            if (st.locked) { if (st.active) activeCount++; continue; }
            if (rand01() < (0.32f + 0.35f * var)) {
                bool syncSlot = (s == 2 || s == 5 || s == 6 || s == 7 || s == 10 || s == 11 || s == 13 || s == 14);
                st.active = syncSlot ? (rand01() < 0.55f) : (rand01() < 0.16f);
            }
            if (st.active) {
                activeCount++;
                prevTop = buildVoiceLedChord(st, st.degree + 3 + randRange(-2, 3) + int(mel * 2.0f), prevTop);
                st.filterMod = clampf((rand01() - 0.35f) * 1.3f * std::max(0.3f, var), -0.85f, 1.05f);
                st.velocity = clampf(0.58f + rand01() * 0.42f, 0.45f, 1.0f);
            }
        }
        if (activeCount == 0) {
            int fb = bar * 16 + ((bar % 2 == 0) ? 2 : 10);
            if (!steps[fb].locked) { steps[fb].active = true; steps[fb].velocity = 0.85f; buildVoiceLedChord(steps[fb], curProg[bar] + 4, prevTop); }
        }
    }

    void loadPreset(int idx) {
        currentPreset = std::max(0, std::min(19, idx));
        struct PDef { float cut, res, env, dec, det, chor, fb, rain, gRain, gVinyl, gPerc, gDel, gRev; int root, dens; };
        static const PDef pr[20] = {
            { 0.32f, 0.45f, 0.44f, 0.22f, 0.30f, 0.48f, 0.72f, 0.55f, 0.38f, 0.28f, 0.55f, 0.60f, 0.45f, 36, 3 },
            { 0.22f, 0.52f, 0.36f, 0.20f, 0.42f, 0.55f, 0.78f, 0.30f, 0.22f, 0.34f, 0.40f, 0.68f, 0.55f, 33, 2 },
            { 0.42f, 0.38f, 0.52f, 0.17f, 0.25f, 0.35f, 0.75f, 0.20f, 0.16f, 0.40f, 0.62f, 0.65f, 0.48f, 38, 4 },
            { 0.19f, 0.48f, 0.30f, 0.30f, 0.48f, 0.65f, 0.70f, 0.75f, 0.48f, 0.24f, 0.48f, 0.58f, 0.60f, 31, 2 },
            { 0.29f, 0.44f, 0.42f, 0.25f, 0.35f, 0.52f, 0.74f, 0.65f, 0.44f, 0.30f, 0.52f, 0.62f, 0.50f, 36, 3 },
            { 0.46f, 0.68f, 0.68f, 0.14f, 0.22f, 0.40f, 0.66f, 0.15f, 0.14f, 0.22f, 0.65f, 0.55f, 0.35f, 36, 5 },
            { 0.26f, 0.40f, 0.38f, 0.27f, 0.38f, 0.58f, 0.72f, 0.92f, 0.62f, 0.26f, 0.45f, 0.60f, 0.55f, 34, 2 },
            { 0.31f, 0.50f, 0.50f, 0.19f, 0.32f, 0.50f, 0.80f, 0.45f, 0.32f, 0.30f, 0.50f, 0.72f, 0.52f, 36, 1 },
            { 0.27f, 0.42f, 0.40f, 0.23f, 0.45f, 0.44f, 0.68f, 0.35f, 0.22f, 0.52f, 0.55f, 0.56f, 0.42f, 35, 3 },
            { 0.36f, 0.46f, 0.48f, 0.21f, 0.28f, 0.48f, 0.73f, 0.50f, 0.35f, 0.26f, 0.68f, 0.64f, 0.48f, 38, 4 },
            { 0.20f, 0.44f, 0.33f, 0.32f, 0.40f, 0.60f, 0.76f, 0.50f, 0.36f, 0.30f, 0.42f, 0.66f, 0.58f, 32, 2 },
            { 0.39f, 0.58f, 0.58f, 0.16f, 0.24f, 0.42f, 0.71f, 0.25f, 0.20f, 0.25f, 0.60f, 0.62f, 0.40f, 36, 4 },
            { 0.44f, 0.40f, 0.54f, 0.18f, 0.26f, 0.38f, 0.69f, 0.30f, 0.22f, 0.28f, 0.66f, 0.58f, 0.44f, 39, 5 },
            { 0.30f, 0.62f, 0.62f, 0.22f, 0.36f, 0.54f, 0.79f, 0.45f, 0.30f, 0.35f, 0.64f, 0.70f, 0.54f, 33, 3 },
            { 0.34f, 0.55f, 0.56f, 0.24f, 0.50f, 0.62f, 0.82f, 0.60f, 0.40f, 0.46f, 0.58f, 0.74f, 0.62f, 35, 4 },
            { 0.16f, 0.46f, 0.26f, 0.40f, 0.52f, 0.68f, 0.75f, 0.70f, 0.45f, 0.30f, 0.38f, 0.65f, 0.65f, 28, 1 },
            { 0.25f, 0.42f, 0.37f, 0.28f, 0.35f, 0.56f, 0.73f, 0.98f, 0.65f, 0.22f, 0.44f, 0.61f, 0.56f, 36, 2 },
            { 0.37f, 0.49f, 0.49f, 0.20f, 0.29f, 0.46f, 0.77f, 0.35f, 0.27f, 0.27f, 0.60f, 0.69f, 0.47f, 37, 4 },
            { 0.41f, 0.39f, 0.51f, 0.16f, 0.25f, 0.36f, 0.67f, 0.20f, 0.16f, 0.48f, 0.58f, 0.55f, 0.38f, 41, 4 },
            { 0.28f, 0.48f, 0.44f, 0.31f, 0.42f, 0.60f, 0.84f, 0.65f, 0.44f, 0.32f, 0.54f, 0.76f, 0.64f, 36, 2 }
        };
        const PDef& d = pr[currentPreset];
        params[kParamCutoff] = d.cut; params[kParamResonance] = d.res; params[kParamEnvAmt] = d.env;
        params[kParamDecay] = d.dec; params[kParamDetune] = d.det; params[kParamChorus] = d.chor;
        params[kParamDelayFb] = d.fb; params[kParamRainStorm] = d.rain;
        params[kParamChRain] = d.gRain; params[kParamChVinyl] = d.gVinyl; params[kParamChPerc] = d.gPerc;
        params[kParamChDelay] = d.gDel; params[kParamChReverb] = d.gRev;
        params[kParamRootNote] = float(d.root - 24) / 36.0f;
        params[kParamDensity] = float(d.dens - 1) / 9.0f;
        generatePattern();
    }

    void noteOn(int midiNote, float vel) {
        int notes[4] = { midiNote, midiNote + 3, midiNote + 7, midiNote + 12 };
        triggerChord(notes, vel, 0.2f, 0);
    }

    void processMulti(float** outputs, int numOutputs, int numSamples, double hostBpm, bool hostPlaying, bool hasHost) {
        float* outL = outputs[0]; float* outR = outputs[1];
        const float invSr = 1.0f / float(sampleRate);
        int syncSrc = int(params[kParamSyncMode] * 1.99f);
        bool intPlay = (params[kParamIntPlay] > 0.5f);
        double bpm = 60.0 + double(params[kParamBpm]) * 100.0;
        if (syncSrc == 0 && hasHost && hostBpm > 20.0) bpm = hostBpm;
        bool shouldRun = (syncSrc == 0 && hasHost) ? (hostPlaying || intPlay) : intPlay;

        int rateIdx = int(params[kParamChordRate] * 3.99f);
        double rateDiv = (rateIdx == 0) ? 1.0 : (rateIdx == 1 ? 2.0 : (rateIdx == 2 ? 4.0 : 8.0));
        int lenIdx = int(params[kParamSeqLen] * 3.99f);
        int maxSteps = (lenIdx == 0) ? 128 : (lenIdx == 1 ? 64 : (lenIdx == 2 ? 32 : 16));
        int evolveMode = int(params[kParamAutoEvolve] * 2.99f);
        float swing = params[kParamSwing] * 0.42f;
        int rootMidi = 24 + int(params[kParamRootNote] * 36.0f + 0.5f);
        int transpose = int(params[kParamTranspose] * 48.0f + 0.5f) - 24;

        float baseCut = 60.0f * std::pow(220.0f, params[kParamCutoff]);
        float res = params[kParamResonance] * 0.88f;
        float envAmt = params[kParamEnvAmt] * 4800.0f;
        float decaySec = 0.04f + params[kParamDecay] * 1.15f;
        float detune = params[kParamDetune];
        float chorusMix = params[kParamChorus];
        float morph = params[kParamMorph];
        int wtBank = int(params[kParamWtBank] * 7.99f);
        bool wtUnlim = (params[kParamWtLimit] > 0.5f);

        const float ampDec = std::exp(-invSr / std::max(0.04f, decaySec * 1.35f));
        const float fltDec = std::exp(-invSr / std::max(0.025f, decaySec));
        int dSync = int(params[kParamDelaySync] * 3.99f);
        float delMs = float((60000.0 / bpm) * (dSync == 2 ? 1.0 : (dSync == 3 ? 0.5 : 0.75)));
        float delFb = std::min(0.85f, params[kParamDelayFb] * 0.92f);

        float gCh = chMute[0] ? 0.0f : params[kParamChChords];
        float gSub = chMute[1] ? 0.0f : params[kParamChSub];
        float gRain = chMute[2] ? 0.0f : params[kParamChRain];
        float gVin = chMute[3] ? 0.0f : params[kParamChVinyl];
        float gPerc = chMute[4] ? 0.0f : params[kParamChPerc];
        float gHat = chMute[5] ? 0.0f : params[kParamChHats];
        float gDel = chMute[6] ? 0.0f : params[kParamChDelay];
        float gRev = chMute[7] ? 0.0f : params[kParamChReverb];
        float gMaster = params[kParamMasterGain];
        double stepInc = 1.0 / ((60.0 / bpm / 4.0) * sampleRate * rateDiv);

        for (int n = 0; n < numSamples; ++n) {
            if (shouldRun) {
                double thresh = ((internalStep % 2) == 1) ? (1.0 + swing) : (1.0 - swing);
                if (stepPhase == 0.0) { currentStep = internalStep; fireStep(internalStep, rootMidi, transpose, wtBank); }
                stepPhase += stepInc;
                if (stepPhase >= thresh) {
                    stepPhase -= thresh;
                    if (stepPhase < 0.0) stepPhase = 0.00001;
                    internalStep = (internalStep + 1) % maxSteps;
                    if (evolveMode == 1 && (internalStep % 16) == 0) evolveBar(internalStep / 16);
                    else if (evolveMode == 2 && internalStep == 0) {
                        for (int b = 0; b < std::max(1, maxSteps / 16); ++b) evolveBar(b);
                    }
                    currentStep = internalStep;
                    fireStep(internalStep, rootMidi, transpose, wtBank);
                }
            } else { currentStep = -1; stepPhase = 0.0; internalStep = 0; }

            nordLfoPh += 0.64f * invSr;
            if (nordLfoPh >= 1.0f) nordLfoPh -= 1.0f;
            float lfoTri = 1.0f - 4.0f * std::abs(nordLfoPh - 0.5f);

            float chordBus = 0.0f, subBus = 0.0f;
            for (int vIdx = 0; vIdx < 8; ++vIdx) {
                Voice& v = voices[vIdx];
                if (!v.active) continue;
                int chVoice = vIdx & 3;
                float dRatio = 1.0f + (detune * 0.0042f) * ((chVoice % 2 == 0) ? 1.0f : -1.0f);
                v.ph1 += v.freq * invSr; if (v.ph1 >= 1.0f) v.ph1 -= 1.0f;
                v.ph2 += (v.freq * dRatio) * invSr; if (v.ph2 >= 1.0f) v.ph2 -= 1.0f;
                v.phSub += (v.freq * 0.5f) * invSr; if (v.phSub >= 1.0f) v.phSub -= 1.0f;

                float mPos = clampf(v.morphStart + morph * 0.75f + (1.0f - v.fltEnv) * 0.45f, 0.0f, 1.0f);
                float rawMix = (readWt(v.wt1, v.ph1) * (1.0f - mPos * 0.35f) + readWt(v.wt2, v.ph2) * (0.35f + mPos * 0.35f)) * 0.82f;
                float osc = 0.0f;
                if (wtBank == 0) {
                    // 0: HEAVENCHORD - 4x Analog Saws + 0.64Hz LFO phase sweep
                    float sawA = 2.0f * v.ph1 - 1.0f;
                    float pwmShift = v.ph2 + 0.22f * lfoTri * (0.4f + morph);
                    if (pwmShift >= 1.0f) pwmShift -= 1.0f; else if (pwmShift < 0.0f) pwmShift += 1.0f;
                    float sawB = 2.0f * pwmShift - 1.0f;
                    float nordSaw = (sawA * 0.62f + sawB * 0.38f) * 0.72f;
                    osc = wtUnlim ? fastTanh(nordSaw * 1.35f) : fastTanh(nordSaw * 1.15f);
                } else if (wtBank == 1) {
                    // 1: GIRIU DVASIOS - Deep Ship Horn (-6st, 1st+2nd+3rd harmonics + warm brass)
                    static const float kShipGain[4] = { 1.35f, 1.15f, 0.62f, 0.70f };
                    float idxPos = clampf(0.35f + morph * 0.45f + v.fltEnv * 0.35f, 0.0f, 1.0f);
                    float s1 = readWt(2, v.ph1);
                    float s2 = readWt(1, v.ph2);
                    float brass = fastTanh((2.0f * v.ph2 - 1.0f) * 1.35f);
                    osc = fastTanh(((s1 * 0.65f + s2 * 0.45f) * (1.0f - idxPos * 0.45f) + brass * (0.20f + idxPos * 0.55f)) * kShipGain[chVoice] * 1.45f);
                } else if (wtBank == 2) {
                    // 2: BASICNOISE - Berlin Deep Dub Chord (Sub-sine + hollow 3rd harmonic pulse)
                    float deepW = readWt(2, v.ph1) * 0.75f + readWt(0, v.ph2) * 0.40f;
                    osc = fastTanh(deepW * (1.25f + morph * 0.45f));
                } else if (wtBank == 3) {
                    // 3: DIVE CRAFT - Atmospheric LFO PWM + Warm Overtone
                    float pw = clampf(0.22f + 0.25f * morph + 0.16f * lfoTri, 0.08f, 0.48f);
                    float pulse = (v.ph1 < pw ? 0.85f : -0.85f) * 0.55f + readWt(3, v.ph2) * 0.65f;
                    osc = fastTanh(pulse * 1.35f);
                } else if (wtBank == 4) {
                    // 4: SPLNCH TAPE - Phase Modulation 2:1 + Vinyl Tape Saturation
                    static const float kP4PhaseOff[4] = { 0.0f, 0.0f, -0.1416f, 0.05f };
                    float pmDepth = (0.14f + morph * 0.28f) * (0.25f + 0.75f * v.fltEnv);
                    float modOsc = readWt(2, v.ph2 * 2.0f + kP4PhaseOff[chVoice] - std::floor(v.ph2 * 2.0f + kP4PhaseOff[chVoice]));
                    float pmPhase = v.ph1 + pmDepth * modOsc;
                    if (pmPhase >= 1.0f) pmPhase -= float(int(pmPhase)); else if (pmPhase < 0.0f) pmPhase += float(int(-pmPhase) + 1);
                    float p4Saw = (2.0f * pmPhase - 1.0f) * (chVoice == 0 ? 1.15f : 0.88f);
                    osc = fastTanh(p4Saw * 1.45f);
                } else if (wtBank == 5) {
                    // 5: JUNO-106 - Classic Chorus Saw + Warm 2nd Harmonic
                    float juno = readWt(5, v.ph1) * 0.65f + readWt(5, v.ph2) * 0.50f;
                    osc = fastTanh(juno * (1.18f + morph * 0.35f));
                } else if (wtBank == 6) {
                    // 6: RAW HYBRID - Rich Upper Harmonics (5th & 7th overtones)
                    float hyb = readWt(6, v.ph1) * 0.60f + (2.0f * v.ph2 - 1.0f) * 0.55f;
                    osc = fastTanh(hyb * (1.35f + morph * 0.45f));
                } else {
                    // 7: RANDOM DRIFT - Dual Wavetable Morph per hit
                    osc = fastTanh(rawMix * (1.28f + morph * 0.40f));
                }

                if ((n & 15) == 0) {
                    float melBoost = (chVoice == 3) ? 1.10f : 0.96f;
                    float punch = v.fltEnv * v.fltEnv * v.fltEnv;
                    float envCurve = (v.fltEnv * 0.65f + punch * 0.65f) * v.ampEnv;
                    float stepMul = 1.0f + v.stepFilt * 0.65f + 0.22f * v.stepFilt * v.stepFilt;
                    if (stepMul < 0.35f) stepMul = 0.35f;
                    float modCut = clampf(baseCut * melBoost * stepMul + envAmt * melBoost * envCurve, 45.0f, float(sampleRate) * 0.42f);
                    float w = 3.14159265f * modCut * invSr;
                    v.cachedF = clampf(2.0f * (w - 0.1666667f * w * w * w), 0.001f, 0.85f);
                }
                float f = v.cachedF;
                float fb = (clampf(res, 0.0f, 0.82f) * 3.45f) * fastTanh(v.lp4);
                v.lp1 += f * (fastTanh(osc * 1.42f - fb) - fastTanh(v.lp1));
                v.lp2 += f * (fastTanh(v.lp1) - fastTanh(v.lp2));
                v.lp3 += f * (fastTanh(v.lp2) - fastTanh(v.lp3));
                v.lp4 += f * (fastTanh(v.lp3) - fastTanh(v.lp4));
                chordBus += v.lp4 * v.ampEnv * 0.48f;
                if (chVoice == 0) subBus += readWt(2, v.phSub) * v.ampEnv * 0.62f;
                v.ampEnv *= ampDec; v.fltEnv *= fltDec;
                if (v.ampEnv < 0.004f) v.active = false;
            }

            float percSig = 0.0f;
            if (gPerc > 0.001f && percEnv > 0.001f) {
                float e2 = percEnv * percEnv;
                percPh += (percFreq + 58.0f * e2 * e2) * invSr;
                if (percPh >= 1.0f) percPh -= 1.0f;
                float body = std::sin(6.2831853f * percPh) + 0.25f * std::sin(12.5663706f * percPh) * e2;
                percSig = fastTanh(body * 1.25f) * percEnv * 0.92f;
                percEnv *= std::exp(-invSr / 0.115f);
            }
            float hatSig = 0.0f;
            if (gHat > 0.001f && hatEnv > 0.001f) {
                float w = rand01() * 2.0f - 1.0f;
                hatHp += 0.72f * (w - hatHp); hatLp += 0.45f * ((w - hatHp) - hatLp);
                hatSig = hatLp * hatEnv * 0.55f; hatEnv *= std::exp(-invSr / 0.030f);
            }
            float rainSig = 0.0f;
            if (gRain > 0.001f) {
                rainPink = 0.96f * rainPink + (rand01() * 2.0f - 1.0f) * 0.14f;
                rainLp += clampf(0.18f + params[kParamRainStorm] * 0.45f, 0.15f, 0.65f) * (rainPink - rainLp);
                rainSig = rainLp * gRain * 0.35f;
            }
            float vinSig = 0.0f;
            if (gVin > 0.001f) {
                float r = rand01();
                float pop = (r > 0.9986f) ? ((rand01() * 2.0f - 1.0f) * 0.28f) : ((r > 0.992f) ? ((rand01() * 2.0f - 1.0f) * 0.04f) : 0.0f);
                vinLp += 0.32f * (pop - vinLp); vinSig = vinLp * gVin;
            }

            chordHp += 0.016f * (chordBus - chordHp);
            float s1 = fastTanh((chordBus - chordHp) * 1.48f) * gCh, s2 = subBus * gSub, s5 = percSig * gPerc, s6 = hatSig * gHat;
            float cL = s1, cR = s1;
            if (!chorusL.empty()) {
                chorusL[chWrite] = s1; chorusR[chWrite] = s1;
                chLfo += 0.42f * invSr; if (chLfo >= 1.0f) chLfo -= 1.0f;
                float lfo = (1.0f - 4.0f * std::abs(chLfo - 0.5f));
                cL = s1 * (1.0f - chorusMix * 0.45f) + readFrac(chorusL, chWrite, (0.007f + 0.003f * lfo) * float(sampleRate)) * chorusMix;
                cR = s1 * (1.0f - chorusMix * 0.45f) + readFrac(chorusR, chWrite, (0.007f - 0.003f * lfo) * float(sampleRate)) * chorusMix;
                chWrite = (chWrite + 1) % int(chorusL.size());
            }

            float delWetL = 0.0f, delWetR = 0.0f, cDelWetL = 0.0f, cDelWetR = 0.0f;
            if (!cDelayL.empty()) {
                int dSz = int(cDelayL.size());
                wowPh += 1.5f * invSr; if (wowPh >= 1.0f) wowPh -= 1.0f;
                float tSmp = clampf((delMs / 1000.0f) * float(sampleRate) + (1.0f - 4.0f * std::abs(wowPh - 0.5f)) * 2.2f, 10.0f, float(dSz - 4));
                float cdL = readFrac(cDelayL, delWrite, tSmp), cdR = readFrac(cDelayR, delWrite, tSmp * 1.018f);
                cFbLpL += 0.25f * (cdL - cFbLpL); cFbLpR += 0.25f * (cdR - cFbLpR);
                cDelayL[delWrite] = fastTanh(cL + (cFbLpL * 0.75f + cFbLpR * 0.25f) * delFb); cDelayR[delWrite] = fastTanh(cR + (cFbLpR * 0.75f + cFbLpL * 0.25f) * delFb);
                float cdLvl = (gDel > 0.01f) ? gDel : 0.55f;
                cDelWetL = cdL * cdLvl; cDelWetR = cdR * cdLvl;

                float pdL = readFrac(pDelayL, delWrite, tSmp), pdR = readFrac(pDelayR, delWrite, tSmp * 1.018f);
                pFbLpL += 0.25f * (pdL - pFbLpL); pFbLpR += 0.25f * (pdR - pFbLpR);
                pDelayL[delWrite] = fastTanh((s5 * 0.75f + s6 * 0.35f) + pFbLpL * delFb);
                pDelayR[delWrite] = fastTanh((s5 * 0.75f + s6 * 0.35f) + pFbLpR * delFb);
                delWetL = pdL * gDel; delWetR = pdR * gDel;
                delWrite = (delWrite + 1) % dSz;
            }

            float revIn = ((cL + cR) * 0.5f + cDelWetL + delWetL + s5 * 0.6f) * 0.5f, rSumL = 0.0f, rSumR = 0.0f;
            for (int i = 0; i < 4; ++i) {
                if (revBuf[i].empty()) continue;
                revLp[i] += 0.15f * (revBuf[i][revPos[i]] - revLp[i]);
                revBuf[i][revPos[i]] = revIn + revLp[i] * 0.84f;
                revPos[i] = (revPos[i] + 1) % revBuf[i].size();
                if (i % 2 == 0) rSumL += revLp[i]; else rSumR += revLp[i];
            }
            float revWetL = rSumL * gRev * 0.5f, revWetR = rSumR * gRev * 0.5f;
            updatePeak(0, cL + cDelWetL, cR + cDelWetR); updatePeak(1, s2, s2);
            updatePeak(2, rainSig, rainSig); updatePeak(3, vinSig, vinSig);
            updatePeak(4, s5, s5); updatePeak(5, s6, s6);
            updatePeak(6, delWetL + cDelWetL, delWetR + cDelWetR); updatePeak(7, revWetL, revWetR);
            float mL = (cL + cDelWetL + s2 + rainSig + vinSig + s5 + s6 + delWetL + revWetL) * gMaster;
            float mR = (cR + cDelWetR + s2 + rainSig + vinSig + s5 + s6 + delWetR + revWetR) * gMaster;
            for (int b = 0; b < 8; ++b) {
                if (std::abs(eqDb[b]) > 0.05f) {
                    float yL = eqB0[b] * mL + eqZ1L[b];
                    eqZ1L[b] = eqB1[b] * mL - eqA1[b] * yL + eqZ2L[b];
                    eqZ2L[b] = eqB2[b] * mL - eqA2[b] * yL;
                    mL = yL;

                    float yR = eqB0[b] * mR + eqZ1R[b];
                    eqZ1R[b] = eqB1[b] * mR - eqA1[b] * yR + eqZ2R[b];
                    eqZ2R[b] = eqB2[b] * mR - eqA2[b] * yR;
                    mR = yR;
                }
            }
            outL[n] = fastTanh(mL);
            outR[n] = fastTanh(mR);
            if (numOutputs >= 18) {
                float stL[8] = { cL, s2, rainSig, vinSig, s5, s6, delWetL + cDelWetL, revWetL };
                float stR[8] = { cR, s2, rainSig, vinSig, s5, s6, delWetR + cDelWetR, revWetR };
                for (int b = 0; b < 8; ++b) {
                    int idxL = 2 + b * 2, idxR = 3 + b * 2;
                    if (outputs[idxL]) outputs[idxL][n] = stL[b];
                    if (outputs[idxR]) outputs[idxR][n] = stR[b];
                }
            }
        }
    }

private:
    struct Voice {
        bool active; float freq, ph1, ph2, phSub, ampEnv, fltEnv, stepFilt, lp1, lp2, lp3, lp4, morphStart, cachedF; int wt1, wt2;
        Voice() : active(false), freq(110.0f), ph1(0.0f), ph2(0.0f), phSub(0.0f), ampEnv(0.0f), fltEnv(0.0f),
                  stepFilt(0.0f), lp1(0.0f), lp2(0.0f), lp3(0.0f), lp4(0.0f), morphStart(0.0f), cachedF(0.1f), wt1(0), wt2(1) {}
    };
    double sampleRate, stepPhase;
    int internalStep, delWrite, chWrite;
    unsigned int rngState;
    int curProg[8];
    float wavetables[7][WT_SIZE];
    float sinLut[WT_SIZE];
    float hornFundLut[WT_SIZE];
    float hornBrassLut[WT_SIZE];
    inline float fastSin(float ph) const {
        return sinLut[int(ph * float(WT_SIZE)) & (WT_SIZE - 1)];
    }
    Voice voices[8];
    int chordSlot;
    std::vector<float> cDelayL, cDelayR, pDelayL, pDelayR, chorusL, chorusR;
    std::vector<float> revBuf[4];
    size_t revPos[4];
    float revLp[4];
    float chLfo, nordLfoPh, wowPh, cFbLpL, cFbLpR, pFbLpL, pFbLpR, percEnv, percPh, percFreq, hatEnv, hatHp, hatLp, rainPink, rainLp, vinLp, chordHp;

    float tanhLut[4096];
    void buildTanhLut() {
        for (int i = 0; i < 4096; ++i) {
            float x = (float(i) / 4095.0f) * 8.0f - 4.0f;
            tanhLut[i] = std::tanh(x);
        }
    }
    inline float fastTanh(float x) const {
        if (x <= -4.0f) return -1.0f;
        if (x >=  4.0f) return  1.0f;
        return tanhLut[int((x + 4.0f) * 511.875f)];
    }

    static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
    void updatePeak(int ch, float l, float r) {
        float pk = std::max(std::abs(l), std::abs(r));
        if (pk > chPeaks[ch]) chPeaks[ch] = pk; else chPeaks[ch] *= 0.99985f;
    }
    void buildWavetables() {
        for (int i = 0; i < WT_SIZE; ++i) {
            float t = float(i) / float(WT_SIZE), p = 6.2831853f * t;
            float warmSaw = (std::sin(p) + 0.5f * std::sin(2.0f * p) + 0.33f * std::sin(3.0f * p) + 0.24f * std::sin(4.0f * p) + 0.17f * std::sin(5.0f * p)) * 0.62f;
            float tri = 1.0f - 4.0f * std::abs((t - 0.25f) - std::floor(t + 0.25f));
            wavetables[0][i] = fastTanh(((2.0f * t - 1.0f) * 0.78f + warmSaw * 0.35f) * 1.15f);
            wavetables[1][i] = fastTanh((tri * 0.75f + warmSaw * 0.45f) * 1.25f);
            wavetables[2][i] = fastTanh((std::sin(p) * 0.70f + warmSaw * 0.55f) * 1.10f);
            wavetables[3][i] = fastTanh(((t < 0.42f ? 0.55f : -0.55f) * 0.45f) + std::sin(p) * 0.65f);
            wavetables[4][i] = fastTanh((warmSaw * 0.95f + tri * 0.35f) * 1.35f);
            wavetables[5][i] = warmSaw * 0.92f + std::sin(2.0f * p) * 0.18f;
            wavetables[6][i] = fastTanh((2.0f * t - 1.0f) * 0.75f + std::sin(5.0f * p) * 0.35f);
            sinLut[i] = std::sin(p);
            hornFundLut[i] = std::sin(p) + 0.52f * std::sin(2.0f * p) + 0.28f * std::sin(3.0f * p);
            hornBrassLut[i] = fastTanh((2.0f * t - 1.0f) * 1.45f + 0.45f * std::sin(5.0f * p));
        }
    }
public:
    float evalWaveVisual(int bank, int oscIdx, float t, float layer, float morph) const {
        t = t - std::floor(t);
        float p = 6.2831853f * t;
        int b = (bank >= 7) ? (int(layer * 6.99f) % 7) : std::max(0, std::min(6, bank));
        float m = clampf(morph + layer * 0.45f, 0.0f, 1.0f);
        if (oscIdx == 1) { t = t * 1.0f + 0.18f + m * 0.25f; t -= std::floor(t); p = 6.2831853f * t; }
        switch (b) {
            case 0: { // HEAVENCHORD: Dual detuned PWM Saws
                float s1 = 2.0f * t - 1.0f;
                float t2 = t + 0.28f * m; t2 -= std::floor(t2);
                return (s1 * 0.65f + (2.0f * t2 - 1.0f) * 0.45f) * 0.85f;
            }
            case 1: // GIRIU DVASIOS: Organic Tape Horn (1st + 2nd + 3rd harmonics)
                return (std::sin(p) * 0.72f + std::sin(2.0f * p) * (0.38f + 0.25f * m) - std::sin(3.0f * p) * 0.22f) * 0.85f;
            case 2: // BASICNOISE: Hollow Berlin Sub-Notch Wave
                return (std::sin(p) * 0.82f - std::sin(3.0f * p) * (0.35f + 0.25f * m)) * 0.90f;
            case 3: { // DIVE CRAFT: PWM Pulse Wave
                float pw = 0.16f + 0.32f * m;
                return (t < pw ? 0.85f : -0.85f) * 0.75f + std::sin(p) * 0.25f;
            }
            case 4: { // SPLNCH TAPE: Phase Modulation 2:1 Wave
                float pm = t + (0.14f + 0.26f * m) * std::sin(2.0f * p);
                pm -= std::floor(pm);
                return (2.0f * pm - 1.0f) * 0.85f;
            }
            case 5: { // JUNO-106: Sub + Chorus Saw
                float s = 2.0f * t - 1.0f;
                return (s * 0.65f + (t < 0.5f ? 0.5f : -0.5f) * (0.35f + 0.3f * m)) * 0.85f;
            }
            default: // RAW HYBRID: Multi-peak 5th & 7th Harmonic Comb
                return ((2.0f * t - 1.0f) * 0.55f + std::sin(5.0f * p) * (0.28f + 0.2f * m) + std::sin(7.0f * p) * 0.22f) * 0.85f;
        }
    }
private:
    float readWt(int idx, float ph) const {
        int w = std::max(0, std::min(6, idx)); float pos = ph * float(WT_SIZE);
        int i0 = int(pos) % WT_SIZE, i1 = (i0 + 1) % WT_SIZE; float fr = pos - std::floor(pos);
        return wavetables[w][i0] * (1.0f - fr) + wavetables[w][i1] * fr;
    }
    static float readFrac(const std::vector<float>& buf, int wPos, float dSmp) {
        int sz = int(buf.size()); float rp = float(wPos) - dSmp;
        while (rp < 0.0f) rp += float(sz);
        int i0 = int(rp) % sz, i1 = (i0 + 1) % sz; float fr = rp - std::floor(rp);
        return buf[i0] * (1.0f - fr) + buf[i1] * fr;
    }
    void fireStep(int stIdx, int rootMidi, int transpose, int wtBank) {
        const PpcDubStep& st = steps[stIdx];
        if (st.active) {
            int outNotes[4], off = (rootMidi - 36) + transpose;
            for (int i = 0; i < 4; ++i) outNotes[i] = std::max(12, std::min(62, st.notes[i] + off));
            triggerChord(outNotes, st.velocity, st.filterMod, wtBank, stIdx);
        }
        if (st.percType > 0) {
            percEnv = st.velocity; percPh = 0.0f;
            int tomNote = std::max(26, std::min(46, rootMidi - 5 + (st.percSemitone % 12)));
            percFreq = 440.0f * std::pow(2.0f, float(tomNote - 69) / 12.0f);
        }
        if (st.hatType > 0) hatEnv = st.velocity * 0.85f;
    }
    void triggerChord(const int notes[4], float vel, float filtMod, int wtBank, int stepIdx = 0) {
        int w1 = (wtBank >= 7) ? randRange(0, 6) : std::max(0, std::min(6, wtBank));
        int w2 = (w1 + 2) % 7;
        bool isOffBeat = ((stepIdx % 4) == 2) || ((stepIdx % 4) == 3);
        float grooveBoost = isOffBeat ? 1.16f : 0.86f;
        static const int kNordOff[4] = { -12, 0, 3, 7 };
        static const int kP4Off[4]   = { -12, 0, 3, 7 };
        int nordRoot = std::max(16, std::min(60, notes[0]));
        int shipRoot = std::max(14, std::min(56, notes[0] - 6));
        int baseSlot = chordSlot * 4;
        chordSlot = (chordSlot + 1) & 1;
        for (int i = 0; i < 4; ++i) {
            int vi = baseSlot + i;
            voices[vi].active = true;
            int nUse = (wtBank == 0) ? (nordRoot + kNordOff[i])
                     : ((wtBank == 1) ? (shipRoot + kNordOff[i])
                     : ((wtBank == 2 || wtBank == 3) ? (nordRoot + kNordOff[i])
                     : ((wtBank == 4) ? (nordRoot + kP4Off[i]) : notes[i])));
            voices[vi].freq = 440.0f * std::pow(2.0f, float(nUse - 69) / 12.0f);
            float voiceJitter = 1.0f + (rand01() - 0.5f) * 0.42f;
            voices[vi].ampEnv = clampf(vel * grooveBoost * voiceJitter, 0.24f, 1.0f);
            voices[vi].fltEnv = 1.0f;
            voices[vi].stepFilt = filtMod + (isOffBeat ? 0.25f : -0.15f);
            voices[vi].wt1 = w1; voices[vi].wt2 = w2; voices[vi].morphStart = rand01() * 0.55f;
            voices[vi].ph1 = rand01() * 0.25f; voices[vi].ph2 = rand01() * 0.25f;
        }
    }
    int getLastActiveTopNote(int bar, int fallback) const {
        for (int s = 15; s >= 0; --s) if (steps[bar * 16 + s].active) return steps[bar * 16 + s].notes[3];
        return fallback;
    }
    int getScaleSemitone(int deg, int scaleType) const {
        static const int aeo[7] = { 0, 2, 3, 5, 7, 8, 10 }, dor[7] = { 0, 2, 3, 5, 7, 9, 10 };
        int oct = deg / 7, d = ((deg % 7) + 7) % 7;
        return oct * 12 + (scaleType == 1 ? dor[d] : aeo[d]);
    }
    int buildVoiceLedChord(PpcDubStep& s, int melDeg, int prevTop) {
        int scaleType = (params[kParamScale] > 0.5f) ? 1 : 0;
        int baseRoot = 36;
        int d = s.degree;
        int bass = baseRoot + getScaleSemitone(d, scaleType);
        while (bass < 31) bass += 12;
        while (bass > 44) bass -= 12;

        int rawTop = baseRoot + 12 + getScaleSemitone(melDeg, scaleType);
        int bestTop = rawTop, bestDist = 999;
        for (int octShift = -24; octShift <= 24; octShift += 12) {
            int cand = rawTop + octShift;
            if (cand >= 46 && cand <= 58) {
                int dist = std::abs(cand - prevTop);
                if (dist < bestDist) { bestDist = dist; bestTop = cand; }
            }
        }
        int topNote = std::max(46, std::min(58, bestTop));
        int mid1 = baseRoot + 12 + getScaleSemitone(d + 2, scaleType);
        int mid2 = baseRoot + 12 + getScaleSemitone(d + 4, scaleType);
        if (s.chordType == 1) mid2 = baseRoot + 12 + getScaleSemitone(d + 6, scaleType);
        if (s.chordType == 2) mid1 = baseRoot + 12 + getScaleSemitone(d + 3, scaleType);

        while (mid1 >= topNote - 2) mid1 -= 12;
        while (mid1 < bass + 5)    mid1 += 12;
        while (mid2 >= topNote - 2) mid2 -= 12;
        while (mid2 < bass + 7)    mid2 += 12;
        if (std::abs(mid2 - mid1) <= 1) mid2 = topNote - 5;
        if (mid1 > mid2) std::swap(mid1, mid2);

        s.notes[0] = bass;
        s.notes[1] = mid1;
        s.notes[2] = mid2;
        s.notes[3] = topNote;
        return topNote;
    }
    int generateBarAlgo(int bar, int harmDeg, int startTop) {
        int scaleType = (params[kParamScale] > 0.5f) ? 1 : 0, vMode = int(params[kParamVoicing] * 3.99f);
        int dens = 1 + int(params[kParamDensity] * 9.0f); float mel = params[kParamMelodic], var = params[kParamVariation];
        bool hitMask[16] = { false }; static const int polyCycles[8] = { 3, 5, 7, 3, 5, 6, 7, 4 };
        int polyCycle = polyCycles[bar % 8], polyOff = (bar + randRange(0, 3)) % polyCycle;
        int targetHits = std::max(2, std::min(6, 2 + (dens / 2) + (bar % 2)));
        const int evenAnc[4] = { 2, 6, 10, 0 }, oddAnc[4] = { 3, 7, 11, 14 };
        hitMask[(bar % 2 == 0) ? evenAnc[randRange(0, 3)] : oddAnc[randRange(0, 3)]] = true;
        int placed = 1;
        for (int it = 0; it < 16 && placed < targetHits; ++it) {
            int s = (it * 5 + bar * 3) % 16;
            float prob = (((s + polyOff) % polyCycle) == 0) ? 0.72f : ((s == 2 || s == 5 || s == 7 || s == 10 || s == 11 || s == 13 || s == 14) ? 0.42f : 0.15f);
            if (!hitMask[s] && rand01() < prob) { hitMask[s] = true; placed++; }
        }
        int motif[8], curMel = harmDeg + ((bar * 2 + randRange(1, 5)) % 7), dir = ((bar + randRange(0, 1)) % 2 == 0) ? 1 : -1;
        for (int m = 0; m < 8; ++m) {
            motif[m] = curMel; float r = rand01();
            if (r < mel * 0.65f) curMel += dir * (rand01() < 0.65f ? 1 : 2);
            else if (r < mel * 0.92f) { dir = -dir; curMel += dir * 2; }
            curMel = std::max(harmDeg, std::min(harmDeg + 10, curMel));
        }
        int mCur = 0, trackedTop = startTop, lastHit = -10;
        static const int secMap[7] = { 2, 3, 5, 5, 6, 0, 0 };
        for (int s = 0; s < 16; ++s) {
            int idx = bar * 16 + s; if (steps[idx].locked) continue;
            steps[idx].percType = (s == 4 || s == 12) ? 1 : (((s + bar) % 5 == 3) ? 2 : 0);
            steps[idx].hatType = (s % 4 == 2) ? 1 : 0; steps[idx].percSemitone = getScaleSemitone(harmDeg, scaleType);
            bool isHit = hitMask[s]; steps[idx].active = isHit;
            steps[idx].degree = (s < 8) ? harmDeg : secMap[((harmDeg % 7) + 7) % 7];
            steps[idx].chordType = (vMode == 3) ? ((bar + mCur) % 3) : vMode;
            int nTop = buildVoiceLedChord(steps[idx], motif[mCur % 8], trackedTop);
            if (isHit) { mCur++; trackedTop = nTop; }
            float echoAtt = (isHit && ((s - lastHit) <= 3)) ? -0.14f : 0.0f;
            if (isHit) lastHit = s;
            steps[idx].velocity = clampf(0.76f + echoAtt + (rand01() - 0.5f) * var * 0.22f, 0.45f, 1.0f);
            steps[idx].filterMod = clampf(echoAtt * 1.5f + (rand01() - 0.5f) * var * 0.85f, -0.85f, 1.05f);
        }
        return trackedTop;
    }
};
#endif
