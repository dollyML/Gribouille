#include "desktop.h"

#include <shellapi.h>
#include <shellscalingapi.h>

#include <algorithm>
#include <iterator>
#include <string_view>

Desktop Desktop::read() {
    Desktop d;
    const HMONITOR monitor = MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO info{};
    info.cbSize = sizeof info;
    GetMonitorInfoW(monitor, &info);
    d.screen = info.rcMonitor;
    d.ground = info.rcWork.bottom;

    UINT dpiX = 96, dpiY = 96;
    if (SUCCEEDED(GetDpiForMonitor(monitor, MDT_EFFECTIVE_DPI, &dpiX, &dpiY))) d.dpi = int(dpiX);

    // Une barre qui se cache toute seule ne réduit pas la zone de travail : on la suit quand elle apparaît.
    d.taskbar = FindWindowW(L"Shell_TrayWnd", nullptr);
    RECT bar{};
    if (d.taskbar && IsWindowVisible(d.taskbar) && GetWindowRect(d.taskbar, &bar)) {
        const bool atBottom = bar.right - bar.left > bar.bottom - bar.top && bar.top > d.screen.top + 100;
        if (atBottom) d.ground = std::min<int>(d.ground, bar.top);
    }
    return d;
}

bool fullScreenAppRunning(const RECT& screen) {
    QUERY_USER_NOTIFICATION_STATE state{};
    if (SUCCEEDED(SHQueryUserNotificationState(&state)) &&
        (state == QUNS_RUNNING_D3D_FULL_SCREEN || state == QUNS_PRESENTATION_MODE))
        return true;

    const HWND front = GetForegroundWindow();
    if (!front || front == GetShellWindow() || front == GetDesktopWindow()) return false;
    wchar_t name[64]{};
    GetClassNameW(front, name, int(std::size(name)));
    const std::wstring_view kind = name;
    // Le bureau et les vues de Windows (Alt+Tab, menu Démarrer) couvrent l'écran sans être des applications.
    if (kind == L"WorkerW" || kind == L"Progman" || kind == L"XamlExplorerHostIslandWindow" ||
        kind == L"Windows.UI.Core.CoreWindow" || kind == L"MultitaskingViewFrame")
        return false;
    RECT r{};
    return GetWindowRect(front, &r) && r.left <= screen.left && r.top <= screen.top && r.right >= screen.right &&
           r.bottom >= screen.bottom && !(GetWindowLongPtrW(front, GWL_STYLE) & WS_CAPTION);
}
