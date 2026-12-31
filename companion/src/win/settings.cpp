#include "settings.h"

#include <windows.h>

namespace {

constexpr wchar_t kRunKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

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

std::wstring quotedExePath() {
    std::wstring path(32768, L'\0');
    path.resize(GetModuleFileNameW(nullptr, path.data(), DWORD(path.size())));
    return L"\"" + path + L"\"";
}

}  // namespace

Settings::Settings(const std::string& id) {
    const std::wstring wide(id.begin(), id.end());  // l'identifiant ne contient que de l'ASCII
    key_ = L"Software\\Gribouille\\" + wide;
    runName_ = L"Gribouille-" + wide;
}

int Settings::offset(int fallback) const { return readInt(key_, L"Offset", fallback); }
void Settings::setOffset(int logical) const { writeInt(key_, L"Offset", logical); }
bool Settings::askedAutostart() const { return readInt(key_, L"AskedAutostart", 0) != 0; }
void Settings::setAskedAutostart() const { writeInt(key_, L"AskedAutostart", 1); }

bool Settings::autostart() const {
    return RegGetValueW(HKEY_CURRENT_USER, kRunKey, runName_.c_str(), RRF_RT_REG_SZ, nullptr, nullptr, nullptr) ==
           ERROR_SUCCESS;
}

void Settings::setAutostart(bool on) const {
    if (!on) {
        RegDeleteKeyValueW(HKEY_CURRENT_USER, kRunKey, runName_.c_str());
        return;
    }
    const std::wstring path = quotedExePath();
    RegSetKeyValueW(HKEY_CURRENT_USER, kRunKey, runName_.c_str(), REG_SZ, path.c_str(),
                    DWORD((path.size() + 1) * sizeof(wchar_t)));
}

void Settings::refreshAutostart() const {
    if (autostart()) setAutostart(true);
}
