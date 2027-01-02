#include "parcel.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

#include "../../../engine/missions.h"
#include "../core/outfit.h"
#include "pet.h"
#include "settings.h"
#include "shelf.h"
#include "text.h"

using grib::Box;

namespace {

constexpr wchar_t kClass[] = L"GribouilleCadeau";
constexpr float kSide = 118, kAbove = 262, kBelow = 16;
constexpr grib::Color kYellow = grib::rgb(0xffe27a);

double seconds() {
    LARGE_INTEGER count, each;
    QueryPerformanceCounter(&count);
    QueryPerformanceFrequency(&each);
    return double(count.QuadPart) / double(each.QuadPart);
}

Entry line(Entry::Kind kind, std::wstring text, bool soft = false) {
    Entry item;
    item.kind = kind;
    item.text = std::move(text);
    item.on = soft;
    return item;
}
Entry button(std::wstring text, Entry::Icon icon, std::function<void()> action, int share = 1) {
    Entry item = line(Entry::Kind::Button, std::move(text));
    item.icon = icon, item.action = std::move(action), item.share = share;
    return item;
}

}  // namespace

Parcel::Parcel(HINSTANCE instance, const core::Gift& gift, const core::Payload& payload, bool french)
    : gift_(gift), manifest_(gift.outfit ? std::nullopt : core::Manifest::of(payload)), french_(french), letters_(instance), bubble_(instance, letters_), mine_(gift.from == shared::here()) {
    if (manifest_) {
        look_ = grib::Look::parse(manifest_->look);
        if (const auto png = payload.find("photo")) photo_ = Photo::decode(*png);
        look_.picture = photo_.picture(), look_.photo = look_.photo && photo_;
    } else {
        const std::wstring file = shelf::pathOf(text::narrow(lastPet()));
        const auto bytes = shelf::read(file);
        if (const auto mine = core::Manifest::of(core::Payload::parse(bytes))) wearer_ = file, wearerName_ = text::widen(mine->name);
    }
    desktop_ = Desktop::read();
    scale_ = kSizes[shared::size()] * float(desktop_.dpi) / 96;
    x_ = Pet::freeSpot(desktop_, scale_);
    canvas_.resize(int(std::ceil(2 * kSide * scale_)), int(std::ceil((kAbove + kBelow) * scale_)));
    raster_.resize(canvas_.width(), canvas_.height());
    raster_.setHalo(1.3f * scale_);

    WNDCLASSW kind{};
    kind.lpfnWndProc = proc;
    kind.hInstance = instance;
    kind.lpszClassName = kClass;
    kind.hCursor = LoadCursorW(nullptr, IDC_HAND);
    kind.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    RegisterClassW(&kind);
    CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kClass, say(L"Cadeau", L"Gift"), WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, instance, this);
    become(Box::Falling);
    render();
    ShowWindow(window_, SW_SHOWNOACTIVATE);
}

Parcel::~Parcel() {
    if (window_) DestroyWindow(window_);
}

void Parcel::become(Box stage) { stage_ = stage, since_ = seconds(); }

int Parcel::tick() {
    const double t = seconds() - since_;
    if (const auto time = std::int64_t(GetTickCount64()); time >= nextLook_) {
        nextLook_ = time + 500;
        // La barre des tâches peut bouger, ou un film commencer.
        desktop_ = Desktop::read();
        const bool hide = fullScreenAppRunning(desktop_.screen);
        if (hide) bubble_.hide();
        ShowWindow(window_, hide ? SW_HIDE : SW_SHOWNOACTIVATE);
        if (!hide) SetWindowPos(window_, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
    if (stage_ == Box::Falling && t >= grib::kBoxFalls) become(Box::Waiting), invite();
    if (stage_ == Box::Opening && t >= grib::kBoxOpens) become(Box::Open), reveal();
    render();
    if (bubble_.moving()) bubble_.animate();
    return stage_ == Box::Waiting && !bubble_.moving() ? 31 : 14;
}

void Parcel::render() {
    raster_.clear();
    const float time = float(seconds() - since_);
    grib::Pen pen(raster_, {scale_, 0, 0, scale_, kSide * scale_, kAbove * scale_}, int(time * 3));
    grib::drawBox(pen, manifest_ ? &look_ : nullptr, stage_, time, time);
    canvas_.take(raster_);
    const int left = x_ - int(kSide * scale_), top = desktop_.ground - int(kAbove * scale_);
    canvas_.keepColumns(desktop_.screen.left - left, desktop_.screen.right - left);
    canvas_.present(window_, left, top);
}

void Parcel::show(Sheet sheet, bool focus) {
    const auto up = [&](float y) { return desktop_.ground - int(y * scale_); };
    const bool tall = stage_ == Box::Open && manifest_;
    const int half = int(60 * scale_);
    bubble_.show(std::move(sheet), focus, {x_, up(tall ? 190.f : stage_ == Box::Open ? 64.f : 84.f), up(60), x_ - half, x_ + half}, {int(desktop_.screen.left), int(desktop_.screen.top), int(desktop_.screen.right), int(desktop_.ground)}, desktop_.dpi);
}

void Parcel::invite() {
    const std::wstring giver = text::widen(gift_.giver);
    Entry from = line(Entry::Kind::Title, giver.empty() ? say(L"Un cadeau pour toi !", L"A gift for you!") : (french_ ? L"Un cadeau de " + giver + L" !" : L"A gift from " + giver + L"!"));
    Entry open = button(say(L"Ouvrir", L"Open it"), Entry::Icon::Gift, [this] {
        bubble_.hide();
        become(Box::Opening);
    });
    open.fill = kYellow;
    show({{from, open}, 230}, false);
}

// La boîte est ouverte : il choisit ce qu'on en fait.
void Parcel::reveal() {
    if (count_ < 0 && !mine_ && shared::receiveGift(gift_.key(manifest_))) count_ = shared::gifts();
    Sheet sheet{{line(Entry::Kind::Title, manifest_ ? text::widen(manifest_->name) : say(L"Une tenue !", L"An outfit!")),
                 line(Entry::Kind::Text, french_ ? L"« " + text::widen(core::wordsOf(gift_.words, true)) + L" »" : L"“" + text::widen(core::wordsOf(gift_.words, false)) + L"”")},
                270};
    auto& items = sheet.items;
    if (manifest_) {
        Entry stay = button(say(L"Reste avec moi !", L"Stay with me!"), Entry::Icon::Heart, [this] { finish(Choice::Stay); });
        stay.fill = kYellow;
        items.push_back(stay);
        items.push_back(button(say(L"Juste une visite", L"Just a visit"), Entry::Icon::Wave, [this] { finish(Choice::Visit); }));
        gift_.wear = core::outfitOf(manifest_->look);
        if (!gift_.wear.empty()) items.push_back(button(say(L"Garder seulement sa tenue", L"Keep only the outfit"), Entry::Icon::Star, [this] { keepOutfit(false); }));
    } else {
        // On la montre sur celui qui pourrait la mettre.
        const auto bytes = wearer_.empty() ? std::vector<std::uint8_t>{} : shelf::read(wearer_);
        const auto mine = core::Manifest::of(core::Payload::parse(bytes));
        Entry worn;
        worn.kind = Entry::Kind::Picture;
        worn.art = [look = grib::Look::parse(core::wearing(mine && mine->look.find("photo") == std::string::npos ? mine->look : "skin=f3c9a5;eyes=big,5b3a29;hair=short,5b3a29", gift_.wear))](grib::Pen& pen) {
            pen.at(0, 11, 0, 0.145f, 0.145f, [&] { grib::drawFigure(pen, look, grib::standing(), 0); });
        };
        items.push_back(worn);
        if (!wearer_.empty()) {
            Entry wear = button(wearerName_ + say(L" la met", L" wears it"), Entry::Icon::Star, [this] { keepOutfit(true); });
            wear.fill = kYellow;
            items.push_back(wear);
        }
        items.push_back(button(say(L"La ranger dans l’armoire", L"Put it in the wardrobe"), Entry::Icon::Gift, [this] { keepOutfit(false); }));
    }
    if (mine_) items.push_back(line(Entry::Kind::Text, say(L"Ce cadeau vient de chez toi : il ne compte pas.", L"This gift comes from you, so it doesn’t count."), true));
    else if (count_ > 0) {
        std::wstring note = french_ ? (count_ == 1 ? L"Ton premier cadeau !" : L"Cadeaux reçus : " + std::to_wstring(count_)) : (count_ == 1 ? L"Your first gift!" : L"Gifts received: " + std::to_wstring(count_));
        for (int i = 0; i < grib::kThanks; ++i)
            if (grib::thanks(i).gifts == count_) note += (french_ ? L"\nSurprise débloquée : " : L"\nSurprise unlocked: ") + text::widen(french_ ? grib::thanks(i).fr : grib::thanks(i).en);
        items.push_back(line(Entry::Kind::Text, note, true));
    }
    show(std::move(sheet), true);
}

void Parcel::keepOutfit(bool wearIt) {
    if (!wearIt || !shelf::wear(wearer_, gift_.wear)) {
        auto outfits = shelf::outfits();
        core::keepOutfit(outfits, gift_.wear);
        shelf::setOutfits(outfits);
    } else Pet::greet(text::narrow(lastPet()));
    finish(Choice::Done);
}

void Parcel::finish(Choice choice) {
    choice_ = choice;
    bubble_.hide();
    PostQuitMessage(0);
}

LRESULT Parcel::handle(UINT message, WPARAM w, LPARAM l) {
    switch (message) {
        case WM_LBUTTONUP:
            if (stage_ == Box::Waiting) bubble_.hide(), become(Box::Opening);
            else if (stage_ == Box::Open) reveal();
            return 0;
        case WM_RBUTTONUP: {
            if (stage_ == Box::Falling || stage_ == Box::Opening) return 0;
            show({{button(say(L"Plus tard", L"Later"), Entry::Icon::Clock, [this] { finish(Choice::Later); })}, 200}, true);
            return 0;
        }
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_CLOSE: case WM_ENDSESSION:
            finish(Choice::Later);
            return 0;
        case WM_NCDESTROY:
            window_ = nullptr;
            return 0;
    }
    return DefWindowProcW(window_, message, w, l);
}

LRESULT CALLBACK Parcel::proc(HWND window, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_NCCREATE) {
        auto* self = static_cast<Parcel*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
        self->window_ = window;
        SetWindowLongPtrW(window, GWLP_USERDATA, LONG_PTR(self));
    }
    auto* self = reinterpret_cast<Parcel*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    return self && self->window_ ? self->handle(message, w, l) : DefWindowProcW(window, message, w, l);
}
