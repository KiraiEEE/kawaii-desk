// ==WindhawkMod==
// @id              kawaii-desk-pet
// @name            Kawaii Desk Pet
// @description     A floating animated anime girl pet for your desktop: gentle motion, visual effects, booru tag filtering and an optional NSFW mode
// @version         1.1.0
// @author          KiraiEEE
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lgdiplus -lshell32
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# Kawaii Desk Pet

A floating animated anime girl that hovers over your desktop, gently bobbing
while animating. Pictures are pre-composed sprite sheets harvested from booru
imageboards (safebooru, konachan, yande.re, tbib), filtered to girls only.

## Interactions

* **Drag** the pet with the left mouse button; the position is remembered.
* **Right-click** for a menu: next picture, pause, save the picture, open its
  booru page, or exit.
* Clicks pass through transparent pixels of the sprite.

## Filtering

Preferred and negative booru tags narrow the picture pool. NSFW pictures are
kept separate and only shown when the NSFW option is enabled (off by default).
Transparent-background pictures are preferred when that option is on.

Sprite sheets live in `mod-storage\kawaii-desk-pet\frames\` and are produced
by the harvest scripts shipped with this project.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- SizePercent: 100
  $name: Size
  $description: >-
    Size in percent of the original picture (30-200). Automatically capped so
    the pet never takes over the screen.
- OpacityPercent: 100
  $name: Opacity
  $description: Overall opacity in percent (20-100).
- AlwaysOnTop: true
  $name: Always on top
  $description: Keep the pet above other windows.
- KeepOnScreen: true
  $name: Keep on screen
  $description: Never let the pet overflow past the edge of the screen.
- FloatEnabled: true
  $name: Gentle floating
  $description: Bob the pet gently up and down.
- FloatAmplitude: 9
  $name: Floating amplitude
  $description: How many pixels the pet bobs up and down (0-40).
- FloatSpeed: 50
  $name: Floating speed
  $description: Speed of the floating motion (10-200).
- AutoSwitch: true
  $name: Cycle pictures
  $description: Automatically switch to another girl from time to time.
- SwitchSeconds: 15
  $name: Switch interval
  $description: Seconds before switching to the next picture (5-300).
- TransparentOnly: true
  $name: Transparent backgrounds only
  $description: >-
    Prefer pictures with a transparent background so the desktop shows
    through. Falls back to all pictures when none match.
- NsfwEnabled: false
  $name: Allow NSFW pictures
  $description: Show NSFW pictures from the pool. Off by default.
- PreferredTags: ''
  $name: Preferred booru tags
  $description: >-
    Comma-separated tags; only girls matching at least one are shown.
    Example: catgirl,neko,twintails. Empty allows everything.
- NegativeTags: ''
  $name: Negative booru tags
  $description: >-
    Comma-separated tags; girls matching any of them are never shown.
    Example: glasses,swimsuit.
- FadeInEffect: true
  $name: Fade-in effect
  $description: Smoothly fade in when a new picture appears.
- WobbleEffect: true
  $name: Wobble effect
  $description: A gentle side-to-side tilt.
- BreathEffect: false
  $name: Breathing effect
  $description: A subtle pulsing scale.
- ShadowEffect: true
  $name: Drop shadow
  $description: A soft shadow behind the pet.
- HeartsEffect: true
  $name: Floating hearts
  $description: Little hearts drifting up from the pet.
*/
// ==/WindhawkModSettings==

#ifndef WH_MOD_ID
#define WH_MOD_ID L"kawaii-desk-pet"
#endif
#ifndef WH_MOD_VERSION
#define WH_MOD_VERSION L"1.1.0"
#endif

#include <windhawk_api.h>

#include <windowsx.h>
#include <gdiplus.h>
#include <shlobj.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <random>
#include <string>
#include <vector>

namespace {

constexpr UINT_PTR kTimerId = 1;
constexpr UINT kTimerIntervalMs = 40;
constexpr float kBaseFloatSpeed = 0.0011f;
constexpr float kPi = 3.14159265f;
constexpr int kFadeMs = 300;
constexpr int kPadX = 24;
constexpr int kPadBottom = 24;
constexpr int kPadTop = 24;
constexpr int kPadTopHearts = 90;
constexpr int kMaxHearts = 16;
constexpr int kHeartSpawnMs = 600;
constexpr int kScreenUsageCapPercent = 40;
constexpr int kDefaultMarginX = 20;
constexpr int kDefaultMarginY = 40;
constexpr BYTE kHitAlphaThreshold = 16;
constexpr wchar_t kWindowClassName[] = L"KawaiiDeskPetWindowClass";
constexpr wchar_t kInstanceMutexName[] = L"KawaiiDeskPetInstanceMutex";
constexpr wchar_t kPlacementFileName[] = L"placement.txt";
constexpr UINT kMsgSettingsChanged = WM_APP + 1;

struct Settings {
    int sizePercent = 100;
    int opacityPercent = 100;
    bool alwaysOnTop = true;
    bool keepOnScreen = true;
    bool floatEnabled = true;
    int floatAmplitude = 9;
    int floatSpeed = 50;
    bool autoSwitch = true;
    int switchSeconds = 15;
    bool transparentOnly = true;
    bool nsfwEnabled = false;
    std::wstring preferredTags;
    std::wstring negativeTags;
    bool fadeIn = true;
    bool wobble = true;
    bool breath = false;
    bool shadow = true;
    bool hearts = true;
};

struct Anim {
    std::wstring sheetFile;
    int cols = 1;
    int rows = 1;
    int fw = 0;
    int fh = 0;
    int n = 0;
    std::vector<int> delays;
    std::vector<std::wstring> tags;
    std::wstring sourceUrl;
};

struct Heart {
    float x;
    float y;
    float vx;
    float vy;
    int age;
    int life;
};

Settings g_settings;
std::vector<std::wstring> g_preferredTags;
std::vector<std::wstring> g_negativeTags;

std::vector<Anim> g_anims;
std::vector<int> g_visible;
std::wstring g_storageDir;

HWND g_hwnd = nullptr;
HANDLE g_thread = nullptr;
DWORD g_tid = 0;
HANDLE g_readyEvent = nullptr;
HANDLE g_instanceMutex = nullptr;
ULONG_PTR g_gdiplusToken = 0;

std::vector<Gdiplus::Bitmap*> g_frames;
int g_curAnim = -1;
int g_frame = 0;
int g_frameAge = 0;
int g_dwellMs = 0;
bool g_paused = false;
ULONGLONG g_fadeStart = 0;

HDC g_memDC = nullptr;
HBITMAP g_dib = nullptr;
void* g_dibBits = nullptr;
int g_sw = 0;
int g_sh = 0;
int g_contentW = 0;
int g_contentH = 0;
int g_padTop = kPadTop;

float g_phase = 0.0f;
int g_x = 0;
int g_y = 0;
bool g_dragging = false;
int g_grabDX = 0;
int g_grabDY = 0;
bool g_userPlaced = false;
ULONGLONG g_lastTick = 0;

Heart g_hearts[kMaxHearts];
int g_heartCount = 0;
int g_heartSpawnAcc = 0;
Gdiplus::Font* g_heartFont = nullptr;

std::mt19937 g_rng{std::random_device{}()};

int ClampInt(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

int SettingInt(const wchar_t* name, int def, int lo, int hi) {
    int v = Wh_GetIntSetting(name);
    if (v < lo || v > hi) {
        return def;
    }
    return v;
}

bool SettingBool(const wchar_t* name, bool def) {
    int v = Wh_GetIntSetting(name);
    if (v != 0 && v != 1) {
        return def;
    }
    return v != 0;
}

std::wstring SettingString(const wchar_t* name) {
    PCWSTR value = Wh_GetStringSetting(name);
    if (!value) {
        return std::wstring();
    }
    std::wstring copy = value;
    Wh_FreeStringSetting(value);
    return copy;
}

std::wstring ToLowerAscii(const std::wstring& s) {
    std::wstring out = s;
    for (auto& c : out) {
        if (c >= L'A' && c <= L'Z') {
            c = c - L'A' + L'a';
        }
    }
    return out;
}

std::vector<std::wstring> ParseTagList(const std::wstring& raw) {
    std::vector<std::wstring> out;
    size_t start = 0;
    while (start <= raw.size()) {
        size_t pos = raw.find(L',', start);
        if (pos == std::wstring::npos) {
            pos = raw.size();
        }
        std::wstring item = raw.substr(start, pos - start);
        size_t b = item.find_first_not_of(L" \t");
        size_t e = item.find_last_not_of(L" \t");
        if (b != std::wstring::npos) {
            out.push_back(ToLowerAscii(item.substr(b, e - b + 1)));
        }
        start = pos + 1;
    }
    return out;
}

void LoadSettings() {
    g_settings.sizePercent = SettingInt(L"SizePercent", 100, 30, 200);
    g_settings.opacityPercent = SettingInt(L"OpacityPercent", 100, 20, 100);
    g_settings.alwaysOnTop = SettingBool(L"AlwaysOnTop", true);
    g_settings.keepOnScreen = SettingBool(L"KeepOnScreen", true);
    g_settings.floatEnabled = SettingBool(L"FloatEnabled", true);
    g_settings.floatAmplitude = SettingInt(L"FloatAmplitude", 9, 0, 40);
    g_settings.floatSpeed = SettingInt(L"FloatSpeed", 50, 10, 200);
    g_settings.autoSwitch = SettingBool(L"AutoSwitch", true);
    g_settings.switchSeconds = SettingInt(L"SwitchSeconds", 15, 5, 300);
    g_settings.transparentOnly = SettingBool(L"TransparentOnly", true);
    g_settings.nsfwEnabled = SettingBool(L"NsfwEnabled", false);
    g_settings.preferredTags = SettingString(L"PreferredTags");
    g_settings.negativeTags = SettingString(L"NegativeTags");
    g_settings.fadeIn = SettingBool(L"FadeInEffect", true);
    g_settings.wobble = SettingBool(L"WobbleEffect", true);
    g_settings.breath = SettingBool(L"BreathEffect", false);
    g_settings.shadow = SettingBool(L"ShadowEffect", true);
    g_settings.hearts = SettingBool(L"HeartsEffect", true);

    g_preferredTags = ParseTagList(g_settings.preferredTags);
    g_negativeTags = ParseTagList(g_settings.negativeTags);
}

std::vector<std::string> SplitAscii(const std::string& s, char sep) {
    std::vector<std::string> out;
    size_t start = 0;
    while (true) {
        size_t pos = s.find(sep, start);
        if (pos == std::string::npos) {
            out.push_back(s.substr(start));
            break;
        }
        out.push_back(s.substr(start, pos - start));
        start = pos + 1;
    }
    return out;
}

bool AnimHasTag(const Anim& anim, const std::wstring& tag) {
    for (const auto& t : anim.tags) {
        if (t == tag) {
            return true;
        }
    }
    return false;
}

bool AnimMatchesAny(const Anim& anim, const std::vector<std::wstring>& tags) {
    for (const auto& tag : tags) {
        if (AnimHasTag(anim, tag)) {
            return true;
        }
    }
    return false;
}

bool AnimIsNsfw(const Anim& anim) {
    return AnimHasTag(anim, L"nsfw");
}

bool AnimIsTransparent(const Anim& anim) {
    for (const auto& t : anim.tags) {
        if (t.find(L"transparent") != std::wstring::npos) {
            return true;
        }
    }
    return false;
}

void BuildVisibleList() {
    std::vector<int> list;
    list.reserve(g_anims.size());
    for (int i = 0; i < (int)g_anims.size(); i++) {
        list.push_back(i);
    }

    auto filter = [&](auto predicate) {
        std::vector<int> kept;
        kept.reserve(list.size());
        for (int i : list) {
            if (predicate(g_anims[i])) {
                kept.push_back(i);
            }
        }
        if (!kept.empty()) {
            list = std::move(kept);
        } else {
            Wh_Log(L"filter emptied the pool, keeping previous %u pictures",
                   (unsigned)list.size());
        }
    };

    if (!g_settings.nsfwEnabled) {
        filter([](const Anim& a) { return !AnimIsNsfw(a); });
    }
    if (g_settings.transparentOnly) {
        filter([](const Anim& a) { return AnimIsTransparent(a); });
    }
    if (!g_preferredTags.empty()) {
        filter([](const Anim& a) { return AnimMatchesAny(a, g_preferredTags); });
    }
    if (!g_negativeTags.empty()) {
        filter([](const Anim& a) { return !AnimMatchesAny(a, g_negativeTags); });
    }

    g_visible = std::move(list);
    Wh_Log(L"visible pictures: %u of %u (nsfw=%d transparentOnly=%d)",
           (unsigned)g_visible.size(), (unsigned)g_anims.size(),
           (int)g_settings.nsfwEnabled, (int)g_settings.transparentOnly);
}

bool LoadIndex() {
    wchar_t buffer[1024] = {};
    size_t len = Wh_GetModStoragePath(buffer, ARRAYSIZE(buffer));
    if (len == 0) {
        Wh_Log(L"Wh_GetModStoragePath failed");
        return false;
    }
    g_storageDir.assign(buffer, len);

    std::wstring indexPath = g_storageDir + L"\\frames\\index.txt";
    std::ifstream file(indexPath.c_str());
    if (!file) {
        Wh_Log(L"index.txt not found in %s", g_storageDir.c_str());
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        auto parts = SplitAscii(line, '|');
        if (parts.size() < 7) {
            continue;
        }
        Anim anim;
        anim.sheetFile.assign(parts[0].begin(), parts[0].end());
        try {
            anim.cols = std::stoi(parts[1]);
            anim.rows = std::stoi(parts[2]);
            anim.fw = std::stoi(parts[3]);
            anim.fh = std::stoi(parts[4]);
            anim.n = std::stoi(parts[5]);
        } catch (...) {
            continue;
        }
        for (const auto& d : SplitAscii(parts[6], ',')) {
            try {
                anim.delays.push_back(std::stoi(d));
            } catch (...) {
            }
        }
        if (anim.n <= 0 || anim.fw <= 0 || anim.fh <= 0 || anim.cols <= 0 ||
            anim.delays.empty()) {
            continue;
        }
        if (parts.size() >= 8) {
            for (const auto& t : SplitAscii(parts[7], ',')) {
                if (!t.empty()) {
                    anim.tags.push_back(ToLowerAscii(
                        std::wstring(t.begin(), t.end())));
                }
            }
        }
        if (parts.size() >= 9) {
            anim.sourceUrl.assign(parts[8].begin(), parts[8].end());
        }
        g_anims.push_back(std::move(anim));
    }
    Wh_Log(L"loaded %u animations", (unsigned)g_anims.size());
    return !g_anims.empty();
}

void FreeFrames() {
    for (auto* frame : g_frames) {
        delete frame;
    }
    g_frames.clear();
    g_curAnim = -1;
}

void FreeSurface() {
    if (g_memDC) {
        DeleteDC(g_memDC);
        g_memDC = nullptr;
    }
    if (g_dib) {
        DeleteObject(g_dib);
    }
    g_dib = nullptr;
    g_dibBits = nullptr;
    g_sw = 0;
    g_sh = 0;
}

bool EnsureSurface(int w, int h) {
    if (g_memDC && g_sw == w && g_sh == h) {
        return true;
    }
    FreeSurface();
    g_memDC = CreateCompatibleDC(nullptr);
    if (!g_memDC) {
        Wh_Log(L"CreateCompatibleDC failed: %d", GetLastError());
        return false;
    }
    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    g_dib = CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS, &g_dibBits, nullptr, 0);
    if (!g_dib || !g_dibBits) {
        Wh_Log(L"CreateDIBSection failed: %d", GetLastError());
        FreeSurface();
        return false;
    }
    SelectObject(g_memDC, g_dib);
    g_sw = w;
    g_sh = h;
    return true;
}

float CurrentScale() {
    float scale = g_settings.sizePercent / 100.0f;
    RECT workArea = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
    int availW = workArea.right - workArea.left - 2 * kPadX;
    int availH = workArea.bottom - workArea.top - kPadTopHearts - kPadBottom;
    const Anim& anim = g_anims[g_curAnim];
    if (anim.fw > 0 && availW * 100 / anim.fw < kScreenUsageCapPercent) {
        scale = (float)(availW * kScreenUsageCapPercent) / (anim.fw * 100);
    }
    if (anim.fh > 0 && availH * 100 / anim.fh < kScreenUsageCapPercent) {
        float cap = (float)(availH * kScreenUsageCapPercent) / (anim.fh * 100);
        if (cap < scale) {
            scale = cap;
        }
    }
    return scale;
}

void LayoutSurface() {
    const Anim& anim = g_anims[g_curAnim];
    float scale = CurrentScale();
    g_contentW = std::max(1, (int)std::lround(anim.fw * scale));
    g_contentH = std::max(1, (int)std::lround(anim.fh * scale));
    g_padTop = g_settings.hearts ? kPadTopHearts : kPadTop;
    int w = g_contentW + 2 * kPadX;
    int h = g_padTop + g_contentH + kPadBottom;
    EnsureSurface(w, h);
}

void DrawHearts(Gdiplus::Graphics& gfx) {
    if (!g_heartFont) {
        return;
    }
    for (int i = 0; i < g_heartCount; i++) {
        const Heart& h = g_hearts[i];
        float t = (float)h.age / h.life;
        float a = t < 0.25f ? t / 0.25f : (1.0f - t) / 0.75f;
        if (a <= 0.0f) {
            continue;
        }
        Gdiplus::SolidBrush brush(Gdiplus::Color(
            (BYTE)(a * 230.0f), 255, 95, 160));
        gfx.DrawString(L"♥", -1, g_heartFont, Gdiplus::PointF(h.x, h.y),
                       &brush);
    }
}

void RenderFrame(int fi) {
    if (!g_dibBits || g_curAnim < 0 || fi < 0 || fi >= (int)g_frames.size()) {
        return;
    }

    Gdiplus::Bitmap surface(g_sw, g_sh, g_sw * 4, PixelFormat32bppPARGB,
                            static_cast<BYTE*>(g_dibBits));
    Gdiplus::Graphics gfx(&surface);
    gfx.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
    gfx.Clear(Gdiplus::Color(0, 0, 0, 0));
    gfx.SetCompositingMode(Gdiplus::CompositingModeSourceOver);

    float breathScale = g_settings.breath
                            ? 1.0f + 0.03f * std::sin(g_phase * 1.7f)
                            : 1.0f;
    int w = std::max(1, (int)std::lround(g_contentW * breathScale));
    int h = std::max(1, (int)std::lround(g_contentH * breathScale));
    int cx = kPadX + (g_sw - 2 * kPadX - w) / 2;
    int cy = g_padTop + (g_sh - g_padTop - kPadBottom - h) / 2;

    if (g_settings.shadow) {
        Gdiplus::ColorMatrix matrix = {};
        matrix.m[3][3] = 0.45f;
        Gdiplus::ImageAttributes attrs;
        attrs.SetColorMatrix(&matrix);
        gfx.DrawImage(g_frames[fi],
                      Gdiplus::Rect(cx + 5, cy + 6, w, h), 0, 0,
                      g_anims[g_curAnim].fw, g_anims[g_curAnim].fh,
                      Gdiplus::UnitPixel, &attrs);
    }

    Gdiplus::GraphicsState state = gfx.Save();
    if (g_settings.wobble) {
        float angle = std::sin(g_phase * 1.3f) * 3.0f;
        gfx.TranslateTransform(cx + w / 2.0f, cy + h / 2.0f);
        gfx.RotateTransform(angle);
        gfx.TranslateTransform(-(cx + w / 2.0f), -(cy + h / 2.0f));
    }
    bool scaled = w != g_anims[g_curAnim].fw || h != g_anims[g_curAnim].fh;
    gfx.SetInterpolationMode(scaled ? Gdiplus::InterpolationModeHighQualityBicubic
                                    : Gdiplus::InterpolationModeNearestNeighbor);
    gfx.DrawImage(g_frames[fi], Gdiplus::Rect(cx, cy, w, h), 0, 0,
                  g_anims[g_curAnim].fw, g_anims[g_curAnim].fh,
                  Gdiplus::UnitPixel);
    gfx.Restore(state);

    DrawHearts(gfx);
}

void Reposition() {
    RECT workArea = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
    g_x = workArea.right - g_sw - kDefaultMarginX;
    g_y = workArea.bottom - g_sh - kDefaultMarginY;
}

int BobAmplitude() {
    return g_settings.floatEnabled ? g_settings.floatAmplitude : 0;
}

void ClampToWorkArea() {
    RECT workArea = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
    int amp = BobAmplitude();
    int loX = workArea.left;
    int hiX = workArea.right - g_sw;
    int loY = workArea.top + amp;
    int hiY = workArea.bottom - g_sh - amp;
    if (hiX < loX) {
        g_x = workArea.left;
    } else {
        g_x = ClampInt(g_x, loX, hiX);
    }
    if (hiY < loY) {
        g_y = workArea.top;
    } else {
        g_y = ClampInt(g_y, loY, hiY);
    }
}

int FloatOffsetPx() {
    if (!g_settings.floatEnabled) {
        return 0;
    }
    return (int)std::round(std::sin(g_phase) * g_settings.floatAmplitude);
}

BYTE CurrentWindowAlpha() {
    float fade = 1.0f;
    if (g_settings.fadeIn) {
        ULONGLONG elapsed = GetTickCount64() - g_fadeStart;
        if (elapsed < kFadeMs) {
            fade = (float)elapsed / kFadeMs;
        }
    }
    int alpha = (int)std::lround(g_settings.opacityPercent * fade * 2.55f);
    return (BYTE)ClampInt(alpha, 1, 255);
}

void Present() {
    if (!g_hwnd || !g_memDC || g_sw <= 0) {
        return;
    }
    ClampToWorkArea();
    POINT pos = {g_x, g_y + FloatOffsetPx()};
    if (g_settings.keepOnScreen) {
        RECT workArea = {};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
        pos.x = ClampInt(pos.x, workArea.left, std::max(workArea.left, workArea.right - g_sw));
        pos.y = ClampInt(pos.y, workArea.top, std::max(workArea.top, workArea.bottom - g_sh));
    }
    SIZE size = {g_sw, g_sh};
    POINT origin = {0, 0};
    BLENDFUNCTION blend = {};
    blend.BlendOp = AC_SRC_OVER;
    blend.SourceConstantAlpha = CurrentWindowAlpha();
    blend.AlphaFormat = AC_SRC_ALPHA;
    UpdateLayeredWindow(g_hwnd, nullptr, &pos, &size, g_memDC, &origin, 0,
                        &blend, ULW_ALPHA);
}

int PickNextVisible() {
    if (g_visible.size() <= 1) {
        return g_curAnim;
    }
    std::uniform_int_distribution<size_t> dist(0, g_visible.size() - 1);
    int idx = g_curAnim;
    for (int tries = 0; tries < 16 && idx == g_curAnim; tries++) {
        idx = g_visible[dist(g_rng)];
    }
    return idx;
}

bool LoadAnim(int idx) {
    if (idx < 0 || idx >= (int)g_anims.size()) {
        return false;
    }
    const Anim& anim = g_anims[idx];
    std::wstring path = g_storageDir + L"\\frames\\" + anim.sheetFile;
    Gdiplus::Bitmap sheet(path.c_str());
    if (sheet.GetLastStatus() != Gdiplus::Ok) {
        Wh_Log(L"failed to load %s", path.c_str());
        return false;
    }
    std::vector<Gdiplus::Bitmap*> frames;
    for (int i = 0; i < anim.n; i++) {
        int cx = (i % anim.cols) * anim.fw;
        int cy = (i / anim.cols) * anim.fh;
        Gdiplus::Bitmap* frame =
            sheet.Clone(cx, cy, anim.fw, anim.fh, PixelFormat32bppARGB);
        if (!frame || frame->GetLastStatus() != Gdiplus::Ok) {
            delete frame;
            for (auto* f : frames) {
                delete f;
            }
            Wh_Log(L"frame clone failed for %s", anim.sheetFile.c_str());
            return false;
        }
        frames.push_back(frame);
    }
    if (frames.empty()) {
        return false;
    }

    FreeFrames();
    g_frames = std::move(frames);
    g_curAnim = idx;
    g_frame = 0;
    g_frameAge = 0;
    g_dwellMs = 0;
    g_fadeStart = GetTickCount64();
    LayoutSurface();
    RenderFrame(0);
    return true;
}

void SwitchToAnim(int idx) {
    int oldW = g_sw;
    int oldH = g_sh;
    float oldCenterX = (float)g_x + oldW / 2;
    float oldCenterY = (float)g_y + oldH / 2;
    if (!LoadAnim(idx)) {
        return;
    }
    if (g_userPlaced && oldW > 0 && oldH > 0) {
        g_x = (int)(oldCenterX - g_sw / 2);
        g_y = (int)(oldCenterY - g_sh / 2);
    } else {
        Reposition();
    }
    Present();
}

bool IsCurrentVisible() {
    for (int i : g_visible) {
        if (i == g_curAnim) {
            return true;
        }
    }
    return false;
}

void LoadPlacement() {
    std::ifstream file((g_storageDir + L"\\" + kPlacementFileName).c_str());
    int x = 0;
    int y = 0;
    if (file >> x >> y) {
        g_x = x;
        g_y = y;
        g_userPlaced = true;
    }
}

void SavePlacement() {
    if (!g_userPlaced || g_storageDir.empty()) {
        return;
    }
    std::ofstream file((g_storageDir + L"\\" + kPlacementFileName).c_str(),
                       std::ios::trunc);
    if (!file) {
        Wh_Log(L"cannot write placement file");
        return;
    }
    file << g_x << ' ' << g_y;
}

std::wstring CurrentGifPath() {
    if (g_curAnim < 0) {
        return std::wstring();
    }
    std::wstring sheet = g_anims[g_curAnim].sheetFile;
    if (sheet.size() > 4) {
        sheet.resize(sheet.size() - 4);
    }
    return g_storageDir + L"\\gifs\\" + sheet + L".gif";
}

void SaveCurrentPicture() {
    std::wstring src = CurrentGifPath();
    WCHAR pictures[MAX_PATH] = {};
    if (src.empty() ||
        FAILED(SHGetFolderPathW(nullptr, CSIDL_MYPICTURES | CSIDL_FLAG_CREATE,
                                nullptr, SHGFP_TYPE_CURRENT, pictures))) {
        MessageBoxW(g_hwnd, L"Could not find the Pictures folder.",
                    kWindowClassName, MB_ICONERROR);
        return;
    }
    std::wstring dir = std::wstring(pictures) + L"\\KawaiiDeskPet";
    CreateDirectoryW(dir.c_str(), nullptr);
    size_t slash = src.find_last_of(L"\\");
    std::wstring dest = dir + L"\\" + (slash == std::wstring::npos ? src : src.substr(slash));
    if (CopyFileW(src.c_str(), dest.c_str(), FALSE)) {
        MessageBoxW(g_hwnd, dest.c_str(), L"Picture saved", MB_OK | MB_ICONINFORMATION);
    } else {
        Wh_Log(L"CopyFile failed: %d", GetLastError());
        MessageBoxW(g_hwnd, L"Could not copy the picture file.",
                    kWindowClassName, MB_ICONERROR);
    }
}

void ViewOnBooru() {
    if (g_curAnim < 0 || g_anims[g_curAnim].sourceUrl.empty()) {
        return;
    }
    HINSTANCE ret = ShellExecuteW(nullptr, L"open",
                                  g_anims[g_curAnim].sourceUrl.c_str(),
                                  nullptr, nullptr, SW_SHOWNORMAL);
    if ((INT_PTR)ret <= 32) {
        Wh_Log(L"ShellExecute failed for %s",
               g_anims[g_curAnim].sourceUrl.c_str());
    }
}

bool UpdateHearts(int dt) {
    if (!g_settings.hearts) {
        bool hadHearts = g_heartCount > 0;
        g_heartCount = 0;
        g_heartSpawnAcc = 0;
        return hadHearts;
    }
    bool changed = false;
    g_heartSpawnAcc += dt;
    if (g_heartSpawnAcc >= kHeartSpawnMs) {
        g_heartSpawnAcc = 0;
        if (g_heartCount < kMaxHearts) {
            std::uniform_int_distribution<int> countDist(1, 2);
            int spawn = std::min(countDist(g_rng), kMaxHearts - g_heartCount);
            std::uniform_int_distribution<int> xDist(0, std::max(1, g_contentW));
            std::uniform_int_distribution<int> yDist(0, std::max(1, g_contentH / 2));
            std::uniform_int_distribution<int> vxDist(-12, 12);
            std::uniform_int_distribution<int> vyDist(-38, -22);
            std::uniform_int_distribution<int> lifeDist(1800, 2400);
            for (int i = 0; i < spawn; i++) {
                Heart& h = g_hearts[g_heartCount++];
                h.x = (float)(kPadX + xDist(g_rng));
                h.y = (float)(g_padTop + yDist(g_rng));
                h.vx = (float)vxDist(g_rng);
                h.vy = (float)vyDist(g_rng);
                h.age = 0;
                h.life = lifeDist(g_rng);
            }
            changed = true;
        }
    }
    for (int i = 0; i < g_heartCount;) {
        Heart& h = g_hearts[i];
        h.age += dt;
        if (h.age >= h.life) {
            g_hearts[i] = g_hearts[--g_heartCount];
            changed = true;
            continue;
        }
        h.x += h.vx * dt / 1000.0f;
        h.y += h.vy * dt / 1000.0f;
        i++;
    }
    return changed;
}

void OnTick() {
    if (g_paused) {
        return;
    }
    ULONGLONG now = GetTickCount64();
    int dt = (int)(now - g_lastTick);
    g_lastTick = now;
    if (dt <= 0 || dt > 500) {
        dt = kTimerIntervalMs;
    }

    bool motion = g_settings.floatEnabled || g_settings.wobble || g_settings.breath;
    if (motion) {
        g_phase += dt * kBaseFloatSpeed * (g_settings.floatSpeed / 50.0f);
        if (g_phase > 2.0f * kPi) {
            g_phase = (float)fmod((double)g_phase, (double)(2.0f * kPi));
        }
    }

    bool frameChanged = false;
    if (g_curAnim >= 0 && !g_frames.empty()) {
        const Anim& anim = g_anims[g_curAnim];
        g_frameAge += dt;
        g_dwellMs += dt;
        int guard = 0;
        while (guard++ < 1000) {
            int delay =
                anim.delays[std::min(g_frame, (int)anim.delays.size() - 1)];
            if (g_frameAge < delay) {
                break;
            }
            g_frameAge -= delay;
            g_frame++;
            if (g_frame >= (int)g_frames.size()) {
                g_frame = 0;
                if (g_settings.autoSwitch &&
                    g_dwellMs >= g_settings.switchSeconds * 1000) {
                    int idx = PickNextVisible();
                    if (idx != g_curAnim && LoadAnim(idx)) {
                        Reposition();
                        frameChanged = true;
                    }
                    break;
                }
            }
            frameChanged = true;
        }
        if (g_frame >= (int)g_frames.size()) {
            g_frame = 0;
        }
        if (frameChanged) {
            RenderFrame(g_frame);
        }
    }

    bool heartsChanged = UpdateHearts(dt);
    if (frameChanged || heartsChanged) {
        RenderFrame(g_frame);
    }

    Present();
}

void ShowMenu() {
    POINT cur = {};
    GetCursorPos(&cur);
    HMENU menu = CreatePopupMenu();
    if (!menu) {
        return;
    }
    AppendMenuW(menu, MF_STRING, 1, L"Next picture");
    AppendMenuW(menu, MF_STRING | (g_paused ? MF_CHECKED : 0), 2, L"Pause");
    AppendMenuW(menu, MF_STRING, 3, L"Save picture");
    UINT booruFlags = MF_STRING;
    if (g_curAnim < 0 || g_anims[g_curAnim].sourceUrl.empty()) {
        booruFlags |= MF_GRAYED;
    }
    AppendMenuW(menu, booruFlags, 4, L"View on booru");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, 5, L"Exit");
    UINT cmd = TrackPopupMenu(menu,
                              TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY,
                              cur.x, cur.y, 0, g_hwnd, nullptr);
    DestroyMenu(menu);
    switch (cmd) {
        case 1: {
            int idx = PickNextVisible();
            if (idx != g_curAnim) {
                SwitchToAnim(idx);
            }
            break;
        }
        case 2:
            g_paused = !g_paused;
            g_lastTick = GetTickCount64();
            break;
        case 3:
            SaveCurrentPicture();
            break;
        case 4:
            ViewOnBooru();
            break;
        case 5:
            DestroyWindow(g_hwnd);
            break;
    }
}

void ApplyAlwaysOnTop() {
    SetWindowPos(g_hwnd, g_settings.alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST,
                 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

void OnSettingsChanged() {
    LoadSettings();
    BuildVisibleList();
    ApplyAlwaysOnTop();
    if (g_curAnim >= 0 && IsCurrentVisible()) {
        LayoutSurface();
        ClampToWorkArea();
        RenderFrame(g_frame);
    } else if (!g_visible.empty()) {
        SwitchToAnim(g_visible[0]);
        return;
    }
    Present();
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_NCHITTEST: {
            POINT pt = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
            ScreenToClient(hwnd, &pt);
            if (pt.x >= 0 && pt.y >= 0 && pt.x < g_sw && pt.y < g_sh &&
                g_dibBits) {
                auto* bits = static_cast<BYTE*>(g_dibBits);
                BYTE alpha = bits[((size_t)pt.y * g_sw + pt.x) * 4 + 3];
                if (alpha >= kHitAlphaThreshold) {
                    return HTCLIENT;
                }
            }
            return HTTRANSPARENT;
        }

        case WM_LBUTTONDOWN: {
            POINT cursor = {};
            GetCursorPos(&cursor);
            ClampToWorkArea();
            g_dragging = true;
            g_userPlaced = true;
            g_grabDX = cursor.x - g_x;
            g_grabDY = cursor.y - (g_y + FloatOffsetPx());
            SetCapture(hwnd);
            return 0;
        }

        case WM_MOUSEMOVE: {
            if (!g_dragging) {
                return 0;
            }
            POINT cursor = {};
            GetCursorPos(&cursor);
            g_x = cursor.x - g_grabDX;
            g_y = cursor.y - g_grabDY - FloatOffsetPx();
            Present();
            return 0;
        }

        case WM_LBUTTONUP:
            if (g_dragging) {
                g_dragging = false;
                ReleaseCapture();
                SavePlacement();
            }
            return 0;

        case WM_RBUTTONUP:
            ShowMenu();
            return 0;

        case kMsgSettingsChanged:
            OnSettingsChanged();
            return 0;

        case WM_TIMER:
            if (wp == kTimerId) {
                OnTick();
            }
            return 0;

        case WM_DESTROY:
            KillTimer(hwnd, kTimerId);
            SavePlacement();
            g_hwnd = nullptr;
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

DWORD WINAPI CatThreadProc(LPVOID) {
    MSG dummy;
    PeekMessageW(&dummy, nullptr, WM_USER, WM_USER, PM_NOREMOVE);

    HMODULE module = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&CatThreadProc), &module);

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = module;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kWindowClassName;
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        Wh_Log(L"RegisterClassEx failed: %d", GetLastError());
        SetEvent(g_readyEvent);
        return 1;
    }

    if (!LoadIndex()) {
        SetEvent(g_readyEvent);
        return 1;
    }
    BuildVisibleList();

    g_heartFont = new Gdiplus::Font(L"Arial", 14, Gdiplus::FontStyleBold,
                                    Gdiplus::UnitPixel);
    if (g_heartFont->GetLastStatus() != Gdiplus::Ok) {
        Wh_Log(L"heart font unavailable, hearts disabled");
        delete g_heartFont;
        g_heartFont = nullptr;
    }

    DWORD exStyle = WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_LAYERED;
    if (g_settings.alwaysOnTop) {
        exStyle |= WS_EX_TOPMOST;
    }
    g_hwnd = CreateWindowExW(exStyle, kWindowClassName, L"", WS_POPUP, 0, 0, 0,
                             0, nullptr, nullptr, module, nullptr);
    if (!g_hwnd) {
        Wh_Log(L"CreateWindowEx failed: %d", GetLastError());
        SetEvent(g_readyEvent);
        return 1;
    }

    int start = g_visible[std::uniform_int_distribution<size_t>(
        0, g_visible.size() - 1)(g_rng)];
    if (!LoadAnim(start)) {
        for (size_t i = 0; i < g_visible.size() && g_curAnim < 0; i++) {
            LoadAnim(g_visible[i]);
        }
    }
    if (g_curAnim < 0) {
        Wh_Log(L"no animation could be loaded");
        DestroyWindow(g_hwnd);
        SetEvent(g_readyEvent);
        return 1;
    }

    LoadPlacement();
    if (!g_userPlaced) {
        Reposition();
    }
    ClampToWorkArea();
    Present();
    ShowWindow(g_hwnd, SW_SHOWNOACTIVATE);
    g_lastTick = GetTickCount64();
    SetTimer(g_hwnd, kTimerId, kTimerIntervalMs, nullptr);
    SetEvent(g_readyEvent);

    while (GetMessageW(&dummy, nullptr, 0, 0) > 0) {
        TranslateMessage(&dummy);
        DispatchMessageW(&dummy);
    }

    FreeFrames();
    FreeSurface();
    delete g_heartFont;
    g_heartFont = nullptr;
    UnregisterClassW(kWindowClassName, module);
    return 0;
}

}  // namespace

BOOL Wh_ModInit() {
    Wh_Log(L"kawaii-desk-pet init");

    g_instanceMutex = CreateMutexW(nullptr, TRUE, kInstanceMutexName);
    if (g_instanceMutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        Wh_Log(L"another instance already running, skipping");
        CloseHandle(g_instanceMutex);
        g_instanceMutex = nullptr;
        return TRUE;
    }

    LoadSettings();

    Gdiplus::GdiplusStartupInput input;
    if (Gdiplus::GdiplusStartup(&g_gdiplusToken, &input, nullptr) !=
        Gdiplus::Ok) {
        Wh_Log(L"GdiplusStartup failed");
        return TRUE;
    }

    g_readyEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_thread = CreateThread(nullptr, 0, CatThreadProc, nullptr, 0, &g_tid);
    if (!g_thread) {
        Wh_Log(L"CreateThread failed: %d", GetLastError());
        Gdiplus::GdiplusShutdown(g_gdiplusToken);
        g_gdiplusToken = 0;
        return TRUE;
    }
    WaitForSingleObject(g_readyEvent, 15000);
    return TRUE;
}

void Wh_ModBeforeUninit() {
    Wh_Log(L"kawaii-desk-pet uninit");
    if (g_thread) {
        if (g_hwnd) {
            PostMessageW(g_hwnd, WM_CLOSE, 0, 0);
        } else {
            PostThreadMessageW(g_tid, WM_QUIT, 0, 0);
        }
        if (WaitForSingleObject(g_thread, 8000) == WAIT_TIMEOUT) {
            PostThreadMessageW(g_tid, WM_QUIT, 0, 0);
            WaitForSingleObject(g_thread, 3000);
        }
        CloseHandle(g_thread);
        g_thread = nullptr;
    }
    if (g_readyEvent) {
        CloseHandle(g_readyEvent);
        g_readyEvent = nullptr;
    }
    if (g_gdiplusToken) {
        Gdiplus::GdiplusShutdown(g_gdiplusToken);
        g_gdiplusToken = 0;
    }
    if (g_instanceMutex) {
        ReleaseMutex(g_instanceMutex);
        CloseHandle(g_instanceMutex);
        g_instanceMutex = nullptr;
    }
}

void Wh_ModUninit() {
}

void Wh_ModSettingsChanged() {
    if (g_hwnd) {
        PostMessageW(g_hwnd, kMsgSettingsChanged, 0, 0);
    }
}
