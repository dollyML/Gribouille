#include "senses.h"

#include <dwmapi.h>
#include <tlhelp32.h>

#include <iterator>
#include <string_view>

#include "text.h"

namespace senses {
namespace {

constexpr float kHeavy = 0.85f;
constexpr DWORD kFull = 95;  // en % de la mémoire
constexpr ULONGLONG kHeavyFor = 20000, kQuietFor = 3 * 3600000;

DWORD processOf(HWND window) {
    DWORD process = 0;
    GetWindowThreadProcessId(window, &process);
    return process;
}

std::wstring kindOf(HWND window) {
    wchar_t name[64]{};
    GetClassNameW(window, name, int(std::size(name)));
    return name;
}

// Ni lui, ni la barre des tâches, ni le bureau.
bool isOurs(std::wstring_view kind) { return kind.starts_with(L"Gribouille"); }
bool isBar(std::wstring_view kind) { return kind == L"Shell_TrayWnd" || kind == L"Shell_SecondaryTrayWnd"; }
bool isDesk(std::wstring_view kind) { return kind == L"Progman" || kind == L"WorkerW"; }

// Le programme qui a lancé celui-ci.
DWORD parentOf(DWORD process) {
    const HANDLE list = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (list == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof entry;
    DWORD parent = 0;
    for (BOOL more = Process32FirstW(list, &entry); more; more = Process32NextW(list, &entry))
        if (entry.th32ProcessID == process) {
            parent = entry.th32ParentProcessID;
            break;
        }
    CloseHandle(list);
    return parent;
}

bool isWebPart(const std::string& path) { return path.ends_with("msedgewebview2.exe"); }

// Les fenêtres des applications du Store appartiennent à un programme commun : le vrai est dessous.
DWORD insideFrame(HWND window) {
    struct Search {
        DWORD frame, found;
    } search{processOf(window), 0};
    EnumChildWindows(window, [](HWND child, LPARAM data) -> BOOL {
        auto& s = *reinterpret_cast<Search*>(data);
        const DWORD process = processOf(child);
        if (process == s.frame) return TRUE;
        s.found = process;
        return FALSE;
    }, LPARAM(&search));
    return search.found ? search.found : search.frame;
}

}  // namespace

bool cloaked(HWND window) {
    DWORD cloaked = 0;
    return SUCCEEDED(DwmGetWindowAttribute(window, DWMWA_CLOAKED, &cloaked, sizeof cloaked)) && cloaked;
}

DWORD behindWindow(HWND window) { return kindOf(window) == L"ApplicationFrameWindow" ? insideFrame(window) : processOf(window); }

bool boxOf(HWND window, core::Box& box) {
    RECT r{};
    if (!IsWindowVisible(window) || IsIconic(window)) return false;
    if (FAILED(DwmGetWindowAttribute(window, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof r)) && !GetWindowRect(window, &r)) return false;
    box = {int(r.left), int(r.top), int(r.right), int(r.bottom)};
    return true;
}

std::vector<core::Pane> openWindows() {
    std::vector<core::Pane> panes;
    EnumWindows([](HWND window, LPARAM data) -> BOOL {
        auto& list = *reinterpret_cast<std::vector<core::Pane>*>(data);
        core::Pane pane;
        if (!boxOf(window, pane.box) || pane.box.right <= pane.box.left || pane.box.bottom <= pane.box.top || cloaked(window)) return TRUE;
        if (const std::wstring kind = kindOf(window); isOurs(kind) || isBar(kind) || isDesk(kind)) return TRUE;
        const LONG_PTR style = GetWindowLongPtrW(window, GWL_EXSTYLE);
        // Les calques transparents posés par-dessus tout (outils, superpositions) ne cachent rien.
        if (style & WS_EX_TRANSPARENT || ((style & WS_EX_LAYERED) && (style & (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)))) return TRUE;
        pane.id = std::int64_t(reinterpret_cast<std::intptr_t>(window));
        pane.seat = !(style & (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)) && !IsZoomed(window) && GetWindowTextLengthW(window) > 0;
        list.push_back(pane);
        return list.size() < 80;
    }, LPARAM(&panes));
    return panes;
}

HWND behind(HWND before) {
    const std::wstring kind = kindOf(before);
    if (IsWindowVisible(before) && !IsIconic(before) && !cloaked(before) && !isOurs(kind) && !isBar(kind)) return before;
    for (const core::Pane& pane : openWindows()) {
        const HWND window = HWND(std::intptr_t(pane.id));
        if (!(GetWindowLongPtrW(window, GWL_EXSTYLE) & (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)) && GetWindowTextLengthW(window) > 0) return window;
    }
    const HWND desk = GetShellWindow();
    return desk ? desk : GetDesktopWindow();
}

DWORD frontProcess() {
    const HWND front = GetForegroundWindow();
    return front ? behindWindow(front) : 0;
}

std::string pathOf(DWORD process) {
    const HANDLE handle = process ? OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, process) : nullptr;
    if (!handle) return {};
    wchar_t path[1024]{};
    DWORD length = DWORD(std::size(path));
    const bool ok = QueryFullProcessImageNameW(handle, 0, path, &length);
    CloseHandle(handle);
    return ok ? text::narrow(std::wstring(path, length)) : std::string();
}

bool callsFrom(DWORD process) {
    const std::string path = pathOf(process);
    if (core::programOf(path) == core::Program::Call) return true;
    // Teams et WhatsApp font leur son depuis un morceau de navigateur.
    if (!isWebPart(path)) return false;
    DWORD parent = parentOf(process);
    for (int i = 0; i < 3 && parent; ++i, parent = parentOf(parent)) {
        const std::string above = pathOf(parent);
        if (core::programOf(above) == core::Program::Call) return true;
        if (!isWebPart(above)) return false;
    }
    return false;
}

bool sameFamily(DWORD one, DWORD other) {
    if (!one || !other) return false;
    if (one == other) return true;
    const std::string front = pathOf(other);
    for (int i = 0; i < 4 && one; ++i, one = parentOf(one)) {
        if (one == other) return true;
        const std::string path = pathOf(one);
        if (!path.empty() && path == front && !isWebPart(path)) return true;
        if (!isWebPart(path)) return false;
    }
    return false;
}

bool Load::heavy() {
    FILETIME idle, kernel, user;
    if (!GetSystemTimes(&idle, &kernel, &user)) return false;
    const auto number = [](const FILETIME& t) { return (unsigned long long)(t.dwHighDateTime) << 32 | t.dwLowDateTime; };
    const unsigned long long total = number(kernel) + number(user), rest = number(idle);  // le temps du noyau compte aussi le repos
    const ULONGLONG time = GetTickCount64();
    if (!total_ || total <= total_ || float(rest - idle_) / float(total - total_) > 1 - kHeavy) calm_ = time;
    idle_ = rest, total_ = total;
    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof memory;
    if (!GlobalMemoryStatusEx(&memory) || memory.dwMemoryLoad < kFull) roomy_ = time;
    return time - calm_ > kHeavyFor || (time - roomy_ > kHeavyFor && time > quiet_);
}

void Load::told() { quiet_ = GetTickCount64() + kQuietFor; }

}  // namespace senses
