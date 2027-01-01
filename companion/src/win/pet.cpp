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
constexpr float kSide = 110, kAbove = 172, kBelow = 32;
constexpr float kBody = 46;  // la moitié de sa largeur, une fois assis
constexpr float kPetRoom = 44;  // la place de son animal, à sa gauche
constexpr int kPageWidth = 290;
constexpr float kSizes[] = {0.5f, grib::kUnit, 0.84f};

constexpr grib::Color kRose = grib::rgb(0xffb3c0), kYellow = grib::rgb(0xffe27a);

std::int64_t now() { return std::int64_t(GetTickCount64()); }

// L'horloge précise : GetTickCount64 n'avance que par pas de 16 ms, et ses gestes trembleraient.
double seconds() {
    LARGE_INTEGER count, each;
    QueryPerformanceCounter(&count);
    QueryPerformanceFrequency(&each);
    return double(count.QuadPart) / double(each.QuadPart);
}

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
Entry tile(std::wstring text, Icon icon, std::function<void()> action, int share = 3) {
    Entry item = button(std::move(text), icon, std::move(action), share);
    item.kind = Kind::Tile;
    return item;
}
Entry tile(std::wstring text, Hold what, std::function<void()> action, int share = 3) {
    Entry item = tile(std::move(text), Icon::Thing, std::move(action), share);
    item.thing = what;
    return item;
}
Entry drawn(std::wstring text, std::function<void(grib::Pen&)> art, std::function<void()> action, int share = 3) {
    Entry item = tile(std::move(text), Icon::None, std::move(action), share);
    item.art = std::move(art);
    return item;
}
std::function<void(grib::Pen&)> portrait(grib::Species species, int coat, int stage) {
    const float size = species == grib::Species::Hamster ? 0.62f : 0.5f;
    return [=](grib::Pen& pen) { pen.at(0, 11.5f, 0, size, size, [&] { grib::drawCritter(pen, species, coat, std::max(stage, 1)); }); };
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
    seasonal_ = shared::seasonal(), concerts_ = shared::concerts(), sound_ = shared::sound();
    climbs_ = shared::climbs(), likeYou_ = shared::likeYou(), calls_ = shared::calls(), dance_ = shared::dance();
    busy_ = load_.heavy();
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
        if (hide) bubble_.hide(), speaker_.stop(), heard_ = {};
        ShowWindow(window_, hide ? SW_HIDE : SW_SHOWNOACTIVATE);
    }
    // Derrière un film ou un jeu en plein écran, il n'écoute plus rien.
    const bool curious = dance_ == shared::Dance::Unasked && !askedDance_ && !guest_;
    ears_.allow(!hidden_ && curious, !hidden_ && dance_ == shared::Dance::Yes, !hidden_ && calls_);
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
    const int pet = brain_.critter() ? int(kPetRoom * scale_) : 0;
    const int width = 2 * sway() + pet, offset = MulDiv(settings_.offset(kMargin), desktop_.dpi, 96);
    const int left = core::placeX({int(desktop_.screen.left), int(desktop_.screen.right)}, width, offset, taken);
    home_ = left + pet + sway();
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

// Les fenêtres et l'application de devant : où elles sont, et quel programme c'est. Rien d'autre.
void Pet::lookAround() {
    using Act = grib::Brain::Act;
    const std::int64_t time = now(), perch = brain_.perch();
    const Act act = brain_.act();
    core::Box box;
    bool moved = false;
    if (perch) {
        const bool there = senses::boxOf(reinterpret_cast<HWND>(std::intptr_t(perch)), box);
        moved = !there || box.left != seat_.left || box.top != seat_.top || box.right != seat_.right;
        if (moved) ridingUntil_ = time + 400, seat_ = box;
    }
    if (!climbs_) edges_.clear();
    else if (moved || time >= nextScan_) {
        edges_ = core::edgesOf(senses::openWindows(), {int(desktop_.screen.left), int(desktop_.screen.top), int(desktop_.screen.right), int(desktop_.screen.bottom)}, desktop_.ground, float(desktop_.dpi) / 96);
        nextScan_ = time + (perch || act == Act::Held || act == Act::Air ? 150 : 1000);
    }

    if (time < nextApp_) return;
    nextApp_ = time + 1000;
    const DWORD front = likeYou_ ? senses::frontProcess() : 0;
    if (front == GetCurrentProcessId()) return;  // son propre menu
    switch (core::programOf(senses::pathOf(front))) {
        case core::Program::Code: app_ = grib::App::Code; break;
        case core::Program::Film: app_ = grib::App::Film; break;
        case core::Program::Game: app_ = grib::App::Game; break;
        case core::Program::Draw: app_ = grib::App::Draw; break;
        case core::Program::Write: app_ = grib::App::Write; break;
        default: app_ = grib::App::None; break;
    }
}

// Il compte les temps sans à-coups, et se recale doucement sur la musique.
void Pet::listen() {
    ears_.ignore(speaker_.playing());
    const double time = seconds(), step = std::min(time - beatAt_, 0.5), heard = ears_.beat(time);
    beatAt_ = time;
    beat_ += step / double(ears_.tempo());
    beat_ = ears_.music() ? beat_ + std::remainder(heard - beat_, 1.0) * (1 - std::exp(-step * 3)) : heard;
    if (dance_ == shared::Dance::Unasked && !askedDance_ && !guest_ && ears_.sound() && !hidden_ && !bubble_.visible() && !brain_.asleep()) askDance();
}

grib::World Pet::world() const {
    grib::World w;
    w.now = seconds();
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
    w.seasonal = seasonal_, w.concerts = concerts_;
    w.climbs = climbs_, w.listens = dance_ == shared::Dance::Yes;
    for (const core::Edge& edge : edges_) {
        const auto across = [&](int x) { return float(x - desktop_.screen.left) / scale_; };
        w.ledges.push_back({edge.id, across(edge.left), across(edge.right), float(desktop_.ground - edge.top) / scale_, across(edge.from), across(edge.to), edge.climbable});
    }
    w.music = ears_.music(), w.tempo = ears_.tempo(), w.beat = beat_;
    w.app = ears_.talking() ? grib::App::Call : app_;
    w.ringing = ears_.ringing();
    w.studying = studyEnd_ != 0, w.busy = busy_;
    return w;
}

grib::Pt Pet::toUnits(LPARAM position) const {
    return {float(x_ + GET_X_LPARAM(position) - desktop_.screen.left) / scale_, float(y_ + GET_Y_LPARAM(position) - desktop_.ground) / scale_};
}

// ————— Le temps qui passe —————

int Pet::tick() {
    const std::int64_t time = now();
    if (time >= nextLook_) lookAtDesktop();
    if (time >= nextSave_) remember();
    if (bubbleUntil_ && time >= bubbleUntil_) {
        bubbleUntil_ = 0;
        bubble_.hide();
    }
    int pace = 250;  // caché derrière un jeu ou un film : presque rien
    if (!hidden_ || brain_.act() == grib::Brain::Act::Bye) {
        lookAround();
        listen();
        if (studyEnd_ && time >= studyEnd_) studyEnd_ = 0, brain_.ask(Ask::Praise);
        brain_.update(world());
        if (brain_.gone()) {
            PostQuitMessage(0);
            return pace;
        }
        if (brain_.takeMoved()) {
            const int right = desktop_.screen.left + int(brain_.x() * scale_) + sway();
            settings_.setOffset(MulDiv(std::max<int>(0, desktop_.screen.right - right), 96, desktop_.dpi));
            findSeat();
        }
        const int news = brain_.takeNews();
        if (news >= 0) news_ = news;
        if (const grib::Say said = brain_.takeWords(); said != grib::Say::None && (!bubble_.visible() || bubble_.speaking())) {
            if (said == grib::Say::Unlocked && news_ >= 0) {
                const grib::Reward& won = grib::reward(news_);
                speak(std::wstring(say(L"Surprise débloquée : ", L"Surprise unlocked: ")) + text::widen(manifest_.french ? won.fr : won.en) + L" !", 2 * kTalkMs);
            } else speak(text::widen(grib::words(said, manifest_.french, turn_++)), kTalkMs);
        }
        if (brain_.memory().stars != stars_) stars_ = brain_.memory().stars, remember();
        if (!hidden_) render();
        playSong();
        if (bubble_.visible()) bubble_.follow(aboveHead(), desktop_.screen);
        // 60 images par seconde dès qu'il bouge. Assis tranquille, 30 suffisent, et ton ordinateur se repose.
        using Act = grib::Brain::Act;
        const Act act = brain_.act();
        const bool calm = act == Act::Sit || act == Act::Nap || act == Act::Bed || act == Act::Read || act == Act::Sulk;
        pace = calm && !held_ && !bubble_.moving() && time > ridingUntil_ ? 31 : 14;
    }
    if (bubble_.moving()) bubble_.animate(), pace = std::min(pace, 14);
    return pace;
}

// Le son suit ses gestes : il commence avec la première note, et s'arrête dès qu'il fait autre chose.
void Pet::playSong() {
    const grib::Brain::Song song = brain_.song();
    if (!sound_ || hidden_ || song.tune < 0 || (ears_.music() && !speaker_.playing())) {
        if (speaker_.playing()) speaker_.stop(), RemovePropW(window_, L"Playing");
        heard_ = {};
        return;
    }
    const bool started = song == heard_ && song.since >= heard_.since;
    if (!started && speaker_.playing()) speaker_.stop();
    if (song.since < 0) return;
    if (!started) {
        // Un seul musicien à la fois : les voisins jouent en silence.
        bool quiet = true;
        for (HWND other = nullptr; (other = nextPet(other));) quiet = quiet && (other == window_ || !prop(other, L"Playing"));
        if (quiet) {
            std::vector<std::int16_t> samples = grib::recorded(song.instrument, song.tune);
            samples.erase(samples.begin(), samples.begin() + std::ptrdiff_t(std::min(samples.size(), std::size_t(song.since * grib::kSampleRate))));
            speaker_.play(samples, grib::kSampleRate);
            SetPropW(window_, L"Playing", LongToHandle(1));
        }
    }
    heard_ = song;
}

void Pet::render() {
    // La fenêtre se pose sur un pixel entier ; le reste se rattrape dans le dessin, sinon une marche lente avancerait par à-coups.
    const float left = (brain_.x() - kSide) * scale_, top = (brain_.height() + kAbove) * scale_;
    const float wholeLeft = std::floor(left), wholeTop = std::ceil(top);
    x_ = desktop_.screen.left + int(wholeLeft), y_ = desktop_.ground - int(wholeTop);
    raster_.clear();
    grib::drawScene(raster_, look_, brain_, scale_, kSide * scale_ + left - wholeLeft, kAbove * scale_ + wholeTop - top);
    canvas_.take(raster_);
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
        speak(say(L"Clique sur moi avec le bouton droit !", L"Right-click me!"),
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

std::function<void()> Pet::asking(Ask what) {
    return [this, what] {
        bubble_.hide();
        brain_.ask(what);
    };
}

// Il entend du son pour la première fois : il demande avant de chercher le rythme.
void Pet::askDance() {
    askedDance_ = true;
    const auto answered = [this](bool yes) {
        shared::setDance(dance_ = yes ? shared::Dance::Yes : shared::Dance::No);
        bubble_.hide();
        if (yes) brain_.ask(Ask::Dance);
    };
    open({{title(say(L"Il y a du son !", L"I hear something!")),
           words(say(L"Je peux danser en rythme quand tu mets de la musique ? Je suis le rythme, je n’enregistre rien.",
                     L"Can I dance along when you play music? I follow the beat, I never record anything.")),
           button(say(L"Non", L"No"), Icon::None, [=] { answered(false); }, 2), button(say(L"Oui", L"Yes"), Icon::None, [=] { answered(true); }, 2)},
          250},
         kQuestionMs);
}

Entry Pet::backTo(void (Pet::*page)()) {
    return button(say(L"Retour", L"Back"), Icon::Back, [this, page] { (this->*page)(); });
}

// Quatre gros dessins : tout ce qu'on fait tous les jours. Le reste est derrière « Plus ».
void Pet::openMenu() {
    Entry bye = button(say(L"Au revoir", L"Goodbye"), Icon::Wave, [this] {
        bubble_.hide();
        brain_.leave();
    }, 2);
    bye.fill = kRose;
    if (guest_) {
        bye.share = 1;
        return open({{title(L"Gribouille"), button(say(L"Choisir mon compagnon", L"Choose my companion"), Icon::Plus, [this] { openSite(); }), bye}, kPageWidth});
    }
    const grib::Mood mood = brain_.mood();
    Sheet sheet{{title(text::widen(manifest_.name)), hearts(brain_.memory())}, kPageWidth};
    auto& items = sheet.items;
    if (mood == grib::Mood::Angry) items.push_back(words(say(L"Fâché… Un câlin ?", L"Upset… How about a hug?"), true));
    if (mood == grib::Mood::Sad) items.push_back(words(say(L"Un peu triste… Un câlin ?", L"A bit sad… How about a hug?"), true));
    Entry missions = button(std::wstring(say(L"Missions du jour : ", L"Today’s missions: ")) + std::to_wstring(brain_.memory().doneToday()) + L"/" + std::to_wstring(grib::kMissions), Icon::Star, [this] { openMissions(); });
    missions.on = brain_.memory().doneToday() == grib::kMissions;
    items.push_back(missions);
    items.push_back(tile(say(L"Câlin", L"Hug"), Icon::Heart, asking(Ask::Hug), 2));
    items.push_back(tile(say(L"Manger", L"Eat"), Hold::Cookie, [this] { openSnacks(); }, 2));
    items.push_back(tile(say(L"Jouer", L"Play"), Hold::Ball, [this] { openGames(); }, 2));
    items.push_back(brain_.asleep() ? tile(say(L"Réveiller", L"Wake up"), Icon::Sun, asking(Ask::Wake), 2) : tile(say(L"Dodo", L"Nap"), Icon::Moon, asking(Ask::Nap), 2));
    items.push_back(button(say(L"Plus", L"More"), Icon::Dots, [this] { openMore(); }, 2));
    items.push_back(bye);
    open(std::move(sheet));
}

void Pet::openMore() {
    static constexpr const wchar_t* kNatures[][2] = {{L"Timide", L"Shy"}, {L"Énergique", L"Lively"}, {L"Paresseux", L"Lazy"}, {L"Dramatique", L"Dramatic"}};
    Sheet sheet{{title(text::widen(manifest_.name)), words(kNatures[int(nature_)][manifest_.french ? 0 : 1], true),
                 [this] {
                     const grib::Critter& pet = brain_.critter();
                     return drawn(say(L"Son animal", L"Their pet"), pet ? portrait(pet.species(), brain_.memory().coat[int(pet.species()) - 1], pet.stage()) : portrait(grib::Species::Cat, 0, 2), [this] { openPet(); }, 2);
                 }(),
                 tile(say(L"Étudier", L"Study"), Icon::Clock, [this] { openStudy(); }, 2),
                 tile(say(L"Bravo !", L"Well done!"), Icon::Star, asking(Ask::Compliment)), tile(say(L"Consoler", L"Comfort"), Icon::Drop, asking(Ask::Console)),
                 tile(say(L"Gronder", L"Scold"), Icon::Bolt, asking(Ask::Scold)), tile(say(L"Amitié", L"Friends"), Icon::Gift, [this] { openFriendship(); }),
                 tile(say(L"Réglages", L"Settings"), Icon::Gear, [this] { openSettings(); }), tile(say(L"Un autre", L"Another"), Icon::Plus, [this] { openSite(); })},
                kPageWidth};
    if (brain_.pose().blanket > 0.4f)
        sheet.items.push_back(button(say(L"Retirer sa couverture", L"Pull off the blanket"), Icon::Blanket, asking(Ask::Blanket)));
    sheet.items.push_back(backTo(&Pet::openMenu));
    open(std::move(sheet));
}

void Pet::openSnacks() {
    const auto feed = [this](grib::Snack snack) {
        return [this, snack] {
            bubble_.hide();
            brain_.feed(snack);
        };
    };
    open({{title(say(L"Miam ?", L"Hungry?")), words(say(L"Trouve son préféré !", L"Find their favourite!"), true),
           tile(say(L"Cookie", L"Cookie"), Hold::Cookie, feed(grib::Snack::Cookie)), tile(say(L"Café", L"Coffee"), Hold::Mug, feed(grib::Snack::Coffee)),
           tile(say(L"Pomme", L"Apple"), Hold::Apple, feed(grib::Snack::Apple)), tile(say(L"Pastèque", L"Melon"), Hold::Melon, feed(grib::Snack::Melon)),
           tile(say(L"Glace", L"Ice cream"), Hold::IceCream, feed(grib::Snack::IceCream)), tile(say(L"Sucette", L"Lollipop"), Hold::Candy, feed(grib::Snack::Candy)),
           backTo(&Pet::openMenu)},
          kPageWidth});
}

void Pet::openGames() {
    const int level = brain_.memory().level();
    // Les gestes qui viennent avec l'amitié restent visibles, avec un cadenas.
    const auto earned = [&](const wchar_t* name, Icon icon, Ask what, int needed) { return level >= needed ? tile(name, icon, asking(what)) : tile(name, Icon::Lock, nullptr); };
    static constexpr Ask kSurprises[] = {Ask::Ball, Ask::Dance, Ask::Juggle, Ask::Draw, Ask::Music, Ask::HighFive, Ask::Flip};
    const Ask surprise = kSurprises[GetTickCount() / 16 % (level >= 4 ? 7 : level >= 2 ? 6 : 5)];
    Sheet sheet{{title(say(L"On joue ?", L"Shall we play?")), button(say(L"Grimper", L"Climb"), Icon::Window, climbs_ ? asking(Ask::Climb) : [this] { openSenses(); }, 2),
                 button(L"Album", Icon::Gift, [this] { openAlbum(0); }, 2), tile(say(L"Ballon", L"Ball"), Hold::Ball, asking(Ask::Ball)),
                 tile(say(L"Danser", L"Dance"), Icon::Note, asking(Ask::Dance)), tile(say(L"Jongler", L"Juggle"), Icon::Loop, asking(Ask::Juggle)),
                 tile(say(L"Lire", L"Read"), Hold::Book, asking(Ask::Read)), tile(say(L"Dessiner", L"Draw"), Hold::Pad, asking(Ask::Draw)),
                 tile(say(L"Surprise", L"Surprise"), Icon::Gift, asking(surprise)), tile(say(L"Saluer", L"Wave"), Icon::Wave, asking(Ask::Hello)),
                 earned(say(L"Tope là", L"High five"), Icon::Hand, Ask::HighFive, 2), earned(say(L"Salto", L"Backflip"), Icon::Star, Ask::Flip, 4)},
                kPageWidth};
    if (level < 4) sheet.items.push_back(words(say(L"L’amitié ouvre les cadenas.", L"Friendship opens the locks."), true));
    Entry music = button(say(L"Musique", L"Music"), Icon::Thing, [this] { openMusic(); });
    music.thing = Hold::Guitar;
    sheet.items.push_back(music);
    sheet.items.push_back(backTo(&Pet::openMenu));
    open(std::move(sheet));
}

void Pet::openMusic() {
    static constexpr const wchar_t* kNames[][2] = {{L"Guitare", L"Guitar"}, {L"Piano", L"Piano"}, {L"Tambours", L"Drums"}, {L"Flûte", L"Flute"}, {L"Violon", L"Violin"}, {L"Trompette", L"Trumpet"}};
    Sheet sheet{{title(say(L"Son instrument", L"Their instrument"))}, kPageWidth};
    for (int i = 0; i < grib::kInstruments; ++i) {
        Entry item = tile(say(kNames[i][0], kNames[i][1]), Hold(int(Hold::Guitar) + i), [this, i] {
            bubble_.hide();
            brain_.perform(grib::Instrument(i));
            remember();
        });
        item.on = brain_.memory().instrument == i;
        sheet.items.push_back(item);
    }
    sheet.items.push_back(check(say(L"En jouer de temps en temps", L"Play now and then"), concerts_, [this] {
        shared::setConcerts(concerts_ = !concerts_);
        openMusic();
    }));
    sheet.items.push_back(check(say(L"Avec le son, tout doux", L"With sound, softly"), sound_, [this] {
        shared::setSound(sound_ = !sound_);
        if (sound_) brain_.ask(Ask::Music);  // on l'entend tout de suite
        openMusic();
    }));
    sheet.items.push_back(backTo(&Pet::openGames));
    open(std::move(sheet));
}

void Pet::openFriendship() {
    const grib::Memory& memory = brain_.memory();
    const int level = memory.level();
    static constexpr const wchar_t* kGifts[][2] = {{L"Nœud papillon", L"Bow tie"}, {L"Lunettes étoiles", L"Star glasses"}, {L"Cape", L"Cape"}, {L"Couronne", L"Crown"}};
    Sheet sheet{{title(say(L"Notre amitié", L"Our friendship")), hearts(memory),
                 words(level == grib::kLevels ? say(L"Meilleurs amis pour la vie !", L"Best friends forever!")
                                              : say(L"Un cœur de plus, un cadeau de plus.", L"One more heart, one more gift."),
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
        sheet.items.push_back(words(std::wstring(say(L"Trésors trouvés : ", L"Treasures found: ")) + std::to_wstring(memory.treasures), true));
    sheet.items.push_back(backTo(&Pet::openMore));
    open(std::move(sheet));
}

// ————— Missions et album —————

void Pet::openMissions() {
    const grib::Memory& memory = brain_.memory();
    Sheet sheet{{title(say(L"Missions du jour", L"Today’s missions"))}, kPageWidth};
    for (int i = 0; i < grib::kMissions; ++i) {
        const grib::Goal goal = memory.mission[i];
        const int steps = grib::stepsOf(goal);
        std::wstring name = text::widen(grib::missionText(goal, memory.missionDay, manifest_.french));
        if (steps > 1 && !memory.done(i)) name += L" (" + std::to_wstring(memory.progress[i]) + L"/" + std::to_wstring(steps) + L")";
        sheet.items.push_back(check(name, memory.done(i), [this, goal] { doMission(goal); }));
    }
    int next = 0;
    while (next < grib::kRewards && grib::reward(next).stars <= memory.stars) ++next;
    std::wstring line = (memory.stars == 1 ? std::wstring(say(L"1 étoile. ", L"1 star. ")) : std::to_wstring(memory.stars) + say(L" étoiles. ", L" stars. "));
    if (next < grib::kRewards) line += say(L"Prochaine surprise dans ", L"Next surprise in ") + std::to_wstring(grib::reward(next).stars - memory.stars) + L".";
    else line += say(L"L’album est complet !", L"The album is complete!");
    sheet.items.push_back(words(line, true));
    sheet.items.push_back(backTo(&Pet::openMenu));
    sheet.items.back().share = 2;
    Entry album = button(L"Album", Icon::Gift, [this] { openAlbum(0); }, 2);
    album.fill = kYellow;
    sheet.items.push_back(album);
    open(std::move(sheet));
}

// Cliquer une mission la commence, ou explique comment faire.
void Pet::doMission(grib::Goal goal) {
    using grib::Goal;
    const auto tip = [this](const wchar_t* french, const wchar_t* english) { speak(say(french, english), 2 * kTalkMs); };
    switch (goal) {
        case Goal::Hug: return asking(Ask::Hug)();
        case Goal::Snack: case Goal::Favourite: return openSnacks();
        case Goal::Dance: return asking(Ask::Dance)();
        case Goal::Compliment: return asking(Ask::Compliment)();
        case Goal::Draw: return asking(Ask::Draw)();
        case Goal::Nap: return asking(Ask::Nap)();
        case Goal::Ball: return asking(Ask::Ball)();
        case Goal::Juggle: return asking(Ask::Juggle)();
        case Goal::Read: return asking(Ask::Read)();
        case Goal::Climb: return asking(Ask::Climb)();
        case Goal::Concert: return openMusic();
        case Goal::HighFive: return asking(Ask::HighFive)();
        case Goal::Flip: return asking(Ask::Flip)();
        case Goal::Care: case Goal::PetPlay: return openPet();
        case Goal::Wear: case Goal::Rare: return openAlbum(0);
        case Goal::Study: return openStudy();
        case Goal::Stroke: return tip(L"Passe la souris sur moi, à gauche, à droite !", L"Move the mouse over me, left and right!");
        case Goal::Throw: return tip(L"Attrape-moi avec la souris, et lance-moi !", L"Grab me with the mouse and throw me!");
        case Goal::Ride: return tip(L"Attrape-moi, et pose-moi en haut d’une fenêtre !", L"Grab me and set me down on top of a window!");
        case Goal::MakeUp: return tip(L"Clique trois fois sur moi… puis fais-moi un câlin.", L"Click me three times… then give me a hug.");
        case Goal::Listen: return tip(L"Mets de la musique, je danse avec toi !", L"Play some music, I’ll dance with you!");
        default: return tip(L"Laisse-moi seul quelques minutes, je vais chercher !", L"Leave me alone for a few minutes, I’ll go and look!");
    }
}

// Ce que les étoiles ont ouvert, et ce qui vient ensuite.
void Pet::openAlbum(int page) {
    constexpr int kPerPage = 9;
    const grib::Memory& memory = brain_.memory();
    Sheet sheet{{title(std::wstring(L"Album : ") + std::to_wstring(memory.stars) + (memory.stars == 1 ? say(L" étoile", L" star") : say(L" étoiles", L" stars")))}, kPageWidth};
    for (int i = page * kPerPage; i < std::min(grib::kRewards, (page + 1) * kPerPage); ++i) {
        const grib::Reward& one = grib::reward(i);
        if (memory.stars < one.stars) {
            sheet.items.push_back(tile(std::to_wstring(one.stars) + say(L" étoiles", L" stars"), Icon::Lock, nullptr));
            continue;
        }
        const std::wstring name = text::widen(manifest_.french ? one.fr : one.en);
        switch (one.prize) {
            case grib::Prize::Pet: {
                const int which = grib::petsAllowed(one.stars);
                sheet.items.push_back(drawn(name, portrait(grib::Species(which), 0, 2), [this] { openPet(); }));
                break;
            }
            case grib::Prize::Outfit: {
                const bool on = memory.outfit == one.what;
                Entry item = drawn(name, [this, number = one.what](grib::Pen& pen) {
                    const grib::Look worn = grib::dressed(look_, grib::outfit(number));
                    pen.at(0, number == 3 || number == 8 ? 6.f : 3.f, 0, 0.32f, 0.32f, [&] { grib::drawHeadOnly(pen, worn, grib::sitting()); });
                }, [this, number = one.what, on, page] {
                    brain_.wearOutfit(on ? 0 : number);
                    remember();
                    openAlbum(page);
                });
                item.on = on;
                sheet.items.push_back(item);
                break;
            }
            case grib::Prize::Trick: {
                const Ask what = Ask(one.what);
                sheet.items.push_back(what == Ask::Magic ? tile(name, Hold::Wand, asking(what))
                                                         : tile(name, what == Ask::Bubbles ? Icon::Bubbles : what == Ask::Moonwalk ? Icon::Note : what == Ask::Spin ? Icon::Loop : Icon::Star, asking(what)));
                break;
            }
        }
    }
    sheet.items.push_back(words(say(L"Trois missions par jour, une étoile chacune.", L"Three missions a day, one star each."), true));
    sheet.items.push_back(backTo(&Pet::openMissions));
    sheet.items.back().share = 2;
    sheet.items.push_back(button(page ? say(L"Début", L"Start") : say(L"Suite", L"Next"), Icon::None, [this, page] { openAlbum(1 - page); }, 2));
    open(std::move(sheet));
}

// ————— Son animal —————

void Pet::openPet() {
    const grib::Memory& memory = brain_.memory();
    const grib::Critter& pet = brain_.critter();
    if (!pet) return openPetChoice();
    const int species = int(pet.species());
    static constexpr const wchar_t* kNames[][2] = {{L"Son chat", L"Their cat"}, {L"Son hamster", L"Their hamster"}, {L"Son dragon", L"Their dragon"}};
    std::wstring name = settings_.petName(species);
    if (name.empty()) name = say(kNames[species - 1][0], kNames[species - 1][1]);
    std::wstring growth = say(L"Il a fini de grandir.", L"It’s all grown up.");
    if (pet.stage() + 1 < grib::kStages) {
        const int left = std::max(1, int(std::ceil(grib::kGrownAt[pet.stage() + 1] - memory.care[species - 1])));
        growth = manifest_.french ? L"Encore " + std::to_wstring(left) + L" de soins et il grandit." : std::to_wstring(left) + L" more care and it grows.";
    }
    // La page reste ouverte : on voit l'animal réagir juste en dessous.
    const auto doing = [this](Ask what) {
        return [this, what] {
            brain_.ask(what);
            openPet();
        };
    };
    const auto next = portrait(pet.species(), (memory.coat[species - 1] + 1) % grib::kCoats, pet.stage());
    Sheet sheet{{title(name), words(growth, true), tile(say(L"Caresser", L"Stroke"), Icon::Heart, doing(Ask::PetLove)), tile(say(L"Nourrir", L"Feed"), Hold::Cookie, doing(Ask::PetFeed)),
                 tile(say(L"Jouer", L"Play"), Hold::Ball, doing(Ask::PetPlay)),
                 pet.stage() > 0 ? tile(say(L"Son tour", L"Its trick"), Icon::Star, doing(Ask::PetTrick)) : tile(say(L"Son tour", L"Its trick"), Icon::Lock, nullptr),
                 drawn(say(L"Couleur", L"Colour"), next, [this] {
                     brain_.recolor();
                     remember();
                     openPet();
                 }),
                 tile(say(L"Son nom", L"Its name"), Hold::Pad, [this] { openPetName(); })},
                kPageWidth};
    sheet.items.push_back(button(say(L"Un autre animal", L"Another pet"), Icon::Loop, [this] { openPetChoice(); }));
    sheet.items.push_back(backTo(&Pet::openMore));
    open(std::move(sheet));
}

void Pet::openPetChoice() {
    const grib::Memory& memory = brain_.memory();
    static constexpr const wchar_t* kNames[][2] = {{L"Chat", L"Cat"}, {L"Hamster", L"Hamster"}, {L"Dragon", L"Dragon"}};
    const bool free = memory.mayAdopt();
    Sheet sheet{{title(say(L"Son animal", L"Their pet"))}, kPageWidth};
    for (int i = 1; i <= grib::kSpecies; ++i) {
        const auto species = grib::Species(i);
        const bool mine = memory.has(species);
        std::wstring name = mine ? settings_.petName(i) : L"";
        if (name.empty()) name = say(kNames[i - 1][0], kNames[i - 1][1]);
        Entry item = drawn(name, portrait(species, memory.coat[i - 1], 2), nullptr);
        if (mine || free) item.action = [this, species, i] {
            brain_.adopt(species);
            remember();
            lookAtDesktop();
            settings_.petName(i).empty() ? openPetName() : openPet();
        };
        item.on = memory.pet == species;
        sheet.items.push_back(item);
    }
    int next = 0;
    while (next < grib::kRewards && (grib::reward(next).prize != grib::Prize::Pet || grib::reward(next).stars <= memory.stars)) ++next;
    std::wstring line = say(L"Choisis-en un !", L"Choose one!");
    if (!free) {
        if (next == grib::kRewards) line = say(L"Ils vivent tous avec lui, un à la fois.", L"They all live here, one at a time.");
        else {
            const int left = grib::reward(next).stars - memory.stars;
            line = (memory.adopted ? std::wstring(say(L"Un de plus dans ", L"One more in ")) : std::wstring(say(L"Un animal à adopter dans ", L"A pet to adopt in "))) + std::to_wstring(left) +
                   (left == 1 ? say(L" étoile.", L" star.") : say(L" étoiles.", L" stars."));
        }
    }
    sheet.items.push_back(words(line, true));
    if (!free && !memory.adopted) sheet.items.push_back(button(say(L"Missions du jour", L"Today’s missions"), Icon::Star, [this] { openMissions(); }));
    sheet.items.push_back(memory.pet == grib::Species::None ? backTo(&Pet::openMore) : backTo(&Pet::openPet));
    open(std::move(sheet));
}

void Pet::openPetName() {
    Entry field;
    field.kind = Kind::Field;
    field.text = say(L"Écris son nom", L"Type its name");
    Entry ok = button(say(L"D’accord", L"OK"), Icon::None, [this] {
        std::wstring name = bubble_.typed().substr(0, 16);
        while (!name.empty() && name.back() == L' ') name.pop_back();
        while (!name.empty() && name.front() == L' ') name.erase(0, 1);
        if (!name.empty()) settings_.setPetName(int(brain_.memory().pet), name);
        openPet();
    }, 2);
    ok.fill = kYellow;
    open({{title(say(L"Comment s’appelle-t-il ?", L"What’s its name?")), field, ok, button(say(L"Plus tard", L"Later"), Icon::None, [this] { openPet(); }, 2)}, kPageWidth});
}

// ————— Étudier ensemble —————

void Pet::openStudy() {
    if (studyEnd_) {
        const int left = int((studyEnd_ - now() + 59999) / 60000);
        return open({{title(say(L"On étudie !", L"We’re studying!")), words(say(L"Encore ", L"Still ") + std::to_wstring(left) + L" min."),
                      button(say(L"Arrêter", L"Stop"), Icon::None, [this] {
                          studyEnd_ = 0;
                          openStudy();
                      }),
                      backTo(&Pet::openMore)},
                     kPageWidth});
    }
    const auto lasting = [this](int minutes) {
        return button(std::to_wstring(minutes) + L" min", Icon::None, [this, minutes] {
            studyEnd_ = now() + std::int64_t(minutes) * 60000;
            speak(text::widen(grib::words(grib::Say::Study, manifest_.french, 0)), kTalkMs);
        }, 3);
    };
    open({{title(say(L"Étudier ensemble", L"Study together")),
           words(say(L"Je travaille en silence à côté de toi, et je te félicite à la fin.", L"I’ll work quietly next to you, and cheer for you at the end."), true), lasting(15), lasting(25), lasting(50),
           backTo(&Pet::openMore)},
          kPageWidth});
}

// ————— Ce qu'il remarque —————

void Pet::openSenses() {
    const auto toggled = [this](void (*store)(bool), bool on) {
        return [this, store, on] {
            store(!on);
            lookAtDesktop();
            openSenses();
        };
    };
    open({{title(say(L"Ce qu’il remarque", L"What they notice")),
           check(say(L"Mes fenêtres, pour grimper", L"My windows, to climb"), climbs_, toggled(shared::setClimbs, climbs_)),
           check(say(L"Ma musique, pour danser", L"My music, to dance"), dance_ == shared::Dance::Yes, [this] {
               shared::setDance(dance_ == shared::Dance::Yes ? shared::Dance::No : shared::Dance::Yes);
               lookAtDesktop();
               openSenses();
           }),
           check(say(L"Mon application, pour faire pareil", L"My app, to do the same"), likeYou_, toggled(shared::setLikeYou, likeYou_)),
           check(say(L"Mes appels, pour m’avertir", L"My calls, to let me know"), calls_, toggled(shared::setCalls, calls_)),
           words(say(L"Il ne lit ni n’enregistre rien, et tout reste sur ton ordinateur.", L"They never read or record anything, and it all stays on your computer."), true), backTo(&Pet::openSettings)},
          kPageWidth});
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
    open({{title(say(L"Réglages", L"Settings")), button(say(L"Ce qu’il remarque", L"What they notice"), Icon::Window, [this] { openSenses(); }),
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
           backTo(&Pet::openMore)},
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
                               : say(L"Elle sera envoyée à Open-Meteo, un service météo gratuit. Rien d’autre ne part.",
                                     L"It will be sent to Open-Meteo, a free weather service. Nothing else is sent."),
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
