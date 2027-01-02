#include "pet.h"

#include <shellapi.h>
#include <windowsx.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <string>
#include <utility>

#include "../core/placement.h"
#include "disk.h"
#include "shelf.h"
#include "text.h"
#include "weather.h"

using grib::Ask;

namespace {

constexpr int kLookEveryMs = 500;     // vérification de la barre des tâches et du plein écran
constexpr int kSaveEveryMs = 60000;
constexpr int kTalkMs = 2800;
constexpr int kWeatherEvery = 60;     // en minutes
constexpr int kWeatherTooOld = 180;
constexpr int kRetryMs = 10 * 60000;
constexpr int kDanceQuestions = 3;    // après trois questions sans réponse, il n'insiste plus
constexpr float kForgotten = 120;     // en secondes sans souris ni clavier : le menu ouvert se referme
constexpr wchar_t kGuest[] = L"GribouilleGuest";

// La fenêtre autour de lui, en unités de dessin : de quoi sauter, jongler, et porter une licorne sur la tête.
constexpr float kSide = 118, kAbove = 206, kBelow = 32;
constexpr float kBody = 46;  // la moitié de sa largeur, une fois assis
constexpr float kMargin = grib::kDanceRoom - kBody;  // sa distance au bord droit, au-dessus de l'horloge : il y danse sans sortir de l'écran
constexpr float kPetRoom = 44;  // la place de son animal, à sa gauche
constexpr float kPetHalf = 34;  // la moitié de la largeur de l'animal

std::int64_t now() { return std::int64_t(GetTickCount64()); }

// L'horloge précise : GetTickCount64 n'avance que par pas de 16 ms, et ses gestes trembleraient.
double seconds() {
    LARGE_INTEGER count, each;
    QueryPerformanceCounter(&count);
    QueryPerformanceFrequency(&each);
    return double(count.QuadPart) / double(each.QuadPart);
}

int prop(HWND window, const wchar_t* name) { return int(HandleToLong(GetPropW(window, name))); }

// Ce que les compagnons se disent, écrit sur leurs fenêtres. Le dernier mot tient tout ce qui change d'un coup :
// écrit après les autres et lu avant eux, il ne peut pas parler d'un vieux rendez-vous.
constexpr const wchar_t *kWho = L"Who", *kWith = L"With", *kAt = L"At", *kPlace = L"Place", *kWord = L"Word";
int wordOf(const grib::Note& n) { return n.duo | int(n.stage) << 8 | int(n.free) << 16 | int(n.sad) << 17 | int(n.calls) << 18; }
grib::Note noteOn(HWND pet) {
    grib::Note n;
    const int word = prop(pet, kWord);
    n.who = prop(pet, kWho), n.with = prop(pet, kWith), n.at = prop(pet, kAt), n.place = prop(pet, kPlace);
    n.duo = word & 0xFF, n.stage = grib::Note::Stage(std::min(word >> 8 & 0xFF, int(grib::Note::Playing))), n.free = word >> 16 & 1, n.sad = word >> 17 & 1, n.calls = word >> 18 & 1;
    return n;
}
// Son numéro pour ses voisins : le même d'un jour à l'autre, puisqu'ils se souviennent de leur amitié.
int numberOf(const std::string& id) { return int(core::crc32({reinterpret_cast<const std::uint8_t*>(id.data()), id.size()}) & 0x7FFFFFFF) | 1; }

std::wstring badgeOf(const std::string& id) { return L"Gribouille-" + text::widen(id); }

// Tous les compagnons assis. La liste est prise d'un coup : chercher de fenêtre en fenêtre en oublie quand l'une d'elles passe devant entre-temps.
std::vector<HWND> pets() {
    std::vector<HWND> found;
    EnumWindows([](HWND window, LPARAM list) -> BOOL {
        wchar_t kind[32] = {};
        if (GetClassNameW(window, kind, 32) && !wcscmp(kind, kPetClass)) reinterpret_cast<std::vector<HWND>*>(list)->push_back(window);
        return TRUE;
    }, LPARAM(&found));
    return found;
}

// Qui était là le premier. Windows en réveille parfois plusieurs au même instant : le numéro de leur fenêtre les départage.
bool cameBefore(HWND one, HWND other) {
    const auto rank = [](HWND pet) { return std::pair(prop(pet, L"Seat"), HandleToLong(pet)); };
    return rank(one) < rank(other);
}

grib::Sky skyOf(core::Sky sky) {
    switch (sky) {
        case core::Sky::Clear: return grib::Sky::Clear;
        case core::Sky::Cloudy: return grib::Sky::Cloudy;
        case core::Sky::Rain: return grib::Sky::Rain;
        case core::Sky::Snow: return grib::Sky::Snow;
        default: return grib::Sky::Unknown;
    }
}

grib::Nature natureOf(const core::Manifest& manifest) {
    return grib::natureNamed(manifest.nature, core::crc32({reinterpret_cast<const std::uint8_t*>(manifest.id.data()), manifest.id.size()}));
}

}  // namespace

Pet::Pet(HINSTANCE instance, const core::Manifest& manifest, const core::Payload& payload, const std::wstring& file, const std::wstring& command, bool guest, bool visitor)
    : manifest_(manifest),
      settings_(manifest.id, command),
      letters_(instance),
      bubble_(instance, letters_),
      nature_(natureOf(manifest)),
      brain_(nature_, GetTickCount() | 1, grib::Memory::read(settings_.memory())),
      file_(file),
      badge_(badgeOf(manifest.id)),
      guest_(guest),
      visitor_(visitor),
      basket_([this] { if (!dragging_) speak(say(L"Donne, je le garde !", L"Give it to me, I’ll keep it!"), kTalkMs, true); }, [this](std::vector<std::wstring> paths) { if (!dragging_) given(std::move(paths)); }),
      dropper_(instance) {
    settings_.refreshAutostart();
    questions_ = shared::danceQuestions();
    askedDance_ = questions_ >= kDanceQuestions;
    become(manifest, payload);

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

    // Le dernier est parti d'un coup, sans rouvrir le micro : on ne laisse personne muet.
    if (pets().size() < 2) mic::restore();
    lookAtDesktop();
    brain_.start(world());
    brain_.update(world());
    render();
    ShowWindow(window_, hidden_ ? SW_HIDE : SW_SHOWNOACTIVATE);
    if (!guest_) RegisterDragDrop(window_, &basket_);
    tick();

    if (guest_) welcome();
    else if (!visitor_ && !settings_.askedAutostart()) {
        settings_.setAskedAutostart();
        askAutostart();
    }
}

Pet::~Pet() {
    remember(true);
    keyboard::unlock();
    keepDays();
    if (pets().size() < 2) mic::restore();
    if (window_) RevokeDragDrop(window_), DestroyWindow(window_);
}

void Pet::greet(const std::string& id) {
    for (const HWND other : pets())
        if (GetPropW(other, badgeOf(id).c_str())) PostMessageW(other, kGreet, 0, 0);
}

int Pet::freeSpot(const Desktop& desktop, float scale) {
    const int room = int(112 * scale);
    int spot = desktop.screen.right - room;
    RECT r{};
    for (const HWND other : pets())
        if (GetWindowRect(other, &r)) spot = std::min<int>(spot, (r.left + r.right) / 2 - room);
    return std::max<int>(spot, desktop.screen.left + room);
}

void Pet::sendGuestsAway() {
    // On attend qu'elle soit partie : le nouveau venu s'assoit exactement à sa place.
    for (int i = 0; i < 100; ++i, Sleep(50)) {
        bool gone = true;
        for (const HWND other : pets()) {
            if (!GetPropW(other, kGuest)) continue;
            if (i == 0) PostMessageW(other, WM_CLOSE, 0, 0);
            gone = false;
        }
        if (gone) return;
    }
}

bool Pet::seated(const std::string& id) {
    for (const HWND other : pets())
        if (GetPropW(other, badgeOf(id).c_str())) return true;
    return false;
}

// ————— À quoi il ressemble —————

void Pet::become(const core::Manifest& manifest, const core::Payload& payload) {
    manifest_ = manifest;
    look_ = grib::Look::parse(manifest.look);
    const auto png = payload.find("photo");
    photo_ = png ? Photo::decode(*png) : Photo{};
    look_.picture = photo_.picture();
    look_.photo = look_.photo && photo_;
}

// L'atelier vient peut-être de changer son fichier : il se change sur place, sans rien oublier de votre amitié.
void Pet::reread() {
    const auto bytes = file_.empty() ? std::vector<std::uint8_t>{} : shelf::read(file_);
    const auto payload = core::Payload::parse(bytes);
    const auto manifest = core::Manifest::of(payload);
    if (!manifest || *manifest == manifest_) {
        if (!hidden_) brain_.ask(Ask::Hello);
        return;
    }
    const grib::Look before = look_;
    become(*manifest, *payload);
    SetWindowTextW(window_, text::widen(manifest_.name).c_str());
    if (nature_ != natureOf(manifest_)) brain_.setNature(nature_ = natureOf(manifest_));
    bubble_.hide();
    brain_.redress(before, look_);
    remember();
}

// Une tenue de sa garde-robe. Celle qu'il quitte y est rangée : rien ne se perd.
void Pet::wear(const std::string& outfit) {
    if (shelf::wear(file_, outfit)) reread();
}

// ————— Le monde autour de lui —————

int Pet::sway() const { return int(kBody * scale_); }

void Pet::lookAtDesktop() {
    nextLook_ = now() + kLookEveryMs;
    desktop_ = Desktop::read();
    size_ = shared::size();
    seasonal_ = shared::seasonal(), concerts_ = shared::concerts(), mingles_ = shared::mingles(), sound_ = shared::sound();
    climbs_ = shared::climbs(), likeYou_ = shared::likeYou(), calls_ = shared::calls(), dance_ = shared::dance();
    busy_ = load_.heavy(), gifts_ = shared::gifts();
    dayOn_ = shared::day(), hushes_ = shared::hushes();
    first_ = !guest_;
    for (const HWND other : pets()) first_ = first_ && (other == window_ || !cameBefore(other, window_));
    if (!dayOn_ || !first_) days_ = {};  // on a tout effacé, ou c'est un voisin qui compte
    if ((muted_ = mic::off()) && first_ && now() >= nextMic_) nextMic_ = now() + 1500, mic::watch(), muted_ = mic::off();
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

    const bool hide = fullScreenAppRunning(desktop_.screen) && !bedtime_.warning();  // avant d'éteindre, il prévient même devant un film
    if (hide != hidden_) {
        hidden_ = hide;
        if (hide) bubble_.hide(), speaker_.stop(), heard_ = {};
        ShowWindow(window_, hide ? SW_HIDE : SW_SHOWNOACTIVATE);
    }
    // Derrière un film ou un jeu en plein écran, il n'écoute plus rien. Seul un appel déjà commencé est suivi jusqu'au bout.
    const bool curious = dance_ == shared::Dance::Unasked && !askedDance_ && !guest_;
    ears_.allow(!hidden_ && curious, !hidden_ && dance_ == shared::Dance::Yes, (!hidden_ || ears_.talking()) && calls_, first_ && hushes_);
    // La barre des tâches se remet parfois devant : on reprend sa place, sans voler le clavier.
    // À deux, celui qui suit reste derrière celui qui mène : sinon ils se passeraient devant sans arrêt.
    if (!hidden_) SetWindowPos(window_, mate_ && !brain_.leads() ? mate_ : HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

// Chacun écrit sur sa fenêtre où il habite : les voisins ne s'assoient pas au même endroit, même quand il se promène.
void Pet::findSeat() {
    std::vector<core::Span> taken;
    for (const HWND other : pets()) {
        // Seul le plus ancien garde sa place, sinon deux voisins se fuiraient sans fin.
        const int left = prop(other, L"HomeLeft"), width = prop(other, L"HomeWidth");
        if (width > 0 && cameBefore(other, window_)) taken.push_back({left - 1, left - 1 + width});
    }
    const int pet = brain_.critter() ? int(kPetRoom * scale_) : 0;
    const int chosen = settings_.offset(-1);
    const int width = 2 * sway() + pet, offset = chosen < 0 ? int(kMargin * scale_) : MulDiv(chosen, desktop_.dpi, 96);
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
    if (moved || time >= nextScan_) {
        edges_.clear();
        if (climbs_) edges_ = core::edgesOf(senses::openWindows(), {int(desktop_.screen.left), int(desktop_.screen.top), int(desktop_.screen.right), int(desktop_.screen.bottom)}, desktop_.ground, float(desktop_.dpi) / 96);
        nextScan_ = time + (perch || act == Act::Held || act == Act::Air ? 150 : 1000);
    }
    // Cinq fois par seconde ; à deux, il suit l'autre à chaque image.
    const bool search = time >= nextMates_;
    if (search) nextMates_ = time + 200, around_ = pets();
    if (search || brain_.mate()) lookAtMates();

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

void Pet::lookAtMates() {
    neighbours_.clear();
    HWND mate = nullptr;
    RECT r{};
    for (const HWND other : around_) {
        if (other == window_ || !IsWindowVisible(other) || !GetWindowRect(other, &r)) continue;
        const grib::Note note = noteOn(other);
        neighbours_.push_back({(float(r.left + r.right) / 2 - float(desktop_.screen.left)) / scale_, float(desktop_.ground - r.bottom) / scale_ + kBelow, note});
        if (note.who && note.who == brain_.mate()) mate = other;
    }
    if (mate == mate_) return;
    mate_ = mate;
    if (mate_ && !brain_.leads() && !hidden_) SetWindowPos(window_, mate_, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

void Pet::tellMates() {
    const grib::Note note = brain_.note();
    const auto write = [&](const wchar_t* name, int now, int before) { if (now != before) SetPropW(window_, name, LongToHandle(now)); };
    write(kWho, note.who, told_.who), write(kWith, note.with, told_.with), write(kAt, note.at, told_.at), write(kPlace, note.place, told_.place);
    write(kWord, wordOf(note), wordOf(told_));
    told_ = note;
}

HWND Pet::windowOf(int who) const {
    for (const HWND other : pets())
        if (who && prop(other, kWho) == who) return other;
    return nullptr;
}

// Il compte les temps sans à-coups, et se recale doucement sur la musique.
void Pet::listen() {
    ears_.ignore(speaker_.playing());
    const double time = seconds(), step = std::min(time - beatAt_, 0.5), heard = ears_.beat(time);
    beatAt_ = time;
    beat_ += step / double(ears_.tempo());
    beat_ = ears_.music() ? beat_ + std::remainder(heard - beat_, 1.0) * (1 - std::exp(-step * 3)) : heard;
    if (dance_ == shared::Dance::Unasked && !askedDance_ && !guest_ && ears_.sound() && !hidden_ && !bubble_.visible() && !brain_.asleep()) {
        askedDance_ = shared::danceQuestions() > questions_;  // son voisin vient de le demander
        if (!askedDance_) askDance();
    }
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
    w.wall = climbs_ ? float(desktop_.ground - desktop_.screen.top) / scale_ : 0;
    w.climbs = climbs_, w.listens = dance_ == shared::Dance::Yes;
    w.talking = bubble_.visible() && !bubble_.speaking();
    for (const core::Edge& edge : edges_) {
        const auto across = [&](int x) { return float(x - desktop_.screen.left) / scale_; };
        w.ledges.push_back({edge.id, across(edge.left), across(edge.right), float(desktop_.ground - edge.top) / scale_, across(edge.from), across(edge.to), edge.climbable, edge.climbRight, float(desktop_.ground - edge.bottom) / scale_, edge.roof});
    }
    w.neighbours = neighbours_;
    w.me = guest_ ? 0 : numberOf(manifest_.id), w.mingles = mingles_, w.gifts = gifts_;
    // Une sonnerie a du rythme, elle aussi, et on ne danse pas pendant un appel.
    w.music = ears_.music() && !ears_.ringing() && !ears_.talking(), w.tempo = ears_.tempo(), w.beat = beat_;
    w.app = ears_.talking() ? grib::App::Call : app_;
    w.ringing = ears_.ringing();
    w.muted = muted_;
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
    watchOver();
    if (cleanBy_) followCleaning();
    if (time >= nextCount_) nextCount_ = time + 5000, countDay(senses::frontProcess(), 5);
    if (const auto color = dropper_.taken()) openColor(*color);
    dropper_.step();
    if (auto answer = helper_.poll()) answer_ = std::move(answer);
    // Il ne remplace pas une page qu'on est en train de lire, et attend la fin d'un film.
    if (answer_ && !hidden_ && !held_ && (!bubble_.visible() || bubble_.speaking())) hear(*std::exchange(answer_, std::nullopt));
    if (bubbleUntil_ && time >= bubbleUntil_) {
        bubbleUntil_ = 0;
        bubble_.hide();
    }
    int pace = 250;  // caché derrière un jeu ou un film : presque rien
    if (!hidden_ || brain_.act() == grib::Brain::Act::Bye) {
        lookAround();
        listen();
        if (studyEnd_ && time >= studyEnd_ && !brain_.busy()) studyEnd_ = 0, brain_.ask(Ask::Praise);
        const grib::World around = world();
        if (around.talking && around.idle > kForgotten) bubble_.hide();  // un menu oublié ne part pas en promenade avec lui
        brain_.update(around);
        tellMates();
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
                std::wstring name = text::widen(manifest_.french ? won.fr : won.en);
                if (!name.ends_with(L'!')) name += say(L" !", L"!");
                speak(say(L"Surprise débloquée :\n", L"Surprise unlocked:\n") + name, 2 * kTalkMs, true);
            } else if (said == grib::Say::Busy) offerScan();
            else speak(text::widen(grib::words(said, manifest_.french, turn_++)), kTalkMs);
        }
        if (brain_.memory().stars != stars_) stars_ = brain_.memory().stars, remember();
        if (!hidden_) render();
        playSong();
        if (bubble_.visible()) bubble_.follow(him(), area());
        // 60 images par seconde dès qu'il bouge. Assis tranquille, 30 suffisent, et ton ordinateur se repose.
        using Act = grib::Brain::Act;
        const Act act = brain_.act();
        const bool calm = act == Act::Sit || act == Act::Nap || act == Act::Bed || act == Act::Read || act == Act::Work || act == Act::Sulk;
        pace = calm && !held_ && !bubble_.moving() && time > ridingUntil_ ? 31 : 14;
    }
    if (bubble_.moving()) bubble_.animate(), pace = std::min(pace, 14);
    if (dropper_.on()) pace = std::min(pace, 14);
    if (tidy_.moving()) tidy_.step(), pace = std::min(pace, 14);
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
        for (const HWND other : pets()) quiet = quiet && (other == window_ || !prop(other, L"Playing"));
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

core::Him Pet::him() const {
    const bool lying = brain_.asleep();
    float left = lying ? 86.f : 52.f, right = left;
    if (const grib::Critter& pet = brain_.critter()) left = std::max(left, kPetHalf - pet.offset()), right = std::max(right, kPetHalf + pet.offset());
    const auto across = [&](float x) { return int(desktop_.screen.left) + int((brain_.x() + x) * scale_); };
    const auto up = [&](float y) { return int(desktop_.ground) - int((brain_.height() + y) * scale_); };
    const float face = brain_.face();
    return {across(0), up(face + (lying ? 44.f : 71.f)), up(face), across(-left), across(right)};  // 71 : il y a de la place pour un chapeau
}

// La place des bulles : l'écran, jusqu'à la barre des tâches.
core::Box Pet::area() const { return {int(desktop_.screen.left), int(desktop_.screen.top), int(desktop_.screen.right), int(desktop_.ground)}; }

// Un bonjour, un appel : des voisins parleraient tous en même temps. Un seul le dit, sauf si c'est pour lui seul.
void Pet::speak(const std::wstring& said, int forMs, bool overOthers) {
    if (hidden_ || said.empty()) return;
    settingsOpen_ = false;
    Entry line;
    line.text = said;
    bubbleUntil_ = bubble_.show({{line}, 0, true, !overOthers}, false, him(), area(), desktop_.dpi) ? now() + forMs : 0;
}

// Avec une durée, la page reste affichée sans prendre le clavier ; sans durée, elle se ferme quand on clique ailleurs.
void Pet::open(Sheet sheet, int forMs) {
    bubble_.show(std::move(sheet), forMs == 0, him(), area(), desktop_.dpi);
    bubbleUntil_ = forMs ? now() + forMs : 0;
    settingsOpen_ = false;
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
        case WM_TIMER:
            if (dragging_) tick();  // pendant qu'on emporte un fichier, Windows garde la main : il continue de vivre
            return 0;
        case WM_RBUTTONUP:
            now() < offerUntil_ ? openScan() : openMenu();
            offerUntil_ = 0;
            return 0;
        case WM_DISPLAYCHANGE:
        case WM_SETTINGCHANGE:
        case WM_DPICHANGED:
            nextLook_ = 0;  // au prochain battement, une fois que Windows a fini de tout déplacer
            return 0;
        case kGreet:
            reread();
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
            if (w) keepDays();
            if (w && first_) mic::restore();  // l'ordinateur s'éteint : demain, le micro marche
            return 0;
        case WM_CLOSE:
            brain_.leave();
            return 0;
        case WM_NCDESTROY:
            for (const wchar_t* name : {L"Seat", L"HomeLeft", L"HomeWidth", L"Playing", kWho, kWith, kAt, kPlace, kWord, kGuest, badge_.c_str()}) RemovePropW(window_, name);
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
