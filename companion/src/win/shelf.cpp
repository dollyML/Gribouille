#include "shelf.h"

#include <windows.h>

#include <objbase.h>
#include <shlobj.h>

#include "settings.h"

namespace {

constexpr std::wstring_view kExtension = L".gribouille";

std::wstring folder() {
    PWSTR local = nullptr;
    std::wstring path;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local)))
        path = std::wstring(local) + L"\\Gribouille\\";
    CoTaskMemFree(local);
    return path;
}

std::vector<std::wstring> ids() {
    std::vector<std::wstring> all;
    WIN32_FIND_DATAW found{};
    const HANDLE search = FindFirstFileW((folder() + L"*" + kExtension.data()).c_str(), &found);
    if (search == INVALID_HANDLE_VALUE) return all;
    do {
        const std::wstring_view name = found.cFileName;
        if (name.size() > kExtension.size() && name.ends_with(kExtension))
            all.emplace_back(name.substr(0, name.size() - kExtension.size()));
    } while (FindNextFileW(search, &found));
    FindClose(search);
    return all;
}

bool returns(const std::wstring& id) { return Settings(std::string(id.begin(), id.end())).wantsAutostart(); }

}  // namespace

namespace shelf {

std::wstring keep(const std::wstring& file, const std::string& id) {
    const std::wstring home = folder();
    if (home.empty()) return file;
    CreateDirectoryW(home.c_str(), nullptr);
    const std::wstring wide(id.begin(), id.end()), copy = home + wide + kExtension.data();
    // Il sort de l'étagère : ce n'est pas un nouveau choix, on ne range rien.
    if (lstrcmpiW(file.c_str(), copy.c_str()) == 0) return copy;
    // La copie échoue si ce compagnon est déjà assis (il tient son fichier) : elle existe alors déjà.
    if (!CopyFileW(file.c_str(), copy.c_str(), FALSE) && GetFileAttributesW(copy.c_str()) == INVALID_FILE_ATTRIBUTES)
        return file;
    setLastPet(id);
    // Un compagnon encore assis tient son fichier : Windows refuse de l'effacer, ce sera pour la prochaine fois.
    for (const std::wstring& other : ids())
        if (other != wide && !returns(other)) DeleteFileW((home + other + kExtension.data()).c_str());
    return copy;
}

std::vector<std::wstring> pets(bool returningOnly) {
    std::vector<std::wstring> files;
    const std::wstring last = lastPet();
    for (const std::wstring& id : ids())
        if (returns(id) || (!returningOnly && id == last)) files.push_back(folder() + id + kExtension.data());
    return files;
}

}  // namespace shelf
