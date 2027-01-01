#include <windows.h>

#include <dwmapi.h>
#include <objbase.h>
#include <shellapi.h>

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>

#include "file.h"
#include "pet.h"
#include "shelf.h"

// Le même programme sert de deux façons :
//  - le site a rangé un compagnon à la fin du .exe : il le montre, et c'est tout ;
//  - sinon c'est l'application installée : elle ouvre les fichiers .gribouille que le site fabrique.
namespace {

struct Paths {
    std::wstring exe, folder, name;
};

Paths whereAmI() {
    std::wstring path(32768, L'\0');
    path.resize(GetModuleFileNameW(nullptr, path.data(), DWORD(path.size())));
    const std::size_t slash = path.rfind(L'\\') + 1;
    return {path, path.substr(0, slash), path.substr(slash)};
}

std::wstring quoted(const std::wstring& path) { return L"\"" + path + L"\""; }

std::optional<core::Manifest> readManifest(const std::optional<core::Payload>& payload) {
    const auto text = payload ? payload->find("manifest") : std::nullopt;
    if (!text) return std::nullopt;
    return core::Manifest::parse({reinterpret_cast<const char*>(text->data()), text->size()});
}

bool readable(const std::wstring& file) {
    const FileView view(file);
    return readManifest(core::Payload::parse(view.bytes())).has_value();
}

// Un compagnon fait avant la deuxième génération n'est pas abîmé : il faut seulement le refaire.
bool firstGeneration(const std::optional<core::Payload>& payload) {
    const auto text = payload ? payload->find("manifest") : std::nullopt;
    return text && core::Manifest::firstGeneration({reinterpret_cast<const char*>(text->data()), text->size()});
}

int tooOld() {
    MessageBoxW(nullptr,
                L"Ce compagnon vient de l'ancien Gribouille. Refais-le sur le site : il y a bien plus de choix maintenant !\n\n"
                L"This companion comes from the old Gribouille. Make it again on the website: there is much more to choose from now!",
                L"Gribouille", MB_OK | MB_ICONINFORMATION);
    return 1;
}

int damaged() {
    MessageBoxW(nullptr,
                L"Ce fichier est vide ou abîmé. Retourne sur le site Gribouille et télécharge-le encore une fois.\n\n"
                L"This file is empty or damaged. Go back to the Gribouille website and download it again.",
                L"Gribouille", MB_OK | MB_ICONINFORMATION);
    return 1;
}

// Une minuterie ordinaire de Windows est irrégulière : celle-ci est précise, et chaque image part avec l'écran.
void keepAlive(Pet& pet) {
    constexpr DWORD kPrecise = 2;  // CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, Windows 10 1803 et plus récent
    HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, kPrecise, TIMER_ALL_ACCESS);
    if (!timer) timer = CreateWaitableTimerExW(nullptr, nullptr, 0, TIMER_ALL_ACCESS);
    for (int wait = 0;;) {
        LARGE_INTEGER due{};
        due.QuadPart = -10'000LL * std::max(wait, 1);
        SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
        for (bool resting = true; resting;) {
            resting = MsgWaitForMultipleObjectsEx(1, &timer, 1000, QS_ALLINPUT, MWMO_INPUTAVAILABLE) == WAIT_OBJECT_0 + 1;
            MSG message;
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
                if (message.message == WM_QUIT) {
                    CloseHandle(timer);
                    return;
                }
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
        }
        wait = pet.tick();
        if (wait < 20) DwmFlush();
    }
}

int live(HINSTANCE instance, core::Bytes file, const std::wstring& command, bool guest) {
    const auto payload = core::Payload::parse(file);
    const auto manifest = readManifest(payload);
    if (!manifest) return damaged();

    // Ouvrir deux fois le même compagnon n'en crée pas un deuxième : celui qui est là salue.
    const std::wstring mutex = L"Local\\Gribouille-" + std::wstring(manifest->id.begin(), manifest->id.end());
    const HANDLE single = CreateMutexW(nullptr, FALSE, mutex.c_str());
    if (single && GetLastError() == ERROR_ALREADY_EXISTS) {
        Pet::greet(manifest->id);
        return 0;
    }
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return 1;
    if (!guest) Pet::sendGuestsAway();
    {
        Pet pet(instance, *manifest, *payload, command, guest);
        keepAlive(pet);
    }
    CoUninitialize();
    if (single) CloseHandle(single);
    return 0;
}

int openFile(HINSTANCE instance, const Paths& me, const std::wstring& file) {
    std::string id;
    {
        const FileView view(file);
        const auto payload = core::Payload::parse(view.bytes());
        const auto manifest = readManifest(payload);
        if (!manifest) return firstGeneration(payload) ? tooOld() : damaged();
        id = manifest->id;
    }
    // À partir d'ici on lit la copie rangée : le fichier téléchargé peut être déplacé ou effacé.
    const std::wstring kept = shelf::keep(file, id);
    const FileView view(kept);
    return live(instance, view.bytes(), quoted(me.exe) + L" " + quoted(kept), false);
}

// La mascotte livrée avec l'application : elle explique comment choisir son compagnon.
int welcome(HINSTANCE instance, const Paths& me) {
    const bool french = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_FRENCH;
    const FileView view(me.folder + (french ? L"accueil-fr.gribouille" : L"accueil-en.gribouille"));
    return live(instance, view.bytes(), {}, true);
}

void openInAnotherProcess(const Paths& me, const std::wstring& file) {
    std::wstring command = quoted(me.exe) + L" " + quoted(file);
    STARTUPINFOW start{};
    start.cb = sizeof start;
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(me.exe.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &start, &process))
        return;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    const Paths me = whereAmI();
    {
        const FileView self(me.exe);
        if (core::Payload::parse(self.bytes())) return live(instance, self.bytes(), quoted(me.exe), false);
    }

    int count = 0;
    PWSTR* const arguments = CommandLineToArgvW(GetCommandLineW(), &count);
    const std::wstring file = arguments && count > 1 ? arguments[1] : L"";
    LocalFree(arguments);
    if (!file.empty()) return openFile(instance, me, file);

    // Windows réveille l'application par une copie du programme nommée GribouilleReveil.exe (voir store/).
    const bool atStartup = lstrcmpiW(me.name.c_str(), L"GribouilleReveil.exe") == 0;
    auto pets = shelf::pets(atStartup);
    // Gardé d'avant une mise à jour, un compagnon peut être devenu illisible : on fait comme s'il n'était pas là.
    std::erase_if(pets, [](const std::wstring& file) { return !readable(file); });
    if (pets.empty()) return atStartup ? 0 : welcome(instance, me);
    for (std::size_t i = 1; i < pets.size(); ++i) openInAnotherProcess(me, pets[i]);
    return openFile(instance, me, pets[0]);
}
