#include "settings.h"

#include <windows.h>

#include <objbase.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <utility>

#include "../core/gift.h"
#include "startup.h"
#include "text.h"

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

std::wstring readText(const std::wstring& key, const wchar_t* name) {
    DWORD size = 0;
    if (RegGetValueW(HKEY_CURRENT_USER, key.c_str(), name, RRF_RT_REG_SZ, nullptr, nullptr, &size) != ERROR_SUCCESS) return {};
    std::wstring text(size / sizeof(wchar_t) + 1, L'\0');
    size = DWORD(text.size() * sizeof(wchar_t));
    if (RegGetValueW(HKEY_CURRENT_USER, key.c_str(), name, RRF_RT_REG_SZ, nullptr, text.data(), &size) != ERROR_SUCCESS) return {};
    return text.c_str();
}

void writeText(const std::wstring& key, const wchar_t* name, const std::wstring& text) {
    RegSetKeyValueW(HKEY_CURRENT_USER, key.c_str(), name, REG_SZ, text.c_str(), DWORD((text.size() + 1) * sizeof(wchar_t)));
}

int minutesNow() {
    FILETIME time;
    GetSystemTimeAsFileTime(&time);
    return int(((std::uint64_t(time.dwHighDateTime) << 32) | time.dwLowDateTime) / 600'000'000 - 220'000'000);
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
std::string Settings::memory() const {
    const std::wstring text = readText(key_, L"Memory");
    return {text.begin(), text.end()};  // des lettres et des chiffres seulement
}
void Settings::setMemory(const std::string& text) const { writeText(key_, L"Memory", {text.begin(), text.end()}); }

std::wstring Settings::petName(int species) const { return readText(key_, (L"Pet" + std::to_wstring(species)).c_str()); }
void Settings::setPetName(int species, const std::wstring& name) const { writeText(key_, (L"Pet" + std::to_wstring(species)).c_str(), name); }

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

void Settings::forget() const {
    setAutostart(false);
    RegDeleteTreeW(HKEY_CURRENT_USER, key_.c_str());
}

void Settings::refreshAutostart() const {
    if (!startup::packaged() && wantsAutostart()) setAutostart(true);
}

namespace shared {

int size() {
    const int size = readInt(kRoot, L"Size", 1);
    return size >= 0 && size <= 2 ? size : 1;
}
void setSize(int size) { writeInt(kRoot, L"Size", size); }
bool seasonal() { return readInt(kRoot, L"Seasonal", 1) != 0; }
void setSeasonal(bool on) { writeInt(kRoot, L"Seasonal", on); }
bool mingles() { return readInt(kRoot, L"Mingles", 1) != 0; }
void setMingles(bool on) { writeInt(kRoot, L"Mingles", on); }
bool concerts() { return readInt(kRoot, L"Concerts", 1) != 0; }
void setConcerts(bool on) { writeInt(kRoot, L"Concerts", on); }
bool sound() { return readInt(kRoot, L"Sound", 0) != 0; }
void setSound(bool on) { writeInt(kRoot, L"Sound", on); }

bool climbs() { return readInt(kRoot, L"Climbs", 1) != 0; }
void setClimbs(bool on) { writeInt(kRoot, L"Climbs", on); }
Dance dance() {
    const int choice = readInt(kRoot, L"Dance", 0);
    return choice == 1 ? Dance::Yes : choice == 2 ? Dance::No : Dance::Unasked;
}
void setDance(Dance choice) { writeInt(kRoot, L"Dance", int(choice)); }
int danceQuestions() { return readInt(kRoot, L"DanceAsked", 0); }
void countDanceQuestion() { writeInt(kRoot, L"DanceAsked", danceQuestions() + 1); }
bool likeYou() { return readInt(kRoot, L"LikeYou", 1) != 0; }
void setLikeYou(bool on) { writeInt(kRoot, L"LikeYou", on); }
bool calls() { return readInt(kRoot, L"Calls", 1) != 0; }
void setCalls(bool on) { writeInt(kRoot, L"Calls", on); }

bool hushes() { return readInt(kRoot, L"Hushes", 1) != 0; }
void setHushes(bool on) { writeInt(kRoot, L"Hushes", on); }
bool day() { return readInt(kRoot, L"Day", 0) != 0; }
void setDay(bool on) { writeInt(kRoot, L"Day", on); }
std::wstring mutedMics() { return readText(kRoot, L"Mics"); }
void setMutedMics(const std::wstring& list) { writeText(kRoot, L"Mics", list); }
std::wstring lowered() { return readText(kRoot, L"Lowered"); }
void setLowered(const std::wstring& list) { writeText(kRoot, L"Lowered", list); }

int gifts() { return std::max(0, readInt(kRoot, L"Gifts", 0)); }
bool receiveGift(const std::string& key) {
    std::string seen = text::narrow(readText(kRoot, L"GiftsSeen"));
    if (!core::receive(seen, key)) return false;
    writeText(kRoot, L"GiftsSeen", text::widen(seen));
    writeInt(kRoot, L"Gifts", gifts() + 1);
    return true;
}
std::string here() {
    std::string number = text::narrow(readText(kRoot, L"Here"));
    if (number.empty()) {
        GUID random{};
        if (FAILED(CoCreateGuid(&random))) return "0";
        char hex[17];
        std::snprintf(hex, sizeof hex, "%08lx%04x%04x", random.Data1, unsigned(random.Data2), unsigned(random.Data3));
        writeText(kRoot, L"Here", text::widen(number = hex));
    }
    return number;
}

core::City city() {
    return {text::narrow(readText(kRoot, L"City")), {}, text::narrow(readText(kRoot, L"Latitude")), text::narrow(readText(kRoot, L"Longitude"))};
}
void setCity(const core::City& city) {
    writeText(kRoot, L"Latitude", text::widen(city.latitude));
    writeText(kRoot, L"Longitude", text::widen(city.longitude));
    writeText(kRoot, L"City", text::widen(city.name));
    RegDeleteKeyValueW(HKEY_CURRENT_USER, kRoot, L"WeatherAt");
}
void forgetCity() {
    for (const wchar_t* name : {L"City", L"Latitude", L"Longitude", L"WeatherAt", L"Sky", L"Celsius"}) RegDeleteKeyValueW(HKEY_CURRENT_USER, kRoot, name);
}

Report report() {
    const int at = readInt(kRoot, L"WeatherAt", 0);
    if (!at) return {};
    const int age = minutesNow() - at;
    const int sky = readInt(kRoot, L"Sky", 0);
    return {{sky >= 0 && sky <= int(core::Sky::Snow) ? core::Sky(sky) : core::Sky::Unknown, float(readInt(kRoot, L"Celsius", 1000))}, age < 0 ? -1 : age};
}
void setReport(const core::Weather& weather) {
    writeInt(kRoot, L"Sky", int(weather.sky));
    writeInt(kRoot, L"Celsius", int(std::lround(weather.celsius)));
    writeInt(kRoot, L"WeatherAt", minutesNow());
}

}  // namespace shared

std::wstring lastPet() { return readText(kRoot, L"Last"); }
void setLastPet(const std::string& id) { writeText(kRoot, L"Last", {id.begin(), id.end()}); }
