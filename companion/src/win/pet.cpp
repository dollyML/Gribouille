#include "pet.h"

#include <shellapi.h>
#include <windowsx.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <string>

#include "../core/placement.h"
#include "text.h"
#include "weather.h"

using grib::Ask;
using grib::Hold;
using Kind = Entry::Kind;
using Icon = Entry::Icon;

namespace {

constexpr UINT_PTR kTimer = 1;
constexpr int kLookEveryMs = 500;     // vérification de la barre des tâches et du plein écran
constexpr int kSaveEveryMs = 60000;
constexpr int kTalkMs = 2800;
constexpr int kQuestionMs = 45000;    // sans réponse, la question du démarrage vaut « non »
constexpr int kTipMs = 9000;
constexpr int kWelcomeMs = 120000;    // la mascotte laisse le temps de lire
constexpr int kMargin = 8;            // distance au bord droit, au-dessus de l'horloge
constexpr int kWeatherEvery = 60;     // en minutes
constexpr int kWeatherTooOld = 180;
constexpr int kRetryMs = 10 * 60000;
constexpr UINT kGreet = WM_APP, kCityFound = WM_APP + 1, kWeatherCame = WM_APP + 2;
constexpr wchar_t kGuest[] = L"GribouilleGuest";
constexpr wchar_t kSite[] = L"https://dollyml.github.io/Gribouille/";

// La fenêtre autour de lui, en unités de dessin : de quoi sauter, jongler et ouvrir un parapluie.
constexpr float kSide = 98, kAbove = 172, kBelow = 32;
constexpr float kBody = 46;  // la moitié de sa largeur, une fois assis
constexpr int kPageWidth = 290;
constexpr float kSizes[] = {0.5f, grib::kUnit, 0.84f};

constexpr grib::Color kRose = grib::rgb(0xffb3c0), kYellow = grib::rgb(0xffe27a);

std::int64_t now() { return std::int64_t(GetTickCount64()); }

std::wstring badgeOf(const std::string& id) { return L"Gribouille-" + text::widen(id); }

HWND nextPet(HWND after) { return FindWindowExW(nullptr, after, kPetClass, nullptr); }

int prop(HWND window, const wchar_t* name) { return int(HandleToLong(GetPropW(window, name))); }

grib::Sky skyOf(core::Sky sky) {
    switch (sky) {
        case core::Sky::Clear: return grib::Sky::Clear;
        case core::Sky::Cloudy: return grib::Sky::Cloudy;
        case core::Sky::Rain: return grib::Sky::Rain;
        case core::Sky::Snow: return grib::Sky::Snow;
        default: return grib::Sky::Unknown;
    }
}

Entry title(std::wstring text) {
    Entry item;
    item.kind = Kind::Title;
    item.text = std::move(text);
    return item;
}
Entry words(std::wstring text, bool soft = false) {
    Entry item;
    item.text = std::move(text);
    item.on = soft;
    return item;
}
Entry button(std::wstring text, Icon icon, std::function<void()> action, int share = 1) {
    Entry item;
    item.kind = Kind::Button;
    item.text = std::move(text);
    item.icon = icon;
    item.action = std::move(action);
    item.share = share;
    return item;
}
Entry thing(std::wstring text, Hold what, std::function<void()> action) {
    Entry item = button(std::move(text), Icon::Thing, std::move(action), 2);
    item.thing = what;
    return item;
}
Entry check(std::wstring text, bool on, std::function<void()> action) {
    Entry item;
    item.kind = Kind::Check;
    item.text = std::move(text);
    item.on = on;
    item.action = std::move(action);
    return item;
}
Entry hearts(const grib::Memory& memory) {
    Entry item;
    item.kind = Kind::Hearts;
    const int level = memory.level();
    const float from = grib::kLevelAt[level - 1];
    item.value = level == grib::kLevels ? 5.f : float(level) + (memory.friendship - from) / (grib::kLevelAt[level] - from);
    return item;
}

}  // namespace

Pet::Pet(HINSTANCE instance, const core::Manifest& manifest, const core::Payload& payload, const std::wstring& command, bool guest)
    : manifest_(manifest),
      settings_(manifest.id, command),
      letters_(instance),
      bubble_(instance, letters_),
      look_(grib::Look::parse(manifest.look)),
      nature_(grib::natureNamed(manifest.nature, core::crc32({reinterpret_cast<const std::uint8_t*>(manifest.id.data()), manifest.id.size()}))),
      brain_(nature_, GetTickCount() | 1, grib::Memory::read(settings_.memory())),
      badge_(badgeOf(manifest.id)),
      guest_(guest) {
    settings_.refreshAutostart();
    if (const auto png = payload.find("photo")) photo_ = Photo::decode(*png);
    look_.picture = photo_.picture();
    look_.photo = look_.photo && photo_;

    WNDCLASSW kind{};
    kind.lpfnWndProc = proc;
    kind.hInstance = instance;
    kind.lpszClassName = kPetClass;
    kind.hCursor = LoadCursorW(nullptr, IDC_HAND);
    kind.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    RegisterClassW(&kind);
    // Sans activation : cliquer sur le compagnon n'interrompt jamais ce qu'on est en train d'écrire.
    CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kind.lpszClassName,
                    text::widen(manifest.name).c_str(), WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, instance, this);

    lookAtDesktop();
    brain_.start(world());
    brain_.update(world());
    render();
    ShowWindow(window_, hidden_ ? SW_HIDE : SW_SHOWNOACTIVATE);
    tick();

    if (guest_) {
        open({{words(say(L"Bienvenue ! Choisis ton compagnon sur mon site, et il prendra ma place ici.",
                         L"Welcome! Choose your companion on my website, and they will take my place here.")),
               [&] {
                   Entry choose = button(say(L"Choisir mon compagnon", L"Choose my companion"), Icon::None, [this] { openSite(); });
                   choose.fill = kYellow;
                   return choose;
               }()},
              kPageWidth},
             kWelcomeMs);
    } else if (!settings_.askedAutostart()) {
        settings_.setAskedAutostart();
        askAutostart();
    }
}

Pet::~Pet() {
    remember(true);
    if (window_) DestroyWindow(window_);
}

void Pet::greet(const std::string& id) {
    for (HWND other = nullptr; (other = nextPet(other));)
        if (GetPropW(other, badgeOf(id).c_str())) PostMessageW(other, kGreet, 0, 0);
}

void Pet::sendGuestsAway() {
    // On attend qu'elle soit partie : le nouveau venu s'assoit exactement à sa place.
    for (int i = 0; i < 100; ++i, Sleep(50)) {
        bool gone = true;
        for (HWND other = nullptr; (other = nextPet(other));) {
            if (!GetPropW(other, kGuest)) continue;
            if (i == 0) PostMessageW(other, WM_CLOSE, 0, 0);
            gone = false;
        }
        if (gone) return;
    }
}

// ————— Le monde autour de lui —————

int Pet::sway() const { return int(kBody * scale_); }

void Pet::lookAtDesktop() {
    nextLook_ = now() + kLookEveryMs;
    desktop_ = Desktop::read();
    size_ = shared::size();
    seasonal_ = shared::seasonal();
    const float scale = kSizes[size_] * float(desktop_.dpi) / 96;
    if (canvas_.width() == 0 || scale != scale_) {
        brain_.zoomed(scale_ / scale);
        scale_ = scale;
        canvas_.resize(int(std::ceil(2 * kSide * scale)), int(std::ceil((kAbove + kBelow) * scale)));
        raster_.resize(canvas_.width(), canvas_.height());
        raster_.setHalo(1.3f * scale);
    }
    findSeat();
    followWeather();

    const bool hide = fullScreenAppRunning(desktop_.screen);
    if (hide != hidden_) {
        hidden_ = hide;
        if (hide) bubble_.hide();
        ShowWindow(window_, hide ? SW_HIDE : SW_SHOWNOACTIVATE);
    }
    // La barre des tâches se remet parfois devant : on reprend sa place, sans voler le clavier.
    if (!hidden_) SetWindowPos(window_, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

// Chacun écrit sur sa fenêtre où il habite : les voisins ne s'assoient pas au même endroit, même quand il se promène.
void Pet::findSeat() {
    std::vector<core::Span> taken;
    for (HWND other = nullptr; (other = nextPet(other));) {
        // Seul le plus ancien garde sa place, sinon deux voisins se fuiraient sans fin.
        const int left = prop(other, L"HomeLeft"), width = prop(other, L"HomeWidth");
        if (other != window_ && width > 0 && prop(other, L"Seat") < prop(window_, L"Seat")) taken.push_back({left - 1, left - 1 + width});
    }
    const int width = 2 * sway(), offset = MulDiv(settings_.offset(kMargin), desktop_.dpi, 96);
    const int left = core::placeX({int(desktop_.screen.left), int(desktop_.screen.right)}, width, offset, taken);
    home_ = left + width / 2;
    SetPropW(window_, L"HomeLeft", LongToHandle(left + 1));
    SetPropW(window_, L"HomeWidth", LongToHandle(width));
}

void Pet::followWeather() {
    report_ = shared::report();
    const core::City city = shared::city();
    if (city.name.empty() || guest_) {
        report_ = {};
        return;
    }
    const bool fresh = report_.ageMinutes >= 0 && report_.ageMinutes < kWeatherEvery;
    if (report_.ageMinutes > kWeatherTooOld) report_ = {};
    if (fresh || now() < nextAsk_) return;
    nextAsk_ = now() + kRetryMs;
    online::askWeather(window_, kWeatherCame, city.latitude, city.longitude);
}

grib::World Pet::world() const {
    grib::World w;
    w.now = double(now()) / 1000;
    w.left = 0;
    w.right = float(desktop_.screen.right - desktop_.screen.left) / scale_;
    w.home = float(home_ - desktop_.screen.left) / scale_;
    POINT cursor;
    w.cursor = GetCursorPos(&cursor) != 0;
    w.cursorX = float(cursor.x - desktop_.screen.left) / scale_;
    w.cursorY = float(cursor.y - desktop_.ground) / scale_;
    LASTINPUTINFO input{sizeof input, 0};
    if (GetLastInputInfo(&input)) w.idle = float(GetTickCount() - input.dwTime) / 1000;
    SYSTEMTIME time;
    GetLocalTime(&time);
    w.minute = time.wHour * 60 + time.wMinute, w.month = time.wMonth, w.day = time.wDay;
    SYSTEM_POWER_STATUS power;
    if (GetSystemPowerStatus(&power) && power.BatteryFlag != 255 && !(power.BatteryFlag & 128) && power.BatteryLifePercent <= 100) {
        w.battery = power.BatteryLifePercent;
        w.charging = power.ACLineStatus == 1;
    }
    w.sky = skyOf(report_.weather.sky);
    w.celsius = report_.weather.celsius;
    w.seasonal = seasonal_;
    return w;
}

grib::Pt Pet::toUnits(LPARAM position) const {
    return {float(x_ + GET_X_LPARAM(position) - desktop_.screen.left) / scale_, float(y_ + GET_Y_LPARAM(position) - desktop_.ground) / scale_};
}

// ————— Le temps qui passe —————

void Pet::tick() {
    const std::int64_t time = now();
    if (time >= nextLook_) lookAtDesktop();
    if (time >= nextSave_) remember();
    if (bubbleUntil_ && time >= bubbleUntil_) {
        bubbleUntil_ = 0;
        bubble_.hide();
    }
    UINT pace = 250;  // caché derrière un jeu ou un film : presque rien
    if (!hidden_ || brain_.act() == grib::Brain::Act::Bye) {
        brain_.update(world());
        if (brain_.gone()) {
            PostQuitMessage(0);
            return;
        }
        if (brain_.takeMoved()) {
            const int right = desktop_.screen.left + int(brain_.x() * scale_) + sway();
            settings_.setOffset(MulDiv(std::max<int>(0, desktop_.screen.right - right), 96, desktop_.dpi));
            findSeat();
        }
        if (const grib::Say said = brain_.takeWords(); said != grib::Say::None && (!bubble_.visible() || bubble_.speaking()))
            speak(text::widen(grib::words(said, manifest_.french, turn_++)), kTalkMs);
        if (!hidden_) render();
        if (bubble_.visible()) bubble_.follow(aboveHead(), desktop_.screen);
        // Assis tranquille, il n'a pas besoin de beaucoup d'images : ton ordinateur non plus.
        using Act = grib::Brain::Act;
        const Act act = brain_.act();
        const bool lively = held_ || act == Act::Run || act == Act::Air || act == Act::PopUp || act == Act::Flip || act == Act::Bye || act == Act::Held;
        const bool calm = act == Act::Sit || act == Act::Nap || act == Act::Bed || act == Act::Read || act == Act::Blanket || act == Act::Sulk;
        pace = lively ? 16 : calm ? 50 : 31;
    }
    if (pace != tickMs_) SetTimer(window_, kTimer, tickMs_ = pace, nullptr);
}

void Pet::render() {
    raster_.clear();
    grib::drawScene(raster_, look_, brain_, scale_, kSide * scale_, kAbove * scale_);
    canvas_.take(raster_);
    x_ = desktop_.screen.left + int(std::lround((brain_.x() - kSide) * scale_));
    y_ = desktop_.ground - int(std::lround((brain_.height() + kAbove) * scale_));
    canvas_.keepColumns(desktop_.screen.left - x_, desktop_.screen.right - x_);
    canvas_.present(window_, x_, y_);
}

void Pet::remember(bool force) {
    nextSave_ = now() + kSaveEveryMs;
    const std::string text = brain_.memory().write();
    if (guest_ || (text == saved_ && !force)) return;
    saved_ = text;
    settings_.setMemory(text);
}

// ————— Ce qu'il dit, et son menu —————

POINT Pet::aboveHead() const {
    const float top = brain_.height() + (brain_.asleep() ? 84.f : 134.f);
    return {desktop_.screen.left + int(brain_.x() * scale_), desktop_.ground - int(top * scale_)};
}

void Pet::speak(const std::wstring& said, int forMs) {
    if (hidden_ || said.empty()) return;
    settingsOpen_ = false;
    bubble_.show({{words(said)}, 0, true}, false, aboveHead(), desktop_.screen, desktop_.dpi);
    bubbleUntil_ = now() + forMs;
}

// Avec une durée, la page reste affichée sans prendre le clavier ; sans durée, elle se ferme quand on clique ailleurs.
void Pet::open(Sheet sheet, int forMs) {
    bubble_.show(std::move(sheet), forMs == 0, aboveHead(), desktop_.screen, desktop_.dpi);
    bubbleUntil_ = forMs ? now() + forMs : 0;
    settingsOpen_ = false;
}

void Pet::askAutostart() {
    const auto answered = [this](bool yes) {
        bubble_.hide();
        if (yes && !settings_.setAutostart(true)) return toggleAutostart();
        speak(say(L"Clique sur moi avec le bouton droit : on peut parler, manger et jouer !",
                  L"Right-click me: we can talk, eat and play!"),
              kTipMs);
    };
    Entry no = button(say(L"Non", L"No"), Icon::None, [=] { answered(false); }, 2);
    Entry yes = button(say(L"Oui", L"Yes"), Icon::None, [=] { answered(true); }, 2);
    no.fill = kYellow;  // « non » par défaut
    open({{title(text::widen(manifest_.name)),
           words(say(L"Je reviens quand tu allumes l’ordinateur ?", L"Should I come back when you turn on the computer?")), no, yes},
          250},
         kQuestionMs);
}

void Pet::openSite() {
    bubble_.hide();
    ShellExecuteW(nullptr, L"open", kSite, nullptr, nullptr, SW_SHOWNORMAL);
}

void Pet::openMenu() {
    const auto ask = [this](Ask what) {
        return [this, what] {
            bubble_.hide();
            brain_.ask(what);
        };
    };
    Entry bye = button(say(L"Au revoir", L"Goodbye"), Icon::Wave, [this] {
        bubble_.hide();
        brain_.leave();
    });
    bye.fill = kRose;
    const Entry another = button(guest_ ? say(L"Choisir mon compagnon", L"Choose my companion") : say(L"En faire un autre", L"Make another one"), Icon::Plus,
                                [this] { openSite(); });
    if (guest_) return open({{title(L"Gribouille"), another, bye}, kPageWidth});

    static constexpr const wchar_t* kMoods[][2] = {{L"tranquille", L"calm"}, {L"joyeuse", L"happy"}, {L"triste", L"sad"}, {L"fâchée", L"angry"}, {L"gênée", L"shy"}};
    static constexpr const wchar_t* kNatures[][2] = {{L"timide", L"shy"}, {L"énergique", L"lively"}, {L"paresseux", L"lazy"}, {L"dramatique", L"dramatic"}};
    const int english = manifest_.french ? 0 : 1;
    const std::wstring state = std::wstring(say(L"Humeur ", L"Mood: ")) + kMoods[int(brain_.mood())][english] +
                               say(L", caractère ", L", personality: ") + kNatures[int(nature_)][english];
    const bool asleep = brain_.asleep();

    Sheet sheet{{title(text::widen(manifest_.name)), hearts(brain_.memory()), words(state, true)}, kPageWidth};
    auto& items = sheet.items;
    if (brain_.pose().blanket > 0.4f) items.push_back(button(say(L"Retirer sa couverture", L"Pull off the blanket"), Icon::Blanket, ask(Ask::Blanket)));
    items.push_back(button(say(L"Câlin", L"Hug"), Icon::Heart, ask(Ask::Hug), 2));
    items.push_back(button(say(L"Bravo !", L"Well done!"), Icon::Star, ask(Ask::Compliment), 2));
    items.push_back(button(say(L"Consoler", L"Comfort"), Icon::Drop, ask(Ask::Console), 2));
    items.push_back(button(say(L"Gronder", L"Scold"), Icon::Bolt, ask(Ask::Scold), 2));
    items.push_back(thing(say(L"Manger", L"Snacks"), Hold::Cookie, [this] { openSnacks(); }));
    items.push_back(thing(say(L"Jouer", L"Play"), Hold::Ball, [this] { openGames(); }));
    items.push_back(asleep ? button(say(L"Réveiller", L"Wake up"), Icon::Sun, ask(Ask::Wake), 2) : button(say(L"Sieste", L"Nap"), Icon::Moon, ask(Ask::Nap), 2));
    items.push_back(button(say(L"Amitié", L"Friendship"), Icon::Gift, [this] { openFriendship(); }, 2));
    items.push_back(button(say(L"Réglages", L"Settings"), Icon::Gear, [this] { openSettings(); }));
    items.push_back(another);
    items.push_back(bye);
    open(std::move(sheet));
}

void Pet::openSnacks() {
    const auto feed = [this](grib::Snack snack) {
        return [this, snack] {
            bubble_.hide();
            brain_.feed(snack);
        };
    };
    open({{title(say(L"Miam ?", L"Hungry?")), words(say(L"Il a un goût préféré, et un qu’il n’aime pas. À toi de trouver !", L"They have a favourite, and one they dislike. Find out!"), true),
           thing(say(L"Cookie", L"Cookie"), Hold::Cookie, feed(grib::Snack::Cookie)), thing(say(L"Café", L"Coffee"), Hold::Mug, feed(grib::Snack::Coffee)),
           thing(say(L"Pomme", L"Apple"), Hold::Apple, feed(grib::Snack::Apple)), thing(say(L"Pastèque", L"Melon"), Hold::Melon, feed(grib::Snack::Melon)),
           thing(say(L"Glace", L"Ice cream"), Hold::IceCream, feed(grib::Snack::IceCream)), thing(say(L"Sucette", L"Lollipop"), Hold::Candy, feed(grib::Snack::Candy)),
           button(say(L"Retour", L"Back"), Icon::Back, [this] { openMenu(); })},
          kPageWidth});
}

void Pet::openGames() {
    const auto play = [this](Ask what) {
        return [this, what] {
            bubble_.hide();
            brain_.ask(what);
        };
    };
    const int level = brain_.memory().level();
    // Les gestes qui viennent avec l'amitié restent visibles, avec un cadenas.
    const auto earned = [&](const wchar_t* name, Icon icon, Ask what, int needed) {
        return level >= needed ? button(name, icon, play(what), 2) : button(name, Icon::Lock, nullptr, 2);
    };
    Sheet sheet{{title(say(L"On joue ?", L"Shall we play?")), thing(say(L"Ballon", L"Ball"), Hold::Ball, play(Ask::Ball)),
                 button(say(L"Danser", L"Dance"), Icon::Note, play(Ask::Dance), 2), button(say(L"Jongler", L"Juggle"), Icon::Loop, play(Ask::Juggle), 2),
                 thing(say(L"Lire", L"Read"), Hold::Book, play(Ask::Read)), thing(say(L"Dessiner", L"Draw"), Hold::Pad, play(Ask::Draw)),
                 button(say(L"Saluer", L"Wave"), Icon::Wave, play(Ask::Hello), 2),
                 earned(say(L"Tope là", L"High five"), Icon::Hand, Ask::HighFive, 2), earned(say(L"Salto", L"Backflip"), Icon::Star, Ask::Flip, 4)},
                kPageWidth};
    if (level < 4) sheet.items.push_back(words(say(L"Les cadenas s’ouvrent quand votre amitié grandit.", L"Locks open as your friendship grows."), true));
    sheet.items.push_back(button(say(L"Retour", L"Back"), Icon::Back, [this] { openMenu(); }));
    open(std::move(sheet));
}

void Pet::openFriendship() {
    const grib::Memory& memory = brain_.memory();
    const int level = memory.level();
    static constexpr const wchar_t* kGifts[][2] = {{L"Nœud papillon", L"Bow tie"}, {L"Lunettes étoiles", L"Star glasses"}, {L"Cape", L"Cape"}, {L"Couronne", L"Crown"}};
    Sheet sheet{{title(say(L"Notre amitié", L"Our friendship")), hearts(memory),
                 words(level == grib::kLevels ? say(L"Meilleurs amis pour la vie !", L"Best friends forever!")
                                              : say(L"Caresse-le, joue et partage des collations : chaque cœur plein apporte un cadeau.",
                                                    L"Pet them, play and share snacks: each full heart brings a gift."),
                       true)},
                kPageWidth};
    for (int i = 0; i < 4; ++i) {
        const int gift = i + 2;
        const bool on = memory.gift == gift;
        Entry item = check(say(kGifts[i][0], kGifts[i][1]), on, nullptr);
        if (level >= gift)
            item.action = [this, gift, on] {
                brain_.wearGift(on ? 0 : gift);
                remember();
                openFriendship();
            };
        else item.icon = Icon::Lock;
        sheet.items.push_back(item);
    }
    if (memory.treasures > 0)
        sheet.items.push_back(words(std::wstring(say(L"Trésors rapportés de ses promenades : ", L"Treasures found on walks: ")) + std::to_wstring(memory.treasures), true));
    sheet.items.push_back(button(say(L"Retour", L"Back"), Icon::Back, [this] { openMenu(); }));
    open(std::move(sheet));
}

// Faux : l'utilisateur a un jour désactivé Gribouille dans Windows, et lui seul peut revenir dessus.
void Pet::toggleAutostart() {
    if (settings_.setAutostart(!settings_.autostart())) return openSettings();
    bubble_.hide();
    ShellExecuteW(nullptr, L"open", L"ms-settings:startupapps", nullptr, nullptr, SW_SHOWNORMAL);
}

void Pet::openSettings() {
    const auto sized = [this](const wchar_t* name, int size) {
        Entry item = button(name, Icon::None, [this, size] {
            shared::setSize(size);
            lookAtDesktop();
            render();
            openSettings();
        }, 3);
        item.on = size == size_;
        return item;
    };
    const core::City city = shared::city();
    std::wstring weather = say(L"Suivre la météo de ma ville", L"Follow my city’s weather");
    if (!city.name.empty()) {
        weather = text::widen(city.name);
        if (report_.ageMinutes >= 0) weather += L" : " + std::to_wstring(int(std::lround(report_.weather.celsius))) + L" °C";
    }
    open({{title(say(L"Réglages", L"Settings")),
           check(say(L"Revenir avec Windows", L"Come back with Windows"), settings_.autostart(), [this] { toggleAutostart(); }),
           check(say(L"S’habiller selon le jour", L"Dress for the day"), seasonal_, [this] {
               shared::setSeasonal(!seasonal_);
               seasonal_ = !seasonal_;
               openSettings();
           }),
           words(say(L"Sa taille", L"Size")), sized(say(L"Petit", L"Small"), 0), sized(say(L"Moyen", L"Medium"), 1), sized(say(L"Grand", L"Large"), 2),
           check(weather, !city.name.empty(), [this, on = !city.name.empty()] {
               if (!on) return openCity({});
               shared::forgetCity();
               report_ = {};
               openSettings();
           }),
           words(city.name.empty() ? say(L"Sans ville, il n’utilise jamais Internet.", L"Without a city, they never use the internet.")
                                   : say(L"Météo d’Open-Meteo.com. Décoche pour oublier ta ville.", L"Weather by Open-Meteo.com. Untick to forget your city."),
                 true),
           button(say(L"Retour", L"Back"), Icon::Back, [this] { openMenu(); })},
          kPageWidth});
    settingsOpen_ = true;
}

void Pet::openCity(const std::wstring& note) {
    Entry field;
    field.kind = Kind::Field;
    field.text = say(L"Écris le nom de ta ville", L"Type your city’s name");
    const auto search = [this] {
        if (bubble_.typed().find_first_not_of(L' ') == std::wstring::npos || searching_) return;
        searching_ = true;
        online::findCity(window_, kCityFound, text::narrow(bubble_.typed()), manifest_.french);
        openCity(say(L"Je cherche…", L"Searching…"));
    };
    Entry ok = button(say(L"D’accord", L"OK"), Icon::None, search, 2);
    ok.fill = kYellow;
    open({{title(say(L"Ta ville", L"Your city")), field,
           words(!note.empty() ? note
                               : say(L"Son nom, puis sa position, iront à Open-Meteo, un service météo gratuit, une fois par heure environ. Rien d’autre ne part.",
                                     L"Its name, then its position, go to Open-Meteo, a free weather service, about once an hour. Nothing else is sent."),
                 true),
           ok, button(say(L"Annuler", L"Cancel"), Icon::None, [this] { openSettings(); }, 2)},
          kPageWidth});
}

void Pet::cityFound(LPARAM answer) {
    searching_ = false;
    const auto city = online::take<core::City>(answer);
    // La page a été fermée entre-temps : l'utilisateur a changé d'avis, on n'enregistre rien.
    if (!bubble_.visible() || bubble_.speaking()) return;
    if (!city)
        return openCity(say(L"Je ne trouve pas cette ville. Vérifie son nom et ta connexion Internet.", L"I can’t find that city. Check its name and your internet connection."));
    const std::wstring found = text::widen(city->name + (city->country.empty() ? "" : ", " + city->country));
    Entry yes = button(say(L"Oui, c’est là", L"Yes, that’s it"), Icon::None, [this, city = *city] {
        shared::setCity(city);
        nextAsk_ = 0;
        followWeather();
        openSettings();
    }, 2);
    yes.fill = kYellow;
    open({{title(say(L"C’est bien ici ?", L"Is this the place?")), words(found), yes,
           button(say(L"Non", L"No"), Icon::None, [this] { openCity(say(L"Essaie avec le nom complet de la ville.", L"Try the city’s full name.")); }, 2)},
          kPageWidth});
}

// ————— Windows lui parle —————

LRESULT Pet::handle(UINT message, WPARAM w, LPARAM l) {
    switch (message) {
        case WM_TIMER:
            tick();
            return 0;
        case WM_LBUTTONDOWN: {
            const grib::Pt at = toUnits(l);
            held_ = true;
            SetCapture(window_);
            brain_.press(at.x, at.y);
            return 0;
        }
        case WM_MOUSEMOVE: {
            const grib::Pt at = toUnits(l);
            brain_.move(at.x, at.y);
            return 0;
        }
        case WM_LBUTTONUP:
        case WM_CAPTURECHANGED:  // Windows nous reprend la souris : on lâche aussi
            if (held_) {
                held_ = false;
                brain_.release();
                ReleaseCapture();
            }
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
            if (!hidden_) brain_.ask(Ask::Hello);
            return 0;
        case kCityFound:
            cityFound(l);
            return 0;
        case kWeatherCame:
            if (const auto weather = online::take<core::Weather>(l); weather && !shared::city().name.empty()) {
                shared::setReport(*weather);
                report_ = shared::report();
                if (settingsOpen_ && bubble_.visible()) openSettings();  // la température apparaît à côté de la ville
            }
            return 0;
        case WM_ENDSESSION:
            remember(true);
            return 0;
        case WM_CLOSE:
            brain_.leave();
            return 0;
        case WM_NCDESTROY:
            for (const wchar_t* name : {L"Seat", L"HomeLeft", L"HomeWidth", kGuest, badge_.c_str()}) RemovePropW(window_, name);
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
