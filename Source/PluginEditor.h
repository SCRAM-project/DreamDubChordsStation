#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class DreamAcidLookAndFeel : public juce::LookAndFeel_V4 {
public:
    DreamAcidLookAndFeel();
    void setGlowColours(juce::Colour mainGlow, juce::Colour accentGlow) { colMain = mainGlow; colAccent = accentGlow; }
    juce::Label* createSliderTextBox(juce::Slider& slider) override;
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override;
    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          const juce::Slider::SliderStyle style, juce::Slider& slider) override;
private:
    juce::Colour colMain { 0xffffbe0b };
    juce::Colour colAccent { 0xffff5500 };
};

class VuMeterStrip : public juce::Component {
public:
    void setLevels(float lvl, float hold) { level = lvl; peakHold = hold; repaint(); }
    void paint(juce::Graphics& g) override {
        auto b = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff080a0c));
        g.fillRoundedRectangle(b, 2.5f);
        g.setColour(juce::Colour(0xff3b424a));
        g.drawRoundedRectangle(b, 2.5f, 1.0f);

        const int segs = 16;
        const float gap = 1.5f;
        const float segH = (b.getHeight() - float(segs + 1) * gap) / float(segs);
        for (int s = 0; s < segs; ++s) {
            float thresh = float(s + 1) / float(segs);
            float sy = b.getBottom() - float(s + 1) * (segH + gap);
            if (level >= thresh - 0.03f) {
                juce::Colour c = (s >= 13) ? juce::Colour(0xfff03e3e)
                               : (s >= 10 ? juce::Colour(0xfffcc419) : juce::Colour(0xff37b24d));
                g.setColour(c);
            } else {
                g.setColour(juce::Colours::white.withAlpha(0.08f));
            }
            g.fillRect(b.getX() + 1.5f, sy, b.getWidth() - 3.0f, std::max(1.5f, segH));
        }
        if (peakHold > 0.03f) {
            float hy = b.getBottom() - peakHold * (b.getHeight() - 4.0f) - 2.5f;
            g.setColour(juce::Colours::white);
            g.fillRect(b.getX() + 1.0f, hy, b.getWidth() - 2.0f, 2.0f);
        }
    }
private:
    float level = 0.0f, peakHold = 0.0f;
};

class SerumVisualizerPanel : public juce::Component {
public:
    explicit SerumVisualizerPanel(DreamDubChordsProcessor& p) : proc(p) {}
    void setAccentColours(juce::Colour c1, juce::Colour c2) { col1 = c1; col2 = c2; repaint(); }
    void toggle3D() { is3D = !is3D; repaint(); }
    bool getIs3D() const { return is3D; }
    void paint(juce::Graphics& g) override;
private:
    DreamDubChordsProcessor& proc;
    juce::Colour col1 { 0xff00f5d4 }, col2 { 0xfffcc419 };
    bool is3D = true;
};

class SmokeOverlay : public juce::Component {
public:
    SmokeOverlay() {
        setOpaque(false);
        setInterceptsMouseClicks(false, false);
        frameImg = juce::Image(juce::Image::ARGB, W, H, true);
    }

    void tick() {
        t += 0.028f;
        renderTrueSmoke();
        repaint();
    }

    void paint(juce::Graphics& g) override {
        if (frameImg.isValid() && getWidth() > 10 && getHeight() > 10)
            g.drawImage(frameImg, 0, 0, getWidth(), getHeight(), 0, 0, W, H);
    }

private:
    static constexpr int W = 176;
    static constexpr int H = 118;
    juce::Image frameImg;
    float t = 0.0f;

    static inline float hash2(int x, int y) {
        unsigned int n = unsigned(x * 374761393 + y * 668265263);
        n = (n ^ (n >> 13)) * 1274126177u;
        return float((n ^ (n >> 16)) & 0xffffu) / 65535.0f;
    }

    static inline float valueNoise(float x, float y) {
        int ix = int(std::floor(x));
        int iy = int(std::floor(y));
        float fx = x - float(ix);
        float fy = y - float(iy);
        fx = fx * fx * (3.0f - 2.0f * fx);
        fy = fy * fy * (3.0f - 2.0f * fy);
        float a = hash2(ix, iy);
        float b = hash2(ix + 1, iy);
        float c = hash2(ix, iy + 1);
        float d = hash2(ix + 1, iy + 1);
        return (a * (1.0f - fx) + b * fx) * (1.0f - fy) + (c * (1.0f - fx) + d * fx) * fy;
    }

    // Настоящий органический 4-октавный фрактальный шум Перлина (облака дыма без плазма-ячеек!)
    static inline float fbmClouds(float x, float y) {
        float v = 0.0f;
        float amp = 0.52f;
        for (int o = 0; o < 4; ++o) {
            v += amp * valueNoise(x, y);
            // Поворот октавы убирает любые регулярные линии
            float nx = x * 1.62f - y * 1.18f;
            float ny = x * 1.18f + y * 1.62f;
            x = nx; y = ny;
            amp *= 0.50f;
        }
        return v;
    }

    void renderTrueSmoke() {
        juce::Image::BitmapData bmp(frameImg, juce::Image::BitmapData::writeOnly);

        for (int y = 0; y < H; ++y) {
            float ny = float(y) / float(H);
            // Плавное затухание у самого верхнего и нижнего края
            float edgeY = std::sin(std::clamp(ny, 0.0f, 1.0f) * 3.14159265f);
            float vBase = ny * 2.8f + t * 0.55f;

            for (int x = 0; x < W; ++x) {
                float nx = float(x) / float(W);
                float uBase = nx * 3.8f + t * 0.18f;

                // Органическое искривление потока облаков (Domain-Warped fBm)
                float wx = fbmClouds(uBase, vBase);
                float wy = fbmClouds(uBase + 5.2f, vBase + 1.3f - t * 0.25f);
                float cloud = fbmClouds(uBase + 1.85f * wx, vBase + 1.85f * wy);

                // Формируем мягкие, слоистые клубы дыма с чистыми просветами для чтения крутилок
                float smoke = std::clamp((cloud - 0.28f) * 1.75f, 0.0f, 1.0f);
                smoke = smoke * smoke * (3.0f - 2.0f * smoke) * (0.45f + 0.55f * edgeY);

                // Благородный серебристо-сизый оттенок дыма с лёгким тёплым отливом
                uint8_t r = uint8_t(224 + wx * 18.0f);
                uint8_t g = uint8_t(228 + wx * 14.0f);
                uint8_t b = uint8_t(234 + wy * 10.0f);
                // Сбалансированная прозрачность (максимум ~84 из 255), чтобы все ручки и цифры читались на 100%!
                uint8_t a = uint8_t(smoke * 122.0f);

                bmp.setPixelColour(x, y, juce::Colour::fromRGBA(r, g, b, a));
            }
        }
    }
};

class MidiDragButton : public juce::Component {
public:
    explicit MidiDragButton(DreamDubChordsProcessor& p) : proc(p) {}
    void paint(juce::Graphics& g) override {
        auto b = getLocalBounds().toFloat();
        g.setColour(savedFlash ? juce::Colour(0xff00873e) : juce::Colour(0xff2b4c5e));
        g.fillRoundedRectangle(b, 5.0f);
        g.setColour(juce::Colour(0xfffcc419).withAlpha(0.85f));
        g.drawRoundedRectangle(b, 5.0f, 1.2f);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(10.5f).withStyle("Bold"));
        g.drawText(savedFlash ? "SAVED TO MUSIC!" : "EXP MIDI", b, juce::Justification::centred);
    }
    void mouseDown(const juce::MouseEvent& e) override {
        auto f = proc.exportMidiClipToFile();
        if (f.existsAsFile()) {
            juce::SystemClipboard::copyTextToClipboard(f.getFullPathName());
            if (e.mods.isRightButtonDown())
                f.getParentDirectory().startAsProcess();
            savedFlash = true;
            repaint();
        }
    }
private:
    DreamDubChordsProcessor& proc;
    bool savedFlash = false;
};

class StepPad : public juce::Component {
public:
    StepPad(DreamDubChordsProcessor& p, int slotIdx) : proc(p), slotIndex(slotIdx) {}
    void setBaseStep(int base) { baseStep = base; }
    int getGlobalStep() const { return std::clamp(baseStep + slotIndex, 0, DubChordGenerator::NUM_STEPS - 1); }
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
private:
    DreamDubChordsProcessor& proc;
    int slotIndex;
    int baseStep = 0;
};

class DreamDubChordsEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit DreamDubChordsEditor(DreamDubChordsProcessor&);
    ~DreamDubChordsEditor() override { stopTimer(); for (auto* c : getChildren()) c->setLookAndFeel(nullptr); setLookAndFeel(nullptr); }

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void selectBar(int barIdx, bool disableFollow);
    void applySkin(int skinIdx);
    void saveXmlPreset();
    void setupKnob(juce::Slider& s, juce::Label& l, const juce::String& text, bool isAccent = false);
    void handleMixerMuteClick(int chIdx, bool shiftHeld);
    void loadAllAssets();

    DreamDubChordsProcessor& audioProcessor;
    DreamAcidLookAndFeel acidLaf;
    juce::Image leafBgImage, cachedBgImage;
    int currentSkin = 0;
    int lastPlayStep = -2;
    std::array<float, 8> dispPeaks { 0,0,0,0,0,0,0,0 }, holdPeaks { 0,0,0,0,0,0,0,0 };

    std::array<std::unique_ptr<StepPad>, 16> stepPads;
    std::array<juce::TextButton, 8> barButtons;
    juce::ToggleButton autoFollowBtn { "FOLLOW" };
    juce::TextButton lockBarBtn { "LOCK BAR" };
    juce::TextButton genBarBtn { "GEN BAR" };
    int selectedBar = 0;

    juce::ComboBox presetBox, skinBox;
    juce::TextButton saveXmlBtn { "SAVE XML" };
    juce::ToggleButton mpeOutBtn { "MPE OUT" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> mpeOutAtt;
    MidiDragButton midiDragBtn;
    juce::TextButton intPlayBtn { "PLAY" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> intPlayAtt;
    juce::ComboBox syncModeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> syncModeAtt;
    juce::Slider bpmSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bpmAtt;
    juce::TextButton genButton { "GENERATE" };
    juce::TextButton mutateButton { "MUTATE" };

    juce::ComboBox playModeBox, rateBox, seqLenBox, storyModeBox, autoEvolveBox, scaleBox, voicingBox, wtBox, percStyleBox, delaySyncBox;
    using BoxAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SldAtt = juce::AudioProcessorValueTreeState::SliderAttachment;

    std::unique_ptr<BoxAtt> playModeAtt, rateAtt, seqLenAtt, storyModeAtt, autoEvolveAtt, scaleAtt, voicingAtt, wtAtt, percStyleAtt, delaySyncAtt;

    juce::Slider morphSlider, swingSlider, rootSlider, transSlider, percTransSlider, vinylTransSlider, rainSlider, densitySlider, melodicSlider, varSlider, velRndSlider;
    juce::Slider detuneSlider, cutoffSlider, resSlider, envSlider, decaySlider, chorusSlider, satSlider, flgMixSlider, flgRateSlider, delayFbSlider, gainSlider;

    juce::Label morphLbl, swingLbl, rootLbl, transLbl, percTransLbl, vinylTransLbl, rainLbl, densityLbl, melodicLbl, varLbl, velRndLbl;
    juce::Label detuneLbl, cutoffLbl, resLbl, envLbl, decayLbl, chorusLbl, satLbl, flgMixLbl, flgRateLbl, delayFbLbl, gainLbl;

    std::unique_ptr<SldAtt> morphAtt, swingAtt, rootAtt, transAtt, percTransAtt, vinylTransAtt, rainAtt, densityAtt, melodicAtt, varAtt, velRndAtt;
    std::unique_ptr<SldAtt> detuneAtt, cutoffAtt, resAtt, envAtt, decayAtt, chorusAtt, satAtt, flgMixAtt, flgRateAtt, delayFbAtt, gainAtt;

    std::array<juce::Slider, 8> chFaders;
    std::array<VuMeterStrip, 8> vuMeters;
    std::array<juce::TextButton, 8> chMuteBtns;
    std::array<juce::Label, 8> chLabels;
    std::array<std::unique_ptr<SldAtt>, 8> chFaderAtts;

    SerumVisualizerPanel serumPanel;
    SmokeOverlay smokeOverlay;
    juce::TextButton wtViewBtn { "3D / 2D" };
    juce::ComboBox wtLimitBox;
    std::unique_ptr<BoxAtt> wtLimitAtt;

    std::array<juce::Slider, 8> eqSliders;
    std::array<std::unique_ptr<SldAtt>, 8> eqAtts;

    std::array<juce::ComboBox, 3> lfoShapeBox, lfoRateBox, lfoTargetBox;
    std::array<juce::Slider, 3> lfoDepthSlider;
    std::array<std::unique_ptr<BoxAtt>, 3> lfoShapeAtt, lfoRateAtt, lfoTargetAtt;
    std::array<std::unique_ptr<SldAtt>, 3> lfoDepthAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DreamDubChordsEditor)
};
