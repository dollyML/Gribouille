// Le décor du film : un dessin posé par-dessus le bureau, sous toutes les fenêtres.
//   fond.exe <jour.bmp> <nuit.bmp>     WM_APP : lequel montrer ;  WM_APP + 1 : le repère rose du montage
#include <windows.h>
static HBITMAP pictures[2];
static int shown = 0;
static bool mark = false;
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
    switch (m) {
        case WM_APP: shown = int(a) & 1; InvalidateRect(w, nullptr, FALSE); return 0;
        case WM_APP + 1: mark = a != 0; InvalidateRect(w, nullptr, FALSE); UpdateWindow(w); return 0;
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_WINDOWPOSCHANGING: reinterpret_cast<WINDOWPOS*>(b)->hwndInsertAfter = HWND_BOTTOM; return 0;
        case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr, IDC_ARROW)); return TRUE;
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(w, &ps), from = CreateCompatibleDC(dc);
            SelectObject(from, pictures[shown]);
            BitBlt(dc, 0, 0, 1920, 1080, from, 0, 0, SRCCOPY);
            DeleteDC(from);
            if (mark) { RECT r{0, 0, 48, 48}; HBRUSH pink = CreateSolidBrush(RGB(255, 0, 255)); FillRect(dc, &r, pink); DeleteObject(pink); }
            EndPaint(w, &ps);
            return 0;
        }
        case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, m, a, b);
}
int main(int argc, char** argv) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    for (int i = 0; i < 2 && i + 1 < argc; ++i) pictures[i] = HBITMAP(LoadImageA(nullptr, argv[i + 1], IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE | LR_CREATEDIBSECTION));
    WNDCLASSW kind{};
    kind.lpfnWndProc = proc, kind.hInstance = GetModuleHandleW(nullptr), kind.lpszClassName = L"Fond";
    RegisterClassW(&kind);
    // Jusqu'à la barre des tâches seulement : par-dessus, Windows croirait à un plein écran et la rangerait.
    RECT area;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    HWND w = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"Fond", L"", WS_POPUP, 0, 0, 1920, area.bottom, nullptr, nullptr, kind.hInstance, nullptr);
    SetWindowPos(w, HWND_BOTTOM, 0, 0, 1920, area.bottom, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    for (MSG m; GetMessageW(&m, nullptr, 0, 0) > 0;) DispatchMessageW(&m);
}
