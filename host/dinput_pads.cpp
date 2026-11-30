// Controllers that aren't XInput: PlayStation and Switch pads, arcade sticks, other USB / Bluetooth pads and adapters, through plain
// DirectInput 8 (dinput8.lib, dxguid.lib: Windows' own, nothing to ship). The same approach as the Samurai Shodown 64 recomp's input code.
//
// A thread of its own finds the pads, at the start and again 0.5 s after Windows says devices changed (enumerating can be slow on some PCs,
// so it never runs on the game's thread), and opens up to four. dinput_pad_read reads one on the caller's thread.
//
// No pad twice: XInput pads also appear in DirectInput. A device whose path has IG_ is XInput's, and so is every other device with the same
// vendor:product (some pads bring extra HID interfaces that DirectInput also lists as game controllers). Microsoft's own pads (vendor 045E)
// are left to XInput too, and devices with no buttons, or no stick and no hat, are skipped. A tool that makes a virtual Xbox pad from a
// PlayStation pad (Steam Input, DS4Windows) still gives two pads: hide the real one (HidHide) or turn the tool off.
//
// Buttons go onto the Xbox buttons by position: bottom face button A, right B, left X, top Y, then LB RB, LT RT, Back Start, LS RS.
// PlayStation pads (Sony's vendor ID 054C) number theirs Square Cross Circle Triangle L1 R1 L2 R2 Share Options L3 R3; Switch pads and
// most others B A Y X / 1 2 3 4, L R ZL ZR, - +, stick clicks. The hat is the d-pad, X/Y the left stick, Z/Rz (or Rx/Ry when there is no
// Z/Rz) the right stick. A pad numbered differently can be fixed with the game's Controls page (each action takes any button).
//
// Switches: BCR2_NO_DINPUT=1 (XInput only), BCR2_DINPUT_ALL=1 (every pad through DirectInput and XInput unused: to try this path with an
// Xbox pad), BCR2_PADLOG=1 (log each pad's buttons and sticks when they change: the way to check a new pad's numbering).
#define DIRECTINPUT_VERSION 0x0800
#include "dinput_pads.h"
#include <dinput.h>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <vector>
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")

namespace {

enum Kind { KIND_SONY, KIND_NINTENDO, KIND_GENERIC };
// Each DirectInput button number -> XInput button bit, 0 for none (the triggers are handled apart: bit 0xFFFF marks LT, 0xFFFE RT).
constexpr uint16_t LT = 0xFFFF, RT = 0xFFFE;
constexpr uint16_t kMapGeneric[12] = { 0x1000, 0x2000, 0x4000, 0x8000, 0x0100, 0x0200, LT, RT, 0x0020, 0x0010, 0x0040, 0x0080 };
constexpr uint16_t kMapSony[12]    = { 0x4000, 0x1000, 0x2000, 0x8000, 0x0100, 0x0200, LT, RT, 0x0020, 0x0010, 0x0040, 0x0080 };

struct Pad {
    IDirectInputDevice8W* dev = nullptr;   // null: a free slot
    GUID guid{};
    Kind kind = KIND_GENERIC;
    int rstick = -1;                       // right stick on 0 Z/Rz, 1 Rx/Ry, -1 none
    char name[64] = {};
    XINPUT_STATE last{};                   // the last reading, for the packet number
    bool answering = false;
};

IDirectInput8W* g_di = nullptr;
Pad g_pads[kDinputMax];
SRWLOCK g_lock = SRWLOCK_INIT;
std::atomic<bool> g_started{false};
bool g_all = false, g_log = false;

bool path_is_xinput(IDirectInputDevice8W* dev) {
    DIPROPGUIDANDPATH gp{};
    gp.diph.dwSize = sizeof gp; gp.diph.dwHeaderSize = sizeof gp.diph; gp.diph.dwHow = DIPH_DEVICE;
    if (FAILED(dev->GetProperty(DIPROP_GUIDANDPATH, &gp.diph))) return false;
    for (WCHAR* c = gp.wszPath; *c; c++) *c = (WCHAR)towupper(*c);
    return wcsstr(gp.wszPath, L"IG_") != nullptr;
}

bool has_object(IDirectInputDevice8W* dev, DWORD ofs) {
    DIDEVICEOBJECTINSTANCEW o{}; o.dwSize = sizeof o;
    return SUCCEEDED(dev->GetObjectInfo(&o, ofs, DIPH_BYOFFSET));
}

BOOL CALLBACK enum_cb(LPCDIDEVICEINSTANCEW inst, LPVOID ctx) {
    auto* list = (std::vector<DIDEVICEINSTANCEW>*)ctx;
    if (list->size() < 32) list->push_back(*inst);
    return DIENUM_CONTINUE;
}

void scan(HWND hwnd) {
    std::vector<DIDEVICEINSTANCEW> found;
    g_di->EnumDevices(DI8DEVCLASS_GAMECTRL, enum_cb, &found, DIEDFL_ATTACHEDONLY);
    // Gone: close them.
    IDirectInputDevice8W* closing[kDinputMax] = {};
    AcquireSRWLockExclusive(&g_lock);
    for (int i = 0; i < kDinputMax; i++) {
        Pad& p = g_pads[i];
        if (!p.dev) continue;
        bool there = false;
        for (auto& f : found) there |= IsEqualGUID(f.guidInstance, p.guid) != 0;
        if (!there) { closing[i] = p.dev; fprintf(stderr, "[input] DirectInput: %s disconnected\n", p.name); p = Pad{}; }
    }
    ReleaseSRWLockExclusive(&g_lock);
    for (auto* d : closing) if (d) { d->Unacquire(); d->Release(); }

    // New ones (this thread only: each device is looked at once, then kept or skipped).
    static std::vector<GUID> skipped;
    auto in = [](const std::vector<GUID>& v, const GUID& g) { for (auto& x : v) if (IsEqualGUID(x, g)) return true; return false; };
    std::vector<GUID> openNow;
    AcquireSRWLockShared(&g_lock);
    for (auto& p : g_pads) if (p.dev) openNow.push_back(p.guid);
    ReleaseSRWLockShared(&g_lock);
    struct Cand { DIDEVICEINSTANCEW inst; IDirectInputDevice8W* dev; };
    std::vector<Cand> cands;
    std::vector<DWORD> xinputIds;                     // vendor and product of the XInput pads attached now
    for (auto& f : found) {
        IDirectInputDevice8W* dev = nullptr;
        const bool known = in(openNow, f.guidInstance) || in(skipped, f.guidInstance);
        if (FAILED(g_di->CreateDevice(f.guidInstance, &dev, nullptr)) || !dev) continue;
        if (!g_all && path_is_xinput(dev)) {
            xinputIds.push_back(f.guidProduct.Data1);
            if (!known) skipped.push_back(f.guidInstance);
            dev->Release();
            continue;
        }
        if (known) { dev->Release(); continue; }
        cands.push_back({ f, dev });
    }
    for (auto& c : cands) {
        const DIDEVICEINSTANCEW& f = c.inst;
        IDirectInputDevice8W* dev = c.dev;
        const WORD vid = LOWORD(f.guidProduct.Data1), pid = HIWORD(f.guidProduct.Data1);
        bool skip = false;
        for (DWORD id : xinputIds) skip |= id == f.guidProduct.Data1;
        skip |= vid == 0x045E && !g_all;                 // Microsoft's pads: XInput has them
        DIDEVCAPS caps{}; caps.dwSize = sizeof caps;
        if (FAILED(dev->GetCapabilities(&caps)) || !caps.dwButtons || (caps.dwAxes < 2 && !caps.dwPOVs)) skip = true;   // something to play with
        if (skip) { skipped.push_back(f.guidInstance); dev->Release(); continue; }
        if (FAILED(dev->SetDataFormat(&c_dfDIJoystick2)) || FAILED(dev->SetCooperativeLevel(hwnd, DISCL_BACKGROUND | DISCL_NONEXCLUSIVE))) {
            skipped.push_back(f.guidInstance); dev->Release(); continue;
        }
        DIPROPRANGE r{}; r.diph.dwSize = sizeof r; r.diph.dwHeaderSize = sizeof r.diph; r.diph.dwHow = DIPH_DEVICE;
        r.lMin = -32767; r.lMax = 32767;
        dev->SetProperty(DIPROP_RANGE, &r.diph);        // every axis to XInput's range
        DIPROPDWORD dz{}; dz.diph.dwSize = sizeof dz; dz.diph.dwHeaderSize = sizeof dz.diph; dz.diph.dwHow = DIPH_DEVICE;
        dev->SetProperty(DIPROP_DEADZONE, &dz.diph);    // none: the game has its own, as with XInput pads
        Pad np;
        np.dev = dev;
        np.guid = f.guidInstance;
        const bool z = has_object(dev, DIJOFS_Z), rz = has_object(dev, DIJOFS_RZ), rx = has_object(dev, DIJOFS_RX), ry = has_object(dev, DIJOFS_RY);
        // Third-party PlayStation 4 style pads (other vendor IDs) have the DualShock 4's shape: 14 buttons, the right stick on Z/Rz and the
        // analogue triggers on Rx/Ry. They number their buttons as Sony does.
        const bool ds4Shape = caps.dwButtons == 14 && z && rz && rx && ry;
        np.kind = vid == 0x054C || (vid != 0x057E && ds4Shape) ? KIND_SONY : vid == 0x057E ? KIND_NINTENDO : KIND_GENERIC;
        np.rstick = z && rz ? 0 : rx && ry ? 1 : -1;
        WideCharToMultiByte(CP_UTF8, 0, f.tszProductName, -1, np.name, sizeof np.name - 1, nullptr, nullptr);
        if (!np.name[0]) snprintf(np.name, sizeof np.name, "Controller %04X:%04X", vid, pid);
        dev->Acquire();
        AcquireSRWLockExclusive(&g_lock);
        bool placed = false;
        for (auto& p : g_pads) if (!p.dev) { p = np; placed = true; break; }
        ReleaseSRWLockExclusive(&g_lock);
        if (!placed) { dev->Release(); continue; }       // four open already: looked at again on the next change
        fprintf(stderr, "[input] DirectInput: %s (%04X:%04X, %s layout%s, %lu buttons, %lu axes%s%s%s%s, %lu hats, right stick %s) connected\n", np.name, vid, pid,
                np.kind == KIND_SONY ? "PlayStation" : np.kind == KIND_NINTENDO ? "Nintendo" : "generic", np.kind == KIND_SONY && vid != 0x054C ? " by its shape" : "",
                (unsigned long)caps.dwButtons, (unsigned long)caps.dwAxes, z ? " Z" : "", rz ? " Rz" : "", rx ? " Rx" : "", ry ? " Ry" : "",
                (unsigned long)caps.dwPOVs, np.rstick == 0 ? "Z/Rz" : np.rstick == 1 ? "Rx/Ry" : "none");
    }
}

LRESULT CALLBACK wndproc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_DEVICECHANGE) { SetTimer(h, 1, 500, nullptr); return TRUE; }   // (they come in bursts: wait for quiet)
    if (m == WM_TIMER) { KillTimer(h, 1); scan(h); return 0; }
    return DefWindowProcW(h, m, w, l);
}

DWORD WINAPI thread_main(LPVOID) {
    HINSTANCE hi = GetModuleHandleW(nullptr);
    WNDCLASSW wc{};
    wc.lpfnWndProc = wndproc;
    wc.hInstance = hi;
    wc.lpszClassName = L"BioNick2DirectInput";
    RegisterClassW(&wc);
    // A hidden top-level window: DirectInput wants one, and Windows tells top-level windows about new devices.
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, hi, nullptr);
    if (!hwnd || FAILED(DirectInput8Create(hi, DIRECTINPUT_VERSION, IID_IDirectInput8W, (void**)&g_di, nullptr))) {
        fprintf(stderr, "[input] no DirectInput: XInput controllers only\n");
        return 0;
    }
    scan(hwnd);
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) DispatchMessageW(&msg);
    return 0;
}

int16_t clamp16(LONG v) { return (int16_t)(v < -32767 ? -32767 : v > 32767 ? 32767 : v); }

}  // namespace

void dinput_pads_start() {
    if (g_started.exchange(true)) return;
    g_all = getenv("BCR2_DINPUT_ALL") != nullptr;
    g_log = getenv("BCR2_PADLOG") != nullptr;
    if (getenv("BCR2_NO_DINPUT")) { fprintf(stderr, "[input] DirectInput off (BCR2_NO_DINPUT)\n"); return; }
    if (HANDLE t = CreateThread(nullptr, 0, thread_main, nullptr, 0, nullptr)) CloseHandle(t);
}

bool dinput_pads_all() { static const bool all = getenv("BCR2_DINPUT_ALL") != nullptr; return all; }

bool dinput_pad_read(int slot, XINPUT_STATE& out) {
    if (slot < 0 || slot >= kDinputMax) return false;
    AcquireSRWLockExclusive(&g_lock);
    Pad& p = g_pads[slot];
    bool ok = false;
    if (p.dev) {
        DIJOYSTATE2 js;
        if (FAILED(p.dev->Poll())) { p.dev->Acquire(); p.dev->Poll(); }
        if (SUCCEEDED(p.dev->GetDeviceState(sizeof js, &js))) {
            XINPUT_GAMEPAD g{};
            const uint16_t* map = p.kind == KIND_SONY ? kMapSony : kMapGeneric;
            for (int k = 0; k < 12; k++) {
                if (!(js.rgbButtons[k] & 0x80)) continue;
                if (map[k] == LT) g.bLeftTrigger = 255; else if (map[k] == RT) g.bRightTrigger = 255; else g.wButtons |= map[k];
            }
            const DWORD pov = js.rgdwPOV[0];
            if (LOWORD(pov) != 0xFFFF) {                    // the hat, in hundredths of a degree clockwise from up
                if (pov >= 29250 || pov <= 6750) g.wButtons |= XINPUT_GAMEPAD_DPAD_UP;
                if (pov >= 2250 && pov <= 15750) g.wButtons |= XINPUT_GAMEPAD_DPAD_RIGHT;
                if (pov >= 11250 && pov <= 24750) g.wButtons |= XINPUT_GAMEPAD_DPAD_DOWN;
                if (pov >= 20250 && pov <= 33750) g.wButtons |= XINPUT_GAMEPAD_DPAD_LEFT;
            }
            g.sThumbLX = clamp16(js.lX);
            g.sThumbLY = clamp16(-js.lY);
            g.sThumbRX = p.rstick == 0 ? clamp16(js.lZ) : p.rstick == 1 ? clamp16(js.lRx) : 0;
            g.sThumbRY = p.rstick == 0 ? clamp16(-js.lRz) : p.rstick == 1 ? clamp16(-js.lRy) : 0;
            if (memcmp(&g, &p.last.Gamepad, sizeof g) != 0) {
                p.last.dwPacketNumber++;
                if (g_log) {   // the raw DirectInput button numbers pressed, and what they became
                    char raw[160] = {}; size_t n = 0;
                    for (int k = 0; k < 32 && n + 4 < sizeof raw; k++) if (js.rgbButtons[k] & 0x80) n += snprintf(raw + n, sizeof raw - n, " %d", k);
                    fprintf(stderr, "[padlog] DirectInput %d %s: raw buttons%s pov=%lu -> buttons=%04X lt=%u rt=%u l=(%d,%d) r=(%d,%d)\n", slot, p.name,
                            n ? raw : " none", (unsigned long)pov, g.wButtons, g.bLeftTrigger, g.bRightTrigger, g.sThumbLX, g.sThumbLY, g.sThumbRX, g.sThumbRY);
                }
            }
            p.last.Gamepad = g;
            out = p.last;
            ok = true;
            p.answering = true;
        } else if (p.answering) {
            p.answering = false;
            fprintf(stderr, "[input] DirectInput: %s stopped answering\n", p.name);
        }
    }
    ReleaseSRWLockExclusive(&g_lock);
    return ok;
}
