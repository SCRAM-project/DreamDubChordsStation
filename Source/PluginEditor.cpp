#include "PluginEditor.h"
#include "BgLeafData.h"

struct SkinTheme {
    const char* name;
    uint32_t bgMain, cardBg, cardBorder, labelNormal, labelAccent, secTitle1, secTitle2, boxBg, boxText, boxOutline;
};

static const SkinTheme kSkins[12] = {
    { "RASTA ROOTS", 0xff12100d, 0xff191511, 0xfffcc419, 0xfff8f9fa, 0xfffcc419, 0xfffcc419, 0xff37b24d, 0xff14120f, 0xfffcc419, 0xff37b24d },
    { "DARK",        0xff141518, 0xff191a1f, 0xff32353f, 0xffd4d6dc, 0xffff7733, 0xffff7733, 0xff4ea8de, 0xff14161b, 0xfff2f4f8, 0xff2e323c },
    { "AMIGA",       0xff8e9199, 0xffa6a9b0, 0xfff2f4f8, 0xff0b0d12, 0xff8c1d00, 0xff10141c, 0xff003388, 0xff0b0d10, 0xff39ff14, 0xff363940 },
    { "RUS",         0xff141518, 0xffffffff, 0xff7d8594, 0xff05070b, 0xff05070b, 0xffffd166, 0xffffffff, 0xffffffff, 0xff080a0f, 0xff141820 },
    { "303 SILVER",  0xffb8bcc4, 0xffcfd3db, 0xff4a4f59, 0xff111318, 0xffb33600, 0xffb33600, 0xff1c3d6e, 0xff111317, 0xffffb000, 0xff3a3f4a },
    { "ACID UV",     0xff0e081c, 0xff170d2e, 0xff6b21a8, 0xffe9d5ff, 0xff00ff9c, 0xff00ff9c, 0xffff2a85, 0xff090514, 0xff00ff9c, 0xff7e22ce },
    { "SOVIET",      0xff1d221c, 0xff282f26, 0xff5a6656, 0xffd2dec8, 0xffffaa2b, 0xff5cff6a, 0xffffaa2b, 0xff0a120a, 0xff5cff6a, 0xff3f4d3b },
    { "CYBER 2077",  0xff0b0c10, 0xff13151c, 0xfffcee09, 0xffe2e8f0, 0xfffcee09, 0xfffcee09, 0xff00f0ff, 0xff090a0e, 0xfffcee09, 0xff00f0ff },
    { "TR-909",      0xffc2bdb0, 0xffdad5c8, 0xff5c584f, 0xff1a1917, 0xffd94e00, 0xffd94e00, 0xff8f1d1d, 0xff1c1b18, 0xffff7722, 0xff4a463f },
    { "MS-DOS",      0xff000066, 0xff000084, 0xff00aaaa, 0xff55ffff, 0xffffff55, 0xffffff55, 0xff55ffff, 0xff000044, 0xffffff55, 0xff00aaaa },
    { "GAMEBOY",     0xff6b8c10, 0xff8bac0f, 0xff0f380f, 0xff0f380f, 0xff306230, 0xff0f380f, 0xff0f380f, 0xff0f380f, 0xff9bbc0f, 0xff306230 },
    { "SYNTHWAVE",   0xff120724, 0xff1d0c38, 0xffff2a85, 0xfffce7f3, 0xff00f5d4, 0xffff2a85, 0xff00f5d4, 0xff0c041a, 0xff00f5d4, 0xffff2a85 }
};

DreamAcidLookAndFeel::DreamAcidLookAndFeel() {
    setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffe6e6e6));
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff4c5260));
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff141416));
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff141518));
    setColour(juce::ComboBox::textColourId, juce::Colour(0xffe6e6e6));
    setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff3e414a));
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff18191d));
    setColour(juce::PopupMenu::textColourId, juce::Colour(0xffe6e6e6));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xffff5500));
}

juce::Label* DreamAcidLookAndFeel::createSliderTextBox(juce::Slider& slider) {
    auto* l = juce::LookAndFeel_V4::createSliderTextBox(slider);
    l->setFont(juce::FontOptions(12.0f).withStyle("Bold"));
    return l;
}

void DreamAcidLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float minSliderPos, float maxSliderPos,
                                            const juce::Slider::SliderStyle style, juce::Slider& slider) {
    if (style == juce::Slider::LinearHorizontal && slider.getProperties().getWithDefault("isMicrotonicMorph", false)) {
        auto b = juce::Rectangle<float>(float(x), float(y), float(width), float(height)).reduced(2.0f, 3.0f);
        g.setColour(juce::Colour(0xff0b0d10));
        g.fillRoundedRectangle(b, 5.0f);
        g.setColour(colAccent.withAlpha(0.55f));
        g.drawRoundedRectangle(b, 5.0f, 1.2f);

        for (int i = 1; i < 16; ++i) {
            float tx = b.getX() + (b.getWidth() * float(i)) / 16.0f;
            g.setColour(juce::Colours::white.withAlpha(i == 8 ? 0.55f : 0.22f));
            g.drawLine(tx, b.getY() + 3.0f, tx, b.getBottom() - 3.0f, i == 8 ? 1.5f : 1.0f);
        }

        float fillW = std::max(0.0f, sliderPos - b.getX());
        g.setColour(colAccent.withAlpha(0.38f));
        g.fillRoundedRectangle(b.getX() + 1.0f, b.getY() + 1.0f, fillW, b.getHeight() - 2.0f, 4.0f);

        float thumbW = 24.0f;
        float tx = std::clamp(sliderPos - thumbW * 0.5f, b.getX() + 2.0f, b.getRight() - thumbW - 2.0f);
        auto thumbRect = juce::Rectangle<float>(tx, b.getY() + 1.5f, thumbW, b.getHeight() - 3.0f);
        juce::ColourGradient tg(juce::Colour(0xff68707d), tx, thumbRect.getY(),
                                juce::Colour(0xff1c1f24), tx, thumbRect.getBottom(), false);
        g.setGradientFill(tg);
        g.fillRoundedRectangle(thumbRect, 4.0f);
        g.setColour(juce::Colours::white.withAlpha(0.45f));
        g.drawRoundedRectangle(thumbRect, 4.0f, 1.0f);
        g.setColour(colAccent);
        g.fillRect(thumbRect.getCentreX() - 1.5f, thumbRect.getY() + 3.0f, 3.0f, thumbRect.getHeight() - 6.0f);
        return;
    }
    juce::LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
}

void DreamAcidLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider& slider) {
    const auto bounds = juce::Rectangle<float>(float(x), float(y), float(width), float(height)).reduced(2.0f);
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const bool isAccent = slider.getProperties().getWithDefault("isAccent", false);
    const juce::Colour glowCol = isAccent ? colAccent : colMain;

    const float tickOuter = radius * 0.99f;
    for (int i = 0; i <= 20; ++i) {
        const float t = float(i) / 20.0f;
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const bool isMajor = (i % 5 == 0);
        const bool isActive = (t <= sliderPos + 0.002f);

        const float tickInner = isMajor ? (radius * 0.84f) : (radius * 0.90f);
        const float x1 = centre.x + std::sin(a) * tickInner;
        const float y1 = centre.y - std::cos(a) * tickInner;
        const float x2 = centre.x + std::sin(a) * tickOuter;
        const float y2 = centre.y - std::cos(a) * tickOuter;

        g.setColour(isActive ? glowCol.withAlpha(isMajor ? 1.0f : 0.85f)
                             : (isMajor ? juce::Colour(0xff9298a7) : juce::Colour(0xff525663)));
        g.drawLine(x1, y1, x2, y2, isMajor ? 1.9f : 1.0f);
    }

    const float wellR = radius * 0.79f;
    g.setColour(juce::Colour(0xff090a0c));
    g.fillEllipse(centre.x - wellR, centre.y - wellR, wellR * 2.0f, wellR * 2.0f);
    g.setColour(juce::Colour(0xff2c303a));
    g.drawEllipse(centre.x - wellR, centre.y - wellR, wellR * 2.0f, wellR * 2.0f, 1.0f);

    const float arcR = radius * 0.76f;
    juce::Path activePath;
    activePath.addCentredArc(centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, angle, true);
    g.setColour(glowCol.withAlpha(0.32f));
    g.strokePath(activePath, juce::PathStrokeType(4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(glowCol);
    g.strokePath(activePath, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float knobR = radius * 0.66f;
    for (int sh = 4; sh >= 1; --sh) {
        const float off = float(sh) * 1.35f;
        g.setColour(juce::Colours::black.withAlpha(0.22f));
        g.fillEllipse(centre.x - knobR + off * 0.7f, centre.y - knobR + off, knobR * 2.02f, knobR * 2.02f);
    }

    juce::ColourGradient skirtGrad(juce::Colour(0xff6c7280), centre.x - knobR * 0.5f, centre.y - knobR * 0.9f,
                                   juce::Colour(0xff101114), centre.x + knobR * 0.5f, centre.y + knobR * 0.9f, false);
    g.setGradientFill(skirtGrad);
    g.fillEllipse(centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);

    const float knurlIn = knobR * 0.76f;
    const float knurlOut = knobR * 0.98f;
    for (int k = 0; k < 32; ++k) {
        const float ka = angle + (float(k) / 32.0f) * 6.283185f;
        const float kx1 = centre.x + std::sin(ka) * knurlIn;
        const float ky1 = centre.y - std::cos(ka) * knurlIn;
        const float kx2 = centre.x + std::sin(ka) * knurlOut;
        const float ky2 = centre.y - std::cos(ka) * knurlOut;
        const float shine = 0.5f - 0.5f * std::cos(ka - 0.6f);
        g.setColour(juce::Colours::white.withAlpha(0.04f + shine * 0.22f));
        g.drawLine(kx1, ky1, kx2, ky2, 1.1f);
    }

    g.setColour(juce::Colours::white.withAlpha(0.32f));
    g.drawEllipse(centre.x - knobR + 0.5f, centre.y - knobR + 0.5f, (knobR - 0.5f) * 2.0f, (knobR - 0.5f) * 2.0f, 1.0f);

    const float capR = knobR * 0.72f;
    juce::ColourGradient capGrad(juce::Colour(0xff3c404b), centre.x - capR * 0.45f, centre.y - capR * 0.45f,
                                 juce::Colour(0xff121317), centre.x + capR * 0.85f, centre.y + capR * 0.85f, true);
    g.setGradientFill(capGrad);
    g.fillEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);

    g.setColour(juce::Colour(0xff08090b));
    g.drawEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.4f);
    g.setColour(juce::Colours::white.withAlpha(0.18f));
    g.drawEllipse(centre.x - capR + 1.2f, centre.y - capR + 1.2f, (capR - 1.2f) * 2.0f, (capR - 1.2f) * 2.0f, 0.9f);

    juce::Path pointer;
    const float ptrLen = knobR * 0.84f;
    const float ptrW = 2.8f;
    pointer.addRoundedRectangle(-ptrW * 0.5f, -knobR * 0.95f, ptrW, ptrLen, 1.3f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
g.setColour(glowCol.withAlpha(0.65f));
g.strokePath(pointer, juce::PathStrokeType(2.8f));
g.setColour(juce::Colours::white);
g.fillPath(pointer);
g.setColour(juce::Colour(0xff0b0c0e));
g.fillEllipse(centre.x - 2.4f, centre.y - 2.4f, 4.8f, 4.8f);
}
void SerumVisualizerPanel::paint(juce::Graphics& g) {
    auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff0b0d11).withAlpha(0.93f));
    g.fillRoundedRectangle(b, 8.0f);
    g.setColour(col1.withAlpha(0.55f));
    g.drawRoundedRectangle(b, 8.0f, 1.2f);

    float pad = 7.0f;
    float innerW = b.getWidth() - pad * 2.0f;
    float eqH  = b.getHeight() * 0.30f;
    float wtH  = b.getHeight() * 0.36f;
    float lfoH = b.getHeight() - eqH - wtH - pad * 4.0f;

    // 1. ВЕРХНИЙ БЛОК: 8-BAND DUB MASTER EQ С НАПРАВЛЯЮЩИМИ РЕЛЬСАМИ И КРИВОЙ АЧХ
    auto eqBox = juce::Rectangle<float>(b.getX() + pad, b.getY() + pad, innerW, eqH);
    g.setColour(juce::Colour(0xff06080b));
    g.fillRoundedRectangle(eqBox, 6.0f);
    g.setColour(col2.withAlpha(0.45f));
    g.drawRoundedRectangle(eqBox, 6.0f, 1.0f);

    g.setColour(juce::Colours::white.withAlpha(0.18f));
    float zeroY = eqBox.getY() + eqBox.getHeight() * 0.43f;
    g.drawLine(eqBox.getX(), zeroY, eqBox.getRight(), zeroY, 1.0f);

    static const char* freqLabels[8] = { "60", "120", "250", "500", "1k", "2.5k", "6k", "12k" };
    std::array<juce::Point<float>, 8> pts;
    float bandW = eqBox.getWidth() / 8.0f;

    for (int i = 0; i < 8; ++i) {
        auto* pEq = proc.apvts.getRawParameterValue("eqBand" + juce::String(i));
        float db = pEq ? pEq->load() : 0.0f;
        float norm = std::clamp((db + 24.0f) / 42.0f, 0.0f, 1.0f);
        float px = eqBox.getX() + bandW * (float(i) + 0.5f);
        float py = eqBox.getBottom() - 12.0f - norm * (eqBox.getHeight() - 18.0f);
        pts[size_t(i)] = { px, py };

        // Направляющий паз (рельса) для каждого ползунка EQ
        float railTop = eqBox.getY() + 14.0f;
        float railBot = eqBox.getBottom() - 13.0f;
        g.setColour(juce::Colour(0xff181c22));
        g.fillRoundedRectangle(px - 3.0f, railTop, 6.0f, railBot - railTop, 3.0f);
        g.setColour(juce::Colours::white.withAlpha(0.28f));
        g.drawRoundedRectangle(px - 3.0f, railTop, 6.0f, railBot - railTop, 3.0f, 1.0f);

        // Заливка от 0 dB до ползунка
        float barY1 = std::min(zeroY, py);
        float barY2 = std::max(zeroY, py);
        g.setColour(juce::Colour(0xff39ff14).withAlpha(0.75f));
        g.fillRect(px - 1.5f, barY1, 3.0f, std::max(1.5f, barY2 - barY1));

        g.setColour(juce::Colours::white.withAlpha(0.80f));
        g.setFont(juce::FontOptions(9.0f).withStyle("Bold"));
        g.drawText(freqLabels[i], int(eqBox.getX() + bandW * float(i)), int(eqBox.getBottom()) - 12, int(bandW), 11, juce::Justification::centred);
    }

    juce::Path eqCurve;
    eqCurve.startNewSubPath(eqBox.getX(), pts[0].y);
    for (int i = 0; i < 8; ++i) {
        if (i == 0) eqCurve.lineTo(pts[0]);
        else {
            float midX = (pts[size_t(i - 1)].x + pts[size_t(i)].x) * 0.5f;
            eqCurve.cubicTo(midX, pts[size_t(i - 1)].y, midX, pts[size_t(i)].y, pts[size_t(i)].x, pts[size_t(i)].y);
        }
    }
    eqCurve.lineTo(eqBox.getRight(), pts[7].y);

    juce::Path eqFill = eqCurve;
    eqFill.lineTo(eqBox.getRight(), zeroY);
    eqFill.lineTo(eqBox.getX(), zeroY);
    eqFill.closeSubPath();
    g.setColour(juce::Colour(0xff39ff14).withAlpha(0.16f));
    g.fillPath(eqFill);

    g.setColour(col2);
    g.strokePath(eqCurve, juce::PathStrokeType(1.8f));

    for (int i = 0; i < 8; ++i) {
        g.setColour(juce::Colours::white);
        g.fillEllipse(pts[size_t(i)].x - 3.0f, pts[size_t(i)].y - 3.0f, 6.0f, 6.0f);
    }

    g.setColour(col2.withAlpha(0.9f));
    g.setFont(juce::FontOptions(9.5f).withStyle("Bold"));
    g.drawText("8-BAND DUB EQ (MODULATABLE)", int(eqBox.getX()) + 6, int(eqBox.getY()) + 2, 180, 12, juce::Justification::left);

    // 2. СРЕДНИЙ БЛОК: ЯРКО-ЗЕЛЁНАЯ ВОЛНА НА ЖЁЛТОМ 3D-ФОНЕ (OSC A & OSC B)
    float wtTop = eqBox.getBottom() + pad;
    float wtSingleW = (innerW - 6.0f) * 0.5f;
    static const char* wtNames[7] = { "HEAVENCHORD", "GIRIU DVASIOS", "BASICNOISE", "DIVE CRAFT", "SPLNCH TAPE", "JUNO-106", "RAW HYBRID" };
    juce::Colour yellow3D(0xfffcc419);
    juce::Colour greenWave(0xff39ff14);

    for (int wIdx = 0; wIdx < 2; ++wIdx) {
        auto wtBox = juce::Rectangle<float>(b.getX() + pad + float(wIdx) * (wtSingleW + 6.0f), wtTop, wtSingleW, wtH);
        g.setColour(juce::Colour(0xff06080b));
        g.fillRoundedRectangle(wtBox, 6.0f);
        g.setColour(yellow3D.withAlpha(0.45f));
        g.drawRoundedRectangle(wtBox, 6.0f, 1.0f);

        int activeWt = (wIdx == 0) ? proc.getActiveWtIndex() : proc.getActiveWtIndex2();
        float wtMorph = proc.getActiveWtMorph();

        g.setColour(greenWave);
        g.setFont(juce::FontOptions(9.5f).withStyle("Bold"));
        juce::String title = (wIdx == 0 ? "OSC A: " : "OSC B: ") + juce::String(wtNames[std::clamp(activeWt, 0, 6)]);
        g.drawText(title, int(wtBox.getX()) + 6, int(wtBox.getY()) + 2, int(wtBox.getWidth()) - (wIdx == 1 ? 62 : 10), 13, juce::Justification::left);

        int layers = is3D ? 11 : 1;
        int activeLayer = int(wtMorph * float(layers - 1));
        int samples = 52;

        for (int l = layers - 1; l >= 0; --l) {
            float depthNorm = is3D ? (float(l) / float(layers - 1)) : 0.0f;
            float xShift = depthNorm * 16.0f;
            float yShift = -depthNorm * 12.0f;
            float wAvail = wtBox.getWidth() - (is3D ? 24.0f : 12.0f);
            float baseX = wtBox.getX() + 6.0f + xShift;
            float baseY = wtBox.getCentreY() + (is3D ? 8.0f : 0.0f) + yShift;
            float amp = wtBox.getHeight() * (is3D ? 0.22f : 0.34f);

            int layerWt = (activeWt + (l / 3)) % 7;
            juce::Path wave;
            for (int s = 0; s <= samples; ++s) {
                float nx = float(s) / float(samples);
                float yVal = proc.getWavetablePoint(activeWt, nx) * (1.0f - depthNorm) + proc.getWavetablePoint(layerWt, nx) * depthNorm;
                float px = baseX + nx * wAvail;
                float py = baseY - yVal * amp;
                if (s == 0) wave.startNewSubPath(px, py);
                else wave.lineTo(px, py);
            }

            if ((!is3D) || (l == 0)) {
                g.setColour(greenWave.withAlpha(0.35f));
                g.strokePath(wave, juce::PathStrokeType(4.0f));
                g.setColour(greenWave);
                g.strokePath(wave, juce::PathStrokeType(2.0f));
            } else if (is3D && (l == activeLayer)) {
                g.setColour(juce::Colour(0xff69db7c));
                g.strokePath(wave, juce::PathStrokeType(1.5f));
            } else {
                g.setColour(yellow3D.withAlpha(0.65f * (1.0f - depthNorm * 0.42f)));
                g.strokePath(wave, juce::PathStrokeType(1.25f));
            }
        }
    }

    // 3. НИЖНИЙ СУЖЕННЫЙ БЛОК: ТРИ КОМПАКТНЫХ LFO 1, LFO 2, LFO 3
    float lfoTop = wtTop + wtH + pad;
    float lfoW = (innerW - 8.0f) / 3.0f;
    const juce::Colour lfoCols[3] = { col1, col2, juce::Colour(0xffff5500) };

    for (int l = 0; l < 3; ++l) {
        auto lb = juce::Rectangle<float>(b.getX() + pad + float(l) * (lfoW + 4.0f), lfoTop, lfoW, lfoH);
        juce::Colour lCol = lfoCols[l];
        g.setColour(juce::Colour(0xff07090c));
        g.fillRoundedRectangle(lb, 5.0f);
        g.setColour(lCol.withAlpha(0.45f));
        g.drawRoundedRectangle(lb, 5.0f, 1.0f);

        auto scope = lb.reduced(4.0f, 3.0f);
        scope.setHeight(lb.getHeight() * 0.44f);

        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.drawLine(scope.getX(), scope.getCentreY(), scope.getRight(), scope.getCentreY(), 1.0f);

        auto* pSh = proc.apvts.getRawParameterValue("lfo" + juce::String(l + 1) + "Shape");
        int shape = pSh ? int(pSh->load()) : 0;
        float phase = proc.getLfoPhase(l);

        juce::Path lfoPath;
        const int pts = 36;
        for (int i = 0; i <= pts; ++i) {
            float nx = float(i) / float(pts);
            float val = DubSynthEngine::evalLfoShape(shape, nx);
            float px = scope.getX() + nx * scope.getWidth();
            float py = scope.getCentreY() - val * (scope.getHeight() * 0.42f);
            if (i == 0) lfoPath.startNewSubPath(px, py);
            else lfoPath.lineTo(px, py);
        }
        g.setColour(lCol);
        g.strokePath(lfoPath, juce::PathStrokeType(1.4f));

        float curY = scope.getCentreY() - DubSynthEngine::evalLfoShape(shape, phase) * (scope.getHeight() * 0.42f);
        float curX = scope.getX() + phase * scope.getWidth();
        g.setColour(juce::Colours::white);
        g.fillEllipse(curX - 2.2f, curY - 2.2f, 4.4f, 4.4f);

        g.setColour(juce::Colours::white.withAlpha(0.88f));
        g.setFont(juce::FontOptions(9.0f).withStyle("Bold"));
        g.drawText("LFO " + juce::String(l + 1), int(scope.getX()) + 2, int(scope.getY()), 40, 11, juce::Justification::left);
    }
}

void StepPad::paint(juce::Graphics& g) {
int gStep = getGlobalStep();
const auto& st = proc.generator.getStep(gStep);
bool isPlayingStep = (proc.currentStep.load() == gStep);
auto bounds = getLocalBounds().toFloat().reduced(2.0f);
juce::Colour bg = st.active ? juce::Colour(0xff236b32).withAlpha(0.92f) : juce::Colour(0xff14171a).withAlpha(0.90f);
if (isPlayingStep) bg = st.active ? juce::Colour(0xfffcc419) : juce::Colour(0xff3b424c);
g.setColour(bg);
g.fillRoundedRectangle(bounds, 5.0f);
if (st.percType > 0) {
g.setColour(juce::Colour(0xfff03e3e));
g.fillRect(bounds.getX() + 5.0f, bounds.getBottom() - 4.0f, bounds.getWidth() - 10.0f, 2.5f);
}
g.setColour(st.locked ? juce::Colour(0xfffcc419) : juce::Colour(0xff495057));
g.drawRoundedRectangle(bounds, 5.0f, st.locked ? 2.0f : 1.0f);
g.setColour(isPlayingStep && st.active ? juce::Colours::black : juce::Colours::white);
g.setFont(juce::FontOptions(11.0f).withStyle("Bold"));
juce::String txt = juce::String(gStep + 1);
if (st.locked) txt += "L";
g.drawText(txt, bounds, juce::Justification::centred);
}
void StepPad::mouseDown(const juce::MouseEvent& e) {
int gStep = getGlobalStep();
if (e.mods.isRightButtonDown()) proc.generator.toggleStepLock(gStep);
else proc.generator.toggleStepActive(gStep);
repaint();
}
DreamDubChordsEditor::DreamDubChordsEditor(DreamDubChordsProcessor& p)
: AudioProcessorEditor(&p), audioProcessor(p), serumPanel(p), midiDragBtn(p) {
loadAllAssets();
setLookAndFeel(&acidLaf);
for (int i = 0; i < audioProcessor.getNumPrograms(); ++i)
presetBox.addItem(audioProcessor.getProgramName(i), i + 1);
presetBox.setSelectedId(audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
presetBox.onChange = [this] {
int idx = presetBox.getSelectedId() - 1;
if (idx >= 0) { audioProcessor.loadFactoryPreset(idx); repaint(); }
};
addAndMakeVisible(presetBox);
for (int i = 0; i < 12; ++i)
skinBox.addItem(juce::String("SKIN: ") + kSkins[i].name, i + 1);
skinBox.setSelectedId(1, juce::dontSendNotification);
skinBox.onChange = [this] { applySkin(skinBox.getSelectedId() - 1); };
addAndMakeVisible(skinBox);
addAndMakeVisible(saveXmlBtn);
    addAndMakeVisible(mpeOutBtn);
    mpeOutAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "mpeOut", mpeOutBtn);
    addAndMakeVisible(midiDragBtn);
saveXmlBtn.onClick = [this] { saveXmlPreset(); };
intPlayBtn.setClickingTogglesState(true);
    addAndMakeVisible(intPlayBtn);
    intPlayAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "intPlay", intPlayBtn);
    if (auto* sp = dynamic_cast<juce::AudioParameterChoice*>(audioProcessor.apvts.getParameter("syncMode")))
        syncModeBox.addItemList(sp->choices, 1);
    addAndMakeVisible(syncModeBox);
    syncModeAtt = std::make_unique<BoxAtt>(audioProcessor.apvts, "syncMode", syncModeBox);
    bpmSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    bpmSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 22);
    bpmSlider.setTextValueSuffix(" BPM");
    addAndMakeVisible(bpmSlider);
    bpmAtt = std::make_unique<SldAtt>(audioProcessor.apvts, "bpm", bpmSlider);
    addAndMakeVisible(genButton);
genButton.onClick = [this] { audioProcessor.triggerGenerate(); repaint(); };
addAndMakeVisible(mutateButton);
mutateButton.onClick = [this] { audioProcessor.triggerMutate(); repaint(); };
for (size_t b = 0; b < 8; ++b) {
barButtons[b].setButtonText("BAR " + juce::String(int(b) + 1));
barButtons[b].onClick = [this, b] { selectBar(int(b), true); };
addAndMakeVisible(barButtons[b]);
}
autoFollowBtn.setToggleState(true, juce::dontSendNotification);
addAndMakeVisible(autoFollowBtn);
addAndMakeVisible(lockBarBtn);
lockBarBtn.onClick = [this] {
audioProcessor.generator.toggleBarLock(selectedBar);
selectBar(selectedBar, false);
};
addAndMakeVisible(genBarBtn);
genBarBtn.onClick = [this] {
audioProcessor.triggerGenerateBar(selectedBar);
for (size_t i = 0; i < 16; ++i) if (stepPads[i]) stepPads[i]->repaint();
};
auto initBox = [this](juce::ComboBox& box, const juce::String& paramId, std::unique_ptr<BoxAtt>& att) {
if (auto* param = dynamic_cast<juce::AudioParameterChoice*>(audioProcessor.apvts.getParameter(paramId)))
box.addItemList(param->choices, 1);
addAndMakeVisible(box);
att = std::make_unique<BoxAtt>(audioProcessor.apvts, paramId, box);
};
initBox(playModeBox, "playMode", playModeAtt);
initBox(rateBox, "chordRate", rateAtt);
initBox(seqLenBox, "seqLen", seqLenAtt);
initBox(storyModeBox, "storyMode", storyModeAtt); initBox(autoEvolveBox, "autoEvolve", autoEvolveAtt);
initBox(scaleBox, "scale", scaleAtt);
initBox(voicingBox, "voicing", voicingAtt);
initBox(wtBox, "wtBank", wtAtt);
initBox(wtLimitBox, "wtLimit", wtLimitAtt);
initBox(percStyleBox, "percStyle", percStyleAtt);
initBox(delaySyncBox, "delaySync", delaySyncAtt);
auto bindKnob = [this](juce::Slider& s, juce::Label& l, const juce::String& name, const juce::String& id, std::unique_ptr<SldAtt>& att, bool isAcc = false) {
setupKnob(s, l, name, isAcc);
att = std::make_unique<SldAtt>(audioProcessor.apvts, id, s);
};
morphSlider.setSliderStyle(juce::Slider::LinearHorizontal);
morphSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 48, 20);
morphSlider.getProperties().set("isMicrotonicMorph", true);
addAndMakeVisible(morphSlider);
morphAtt = std::make_unique<SldAtt>(audioProcessor.apvts, "morph", morphSlider);
morphLbl.setText("MORPH (A <-> B)", juce::dontSendNotification);
morphLbl.setJustificationType(juce::Justification::centred);
morphLbl.setFont(juce::FontOptions(11.0f).withStyle("Bold"));
addAndMakeVisible(morphLbl);
bindKnob(rootSlider, rootLbl, "ROOT (C2)", "rootNote", rootAtt, false);
bindKnob(transSlider, transLbl, "CHORD TUNE", "transpose", transAtt, false);
bindKnob(percTransSlider, percTransLbl, "PERC TUNE", "percTrans", percTransAtt, true);
bindKnob(vinylTransSlider, vinylTransLbl, "VINYL PITCH", "vinylTrans", vinylTransAtt, false);
bindKnob(rainSlider, rainLbl, "RAIN / HISS", "rainStorm", rainAtt, false);
bindKnob(densitySlider, densityLbl, "SPACE/DENS", "density", densityAtt, false);
bindKnob(melodicSlider, melodicLbl, "MELODIC", "melodic", melodicAtt, false);
bindKnob(varSlider, varLbl, "DRIFT", "variation", varAtt, false);
    bindKnob(velRndSlider, velRndLbl, "VEL RND", "velRnd", velRndAtt, true);
bindKnob(swingSlider, swingLbl, "SWING", "swing", swingAtt, false);
bindKnob(detuneSlider, detuneLbl, "DETUNE", "detune", detuneAtt, false);
bindKnob(cutoffSlider, cutoffLbl, "CUTOFF", "cutoff", cutoffAtt, true);
bindKnob(resSlider, resLbl, "RESO", "resonance", resAtt, true);
bindKnob(envSlider, envLbl, "PLUCK ENV", "envAmt", envAtt, true);
bindKnob(decaySlider, decayLbl, "DECAY", "decay", decayAtt, false);
bindKnob(chorusSlider, chorusLbl, "CHORUS", "chorus", chorusAtt, false);
    bindKnob(satSlider, satLbl, "SATURATE", "chordSat", satAtt, true);
    bindKnob(flgMixSlider, flgMixLbl, "FLANGER", "flangerMix", flgMixAtt, false);
    bindKnob(flgRateSlider, flgRateLbl, "FLG RATE", "flangerRate", flgRateAtt, false);
bindKnob(delayFbSlider, delayFbLbl, "DUB FB", "delayFb", delayFbAtt, true);
bindKnob(gainSlider, gainLbl, "MASTER", "gain", gainAtt, false);
const char* chNames[8] = { "1 CHRD", "2 SUB", "3 RAIN", "4 VINYL", "5 PERC", "6 HATS", "7 DEL", "8 REV" };
for (size_t i = 0; i < 8; ++i) {
chFaders[i].setSliderStyle(juce::Slider::LinearVertical);
chFaders[i].setTextBoxStyle(juce::Slider::TextBoxBelow, false, 44, 16);
addAndMakeVisible(chFaders[i]);
addAndMakeVisible(vuMeters[i]);
chFaderAtts[i] = std::make_unique<SldAtt>(audioProcessor.apvts, "chGain" + juce::String(int(i)), chFaders[i]);
chMuteBtns[i].setButtonText("ON");
chMuteBtns[i].onClick = [this, i] {
handleMixerMuteClick(int(i), juce::ModifierKeys::getCurrentModifiers().isShiftDown());
};
addAndMakeVisible(chMuteBtns[i]);
chLabels[i].setText(chNames[i], juce::dontSendNotification);
chLabels[i].setJustificationType(juce::Justification::centred);
chLabels[i].setFont(juce::FontOptions(10.5f).withStyle("Bold"));
addAndMakeVisible(chLabels[i]);
}
addAndMakeVisible(serumPanel);
    addAndMakeVisible(smokeOverlay);
addAndMakeVisible(wtViewBtn);
wtViewBtn.onClick = [this] { serumPanel.toggle3D(); };
for (size_t b = 0; b < 8; ++b) {
eqSliders[b].setSliderStyle(juce::Slider::LinearVertical);
eqSliders[b].setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
eqSliders[b].setColour(juce::Slider::trackColourId, juce::Colours::transparentBlack);
eqSliders[b].setColour(juce::Slider::backgroundColourId, juce::Colours::transparentBlack);
eqSliders[b].setColour(juce::Slider::thumbColourId, juce::Colour(0xfffcc419).withAlpha(0.85f));
addAndMakeVisible(eqSliders[b]);
eqAtts[b] = std::make_unique<SldAtt>(audioProcessor.apvts, "eqBand" + juce::String(int(b)), eqSliders[b]);

}
for (size_t l = 0; l < 3; ++l) {
juce::String pfx = "lfo" + juce::String(int(l) + 1);
initBox(lfoShapeBox[l], pfx + "Shape", lfoShapeAtt[l]);
initBox(lfoRateBox[l], pfx + "Rate", lfoRateAtt[l]);
initBox(lfoTargetBox[l], pfx + "Target", lfoTargetAtt[l]);
lfoDepthSlider[l].setSliderStyle(juce::Slider::LinearHorizontal);
lfoDepthSlider[l].setTextBoxStyle(juce::Slider::TextBoxRight, false, 42, 16);
addAndMakeVisible(lfoDepthSlider[l]);
lfoDepthAtt[l] = std::make_unique<SldAtt>(audioProcessor.apvts, pfx + "Depth", lfoDepthSlider[l]);
}
for (size_t i = 0; i < 16; ++i) {
stepPads[i] = std::make_unique<StepPad>(audioProcessor, int(i));
stepPads[i]->setBaseStep(0);
addAndMakeVisible(*stepPads[i]);
}
applySkin(0);
setResizable(true, true);
setResizeLimits(760, 540, 2560, 1600);
setSize(1080, 750);
startTimerHz(30);
}
void DreamDubChordsEditor::loadAllAssets() {
leafBgImage = juce::ImageFileFormat::loadFrom(kBgLeafData, size_t(kBgLeafSize));
if (!leafBgImage.isValid()) {
auto f = juce::File::getSpecialLocation(juce::File::userHomeDirectory)
.getChildFile(".config/sCRAM_pROJECT/DreamDubChords/bg_leaf.jpg");
if (f.existsAsFile()) leafBgImage = juce::ImageFileFormat::loadFrom(f);
}
}
void DreamDubChordsEditor::applySkin(int skinIdx) {
currentSkin = std::clamp(skinIdx, 0, 11);
const auto& sk = kSkins[currentSkin];
acidLaf.setGlowColours(juce::Colour(sk.secTitle2), juce::Colour(sk.secTitle1));
serumPanel.setAccentColours(juce::Colour(sk.secTitle2), juce::Colour(sk.secTitle1));
acidLaf.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(sk.boxBg).withAlpha(0.94f));
acidLaf.setColour(juce::Slider::textBoxTextColourId, juce::Colour(sk.boxText));
acidLaf.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(sk.boxOutline));
acidLaf.setColour(juce::ComboBox::backgroundColourId, juce::Colour(sk.boxBg));
acidLaf.setColour(juce::ComboBox::textColourId, juce::Colour(sk.boxText));
acidLaf.setColour(juce::ComboBox::outlineColourId, juce::Colour(sk.boxOutline));
for (auto* b : {
&presetBox, &skinBox, &syncModeBox, &playModeBox, &rateBox, &seqLenBox, &storyModeBox, &autoEvolveBox, &scaleBox, &voicingBox, &wtBox, &wtLimitBox, &percStyleBox, &delaySyncBox,
&lfoShapeBox[0], &lfoRateBox[0], &lfoTargetBox[0],
&lfoShapeBox[1], &lfoRateBox[1], &lfoTargetBox[1],
&lfoShapeBox[2], &lfoRateBox[2], &lfoTargetBox[2]
}) {
if (b != nullptr) {
b->setColour(juce::ComboBox::backgroundColourId, juce::Colour(sk.boxBg));
b->setColour(juce::ComboBox::textColourId, juce::Colour(sk.boxText));
b->setColour(juce::ComboBox::outlineColourId, juce::Colour(sk.boxOutline));
}
}
for (auto* l : {
&morphLbl, &rootLbl, &transLbl, &percTransLbl, &vinylTransLbl, &rainLbl, &densityLbl, &melodicLbl, &varLbl, &velRndLbl,
&swingLbl, &detuneLbl, &cutoffLbl, &resLbl, &envLbl, &decayLbl, &chorusLbl, &satLbl, &flgMixLbl, &flgRateLbl, &delayFbLbl, &gainLbl
}) {
if (l != nullptr) {
l->setColour(juce::Label::backgroundColourId, juce::Colour(sk.boxBg).withAlpha(0.92f));
l->setColour(juce::Label::textColourId, juce::Colour(sk.boxText));
}
}
genButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff00873e));
genButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
mutateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xffc92a2a));
mutateButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
saveXmlBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(sk.boxBg));
saveXmlBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(sk.boxText));
genBarBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff00873e));
genBarBtn.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
wtViewBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(sk.secTitle1));
wtViewBtn.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
autoFollowBtn.setColour(juce::ToggleButton::tickColourId, juce::Colour(sk.secTitle1));
    mpeOutBtn.setColour(juce::ToggleButton::tickColourId, juce::Colour(sk.secTitle2));
for (size_t i = 0; i < 8; ++i) {
chFaders[i].setColour(juce::Slider::trackColourId, (i % 2 == 0) ? juce::Colour(sk.secTitle1) : juce::Colour(sk.secTitle2));
chFaders[i].setColour(juce::Slider::thumbColourId, juce::Colours::white);
chLabels[i].setColour(juce::Label::backgroundColourId, juce::Colour(sk.boxBg).withAlpha(0.92f));
chLabels[i].setColour(juce::Label::textColourId, juce::Colour(sk.boxText));
}
selectBar(selectedBar, false);
repaint();
}
void DreamDubChordsEditor::saveXmlPreset() {
auto dir = juce::File::getSpecialLocation(juce::File::userHomeDirectory)
.getChildFile(".config/sCRAM_pROJECT/DreamDubChords/UserPresets");
dir.createDirectory();
auto file = dir.getNonexistentChildFile("DubPreset", ".xml");
auto state = audioProcessor.apvts.copyState();
if (auto xml = state.createXml()) {
xml->writeTo(file);
saveXmlBtn.setButtonText("SAVED!");
}
}
void DreamDubChordsEditor::handleMixerMuteClick(int chIdx, bool shiftHeld) {
auto setMute = [&](int idx, bool muteVal) {
if (auto* p = audioProcessor.apvts.getParameter("chMute" + juce::String(idx)))
p->setValueNotifyingHost(muteVal ? 1.0f : 0.0f);
};
auto* pCm = audioProcessor.apvts.getRawParameterValue("chMute" + juce::String(chIdx));
bool curMuted = (pCm && pCm->load() > 0.5f);
bool targetMute = !curMuted;
if (shiftHeld) {
int grpStart = (chIdx / 2) * 2;
setMute(grpStart, targetMute);
setMute(grpStart + 1, targetMute);
} else {
setMute(chIdx, targetMute);
}
}
void DreamDubChordsEditor::selectBar(int barIdx, bool disableFollow) {
selectedBar = std::clamp(barIdx, 0, 7);
if (disableFollow) autoFollowBtn.setToggleState(false, juce::dontSendNotification);
const auto& sk = kSkins[currentSkin];
for (size_t i = 0; i < 16; ++i)
if (stepPads[i]) stepPads[i]->setBaseStep(selectedBar * 16);
for (size_t b = 0; b < 8; ++b) {
bool bLock = audioProcessor.generator.isBarLocked(int(b));
barButtons[b].setButtonText("BAR " + juce::String(int(b) + 1) + (bLock ? " [L]" : ""));
barButtons[b].setColour(juce::TextButton::buttonColourId, int(b) == selectedBar ? juce::Colour(sk.secTitle1) : juce::Colour(sk.boxBg));
barButtons[b].setColour(juce::TextButton::textColourOffId, int(b) == selectedBar ? juce::Colours::black : juce::Colour(sk.boxText));
}
bool curLock = audioProcessor.generator.isBarLocked(selectedBar);
lockBarBtn.setButtonText(curLock ? "UNLOCK BAR" : "LOCK BAR");
lockBarBtn.setColour(juce::TextButton::buttonColourId, curLock ? juce::Colour(0xffe67700) : juce::Colour(sk.boxBg));
lockBarBtn.setColour(juce::TextButton::textColourOffId, curLock ? juce::Colours::black : juce::Colour(sk.boxText));
repaint();
}
void DreamDubChordsEditor::timerCallback() {
    if (!static_cast<DreamDubChordsProcessor&>(processor).engineActive.load()) return;
for (int i = 0; i < 8; ++i) {
float raw = std::clamp(std::sqrt(audioProcessor.getChannelPeak(i)) * 1.45f, 0.0f, 1.0f);
if (raw >= dispPeaks[size_t(i)]) dispPeaks[size_t(i)] = raw;
else dispPeaks[size_t(i)] *= 0.85f;
if (dispPeaks[size_t(i)] >= holdPeaks[size_t(i)]) holdPeaks[size_t(i)] = dispPeaks[size_t(i)];
else holdPeaks[size_t(i)] *= 0.965f;
vuMeters[size_t(i)].setLevels(dispPeaks[size_t(i)], holdPeaks[size_t(i)]);
}
serumPanel.repaint();
    smokeOverlay.tick();
bool isIntPlaying = intPlayBtn.getToggleState();
    intPlayBtn.setButtonText(isIntPlaying ? "STOP" : "PLAY");
    intPlayBtn.setColour(juce::TextButton::buttonColourId, isIntPlaying ? juce::Colour(0xffe67700) : juce::Colour(0xff00873e));
    intPlayBtn.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    int playingStep = audioProcessor.currentStep.load();
if (playingStep != lastPlayStep) {
lastPlayStep = playingStep;
if (playingStep >= 0 && autoFollowBtn.getToggleState()) {
int activeBar = (playingStep / 16) % 8;
if (activeBar != selectedBar) selectBar(activeBar, false);
}
for (size_t i = 0; i < 16; ++i)
if (stepPads[i]) stepPads[i]->repaint();
}
for (size_t i = 0; i < 8; ++i) {
auto* pMt = audioProcessor.apvts.getRawParameterValue("chMute" + juce::String(int(i)));
bool muted = (pMt && pMt->load() > 0.5f);
auto txt = muted ? "MUTE" : "ON";
if (chMuteBtns[i].getButtonText() != txt) {
chMuteBtns[i].setButtonText(txt);
chMuteBtns[i].setColour(juce::TextButton::buttonColourId, muted ? juce::Colour(0xffc92a2a) : juce::Colour(0xff00873e));
chMuteBtns[i].setColour(juce::TextButton::textColourOffId, juce::Colours::white);
}
}
}
void DreamDubChordsEditor::setupKnob(juce::Slider& s, juce::Label& l, const juce::String& text, bool isAccent) {
s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 58, 17);
s.getProperties().set("isAccent", isAccent);
addAndMakeVisible(s);
l.setText(text, juce::dontSendNotification);
l.setJustificationType(juce::Justification::centred);
l.setFont(juce::FontOptions(11.0f).withStyle("Bold"));
addAndMakeVisible(l);
}
void DreamDubChordsEditor::paint(juce::Graphics& g) {
const auto& sk = kSkins[currentSkin];
g.fillAll(juce::Colour(sk.bgMain));
if (cachedBgImage.isValid()) {
g.setOpacity(0.75f);
g.drawImageAt(cachedBgImage, 0, 62);
g.setOpacity(1.0f);
}
float w = float(getWidth());
float h = float(getHeight());
g.setColour(juce::Colour(sk.cardBg).withAlpha(0.92f));
g.fillRoundedRectangle(12.0f, 8.0f, w - 24.0f, 54.0f, 8.0f);
g.setColour(juce::Colour(sk.cardBorder));
g.drawRoundedRectangle(12.0f, 8.0f, w - 24.0f, 54.0f, 8.0f, 1.2f);
g.setColour(juce::Colour(sk.secTitle1));
g.setFont(juce::FontOptions(18.5f).withStyle("Bold"));
g.drawText("DREAM DUB CHORDS STATION v11.0", 22, 11, 360, 24, juce::Justification::left);
g.setColour(juce::Colour(sk.labelNormal));
g.setFont(juce::FontOptions(11.0f));
g.drawText("sCRAM pROJECT  |  8-Band Dub EQ + Dual 3D Wavetable + Triple LFO", 22, 35, 390, 18, juce::Justification::left);
float mixerY = h * 0.62f;
float mixerH = h - mixerY - 12.0f;
float mixerW = (w - 30.0f) * 0.48f;
g.setColour(juce::Colour(sk.cardBg).withAlpha(0.84f));
g.fillRoundedRectangle(12.0f, mixerY, mixerW, mixerH, 8.0f);
g.setColour(juce::Colour(sk.cardBorder));
g.drawRoundedRectangle(12.0f, mixerY, mixerW, mixerH, 8.0f, 1.2f);
}
void DreamDubChordsEditor::resized() {
    int w = getWidth();
    int h = getHeight();

    presetBox.setBounds(w - 725, 16, 155, 32);
    skinBox.setBounds(w - 564, 16, 125, 32);
    mpeOutBtn.setBounds(w - 434, 16, 82, 32);
    midiDragBtn.setBounds(w - 348, 16, 88, 32);
    saveXmlBtn.setBounds(w - 254, 16, 72, 32);
    genButton.setBounds(w - 176, 16, 90, 32);
    mutateButton.setBounds(w - 80, 16, 68, 32);

    int topRowY = 68;
int boxGap = 4;
int usableW = w - 24;
int boxW = (usableW - boxGap * 9) / 10;
juce::ComboBox* boxes[10] = { &playModeBox, &rateBox, &seqLenBox, &storyModeBox, &autoEvolveBox, &scaleBox, &voicingBox, &wtBox, &percStyleBox, &delaySyncBox };
for (int i = 0; i < 10; ++i)
boxes[i]->setBounds(12 + i * (boxW + boxGap), topRowY, boxW, 25);
int barRowY = 98;
int rightToolsW = 246;
int barBtnW = (usableW - rightToolsW - 8 * 4) / 8;
for (size_t b = 0; b < 8; ++b)
barButtons[b].setBounds(12 + int(b) * (barBtnW + 4), barRowY, barBtnW, 22);
lockBarBtn.setBounds(w - 12 - rightToolsW, barRowY, 78, 22);
genBarBtn.setBounds(w - 12 - 164, barRowY, 76, 22);
autoFollowBtn.setBounds(w - 12 - 84, barRowY, 84, 22);
int morphY = 124;
    intPlayBtn.setBounds(12, morphY, 58, 22);
    syncModeBox.setBounds(74, morphY, 96, 22);
    bpmSlider.setBounds(174, morphY, 130, 22);
    morphLbl.setBounds(310, morphY, 108, 22);
    morphSlider.setBounds(422, morphY, usableW - 410, 22);
int padY = 150;
int padH = std::max(30, int(h * 0.048f));
int padW = usableW / 16;
for (size_t i = 0; i < 16; ++i)
stepPads[i]->setBounds(12 + int(i) * padW, padY, padW, padH);
int row1Y = padY + padH + 6;
int knobH = std::max(64, int((h * 0.61f - row1Y) * 0.48f));
int row2Y = row1Y + knobH + 4;
auto placeKnobRow = [&](int y, std::vector<std::pair<juce::Slider*, juce::Label*>> items) {
int count = int(items.size());
int kw = (usableW - (count - 1) * 4) / count;
for (int i = 0; i < count; ++i) {
int x = 12 + i * (kw + 4);
items[size_t(i)].second->setBounds(x + 2, y, kw - 4, 16);
items[size_t(i)].first->setBounds(x, y + 16, kw, knobH - 16);
}
};
placeKnobRow(row1Y, {
{&rootSlider, &rootLbl}, {&transSlider, &transLbl}, {&percTransSlider, &percTransLbl},
{&vinylTransSlider, &vinylTransLbl}, {&rainSlider, &rainLbl}, {&densitySlider, &densityLbl},
{&melodicSlider, &melodicLbl}, {&varSlider, &varLbl}
});
placeKnobRow(row2Y, {
{&swingSlider, &swingLbl}, {&detuneSlider, &detuneLbl}, {&cutoffSlider, &cutoffLbl},
{&resSlider, &resLbl}, {&envSlider, &envLbl}, {&decaySlider, &decayLbl},
{&chorusSlider, &chorusLbl}, {&delayFbSlider, &delayFbLbl}, {&gainSlider, &gainLbl}
});
int botY = int(h * 0.62f);
int botH = h - botY - 12;
int mixerW = int(float(usableW - 6) * 0.48f);
int colW = (mixerW - 12) / 8;
for (size_t i = 0; i < 8; ++i) {
int x = 18 + int(i) * colW;
chLabels[i].setBounds(x + 1, botY + 5, colW - 4, 16);
chMuteBtns[i].setBounds(x + 3, botY + 23, colW - 8, 20);
chFaders[i].setBounds(x + 1, botY + 46, colW - 14, botH - 52);
vuMeters[i].setBounds(x + colW - 12, botY + 48, 8, botH - 72);
vuMeters[i].toFront(false);
}
int serumX = 12 + mixerW + 6;
int serumW = usableW - mixerW - 6;
serumPanel.setBounds(serumX, botY, serumW, botH);
int pad = 7, innerW = serumW - pad * 2;
int eqH = int(float(botH) * 0.30f), wtH = int(float(botH) * 0.36f);
int lfoH = botH - eqH - wtH - pad * 4;
int eqBandW = innerW / 8;
for (int b = 0; b < 8; ++b) {
eqSliders[size_t(b)].setBounds(serumX + pad + b * eqBandW, botY + pad + 10, eqBandW, eqH - 20);
eqSliders[size_t(b)].toFront(false);
}
int wtTop = botY + pad + eqH + pad;
wtLimitBox.setBounds(serumX + serumW - 184, wtTop + 3, 114, 17);
wtViewBtn.setBounds(serumX + serumW - 66, wtTop + 3, 52, 17);
wtLimitBox.toFront(false);
wtViewBtn.toFront(false);
int lfoAreaTop = wtTop + wtH + pad;
int lfoCardW = (innerW - 8) / 3;
int ctrlY1 = lfoAreaTop + int(float(lfoH) * 0.44f) + 1;
int ctrlH = std::max(15, (lfoAreaTop + lfoH - 3 - ctrlY1) / 2 - 1);
int ctrlY2 = ctrlY1 + ctrlH + 1;
for (int l = 0; l < 3; ++l) {
int lx = serumX + pad + 3 + l * (lfoCardW + 4);
int cw = lfoCardW - 6;
lfoShapeBox[size_t(l)].setBounds(lx, ctrlY1, cw / 2 - 1, ctrlH);
lfoRateBox[size_t(l)].setBounds(lx + cw / 2 + 1, ctrlY1, cw / 2 - 1, ctrlH);
lfoTargetBox[size_t(l)].setBounds(lx, ctrlY2, int(cw * 0.54f), ctrlH);
lfoDepthSlider[size_t(l)].setBounds(lx + int(cw * 0.56f), ctrlY2, int(cw * 0.44f), ctrlH);
lfoShapeBox[size_t(l)].toFront(false);
lfoRateBox[size_t(l)].toFront(false);
lfoTargetBox[size_t(l)].toFront(false);
lfoDepthSlider[size_t(l)].toFront(false);
}
int bgH = std::max(10, h - 62);
if (leafBgImage.isValid() && (cachedBgImage.getWidth() != w || cachedBgImage.getHeight() != bgH)) {
cachedBgImage = leafBgImage.rescaled(w, bgH, juce::Graphics::mediumResamplingQuality);
}
smokeOverlay.setBounds(0, 62, w, std::max(10, h - 62));
    smokeOverlay.toFront(false);
    if (resizableCorner != nullptr) resizableCorner->toFront(false);
}
