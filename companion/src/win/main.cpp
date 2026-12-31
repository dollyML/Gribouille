#include <windows.h>

#include <objbase.h>
#include <shellapi.h>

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
    auto manifest = core::Manifest::parse({reinterpret_cast<const char*>(text->data()), text->size()});
    return manifest && manifest->anim("idle") ? manifest : std::nullopt;
}

int damaged() {
    MessageBoxW(nullptr,
                L"Ce fichier est vide ou abîmé. Retourne sur le site Gribouille et télécharge-le encore une fois.\n\n"
                L"This file is empty or damaged. Go back to the Gribouille website and download it again.",
                L"Gribouille", MB_OK | MB_ICONINFORMATION);
    return 1;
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
        const Decoder decoder;
        const Pet pet(instance, *manifest, *payload, decoder, command, guest);
        MSG message;
        while (GetMessageW(&message, nullptr, 0, 0) > 0) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    CoUninitialize();
    if (single) CloseHandle(single);
    return 0;
}

int openFile(HINSTANCE instance, const Paths& me, const std::wstring& file) {
    std::string id;
    {
        const FileView view(file);
        const auto manifest = readManifest(core::Payload::parse(view.bytes()));
        if (!manifest) return damaged();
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
    const auto pets = shelf::pets(atStartup);
    if (pets.empty()) return atStartup ? 0 : welcome(instance, me);
    for (std::size_t i = 1; i < pets.size(); ++i) openInAnotherProcess(me, pets[i]);
    return openFile(instance, me, pets[0]);
}
