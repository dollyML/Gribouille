#include "bubble.h"

#include <windowsx.h>

#include <algorithm>
#include <cstdlib>
#include <utility>

#include "senses.h"

namespace {

constexpr int kTallest = 456;  // la plus grande page du menu, en pixels logiques
constexpr wchar_t kBubbleClass[] = L"GribouilleBubble";

}  // namespace

Bubble::Bubble(HINSTANCE instance, Letters& letters) : letters_(letters) {
    WNDCLASSW kind{};
    kind.lpfnWndProc = proc;
    kind.hInstance = instance;
    kind.lpszClassName = kBubbleClass;
    kind.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassW(&kind);
    window_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW, kind.lpszClassName, L"Gribouille",
                              WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, instance, this);
}

Bubble::~Bubble() {
    if (window_) DestroyWindow(window_);
}

bool Bubble::show(Sheet sheet, bool focus, const core::Him& him, const core::Box& area, int dpi) {
    layout_ = Layout(std::move(sheet), letters_, dpi);
    dpi_ = dpi;
    if (!hasField()) typed_.clear();
    hot_ = pressed_ = -1;
    focus_ = focus;
    // D'une page du menu à l'autre, la bulle reste là : seul son contenu change.
    if (!shown_) rise_ = 0, moved_ = GetTickCount64();
    shown_ = false;  // pour que la bulle suive, même si c'est une page du menu
    follow(him, area);
    if (layout_.sheet().yields && overNeighbour()) {
        ShowWindow(window_, SW_HIDE);
        return false;
    }
    shown_ = true;
    // Quand il parle, la souris passe au travers : la bulle ne gêne jamais ce qu'il y a dessous.
    const LONG_PTR style = GetWindowLongPtrW(window_, GWL_EXSTYLE);
    SetWindowLongPtrW(window_, GWL_EXSTYLE, layout_.sheet().isSpeech ? style | WS_EX_TRANSPARENT : style & ~LONG_PTR(WS_EX_TRANSPARENT));
    render();
    ShowWindow(window_, focus ? SW_SHOW : SW_SHOWNOACTIVATE);
    SetWindowPos(window_, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    if (!focus) {
        giveBack();
        return true;
    }
    if (const HWND front = GetForegroundWindow(); front != window_) front_ = front;
    SetForegroundWindow(window_);
    return true;
}

bool Bubble::overNeighbour() const {
    const RECT mine{spot_.x, spot_.y, spot_.x + layout_.width(), spot_.y + layout_.height()};
    for (HWND other = nullptr; (other = FindWindowExW(nullptr, other, kBubbleClass, nullptr));) {
        RECT theirs{}, both{};
        if (other != window_ && IsWindowVisible(other) && GetWindowRect(other, &theirs) && IntersectRect(&both, &mine, &theirs)) return true;
    }
    return false;
}

void Bubble::hide(bool give) {
    if (!shown_) return;
    shown_ = false;
    moved_ = GetTickCount64();
    // Dès maintenant, les clics passent au travers.
    SetWindowLongPtrW(window_, GWL_EXSTYLE, GetWindowLongPtrW(window_, GWL_EXSTYLE) | WS_EX_TRANSPARENT);
    if (give) giveBack();
}

// Sans ça, Windows nous laisse le clavier jusqu'à ce que la bulle s'efface, puis le donne au bouton Démarrer.
void Bubble::giveBack() {
    if (GetForegroundWindow() == window_) SetForegroundWindow(senses::behind(front_));
}

void Bubble::animate() {
    const ULONGLONG time = GetTickCount64();
    const float step = float(time - moved_) / 130;
    moved_ = time;
    rise_ = std::clamp(rise_ + (shown_ ? step : -step), 0.f, 1.f);
    if (!shown_ && rise_ <= 0) ShowWindow(window_, SW_HIDE);
    else present();
}

void Bubble::present() const {
    const float eased = rise_ * (2 - rise_);
    canvas_.present(window_, spot_.x, spot_.y + int((1 - eased) * 9 + 0.5f), eased);
}

void Bubble::follow(const core::Him& him, const core::Box& area) {
    if (shown_ && focus_) return;
    const core::Spot next = core::placeBubble(area, him, layout_.width(), layout_.height(), layout_.tail(), focus_ ? MulDiv(kTallest, dpi_, 96) : 0);
    const core::Spot last = std::exchange(spot_, next);
    if (!shown_) return;
    if (next.side != last.side || std::abs(next.tail - last.tail) > 2) return render();
    spot_.tail = last.tail;  // la pointe n'a presque pas bougé : inutile de tout redessiner
    if (next.x != last.x || next.y != last.y) present();
}

bool Bubble::hasField() const {
    const auto& items = layout_.sheet().items;
    return std::any_of(items.begin(), items.end(), [](const Entry& item) { return item.kind == Entry::Kind::Field; });
}

void Bubble::render() {
    layout_.paint(canvas_, letters_, hot_, spot_.side, spot_.tail, typed_);
    present();
}

void Bubble::run(int index) {
    if (index < 0) return;
    const auto action = layout_.item(index).action;  // une copie : l'action remplace souvent la page
    if (action) action();
}

LRESULT Bubble::handle(UINT message, WPARAM w, LPARAM l) {
    const POINT point{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
    const auto light = [&](int index) {
        if (index == hot_) return;
        hot_ = index;
        render();
    };
    switch (message) {
        case WM_MOUSEACTIVATE:
            return focus_ ? MA_ACTIVATE : MA_NOACTIVATE;
        case WM_MOUSEMOVE: {
            TRACKMOUSEEVENT track{sizeof track, TME_LEAVE, window_, 0};
            TrackMouseEvent(&track);
            if (pressed_ >= 0 && w & MK_LBUTTON && (std::abs(point.x - pressedAt_.x) > GetSystemMetrics(SM_CXDRAG) || std::abs(point.y - pressedAt_.y) > GetSystemMetrics(SM_CYDRAG))) {
                if (const auto drag = layout_.item(pressed_).drag) {  // une copie : la page peut changer pendant le trajet
                    pressed_ = -1;
                    drag();
                    return 0;
                }
            }
            const int index = layout_.at(point, spot_.side);
            SetCursor(LoadCursorW(nullptr, index >= 0 ? IDC_HAND : IDC_ARROW));
            light(index);
            return 0;
        }
        case WM_SETCURSOR:
            return TRUE;  // choisi dans WM_MOUSEMOVE
        case WM_MOUSELEAVE:
            light(-1);
            return 0;
        case WM_LBUTTONDOWN:
            pressed_ = layout_.at(point, spot_.side), pressedAt_ = point;
            return 0;
        case WM_LBUTTONUP: {
            const int index = layout_.at(point, spot_.side);
            if (std::exchange(pressed_, -1) == index) run(index);
            return 0;
        }
        case WM_KEYDOWN:
            if (w == VK_ESCAPE) hide();
            else if (w == VK_DOWN || w == VK_RIGHT || (w == VK_TAB && GetKeyState(VK_SHIFT) >= 0)) light(layout_.next(hot_, 1));
            else if (w == VK_UP || w == VK_LEFT || w == VK_TAB) light(layout_.next(hot_, -1));
            else if (w == VK_RETURN || (w == VK_SPACE && !hasField())) run(hot_ < 0 && hasField() ? layout_.next(-1, 1) : hot_);
            return 0;
        case WM_CHAR: {
            if (!hasField()) return 0;
            const std::wstring before = typed_;
            if (w == VK_BACK) {
                if (!typed_.empty()) typed_.pop_back();
            } else if (w == 22 && OpenClipboard(window_)) {  // Ctrl+V
                if (const HANDLE data = GetClipboardData(CF_UNICODETEXT))
                    if (const auto* text = static_cast<const wchar_t*>(GlobalLock(data))) {
                        for (; *text && typed_.size() < 60; ++text)
                            if (*text >= L' ') typed_ += *text;
                        GlobalUnlock(data);
                    }
                CloseClipboard();
            } else if (w >= L' ' && w != 127 && typed_.size() < 60) {
                typed_ += wchar_t(w);
            }
            if (typed_ != before) render();
            return 0;
        }
        case WM_ACTIVATE:
            if (LOWORD(w) == WA_INACTIVE && focus_) hide(false);  // on a cliqué ailleurs : le clavier y est déjà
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
