#include "aeffectx_ppc.h"
#include "DubPpcEngine.h"
#include "BgLeafData.h"
#include <Carbon/Carbon.h>
#include <ApplicationServices/ApplicationServices.h>
#include <cstdio>
#include <cstring>
#include <cmath>

struct PpcSkinTheme {
    const char* name;
    uint32_t bgMain, cardBg, cardBorder, labelNormal, labelAccent, secTitle1, secTitle2, boxBg, boxText, boxOutline;
};

static const PpcSkinTheme kSkins[12] = {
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

static const char* kPresetNames[20] = {
    "01. Kingston Rain & Roots", "02. Basic Channel Abyss", "03. King Tubby Tape Echo",
    "04. DeepChord Sub Fog", "05. Sensi Meditation", "06. Acid Dub Stab",
    "07. Tropical Storm", "08. Minimal 1-Chord", "09. Dubplate 33 RPM",
    "10. Echo Melodic Toms", "11. Rhythm & Sound Dub", "12. Maurizio M4.5 Pluck",
    "13. Prince Jammy Roots", "14. Scientist Space Dub", "15. Black Ark Tape",
    "16. Subterranean Drone", "17. Heavy Monsoon Min9", "18. Triplet Delay",
    "19. Acetate 45 RPM", "20. Infinite Dub Horizon"
};

static const char* kRow1Labels[8] = {
    "ROOT (C2)", "CHORD TUNE", "PERC TUNE", "RAIN / HISS", "SPACE/DENS", "MELODIC", "DRIFT", "RATE"
};
static const int kRow1Params[8] = {
    kParamRootNote, kParamTranspose, kParamScale, kParamRainStorm, kParamDensity, kParamMelodic, kParamVariation, kParamChordRate
};

static const char* kRow2Labels[9] = {
    "SWING", "DETUNE", "CUTOFF", "RESO", "PLUCK ENV", "DECAY", "CHORUS", "DUB FB", "MASTER"
};
static const int kRow2Params[9] = {
    kParamSwing, kParamDetune, kParamCutoff, kParamResonance, kParamEnvAmt, kParamDecay, kParamChorus, kParamDelayFb, kParamMasterGain
};

static const char* kMixerNames[8] = {
    "1 CHRD", "2 SUB", "3 RAIN", "4 VINYL", "5 PERC", "6 HATS", "7 DEL", "8 REV"
};

struct SmokePuff {
    float x, y, r, vx, vy, alpha, phase;
};

class DreamDubPpcPlugin {
public:
    static const int UI_W = 860;
    static const int UI_H = 560;

    AEffect effect;
    audioMasterCallback hostCallback;
    DubPpcEngine engine;
    ERect editorRect;
    WindowRef hostWindow;
    HIViewRef rootView;
    EventLoopTimerRef idleTimer;
    CGImageRef bgLeafImg;
    CGImageRef fogImg;
    int currentSkin;
    int selectedBar;
    bool is3DWave;
    int draggingParam;
    int draggingEqBand;
    float dragStartY;
    float dragStartVal;
    float animPhase;
    SmokePuff smoke[36];

    DreamDubPpcPlugin(audioMasterCallback cb)
        : hostCallback(cb), hostWindow(NULL), rootView(NULL), idleTimer(NULL), bgLeafImg(NULL), fogImg(NULL),
          currentSkin(0), selectedBar(0), is3DWave(true), draggingParam(-1), draggingEqBand(-1),
          dragStartY(0.0f), dragStartVal(0.0f), animPhase(0.0f) {
        std::memset(&effect, 0, sizeof(effect));
        effect.magic = kEffectMagic;
        effect.dispatcher = dispatchProc;
        effect.process = processProc;
        effect.processReplacing = processProc;
        effect.setParameter = setParamProc;
        effect.getParameter = getParamProc;
        effect.numPrograms = 20;
        effect.numParams = kNumParams;
        effect.numInputs = 0;
        effect.numOutputs = 18;
        effect.flags = effFlagsHasEditor | effFlagsCanReplacing | effFlagsIsSynth;
        effect.object = this;
        effect.uniqueID = 0x44646373;
        effect.version = 1100;

        editorRect.top = 0; editorRect.left = 0; editorRect.bottom = UI_H; editorRect.right = UI_W;
        engine.prepare(44100.0);
        initSmoke();
        buildFogTexture();
        if (CGDataProviderRef p = CGDataProviderCreateWithData(NULL, kBgLeafData, size_t(kBgLeafSize), NULL)) {
            CGImageRef raw = CGImageCreateWithJPEGDataProvider(p, NULL, true, kCGRenderingIntentDefault);
            CGDataProviderRelease(p);
            if (raw) {
                int bw = UI_W, bh = UI_H - 52;
                CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
                CGContextRef bctx = CGBitmapContextCreate(NULL, bw, bh, 8, bw * 4, cs, kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Big);
                CGColorSpaceRelease(cs);
                if (bctx) {
                    float iw = float(CGImageGetWidth(raw)), ih = float(CGImageGetHeight(raw));
                    float sc = std::max(float(bw) / iw, float(bh) / ih);
                    float dw = iw * sc, dh = ih * sc;
                    CGContextSetRGBFillColor(bctx, 0.07f, 0.06f, 0.05f, 1.0f);
                    CGContextFillRect(bctx, CGRectMake(0, 0, bw, bh));
                    CGContextDrawImage(bctx, CGRectMake((float(bw) - dw) * 0.5f, (float(bh) - dh) * 0.5f, dw, dh), raw);
                    bgLeafImg = CGBitmapContextCreateImage(bctx);
                    CGContextRelease(bctx);
                }
                CGImageRelease(raw);
            }
        }
    }

    ~DreamDubPpcPlugin() { closeEditor(); if (bgLeafImg) CGImageRelease(bgLeafImg); if (fogImg) CGImageRelease(fogImg); }

    static float hash2d(int ix, int iy) {
        unsigned int n = unsigned(ix * 374761393 + iy * 668265263);
        n = (n ^ (n >> 13)) * 1274126177u;
        return float((n ^ (n >> 16)) & 0xFFFFu) / 65535.0f;
    }

    static float valueNoise(float x, float y, int periodX, int periodY) {
        int ix = int(std::floor(x)), iy = int(std::floor(y));
        float fx = x - float(ix), fy = y - float(iy);
        fx = fx * fx * (3.0f - 2.0f * fx);
        fy = fy * fy * (3.0f - 2.0f * fy);
        int x0 = ((ix % periodX) + periodX) % periodX, x1 = (x0 + 1) % periodX;
        int y0 = ((iy % periodY) + periodY) % periodY, y1 = (y0 + 1) % periodY;
        float v00 = hash2d(x0, y0), v10 = hash2d(x1, y0);
        float v01 = hash2d(x0, y1), v11 = hash2d(x1, y1);
        return (v00 * (1.0f - fx) + v10 * fx) * (1.0f - fy) + (v01 * (1.0f - fx) + v11 * fx) * fy;
    }

    void buildFogTexture() {
        int fw = 180, fh = 116;
        static uint32_t pix[180 * 116];
        for (int y = 0; y < fh; ++y) {
            float ny = float(y) / float(fh);
            float vFade = std::sin(ny * 3.14159265f);
            for (int x = 0; x < fw; ++x) {
                float nx = float(x) / float(fw);
                float fbm = 0.52f * valueNoise(nx * 4.0f,  ny * 3.0f,  4, 3)
                          + 0.26f * valueNoise(nx * 8.0f,  ny * 6.0f,  8, 6)
                          + 0.14f * valueNoise(nx * 16.0f, ny * 12.0f, 16, 12)
                          + 0.08f * valueNoise(nx * 32.0f, ny * 24.0f, 32, 24);
                float smoke = std::max(0.0f, (fbm - 0.26f) * 2.15f) * (0.45f + 0.55f * vFade);
                smoke = smoke * smoke * (3.0f - 2.0f * smoke);
                uint32_t al = uint32_t(std::min(210.0f, smoke * 210.0f));
                uint32_t r  = uint32_t(std::min(235.0f, smoke * 235.0f));
                uint32_t g  = uint32_t(std::min(245.0f, smoke * 245.0f));
                uint32_t bl = uint32_t(std::min(232.0f, smoke * 232.0f));
                pix[y * fw + x] = (al << 24) | (r << 16) | (g << 8) | bl;
            }
        }
        CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
        CGContextRef fctx = CGBitmapContextCreate(pix, fw, fh, 8, fw * 4, cs, kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Big);
        CGColorSpaceRelease(cs);
        if (fctx) { fogImg = CGBitmapContextCreateImage(fctx); CGContextRelease(fctx); }
    }

    void initSmoke() {
        for (int i = 0; i < 16; ++i) {
            smoke[i].x = 30.0f + float((i * 67) % (UI_W - 60));
            smoke[i].y = 80.0f + float((i * 83) % (UI_H - 90));
            smoke[i].r = 28.0f + float((i * 17) % 48);
            smoke[i].vx = ((i % 2 == 0) ? 0.32f : -0.32f) * (0.5f + float(i % 4) * 0.18f);
            smoke[i].vy = -0.42f - float(i % 5) * 0.12f;
            smoke[i].alpha = 0.14f + float(i % 4) * 0.035f;
            smoke[i].phase = float(i) * 0.48f;
        }
    }

    void stepSmoke() {
        animPhase += 0.06f;
        for (int i = 0; i < 16; ++i) {
            smoke[i].y += smoke[i].vy;
            smoke[i].x += smoke[i].vx + std::sin(animPhase + smoke[i].phase) * 0.48f;
            smoke[i].r += 0.06f;
            if (smoke[i].y < 52.0f || smoke[i].r > 96.0f) {
                smoke[i].y = float(UI_H) - 16.0f - float((i * 19) % 70);
                smoke[i].x = 40.0f + float((i * 113 + int(animPhase * 13.0f)) % (UI_W - 80));
                smoke[i].r = 26.0f + float(i % 20);
            }
        }
    }

    void redrawNow() {
        if (rootView) HIViewSetNeedsDisplay(rootView, true);
    }

    void openEditor(void* ptr) {
        hostWindow = (WindowRef)ptr;
        if (!hostWindow) return;
        HIViewRef content = NULL;
        HIViewFindByID(HIViewGetRoot(hostWindow), kHIViewWindowContentID, &content);
        if (content) {
            HIRect bounds = CGRectMake(0, 0, UI_W, UI_H);
            HIImageViewCreate(NULL, &rootView);
            HIViewSetFrame(rootView, &bounds);
            HIViewSetVisible(rootView, true);
            HIViewAddSubview(content, rootView);
            EventTypeSpec vEv = { kEventClassControl, kEventControlDraw };
            InstallEventHandler(GetControlEventTarget(rootView), NewEventHandlerUPP(viewEventProc), 1, &vEv, this, NULL);
        }
        EventTypeSpec winEvs[] = {
            { kEventClassMouse, kEventMouseDown },
            { kEventClassMouse, kEventMouseDragged },
            { kEventClassMouse, kEventMouseUp }
        };
        InstallEventHandler(GetWindowEventTarget(hostWindow), NewEventHandlerUPP(winEventProc), 3, winEvs, this, NULL);
        InstallEventLoopTimer(GetMainEventLoop(), 0.12, 0.12, NewEventLoopTimerUPP(timerProc), this, &idleTimer);
        redrawNow();
    }

    void closeEditor() {
        if (idleTimer) { RemoveEventLoopTimer(idleTimer); idleTimer = NULL; }
        if (rootView) { HIViewRemoveFromSuperview(rootView); CFRelease(rootView); rootView = NULL; }
        hostWindow = NULL;
    }

    static pascal void timerProc(EventLoopTimerRef, void* userData) {
        DreamDubPpcPlugin* self = (DreamDubPpcPlugin*)userData;
        if (self) { self->stepSmoke(); self->redrawNow(); }
    }

    static void setHex(CGContextRef ctx, uint32_t argb, float alphaMult = 1.0f) {
        float a = float((argb >> 24) & 0xFF) / 255.0f * alphaMult;
        float r = float((argb >> 16) & 0xFF) / 255.0f;
        float g = float((argb >> 8) & 0xFF) / 255.0f;
        float b = float(argb & 0xFF) / 255.0f;
        CGContextSetRGBFillColor(ctx, r, g, b, a);
        CGContextSetRGBStrokeColor(ctx, r, g, b, a);
    }

    static void drawText(CGContextRef ctx, const char* str, float x, float y, float size, bool bold = true) {
        CGContextSelectFont(ctx, bold ? "Helvetica-Bold" : "Helvetica", size, kCGEncodingMacRoman);
        CGContextSetTextDrawingMode(ctx, kCGTextFill);
        CGContextShowTextAtPoint(ctx, x, y, str, std::strlen(str));
    }

    static void fillCirclePoly(CGContextRef ctx, float cx, float cy, float rx, float ry, int segs = 24) {
        CGContextBeginPath(ctx);
        for (int i = 0; i < segs; ++i) {
            float a = (float(i) / float(segs)) * 6.2831853f;
            float px = cx + std::cos(a) * rx;
            float py = cy + std::sin(a) * ry;
            if (i == 0) CGContextMoveToPoint(ctx, px, py);
            else CGContextAddLineToPoint(ctx, px, py);
        }
        CGContextClosePath(ctx);
        CGContextFillPath(ctx);
    }

    static void strokeCirclePoly(CGContextRef ctx, float cx, float cy, float r, float lw = 1.0f) {
        CGContextSetLineWidth(ctx, lw);
        CGContextBeginPath(ctx);
        for (int i = 0; i <= 28; ++i) {
            float a = (float(i) / 28.0f) * 6.2831853f;
            float px = cx + std::cos(a) * r;
            float py = cy + std::sin(a) * r;
            if (i == 0) CGContextMoveToPoint(ctx, px, py);
            else CGContextAddLineToPoint(ctx, px, py);
        }
        CGContextStrokePath(ctx);
    }

    void drawBox(CGContextRef ctx, float x, float y, float w, float h, uint32_t bg, uint32_t border, float alpha = 0.92f, float lw = 1.1f) {
        setHex(ctx, bg, alpha);
        CGContextFillRect(ctx, CGRectMake(x, y, w, h));
        setHex(ctx, border, 0.85f);
        CGContextSetLineWidth(ctx, lw);
CGContextStrokeRect(ctx, CGRectMake(x, y, w, h));
}
void drawPillBtn(CGContextRef ctx, float x, float y, float w, float h, const char* txt, uint32_t bg, uint32_t fg, uint32_t border) {
drawBox(ctx, x, y, w, h, bg, border, 0.94f, 1.0f);
setHex(ctx, fg);
drawText(ctx, txt, x + 5.0f, y + h * 0.68f, 9.0f, true);
}
void drawRotaryKnob(CGContextRef ctx, float x, float y, float w, float h, int pId, const char* label, bool isAccent) {
const PpcSkinTheme& sk = kSkins[currentSkin];
float val = engine.params[pId];
setHex(ctx, isAccent ? sk.labelAccent : sk.labelNormal);
drawText(ctx, label, x + 3.0f, y + 10.0f, 8.5f, true);
float cx = x + w * 0.5f;
float cy = y + 13.0f + (h - 29.0f) * 0.5f;
float radius = std::min(w * 0.44f, (h - 29.0f) * 0.52f);
float startA = -2.35619f;
float endA   =  2.35619f;
float angle  = startA + val * (endA - startA);
uint32_t glowHex = isAccent ? sk.secTitle1 : sk.secTitle2;
// 11 outer ticks (batched into 2 fast paths for PowerPC G4)
        setHex(ctx, 0xff686d7a, 0.85f);
        CGContextSetLineWidth(ctx, 1.1f);
        CGContextBeginPath(ctx);
        for (int i = 0; i <= 10; ++i) {
            float t = float(i) / 10.0f;
            if (t <= val + 0.002f) continue;
            float a = startA + t * (endA - startA);
            float rIn = (i % 5 == 0) ? (radius * 0.80f) : (radius * 0.88f);
            CGContextMoveToPoint(ctx, cx + std::sin(a) * rIn, cy - std::cos(a) * rIn);
            CGContextAddLineToPoint(ctx, cx + std::sin(a) * (radius * 0.99f), cy - std::cos(a) * (radius * 0.99f));
        }
        CGContextStrokePath(ctx);

        setHex(ctx, glowHex, 0.95f);
        CGContextSetLineWidth(ctx, 1.4f);
        CGContextBeginPath(ctx);
        for (int i = 0; i <= 10; ++i) {
            float t = float(i) / 10.0f;
            if (t > val + 0.002f) break;
            float a = startA + t * (endA - startA);
            float rIn = (i % 5 == 0) ? (radius * 0.80f) : (radius * 0.88f);
            CGContextMoveToPoint(ctx, cx + std::sin(a) * rIn, cy - std::cos(a) * rIn);
            CGContextAddLineToPoint(ctx, cx + std::sin(a) * (radius * 0.99f), cy - std::cos(a) * (radius * 0.99f));
        }
        CGContextStrokePath(ctx);

        // Well & active arc
float wellR = radius * 0.76f;
setHex(ctx, 0xff090a0c);
fillCirclePoly(ctx, cx, cy, wellR, wellR, 24);
setHex(ctx, glowHex, 0.90f);
CGContextSetLineWidth(ctx, 2.2f);
CGContextBeginPath(ctx);
CGContextAddArc(ctx, cx, cy, radius * 0.73f, startA - 1.570796f, angle - 1.570796f, 0);
CGContextStrokePath(ctx);
// Knob skirt + 32 knurl notches
float knobR = radius * 0.63f;
setHex(ctx, 0xff282b33);
fillCirclePoly(ctx, cx, cy, knobR, knobR, 24);
for (int k = 0; k < 32; ++k) {
float ka = angle + (float(k) / 32.0f) * 6.283185f;
float shine = 0.5f - 0.5f * std::cos(ka - 0.6f);
CGContextSetRGBStrokeColor(ctx, 1.0f, 1.0f, 1.0f, 0.05f + shine * 0.24f);
CGContextSetLineWidth(ctx, 0.9f);
CGContextBeginPath(ctx);
CGContextMoveToPoint(ctx, cx + std::sin(ka) * (knobR * 0.74f), cy - std::cos(ka) * (knobR * 0.74f));
CGContextAddLineToPoint(ctx, cx + std::sin(ka) * knobR, cy - std::cos(ka) * knobR);
CGContextStrokePath(ctx);
}
float capR = knobR * 0.70f;
setHex(ctx, 0xff14161b);
fillCirclePoly(ctx, cx, cy, capR, capR, 20);
strokeCirclePoly(ctx, cx, cy, capR, 0.8f);
// White glowing pointer
setHex(ctx, glowHex, 0.75f);
CGContextSetLineWidth(ctx, 3.0f);
CGContextBeginPath(ctx);
CGContextMoveToPoint(ctx, cx, cy);
CGContextAddLineToPoint(ctx, cx + std::sin(angle) * (knobR * 0.90f), cy - std::cos(angle) * (knobR * 0.90f));
CGContextStrokePath(ctx);
CGContextSetRGBStrokeColor(ctx, 1.0f, 1.0f, 1.0f, 1.0f);
CGContextSetLineWidth(ctx, 1.5f);
CGContextBeginPath(ctx);
CGContextMoveToPoint(ctx, cx, cy);
CGContextAddLineToPoint(ctx, cx + std::sin(angle) * (knobR * 0.90f), cy - std::cos(angle) * (knobR * 0.90f));
CGContextStrokePath(ctx);
// Value readout box
float bw = 44.0f, bh = 14.0f;
float bx = cx - bw * 0.5f, by = y + h - 15.0f;
drawBox(ctx, bx, by, bw, bh, sk.boxBg, sk.boxOutline, 0.94f, 0.9f);
char vStr[24];
if (pId == kParamRootNote) std::snprintf(vStr, sizeof(vStr), "%d", 24 + int(val * 36.0f + 0.5f));
else if (pId == kParamTranspose) std::snprintf(vStr, sizeof(vStr), "%+d", int(val * 48.0f + 0.5f) - 24);
else std::snprintf(vStr, sizeof(vStr), "%.2f", val);
setHex(ctx, sk.boxText);
drawText(ctx, vStr, bx + 9.0f, by + 10.5f, 8.5f, true);
}
void paintUI(CGContextRef ctx) {
const PpcSkinTheme& sk = kSkins[currentSkin];
CGContextSetTextMatrix(ctx, CGAffineTransformMakeScale(1.0f, -1.0f));
// 1. Deep Skin Base Fill (zero white pixels!)
setHex(ctx, sk.bgMain, 1.0f);
CGContextFillRect(ctx, CGRectMake(0, 0, UI_W, UI_H));
// 2. Rich Grunge Rasta Flag + 7-Blade Cannabis Leaf Watermark
if (bgLeafImg && currentSkin == 0) {
            CGContextSaveGState(ctx);
            CGContextSetBlendMode(ctx, kCGBlendModeCopy);
            CGContextSetInterpolationQuality(ctx, kCGInterpolationNone);
            CGContextTranslateCTM(ctx, 0.0f, float(UI_H));
            CGContextScaleCTM(ctx, 1.0f, -1.0f);
            CGContextDrawImage(ctx, CGRectMake(0, 0, UI_W, UI_H - 52), bgLeafImg);
            CGContextRestoreGState(ctx);
        } else if (currentSkin == 0) {
float by = 54.0f, bh = float(UI_H) - by;
CGContextSetRGBFillColor(ctx, 0.04f, 0.34f, 0.11f, 0.52f);
CGContextFillRect(ctx, CGRectMake(0, by, UI_W, bh * 0.33f));
CGContextSetRGBFillColor(ctx, 0.78f, 0.55f, 0.03f, 0.45f);
CGContextFillRect(ctx, CGRectMake(0, by + bh * 0.33f, UI_W, bh * 0.34f));
CGContextSetRGBFillColor(ctx, 0.62f, 0.07f, 0.07f, 0.52f);
CGContextFillRect(ctx, CGRectMake(0, by + bh * 0.67f, UI_W, bh * 0.33f));
// Dark grunge vignette patches
for (int g = 0; g < 18; ++g) {
float gx = float((g * 137) % UI_W);
float gy = by + float((g * 91) % int(bh));
float gr = 55.0f + float((g * 29) % 75);
CGContextSetRGBFillColor(ctx, 0.04f, 0.03f, 0.02f, 0.24f);
fillCirclePoly(ctx, gx, gy, gr, gr * 0.65f, 16);
}
// 7-Blade Cannabis Leaf silhouette in center
float lx = float(UI_W) * 0.5f, ly = 335.0f;
const float angles[7] = { -1.35f, -0.92f, -0.46f, 0.0f, 0.46f, 0.92f, 1.35f };
const float lens[7]   = { 95.0f, 145.0f, 185.0f, 210.0f, 185.0f, 145.0f, 95.0f };
for (int b = 0; b < 7; ++b) {
float a = angles[b], len = lens[b], wid = len * 0.16f;
float tx = lx + std::sin(a) * len, ty = ly - std::cos(a) * len;
float nx = std::cos(a) * wid, ny = std::sin(a) * wid;
CGContextSetRGBFillColor(ctx, 0.06f, 0.22f, 0.08f, 0.48f);
CGContextBeginPath(ctx);
CGContextMoveToPoint(ctx, lx, ly);
CGContextAddLineToPoint(ctx, (lx + tx) * 0.5f - nx, (ly + ty) * 0.5f - ny);
CGContextAddLineToPoint(ctx, tx, ty);
CGContextAddLineToPoint(ctx, (lx + tx) * 0.5f + nx, (ly + ty) * 0.5f + ny);
CGContextClosePath(ctx);
CGContextFillPath(ctx);
}
}
// 3. Soft Drifting Snoop Dogg Dressing Room Fog Haze (Altivec-fast)
        if (fogImg) {
            CGContextSaveGState(ctx);
            CGContextSetInterpolationQuality(ctx, kCGInterpolationLow);
            float sx1 = std::fmod(animPhase * 16.0f, float(UI_W));
            float sy1 = std::sin(animPhase * 0.35f) * 16.0f;
            CGContextSetAlpha(ctx, 0.85f);
            CGContextDrawImage(ctx, CGRectMake(-sx1, 48.0f + sy1, float(UI_W), float(UI_H) - 48.0f), fogImg);
            CGContextDrawImage(ctx, CGRectMake(float(UI_W) - sx1, 48.0f + sy1, float(UI_W), float(UI_H) - 48.0f), fogImg);

            float sx2 = std::fmod(animPhase * 9.5f, float(UI_W));
            float sy2 = std::cos(animPhase * 0.25f) * 12.0f;
            CGContextSetAlpha(ctx, 0.55f);
            CGContextDrawImage(ctx, CGRectMake(sx2 - float(UI_W), 56.0f + sy2, float(UI_W), float(UI_H) - 56.0f), fogImg);
            CGContextDrawImage(ctx, CGRectMake(sx2, 56.0f + sy2, float(UI_W), float(UI_H) - 56.0f), fogImg);
            CGContextRestoreGState(ctx);
        }
        for (int i = 0; i < 14; ++i) {
            CGContextSetRGBFillColor(ctx, 0.86f, 0.92f, 0.88f, smoke[i].alpha * 0.75f);
            fillCirclePoly(ctx, smoke[i].x, smoke[i].y, smoke[i].r, smoke[i].r * 0.72f, 12);
        }
        // 4. Top Header Card (y=6..50)
drawBox(ctx, 8, 6, UI_W - 16, 44, sk.cardBg, sk.cardBorder, 0.94f, 1.2f);
setHex(ctx, sk.secTitle1);
drawText(ctx, "DREAM DUB CHORDS STATION v11.0", 16, 24, 14.5f, true);
setHex(ctx, sk.labelNormal);
drawText(ctx, "sCRAM pROJECT  |  8-Band Dub EQ + Dual 3D Wavetable + PowerPC G4/G5", 16, 41, 9.0f, false);
drawPillBtn(ctx, 356, 14, 20, 26, "<", sk.boxBg, sk.boxText, sk.boxOutline);
drawPillBtn(ctx, 378, 14, 154, 26, kPresetNames[engine.currentPreset], sk.boxBg, sk.boxText, sk.boxOutline);
drawPillBtn(ctx, 534, 14, 20, 26, ">", sk.boxBg, sk.boxText, sk.boxOutline);
char skinLbl[36];
std::snprintf(skinLbl, sizeof(skinLbl), "SKIN: %s", sk.name);
drawPillBtn(ctx, 560, 14, 124, 26, skinLbl, sk.boxBg, sk.secTitle1, sk.cardBorder);
drawPillBtn(ctx, 690, 14, 82, 26, "GENERATE", 0xff00873e, 0xffffffff, 0xfffcc419);
drawPillBtn(ctx, 776, 14, 72, 26, "MUTATE", 0xffc92a2a, 0xffffffff, 0xfffcc419);
// 5. Bar Selector Row (y=54..74)
if (engine.currentStep >= 0) selectedBar = (engine.currentStep / 16) % 8;
char buf[64];
for (int b = 0; b < 8; ++b) {
std::snprintf(buf, sizeof(buf), "BAR %d%s", b + 1, engine.barLocked[b] ? "L" : "");
bool sel = (b == selectedBar);
drawPillBtn(ctx, 8 + b * 66, 54, 62, 20, buf,
sel ? sk.secTitle1 : sk.boxBg,
sel ? 0xff090a0c : sk.labelNormal,
engine.barLocked[b] ? 0xffe67700 : sk.boxOutline);
}
drawPillBtn(ctx, 540, 54, 72, 20, engine.barLocked[selectedBar] ? "UNLOCK" : "LOCK BAR",
engine.barLocked[selectedBar] ? 0xffe67700 : sk.boxBg, 0xffffffff, sk.cardBorder);
drawPillBtn(ctx, 616, 54, 68, 20, "GEN BAR", 0xff1b4332, 0xffffffff, sk.secTitle2);
int ev = int(engine.params[kParamAutoEvolve] * 2.99f);
const char* evTxt = (ev == 0) ? "EVOLVE: OFF" : (ev == 1 ? "EVOLVE: BAR" : "EVOLVE: LP");
drawPillBtn(ctx, 688, 54, 86, 20, evTxt, sk.boxBg, sk.secTitle1, sk.boxOutline);
int ln = int(engine.params[kParamSeqLen] * 3.99f);
const char* lnTxt = (ln == 0) ? "128 Stp" : (ln == 1 ? "64 Stp" : (ln == 2 ? "32 Stp" : "16 Stp"));
drawPillBtn(ctx, 778, 54, 74, 20, lnTxt, sk.boxBg, sk.boxText, sk.boxOutline);
// 6. Transport & Microtonic Morph Row (y=78..98)
bool isPlaying = (engine.params[kParamIntPlay] > 0.5f);
drawPillBtn(ctx, 8, 78, 54, 20, isPlaying ? "STOP" : "PLAY",
isPlaying ? 0xffe67700 : 0xff00873e, 0xffffffff, sk.cardBorder);
bool isInt = (engine.params[kParamSyncMode] > 0.5f);
drawPillBtn(ctx, 66, 78, 78, 20, isInt ? "SYNC: INT" : "SYNC: DAW", sk.boxBg, sk.boxText, sk.boxOutline);
std::snprintf(buf, sizeof(buf), "%.1f BPM", 60.0f + engine.params[kParamBpm] * 100.0f);
drawPillBtn(ctx, 148, 78, 78, 20, buf, sk.boxBg, sk.secTitle1, sk.boxOutline);
setHex(ctx, sk.labelNormal);
drawText(ctx, "MORPH (A <-> B)", 234, 92, 9.0f, true);
float mx = 326.0f, my = 79.0f, mw = 526.0f, mh = 18.0f;
drawBox(ctx, mx, my, mw, mh, 0xff0b0d10, sk.secTitle1, 0.95f, 1.0f);
for (int t = 1; t < 16; ++t) {
float tx = mx + (mw * float(t)) / 16.0f;
CGContextSetRGBStrokeColor(ctx, 1.0f, 1.0f, 1.0f, (t == 8) ? 0.55f : 0.22f);
CGContextSetLineWidth(ctx, (t == 8) ? 1.4f : 0.9f);
CGContextBeginPath(ctx); CGContextMoveToPoint(ctx, tx, my + 2.0f); CGContextAddLineToPoint(ctx, tx, my + mh - 2.0f); CGContextStrokePath(ctx);
}
float mVal = engine.params[kParamMorph];
setHex(ctx, sk.secTitle1, 0.38f);
CGContextFillRect(ctx, CGRectMake(mx + 1.0f, my + 1.0f, mw * mVal, mh - 2.0f));
float thumbX = mx + 2.0f + (mw - 22.0f) * mVal;
setHex(ctx, 0xff5a6270);
CGContextFillRect(ctx, CGRectMake(thumbX, my + 2.0f, 18.0f, mh - 4.0f));
setHex(ctx, sk.secTitle1);
CGContextFillRect(ctx, CGRectMake(thumbX + 8.0f, my + 3.0f, 2.5f, mh - 6.0f));
// 7. 16-Step Sequencer Pads (y=102..126)
float padW = float(UI_W - 16) / 16.0f;
for (int s = 0; s < 16; ++s) {
int gStep = selectedBar * 16 + s;
const PpcDubStep& st = engine.steps[gStep];
bool cur = (engine.currentStep == gStep);
float px = 8.0f + float(s) * padW;
uint32_t pBg = cur ? sk.secTitle1 : (st.active ? 0xff1e5631 : sk.boxBg);
drawBox(ctx, px + 1.0f, 102.0f, padW - 2.0f, 24.0f, pBg, st.locked ? 0xfffcc419 : sk.boxOutline, 0.92f, st.locked ? 1.8f : 0.9f);
setHex(ctx, (cur && st.active) ? 0xff090a0c : 0xffffffff);
std::snprintf(buf, sizeof(buf), "%d%s", gStep + 1, st.locked ? "L" : "");
drawText(ctx, buf, px + 14.0f, 118.0f, 9.5f, true);
}
// 8. Row 1: 8 Rotary Knobs (y=130..234) & Row 2: 9 Rotary Knobs incl. MASTER (y=236..340)
float kw1 = float(UI_W - 16 - 7 * 3) / 8.0f;
for (int i = 0; i < 8; ++i) {
drawRotaryKnob(ctx, 8.0f + float(i) * (kw1 + 3.0f), 130.0f, kw1, 102.0f, kRow1Params[i], kRow1Labels[i], false);
}
float kw2 = float(UI_W - 16 - 8 * 3) / 9.0f;
for (int i = 0; i < 9; ++i) {
drawRotaryKnob(ctx, 8.0f + float(i) * (kw2 + 3.0f), 235.0f, kw2, 102.0f, kRow2Params[i], kRow2Labels[i], (i >= 2 && i <= 5) || (i == 8));
}
// 9. Bottom Left: 8-Channel Dub Mixer Card (y=344..552)
float mixY = 344.0f, mixH = 208.0f, mixW = 408.0f;
drawBox(ctx, 8.0f, mixY, mixW, mixH, sk.cardBg, sk.cardBorder, 0.88f, 1.2f);
float chW = (mixW - 12.0f) / 8.0f;
for (int ch = 0; ch < 8; ++ch) {
int pId = kParamChChords + ch;
float cx = 14.0f + float(ch) * chW;
setHex(ctx, sk.labelNormal);
drawText(ctx, kMixerNames[ch], cx + 2.0f, mixY + 14.0f, 8.5f, true);
drawPillBtn(ctx, cx + 1.0f, mixY + 19.0f, chW - 6.0f, 15.0f, engine.chMute[ch] ? "MUTE" : "ON", engine.chMute[ch] ? 0xffc92a2a : 0xff2b8a3e, 0xffffffff, engine.chMute[ch] ? 0xffff8787 : sk.secTitle2);
float fTop = mixY + 38.0f, fH = 148.0f;
float val = engine.params[pId];
setHex(ctx, 0xff080a0d);
CGContextFillRect(ctx, CGRectMake(cx + 4.0f, fTop, 22.0f, fH));
setHex(ctx, (ch % 2 == 0) ? sk.secTitle1 : sk.secTitle2);
CGContextFillRect(ctx, CGRectMake(cx + 6.0f, fTop + fH * (1.0f - val), 18.0f, fH * val));
float pk = std::min(1.0f, std::sqrt(engine.chPeaks[ch]) * 1.45f);
setHex(ctx, 0xff050608);
CGContextFillRect(ctx, CGRectMake(cx + 30.0f, fTop, 8.0f, fH));
setHex(ctx, pk > 0.85f ? 0xffe03131 : 0xff39ff14);
CGContextFillRect(ctx, CGRectMake(cx + 31.0f, fTop + fH * (1.0f - pk), 6.0f, fH * pk));
std::snprintf(buf, sizeof(buf), "%.2f", val);
setHex(ctx, sk.boxText);
drawText(ctx, buf, cx + 5.0f, mixY + mixH - 6.0f, 8.5f, true);
}
// 10. Bottom Right: SerumVisualizerPanel (8-Band EQ + Dual 3D Wavetable + Triple LFO)
float visX = 422.0f, visW = float(UI_W) - visX - 8.0f;
drawBox(ctx, visX, mixY, visW, mixH, 0xff0b0d11, sk.secTitle1, 0.93f, 1.2f);
// 8-Band Dub EQ
float eqX = visX + 6.0f, eqY = mixY + 6.0f, eqW = visW - 12.0f, eqH = 58.0f;
drawBox(ctx, eqX, eqY, eqW, eqH, 0xff06080b, sk.secTitle2, 0.96f, 0.9f);
setHex(ctx, sk.secTitle2);
drawText(ctx, "8-BAND DUB EQ (MODULATABLE)", eqX + 6.0f, eqY + 11.0f, 8.5f, true);
static const char* eqF[8] = { "60", "120", "250", "500", "1k", "2.5k", "6k", "12k" };
float bw = eqW / 8.0f;
float zeroY = eqY + eqH * 0.52f;
CGContextSetRGBStrokeColor(ctx, 1.0f, 1.0f, 1.0f, 0.18f);
CGContextBeginPath(ctx); CGContextMoveToPoint(ctx, eqX, zeroY); CGContextAddLineToPoint(ctx, eqX + eqW, zeroY); CGContextStrokePath(ctx);
float eqPtsX[8], eqPtsY[8];
        float rTop = eqY + 13.0f, rBot = eqY + eqH - 12.0f;
        for (int i = 0; i < 8; ++i) {
            float norm = (engine.eqDb[i] + 24.0f) / 42.0f;
            float px = eqX + bw * (float(i) + 0.5f);
            float py = rBot - norm * (rBot - rTop);
            eqPtsX[i] = px; eqPtsY[i] = py;
            setHex(ctx, 0xff181c22, 0.95f);
            CGContextFillRect(ctx, CGRectMake(px - 2.0f, rTop, 4.0f, rBot - rTop));
            float y1 = std::min(zeroY, py), y2 = std::max(zeroY, py);
            setHex(ctx, 0xff39ff14, 0.85f);
            CGContextFillRect(ctx, CGRectMake(px - 1.5f, y1, 3.0f, std::max(1.5f, y2 - y1)));
        }
        CGContextSetRGBStrokeColor(ctx, 0.22f, 1.0f, 0.08f, 0.95f);
        CGContextSetLineWidth(ctx, 1.6f);
        CGContextBeginPath(ctx);
        for (int i = 0; i < 8; ++i) {
            if (i == 0) CGContextMoveToPoint(ctx, eqPtsX[i], eqPtsY[i]);
            else CGContextAddLineToPoint(ctx, eqPtsX[i], eqPtsY[i]);
        }
        CGContextStrokePath(ctx);
        for (int i = 0; i < 8; ++i) {
            setHex(ctx, 0xffffffff, 1.0f);
            CGContextFillRect(ctx, CGRectMake(eqPtsX[i] - 3.0f, eqPtsY[i] - 3.0f, 6.0f, 6.0f));
        }
for (int i = 0; i < 8; ++i) {
float px = eqX + bw * (float(i) + 0.5f);
setHex(ctx, 0xffffffff, 0.85f);
drawText(ctx, eqF[i], px - 9.0f, eqY + eqH - 3.0f, 8.0f, true);
}
// Dual 3D Wavetable Oscilloscopes (OSC A & OSC B)
float wtY = eqY + eqH + 6.0f, wtH = 84.0f, singleW = (eqW - 5.0f) * 0.5f;
static const char* wtNames[8] = { "HEAVENCHORD", "GIRIU DVASIOS", "BASICNOISE", "DIVE CRAFT", "SPLNCH TAPE", "JUNO-106", "RAW HYBRID", "RANDOM DRIFT" };
int wtIdx = int(engine.params[kParamWtBank] * 7.99f);
for (int wIdx = 0; wIdx < 2; ++wIdx) {
float wx = eqX + float(wIdx) * (singleW + 5.0f);
drawBox(ctx, wx, wtY, singleW, wtH, 0xff06080b, 0xfffcc419, 0.96f, 0.9f);
std::snprintf(buf, sizeof(buf), "%s%s", (wIdx == 0 ? "OSC A: " : "OSC B: "), wtNames[wtIdx]);
setHex(ctx, 0xff39ff14);
drawText(ctx, buf, wx + 6.0f, wtY + 12.0f, 8.5f, true);
int layers = is3DWave ? 9 : 1;
int actLayer = int(mVal * float(layers - 1));
for (int l = layers - 1; l >= 0; --l) {
float depth = float(l) / float(std::max(1, layers - 1));
float offX = depth * 14.0f;
float offY = (1.0f - depth) * 11.0f;
bool isFront = (l == actLayer);
if (isFront) { CGContextSetRGBStrokeColor(ctx, 0.22f, 1.0f, 0.08f, 1.0f); CGContextSetLineWidth(ctx, 1.8f); }
else { CGContextSetRGBStrokeColor(ctx, 0.99f, 0.77f, 0.10f, 0.18f + (1.0f - depth) * 0.25f); CGContextSetLineWidth(ctx, 0.9f); }
CGContextBeginPath(ctx);
for (int px = 0; px <= 36; ++px) {
float t = float(px) / 36.0f;
float cyc = t * (wIdx == 0 ? 2.0f : 3.0f) + animPhase * 0.08f;
float smp = engine.evalWaveVisual(wtIdx, wIdx, cyc, depth, mVal);
float xPos = wx + 6.0f + offX + t * (singleW - 26.0f);
float yPos = wtY + 42.0f + offY - smp * 18.0f;
if (px == 0) CGContextMoveToPoint(ctx, xPos, yPos); else CGContextAddLineToPoint(ctx, xPos, yPos);
}
CGContextStrokePath(ctx);
}
}
drawPillBtn(ctx, eqX + eqW - 48.0f, wtY + 3.0f, 44.0f, 14.0f, is3DWave ? "3D/2D" : "2D", 0xff1c1f26, 0xfffcc419, 0xfffcc419);
// Bottom Triple LFO Cards + WT Switcher (y = wtY + wtH + 6)
float lfoY = wtY + wtH + 6.0f, lfoH = 42.0f, lfoW = (eqW - 8.0f) / 3.0f;
const char* lfoTitles[3] = { "LFO 1: SINE -> CUTOFF", "LFO 2: TRI -> WT MORPH", "LFO 3: SAW -> CHORUS" };
for (int l = 0; l < 3; ++l) {
float lx = eqX + float(l) * (lfoW + 4.0f);
drawBox(ctx, lx, lfoY, lfoW, lfoH, 0xff080a0d, sk.cardBorder, 0.94f, 0.9f);
setHex(ctx, sk.secTitle1);
drawText(ctx, lfoTitles[l], lx + 5.0f, lfoY + 13.0f, 8.0f, true);
setHex(ctx, 0xff39ff14);
drawText(ctx, l == 0 ? "1 Bar | 0.35" : (l == 1 ? "2 Bars | 0.45" : "1/4 | 0.30"), lx + 5.0f, lfoY + 31.0f, 8.5f, true);
}
}
    void handleMouseDown(float x, float y, bool rightClick) {
        draggingParam = -1;
        draggingEqBand = -1;
        if (y >= 14 && y <= 40) {
            if (x >= 356 && x <= 376) { engine.loadPreset((engine.currentPreset + 19) % 20); return; }
            if (x >= 534 && x <= 554) { engine.loadPreset((engine.currentPreset + 1) % 20); return; }
            if (x >= 560 && x <= 684) { currentSkin = (currentSkin + 1) % 12; return; }
            if (x >= 690 && x <= 772) { engine.generatePattern(); return; }
            if (x >= 776 && x <= 848) { engine.mutatePattern(); return; }
        }
        if (y >= 54 && y <= 74) {
            for (int b = 0; b < 8; ++b) {
                if (x >= 8 + b * 66 && x <= 70 + b * 66) { selectedBar = b; return; }
            }
            if (x >= 540 && x <= 612) { engine.toggleBarLock(selectedBar); return; }
            if (x >= 616 && x <= 684) { engine.generateSingleBar(selectedBar); return; }
            if (x >= 688 && x <= 774) {
                int ev = (int(engine.params[kParamAutoEvolve] * 2.99f) + 1) % 3;
                engine.params[kParamAutoEvolve] = float(ev) / 2.5f + 0.05f;
                return;
            }
            if (x >= 778 && x <= 852) {
                int ln = (int(engine.params[kParamSeqLen] * 3.99f) + 1) % 4;
                engine.params[kParamSeqLen] = float(ln) / 3.5f + 0.05f;
                return;
            }
        }
        if (y >= 78 && y <= 98) {
            if (x >= 8 && x <= 62) { engine.params[kParamIntPlay] = (engine.params[kParamIntPlay] > 0.5f) ? 0.0f : 1.0f; return; }
            if (x >= 66 && x <= 144) { engine.params[kParamSyncMode] = (engine.params[kParamSyncMode] > 0.5f) ? 0.0f : 1.0f; return; }
            if (x >= 148 && x <= 226) { draggingParam = kParamBpm; dragStartY = y; dragStartVal = engine.params[kParamBpm]; return; }
            if (x >= 326 && x <= 852) {
                draggingParam = kParamMorph;
                engine.params[kParamMorph] = std::max(0.0f, std::min(1.0f, (x - 326.0f) / 526.0f));
                dragStartY = y; dragStartVal = engine.params[kParamMorph];
                return;
            }
        }
        if (y >= 102 && y <= 126 && x >= 8 && x <= UI_W - 8) {
            float padW = float(UI_W - 16) / 16.0f;
            int s = int((x - 8.0f) / padW);
            if (s >= 0 && s < 16) {
                int gStep = selectedBar * 16 + s;
                if (rightClick) engine.toggleStepLock(gStep);
                else engine.toggleStepActive(gStep);
                return;
            }
        }
        if (y >= 130 && y <= 232 && x >= 8 && x <= UI_W - 8) {
            float kw1 = float(UI_W - 16 - 7 * 3) / 8.0f;
            int col = int((x - 8.0f) / (kw1 + 3.0f));
            if (col >= 0 && col < 8) { draggingParam = kRow1Params[col]; dragStartY = y; dragStartVal = engine.params[draggingParam]; return; }
        }
        if (y >= 235 && y <= 337 && x >= 8 && x <= UI_W - 8) {
            float kw2 = float(UI_W - 16 - 8 * 3) / 9.0f;
            int col = int((x - 8.0f) / (kw2 + 3.0f));
            if (col >= 0 && col < 9) { draggingParam = kRow2Params[col]; dragStartY = y; dragStartVal = engine.params[draggingParam]; return; }
        }
        if (y >= 360 && y <= 381 && x >= 14 && x <= 410) {
            float chW = (408.0f - 12.0f) / 8.0f;
            int ch = int((x - 14.0f) / chW);
            if (ch >= 0 && ch < 8) {
                engine.chMute[ch] = !engine.chMute[ch];
                return;
            }
        }
        if (y >= 382 && y <= 530 && x >= 14 && x <= 410) {
            float chW = (408.0f - 12.0f) / 8.0f;
            int ch = int((x - 14.0f) / chW);
            if (ch >= 0 && ch < 8) {
                draggingParam = kParamChChords + ch;
                engine.params[draggingParam] = std::max(0.0f, std::min(1.0f, 1.0f - (y - 382.0f) / 148.0f));
                dragStartY = y; dragStartVal = engine.params[draggingParam];
                return;
            }
        }
                if (x >= 428.0f && x <= 846.0f && y >= 350.0f && y <= 408.0f) {
            int band = int((x - 428.0f) / (418.0f / 8.0f));
            if (band >= 0 && band < 8) {
                draggingEqBand = band;
                float norm = std::max(0.0f, std::min(1.0f, (396.0f - y) / 33.0f));
                engine.setEqBand(band, -24.0f + norm * 42.0f);
                return;
            }
        }
        if (x >= 798 && x <= 846 && y >= 416 && y <= 434) { is3DWave = !is3DWave; return; }
        if (x >= 428 && x <= 846 && y >= 414 && y <= 498) {
            int wt = (int(engine.params[kParamWtBank] * 7.99f) + 1) % 8;
            engine.params[kParamWtBank] = float(wt) / 7.5f + 0.02f;
        }
    }

    void handleMouseDrag(float x, float y) {
        if (draggingEqBand >= 0) {
            float norm = std::max(0.0f, std::min(1.0f, (396.0f - y) / 33.0f));
            engine.setEqBand(draggingEqBand, -24.0f + norm * 42.0f);
            return;
        }

        if (draggingParam < 0) return;
        if (draggingParam == kParamMorph && x >= 326 && x <= 852) {
            engine.params[kParamMorph] = std::max(0.0f, std::min(1.0f, (x - 326.0f) / 526.0f));
            return;
        }
        float delta = (dragStartY - y) / 95.0f;
        engine.params[draggingParam] = std::max(0.0f, std::min(1.0f, dragStartVal + delta));
    }
    static pascal OSStatus viewEventProc(EventHandlerCallRef, EventRef event, void* userData) {
        DreamDubPpcPlugin* self = (DreamDubPpcPlugin*)userData;
        if (!self) return eventNotHandledErr;
        if (GetEventKind(event) == kEventControlDraw) {
            CGContextRef ctx = NULL;
            GetEventParameter(event, kEventParamCGContextRef, typeCGContextRef, NULL, sizeof(ctx), NULL, &ctx);
            if (ctx) { self->paintUI(ctx); CGContextFlush(ctx); }
            return noErr;
        }
        return eventNotHandledErr;
    }

    static pascal OSStatus winEventProc(EventHandlerCallRef, EventRef event, void* userData) {
        DreamDubPpcPlugin* self = (DreamDubPpcPlugin*)userData;
        if (!self || !self->hostWindow) return eventNotHandledErr;
        UInt32 kind = GetEventKind(event);
        HIPoint pt = { 0.0f, 0.0f };
        if (GetEventParameter(event, kEventParamMouseLocation, typeHIPoint, NULL, sizeof(pt), NULL, &pt) == noErr) {
            Rect cR;
            GetWindowBounds(self->hostWindow, kWindowContentRgn, &cR);
            pt.x -= float(cR.left);
            pt.y -= float(cR.top);
        } else {
            GetEventParameter(event, kEventParamWindowMouseLocation, typeHIPoint, NULL, sizeof(pt), NULL, &pt);
        }
        if (kind == kEventMouseDown) {
            EventMouseButton btn = kEventMouseButtonPrimary;
            GetEventParameter(event, kEventParamMouseButton, typeMouseButton, NULL, sizeof(btn), NULL, &btn);
            self->handleMouseDown(pt.x, pt.y, btn == kEventMouseButtonSecondary);
            self->redrawNow();
            return noErr;
        } else if (kind == kEventMouseDragged) {
            self->handleMouseDrag(pt.x, pt.y);
            self->redrawNow();
            return noErr;
        } else if (kind == kEventMouseUp) {
            self->draggingParam = -1; self->draggingEqBand = -1;
        self->draggingEqBand = -1;
            return noErr;
        }
        return eventNotHandledErr;
    }

    static intptr_t dispatchProc(AEffect* e, int32_t op, int32_t idx, intptr_t val, void* ptr, float opt) {
        DreamDubPpcPlugin* self = (DreamDubPpcPlugin*)e->object;
        switch (op) {
            case effOpen: return 0;
            case effClose: delete self; return 0;
            case effSetProgram: self->engine.loadPreset(idx); return 0;
            case effGetProgram: return self->engine.currentPreset;
            case effGetProgramName: std::strncpy((char*)ptr, kPresetNames[self->engine.currentPreset], 24); return 0;
            case effGetProgramNameIndexed:
                if (idx >= 0 && idx < 20) { std::strncpy((char*)ptr, kPresetNames[idx], 24); return 1; }
                return 0;
            case effGetParamName:
                if (idx >= 0 && idx < kNumParams) std::snprintf((char*)ptr, 16, "Param %d", idx + 1);
                return 0;
            case effGetParamDisplay:
                if (idx >= 0 && idx < kNumParams) std::snprintf((char*)ptr, 16, "%.2f", self->engine.params[idx]);
                return 0;
            case effSetSampleRate: self->engine.prepare(double(opt)); return 0;
            case effEditGetRect: *(ERect**)ptr = &self->editorRect; return 1;
            case effEditOpen: self->openEditor(ptr); return 1;
            case effEditClose: self->closeEditor(); return 0;
            case effEditIdle: return 0;
            case effProcessEvents: {
                VstEvents* evs = (VstEvents*)ptr;
                if (evs) {
                    for (int i = 0; i < evs->numEvents; ++i) {
                        if (evs->events[i] && evs->events[i]->type == kVstMidiType) {
                            unsigned char* d = (unsigned char*)evs->events[i]->data;
                            if ((d[0] & 0xF0) == 0x90 && d[2] > 0)
                                self->engine.noteOn(d[1] & 0x7F, float(d[2]) / 127.0f);
                        }
                    }
                }
                return 1;
            }
            case effGetOutputProperties: {
                if (idx >= 0 && idx < 18 && ptr) {
                    VstPinProperties* props = (VstPinProperties*)ptr;
                    std::memset(props, 0, sizeof(VstPinProperties));
                    static const char* outNames[9] = { "Main Mix", "1-Chords", "2-Sub", "3-Rain", "4-Vinyl", "5-Perc", "6-Hats", "7-Delay", "8-Reverb" };
                    std::snprintf(props->label, 63, "%s %s", outNames[idx / 2], (idx % 2 == 0) ? "L" : "R");
                    props->flags = kVstPinIsActive | ((idx % 2 == 0) ? kVstPinIsStereo : 0);
                    return 1;
                }
                return 0;
            }
            case effGetPlugCategory: return kPlugCategSynth;
            case effGetEffectName: std::strncpy((char*)ptr, "Dream Dub Chords Station", 31); return 1;
            case effGetVendorString: std::strncpy((char*)ptr, "sCRAM pROJECT", 31); return 1;
            case effGetProductString: std::strncpy((char*)ptr, "Dream Dub Chords Station", 31); return 1;
            case effGetVendorVersion: return 1100;
            case effCanDo:
                if (ptr && (!std::strcmp((char*)ptr, "receiveVstEvents") || !std::strcmp((char*)ptr, "receiveVstMidiEvent") || !std::strcmp((char*)ptr, "receiveVstTimeInfo")))
                    return 1;
                return 0;
            case effGetVstVersion: return 2400;
            default: return 0;
        }
    }

    static void processProc(AEffect* e, float**, float** outputs, int32_t sampleFrames) {
        DreamDubPpcPlugin* self = (DreamDubPpcPlugin*)e->object;
        double hostBpm = 122.0;
        bool hostPlay = false, hasHost = false;
        if (self->hostCallback) {
            VstTimeInfo* ti = (VstTimeInfo*)self->hostCallback(e, audioMasterGetTime, 0, kVstTempoValid | kVstTransportPlaying, NULL, 0.0f);
            if (ti) {
                hasHost = true;
                if (ti->flags & kVstTempoValid) hostBpm = ti->tempo;
                hostPlay = (ti->flags & kVstTransportPlaying) != 0;
            }
        }
        self->engine.processMulti(outputs, e->numOutputs, sampleFrames, hostBpm, hostPlay, hasHost);
    }

    static void setParamProc(AEffect* e, int32_t idx, float val) {
        DreamDubPpcPlugin* self = (DreamDubPpcPlugin*)e->object;
        if (idx >= 0 && idx < kNumParams) self->engine.params[idx] = val;
    }

    static float getParamProc(AEffect* e, int32_t idx) {
        DreamDubPpcPlugin* self = (DreamDubPpcPlugin*)e->object;
        return (idx >= 0 && idx < kNumParams) ? self->engine.params[idx] : 0.0f;
    }
};

extern "C" __attribute__((visibility("default"))) AEffect* VSTPluginMain(audioMasterCallback audioMaster) {
    if (!audioMaster || !audioMaster(NULL, audioMasterVersion, 0, 0, NULL, 0.0f)) return NULL;
    DreamDubPpcPlugin* plugin = new DreamDubPpcPlugin(audioMaster);
    return &plugin->effect;
}

extern "C" __attribute__((visibility("default"))) AEffect* main_macho(audioMasterCallback audioMaster) {
    return VSTPluginMain(audioMaster);
}
