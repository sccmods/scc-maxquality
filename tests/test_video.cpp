// Out-of-game test of [Video] (src\VideoOptions.h) on a ConvictionUserPC.ini written to %TEMP%.
// Also prints what the primary display reports (native size, highest refresh there).

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "../src/VideoOptions.h"

static int g_fail = 0, g_pass = 0;
#define CHECK(c, ...)                                   \
    do {                                                \
        if (c) {                                        \
            ++g_pass;                                   \
        } else {                                        \
            ++g_fail;                                   \
            printf("FAIL line %d: %s  ", __LINE__, #c); \
            printf(__VA_ARGS__);                        \
            printf("\n");                               \
        }                                               \
    } while (0)

// A first-run file as the game writes it (Ubisoft Connect 2015), with a profile section.
static const char kFile[] =
    "[SystemValidation]\r\nRunValidation=False\r\n\r\n"
    "[Engine.Display]\r\nAdapterNumber=0\r\nMaxFPS=120\r\n\r\n"
    "[DefaultVideoOptions]\r\nVisualQuality=3\r\nStartupFullscreen=True\r\nFullscreenViewportX=800\r\n"
    "FullscreenViewportY=600\r\nMaxRefreshRate=60\r\nWindowedViewportX=1280\r\nWindowedViewportY=720\r\n"
    "UseVSync=False\r\nUseHDR=True\r\nMonitorAspect=0.000000\r\nShadowQuality=2\r\nTextureQuality=2\r\n"
    "EnvDetail=2\r\nRealtimeReflections=True\r\nMaxAnisotropy=4\r\nDynamicAmbientOcclusion=1\r\n"
    "MultiSampleType=0\r\nCullDistance=0\r\nTransparentDOF=True\r\nParticleVertexLighting=False\r\n\r\n"
    "[UserVideoOptions.Player]\r\nVisualQuality=1\r\nStartupFullscreen=True\r\nFullscreenViewportX=1280\r\n"
    "FullscreenViewportY=720\r\nMaxRefreshRate=60\r\nUseVSync=True\r\nShadowQuality=1\r\nTextureQuality=1\r\n"
    "EnvDetail=0\r\nRealtimeReflections=False\r\nMaxAnisotropy=2\r\nMultiSampleType=2\r\n"
    "CullDistance=4000\r\nTransparentDOF=False\r\nParticleVertexLighting=True\r\n";

static char g_path[MAX_PATH];

static void Write(const char* text) {
    FILE* f = fopen(g_path, "wb");
    fwrite(text, 1, strlen(text), f);
    fclose(f);
}
static size_t Read(char* buf, size_t size) {
    FILE* f = fopen(g_path, "rb");
    if (!f) return 0;
    size_t n = fread(buf, 1, size - 1, f);
    fclose(f);
    buf[n] = 0;
    return n;
}
static int Int(const char* sec, const char* key) { return (int)GetPrivateProfileIntA(sec, key, -9, g_path); }
static bool Str(const char* sec, const char* key, const char* want) {
    char v[64];
    GetPrivateProfileStringA(sec, key, "", v, sizeof(v), g_path);
    return !strcmp(v, want);
}
// The lines of the file whose key isn't one of `keys` must be the original ones, in order.
static bool OthersUnchanged(const char* before, const char* after, const char* const* keys, int nkeys) {
    auto next = [&](const char*& p, char* line) {
        for (;;) {
            if (!*p) return false;
            const char* e = strstr(p, "\r\n");
            size_t n = e ? (size_t)(e - p) : strlen(p);
            memcpy(line, p, n);
            line[n] = 0;
            p += n + (e ? 2 : 0);
            bool skip = false;
            for (int i = 0; i < nkeys; ++i) {
                size_t k = strlen(keys[i]);
                if (!_strnicmp(line, keys[i], k) && line[k] == '=') skip = true;
            }
            if (!skip) return true;
        }
    };
    char a[256], b[256];
    const char *pa = before, *pb = after;
    for (;;) {
        bool ga = next(pa, a), gb = next(pb, b);
        if (ga != gb) return false;
        if (!ga) return true;
        if (strcmp(a, b)) {
            printf("  differs: '%s' / '%s'\n", a, b);
            return false;
        }
    }
}

static int FakeHz(int w, int h) {
    if (w == 2560 && h == 1440) return 165;
    if (w == 800 && h == 600) return 75;
    return 0;
}
static int g_logs = 0;
static void FakeLog(const char* fmt, ...) {
    ++g_logs;
    va_list ap;
    va_start(ap, fmt);
    printf("  log: ");
    vprintf(fmt, ap);
    printf("\n");
    va_end(ap);
}

int main() {
    char tmp[MAX_PATH];
    GetTempPathA(MAX_PATH, tmp);
    snprintf(g_path, sizeof(g_path), "%sscc-video-test-%lu.ini", tmp, GetCurrentProcessId());
    static char before[8192], after[8192], again[8192];
    const char* const kAll[] = {"VisualQuality", "ShadowQuality", "TextureQuality", "EnvDetail",
                                "RealtimeReflections", "MaxAnisotropy", "DynamicAmbientOcclusion",
                                "MultiSampleType", "CullDistance", "TransparentDOF", "ParticleVertexLighting",
                                "UseHDR", "FullscreenViewportX", "FullscreenViewportY", "MaxRefreshRate"};

    // Everything on.
    Write(kFile);
    Read(before, sizeof(before));
    int n = vidmax::Apply(g_path, {true, true, true}, 2560, 1440, FakeHz, FakeLog);
    Read(after, sizeof(after));
    CHECK(n > 0, "n=%d", n);
    const char* const kSecs[] = {"DefaultVideoOptions", "UserVideoOptions.Player"};
    for (const char* sec : kSecs) {
        CHECK(Int(sec, "ShadowQuality") == 3, "%s", sec);
        CHECK(Int(sec, "TextureQuality") == 2, "%s", sec);
        CHECK(Int(sec, "EnvDetail") == 2, "%s", sec);
        CHECK(Int(sec, "MaxAnisotropy") == 16, "%s", sec);
        CHECK(Int(sec, "MultiSampleType") == 8, "%s", sec);
        CHECK(Int(sec, "CullDistance") == 0, "%s", sec);
        CHECK(Int(sec, "VisualQuality") == 3, "%s", sec);
        CHECK(Str(sec, "RealtimeReflections", "True"), "%s", sec);
        CHECK(Str(sec, "TransparentDOF", "True"), "%s", sec);
        CHECK(Str(sec, "ParticleVertexLighting", "False"), "%s", sec);
        CHECK(Str(sec, "UseHDR", "True"), "%s", sec);
        CHECK(Int(sec, "FullscreenViewportX") == 2560 && Int(sec, "FullscreenViewportY") == 1440, "%s", sec);
        CHECK(Int(sec, "MaxRefreshRate") == 165, "%s", sec);
    }
    CHECK(Str("DefaultVideoOptions", "UseVSync", "False"), "vsync default");
    CHECK(Str("UserVideoOptions.Player", "UseVSync", "True"), "vsync user");
    CHECK(OthersUnchanged(before, after, kAll, (int)(sizeof(kAll) / sizeof(kAll[0]))), "other lines changed");
    CHECK(Int("Engine.Display", "MaxFPS") == 120, "MaxFPS");

    // Again: nothing to do, file identical.
    n = vidmax::Apply(g_path, {true, true, true}, 2560, 1440, FakeHz, FakeLog);
    Read(again, sizeof(again));
    CHECK(n == 0 && !strcmp(after, again), "second run n=%d", n);

    // All off: untouched.
    Write(kFile);
    n = vidmax::Apply(g_path, {false, false, false}, 2560, 1440, FakeHz, FakeLog);
    Read(after, sizeof(after));
    CHECK(n == 0 && !strcmp(before, after), "all off n=%d", n);

    // Refresh only, native size unknown: each section's own resolution; no mode = left alone.
    Write(kFile);
    g_logs = 0;
    n = vidmax::Apply(g_path, {false, false, true}, 0, 0, FakeHz, FakeLog);
    Read(after, sizeof(after));
    CHECK(Int("DefaultVideoOptions", "MaxRefreshRate") == 75, "800x600 -> 75");
    CHECK(Int("UserVideoOptions.Player", "MaxRefreshRate") == 60, "1280x720 has no mode, kept");
    CHECK(n == 1 && g_logs == 2, "n=%d logs=%d", n, g_logs);
    const char* const kRefresh[] = {"MaxRefreshRate"};
    CHECK(OthersUnchanged(before, after, kRefresh, 1), "refresh only touched more");

    // Resolution only: refresh untouched.
    Write(kFile);
    n = vidmax::Apply(g_path, {false, true, false}, 2560, 1440, FakeHz, FakeLog);
    Read(after, sizeof(after));
    const char* const kRes[] = {"FullscreenViewportX", "FullscreenViewportY"};
    CHECK(n == 4 && OthersUnchanged(before, after, kRes, 2), "resolution only n=%d", n);

    // No file: not created.
    DeleteFileA(g_path);
    n = vidmax::Apply(g_path, {true, true, true}, 2560, 1440, FakeHz, FakeLog);
    CHECK(n == -1 && GetFileAttributesA(g_path) == INVALID_FILE_ATTRIBUTES, "missing file n=%d", n);

    // This PC's primary display (information only).
    char dev[CCHDEVICENAME] = "";
    int w = 0, h = 0;
    if (vidmax::PrimaryDevice(dev, sizeof(dev)) && vidmax::NativeSize(dev, w, h))
        printf("primary display %s: native %dx%d, max refresh there %d Hz\n", dev, w, h, vidmax::MaxHz(dev, w, h));
    CHECK(w > 0 && h > 0, "no native size");

    printf("%d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
