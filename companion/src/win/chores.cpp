#include "chores.h"

#include <powrprof.h>
#include <psapi.h>
#include <tlhelp32.h>

#include <algorithm>
#include <iterator>

#include "senses.h"
#include "text.h"

namespace chores {
namespace {

// Le même chiffre que le Gestionnaire des tâches. Les Windows plus anciens ne le donnent pas.
struct Counters : PROCESS_MEMORY_COUNTERS_EX {
    SIZE_T PrivateWorkingSetSize;
    ULONG64 SharedCommitUsage;
};

std::uint64_t number(const FILETIME& t) { return std::uint64_t(t.dwHighDateTime) << 32 | t.dwLowDateTime; }

std::uint64_t memoryOf(HANDLE process) {
    Counters all{};
    if (K32GetProcessMemoryInfo(process, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&all), sizeof all) && all.PrivateWorkingSetSize) return all.PrivateWorkingSetSize;
    PROCESS_MEMORY_COUNTERS_EX some{};
    if (!K32GetProcessMemoryInfo(process, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&some), sizeof some)) return 0;
    return std::min(some.PrivateUsage, some.WorkingSetSize);
}

std::string folder(UINT (WINAPI* ask)(LPWSTR, UINT)) {
    wchar_t path[MAX_PATH]{};
    return ask(path, MAX_PATH) ? text::narrow(path) + "\\" : std::string();
}
UINT WINAPI ownFolder(LPWSTR path, UINT size) {
    const DWORD length = GetModuleFileNameW(nullptr, path, size);
    if (!length || length == size) return 0;
    wchar_t* last = path;
    for (wchar_t* c = path; *c; ++c)
        if (*c == L'\\') last = c;
    *last = 0;
    return UINT(last - path);
}

// Windows demande ce droit avant d'endormir l'ordinateur. Tout le monde l'a, mais il faut l'allumer.
void allowSleep() {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token)) return;
    TOKEN_PRIVILEGES rights{};
    rights.PrivilegeCount = 1, rights.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    if (LookupPrivilegeValueW(nullptr, L"SeShutdownPrivilege", &rights.Privileges[0].Luid)) AdjustTokenPrivileges(token, FALSE, &rights, 0, nullptr, nullptr);
    CloseHandle(token);
}

}  // namespace

std::vector<core::Running> running() {
    std::vector<core::Running> list;
    const HANDLE all = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (all == INVALID_HANDLE_VALUE) return list;
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof entry;
    for (BOOL more = Process32FirstW(all, &entry); more; more = Process32NextW(all, &entry)) {
        core::Running one;
        one.id = entry.th32ProcessID, one.parent = entry.th32ParentProcessID, one.path = senses::pathOf(one.id);
        if (const HANDLE process = one.path.empty() ? nullptr : OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, one.id)) {
            FILETIME born{}, ended{}, kernel{}, user{};
            if (GetProcessTimes(process, &born, &ended, &kernel, &user)) one.born = number(born), one.work = number(kernel) + number(user);
            one.memory = memoryOf(process);
            CloseHandle(process);
        }
        // Les services de Windows, l'antivirus : personne ne peut les fermer, et il n'en parle pas.
        if (DWORD session = 0; ProcessIdToSessionId(one.id, &session) && session == 0) one.path.clear();
        list.push_back(std::move(one));
    }
    CloseHandle(all);
    return list;
}

std::vector<core::Hog> hogs(const std::vector<core::Running>& list, const std::vector<core::Running>& before) {
    return core::hogs(list, before, {folder(GetWindowsDirectoryW), folder(ownFolder)});
}

std::wstring nameOf(const std::string& path) {
    const std::wstring file = text::widen(path);
    DWORD unused = 0;
    if (const DWORD size = GetFileVersionInfoSizeW(file.c_str(), &unused)) {
        std::vector<BYTE> data(size);
        struct Tongue {
            WORD language, page;
        }* tongue = nullptr;
        UINT length = 0;
        if (GetFileVersionInfoW(file.c_str(), 0, size, data.data()) && VerQueryValueW(data.data(), L"\\VarFileInfo\\Translation", reinterpret_cast<void**>(&tongue), &length) && length >= sizeof *tongue) {
            wchar_t key[64], *name = nullptr;
            wsprintfW(key, L"\\StringFileInfo\\%04x%04x\\FileDescription", tongue->language, tongue->page);
            if (VerQueryValueW(data.data(), key, reinterpret_cast<void**>(&name), &length) && length > 1 && name[0] && name[0] != L' ') return std::wstring(name).substr(0, 40);
        }
    }
    const std::size_t slash = file.rfind(L'\\'), dot = file.rfind(L'.');
    std::wstring name = file.substr(slash + 1, dot == std::wstring::npos || dot < slash + 1 ? dot : dot - slash - 1);
    if (!name.empty()) CharUpperBuffW(name.data(), 1);
    return name;
}

int memoryUsed() {
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof status;
    return GlobalMemoryStatusEx(&status) ? int(status.dwMemoryLoad) : 0;
}

std::vector<HWND> windowsOf(const std::vector<std::uint32_t>& ids) {
    struct Search {
        const std::vector<std::uint32_t>& ids;
        std::vector<HWND> found;
    } search{ids, {}};
    EnumWindows([](HWND window, LPARAM data) -> BOOL {
        auto& s = *reinterpret_cast<Search*>(data);
        if (!IsWindowVisible(window) || GetWindow(window, GW_OWNER) || GetWindowTextLengthW(window) == 0 || senses::cloaked(window)) return TRUE;
        if (GetWindowLongPtrW(window, GWL_EXSTYLE) & (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)) return TRUE;
        if (const DWORD process = senses::behindWindow(window); std::find(s.ids.begin(), s.ids.end(), process) != s.ids.end()) s.found.push_back(window);
        return TRUE;
    }, LPARAM(&search));
    return search.found;
}

bool close(const std::vector<HWND>& windows) {
    bool all = true;
    for (const HWND window : windows)
        // Une fenêtre qui pose déjà une question ne se ferme pas avec sa croix : on la laisse tranquille.
        if (IsWindowEnabled(window)) all = PostMessageW(window, WM_CLOSE, 0, 0) && all;
    return all;
}

void sleep(HWND window) {
    SYSTEM_POWER_CAPABILITIES able{};
    if (GetPwrCapabilities(&able) && (able.SystemS1 || able.SystemS2 || able.SystemS3)) {
        allowSleep();
        if (SetSuspendState(FALSE, FALSE, FALSE)) return;  // on revient ici quand l'ordinateur se réveille
    }
    DefWindowProcW(window, WM_SYSCOMMAND, SC_MONITORPOWER, 2);
}

void stayAwake(bool on) { SetThreadExecutionState(on ? ES_CONTINUOUS | ES_SYSTEM_REQUIRED : ES_CONTINUOUS); }

}  // namespace chores
