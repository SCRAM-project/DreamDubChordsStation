#pragma once
#include <array>
#include <vector>
#include <random>
#include <algorithm>
#include <cmath>

struct DubStep {
    bool active = false;
    bool locked = false;
    int degree = 0;
    int chordType = 0;
    float velocity = 0.8f;
    float filterMod = 0.0f;
    int percType = 0;
    int hatType = 0;
    int percSemitone = 0;
    std::array<int, 4> notes { 36, 43, 46, 52 };
};

class DubChordGenerator {
public:
    static constexpr int NUM_STEPS = 128;

    DubChordGenerator() {
        rng.seed(2026);
        barLocked.fill(false);
        generatePattern(1, 3, 4, 0.85f, 0.75f, 1, false);
    }

    void toggleBarLock(int barIdx) {
        if (barIdx < 0 || barIdx >= 8) return;
        barLocked[size_t(barIdx)] = not barLocked[size_t(barIdx)];
        for (int s = 0; s < 16; ++s)
            steps[size_t(barIdx * 16 + s)].locked = barLocked[size_t(barIdx)];
    }

    bool isBarLocked(int barIdx) const {
        if (barIdx < 0 || barIdx >= 8) return false;
        return barLocked[size_t(barIdx)];
    }

    void generateSingleBar(int barIdx, int scaleType, int voicingMode, int densityVal, float melodicness, float variation, int percStyle) {
        if (barIdx < 0 || barIdx >= 8) return;
        bool wasLocked = barLocked[size_t(barIdx)];
        barLocked[size_t(barIdx)] = false;
        for (int s = 0; s < 16; ++s) steps[size_t(barIdx * 16 + s)].locked = false;

        std::random_device rd;
        rng.seed(rd() ^ unsigned(std::rand()) ^ uint32_t(rng()));
        int deg = currentProgression[size_t(barIdx)];
        int prevTop = getLastActiveTopNote((barIdx + 7) % 8, 53);
        generateBarAlgorithmic(barIdx, deg, scaleType, voicingMode, densityVal, melodicness, variation, percStyle, rng(), prevTop);

        if (wasLocked) toggleBarLock(barIdx);
    }

    void generatePattern(int scaleType, int voicingMode, int densityVal, float melodicness, float variation, int percStyle = 0, bool loopOneBar = false) {
        static const std::vector<std::array<int, 8>> progressions = {
            { 0, 5, 3, 4,   0, 2, 6, 4 },
            { 0, 3, 5, 4,   0, 6, 3, 4 },
            { 0, 0, 5, 3,   0, 4, 6, 0 },
            { 0, 6, 5, 3,   2, 3, 6, 4 },
            { 0, 1, 0, 6,   0, 3, 1, 0 },
            { 5, 6, 0, 2,   5, 3, 4, 0 },
            { 0, 2, 3, 5,   0, 4, 6, 0 },
            { 3, 4, 0, 5,   2, 6, 4, 0 },
            { 0, 4, 3, 5,   0, 6, 3, 4 },
            { 0, 5, 6, 4,   0, 3, 5, 4 },
            { 0, 6, 2, 5,   3, 0, 6, 4 },
            { 0, 3, 5, 6,   4, 2, 6, 0 }
        };

        std::random_device rd;
        rng.seed(rd() ^ unsigned(std::rand()) ^ uint32_t(rng()));
        currentProgression = progressions[size_t(std::uniform_int_distribution<int>(0, int(progressions.size()) - 1)(rng))];
        unsigned int baseSeed = rng();
        int prevTopNote = 53;

        for (int bar = 0; bar < 8; ++bar) {
            if (barLocked[size_t(bar)]) {
                prevTopNote = getLastActiveTopNote(bar, prevTopNote);
                continue;
            }
            unsigned int barSeed = loopOneBar ? baseSeed : (baseSeed ^ (unsigned(bar + 1) * 2654435761u));
            int harmDeg = loopOneBar ? currentProgression[0] : currentProgression[size_t(bar)];
            prevTopNote = generateBarAlgorithmic(bar, harmDeg, scaleType, voicingMode, densityVal, melodicness, variation, percStyle, barSeed, prevTopNote);
        }
    }

    void evolveBar(int barIdx, int scaleType, float melodicness, float variation) {
        if (barIdx < 0 || barIdx >= 8 || barLocked[size_t(barIdx)]) return;
        std::random_device rd;
        rng.seed(rd() ^ uint32_t(rng()) ^ unsigned(barIdx * 997));
        std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
        int prevTop = getLastActiveTopNote((barIdx + 7) % 8, 53);

        // Перестраиваем ритмический рисунок и верхние голоса в незаблокированных шагах
        int activeCount = 0;
        for (int s = 0; s < 16; ++s) {
            int idx = barIdx * 16 + s;
            auto& st = steps[size_t(idx)];
            if (st.locked) { if (st.active) activeCount++; continue; }

            float mutProb = 0.35f + 0.35f * variation;
            if (dist01(rng) < mutProb) {
                bool syncSlot = (s == 2 || s == 5 || s == 6 || s == 7 || s == 10 || s == 11 || s == 13 || s == 14);
                st.active = syncSlot ? (dist01(rng) < 0.55f) : (dist01(rng) < 0.18f);
            }
            if (st.active) {
                activeCount++;
                int jump = std::uniform_int_distribution<int>(-2, 3)(rng);
                int melDeg = st.degree + 3 + jump + int(melodicness * 2.0f);
                prevTop = buildVoiceLedChord(st, scaleType, melDeg, prevTop);
                st.filterMod = std::clamp((dist01(rng) - 0.35f) * 1.35f * std::max(0.3f, variation), -0.85f, 1.05f);
                st.velocity = std::clamp(0.58f + dist01(rng) * 0.42f, 0.45f, 1.0f);
            }
        }
        if (activeCount == 0) {
            int fallback = barIdx * 16 + ((barIdx % 2 == 0) ? 2 : 10);
            if (not steps[size_t(fallback)].locked) {
                steps[size_t(fallback)].active = true;
                steps[size_t(fallback)].velocity = 0.85f;
                buildVoiceLedChord(steps[size_t(fallback)], scaleType, currentProgression[size_t(barIdx)] + 4, prevTop);
            }
        }
    }

    void evolveLoop(int maxSteps, int scaleType, float melodicness, float variation) {
        int numBars = std::clamp(maxSteps / 16, 1, 8);
        for (int b = 0; b < numBars; ++b)
            evolveBar(b, scaleType, melodicness, variation);
    }

    void mutateStep(int stepIdx, int scaleType, float variation) {
        if (stepIdx < 0 || stepIdx >= NUM_STEPS || steps[size_t(stepIdx)].locked) return;
        std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
        static constexpr int dubIntervals[7] = { 0, 2, 3, 4, 6, 7, 9 };
        int melDeg = steps[size_t(stepIdx)].degree + dubIntervals[size_t(std::uniform_int_distribution<int>(0, 6)(rng))];
        steps[size_t(stepIdx)].filterMod = std::clamp((dist01(rng) * 1.4f - 0.5f) * variation, -0.85f, 1.05f);
        steps[size_t(stepIdx)].velocity = std::clamp(0.70f + dist01(rng) * 0.30f, 0.50f, 1.0f);
        int prevTop = getLastActiveTopNote((stepIdx / 16), 53);
        buildVoiceLedChord(steps[size_t(stepIdx)], scaleType, melDeg, prevTop);
    }

    void toggleStepActive(int idx) { if (idx >= 0 && idx < NUM_STEPS) steps[size_t(idx)].active = not steps[size_t(idx)].active; }
    void toggleStepLock(int idx)   { if (idx >= 0 && idx < NUM_STEPS) steps[size_t(idx)].locked = not steps[size_t(idx)].locked; }
    const DubStep& getStep(int idx) const { return steps[size_t(idx)]; }

    std::array<int, 4> getTransposedNotes(int stepIdx, int rootMidi, int transposeSemitones) const {
        const auto& s = steps[size_t(stepIdx)];
        std::array<int, 4> out{};
        int offset = (rootMidi - 36) + transposeSemitones;
        for (int i = 0; i < 4; ++i) out[size_t(i)] = std::clamp(s.notes[size_t(i)] + offset, 24, 62);
        return out;
    }

private:
    std::array<DubStep, NUM_STEPS> steps;
    std::array<bool, 8> barLocked { false, false, false, false, false, false, false, false };
    std::array<int, 8> currentProgression { 0, 5, 3, 4, 0, 2, 6, 4 };
    std::mt19937 rng;

    int getLastActiveTopNote(int barIdx, int fallback) const {
        for (int s = 15; s >= 0; --s) {
            const auto& st = steps[size_t(barIdx * 16 + s)];
            if (st.active) return st.notes[3];
        }
        return fallback;
    }

    int generateBarAlgorithmic(int bar, int harmDeg, int scaleType, int voicingMode, int densityVal,
                               float melodicness, float variation, int percStyle, unsigned int seed, int startTopNote) {
        std::mt19937 localRng(seed);
        std::uniform_real_distribution<float> dist01(0.0f, 1.0f);

        std::array<bool, 16> hitMask{};
        hitMask.fill(false);

        // Каждый бар получает свой полиритмический делитель и свой якорь!
        static constexpr int polyCycles[8] = { 3, 5, 7, 3, 5, 6, 7, 4 };
        int polyCycle = polyCycles[size_t(bar % 8)];
        int polyOffset = (bar + std::uniform_int_distribution<int>(0, 3)(localRng)) % polyCycle;
        int targetHits = std::clamp(2 + (densityVal / 2) + ((bar % 2 == 1) ? 1 : 0), 2, 6);

        // Разные опорные точки для чётных и нечётных баров (Call & Response)
        const int evenAnchors[4] = { 2, 6, 10, 0 };
        const int oddAnchors[4]  = { 3, 7, 11, 14 };
        int anchor = (bar % 2 == 0)
            ? evenAnchors[size_t(std::uniform_int_distribution<int>(0, 3)(localRng))]
            : oddAnchors[size_t(std::uniform_int_distribution<int>(0, 3)(localRng))];
        hitMask[size_t(anchor)] = true;

        int placed = 1;
        for (int iter = 0; iter < 16 && placed < targetHits; ++iter) {
            int s = (iter * 5 + bar * 3) % 16;
            bool isPolyHit = (((s + polyOffset) % polyCycle) == 0);
            bool isSyncopated = (s == 2 || s == 5 || s == 7 || s == 10 || s == 11 || s == 13 || s == 14);
            float prob = isPolyHit ? 0.72f : (isSyncopated ? 0.42f : 0.15f);
            if ((not hitMask[size_t(s)]) && dist01(localRng) < prob) {
                hitMask[size_t(s)] = true;
                placed++;
            }
        }

        // Мелодический контур: уникальный стартовый интервал и направление для каждого бара
        std::array<int, 8> motifDegrees{};
        int curMelDeg = harmDeg + ((bar * 2 + std::uniform_int_distribution<int>(1, 5)(localRng)) % 7);
        int contourDir = ((bar + std::uniform_int_distribution<int>(0, 1)(localRng)) % 2 == 0) ? 1 : -1;
        for (int m = 0; m < 8; ++m) {
            motifDegrees[size_t(m)] = curMelDeg;
            float r = dist01(localRng);
            if (r < melodicness * 0.65f) {
curMelDeg += contourDir * (dist01(localRng) < 0.65f ? 1 : 2);
} else if (r < melodicness * 0.92f) {
contourDir = -contourDir;
curMelDeg += contourDir * 2;
}
curMelDeg = std::clamp(curMelDeg, harmDeg, harmDeg + 10);
}
int motifCursor = 0;
int trackedTop = startTopNote;
int lastHitStep = -10;
for (int s = 0; s < 16; ++s) {
int idx = bar * 16 + s;
if (steps[size_t(idx)].locked) continue;
steps[size_t(idx)].percType = 0;
steps[size_t(idx)].hatType = 0;
steps[size_t(idx)].percSemitone = getScaleSemitone(harmDeg, scaleType);
if (percStyle == 0) {
if (s == 4 || s == 12) steps[size_t(idx)].percType = 1;
if (s % 4 == 2) steps[size_t(idx)].hatType = 1;
if (s == 14 && (bar % 2 == 1)) { steps[size_t(idx)].percType = 2; steps[size_t(idx)].percSemitone += 7; }
} else if (percStyle == 1) {
if (s == 4 || s == 12) steps[size_t(idx)].percType = 1;
if ((s + bar) % 5 == 3) { steps[size_t(idx)].percType = 2; steps[size_t(idx)].percSemitone += 5; }
if (s == 7 || s == 15) { steps[size_t(idx)].percType = 3; steps[size_t(idx)].percSemitone += 12; }
if (s % 4 == 2) steps[size_t(idx)].hatType = 1;
} else if (percStyle == 2) {
if (s == 12) steps[size_t(idx)].percType = 1;
if (s % 3 == 1 && s > 2) { steps[size_t(idx)].percType = 2; steps[size_t(idx)].percSemitone += 7; }
if (s == 2 || s == 10 || (s == 14 && bar % 2 == 1)) steps[size_t(idx)].hatType = 2;
} else {
if (s == 4 && (bar % 2 == 0)) steps[size_t(idx)].percType = 1;
if (s == 12 && (bar % 2 == 1)) steps[size_t(idx)].percType = 1;
if (s == 10 || (s == 15 && bar == 7)) steps[size_t(idx)].hatType = 1;
}
static constexpr int secondHalfMap[7] = { 2, 3, 5, 5, 6, 0, 0 };
int activeHarmDeg = (s < 8) ? harmDeg : secondHalfMap[((harmDeg % 7) + 7) % 7];
bool isHit = hitMask[size_t(s)];
steps[size_t(idx)].active = isHit;
steps[size_t(idx)].degree = activeHarmDeg;
steps[size_t(idx)].chordType = (voicingMode == 3) ? ((bar + motifCursor) % 3) : voicingMode;
int melDeg = motifDegrees[size_t(motifCursor % 8)];
if (isHit) motifCursor++;
int newTop = buildVoiceLedChord(steps[size_t(idx)], scaleType, melDeg, trackedTop);
if (isHit) trackedTop = newTop;
float barArc = std::sin((float(bar) / 8.0f) * 3.14159265f) * 0.40f;
bool isEchoRepeat = isHit && ((s - lastHitStep) <= 3);
float echoAtten = isEchoRepeat ? -0.14f : 0.0f;
if (isHit) lastHitStep = s;
steps[size_t(idx)].velocity = std::clamp(0.75f + barArc * 0.20f + echoAtten + (dist01(localRng) - 0.5f) * variation * 0.22f, 0.45f, 1.0f);
steps[size_t(idx)].filterMod = std::clamp(barArc + echoAtten * 1.6f + (dist01(localRng) - 0.5f) * variation * 0.85f, -0.85f, 1.05f);
}
bool hasAny = false;
for (int s = 0; s < 16; ++s) if (steps[size_t(bar * 16 + s)].active) hasAny = true;
if (not hasAny) {
int idx = bar * 16 + ((bar % 2 == 0) ? 2 : 10);
if (not steps[size_t(idx)].locked) {
steps[size_t(idx)].active = true;
steps[size_t(idx)].velocity = 0.82f;
trackedTop = buildVoiceLedChord(steps[size_t(idx)], scaleType, harmDeg + 4, trackedTop);
}
}
return trackedTop;
}
int getScaleSemitone(int degree, int scaleType) const {
static constexpr int aeolian[7] = { 0, 2, 3, 5, 7, 8, 10 };
static constexpr int dorian[7]  = { 0, 2, 3, 5, 7, 9, 10 };
int oct = degree / 7;
int deg = ((degree % 7) + 7) % 7;
return oct * 12 + (scaleType == 1 ? dorian[deg] : aeolian[deg]);
}
int buildVoiceLedChord(DubStep& s, int scaleType, int melodyScaleDeg, int prevTopNote) {
int baseRoot = 36;
int d = s.degree;
int bass = baseRoot + getScaleSemitone(d, scaleType);
while (bass < 31) bass += 12;
while (bass > 44) bass -= 12;
int rawTop = baseRoot + 12 + getScaleSemitone(melodyScaleDeg, scaleType);
int bestTop = rawTop;
int bestDist = 999;
for (int octShift = -24; octShift <= 24; octShift += 12) {
int cand = rawTop + octShift;
if (cand >= 46 && cand <= 58) {
int dist = std::abs(cand - prevTopNote);
if (dist < bestDist) {
bestDist = dist;
bestTop = cand;
}
}
}
int topNote = std::clamp(bestTop, 46, 58);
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
s.notes = { bass, mid1, mid2, topNote };
return topNote;
}
};
