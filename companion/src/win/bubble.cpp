#include "bubble.h"

#include <windowsx.h>

#include <algorithm>

Bubble::Bubble(HINSTANCE instance, const core::Manifest& manifest, const core::Payload& payload, const Decoder& decoder)
    : manifest_(manifest), payload_(payload), decoder_(decoder) {
    WNDCLASSW kind{};
    kind.lpfnWndProc = proc;
    kind.hInstance = instance;
    kind.lpszClassName = L"GribouilleBubble";
    kind.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassW(&kind);
    window_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW, kind.lpszClassName, L"Gribouille",
                              WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, instance, this);
}

Bubble::~Bubble() {
    if (window_) DestroyWindow(window_);
}

void Bubble::show(const std::string& panel, bool focus, const RECT& pet, const RECT& screen, int dpi) {
    if (!manifest_.panel(panel)) return;
    panel_ = panel;
    hot_.clear();
    pressed_.clear();
    focus_ = focus;
    dpi_ = dpi;
    follow(pet, screen);
    render();
    ShowWindow(window_, focus ? SW_SHOW : SW_SHOWNOACTIVATE);
    if (focus) SetForegroundWindow(window_);
}

void Bubble::hide() {
    if (panel_.empty()) return;
    panel_.clear();
    ShowWindow(window_, SW_HIDE);
}

void Bubble::follow(const RECT& pet, const RECT& screen) {
    const core::Panel* panel = manifest_.panel(panel_);
    if (!panel) return;
    const int width = MulDiv(panel->width, dpi_, 96), height = MulDiv(panel->height, dpi_, 96);
    const int x = std::max<int>(screen.left, std::min<int>((pet.left + pet.right - width) / 2, screen.right - width));
    const int y = std::max<int>(screen.top, pet.top - height);
    if (x == x_ && y == y_) return;
    x_ = x;
    y_ = y;
    SetWindowPos(window_, HWND_TOPMOST, x, y, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
}

void Bubble::render() {
    const core::Panel* panel = manifest_.panel(panel_);
    if (!panel) return;
    const auto png = payload_.find("panel:" + panel_ + (hot_.empty() ? "" : ":" + hot_));
    Image image;
    if (!png || !decoder_.decode(*png, image)) return;
    canvas_.resize(MulDiv(panel->width, dpi_, 96), MulDiv(panel->height, dpi_, 96));
    canvas_.clear();
    canvas_.draw(resize(image, {0, 0, image.width, image.height}, canvas_.width(), canvas_.height()), 0, 0);
    canvas_.present(window_, x_, y_);
}

const core::Button* Bubble::buttonAt(LPARAM position) const {
    const core::Panel* panel = manifest_.panel(panel_);
    if (!panel) return nullptr;
    const int x = MulDiv(GET_X_LPARAM(position), 96, dpi_), y = MulDiv(GET_Y_LPARAM(position), 96, dpi_);
    for (const core::Button& button : panel->buttons)
        if (button.rect.contains(x, y)) return &button;
    return nullptr;
}

LRESULT Bubble::handle(UINT message, WPARAM w, LPARAM l) {
    switch (message) {
        case WM_MOUSEACTIVATE:
            return focus_ ? MA_ACTIVATE : MA_NOACTIVATE;
        case WM_MOUSEMOVE: {
            const core::Button* button = buttonAt(l);
            const std::string hot = button ? button->name : "";
            TRACKMOUSEEVENT track{sizeof track, TME_LEAVE, window_, 0};
            TrackMouseEvent(&track);
            SetCursor(LoadCursorW(nullptr, button ? IDC_HAND : IDC_ARROW));
            if (hot != hot_) {
                hot_ = hot;
                render();
            }
            return 0;
        }
        case WM_SETCURSOR:
            return TRUE;  // choisi dans WM_MOUSEMOVE
        case WM_MOUSELEAVE:
            if (!hot_.empty()) {
                hot_.clear();
                render();
            }
            return 0;
        case WM_LBUTTONDOWN: {
            const core::Button* button = buttonAt(l);
            pressed_ = button ? button->name : "";
            return 0;
        }
        case WM_LBUTTONUP: {
            const core::Button* button = buttonAt(l);
            const std::string name = button && button->name == pressed_ ? button->name : "";
            pressed_.clear();
            if (!name.empty() && onClick) onClick(name);
            return 0;
        }
        case WM_KEYDOWN:
            if (w == VK_ESCAPE) hide();
            return 0;
        case WM_ACTIVATE:
            if (LOWORD(w) == WA_INACTIVE && focus_) hide();
            return 0;
    }
    return DefWindowProcW(window_, message, w, l);
}

LRESULT CALLBACK Bubble::proc(HWND window, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_NCCREATE) {
        auto* self = static_cast<Bubble*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
        self->window_ = window;
        SetWindowLongPtrW(window, GWLP_USERDATA, LONG_PTR(self));
    }
    auto* self = reinterpret_cast<Bubble*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    return self ? self->handle(message, w, l) : DefWindowProcW(window, message, w, l);
}
