#include "tools.h"

#include <initguid.h>

#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <setupapi.h>
#include <winioctl.h>

#include <batclass.h>

#include <algorithm>
#include <cstdio>

#include "com.h"
#include "settings.h"

// ————— Le micro —————

namespace mic {
namespace {

// Chaque micro allumé : son nom pour Windows, et son bouton.
template <typename Each>
void each(Each&& visit) {
    Com<IMMDeviceEnumerator> devices;
    Com<IMMDeviceCollection> all;
    UINT count = 0;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&devices))) || FAILED(devices->EnumAudioEndpoints(eCapture, DEVICE_STATE_ACTIVE, &all)) ||
        FAILED(all->GetCount(&count)))
        return;
    for (UINT i = 0; i < count; ++i) {
        Com<IMMDevice> device;
        Com<IAudioEndpointVolume> volume;
        LPWSTR id = nullptr;
        if (FAILED(all->Item(i, &device)) || FAILED(device->GetId(&id))) continue;
        const std::wstring name = id;
        CoTaskMemFree(id);
        if (SUCCEEDED(device->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&volume)))) visit(name, *volume.p);
    }
}

// La liste des micros qu'il a coupés, gardée dans le registre : même s'il disparaît, le prochain les rouvre.
bool has(const std::wstring& list, const std::wstring& name) { return list.find(name + L"\n") != std::wstring::npos; }

}  // namespace

bool there() {
    bool any = false;
    each([&](const std::wstring&, IAudioEndpointVolume&) { any = true; });
    return any;
}

bool off() { return !shared::mutedMics().empty(); }

bool cut() {
    std::wstring list;
    each([&](const std::wstring& name, IAudioEndpointVolume& volume) {
        BOOL muted = FALSE;
        if (SUCCEEDED(volume.GetMute(&muted)) && !muted) list += name + L"\n";
    });
    shared::setMutedMics(list);  // noté avant d'agir
    bool any = false;
    each([&](const std::wstring& name, IAudioEndpointVolume& volume) { any = (has(list, name) && SUCCEEDED(volume.SetMute(TRUE, nullptr))) || any; });
    if (!any) shared::setMutedMics({});
    return any;
}

void restore() {
    const std::wstring list = shared::mutedMics();
    if (list.empty()) return;
    each([&](const std::wstring& name, IAudioEndpointVolume& volume) {
        if (has(list, name)) volume.SetMute(FALSE, nullptr);
    });
    shared::setMutedMics({});
}

void watch() {
    std::wstring list = shared::mutedMics();
    if (list.empty()) return;
    const std::wstring before = list;
    bool reopened = false;
    each([&](const std::wstring& name, IAudioEndpointVolume& volume) {
        BOOL muted = FALSE;
        if (FAILED(volume.GetMute(&muted)) || muted) return;
        if (has(list, name)) reopened = true;
        else if (SUCCEEDED(volume.SetMute(TRUE, nullptr))) list += name + L"\n";
    });
    if (reopened) return restore();
    if (list != before) shared::setMutedMics(list);
}

}  // namespace mic

// ————— La batterie —————

namespace battery {
namespace {

// Ce que la batterie dit d'elle-même. Il peut y en avoir deux : on les additionne.
void ask(State& state) {
    constexpr GUID kBattery{0x72631e54, 0x78A4, 0x11d0, {0xbc, 0xf7, 0x00, 0xaa, 0x00, 0xb7, 0xb3, 0x2a}};
    const HDEVINFO devices = SetupDiGetClassDevsW(&kBattery, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (devices == INVALID_HANDLE_VALUE) return;
    unsigned long long full = 0, designed = 0;
    for (DWORD i = 0; i < 8; ++i) {
        SP_DEVICE_INTERFACE_DATA face{};
        face.cbSize = sizeof face;
        if (!SetupDiEnumDeviceInterfaces(devices, nullptr, &kBattery, i, &face)) break;
        DWORD size = 0;
        SetupDiGetDeviceInterfaceDetailW(devices, &face, nullptr, 0, &size, nullptr);
        std::vector<BYTE> room(std::max<DWORD>(size, sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W)));
        auto* const detail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(room.data());
        detail->cbSize = sizeof *detail;
        if (!SetupDiGetDeviceInterfaceDetailW(devices, &face, detail, size, nullptr, nullptr)) continue;
        const HANDLE one = CreateFileW(detail->DevicePath, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (one == INVALID_HANDLE_VALUE) continue;
        BATTERY_QUERY_INFORMATION query{};
        BATTERY_INFORMATION info{};
        DWORD wait = 0, got = 0;
        if (DeviceIoControl(one, IOCTL_BATTERY_QUERY_TAG, &wait, sizeof wait, &query.BatteryTag, sizeof query.BatteryTag, &got, nullptr) && query.BatteryTag) {
            query.InformationLevel = BatteryInformation;
            if (DeviceIoControl(one, IOCTL_BATTERY_QUERY_INFORMATION, &query, sizeof query, &info, sizeof info, &got, nullptr) && info.DesignedCapacity && info.FullChargedCapacity != BATTERY_UNKNOWN_CAPACITY)
                full += info.FullChargedCapacity, designed += info.DesignedCapacity, state.cycles = std::max(state.cycles, int(std::min<ULONG>(info.CycleCount, 100000)));
        }
        CloseHandle(one);
    }
    SetupDiDestroyDeviceInfoList(devices);
    if (designed) state.health = int(std::min(100ull, full * 100 / designed));  // neuve, elle dépasse parfois un peu
}

}  // namespace

std::optional<State> read() {
    SYSTEM_POWER_STATUS power{};
    if (!GetSystemPowerStatus(&power) || power.BatteryFlag == 255 || power.BatteryFlag & 128 || power.BatteryLifePercent > 100) return {};
    State state;
    state.percent = power.BatteryLifePercent, state.charging = power.ACLineStatus == 1;
    if (!state.charging && power.BatteryLifeTime != DWORD(-1)) state.minutes = int(power.BatteryLifeTime / 60);
    ask(state);
    return state;
}

}  // namespace battery

// ————— La pipette —————

namespace {

constexpr int kAround = 5, kDots = 2 * kAround + 1, kDot = 12, kSide = kDots * kDot, kLabel = 30;
constexpr ULONGLONG kPatience = 60000;
HHOOK mouseHook = nullptr, keyHook = nullptr;
enum class Choice { None, Take, Leave } choice = Choice::None;

// Le clic qui choisit ne doit pas aussi ouvrir ce qu'il y a dessous.
LRESULT CALLBACK onMouse(int code, WPARAM what, LPARAM data) {
    if (code != HC_ACTION) return CallNextHookEx(mouseHook, code, what, data);
    switch (what) {
        case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: return 1;
        case WM_LBUTTONUP: return choice = Choice::Take, 1;
        case WM_RBUTTONUP: return choice = Choice::Leave, 1;
        default: return CallNextHookEx(mouseHook, code, what, data);
    }
}

// On n'avale que les touches qui s'enfoncent : celle qu'on tenait déjà se relève normalement.
LRESULT CALLBACK onKey(int code, WPARAM what, LPARAM data) { return code == HC_ACTION && (what == WM_KEYDOWN || what == WM_SYSKEYDOWN) ? 1 : CallNextHookEx(keyHook, code, what, data); }

}  // namespace

bool Dropper::start() {
    stop();
    WNDCLASSW kind{};
    kind.lpfnWndProc = proc, kind.hInstance = instance_, kind.lpszClassName = L"GribouillePipette";
    RegisterClassW(&kind);
    window_ = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_LAYERED | WS_EX_TRANSPARENT, kind.lpszClassName, L"", WS_POPUP, 0, 0, kSide, kSide + kLabel, nullptr, nullptr, instance_, this);
    if (!window_) return false;
    SetLayeredWindowAttributes(window_, 0, 255, LWA_ALPHA);
    SetWindowRgn(window_, CreateRoundRectRgn(0, 0, kSide + 1, kSide + kLabel + 1, 26, 26), FALSE);
    choice = Choice::None, until_ = GetTickCount64() + kPatience;
    mouseHook = SetWindowsHookExW(WH_MOUSE_LL, onMouse, instance_, 0);
    if (!mouseHook) return stop(), false;
    GetAsyncKeyState(VK_ESCAPE);  // un vieil appui ne compte pas
    step();
    ShowWindow(window_, SW_SHOWNOACTIVATE);
    return true;
}

void Dropper::stop() {
    if (mouseHook) UnhookWindowsHookEx(mouseHook), mouseHook = nullptr;
    if (window_) DestroyWindow(window_), window_ = nullptr;
}

void Dropper::step() {
    if (!window_) return;
    if (GetAsyncKeyState(VK_ESCAPE) || GetTickCount64() > until_ || choice == Choice::Leave) return stop();
    POINT at;
    if (choice == Choice::Take || !GetCursorPos(&at)) return;
    const HDC screen = GetDC(nullptr);
    if (const COLORREF seen = GetPixel(screen, at.x, at.y); seen != CLR_INVALID) color_ = seen;
    ReleaseDC(nullptr, screen);
    // À côté de la souris, et toujours sur l'écran.
    MONITORINFO area{};
    area.cbSize = sizeof area;
    GetMonitorInfoW(MonitorFromPoint(at, MONITOR_DEFAULTTONEAREST), &area);
    const int x = at.x + 24 + kSide > area.rcMonitor.right ? at.x - 24 - kSide : at.x + 24, y = at.y + 24 + kSide + kLabel > area.rcMonitor.bottom ? at.y - 24 - kSide - kLabel : at.y + 24;
    SetWindowPos(window_, HWND_TOPMOST, x, y, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
    InvalidateRect(window_, nullptr, FALSE);
}

std::optional<COLORREF> Dropper::taken() {
    if (!window_ || choice != Choice::Take) return {};
    stop();
    return color_;
}

void Dropper::paint(HDC to) const {
    POINT at;
    GetCursorPos(&at);
    const HDC screen = GetDC(nullptr), memory = CreateCompatibleDC(to);
    const HBITMAP page = CreateCompatibleBitmap(to, kSide, kSide + kLabel);
    const HGDIOBJ before = SelectObject(memory, page);
    SetStretchBltMode(memory, COLORONCOLOR);
    StretchBlt(memory, 0, 0, kSide, kSide, screen, at.x - kAround, at.y - kAround, kDots, kDots, SRCCOPY);
    ReleaseDC(nullptr, screen);
    // Le point choisi, bien visible sur le clair comme sur le foncé.
    RECT middle{kAround * kDot - 1, kAround * kDot - 1, (kAround + 1) * kDot + 1, (kAround + 1) * kDot + 1};
    FrameRect(memory, &middle, HBRUSH(GetStockObject(BLACK_BRUSH)));
    InflateRect(&middle, 1, 1), FrameRect(memory, &middle, HBRUSH(GetStockObject(WHITE_BRUSH)));
    RECT label{0, kSide, kSide, kSide + kLabel};
    const HBRUSH fill = CreateSolidBrush(color_);
    FillRect(memory, &label, fill);
    DeleteObject(fill);
    wchar_t text[16];
    wsprintfW(text, L"#%02X%02X%02X", GetRValue(color_), GetGValue(color_), GetBValue(color_));
    const bool dark = GetRValue(color_) * 3 + GetGValue(color_) * 6 + GetBValue(color_) < 1280;
    const HFONT font = CreateFontW(-17, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    const HGDIOBJ old = SelectObject(memory, font);
    SetBkMode(memory, TRANSPARENT), SetTextColor(memory, dark ? RGB(255, 255, 255) : RGB(30, 27, 36));
    DrawTextW(memory, text, -1, &label, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    DeleteObject(SelectObject(memory, old));
    const HBRUSH ink = CreateSolidBrush(RGB(53, 48, 61));
    const HRGN edge = CreateRoundRectRgn(0, 0, kSide + 1, kSide + kLabel + 1, 26, 26);
    FrameRgn(memory, edge, ink, 3, 3);
    DeleteObject(edge), DeleteObject(ink);
    BitBlt(to, 0, 0, kSide, kSide + kLabel, memory, 0, 0, SRCCOPY);
    DeleteObject(SelectObject(memory, before)), DeleteDC(memory);
}

LRESULT CALLBACK Dropper::proc(HWND window, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_NCCREATE) SetWindowLongPtrW(window, GWLP_USERDATA, LONG_PTR(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
    const auto* self = reinterpret_cast<const Dropper*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_PAINT && self) {
        PAINTSTRUCT page;
        self->paint(BeginPaint(window, &page));
        EndPaint(window, &page);
        return 0;
    }
    if (message == WM_ERASEBKGND) return 1;
    return DefWindowProcW(window, message, w, l);
}

// ————— Le clavier —————

namespace keyboard {
bool lock() {
    if (!keyHook) keyHook = SetWindowsHookExW(WH_KEYBOARD_LL, onKey, GetModuleHandleW(nullptr), 0);
    return keyHook != nullptr;
}
void unlock() {
    if (keyHook) UnhookWindowsHookEx(keyHook), keyHook = nullptr;
}
}  // namespace keyboard
