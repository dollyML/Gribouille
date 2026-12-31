#include "settings.h"

#include <windows.h>

#include <iterator>
#include <utility>

#include "startup.h"

namespace {

constexpr wchar_t kRunKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t kRoot[] = L"Software\\Gribouille";

int readInt(const std::wstring& key, const wchar_t* name, int fallback) {
    DWORD value = 0, size = sizeof value;
    return RegGetValueW(HKEY_CURRENT_USER, key.c_str(), name, RRF_RT_REG_DWORD, nullptr, &value, &size) == ERROR_SUCCESS
               ? int(value)
               : fallback;
}

void writeInt(const std::wstring& key, const wchar_t* name, int value) {
    const DWORD data = DWORD(value);
    RegSetKeyValueW(HKEY_CURRENT_USER, key.c_str(), name, REG_DWORD, &data, sizeof data);
}

// Dans une application du Store, une seule entrée réveille tout le monde : elle reste tant que quelqu'un en a besoin.
bool someoneReturns() {
    HKEY root = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRoot, 0, KEY_READ, &root) != ERROR_SUCCESS) return false;
    bool found = false;
    wchar_t name[256];
    for (DWORD i = 0; !found; ++i) {
        DWORD length = DWORD(std::size(name));
        if (RegEnumKeyExW(root, i, name, &length, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;
        found = readInt(std::wstring(kRoot) + L"\\" + name, L"Returns", 0) != 0;
    }
    RegCloseKey(root);
    return found;
}

}  // namespace

Settings::Settings(const std::string& id, std::wstring command) : command_(std::move(command)) {
    const std::wstring wide(id.begin(), id.end());  // l'identifiant ne contient que de l'ASCII
    key_ = std::wstring(kRoot) + L"\\" + wide;
    runName_ = L"Gribouille-" + wide;
}

int Settings::offset(int fallback) const { return readInt(key_, L"Offset", fallback); }
void Settings::setOffset(int logical) const { writeInt(key_, L"Offset", logical); }
bool Settings::askedAutostart() const { return readInt(key_, L"AskedAutostart", 0) != 0; }
void Settings::setAskedAutostart() const { writeInt(key_, L"AskedAutostart", 1); }

bool Settings::wantsAutostart() const {
    if (startup::packaged()) return readInt(key_, L"Returns", 0) != 0;
    return RegGetValueW(HKEY_CURRENT_USER, kRunKey, runName_.c_str(), RRF_RT_REG_SZ, nullptr, nullptr, nullptr) ==
           ERROR_SUCCESS;
}

bool Settings::autostart() const { return wantsAutostart() && (!startup::packaged() || startup::enabled()); }

bool Settings::setAutostart(bool on) const {
    if (startup::packaged()) {
        writeInt(key_, L"Returns", on);
        if (on) return startup::enable();
        if (!someoneReturns()) startup::disable();
    } else if (on) {
        RegSetKeyValueW(HKEY_CURRENT_USER, kRunKey, runName_.c_str(), REG_SZ, command_.c_str(),
                        DWORD((command_.size() + 1) * sizeof(wchar_t)));
    } else {
        RegDeleteKeyValueW(HKEY_CURRENT_USER, kRunKey, runName_.c_str());
    }
    return true;
}

void Settings::refreshAutostart() const {
    if (!startup::packaged() && wantsAutostart()) setAutostart(true);
}

std::wstring lastPet() {
    wchar_t id[128]{};
    DWORD size = sizeof id;
    RegGetValueW(HKEY_CURRENT_USER, kRoot, L"Last", RRF_RT_REG_SZ, nullptr, id, &size);
    return id;
}

void setLastPet(const std::string& id) {
    const std::wstring wide(id.begin(), id.end());
    RegSetKeyValueW(HKEY_CURRENT_USER, kRoot, L"Last", REG_SZ, wide.c_str(), DWORD((wide.size() + 1) * sizeof(wchar_t)));
}
