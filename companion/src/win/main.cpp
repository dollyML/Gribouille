#include <windows.h>

#include <dwmapi.h>
#include <objbase.h>
#include <shellapi.h>

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "atelier.h"
#include "file.h"
#include "pet.h"
#include "settings.h"
#include "shelf.h"
#include "text.h"

// Le même programme sert de deux façons :
//  - le site a rangé un compagnon à la fin du .exe : il le montre, et c'est tout ;
//  - sinon c'est l'application installée : elle ouvre les fichiers .gribouille, et son atelier (atelier.h) les fabrique.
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

bool readable(const std::wstring& file) {
    const auto bytes = shelf::read(file);
    return core::Manifest::of(core::Payload::parse(bytes)).has_value();
}

// Un compagnon fait avant la deuxième génération n'est pas abîmé : il faut seulement le refaire.
bool firstGeneration(const std::optional<core::Payload>& payload) {
    const auto text = payload ? payload->find("manifest") : std::nullopt;
<<<<<<< HEAD
    if (!text) return std::nullopt;
    return core::Manifest::parse({reinterpret_cast<const char*>(text->data()), text->size()});
=======
    return text && core::Manifest::firstGeneration({reinterpret_cast<const char*>(text->data()), text->size()});
}

int tooOld() {
    MessageBoxW(nullptr,
                L"Ce compagnon vient de l'ancien Gribouille. Refais-le sur le site : il y a bien plus de choix maintenant !\n\n"
                L"This companion comes from the old Gribouille. Make it again on the website: there is much more to choose from now!",
                L"Gribouille", MB_OK | MB_ICONINFORMATION);
    return 1;
>>>>>>> ancien-compagnon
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

<<<<<<< HEAD
int live(HINSTANCE instance, core::Bytes file, const std::wstring& command, bool guest) {
    const auto payload = core::Payload::parse(file);
    const auto manifest = readManifest(payload);
=======
// `file` : son fichier sur l'étagère, qu'il réécrit quand il se change ; vide pour un .exe ou la mascotte.
int live(HINSTANCE instance, core::Bytes bytes, const std::wstring& file, const std::wstring& command, bool guest) {
    const auto payload = core::Payload::parse(bytes);
    const auto manifest = core::Manifest::of(payload);
>>>>>>> ancien-compagnon
    if (!manifest) return damaged();

    // Ouvrir deux fois le même compagnon n'en crée pas un deuxième : celui qui est là salue, ou se change.
    const std::wstring mutex = L"Local\\Gribouille-" + std::wstring(manifest->id.begin(), manifest->id.end());
    const HANDLE single = CreateMutexW(nullptr, FALSE, mutex.c_str());
    if (single && GetLastError() == ERROR_ALREADY_EXISTS) {
        Pet::greet(manifest->id);
        return 0;
    }
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return 1;
    if (!guest) Pet::sendGuestsAway();
    {
<<<<<<< HEAD
        Pet pet(instance, *manifest, *payload, command, guest);
=======
        Pet pet(instance, *manifest, *payload, file, command, guest);
>>>>>>> ancien-compagnon
        keepAlive(pet);
    }
    CoUninitialize();
    if (single) CloseHandle(single);
    return 0;
}

int openFile(HINSTANCE instance, const Paths& me, const std::wstring& file) {
    const std::vector<std::uint8_t> bytes = shelf::read(file);
    const auto payload = core::Payload::parse(bytes);
    const auto manifest = core::Manifest::of(payload);
    if (!manifest) return firstGeneration(payload) ? tooOld() : damaged();
    // À partir d'ici on se sert de la copie rangée : le fichier téléchargé peut être déplacé ou effacé.
    std::wstring kept = shelf::pathOf(manifest->id);
    if (lstrcmpiW(file.c_str(), kept.c_str()) != 0) kept = shelf::keep(bytes, manifest->id);
    // Tant qu'il est assis, son fichier peut changer, mais pas disparaître.
    const HANDLE held = kept.empty() ? INVALID_HANDLE_VALUE : CreateFileW(kept.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    const int result = live(instance, bytes, kept, quoted(me.exe) + L" " + quoted(kept.empty() ? file : kept), false);
    if (held != INVALID_HANDLE_VALUE) CloseHandle(held);
    return result;
}

// La mascotte livrée avec l'application : elle garde la place pendant qu'on fait son compagnon dans l'atelier.
int welcome(HINSTANCE instance, const Paths& me) {
    atelier::open();
    const bool french = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_FRENCH;
    const auto bytes = shelf::read(me.folder + (french ? L"accueil-fr.gribouille" : L"accueil-en.gribouille"));
    return live(instance, bytes, {}, {}, true);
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
        if (core::Payload::parse(self.bytes())) return live(instance, self.bytes(), {}, quoted(me.exe), false);
    }

    int count = 0;
    PWSTR* const arguments = CommandLineToArgvW(GetCommandLineW(), &count);
    const std::wstring file = arguments && count > 1 ? arguments[1] : L"", which = arguments && count > 2 ? arguments[2] : L"";
    LocalFree(arguments);
    if (file == atelier::kCommand) return atelier::run(instance, text::narrow(which));
    if (!file.empty()) return openFile(instance, me, file);

    // Windows réveille l'application par une copie du programme nommée GribouilleReveil.exe (voir store/).
    const bool atStartup = lstrcmpiW(me.name.c_str(), L"GribouilleReveil.exe") == 0;
    auto pets = shelf::pets(atStartup);
    // Gardé d'avant une mise à jour, un compagnon peut être devenu illisible : on fait comme s'il n'était pas là.
    std::erase_if(pets, [](const std::wstring& file) { return !readable(file); });
    if (pets.empty()) return atStartup ? 0 : welcome(instance, me);
    // Il est déjà là et on rouvre Gribouille : c'est pour le changer.
    if (const std::string last = text::narrow(lastPet()); !atStartup && Pet::seated(last) && atelier::open(last)) return 0;
    for (std::size_t i = 1; i < pets.size(); ++i) openInAnotherProcess(me, pets[i]);
    return openFile(instance, me, pets[0]);
}
