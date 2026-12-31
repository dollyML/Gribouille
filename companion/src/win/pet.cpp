#include "pet.h"

#include <shellapi.h>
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
constexpr int kWelcomeMs = 60000;     // la mascotte laisse le temps de lire
constexpr int kMargin = 8;            // distance au bord droit, au-dessus de l'horloge
constexpr int kDragThreshold = 6;
constexpr UINT kGreet = WM_APP;
constexpr wchar_t kGuest[] = L"GribouilleGuest";
constexpr wchar_t kSite[] = L"https://dollyml.github.io/Gribouille/";

std::int64_t now() { return std::int64_t(GetTickCount64()); }

std::wstring widen(const std::string& utf8) {
    const int size = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), int(utf8.size()), nullptr, 0);
    std::wstring wide(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), int(utf8.size()), wide.data(), size);
    return wide;
}

std::wstring badgeOf(const std::string& id) { return L"Gribouille-" + widen(id); }

const char* helloForNow() {
    SYSTEMTIME time;
    GetLocalTime(&time);
    return time.wHour >= 5 && time.wHour < 11 ? "hello-morning"
           : time.wHour >= 18 || time.wHour < 5 ? "hello-evening"
                                                : "hello";
}

HWND nextPet(HWND after) { return FindWindowExW(nullptr, after, kPetClass, nullptr); }

}  // namespace

Pet::Pet(HINSTANCE instance, const core::Manifest& manifest, const core::Payload& payload, const Decoder& decoder,
         const std::wstring& command, bool guest)
    : manifest_(manifest),
      settings_(manifest.id, command),
      sprites_(manifest, payload, decoder),
      bubble_(instance, manifest, payload, decoder),
      behavior_(manifest, now(), GetTickCount()),
      badge_(badgeOf(manifest.id)),
      guest_(guest) {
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

    if (guest_) {
        showBubble("welcome", kWelcomeMs);
    } else if (settings_.askedAutostart()) {
        sayHello();
    } else {
        settings_.setAskedAutostart();
        showBubble("question", kQuestionMs);
    }
}

Pet::~Pet() {
    if (window_) DestroyWindow(window_);
}

void Pet::greet(const std::string& id) {
    for (HWND other = nullptr; (other = nextPet(other));)
        if (GetPropW(other, badgeOf(id).c_str())) PostMessageW(other, kGreet, 0, 0);
}

void Pet::sendGuestsAway() {
    // On attend qu'elle soit partie : le nouveau venu s'assoit exactement à sa place.
    for (int i = 0; i < 80; ++i, Sleep(50)) {
        bool gone = true;
        for (HWND other = nullptr; (other = nextPet(other));) {
            if (!GetPropW(other, kGuest)) continue;
            if (i == 0) PostMessageW(other, WM_CLOSE, 0, 0);
            gone = false;
        }
        if (gone) return;
    }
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
    for (HWND other = nullptr; (other = nextPet(other));) {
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

void Pet::showBubble(const std::string& panel, int forMs, bool focus) {
    bubble_.show(panel, focus, rect(), desktop_.screen, desktop_.dpi);
    bubbleUntil_ = forMs ? now() + forMs : 0;
}

void Pet::sayHello() {
    const std::string panel = helloForNow();
    showBubble(manifest_.panel(panel) ? panel : "hello", kHelloMs);
}

void Pet::openMenu() { showBubble(!guest_ && settings_.autostart() ? "menu-on" : "menu-off", 0, true); }

// L'utilisateur a un jour désactivé Gribouille dans Windows, et lui seul peut revenir dessus.
void Pet::openStartupSettings() {
    bubble_.hide();
    ShellExecuteW(nullptr, L"open", L"ms-settings:startupapps", nullptr, nullptr, SW_SHOWNORMAL);
}

void Pet::bubbleClicked(const std::string& button) {
    bubbleUntil_ = 0;
    if (button == "bye") {
        bubble_.hide();
        behavior_.leave(now());
    } else if (button == "auto") {
        if (settings_.setAutostart(!settings_.autostart())) openMenu();
        else openStartupSettings();
    } else if (button == "new") {
        bubble_.hide();
        ShellExecuteW(nullptr, L"open", kSite, nullptr, nullptr, SW_SHOWNORMAL);
    } else {
        bubble_.hide();
        if (button == "yes" && !settings_.setAutostart(true)) openStartupSettings();
    }
}

LRESULT Pet::handle(UINT message, WPARAM w, LPARAM l) {
    switch (message) {
        case WM_TIMER:
            tick();
            return 0;
        case WM_LBUTTONDOWN:
            pressed_ = true;
            caress_.reset();
            GetCursorPos(&pressPoint_);
            pressX_ = x_;
            SetCapture(window_);
            return 0;
        case WM_MOUSEMOVE:
            if (pressed_) {
                POINT cursor;
                GetCursorPos(&cursor);
                moved(cursor.x);
            } else if (caress_.move(MulDiv(GET_X_LPARAM(l), 96, desktop_.dpi), now())) {
                behavior_.caress(now());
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
        case kGreet:
            if (hidden_ || !behavior_.greet(now())) return 0;
            if (!guest_) sayHello();
            else showBubble("welcome", kWelcomeMs);
            return 0;
        case WM_CLOSE:
            behavior_.leave(now());
            return 0;
        case WM_NCDESTROY:
            RemovePropW(window_, L"Seat");
            RemovePropW(window_, badge_.c_str());
            RemovePropW(window_, kGuest);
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
        SetPropW(window, self->badge_.c_str(), LongToHandle(1));
        if (self->guest_) SetPropW(window, kGuest, LongToHandle(1));
    }
    auto* self = reinterpret_cast<Pet*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    return self && self->window_ ? self->handle(message, w, l) : DefWindowProcW(window, message, w, l);
}
