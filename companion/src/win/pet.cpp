#include "pet.h"

#include <windowsx.h>

#include <cstdlib>
#include <string>

#include "../core/placement.h"

namespace {

constexpr UINT_PTR kTimer = 1;
constexpr UINT kTickMs = 30;
constexpr int kLookEveryMs = 500;     // vérification de la barre des tâches et du plein écran
constexpr int kHelloMs = 5000;        // durée de la bulle « bonjour »
constexpr int kQuestionMs = 30000;    // sans réponse, la question du démarrage vaut « non »
constexpr int kMargin = 8;            // distance au bord droit, au-dessus de l'horloge
constexpr int kDragThreshold = 6;

std::int64_t now() { return std::int64_t(GetTickCount64()); }

std::wstring widen(const std::string& utf8) {
    const int size = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), int(utf8.size()), nullptr, 0);
    std::wstring wide(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), int(utf8.size()), wide.data(), size);
    return wide;
}

}  // namespace

Pet::Pet(HINSTANCE instance, const core::Manifest& manifest, const core::Payload& payload, const Decoder& decoder)
    : manifest_(manifest),
      settings_(manifest.id),
      sprites_(manifest, payload, decoder),
      bubble_(instance, manifest, payload, decoder),
      behavior_(manifest, now(), GetTickCount()) {
    settings_.refreshAutostart();
    bubble_.onClick = [this](const std::string& button) { bubbleClicked(button); };

    WNDCLASSW kind{};
    kind.lpfnWndProc = proc;
    kind.hInstance = instance;
    kind.lpszClassName = kPetClass;
    kind.hCursor = LoadCursorW(nullptr, IDC_HAND);
    kind.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    RegisterClassW(&kind);
    // Sans activation : cliquer sur le compagnon n'interrompt jamais ce qu'on est en train d'écrire.
    CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kind.lpszClassName,
                    widen(manifest.name).c_str(), WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, instance, this);

    lookAtDesktop();
    render();
    ShowWindow(window_, SW_SHOWNOACTIVATE);
    SetTimer(window_, kTimer, kTickMs, nullptr);

    if (settings_.askedAutostart()) {
        bubble_.show("hello", false, rect(), desktop_.screen, desktop_.dpi);
        bubbleUntil_ = now() + kHelloMs;
    } else {
        settings_.setAskedAutostart();
        bubble_.show("question", false, rect(), desktop_.screen, desktop_.dpi);
        bubbleUntil_ = now() + kQuestionMs;
    }
}

Pet::~Pet() {
    if (window_) DestroyWindow(window_);
}

RECT Pet::rect() const { return {x_, y_, x_ + canvas_.width(), y_ + canvas_.height()}; }

void Pet::lookAtDesktop() {
    nextLook_ = now() + kLookEveryMs;
    const Desktop previous = desktop_;
    desktop_ = Desktop::read();
    if (canvas_.width() == 0 || previous.dpi != desktop_.dpi) {
        sprites_.setDpi(desktop_.dpi);
        canvas_.resize(sprites_.px(manifest_.cellWidth), sprites_.px(manifest_.cellHeight));
        shownFrame_ = -1;
        if (bubble_.visible()) bubble_.show(bubble_.panel(), false, rect(), desktop_.screen, desktop_.dpi);
    }
    if (!dragging_) place();

    const bool hide = fullScreenAppRunning(desktop_.screen);
    if (hide != hidden_) {
        hidden_ = hide;
        if (hide) bubble_.hide();
        ShowWindow(window_, hide ? SW_HIDE : SW_SHOWNOACTIVATE);
    }
    // La barre des tâches se remet parfois devant : on reprend sa place, sans voler le clavier.
    if (!hidden_) SetWindowPos(window_, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

void Pet::place() {
    std::vector<core::Span> taken;
    for (HWND other = nullptr; (other = FindWindowExW(nullptr, other, kPetClass, nullptr));) {
        // Seul le plus ancien garde sa place, sinon deux voisins se fuiraient sans fin.
        RECT r{};
        if (other != window_ && GetPropW(other, L"Seat") && IsWindowVisible(other) && GetWindowRect(other, &r) &&
            HandleToLong(GetPropW(other, L"Seat")) < HandleToLong(GetPropW(window_, L"Seat")))
            taken.push_back({int(r.left), int(r.right)});
    }
    const int offset = sprites_.px(settings_.offset(kMargin));
    x_ = core::placeX({int(desktop_.screen.left), int(desktop_.screen.right)}, canvas_.width(), offset, taken);
    y_ = desktop_.ground - canvas_.height();
    SetWindowPos(window_, nullptr, x_, y_, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    bubble_.follow(rect(), desktop_.screen);
}

void Pet::tick() {
    const std::int64_t time = now();
    if (time >= nextLook_) lookAtDesktop();
    if (bubbleUntil_ && time >= bubbleUntil_) {
        bubbleUntil_ = 0;
        bubble_.hide();
    }
    behavior_.update(time);
    if (behavior_.state() == core::Behavior::State::Gone) {
        PostQuitMessage(0);
        return;
    }
    if (!hidden_) render();
}

void Pet::render() {
    if (shownFrame_ == behavior_.frame() && shownAnim_ == behavior_.anim()) return;
    shownAnim_ = behavior_.anim();
    shownFrame_ = behavior_.frame();
    sprites_.draw(shownAnim_, shownFrame_, canvas_);
    canvas_.present(window_, x_, y_);
}

void Pet::moved(int cursorX) {
    if (!dragging_) {
        if (std::abs(cursorX - pressPoint_.x) < sprites_.px(kDragThreshold)) return;
        dragging_ = true;
        bubble_.hide();
        behavior_.grab(now());
    }
    const int max = desktop_.screen.right - canvas_.width();
    x_ = std::max<int>(desktop_.screen.left, std::min<int>(max, pressX_ + cursorX - pressPoint_.x));
    SetWindowPos(window_, nullptr, x_, y_, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void Pet::dropped() {
    const int offset = desktop_.screen.right - canvas_.width() - x_;
    settings_.setOffset(MulDiv(offset, 96, desktop_.dpi));
    dragging_ = false;
    behavior_.release(now());
}

void Pet::openMenu() {
    bubbleUntil_ = 0;
    bubble_.show(settings_.autostart() ? "menu-on" : "menu-off", true, rect(), desktop_.screen, desktop_.dpi);
}

void Pet::bubbleClicked(const std::string& button) {
    bubbleUntil_ = 0;
    if (button == "bye") {
        bubble_.hide();
        behavior_.leave(now());
    } else if (button == "auto") {
        settings_.setAutostart(!settings_.autostart());
        openMenu();
    } else {
        if (button == "yes") settings_.setAutostart(true);
        bubble_.hide();
    }
}

LRESULT Pet::handle(UINT message, WPARAM w, LPARAM l) {
    switch (message) {
        case WM_TIMER:
            tick();
            return 0;
        case WM_LBUTTONDOWN:
            pressed_ = true;
            GetCursorPos(&pressPoint_);
            pressX_ = x_;
            SetCapture(window_);
            return 0;
        case WM_MOUSEMOVE:
            if (pressed_) {
                POINT cursor;
                GetCursorPos(&cursor);
                moved(cursor.x);
            }
            return 0;
        case WM_LBUTTONUP:
            if (!pressed_) return 0;
            pressed_ = false;
            if (dragging_) dropped();
            else behavior_.click(now());
            ReleaseCapture();
            return 0;
        case WM_CAPTURECHANGED:
            pressed_ = false;
            if (dragging_) dropped();
            return 0;
        case WM_RBUTTONUP:
            openMenu();
            return 0;
        case WM_DISPLAYCHANGE:
        case WM_SETTINGCHANGE:
        case WM_DPICHANGED:
            nextLook_ = 0;  // au prochain battement, une fois que Windows a fini de tout déplacer
            return 0;
        case WM_CLOSE:
            behavior_.leave(now());
            return 0;
        case WM_NCDESTROY:
            RemovePropW(window_, L"Seat");
            window_ = nullptr;
            return 0;
    }
    return DefWindowProcW(window_, message, w, l);
}

LRESULT CALLBACK Pet::proc(HWND window, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_NCCREATE) {
        auto* self = static_cast<Pet*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
        self->window_ = window;
        SetWindowLongPtrW(window, GWLP_USERDATA, LONG_PTR(self));
        // Heure d'arrivée, en dixièmes de seconde : sert à savoir qui était assis en premier.
        SetPropW(window, L"Seat", LongToHandle(LONG(GetTickCount64() / 100 % 0x7FFFFFFF) + 1));
    }
    auto* self = reinterpret_cast<Pet*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    return self && self->window_ ? self->handle(message, w, l) : DefWindowProcW(window, message, w, l);
}
