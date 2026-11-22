// [Video]: the game's video options in ConvictionUserPC.ini, rewritten at start-up before the game
// reads them. No exe addresses, so any build. Also compiled by tests\test_video.cpp.
//
// File: SHGetFolderPath(CSIDL_COMMON_APPDATA) + "\Ubisoft\Conviction\ConvictionUserPC.ini" (exe
// 0x4175DF Ubisoft). Read into the 0x54-byte options struct (0x127DCD0 Ubisoft) from
// [UserVideoOptions.<profile>], falling back to [DefaultVideoOptions]. Struct offsets:
//   +0x00 VisualQuality        +0x20 UseHDR               +0x3C DynamicAmbientOcclusion
//   +0x08 FullscreenViewportX  +0x24 MonitorAspect        +0x40 MultiSampleType
//   +0x0C FullscreenViewportY  +0x28 ShadowQuality 0..3   +0x44 CullDistance
//   +0x10 MaxRefreshRate       +0x2C TextureQuality 0..2  +0x48 lighting mode (no key)
//   +0x14 WindowedViewportX    +0x30 EnvDetail 0..2       +0x4C TransparentDOF
//   +0x18 WindowedViewportY    +0x34 RealtimeReflections  +0x50 ParticleVertexLighting
//   +0x1C UseVSync (never touched here)                   +0x38 MaxAnisotropy (capped by the device)
// Presets (0x412A95 Ubisoft): High = Shadow 2, Texture 2, Env 2, Reflections 1, Aniso 16, AO 1,
// MSAA 0, Cull 0, TransparentDOF 1, ParticleVertexLighting 0. Shadow 3 is above High (apply
// 0x78D880: 2.0x shadow-map scale, shadows of smaller lights, 1.25x distance). MultiSampleType is
// looked up in the device's list for the HDR state; a value the device lacks becomes off.

#pragma once
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

namespace vidmax {

struct Want {
    bool maxSettings;
    bool nativeRes;
    bool maxRefresh;
};

using LogFn = void (*)(const char* fmt, ...);
using MaxHzFn = int (*)(int w, int h);  // highest refresh at w x h, 0 = no such mode

struct KV {
    const char* key;
    const char* value;
};

// The highest value of every quality option. VisualQuality 3 = custom (the preset function only
// stores it), so the menu doesn't claim a preset these values aren't.
const KV kMax[] = {
    {"VisualQuality", "3"},
    {"ShadowQuality", "3"},
    {"TextureQuality", "2"},
    {"EnvDetail", "2"},
    {"RealtimeReflections", "True"},
    {"MaxAnisotropy", "16"},
    {"DynamicAmbientOcclusion", "1"},
    {"MultiSampleType", "8"},
    {"CullDistance", "0"},
    {"TransparentDOF", "True"},
    {"ParticleVertexLighting", "False"},
    {"UseHDR", "True"},
};

inline bool IsVideoSection(const char* s) {
    return !_stricmp(s, "DefaultVideoOptions") || !_strnicmp(s, "UserVideoOptions.", 17);
}

// Writes sec/key = value if it differs. Returns 1 if written, 0 if already so, -1 on a failed write.
inline int Set(const char* path, const char* sec, const char* key, const char* value, LogFn log) {
    char cur[64];
    GetPrivateProfileStringA(sec, key, "", cur, sizeof(cur), path);
    if (!_stricmp(cur, value)) return 0;
    if (!WritePrivateProfileStringA(sec, key, value, path)) {
        if (log) log("[Video] %s: writing %s=%s failed (error %lu)", sec, key, value, GetLastError());
        return -1;
    }
    if (log) log("[Video] %s: %s %s -> %s", sec, key, cur[0] ? cur : "<unset>", value);
    return 1;
}

// Applies the switches to every video section of the file. native w/h 0 = unknown. Returns the
// number of keys changed, or -1 if the file isn't there (the game writes it on its first run).
inline int Apply(const char* path, Want want, int nativeW, int nativeH, MaxHzFn maxHz, LogFn log) {
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) return -1;
    char names[8192];
    DWORD n = GetPrivateProfileSectionNamesA(names, sizeof(names), path);
    int changed = 0;
    char v[32];
    for (const char* sec = names; n && *sec; sec += strlen(sec) + 1) {
        if (!IsVideoSection(sec)) continue;
        if (want.maxSettings)
            for (const KV& kv : kMax) changed += Set(path, sec, kv.key, kv.value, log) > 0;
        if (want.nativeRes && nativeW > 0 && nativeH > 0) {
            snprintf(v, sizeof(v), "%d", nativeW);
            changed += Set(path, sec, "FullscreenViewportX", v, log) > 0;
            snprintf(v, sizeof(v), "%d", nativeH);
            changed += Set(path, sec, "FullscreenViewportY", v, log) > 0;
        }
        if (want.maxRefresh && maxHz) {
            // For the resolution the game will use: native when that switch is on, else the section's.
            int w = want.nativeRes && nativeW > 0 ? nativeW : (int)GetPrivateProfileIntA(sec, "FullscreenViewportX", 0, path);
            int h = want.nativeRes && nativeH > 0 ? nativeH : (int)GetPrivateProfileIntA(sec, "FullscreenViewportY", 0, path);
            int hz = w > 0 && h > 0 ? maxHz(w, h) : 0;
            if (hz > 0) {
                snprintf(v, sizeof(v), "%d", hz);
                changed += Set(path, sec, "MaxRefreshRate", v, log) > 0;
            } else if (log) {
                log("[Video] %s: no display mode at %dx%d, MaxRefreshRate left alone", sec, w, h);
            }
        }
    }
    return changed;
}

// ---------------------------------------------------------------------------------------------
// The display the game opens on (D3D adapter 0 = the primary display)
// ---------------------------------------------------------------------------------------------
inline bool PrimaryDevice(char* name, size_t size) {
    DISPLAY_DEVICEA dd{};
    dd.cb = sizeof(dd);
    for (DWORD i = 0; EnumDisplayDevicesA(nullptr, i, &dd, 0); ++i) {
        if (dd.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE) {
            strncpy_s(name, size, dd.DeviceName, _TRUNCATE);
            return true;
        }
        dd.cb = sizeof(dd);
    }
    return false;
}

// Highest refresh of a progressive 32-bit w x h mode (0 = none); first = stop at the first one.
inline int MaxHz(const char* dev, int w, int h, bool first = false) {
    DEVMODEA dm{};
    dm.dmSize = sizeof(dm);
    int best = 0;
    for (DWORD i = 0; EnumDisplaySettingsA(dev, i, &dm); ++i) {
        if ((int)dm.dmPelsWidth == w && (int)dm.dmPelsHeight == h && dm.dmBitsPerPel == 32 &&
            !(dm.dmDisplayFlags & DM_INTERLACED) && (int)dm.dmDisplayFrequency > best) {
            best = (int)dm.dmDisplayFrequency;
            if (first) break;
        }
    }
    return best;
}

// Native resolution of the primary monitor: its preferred mode (EDID), if the display offers it as
// a 32-bit mode; else the resolution saved for the desktop, else the current one. Physical pixels,
// whatever the process's DPI awareness.
inline bool NativeSize(const char* dev, int& w, int& h) {
    w = h = 0;
    UINT32 np = 0, nm = 0;
    if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &np, &nm) == ERROR_SUCCESS && np && nm) {
        HANDLE heap = GetProcessHeap();
        auto paths = (DISPLAYCONFIG_PATH_INFO*)HeapAlloc(heap, HEAP_ZERO_MEMORY, np * sizeof(DISPLAYCONFIG_PATH_INFO));
        auto modes = (DISPLAYCONFIG_MODE_INFO*)HeapAlloc(heap, HEAP_ZERO_MEMORY, nm * sizeof(DISPLAYCONFIG_MODE_INFO));
        if (paths && modes && QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &np, paths, &nm, modes, nullptr) == ERROR_SUCCESS) {
            wchar_t want[CCHDEVICENAME];
            MultiByteToWideChar(CP_ACP, 0, dev, -1, want, CCHDEVICENAME);
            for (UINT32 i = 0; i < np && !w; ++i) {
                DISPLAYCONFIG_SOURCE_DEVICE_NAME src{};
                src.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME;
                src.header.size = sizeof(src);
                src.header.adapterId = paths[i].sourceInfo.adapterId;
                src.header.id = paths[i].sourceInfo.id;
                if (DisplayConfigGetDeviceInfo(&src.header) != ERROR_SUCCESS || _wcsicmp(src.viewGdiDeviceName, want)) continue;
                DISPLAYCONFIG_TARGET_PREFERRED_MODE pm{};
                pm.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_PREFERRED_MODE;
                pm.header.size = sizeof(pm);
                pm.header.adapterId = paths[i].targetInfo.adapterId;
                pm.header.id = paths[i].targetInfo.id;
                if (DisplayConfigGetDeviceInfo(&pm.header) == ERROR_SUCCESS && MaxHz(dev, (int)pm.width, (int)pm.height, true) > 0) {
                    w = (int)pm.width;
                    h = (int)pm.height;
                }
            }
        }
        if (paths) HeapFree(heap, 0, paths);
        if (modes) HeapFree(heap, 0, modes);
    }
    if (w) return true;
    DEVMODEA dm{};
    dm.dmSize = sizeof(dm);
    if (EnumDisplaySettingsA(dev, ENUM_REGISTRY_SETTINGS, &dm) || EnumDisplaySettingsA(dev, ENUM_CURRENT_SETTINGS, &dm)) {
        w = (int)dm.dmPelsWidth;
        h = (int)dm.dmPelsHeight;
    }
    return w > 0 && h > 0;
}

}  // namespace vidmax
