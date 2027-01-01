#include "shelf.h"

#include <windows.h>

#include <objbase.h>
#include <shlobj.h>

#include "../core/outfit.h"
#include "settings.h"

namespace {

constexpr std::wstring_view kExtension = L".gribouille";
constexpr wchar_t kWardrobe[] = L"garde-robe.txt";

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

std::wstring pathOf(const std::string& id) { return folder() + std::wstring(id.begin(), id.end()) + kExtension.data(); }

std::wstring keep(core::Bytes file, const std::string& id) {
    const std::wstring home = folder(), copy = pathOf(id), mine(id.begin(), id.end());
    if (home.empty()) return {};
    CreateDirectoryW(home.c_str(), nullptr);
    if (!write(copy, file)) return {};
    setLastPet(id);
    // Un compagnon encore assis tient son fichier : Windows refuse de l'effacer, ce sera pour la prochaine fois.
    for (const std::wstring& other : ids())
        if (other != mine && !returns(other)) DeleteFileW((home + other + kExtension.data()).c_str());
    return copy;
}

std::vector<std::uint8_t> read(const std::wstring& file) {
    std::vector<std::uint8_t> bytes;
    const HANDLE in = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (in == INVALID_HANDLE_VALUE) return bytes;
    LARGE_INTEGER size{};
    DWORD got = 0;
    if (GetFileSizeEx(in, &size) && size.QuadPart < 64 << 20) {
        bytes.resize(std::size_t(size.QuadPart));
        if (!ReadFile(in, bytes.data(), DWORD(bytes.size()), &got, nullptr)) got = 0;
        bytes.resize(got);
    }
    CloseHandle(in);
    return bytes;
}

bool write(const std::wstring& file, core::Bytes bytes) {
    const HANDLE out = CreateFileW(file.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (out == INVALID_HANDLE_VALUE) return false;
    DWORD put = 0;
    const bool done = WriteFile(out, bytes.data(), DWORD(bytes.size()), &put, nullptr) && put == bytes.size();
    CloseHandle(out);
    return done;
}

std::vector<std::string> outfits() {
    const std::vector<std::uint8_t> text = read(folder() + kWardrobe);
    return core::readOutfits({reinterpret_cast<const char*>(text.data()), text.size()});
}

void setOutfits(const std::vector<std::string>& outfits) {
    const std::string text = core::writeOutfits(outfits);
    CreateDirectoryW(folder().c_str(), nullptr);
    write(folder() + kWardrobe, {reinterpret_cast<const std::uint8_t*>(text.data()), text.size()});
}

std::vector<std::wstring> pets(bool returningOnly) {
    std::vector<std::wstring> files;
    const std::wstring last = lastPet();
    for (const std::wstring& id : ids())
        if (returns(id) || (!returningOnly && id == last)) files.push_back(folder() + id + kExtension.data());
    return files;
}

}  // namespace shelf
