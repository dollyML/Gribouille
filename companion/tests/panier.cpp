#include <windows.h>

#include <objbase.h>
#include <shellapi.h>

#include <string>
#include <vector>

#include "../src/win/pocket.h"
#include "../src/win/text.h"

// Pour les essais : panier.exe <fichier à donner> <fichier où noter ce qu'on reçoit> [mégaoctets de mémoire à remplir].
// On prend le fichier en tirant sa fenêtre, et on peut lui en déposer.
namespace {

std::wstring given, notes;

LRESULT CALLBACK proc(HWND window, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_LBUTTONDOWN) return pocket::dragOut(window, {given}), 0;
    if (message == WM_DESTROY) return PostQuitMessage(0), 0;
    return DefWindowProcW(window, message, w, l);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    int count = 0;
    PWSTR* const arguments = CommandLineToArgvW(GetCommandLineW(), &count);
    if (count < 3 || FAILED(OleInitialize(nullptr))) return 1;
    given = arguments[1], notes = arguments[2];
    const std::vector<char> heavy(count > 3 ? std::size_t(_wtoi(arguments[3])) << 20 : 0, 1);
    WNDCLASSW kind{};
    kind.lpfnWndProc = proc, kind.hInstance = instance, kind.lpszClassName = L"Panier", kind.hbrBackground = HBRUSH(COLOR_WINDOW + 1), kind.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassW(&kind);
    const HWND window = CreateWindowExW(WS_EX_TOPMOST, L"Panier", L"Panier", WS_POPUP | WS_BORDER | WS_VISIBLE, 40, 300, 240, 160, nullptr, nullptr, instance, nullptr);
    pocket::Basket basket([] {}, [](std::vector<std::wstring> paths) {
        std::string text;
        for (const std::wstring& path : paths) text += text::narrow(path) + "\n";
        const HANDLE file = CreateFileW(notes.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        DWORD written = 0;
        WriteFile(file, text.data(), DWORD(text.size()), &written, nullptr);
        CloseHandle(file);
    });
    RegisterDragDrop(window, &basket);
    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0) DispatchMessageW(&message);
    return 0;
}
