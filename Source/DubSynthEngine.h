#pragma once
#include <array>
#include <vector>
#include <cmath>
#include <random>
#include <algorithm>

class DubSynthEngine {
public:
    struct Params {
        float cutoff = 520.0f;
        float resonance = 0.45f;
        float envAmount = 2200.0f;
        float decay = 0.25f;
        float detune = 0.30f;
        float chorusMix = 0.48f;
        float chordSat = 0.25f;
        float flangerMix = 0.0f;
        float flangerRate = 0.35f;
        float morphAmount = 0.0f;
        float delayTimeMs = 375.0f;
        float delayFeedback = 0.70f;
        float masterGain = 0.80f;

        int percTranspose = 0;
        int vinylTranspose = 0;
        float rainStorm = 0.50f;
        int wtBank = 0; // 0:Heavenchord Warm, 1:Giriu Forest Tape, 2:Basicnoise Deep, 3:Dive Craft Sub, 4:Splnch Analog, 5:Juno-106 Pad, 6:SH-101 Dub, 7:Random Analog
        bool wtUnlimited = false; // false = DUB SAFE LIMIT (бархатный лимит), true = БЕЗЛИМИТ (сырые WT)
        float swingGroove = 0.14f;

        std::array<float, 8> chGain { 0.85f, 0.45f, 0.38f, 0.30f, 0.55f, 0.38f, 0.58f, 0.42f };
        std::array<bool, 8>  chMute { false, false, false, false, false, false, false, false };
    };

    std::array<float, 8> chPeaks { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    struct LfoState {
        int shape = 0;   // 0:Sine, 1:Tri, 2:SawDown, 3:RampUp, 4:RandomS&H, 5:Square
        int rateIdx = 3; // 0:1/16, 1:1/8, 2:1/4, 3:1/2, 4:1Bar, 5:2Bar, 6:4Bar
        int target = 1;  // 0:Off, 1:Cutoff, 2:Reso, 3:EnvAmt, 4:Decay, 5:Detune, 6:Chorus, 7:DelayFb, 8:Morph, 9:Rain, 10:Master
        float depth = 0.0f; // -1.0 .. +1.0
    };
    std::array<LfoState, 3> lfos;
    std::array<float, 3> lfoCurrentPhase { 0.0f, 0.0f, 0.0f };
    std::array<float, 3> lfoCurrentVal   { 0.0f, 0.0f, 0.0f };
    std::atomic<int> activeWtIndex { 0 }, activeWtIndex2 { 2 };
    std::atomic<float> activeWtMorph { 0.0f };

    float getWavetablePoint(int wtIdx, float normX) const {
        const auto& tbl = wavetables[size_t(std::clamp(wtIdx, 0, 6))];
        size_t i = size_t(std::clamp(normX, 0.0f, 0.9999f) * float(WT_SIZE));
        return tbl[i];
    }

    static float evalLfoShape(int shape, float ph) {
        ph = ph - std::floor(ph);
        switch (shape) {
            case 0: return std::sin(2.0f * 3.14159265f * ph);
            case 1: return 1.0f - 4.0f * std::abs(ph - 0.5f);
            case 2: return 1.0f - 2.0f * ph;
            case 3: return 2.0f * ph - 1.0f;
            case 4: return std::sin(ph * 37.0f) * 0.6f + std::cos(ph * 19.0f) * 0.4f;
            default: return ph < 0.5f ? 1.0f : -1.0f;
        }
    }


    void prepare(double sr) {
        sampleRate = sr > 8000.0 ? sr : 44100.0;
        int maxDelaySamples = int(sampleRate * 2.5);
        delayBufL.assign(size_t(maxDelaySamples), 0.0f);
        delayBufR.assign(size_t(maxDelaySamples), 0.0f);
        cDelayBufL.assign(size_t(maxDelaySamples), 0.0f);
        cDelayBufR.assign(size_t(maxDelaySamples), 0.0f);
        chorusBufL.assign(size_t(sampleRate * 0.05), 0.0f);
        chorusBufR.assign(size_t(sampleRate * 0.05), 0.0f);
        flangerBufL.assign(size_t(sampleRate * 0.02), 0.0f);
        flangerBufR.assign(size_t(sampleRate * 0.02), 0.0f);

        const int revLens[4] = { 1687, 2053, 2411, 2803 };
        for (int i = 0; i < 4; ++i) {
            size_t len = size_t(revLens[i] * (sampleRate / 44100.0));
            revBuf[i].assign(len, 0.0f);
            revPos[i] = 0;
            revLp[i] = 0.0f;
        }
        delayWritePos = 0;
        chorusWritePos = 0;
        rainPlayPos = 0.0;
        buildWavetables();
        buildRealisticRainSample();
        resetVoices();
    }

    void resetVoices() {
        for (auto& v : voices) v = Voice{};
        percEnv = 0.0f;
        hatEnv = 0.0f;
    }

    void triggerChord(const std::array<int, 4>& midiNotes, float velocity, float stepFilterMod, int wtMode = 7, int stepIdx = 0) {
        // Выбираем волновую таблицу синтезатора (если режим 7 — рандомная смена синта на каждый удар!)
        int chosenWt = (wtMode >= 7) ? int(std::uniform_int_distribution<int>(0, 6)(rng)) : std::clamp(wtMode, 0, 6);
        int secondWt = (chosenWt + 2) % 7;
        activeWtIndex.store(chosenWt);
        activeWtIndex2.store(secondWt);

        // Грув-кач: синкопированные шаги (off-beat 2, 6, 10, 14) бьют ярче и энергичнее!
        bool isOffBeat = ((stepIdx % 4) == 2) || ((stepIdx % 4) == 3);
        float grooveBoost = isOffBeat ? 1.16f : 0.86f;

        static constexpr int kNordOffsets[4] = { 0, 3, 7, 12 };
        static constexpr int kPhase4Offsets[4] = { -12, 0, 3, 7 };
        int nordRoot = std::clamp(midiNotes[0], 36, 60);
        int shipRoot = std::clamp(midiNotes[0] - 6, 32, 56);
        for (size_t i = 0; i < 4; ++i) {
            voices[i].active = true;
            int noteToPlay = (wtMode == 0) ? (nordRoot + kNordOffsets[i])
                           : ((wtMode == 1) ? (shipRoot + kNordOffsets[i])
                           : ((wtMode == 2 || wtMode == 3) ? (nordRoot + kNordOffsets[i])
                           : ((wtMode == 4) ? (nordRoot + kPhase4Offsets[i]) : midiNotes[i])));
            voices[i].freq = 440.0f * std::pow(2.0f, (noteToPlay - 69) / 12.0f);
            float voiceJitter = 1.0f + (dist01(rng) - 0.5f) * 0.42f;
            voices[i].ampEnv = std::clamp(velocity * grooveBoost * voiceJitter, 0.24f, 1.0f);
            voices[i].filtEnv = 1.0f;
            voices[i].stepFiltOffset = stepFilterMod + (isOffBeat ? 0.25f : -0.15f);
            voices[i].wtIndex1 = chosenWt;
            voices[i].wtIndex2 = secondWt;
            voices[i].wtMorphStart = dist01(rng) * 0.55f;
            voices[i].phase1 = dist01(rng) * 0.25f;
            voices[i].phase2 = dist01(rng) * 0.25f;
            if (!std::isfinite(voices[i].lp1) || !std::isfinite(voices[i].lp4) || !std::isfinite(voices[i].warmLp)) {
                voices[i].lp1 = voices[i].lp2 = voices[i].lp3 = voices[i].lp4 = voices[i].warmLp = 0.0f;
            }
        }
    }

    void triggerPerc(int type, int hatType, int baseNote, int percSemitone, float velocity) {
        if (type > 0) {
            activePercType = type;
            percEnv = velocity;
            percPhase = 0.0f;
            percModPhase = 0.0f;
            int targetNote = std::clamp(baseNote + percSemitone, 32, 92);
            percFreq = 440.0f * std::pow(2.0f, (targetNote - 69) / 12.0f);
        }
        if (hatType > 0) {
            activeHatType = hatType;
            hatEnv = velocity * 0.85f;
        }
    }

    void processBlockMulti(float* masterL, float* masterR,
                           const std::array<std::pair<float*, float*>, 8>& stemOuts,
                           int numSamples, const Params& p) {
        const float invSr = 1.0f / float(sampleRate);
        double bpmEst = 122.0;
        static constexpr double rateBeats[7] = { 0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0 };

        float modCutoff = p.cutoff, modRes = p.resonance, modEnv = p.envAmount, modDecay = p.decay;
        float modDetune = p.detune, modChorus = p.chorusMix, modFb = p.delayFeedback, modRain = p.rainStorm, modGain = p.masterGain;
        float modSat = p.chordSat, modFlgMix = p.flangerMix, modFlgRate = p.flangerRate;

        for (int l = 0; l < 3; ++l) {
            double cycleSec = (60.0 / bpmEst) * rateBeats[std::clamp(lfos[size_t(l)].rateIdx, 0, 6)];
            lfoCurrentPhase[size_t(l)] += float((double(numSamples) / sampleRate) / cycleSec);
            if (lfoCurrentPhase[size_t(l)] >= 1.0f) lfoCurrentPhase[size_t(l)] -= std::floor(lfoCurrentPhase[size_t(l)]);
            float v = evalLfoShape(lfos[size_t(l)].shape, lfoCurrentPhase[size_t(l)]);
            lfoCurrentVal[size_t(l)] = v;
            float amt = v * lfos[size_t(l)].depth;
            switch (lfos[size_t(l)].target) {
                case 1: modCutoff = std::clamp(modCutoff * std::pow(2.0f, amt * 1.8f), 60.0f, 14000.0f); break;
                case 2: modRes    = std::clamp(modRes + amt * 0.35f, 0.0f, 0.92f); break;
                case 3: modEnv    = std::clamp(modEnv * (1.0f + amt * 0.7f), 0.0f, 5000.0f); break;
                case 4: modDecay  = std::clamp(modDecay * (1.0f + amt * 0.6f), 0.04f, 1.2f); break;
                case 5: modDetune = std::clamp(modDetune + amt * 0.4f, 0.0f, 1.0f); break;
                case 6: modChorus = std::clamp(modChorus + amt * 0.45f, 0.0f, 1.0f); break;
                case 7: modFb     = std::clamp(modFb + amt * 0.25f, 0.0f, 0.92f); break;
                case 8: activeWtMorph.store(std::clamp(0.5f + amt * 0.5f, 0.0f, 1.0f)); break;
                case 9: modRain   = std::clamp(modRain + amt * 0.45f, 0.0f, 1.0f); break;
                case 10: modGain  = std::clamp(modGain * (1.0f + amt * 0.35f), 0.0f, 1.0f); break;
                default: break;
            }
        }
        const float ampDecayCoeff = std::exp(-invSr / std::max(0.04f, modDecay * 1.35f));
        const float filtDecayCoeff = std::exp(-invSr / std::max(0.025f, modDecay));
        const float percPitchMult = std::pow(2.0f, float(p.percTranspose) / 12.0f);
        const float vinylPitchMult = std::pow(2.0f, float(p.vinylTranspose) / 12.0f);

        auto gainFor = [&](int ch) -> float {
            return p.chMute[size_t(ch)] ? 0.0f : p.chGain[size_t(ch)];
        };

        const float gChords = gainFor(0);
        const float gSub    = gainFor(1);
        const float gHiss   = gainFor(2);
        const float gVinyl  = gainFor(3);
        const float gPerc   = gainFor(4);
        const float gHats   = gainFor(5);
        const float gDelay  = gainFor(6);
        const float gReverb = gainFor(7);

        const size_t rainLen = rainSampleL.size();

        for (int n = 0; n < numSamples; ++n) {
            float chordBus = 0.0f;
            float subBus = 0.0f;

            for (size_t vIdx = 0; vIdx < 4; ++vIdx) {
                auto& v = voices[vIdx];
                if (!v.active) continue;

                float detuneRatio = 1.0f + (modDetune * 0.0042f) * (vIdx % 2 == 0 ? 1.0f : -1.0f);
                v.phase1 += v.freq * invSr; if (v.phase1 >= 1.0f) v.phase1 -= 1.0f;
                v.phase2 += (v.freq * detuneRatio) * invSr; if (v.phase2 >= 1.0f) v.phase2 -= 1.0f;
                v.phaseSub += (v.freq * 0.5f) * invSr; if (v.phaseSub >= 1.0f) v.phaseSub -= 1.0f;

                // Читаем 2 вейвтейбла разных синтезаторов и плавно морфируем их по огибающей!
                float w1 = sampleWavetable(v.wtIndex1, v.phase1);
                float w2 = sampleWavetable(v.wtIndex2, v.phase2);
                float morphPos = std::clamp(v.wtMorphStart + p.morphAmount * 0.75f + (1.0f - v.filtEnv) * 0.45f, 0.0f, 1.0f);
                if (vIdx == 0) activeWtMorph.store(morphPos);
                float rawMix = (w1 * (1.0f - morphPos * 0.35f) + w2 * (0.35f + morphPos * 0.35f)) * 0.82f;
                float osc = 0.0f;
                if (p.wtBank == 0) {
                    // Nord Modular G2 Dub LFOChord Scr: 4x Saw (+0,+3,+7,+12) + 0.64Hz LFO phase/PWM modulation
                    if (vIdx == 0) {
                        nordLfoPhase += 0.64f * invSr;
                        if (nordLfoPhase >= 1.0f) nordLfoPhase -= 1.0f;
                    }
                    float lfoTri = 1.0f - 4.0f * std::abs(nordLfoPhase - 0.5f);
                    float sawA = 2.0f * v.phase1 - 1.0f;
                    float pwmShift = std::clamp(v.phase2 + 0.22f * lfoTri * (0.4f + p.morphAmount), 0.0f, 1.0f);
                    float sawB = 2.0f * pwmShift - 1.0f;
                    float nordSaw = (sawA * 0.62f + sawB * 0.38f) * 0.68f;
                    osc = p.wtUnlimited ? std::tanh(nordSaw * 1.35f) : std::tanh(nordSaw * 1.12f);
                } else if (p.wtBank == 4) {
                    // Bitwig Phase-4 "Dub Chord" (-12, 0, +3, +7 SAW, Ratio 2:1 Phase Modulation)
                    static constexpr float kP4PhaseOff[4] = { 0.0f, 0.0f, -0.1416f, 0.05f };
                    float pmDepth = (0.14f + p.morphAmount * 0.28f) * (0.25f + 0.75f * v.filtEnv);
                    float modOsc = std::sin(6.2831853f * (v.phase2 * 2.0f + kP4PhaseOff[vIdx]));
                    float pmPhase = v.phase1 + pmDepth * modOsc;
                    pmPhase = pmPhase - std::floor(pmPhase);
                    float p4Saw = (2.0f * pmPhase - 1.0f) * (vIdx == 0 ? 1.15f : 0.88f);
                    osc = std::tanh(p4Saw * 1.45f);
                } else if (p.wtBank >= 1 && p.wtBank <= 3) {
                    // Bitwig Polymer "Ship Horn" (-6.00 st) + weighted Minor Chord (+48/+30/-18/-13)
                    static constexpr float kShipVoiceGain[4] = { 1.35f, 1.15f, 0.58f, 0.66f };
                    float idxPos = std::clamp(0.45f + p.morphAmount * 0.45f + v.filtEnv * 0.35f, 0.0f, 1.0f);
                    float p1 = 6.2831853f * v.phase1;
                    float hornFund = std::sin(p1) + 0.52f * std::sin(2.0f * p1) + 0.28f * std::sin(3.0f * p1);
                    float hornBrass = std::tanh((2.0f * v.phase2 - 1.0f) * 1.45f + 0.45f * std::sin(5.0f * p1));
                    float hornMix = (hornFund * (1.0f - idxPos * 0.55f) + hornBrass * (0.25f + idxPos * 0.65f)) * kShipVoiceGain[vIdx];
                    osc = std::tanh(hornMix * 1.35f);
                } else {
                    float brightSaw = (2.0f * v.phase1 - 1.0f) * (0.55f + p.morphAmount * 0.35f) + (2.0f * v.phase2 - 1.0f) * 0.45f;
                    float openFactor = std::clamp((modCutoff - 1500.0f) / 10000.0f, 0.0f, 1.0f);
                    if (p.wtUnlimited) {
                        osc = std::tanh((rawMix * 0.75f + brightSaw * 0.45f) * 1.25f);
                    } else {
                        float pureWarm = sampleWavetable(0, v.phase1) * 0.65f + sampleWavetable(1, v.phase2) * 0.35f;
                        float blended = pureWarm * (0.68f - openFactor * 0.35f) + rawMix * 0.32f + brightSaw * (openFactor * 0.48f);
                        v.warmLp += std::clamp(0.68f + openFactor * 0.32f, 0.68f, 1.0f) * (blended - v.warmLp);
                        osc = std::tanh(v.warmLp * 1.12f);
                    }
                }

                float melBoost = (vIdx == 3) ? 1.10f : 0.96f;
                float punch = v.filtEnv * v.filtEnv * v.filtEnv; float envCurve = (v.filtEnv * 0.65f + punch * 0.65f) * v.ampEnv;
                float modCut = std::clamp(modCutoff * melBoost * std::pow(2.0f, v.stepFiltOffset * 0.85f) + modEnv * melBoost * envCurve,
                                          45.0f, float(sampleRate) * 0.42f);

                float f = std::clamp(2.0f * std::sin(3.14159265f * modCut * invSr), 0.001f, 0.85f);
                float fb = (std::clamp(modRes, 0.0f, 0.82f) * 3.45f) * std::tanh(v.lp4);
                v.lp1 += f * (std::tanh(osc - fb) - std::tanh(v.lp1));
                v.lp2 += f * (std::tanh(v.lp1) - std::tanh(v.lp2));
                v.lp3 += f * (std::tanh(v.lp2) - std::tanh(v.lp3));
                v.lp4 += f * (std::tanh(v.lp3) - std::tanh(v.lp4));

                if (!std::isfinite(v.lp4)) {
                    v.lp1 = v.lp2 = v.lp3 = v.lp4 = v.warmLp = 0.0f;
                }
                chordBus += v.lp4 * v.ampEnv * 0.48f;
                if (vIdx == 0) subBus += std::sin(2.0f * 3.14159265f * v.phaseSub) * v.ampEnv * 0.65f;

                v.ampEnv *= ampDecayCoeff;
                v.filtEnv *= filtDecayCoeff;
                if (v.ampEnv < 0.0005f) v.active = false;
            }

            float percSig = 0.0f;
            if (gPerc > 0.001f && percEnv > 0.001f) {
                float fP = percFreq * percPitchMult;
                if (activePercType == 1) {
                    percPhase += (fP * 1.4f + 160.0f * percEnv * percEnv) * invSr;
                    percModPhase += (fP * 2.8f) * invSr;
                    float fm = std::sin(2.0f * 3.14159265f * percModPhase) * 0.35f * percEnv;
                    percSig = std::sin(2.0f * 3.14159265f * percPhase + fm) * percEnv * 0.75f;
                    percEnv *= std::exp(-invSr / 0.055f);
                } else {
                    percPhase += fP * invSr;
                    percModPhase += (fP * 2.0f) * invSr;
                    float fm = std::sin(2.0f * 3.14159265f * percModPhase) * 0.75f * percEnv;
                    percSig = std::sin(2.0f * 3.14159265f * percPhase + fm) * percEnv * 0.85f;
                    percEnv *= std::exp(-invSr / (activePercType == 3 ? 0.14f : 0.09f));
                }
            }

            float hatSig = 0.0f;
            if (gHats > 0.001f && hatEnv > 0.001f) {
                float w = dist01(rng) * 2.0f - 1.0f;
                hatHp += 0.72f * (w - hatHp);
                hatLp += 0.45f * ((w - hatHp) - hatLp);
                hatSig = hatLp * hatEnv * 0.55f;
                hatEnv *= std::exp(-invSr / (activeHatType == 2 ? 0.11f : 0.028f));
            }

            float hissL = 0.0f, hissR = 0.0f;
            if (gHiss > 0.001f && rainLen > 16) {
                double speed = 0.75 + double(modRain) * 0.55;
                size_t idx0 = size_t(rainPlayPos) % rainLen;
                size_t idx1 = (idx0 + 1) % rainLen;
                float frac = float(rainPlayPos - std::floor(rainPlayPos));
                float smpL = rainSampleL[idx0] * (1.0f - frac) + rainSampleL[idx1] * frac;
                float smpR = rainSampleR[idx0] * (1.0f - frac) + rainSampleR[idx1] * frac;
                rainPlayPos += speed;
                if (rainPlayPos >= double(rainLen)) rainPlayPos -= double(rainLen);

                size_t idx2 = (idx0 + rainLen / 2) % rainLen;
                smpL = (smpL + rainSampleR[idx2]) * 0.7f;
                smpR = (smpR + rainSampleL[idx2]) * 0.7f;

                float toneCoeff = std::clamp(0.18f + modRain * 0.42f, 0.15f, 0.65f);
                rainToneL += toneCoeff * (smpL - rainToneL);
                rainToneR += toneCoeff * (smpR - rainToneR);

                hissL = rainToneL * gHiss * 0.28f;
                hissR = rainToneR * gHiss * 0.28f;
            }

            float vinylSig = 0.0f;
            if (gVinyl > 0.001f) {
                float r = dist01(rng);
            float rateFactor = std::clamp(vinylPitchMult, 0.25f, 4.0f);
float popThresh = 1.0f - (0.0014f * rateFactor);
float dustThresh = 1.0f - (0.008f * rateFactor);
float pop = 0.0f;
if (r > popThresh) pop = (dist01(rng) * 2.0f - 1.0f) * 0.28f;
else if (r > dustThresh) pop = (dist01(rng) * 2.0f - 1.0f) * 0.04f;
float vFilt = std::clamp(0.32f * rateFactor, 0.08f, 0.85f);
vinylLp += vFilt * (pop - vinylLp);
vinylSig = vinylLp * gVinyl;
}
chordHpState += 0.016f * (chordBus - chordHpState);
            float cleanChord = chordBus - chordHpState;
            float s1 = std::tanh(cleanChord * 0.85f) * gChords;
float s2 = subBus * gSub;
float s5 = percSig * gPerc;
float s6 = hatSig * gHats;
float cL = s1, cR = s1;
if (!chorusBufL.empty()) {
size_t cSize = chorusBufL.size();
chorusBufL[size_t(chorusWritePos)] = s1;
chorusBufR[size_t(chorusWritePos)] = s1;
chorusLfoPhase += 0.42f * invSr;
if (chorusLfoPhase >= 1.0f) chorusLfoPhase -= 1.0f;
float lfo = std::sin(2.0f * 3.14159265f * chorusLfoPhase);
float wetCL = readFrac(chorusBufL, chorusWritePos, (0.007f + 0.003f * lfo) * float(sampleRate));
float wetCR = readFrac(chorusBufR, chorusWritePos, (0.007f - 0.003f * lfo) * float(sampleRate));
cL = s1 * (1.0f - modChorus * 0.45f) + wetCL * modChorus;
cR = s1 * (1.0f - modChorus * 0.45f) + wetCR * modChorus;
chorusWritePos = (chorusWritePos + 1) % int(cSize);
}
float percSendL = s5 * 0.75f + s6 * 0.35f;
float percSendR = s5 * 0.75f + s6 * 0.35f;
float delayWetL = 0.0f, delayWetR = 0.0f;
float chordDelWetL = 0.0f, chordDelWetR = 0.0f;
if (!delayBufL.empty()) {
int dSize = int(delayBufL.size());
tapeWowPhase += 1.5f * invSr;
if (tapeWowPhase >= 1.0f) tapeWowPhase -= 1.0f;
float wow = std::sin(2.0f * 3.14159265f * tapeWowPhase) * 2.2f;
float targetSamples = std::clamp((p.delayTimeMs / 1000.0f) * float(sampleRate) + wow, 10.0f, float(dSize - 4));
float cDelL = readFrac(cDelayBufL, delayWritePos, targetSamples);
float cDelR = readFrac(cDelayBufR, delayWritePos, targetSamples * 1.018f);
cFbLpL += 0.25f * (cDelL - cFbLpL); cFbLpR += 0.25f * (cDelR - cFbLpR);
cFbHpL += 0.015f * (cFbLpL - cFbHpL); cFbHpR += 0.015f * (cFbLpR - cFbHpR);
float safeFb = std::clamp(modFb, 0.0f, 0.84f);
                cDelayBufL[size_t(delayWritePos)] = std::tanh(cL + (cFbLpL - cFbHpL) * safeFb);
cDelayBufR[size_t(delayWritePos)] = std::tanh(cR + (cFbLpR - cFbHpR) * safeFb);
float cDelLevel = (gDelay > 0.01f) ? gDelay : 0.55f;
chordDelWetL = cDelL * cDelLevel;
chordDelWetR = cDelR * cDelLevel;
float delL = readFrac(delayBufL, delayWritePos, targetSamples);
float delR = readFrac(delayBufR, delayWritePos, targetSamples * 1.018f);
fbLpL += 0.25f * (delL - fbLpL); fbLpR += 0.25f * (delR - fbLpR);
fbHpL += 0.015f * (fbLpL - fbHpL); fbHpR += 0.015f * (fbLpR - fbHpR);
delayBufL[size_t(delayWritePos)] = std::tanh(percSendL + (fbLpL - fbHpL) * safeFb);
delayBufR[size_t(delayWritePos)] = std::tanh(percSendR + (fbLpR - fbHpR) * safeFb);
delayWetL = delL * gDelay;
delayWetR = delR * gDelay;
delayWritePos = (delayWritePos + 1) % dSize;
}
float revIn = ((cL + cR) * 0.5f + chordDelWetL + delayWetL + delayWetR + s5 * 0.6f) * 0.5f;
float revSumL = 0.0f, revSumR = 0.0f;
for (int i = 0; i < 4; ++i) {
if (revBuf[i].empty()) continue;
float rSample = revBuf[i][revPos[i]];
revLp[i] += 0.22f * (rSample - revLp[i]);
revBuf[i][revPos[i]] = revIn + revLp[i] * 0.78f;
revPos[i] = (revPos[i] + 1) % revBuf[i].size();
if (i % 2 == 0) revSumL += revLp[i];
else revSumR += revLp[i];
}
float revWetL = revSumL * gReverb * 0.5f;
float revWetR = revSumR * gReverb * 0.5f;
auto writeStem = [&](int idx, float l, float r) {
float pk = std::max(std::abs(l), std::abs(r));
if (pk > chPeaks[size_t(idx)]) chPeaks[size_t(idx)] = pk;
else chPeaks[size_t(idx)] *= 0.99985f;
if (stemOuts[size_t(idx)].first != nullptr)  stemOuts[size_t(idx)].first[n]  = l;
if (stemOuts[size_t(idx)].second != nullptr) stemOuts[size_t(idx)].second[n] = r;
};
writeStem(0, cL + chordDelWetL, cR + chordDelWetR);
writeStem(1, s2, s2);
writeStem(2, hissL, hissR);
writeStem(3, vinylSig, vinylSig);
writeStem(4, s5, s5);
writeStem(5, s6, s6);
writeStem(6, delayWetL + chordDelWetL, delayWetR + chordDelWetR);
writeStem(7, revWetL, revWetR);
float finalL = cL + chordDelWetL + s2 + hissL + vinylSig + s5 + s6 + delayWetL + revWetL;
float finalR = cR + chordDelWetR + s2 + hissR + vinylSig + s5 + s6 + delayWetR + revWetR;
masterL[n] = std::tanh(finalL * modGain);
masterR[n] = std::tanh(finalR * modGain);
}
}
private:
struct Voice {
bool active = false;
float freq = 110.0f;
float phase1 = 0.0f, phase2 = 0.0f, phaseSub = 0.0f;
float ampEnv = 0.0f, filtEnv = 0.0f, stepFiltOffset = 0.0f;
float lp1 = 0.0f, lp2 = 0.0f, lp3 = 0.0f, lp4 = 0.0f, warmLp = 0.0f;
int wtIndex1 = 0, wtIndex2 = 1;
float wtMorphStart = 0.0f;
};
static constexpr int WT_SIZE = 2048;
std::array<std::array<float, WT_SIZE>, 7> wavetables;
void buildWavetables() {
        for (int i = 0; i < WT_SIZE; ++i) {
            float t = float(i) / float(WT_SIZE);
            float p = 2.0f * 3.14159265f * t;
            // Мягкая аналоговая пила без резкого цифрового алиасинга (band-limited feel)
            float warmSaw = (std::sin(p) + 0.50f * std::sin(2.0f * p) + 0.33f * std::sin(3.0f * p)
                           + 0.24f * std::sin(4.0f * p) + 0.17f * std::sin(5.0f * p) + 0.11f * std::sin(6.0f * p)
                           + 0.06f * std::sin(7.0f * p)) * 0.58f;
            float tri = 1.0f - 4.0f * std::abs(std::round(t - 0.25f) - (t - 0.25f));

            // 0: Heavenchord Warmth (бархатная аналоговая пила + тёплая 2-я гармоника)
            wavetables[0][size_t(i)] = std::tanh((warmSaw * 0.85f + std::sin(p) * 0.35f) * 1.15f);
            // 1: Giriu Dvasios Organic Tape (округлый треугольник + насыщенная середина)
            wavetables[1][size_t(i)] = std::tanh((tri * 0.75f + warmSaw * 0.45f) * 1.25f);
            // 2: Basicnoise Deep Dub (глубокий суб-синус + мягкий импульс)
            wavetables[2][size_t(i)] = std::tanh((std::sin(p) * 0.70f + warmSaw * 0.55f - std::sin(3.0f * p) * 0.15f) * 1.1f);
            // 3: Dive Craft Atmospheric (мягкий PWM + тёплый обертон)
            float pwm = (t < 0.42f ? 0.55f : -0.55f) * 0.45f + std::sin(p) * 0.65f;
            wavetables[3][size_t(i)] = std::tanh(pwm);
            // 4: Splnch Label Vinyl Stab (плотный аналоговый удар с кассетной сатурацией)
            wavetables[4][size_t(i)] = std::tanh((warmSaw * 0.95f + tri * 0.35f) * 1.35f);
            // 5: Juno-106 Chorus Saw (классическая мягкая пила)
            wavetables[5][size_t(i)] = warmSaw * 0.92f + std::sin(2.0f * p) * 0.18f;
            // 6: Raw Hybrid Wave (для режима БЕЗЛИМИТ — богатые верхние гармоники)
            float rawSaw = 2.0f * t - 1.0f;
            wavetables[6][size_t(i)] = std::tanh(rawSaw * 0.75f + std::sin(5.0f * p) * 0.35f + std::sin(7.0f * p) * 0.25f);
        }
    }

    float sampleWavetable(int wtIdx, float phase) const {
const auto& tbl = wavetables[size_t(std::clamp(wtIdx, 0, 6))];
float pos = phase * float(WT_SIZE);
int i0 = int(pos) % WT_SIZE;
int i1 = (i0 + 1) % WT_SIZE;
float frac = pos - std::floor(pos);
return tbl[size_t(i0)] * (1.0f - frac) + tbl[size_t(i1)] * frac;
}
void buildRealisticRainSample() {
size_t len = size_t(sampleRate * 4.0);
rainSampleL.assign(len, 0.0f);
rainSampleR.assign(len, 0.0f);
std::mt19937 rGen(2026);
std::uniform_real_distribution<float> u01(0.0f, 1.0f);
float b0L=0, b1L=0, b2L=0, b0R=0, b1R=0, b2R=0;
for (size_t i = 0; i < len; ++i) {
float wL = u01(rGen) * 2.0f - 1.0f;
float wR = u01(rGen) * 2.0f - 1.0f;
b0L = 0.997f * b0L + wL * 0.099f; b1L = 0.963f * b1L + wL * 0.296f; b2L = 0.57f * b2L + wL * 1.05f;
b0R = 0.997f * b0R + wR * 0.099f; b1R = 0.963f * b1R + wR * 0.296f; b2R = 0.57f * b2R + wR * 1.05f;
rainSampleL[i] = (b0L + b1L + b2L) * 0.045f;
rainSampleR[i] = (b0R + b1R + b2R) * 0.045f;
}
int numDrops = 28000;
for (int d = 0; d < numDrops; ++d) {
size_t start = size_t(u01(rGen) * float(len - 400));
float pan = u01(rGen);
float amp = (0.015f + u01(rGen) * 0.045f);
float baseF = 900.0f + u01(rGen) * 3200.0f;
int dropLen = int((0.002f + u01(rGen) * 0.006f) * float(sampleRate));
float phase = 0.0f;
for (int k = 0; k < dropLen && (start + size_t(k)) < len; ++k) {
float env = std::exp(-float(k) / (float(dropLen) * 0.28f));
float fInst = baseF * (1.0f + 0.45f * (1.0f - env));
phase += fInst / float(sampleRate);
float s = std::sin(2.0f * 3.14159265f * phase) * env * amp;
rainSampleL[start + size_t(k)] += s * (1.0f - pan);
rainSampleR[start + size_t(k)] += s * pan;
}
}
size_t fadeLen = size_t(sampleRate * 0.15);
for (size_t i = 0; i < fadeLen; ++i) {
float t = float(i) / float(fadeLen);
rainSampleL[i] = rainSampleL[i] * t + rainSampleL[len - fadeLen + i] * (1.0f - t);
rainSampleR[i] = rainSampleR[i] * t + rainSampleR[len - fadeLen + i] * (1.0f - t);
}
double sumSq = 0.0;
for (size_t i = 0; i < len; ++i) sumSq += rainSampleL[i] * rainSampleL[i] + rainSampleR[i] * rainSampleR[i];
float rms = float(std::sqrt(sumSq / double(len * 2)));
float norm = (rms > 0.0001f) ? (0.14f / rms) : 1.0f;
for (size_t i = 0; i < len; ++i) {
rainSampleL[i] = std::tanh(rainSampleL[i] * norm);
rainSampleR[i] = std::tanh(rainSampleR[i] * norm);
}
}
double sampleRate = 44100.0;
    float nordLfoPhase = 0.0f;
std::array<Voice, 4> voices;
std::vector<float> delayBufL, delayBufR, cDelayBufL, cDelayBufR, chorusBufL, chorusBufR, flangerBufL, flangerBufR;
std::vector<float> rainSampleL, rainSampleR;
double rainPlayPos = 0.0;
float rainToneL = 0.0f, rainToneR = 0.0f;
std::array<std::vector<float>, 4> revBuf;
std::array<size_t, 4> revPos { 0, 0, 0, 0 };
std::array<float, 4> revLp { 0.0f, 0.0f, 0.0f, 0.0f };
int delayWritePos = 0, chorusWritePos = 0;
float chorusLfoPhase = 0.0f, tapeWowPhase = 0.0f;
float fbLpL = 0.0f, fbLpR = 0.0f, fbHpL = 0.0f, fbHpR = 0.0f, cFbLpL = 0.0f, cFbLpR = 0.0f, cFbHpL = 0.0f, cFbHpR = 0.0f, vinylLp = 0.0f, chordHpState = 0.0f;
int activePercType = 0, activeHatType = 0;
float percEnv = 0.0f, percPhase = 0.0f, percModPhase = 0.0f, percFreq = 220.0f;
float hatEnv = 0.0f, hatHp = 0.0f, hatLp = 0.0f;
std::mt19937 rng { 42 };
std::uniform_real_distribution<float> dist01 { 0.0f, 1.0f };
static float readFrac(const std::vector<float>& buf, int writePos, float delaySamples) {
int size = int(buf.size());
float readPos = float(writePos) - delaySamples;
while (readPos < 0.0f) readPos += float(size);
int idx0 = int(readPos) % size;
int idx1 = (idx0 + 1) % size;
float frac = readPos - std::floor(readPos);
return buf[size_t(idx0)] * (1.0f - frac) + buf[size_t(idx1)] * frac;
}
};
