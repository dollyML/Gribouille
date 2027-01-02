#include "disk.h"

#include <bcrypt.h>
#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>

#include <algorithm>
#include <array>
#include <functional>
#include <map>

#include "../core/files.h"
#include "text.h"

namespace disk {
namespace {

constexpr std::size_t kShown = 10, kGroups = 40;
constexpr unsigned long long kSmall = 64 << 10;  // plus petit, un doublon ne gêne personne
constexpr DWORD kPiece = 1 << 20;
// Un fichier qui n'est que dans le nuage : le lire le téléchargerait.
constexpr DWORD kAway = FILE_ATTRIBUTE_OFFLINE | 0x00040000 /* RECALL_ON_OPEN */ | 0x00400000 /* RECALL_ON_DATA_ACCESS */;

// Les adresses de plus de 260 lettres demandent ce préfixe.
std::wstring longer(const std::wstring& path) { return path.starts_with(L"\\\\") ? path : L"\\\\?\\" + path; }

std::wstring folder(REFKNOWNFOLDERID which) {
    PWSTR path = nullptr;
    std::wstring found;
    if (SUCCEEDED(SHGetKnownFolderPath(which, KF_FLAG_DONT_VERIFY, nullptr, &path))) found = path;
    CoTaskMemFree(path);
    return found;
}

std::wstring journal(const wchar_t* name = L"rangement.txt") {
    const std::wstring home = folder(FOLDERID_LocalAppData);
    if (home.empty()) return {};
    CreateDirectoryW((home + L"\\Gribouille").c_str(), nullptr);
    return home + L"\\Gribouille\\" + name;
}
// Un rangement en cours s'écrit à part. S'il est coupé au milieu, c'est lui qu'on défait.
std::wstring unfinished() { return journal(L"rangement-en-cours.txt"); }

struct File {
    std::wstring path;
    unsigned long long size = 0;
};

unsigned long long sizeIn(const WIN32_FIND_DATAW& data) { return (unsigned long long)(data.nFileSizeHigh) << 32 | data.nFileSizeLow; }
bool ordinary(const WIN32_FIND_DATAW& data) { return !(data.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)); }

// Une pile plutôt qu'une fonction qui s'appelle elle-même : un dossier très profond ne fait rien tomber.
void walk(const std::vector<std::wstring>& roots, const std::function<void(File&&)>& visit) {
    std::vector<std::wstring> left(roots.rbegin(), roots.rend());
    while (!left.empty()) {
        const std::wstring here = std::move(left.back());
        left.pop_back();
        WIN32_FIND_DATAW data;
        const HANDLE search = FindFirstFileExW((longer(here) + L"\\*").c_str(), FindExInfoBasic, &data, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
        if (search == INVALID_HANDLE_VALUE) continue;
        do {
            const std::wstring name = data.cFileName;
            if (name == L"." || name == L".." || !ordinary(data)) continue;
            if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                // Un raccourci de dossier mène ailleurs, ou tourne en rond. Les dossiers de programmeurs ont leurs raisons.
                const bool link = data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT && (data.dwReserved0 == IO_REPARSE_TAG_MOUNT_POINT || data.dwReserved0 == IO_REPARSE_TAG_SYMLINK);
                if (!link && !name.starts_with(L".") && name != L"node_modules") left.push_back(here + L"\\" + name);
            } else if (!(data.dwFileAttributes & kAway)) visit({here + L"\\" + name, sizeIn(data)});
        } while (FindNextFileW(search, &data));
        FindClose(search);
    }
}

// Ses dossiers, sans compter deux fois ceux qui sont rangés l'un dans l'autre.
std::vector<std::wstring> roots() {
    std::vector<std::wstring> all, kept;
    for (const KNOWNFOLDERID* which : {&FOLDERID_Downloads, &FOLDERID_Documents, &FOLDERID_Pictures, &FOLDERID_Videos, &FOLDERID_Music, &FOLDERID_Desktop})
        if (std::wstring path = folder(*which); !path.empty()) all.push_back(std::move(path));
    const auto inside = [](const std::wstring& path, const std::wstring& parent) {
        return path.size() >= parent.size() && CompareStringOrdinal(path.c_str(), int(parent.size()), parent.c_str(), int(parent.size()), TRUE) == CSTR_EQUAL && (path.size() == parent.size() || path[parent.size()] == L'\\');
    };
    for (std::size_t i = 0; i < all.size(); ++i) {
        bool covered = false;
        for (std::size_t j = 0; j < all.size(); ++j) covered = covered || (i != j && inside(all[i], all[j]) && (all[i].size() > all[j].size() || j < i));
        if (!covered) kept.push_back(all[i]);
    }
    return kept;
}

HANDLE openFor(const std::wstring& path) { return CreateFileW(longer(path).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr); }

// L'empreinte d'un fichier : tout entier, ou seulement son début et sa fin, pour écarter vite ceux qui diffèrent.
using Print = std::array<BYTE, 32>;
bool print(const std::wstring& path, bool whole, std::vector<BYTE>& piece, Print& result) {
    const HANDLE file = openFor(path);
    if (file == INVALID_HANDLE_VALUE) return false;
    BCRYPT_ALG_HANDLE kind = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    bool ok = BCryptOpenAlgorithmProvider(&kind, BCRYPT_SHA256_ALGORITHM, nullptr, 0) >= 0 && BCryptCreateHash(kind, &hash, nullptr, 0, nullptr, 0, 0) >= 0;
    const DWORD want = whole ? kPiece : DWORD(kSmall);
    for (int i = 0; ok; ++i) {
        DWORD read = 0;
        ok = ReadFile(file, piece.data(), want, &read, nullptr) != 0;
        if (!ok || !read) break;
        ok = BCryptHashData(hash, piece.data(), read, 0) >= 0;
        if (whole) continue;
        if (i) break;
        LARGE_INTEGER back{};
        back.QuadPart = -LONGLONG(kSmall);
        ok = ok && SetFilePointerEx(file, back, nullptr, FILE_END);
    }
    ok = ok && BCryptFinishHash(hash, result.data(), ULONG(result.size()), 0) >= 0;
    if (hash) BCryptDestroyHash(hash);
    if (kind) BCryptCloseAlgorithmProvider(kind, 0);
    CloseHandle(file);
    return ok;
}

// Deux noms pour un seul et même fichier : en jeter un ne libère rien.
unsigned long long identity(const std::wstring& path) {
    const HANDLE file = openFor(path);
    BY_HANDLE_FILE_INFORMATION info{};
    const bool ok = file != INVALID_HANDLE_VALUE && GetFileInformationByHandle(file, &info);
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    return ok ? ((unsigned long long)(info.nFileIndexHigh) << 32 | info.nFileIndexLow) ^ (unsigned long long)(info.dwVolumeSerialNumber) << 17 : 0;
}

void search(const std::wstring& where, const std::function<void(const WIN32_FIND_DATAW&)>& visit) {
    WIN32_FIND_DATAW data;
    const HANDLE found = FindFirstFileExW((longer(where) + L"\\*").c_str(), FindExInfoBasic, &data, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (found == INVALID_HANDLE_VALUE) return;
    do visit(data);
    while (FindNextFileW(found, &data));
    FindClose(found);
}

core::Heap heapIn(const WIN32_FIND_DATAW& data) {
    return data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY || !ordinary(data) ? core::Heap::None : core::heapOf(text::narrow(data.cFileName));
}

// Ouvert ailleurs, ou en train de tourner : ce n'est pas le moment de le déplacer.
bool inUse(const std::wstring& path) {
    const HANDLE file = CreateFileW(longer(path).c_str(), GENERIC_READ | DELETE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return true;
    CloseHandle(file);
    return false;
}

std::string readAll(const std::wstring& path) {
    const HANDLE file = openFor(path);
    if (file == INVALID_HANDLE_VALUE) return {};
    std::string text(std::min<DWORD>(GetFileSize(file, nullptr), 16 << 20), '\0');
    DWORD read = 0;
    if (!ReadFile(file, text.data(), DWORD(text.size()), &read, nullptr)) read = 0;
    CloseHandle(file);
    text.resize(read);
    return text;
}

}  // namespace

std::optional<std::string> biggest() {
    std::vector<File> top;
    const auto heavier = [](const File& a, const File& b) { return a.size > b.size; };
    walk(roots(), [&](File&& file) {
        if (top.size() == kShown && file.size <= top.back().size) return;
        top.insert(std::upper_bound(top.begin(), top.end(), file, heavier), std::move(file));
        if (top.size() > kShown) top.pop_back();
    });
    std::string text;
    for (const File& file : top) text += core::write(core::Found{file.size, text::narrow(file.path)});
    return text;
}

std::optional<std::string> twins() {
    std::map<unsigned long long, std::vector<std::wstring>> bySize;
    walk(roots(), [&](File&& file) {
        if (file.size >= kSmall) bySize[file.size].push_back(std::move(file.path));
    });
    std::vector<core::Twins> found;
    std::vector<BYTE> piece(kPiece);
    for (auto at = bySize.rbegin(); at != bySize.rend(); ++at) {
        if (at->second.size() < 2) continue;
        std::map<Print, std::vector<std::wstring>> likely, sure;
        Print mark{};
        for (std::wstring& path : at->second)
            if (print(path, false, piece, mark)) likely[mark].push_back(std::move(path));
        for (auto& [unused, paths] : likely) {
            if (paths.size() < 2) continue;
            std::vector<unsigned long long> seen;
            for (std::wstring& path : paths) {
                const unsigned long long id = identity(path);
                if (!id || std::find(seen.begin(), seen.end(), id) != seen.end() || !print(path, true, piece, mark)) continue;
                seen.push_back(id), sure[mark].push_back(std::move(path));
            }
        }
        for (const auto& [unused, paths] : sure) {
            if (paths.size() < 2) continue;
            core::Twins group{at->first, {}};
            for (const std::wstring& path : paths) group.paths.push_back(text::narrow(path));
            found.push_back(std::move(group));
        }
    }
    std::stable_sort(found.begin(), found.end(), [](const core::Twins& a, const core::Twins& b) { return a.waste() > b.waste(); });
    if (found.size() > kGroups) found.resize(kGroups);
    return core::write(found);
}

std::vector<int> waiting() {
    std::vector<int> count(std::size_t(core::Heap::Count));
    search(folder(FOLDERID_Downloads), [&](const WIN32_FIND_DATAW& data) { ++count[std::size_t(heapIn(data))]; });
    count[0] = 0;
    return count;
}

std::optional<std::string> sort(bool french) {
    const std::wstring home = folder(FOLDERID_Downloads), log = unfinished();
    if (home.empty() || log.empty()) return {};
    std::vector<std::pair<std::wstring, core::Heap>> files;
    search(home, [&](const WIN32_FIND_DATAW& data) {
        if (const core::Heap heap = heapIn(data); heap != core::Heap::None) files.push_back({data.cFileName, heap});
    });
    if (files.empty()) return "0\t0\n";
    // Chaque déplacement est noté avant d'être fait : même coupé au milieu, tout peut revenir.
    const HANDLE notes = CreateFileW(log.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_FLAG_WRITE_THROUGH, nullptr);
    if (notes == INVALID_HANDLE_VALUE) return {};
    int moved = 0, kept = 0;
    for (const auto& [name, heap] : files) {
        const std::wstring from = home + L"\\" + name, place = home + L"\\" + text::widen(core::heapName(heap, french));
        if (inUse(from)) {
            ++kept;
            continue;
        }
        CreateDirectoryW(longer(place).c_str(), nullptr);
        std::wstring to = place + L"\\" + name;
        for (int i = 2; exists(to) && i < 1000; ++i) to = place + L"\\" + text::widen(core::numbered(text::narrow(name), i));
        const std::string line = core::write(core::Move{text::narrow(from), text::narrow(to)});
        DWORD written = 0;
        const bool ok = WriteFile(notes, line.data(), DWORD(line.size()), &written, nullptr) && written == line.size() && MoveFileExW(longer(from).c_str(), longer(to).c_str(), 0);
        ++(ok ? moved : kept);
    }
    CloseHandle(notes);
    moved ? MoveFileExW(log.c_str(), journal().c_str(), MOVEFILE_REPLACE_EXISTING) : DeleteFileW(log.c_str());
    return std::to_string(moved) + "\t" + std::to_string(kept) + "\n";
}

bool undoable() {
    const std::wstring log = journal();
    return !log.empty() && (exists(log) || exists(unfinished()));
}

std::optional<std::string> undo() {
    const std::wstring log = exists(unfinished()) ? unfinished() : journal();
    if (log.empty()) return {};
    int back = 0, kept = 0;
    std::vector<std::wstring> places;
    for (const core::Move& move : core::readMoves(readAll(log))) {
        const std::wstring from = text::widen(move.from), to = text::widen(move.to);
        if (const std::wstring place = to.substr(0, to.rfind(L'\\')); std::find(places.begin(), places.end(), place) == places.end()) places.push_back(place);
        if (!exists(to)) continue;  // ouvert pendant le rangement, il n'a pas bougé ; ou on l'a déplacé depuis
        ++(!exists(from) && MoveFileExW(longer(to).c_str(), longer(from).c_str(), 0) ? back : kept);
    }
    for (const std::wstring& place : places) RemoveDirectoryW(longer(place).c_str());  // Windows refuse si le dossier n'est pas vide
    if (!kept) DeleteFileW(log.c_str());
    return std::to_string(back) + "\t" + std::to_string(kept) + "\n";
}

Room room() {
    ULARGE_INTEGER left{}, all{};
    GetDiskFreeSpaceExW(folder(FOLDERID_Profile).c_str(), &left, &all, nullptr);
    return {left.QuadPart, all.QuadPart};
}

Bin bin() {
    SHQUERYRBINFO info{};
    info.cbSize = sizeof info;
    if (FAILED(SHQueryRecycleBinW(nullptr, &info))) return {};
    return {(unsigned long long)info.i64Size, (unsigned long long)info.i64NumItems};
}

bool emptyBin() { return SUCCEEDED(SHEmptyRecycleBinW(nullptr, nullptr, SHERB_NOCONFIRMATION | SHERB_NOPROGRESSUI | SHERB_NOSOUND)); }

std::string note(const wchar_t* name) { return readAll(journal(name)); }
void note(const wchar_t* name, const std::string& text) {
    const std::wstring path = journal(name), fresh = path + L".nouveau";
    if (path.empty()) return;
    if (text.empty()) return void(DeleteFileW(path.c_str()));
    // Écrit à côté puis échangé : une coupure de courant ne laisse pas un carnet à moitié vide.
    const HANDLE file = CreateFileW(fresh.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    DWORD written = 0;
    const bool ok = file != INVALID_HANDLE_VALUE && WriteFile(file, text.data(), DWORD(text.size()), &written, nullptr) && written == text.size();
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    ok ? MoveFileExW(fresh.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) : DeleteFileW(fresh.c_str());
}

bool exists(const std::wstring& path) { return GetFileAttributesW(longer(path).c_str()) != INVALID_FILE_ATTRIBUTES; }

unsigned long long sizeOf(const std::wstring& path) {
    WIN32_FILE_ATTRIBUTE_DATA data{};
    return GetFileAttributesExW(longer(path).c_str(), GetFileExInfoStandard, &data) ? (unsigned long long)(data.nFileSizeHigh) << 32 | data.nFileSizeLow : 0;
}

bool discard(const std::vector<std::wstring>& paths) {
    std::wstring list;
    for (const std::wstring& path : paths) list += path, list += L'\0';
    if (list.empty()) return false;
    list += L'\0';
    SHFILEOPSTRUCTW action{};
    action.wFunc = FO_DELETE, action.pFrom = list.c_str();
    action.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI | FOF_WANTNUKEWARNING;
    return SHFileOperationW(&action) == 0 && !action.fAnyOperationsAborted;
}

void show(const std::wstring& path) {
    if (const PIDLIST_ABSOLUTE item = ILCreateFromPathW(path.c_str())) SHOpenFolderAndSelectItems(item, 0, nullptr, 0), ILFree(item);
}

}  // namespace disk
