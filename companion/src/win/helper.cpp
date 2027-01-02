#include "helper.h"

#include <roapi.h>

#include <algorithm>
#include <iterator>

#include "disk.h"
#include "picture.h"
#include "text.h"

namespace {

constexpr wchar_t kCommand[] = L"--travail";
constexpr const wchar_t* kWorks[] = {L"", L"lire", L"alleger", L"gros", L"doublons", L"ranger", L"annuler", L"jeter", L"vider"};
constexpr std::size_t kLongest = 4 << 20;  // une réponse raisonnable
constexpr SIZE_T kMost = SIZE_T(700) << 20;  // un fichier piégé ne mange pas toute la mémoire

}  // namespace

bool Helper::start(Work work, const std::vector<std::wstring>& arguments) {
    stop();
    std::wstring exe(32768, L'\0');
    exe.resize(GetModuleFileNameW(nullptr, exe.data(), DWORD(exe.size())));
    SECURITY_ATTRIBUTES shared{sizeof shared, nullptr, TRUE};
    std::wstring command = L"\"" + exe + L"\" " + kCommand + L" " + kWorks[int(work)];
    for (const std::wstring& one : arguments) command += L" \"" + one + L"\"";
    if (command.size() > 32000) return stop(), false;  // plus long, Windows refuse
    HANDLE write = nullptr;
    if (!CreatePipe(&pipe_, &write, &shared, 0)) return false;
    SetHandleInformation(pipe_, HANDLE_FLAG_INHERIT, 0);
    // Seul le tuyau passe de l'un à l'autre : aucun autre fichier ouvert ici ne reste accroché là-bas.
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    std::vector<BYTE> room(size);
    const auto list = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(room.data());
    STARTUPINFOEXW info{};
    info.StartupInfo.cb = sizeof info, info.StartupInfo.dwFlags = STARTF_USESTDHANDLES, info.StartupInfo.hStdOutput = write, info.lpAttributeList = list;
    PROCESS_INFORMATION born{};
    const bool ok = InitializeProcThreadAttributeList(list, 1, 0, &size) && UpdateProcThreadAttribute(list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, &write, sizeof write, nullptr, nullptr) &&
                    CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, TRUE, EXTENDED_STARTUPINFO_PRESENT | CREATE_SUSPENDED | BELOW_NORMAL_PRIORITY_CLASS, nullptr, nullptr, &info.StartupInfo, &born);
    DeleteProcThreadAttributeList(list);
    CloseHandle(write);
    if (!ok) return stop(), false;
    // Si le compagnon s'en va, son aide s'en va aussi.
    if ((job_ = CreateJobObjectW(nullptr, nullptr))) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE | JOB_OBJECT_LIMIT_PROCESS_MEMORY;
        limits.ProcessMemoryLimit = kMost;
        SetInformationJobObject(job_, JobObjectExtendedLimitInformation, &limits, sizeof limits);
        AssignProcessToJobObject(job_, born.hProcess);
    }
    ResumeThread(born.hThread);
    CloseHandle(born.hThread);
    process_ = born.hProcess, work_ = work;
    return true;
}

void Helper::stop() {
    if (process_) TerminateProcess(process_, 1), CloseHandle(process_);
    if (job_) CloseHandle(job_);
    if (pipe_) CloseHandle(pipe_);
    process_ = job_ = pipe_ = nullptr, work_ = Work::None;
    text_.clear(), text_.shrink_to_fit();
}

std::optional<Helper::Answer> Helper::poll() {
    if (!process_) return {};
    const bool over = WaitForSingleObject(process_, 0) == WAIT_OBJECT_0;  // avant de lire : ce qui reste est alors complet
    for (DWORD waiting = 0; PeekNamedPipe(pipe_, nullptr, 0, nullptr, &waiting, nullptr) && waiting;) {
        char some[4096];
        DWORD read = 0;
        if (!ReadFile(pipe_, some, std::min<DWORD>(waiting, sizeof some), &read, nullptr) || !read) break;
        if (text_.size() < kLongest) text_.append(some, read);
    }
    if (!over) return {};
    DWORD code = 1;
    GetExitCodeProcess(process_, &code);
    Answer answer{work_, code == 0, std::move(text_)};
    stop();
    return answer;
}

std::optional<int> Helper::serve(const std::vector<std::wstring>& arguments) {
    if (arguments.size() < 2 || arguments[0] != kCommand) return {};
    const std::wstring argument = arguments.size() > 2 ? arguments[2] : L"";
    // Un raté ne montre pas la fenêtre d'erreur de Windows : le compagnon s'excuse lui-même.
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    // La corbeille est à l'Explorateur, qui veut un fil à lui ; lire une image, c'est l'inverse.
    const bool shell = arguments[1] == kWorks[int(Work::Discard)] || arguments[1] == kWorks[int(Work::Empty)];
    if (FAILED(RoInitialize(shell ? RO_INIT_SINGLETHREADED : RO_INIT_MULTITHREADED))) return 1;
    std::optional<std::string> answer;
    for (std::size_t i = 1; i < std::size(kWorks); ++i) {
        if (arguments[1] != kWorks[i]) continue;
        switch (Work(i)) {
            case Work::Read: answer = picture::read(argument); break;
            case Work::Lighten: answer = picture::lighten(argument); break;
            case Work::Biggest: answer = disk::biggest(); break;
            case Work::Twins: answer = disk::twins(); break;
            case Work::Sort: answer = disk::sort(argument == L"fr"); break;
            case Work::Undo: answer = disk::undo(); break;
            case Work::Discard: answer = disk::discard({arguments.begin() + 2, arguments.end()}) ? std::optional("") : std::nullopt; break;
            case Work::Empty: answer = disk::emptyBin() ? std::optional("") : std::nullopt; break;
            default: break;
        }
    }
    if (!answer) return 1;
    const HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    for (std::size_t sent = 0; sent < answer->size();) {
        DWORD some = 0;
        if (!WriteFile(out, answer->data() + sent, DWORD(std::min<std::size_t>(answer->size() - sent, 1 << 15)), &some, nullptr) || !some) return 1;
        sent += some;
    }
    return 0;
}
