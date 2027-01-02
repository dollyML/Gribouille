#include "shelf.h"

#include <windows.h>

#include <objbase.h>
#include <shlobj.h>

#include <algorithm>
#include <utility>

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
    // Ceux de la première génération ne s'ouvrent plus : ils ne servent plus à personne.
    for (const std::wstring& other : ids()) {
        if (other == mine) continue;
        const std::wstring file = home + other + kExtension.data();
        const auto bytes = read(file);
        const auto payload = core::Payload::parse(bytes);
        const auto text = payload ? payload->find("manifest") : std::nullopt;
        if (text && core::Manifest::firstGeneration({reinterpret_cast<const char*>(text->data()), text->size()})) DeleteFileW(file.c_str());
    }
    return copy;
}

std::vector<Friend> others(const std::string& me) {
    std::vector<std::pair<std::uint64_t, Friend>> found;
    for (const std::wstring& name : ids()) {
        const std::wstring file = folder() + name + kExtension.data();
        const auto bytes = read(file);
        const auto manifest = core::Manifest::of(core::Payload::parse(bytes));
        WIN32_FILE_ATTRIBUTE_DATA about{};
        if (!manifest || manifest->id == me || !GetFileAttributesExW(file.c_str(), GetFileExInfoStandard, &about)) continue;
        found.push_back({std::uint64_t(about.ftLastWriteTime.dwHighDateTime) << 32 | about.ftLastWriteTime.dwLowDateTime, {manifest->id, file, *manifest}});
    }
    std::sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    std::vector<Friend> all;
    for (auto& [when, one] : found) all.push_back(std::move(one));
    return all;
}

bool bring(const std::wstring& file) {
    std::wstring exe(32768, L'\0');
    exe.resize(GetModuleFileNameW(nullptr, exe.data(), DWORD(exe.size())));
    std::wstring command = L"\"" + exe + L"\" \"" + file + L"\"";
    STARTUPINFOW start{};
    start.cb = sizeof start;
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &start, &process)) return false;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

void forget(const Friend& one) {
    Settings(one.id).forget();
    DeleteFileW(one.file.c_str());
}

bool wear(const std::wstring& file, const std::string& outfit) {
    const auto bytes = read(file);
    const auto payload = core::Payload::parse(bytes);
    const auto manifest = core::Manifest::of(payload);
    if (!manifest) return false;
    const core::Bytes text = *payload->find("manifest");
    auto kept = outfits();
    core::keepOutfit(kept, core::outfitOf(manifest->look));
    core::keepOutfit(kept, outfit);
    setOutfits(kept);
    return write(file, payload->with("manifest", core::Manifest::dressed({reinterpret_cast<const char*>(text.data()), text.size()}, core::wearing(manifest->look, outfit))));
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
