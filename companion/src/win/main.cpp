#include <windows.h>

#include <objbase.h>

#include <optional>
#include <string>

#include "pet.h"

namespace {

// Le .exe se lit lui-même : le site a rangé le dessin du compagnon à la fin du fichier.
class SelfFile {
public:
    SelfFile() {
        std::wstring path(32768, L'\0');
        path.resize(GetModuleFileNameW(nullptr, path.data(), DWORD(path.size())));
        const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                                        OPEN_EXISTING, 0, nullptr);
        if (file == INVALID_HANDLE_VALUE) return;
        LARGE_INTEGER size{};
        GetFileSizeEx(file, &size);
        if (const HANDLE mapping = CreateFileMappingW(file, nullptr, PAGE_READONLY, 0, 0, nullptr)) {
            view_ = static_cast<const std::uint8_t*>(MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0));
            CloseHandle(mapping);
        }
        CloseHandle(file);
        if (view_) size_ = std::size_t(size.QuadPart);
    }
    ~SelfFile() {
        if (view_) UnmapViewOfFile(view_);
    }
    SelfFile(const SelfFile&) = delete;
    SelfFile& operator=(const SelfFile&) = delete;
    core::Bytes bytes() const { return {view_, size_}; }

private:
    const std::uint8_t* view_ = nullptr;
    std::size_t size_ = 0;
};

int damaged() {
    MessageBoxW(nullptr,
                L"Ce fichier est vide ou abîmé. Retourne sur le site Gribouille et télécharge-le encore une fois.\n\n"
                L"This file is empty or damaged. Go back to the Gribouille website and download it again.",
                L"Gribouille", MB_OK | MB_ICONINFORMATION);
    return 1;
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    const SelfFile self;
    const auto payload = core::Payload::parse(self.bytes());
    if (!payload) return damaged();
    const auto text = payload->find("manifest");
    if (!text) return damaged();
    const auto manifest = core::Manifest::parse({reinterpret_cast<const char*>(text->data()), text->size()});
    if (!manifest || !manifest->anim("idle")) return damaged();

    // Ouvrir deux fois le même compagnon n'en crée pas un deuxième.
    const std::wstring mutex = L"Local\\Gribouille-" + std::wstring(manifest->id.begin(), manifest->id.end());
    const HANDLE single = CreateMutexW(nullptr, FALSE, mutex.c_str());
    if (single && GetLastError() == ERROR_ALREADY_EXISTS) return 0;

    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return 1;
    {
        const Decoder decoder;
        const Pet pet(instance, *manifest, *payload, decoder);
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
