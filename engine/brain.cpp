#include "brain.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace grib {
namespace {

constexpr float kPi = 3.14159265f;
constexpr float kAway = 180;         // sans souris ni clavier : il part se promener
constexpr float kBedtime = 900;      // toujours personne : il se couche pour de bon
constexpr float kNapAfter = 300;     // personne ne s'occupe de lui : petite sieste
constexpr float kNapFor = 30;
constexpr float kGravity = 1700;
constexpr float kLap = 90;            // posé un peu trop bas devant une fenêtre : il saute dessus quand même
constexpr float kStroke = 20;        // un va-et-vient de caresse
constexpr float kDrag = 9;           // au-delà, c'est qu'on l'attrape
constexpr float kOffscreen = 110;
constexpr float kWall = 27;          // entre son milieu et le mur qu'il escalade
constexpr float kAside = 45;         // … et le bord de l'écran
constexpr float kReach = 62;         // ses mains touchent le haut
constexpr float kElbows = 92;        // entre deux voisins assis côte à côte
constexpr float kSettle = 0.9f;      // il s'installe avant la première note

int dateOf(const World& w) { return w.month * 100 + w.day; }

float strideOf(float pace) { return std::clamp(pace * 0.2f, 9.f, 22.f); }
bool nothing(Hold hold) { return hold == Hold::Nothing; }
// Où il se tient pour escalader ce côté. `side` : 1, le mur est à sa droite ; -1, à sa gauche.
float footOf(const Ledge& ledge, float side) { return side > 0 ? ledge.from - kWall : ledge.to + kWall; }

}  // namespace

Nature natureNamed(std::string_view name, std::uint32_t seed) {
    if (name == "shy") return Nature::Shy;
    if (name == "lively") return Nature::Lively;
    if (name == "lazy") return Nature::Lazy;
    if (name == "drama") return Nature::Drama;
    return Nature(seed % 4);
}

// ————— Souvenirs —————

int Memory::level() const {
    int level = 1;
    while (level < kLevels && friendship >= kLevelAt[level]) ++level;
    return level;
}

std::string Memory::write() const {
    std::string text;
    const auto add = [&](const char* name, int value) { text += name + std::to_string(value) + ';'; };
    add("f=", int(friendship * 10)), add("s=", int(spirits * 100)), add("a=", int(anger * 100)), add("b=", int(sulking));
    add("t=", treasures), add("g=", gift), add("d=", lastDay), add("h=", dressed), add("i=", instrument);
    int goals = 0, steps = 0;
    for (int i = kMissions; i-- > 0;) goals = goals * 100 + int(mission[i]), steps = steps * 100 + std::min(progress[i], 99);
    add("n=", missionDay), add("m=", goals), add("p=", steps), add("r=", stars), add("w=", outfit), add("k=", int(pet));
    // Un animal par « c » : son espèce, ses soins, puis ce qu'il porte, une lettre par chose.
    const auto digit = [](int value) { return char(value < 10 ? '0' + value : 'a' + value - 10); };
    for (int i = 0; i < kSpecies; ++i) {
        if (!(adopted >> i & 1)) continue;
        const int care = std::min(int(pets[i].care * 10), 36 * 36 * 36 - 1);
        text += "c=";
        for (const int value : {i, care / 1296, care / 36 % 36, care % 36}) text += digit(value);
        for (int slot = 0; slot < kSlots; ++slot) text += digit(pets[i].dress.what[slot]), text += digit(pets[i].dress.tint[slot]);
        text += ';';
    }
    for (const Pal& pal : pals) text += "j=" + std::to_string(pal.who) + ',' + std::to_string(int(pal.points * 10)) + ';';
    return text;
}

Memory Memory::read(std::string_view text) {
    Memory m;
    std::size_t at = 0;
    while (at + 2 < text.size()) {
        const char name = text[at];
        at += 2;
        bool minus = false;
        int value = 0;
        if (name == 'c') {
            int part[4 + 2 * kSlots] = {};
            for (std::size_t i = 0; at < text.size() && text[at] != ';'; ++at, ++i) {
                const char c = text[at];
                if (i < std::size(part)) part[i] = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'z' ? c - 'a' + 10 : 0;
            }
            ++at;
            if (part[0] >= kSpecies) continue;
            m.adopted |= 1 << part[0];
            Pet& pet = m.pets[part[0]];
            pet.care = float(part[1] * 1296 + part[2] * 36 + part[3]) / 10;
            for (int slot = 0; slot < kSlots; ++slot) {
                pet.dress.what[slot] = std::uint8_t(std::min(part[4 + 2 * slot], kChoices[slot] - 1));
                pet.dress.tint[slot] = std::uint8_t(std::min(part[5 + 2 * slot], kTints - 1));
            }
            continue;
        }
        if (name == 'j') {
            long long part[2] = {};
            for (int i = 0; at < text.size() && text[at] != ';'; ++at) {
                if (text[at] == ',') i = 1;
                else if (text[at] >= '0' && text[at] <= '9' && part[i] < 1000000000) part[i] = part[i] * 10 + (text[at] - '0');
            }
            ++at;
            if (part[0] > 0 && part[0] <= 0x7FFFFFFF && m.pals.size() < 12) m.pals.push_back({int(part[0]), std::clamp(float(part[1]) / 10, 0.f, 9999.f)});
            continue;
        }
        for (; at < text.size() && text[at] != ';'; ++at) {
            if (text[at] == '-') minus = true;
            else if (text[at] >= '0' && text[at] <= '9' && value < 100000000) value = value * 10 + (text[at] - '0');
        }
        ++at;
        if (minus) value = -value;
        switch (name) {
            case 'f': m.friendship = std::clamp(float(value) / 10, 0.f, 99999.f); break;
            case 's': m.spirits = std::clamp(float(value) / 100, -1.f, 1.f); break;
            case 'a': m.anger = std::clamp(float(value) / 100, 0.f, 1.f); break;
            case 'b': m.sulking = value == 1; break;
            case 't': m.treasures = std::max(0, value); break;
            case 'g': m.gift = std::clamp(value, 0, kLevels); break;
            case 'd': m.lastDay = value; break;
            case 'h': m.dressed = value; break;
            case 'i': m.instrument = value < kInstruments ? std::max(value, -1) : -1; break;
            case 'n': m.missionDay = std::max(0, value); break;
            case 'm':
                for (Goal& goal : m.mission) goal = Goal(std::clamp(value % 100, 0, int(Goal::Count) - 1)), value = std::max(value, 0) / 100;
                break;
            case 'p':
                for (int& step : m.progress) step = std::max(value, 0) % 100, value = std::max(value, 0) / 100;
                break;
            case 'r': m.stars = std::clamp(value, 0, 99999); break;
            case 'w': m.outfit = std::clamp(value, 0, kOutfits); break;
            case 'k': m.pet = Species(std::clamp(value, 0, kSpecies)); break;
            default: break;
        }
    }
    if (m.gift > m.level()) m.gift = 0;
    if (!m.has(m.pet)) m.pet = Species::None;
    return m;
}

int Memory::doneToday() const {
    int count = 0;
    for (int i = 0; i < kMissions; ++i) count += done(i);
    return count;
}

bool Memory::mayAdopt() const {
    int count = 0;
    for (int i = 0; i < kSpecies; ++i) count += adopted >> i & 1;
    return count < petsAllowed(stars);
}

// ————— Début, humeur —————

Brain::Brain(Nature nature, std::uint32_t seed, const Memory& memory) : nature_(nature), seed_(seed), memory_(memory), random_(seed | 1) {
    settleManias();
    if (memory_.pet != Species::None) critter_.become(memory_.pet, memory_.petOf(memory_.pet).dress, memory_.petOf(memory_.pet).care);
}

float Brain::random() { return roll(random_); }

Snack Brain::favourite() const { return Snack(seed_ / 7 % unsigned(Snack::Count)); }

Mood Brain::mood() const {
    if (memory_.sulking || memory_.anger > 0.45f) return Mood::Angry;
    if (memory_.spirits < -0.35f) return Mood::Sad;
    if (act_.act == Act::Shy) return Mood::Shy;
    return memory_.spirits > 0.35f ? Mood::Happy : Mood::Fine;
}

void Brain::feel(float spirits, float anger) {
    memory_.spirits = std::clamp(memory_.spirits + spirits, -1.f, 1.f);
    memory_.anger = std::clamp(memory_.anger + anger, 0.f, 1.f);
}

void Brain::befriend(float points) {
    const int before = memory_.level();
    memory_.friendship = std::max(0.f, memory_.friendship + points);
    if (memory_.level() > before) then({Act::Cheer, 2.4f, 0, Say::LevelUp});
}

void Brain::say(Say what, float probability) {
    if (what == Say::None || !chance(probability)) return;
    words_ = what;
    lastTalk_ = now_;
}

// Après des jours, un float ne distingue plus deux images qui se suivent : on boucle sur une durée où toutes les vagues retombent juste.
float Brain::time() const { return float(std::fmod(now_ - born_, 200 * double(3.14159265358979))); }

Say Brain::takeWords() { return std::exchange(words_, Say::None); }
bool Brain::takeMoved() { return std::exchange(moved_, false); }

void Brain::start(const World& world) {
    world_ = world;
    now_ = born_ = actStart_ = lastTouch_ = lastStand_ = lastBug_ = calmAt_ = world.now;
    nextBlink_ = now_ + 3, nextSong_ = now_ + 75, nextClimb_ = now_ + 45, nextDuo_ = now_ + between(25, 70), nextEdge_ = now_ + 170;
    started_ = true;
    x_ = lastX_ = world.home;
    const bool firstToday = memory_.lastDay != dateOf(world);
    memory_.lastDay = dateOf(world);
    const int h = world.minute / 60;
    const Say hello = dateOf(world) == 101 ? Say::NewYear : h >= 5 && h < 11 ? Say::Morning : h >= 18 || h < 5 ? Say::Evening : Say::Hello;
    if (firstToday) memory_.sulking = false, memory_.anger = 0;  // une nuit passe, il oublie
    if (world.missions && memory_.missionDay != dateOf(world)) newMissions();
    dress();
    pose_ = standing(), speed_ = still();
    now({{Act::PopUp, 2}, {Act::Wave, 2.2f, 0, hello}});
    if (firstToday) befriend(2), feel(0.2f);
}

bool Brain::asleep() const { return act_.act == Act::Nap || act_.act == Act::Bed; }
float Brain::beatIn(float soon) const { return float(std::fmod(world_.beat + double(soon / world_.tempo), 64)); }
float Brain::face() const { return asleep() ? 40 : 63 + 31 * ease(-pose_.hip, 8, 26); }

// ————— Enchaînements —————

void Brain::now(std::initializer_list<Step> steps) {
    plan_.assign(steps.begin(), steps.end());
    next();
}

void Brain::next() {
    if (plan_.empty()) choose();
    const Step step = plan_.front();
    plan_.erase(plan_.begin());
    begin(step);
}

bool Brain::seated(Act act) const {
    switch (act) {
        case Act::Stand: case Act::Stretch: case Act::Dance: case Act::Ball: case Act::HighFive: case Act::Flip: case Act::Walk: case Act::Run:
        case Act::Show: case Act::Find: case Act::PopUp: case Act::Faint: case Act::Held: case Act::Air: case Act::Dizzy: case Act::Bye:
        case Act::Cheer: case Act::Gasp: case Act::Climb: case Act::Leap: case Act::Glide: case Act::Moonwalk: case Act::Spin: case Act::Ring: case Act::HabitUp: case Act::DuoUp: case Act::Jig:
            return false;
        default: return true;
    }
}

void Brain::begin(const Step& step) {
    const bool wasSeated = seated(act_.act), sharp = step.act == Act::Held || step.act == Act::PopUp;
    if (act_.act == Act::Moonwalk) pace_ = facing_ * gliding_, gliding_ = 0;  // coupé en pleine glissade, il ralentit au lieu de se figer
    pose_.lean = std::remainder(pose_.lean, 2 * kPi);  // un tour complet ne se déroule pas à l'envers
    blend_ = 0;
    from_ = x_;
    hop_ = wasSeated != seated(step.act) && !sharp && act_.act != Act::Held && act_.act != Act::Air;
    // Un sursaut est vif ; couché, sa tête a plus de chemin à faire.
    blendFor_ = step.act == Act::Startle && pose_.lie > 0.1f ? 0.26f : step.act == Act::Startle || sharp ? 0.1f : hop_ ? 0.42f : asleep() || step.act == Act::Nap || step.act == Act::Bed ? 0.6f : 0.24f;
    act_ = step;
    actStart_ = now_;
    if (step.act == Act::Climb || step.act == Act::Leap) {
        // La fenêtre a pu partir pendant qu'il marchait vers elle.
        std::vector<Ledge> ledges = world_.ledges;
        if (world_.wall > 0) ledges.push_back(screenEdge());
        const auto found = std::find_if(ledges.begin(), ledges.end(), [&](const Ledge& l) {
            return l.id == target_ && (step.act == Act::Leap ? l.from + step.to > l.left && l.from + step.to < l.right : (step.to > 0 ? l.climbable : l.climbRight) && std::fabs(footOf(l, step.to) - x_) < 12);
        });
        restFeet();
        if (found == ledges.end()) {
            plan_.clear();
            if (height_ > 1 && !aloft_) return fall(Say::None);  // il y grimpait déjà
            act_ = {Act::Look, 3.2f};
        } else {
            perch_ = target_, aloft_ = false, ledge_ = *found, mantle_ = 0;
            downAt_ = now_ + between(70, 160);
            side_ = facing_ = step.to < 0 ? -1.f : 1.f;
            // Elle flotte au-dessus de la barre : il saute pour en attraper le bas.
            launch_ = step.act == Act::Climb && ledge_.foot > 4 ? 0.7f + ledge_.foot / 1500 : 0;
            if (step.act == Act::Leap) facing_ = ledge_.from + step.to < x_ ? -1.f : 1.f;
        }
    }
    if (step.act == Act::Held || step.act == Act::Air || step.act == Act::Glide || step.act == Act::PopUp) {
        if (perch_) restFeet();
        perch_ = 0, aloft_ = false, windSpeed_ = slip_ = 0;
    }
    if (const auto mine = habit()) told_ = false, mirrored_ = leftHanded(*mine), recent_[2] = recent_[1], recent_[1] = recent_[0], recent_[0] = *mine;
    startY_ = height_;
    if (step.act == Act::Music) songTime_ = -kSettle;
    if (!seated(step.act)) lastStand_ = now_;
    if (step.act == Act::Music) nextSong_ = now_ + step.seconds + between(240, 480) * (nature_ == Nature::Lively ? 0.7f : nature_ == Nature::Lazy ? 1.5f : 1.f);
    if (step.act != Act::PopUp && step.act != Act::Bye) sunk_ = 0;
    if (step.act == Act::Walk || step.act == Act::PopUp || step.act == Act::Held || step.act == Act::Air) pace_ = 0;
    if (step.act == Act::Walk || step.act == Act::Run) facing_ = step.to < x_ ? -1.f : 1.f;
    if (step.act == Act::PopUp) x_ = world_.home, height_ = 0, sunk_ = 150;
    if (step.act == Act::Bed || step.act == Act::Nap) blanketOff_ = -1;
    say(step.say);
}

bool Brain::night() const { return world_.minute >= 21 * 60 + 30 || world_.minute < 6 * 60; }
bool Brain::cold() const {
    if (!world_.seasonal) return false;
    if (world_.celsius < 900) return world_.celsius < 7;
    return world_.month == 12 || world_.month <= 2 || ((world_.month == 3 || world_.month == 11) && night());
}
bool Brain::hot() const {
    if (!world_.seasonal) return false;
    if (world_.celsius < 900) return world_.celsius >= 27;
    return (world_.month == 7 || world_.month == 8) && world_.minute > 11 * 60 && world_.minute < 18 * 60;
}

// Rien de prévu : de quoi a-t-il envie ?
void Brain::choose() {
    if (memory_.sulking) return then({Act::Sulk, 4});
    if (world_.talking && !roaming_) return then({Act::Sit, 1.5f});
    if (aloft_) return chooseAloft();
    if (roaming_) return chooseRoaming();
    if (std::fabs(x_ - world_.home) > 30) return goHome();  // sa place a changé
    if (outing()) return;
    if (meet()) return;
    if (const Step idea = pastime(); idea.seconds > 0) {
        then(idea);
        return then({Act::Sit, between(4, 9)});
    }
    const bool lively = nature_ == Nature::Lively || now_ < coffeeUntil_, lazy = nature_ == Nature::Lazy && now_ >= coffeeUntil_;
    const double alone = now_ - lastTouch_;
    if (alone > (lazy ? kNapAfter * 0.6f : kNapAfter) && now_ >= coffeeUntil_ && !world_.music) {
        lastTouch_ = now_;
        then({Act::Yawn, 2.2f});
        then({cold() || night() ? Act::Bed : Act::Nap, kNapFor});
        return then({Act::WakeUp, 2.6f});
    }
    const Mood feeling = mood();
    // Un petit geste, puis un moment tranquille.
    const float calm = lively ? between(4, 9) : lazy ? between(10, 22) : between(6, 14);
    if (now_ - lastStand_ > (lively ? 35 : lazy ? 150 : 75) && chance(0.4f) && feeling != Mood::Sad) {
        // Debout ! Il se dégourdit les jambes et revient s'asseoir.
        then({Act::Stretch, 2.4f});
        const float dice = random();
        if (dice < 0.35f) {
            const float there = std::clamp(world_.home + (chance(0.5f) ? -1.f : 1.f) * between(50, 130), world_.left + 50, world_.right - 50);
            then({Act::Walk, 30, there});
            then({Act::Stand, between(2, 5)});
            then({Act::Walk, 30, world_.home});
        } else if (const Step rare = trick(); rare.seconds > 0 && chance(0.4f)) {
            then(rare);
        } else if (dice < 0.6f && !lazy) {
            then({Act::Ball, between(9, 16)});
        } else if (dice < 0.8f && !lazy) {
            then({Act::Dance, between(5, 8)});
        } else {
            then({Act::Stand, between(8, 20)});
        }
        return then({Act::Sit, calm});
    }
    if (now_ - lastBug_ > 1500 && chance(0.06f) && !night() && !cold() && world_.sky != Sky::Rain) {
        lastBug_ = now_;
        then({Act::Butterfly, 14, 0, Say::Butterfly});
        return then({Act::Happy, 2});
    }
    if (world_.concerts && now_ > nextSong_ && feeling != Mood::Sad && feeling != Mood::Angry) {
        then(concert(Say::None));
        return then({Act::Sit, calm});
    }
    if (feeling != Mood::Sad && feeling != Mood::Angry && chance(0.42f)) {
        then(habitual());
        return then({Act::Sit, calm * 1.5f});
    }
    const float dice = random();
    if (feeling == Mood::Sad && dice < 0.6f) return then({Act::Sad, 5});
    if (cold() && cosy_ < 0.5f && dice < 0.25f) return then({Act::Shiver, 2.6f});
    if (hot() && dice < 0.2f) return then({Act::Hot, 3.5f});
    if (night() && dice < 0.3f) return then({Act::Yawn, 2.2f});
    if (critter_ && chance(0.14f) && critter_.height() < 5) {
        then({Act::Cuddle, 4});
        return then({Act::Sit, calm});
    }
    if (dice < 0.16f) then({chance(0.5f) ? Act::Read : Act::Draw, between(18, 40)});
    else if (dice < 0.24f && !lazy) then({Act::Juggle, between(8, 14)});
    else if (dice < 0.34f) then({Act::Look, 3.2f});
    else if (dice < 0.42f || (lazy && dice < 0.6f)) then({Act::Yawn, 2.2f});
    else if (dice < 0.54f) then({Act::Hum, 5});
    else if (dice < 0.6f && world_.minute > 6 * 60 && world_.minute < 11 * 60) then({Act::Drink, 6, float(Snack::Coffee)});
    else if (dice < 0.84f) then({Act::Swing, between(5, 11)});
    then({Act::Sit, calm});
}

// L'instrument qu'on lui a donné, ou un au hasard ; l'air change à chaque fois.
Brain::Step Brain::concert(Say say) {
    const int instrument = memory_.instrument >= 0 ? memory_.instrument : int(random() * kInstruments);
    const int tune = world_.month == 12 && chance(0.4f) ? kTunes - 1 : int(random() * (kTunes - 1));
    return {Act::Music, kSettle + lengthOf(Instrument(instrument), tune) + 0.8f, float(instrument + tune * kInstruments), say};
}

Brain::Song Brain::song() const {
    if (duo()) return lead_ ? piece() : Song{};  // à deux, un seul son : celui qui mène
    if (act_.act != Act::Music) return {};
    return {Instrument(int(act_.to) % kInstruments), int(act_.to) / kInstruments, songTime_};
}

// ————— Ses petites habitudes —————

// Huit manies tirées au sort selon son caractère : toujours les mêmes pour lui, et jamais celles du voisin.
void Brain::settleManias() {
    manias_ = 0;
    std::uint32_t dice = seed_ * 2654435761u | 1;
    for (int left = 8; left > 0; --left) {
        int total = 0;
        for (int i = 0; i < kCommonHabits; ++i) total += fond(Habit(i)) ? 0 : customOf(Habit(i)).likes[int(nature_)];
        float pick = roll(dice) * float(total);
        for (int i = 0; i < kCommonHabits; ++i) {
            const int weight = fond(Habit(i)) ? 0 : customOf(Habit(i)).likes[int(nature_)];
            if (!weight) continue;
            if ((pick -= float(weight)) <= 0) {
                manias_ |= std::uint64_t(1) << i;
                break;
            }
        }
    }
}

std::optional<Habit> Brain::habit() const {
    if (act_.act != Act::Habit && act_.act != Act::HabitUp) return {};
    return Habit(int(act_.to));
}

float Brain::urge(Habit habit) const {
    if (habit == recent_[0] || habit == recent_[1] || habit == recent_[2]) return 0;
    if (aloft_ && customOf(habit).stands) return 0;
    const int h = world_.minute / 60;
    const bool morning = h >= 6 && h < 11, evening = h >= 18 || h < 1, meal = (h >= 11 && h < 14) || (h >= 17 && h < 21), dark = h >= 21 || h < 5;
    const bool open = world_.sky != Sky::Rain && world_.sky != Sky::Snow && world_.sky != Sky::Cloudy;
    float much = fond(habit) ? 6.f : 1.f;
    switch (habit) {
        case Habit::Teeth: much = morning ? 9.f : h >= 21 || h < 1 ? 5.f : 0.f; break;
        case Habit::Stars: much = dark && open ? 8.f : 0.f; break;
        case Habit::Comb: case Habit::PushUps: case Habit::Yoga: much *= morning ? 2.5f : dark ? 0.3f : 1.f; break;
        case Habit::Plant: much *= dark ? 0.f : morning ? 2.f : 1.f; break;
        case Habit::Noodles: much *= meal ? 3.f : 0.4f; break;
        case Habit::Cocoa: much *= hot() ? 0.f : cold() || evening ? 3.f : 0.6f; break;
        case Habit::NodOff: much *= dark ? 4.f : morning ? 0.4f : 1.f; break;
        case Habit::Sneeze: much *= cold() ? 2.5f : 1.f; break;
        case Habit::Cartwheel: case Habit::Yoyo: case Habit::Chat: much *= dark ? 0.3f : 1.f; break;
        case Habit::Wish: much = dark && open ? 1.f : 0.f; break;
        case Habit::Surprise: much = world_.gifts >= kSurpriseGifts ? 1.5f : 0; break;
        default: break;
    }
    return much;
}

Brain::Step Brain::habitual(Habit habit) const {
    const Custom& custom = customOf(habit);
    return {custom.stands ? Act::HabitUp : Act::Habit, custom.least, float(habit)};
}

Brain::Step Brain::habitual() {
    // Une fois par semaine environ, quelque chose d'extraordinaire.
    const bool rare = chance(1 / 1800.f);
    constexpr int kAll = int(Habit::Surprise) + 1;
    const auto wish = [&](int i) { return (i >= kCommonHabits && Habit(i) != Habit::Surprise) == rare ? urge(Habit(i)) : 0.f; };
    float total = 0;
    for (int i = 0; i < kAll; ++i) total += wish(i);
    if (total <= 0) return {Act::Look, 3.2f};
    float pick = random() * total;
    Habit chosen = Habit::Scroll;
    for (int i = 0; i < kAll; ++i)
        if (const float much = wish(i); much > 0) {
            chosen = Habit(i);
            if ((pick -= much) <= 0) break;
        }
    Step step = habitual(chosen);
    step.seconds = between(customOf(chosen).least, customOf(chosen).most);
    return step;
}

void Brain::indulge(Habit habit) {
    if (act_.act == Act::Bye || busy() || !started_) return;
    roaming_ = false;
    lastTouch_ = now_;
    now({habitual(habit), {Act::Happy, 1.8f}});
    goHome();
}

// Ses affaires vont du côté où il y a de la place.
bool Brain::leftHanded(Habit habit) const {
    float left = roomLeft(), right = roomRight();
    for (const Neighbour& n : world_.neighbours)
        if (std::fabs(n.height - height_) < 80) (n.x < x_ ? left : right) = std::min(n.x < x_ ? left : right, std::fabs(n.x - x_) - 46);
    if (critter_) (critter_.offset() < 0 ? left : right) -= 40;
    const float need = habit == Habit::PushUps || habit == Habit::Cartwheel || habit == Habit::Saucer ? 105.f : 70.f;
    return right < need && left > right;
}

// On étudie ensemble : il travaille sur son ordinateur, ou dans un livre.
Brain::Step Brain::study(Say say) { return chance(0.7f) ? Step{Act::Work, between(25, 50), float(App::Code), say} : Step{Act::Read, between(25, 45), 0, say}; }

// Ce que l'ordinateur lui inspire. Une durée nulle : rien de spécial.
Brain::Step Brain::pastime() {
    if (world_.studying) return study(Say::None);
    if (app_ == App::Call) return chance(0.3f) ? Step{Act::Work, 8, float(App::Call)} : Step{Act::Sit, between(10, 20)};
    if (world_.music && mood() != Mood::Sad && chance(0.65f)) {
        const float dice = random();
        if (dice < 0.25f && !aloft_ && nature_ != Nature::Lazy) return {Act::Dance, between(7, 13)};
        if (dice < 0.5f && world_.concerts) return concert(Say::None);
        return {Act::Groove, between(12, 24)};
    }
    if (app_ != App::None && (!joined_ || chance(0.45f))) return imitate();
    return {Act::Sit, 0};
}

// Il fait comme nous. Il le dit en s'y mettant, et pas à chaque fois.
Brain::Step Brain::imitate() {
    constexpr Say kWords[] = {Say::None, Say::Code, Say::Film, Say::Game, Say::Paint, Say::Write};
    const bool told = joined_ || now_ - lastApp_ < 900;
    if (!joined_) joined_ = true, lastApp_ = now_;
    return {Act::Work, between(16, 32), float(app_), told ? Say::None : kWords[int(app_)]};
}

void Brain::goHome(float slack) {
    if (!perch_ && std::fabs(x_ - world_.home) > slack) then({Act::Walk, 60, world_.home});
}

// ————— Sur les fenêtres —————

// Le morceau visible de cette fenêtre qui est sous `x`.
const Ledge* Brain::ledgeOf(std::int64_t id, float x) const {
    for (const Ledge& ledge : world_.ledges)
        if (ledge.id == id && x > ledge.left - 4 && x < ledge.right + 4) return &ledge;
    return nullptr;
}

// Un voisin est déjà assis là ?
bool Brain::taken(const Ledge& ledge, float x, float space) const {
    return std::any_of(world_.neighbours.begin(), world_.neighbours.end(), [&](const Neighbour& n) { return std::fabs(n.height - ledge.height) < 80 && std::fabs(n.x - x) < space; });
}

// La place libre la plus proche de `x` sur ce bord, ou `x` s'il n'y en a aucune.
float Brain::roomOn(const Ledge& ledge, float x) const {
    if (!taken(ledge, x, kElbows)) return x;
    for (float step = 5; step < ledge.right - ledge.left; step += 5)
        for (const float at : {x + step, x - step})
            if (at > ledge.left + 40 && at < ledge.right - 40 && !taken(ledge, at, kElbows)) return at;
    return x;
}

void Brain::reachTop() {
    aloft_ = true, height_ = ledge_.height;
    if (const float free = roomOn(ledge_, x_); free != x_) plan_.insert(plan_.begin(), {Act::Walk, 30, free});
    next(), advance(Goal::Climb);
}

// Peut-il passer par là ? Il faut la place de se tenir au pied, assez à grimper, et personne déjà accroché.
bool Brain::sideFree(const Ledge& ledge, float side) const {
    const float foot = footOf(ledge, side);
    return (side > 0 ? ledge.climbable : ledge.climbRight) && foot > world_.left + 30 && foot < world_.right - 30 && (ledge.foot < 4 || ledge.height - ledge.foot > 150) &&
           std::none_of(world_.neighbours.begin(), world_.neighbours.end(), [&](const Neighbour& n) { return std::fabs(n.x - foot) < 50 && n.height < ledge.height; });
}

// Il va vers une fenêtre, la plus proche le plus souvent : par un côté s'il se voit, sinon d'un grand bond.
bool Brain::climbNear(Say say) {
    const bool wander = say == Say::None && chance(0.4f);
    const Ledge* best = nullptr;
    float nearest = 1e9f, side = 0;
    for (const Ledge& ledge : world_.ledges) {
        float by = 0;
        for (const float one : {1.f, -1.f})
            if (sideFree(ledge, one) && (!by || std::fabs(footOf(ledge, one) - x_) < std::fabs(footOf(ledge, by) - x_))) by = one;
        if (ledge.roof ? !by : ledge.right - ledge.left < 80 || ledge.height < 60) continue;
        float far = std::fabs(std::clamp(x_, ledge.from, ledge.to) - x_) + (ledge.roof ? 500.f : 0.f);  // mieux vaut pouvoir s'asseoir
        if (wander) far = between(0, 1);
        if (far < nearest) nearest = far, best = &ledge, side = by;
    }
    if (!best) return false;
    target_ = best->id;
    if (side) {
        then({Act::Walk, 60, footOf(*best, side), say});
        then({Act::Climb, 1e9f, side});
        if (best->roof) return true;
    } else {
        const float landing = roomOn(*best, std::clamp(x_ + between(-60, 60), best->left + 40, best->right - 40));
        const float from = std::clamp(x_, landing - 130, landing + 130);
        if (std::fabs(from - x_) > 4) then({Act::Walk, 60, from, say}), say = Say::None;
        then({Act::Leap, 1e9f, landing - best->from, say});
    }
    then({Act::Look, 3.2f, 0, chance(0.4f) ? Say::OnTop : Say::None});
    return true;
}

// De temps en temps, sans qu'on le lui demande. Ni pendant un film, ni pendant un jeu, ni quand on a besoin de lui.
bool Brain::outing() {
    const Mood feeling = mood();
    if (world_.studying || app_ == App::Call || app_ == App::Film || app_ == App::Game || feeling == Mood::Sad || feeling == Mood::Angry) return false;
    if (now_ > nextClimb_ && climbNear(Say::None)) return true;
    if (now_ < nextEdge_ || (nature_ == Nature::Lazy && now_ >= coffeeUntil_)) return false;
    nextEdge_ = now_ + between(420, 900);
    return world_.ledges.empty() && climbScreen(Say::None);
}

// Un copain est là, et rien ne presse : ils font quelque chose ensemble.
bool Brain::meet() {
    if (now_ < nextDuo_ || !world_.me || !world_.mingles || stage_ != Note::Quiet || app_ == App::Film || app_ == App::Game) return false;
    const Neighbour* mate = company();
    if (!mate) return false;
    return propose(*mate, std::optional<Family>{});
}

// Après une escalade, il reste un moment à sa place.
void Brain::restFeet() { nextClimb_ = now_ + between(140, 320) * (nature_ == Nature::Lively ? 0.7f : nature_ == Nature::Lazy ? 1.6f : 1.f); }

// Déjà là-haut, il saute parfois sur la fenêtre d'à côté.
bool Brain::hop() {
    for (const Ledge& ledge : world_.ledges) {
        if (ledge.roof || ledge.id == perch_ || ledge.right - ledge.left < 120 || std::fabs(ledge.height - height_) > 420) continue;
        const float landing = roomOn(ledge, std::clamp(x_, ledge.left + 50, ledge.right - 50));
        if (std::fabs(landing - x_) > 560 || taken(ledge, landing, kElbows)) continue;
        target_ = ledge.id;
        then({Act::Leap, 1e9f, landing - ledge.from});
        then({Act::Look, 3.2f});
        return true;
    }
    return false;
}

// Tout est agrandi, ou fermé : il escalade le bord de l'écran, regarde la vue, et redescend en parapluie.
bool Brain::climbScreen(Say say) {
    if (world_.wall < 500) return false;
    target_ = kScreen;
    then({Act::Walk, 60, screenEdge().from - kWall, say});
    then({Act::Climb, 1e9f, 1});
    return true;
}

Ledge Brain::screenEdge() const {
    const float from = world_.right - kAside + kWall;  // pas trop près du bord : on doit voir tout son visage
    return {kScreen, from, from + 200, std::clamp(world_.wall * 0.55f, 260.f, 900.f), from, from + 200, true};
}

// Assis là-haut, les jambes dans le vide.
void Brain::chooseAloft() {
    if (now_ > downAt_ || app_ == App::Call) return then({Act::Glide, 1e9f});
    if (const Step idea = pastime(); idea.seconds > 0) {
        then(idea);
        return then({Act::Sit, between(3, 7)});
    }
    const Ledge* here = ledgeOf(perch_, x_);
    // Arrivés ensemble, ou posés l'un sur l'autre : il se pousse un peu.
    if (here && taken(*here, x_, kElbows * 0.75f) && roomOn(*here, x_) != x_) return then({Act::Walk, 30, roomOn(*here, x_)});
    if (chance(0.08f) && hop()) return;
    if (mood() != Mood::Sad && mood() != Mood::Angry && chance(0.3f)) {
        then(habitual());
        return then({Act::Sit, between(4, 9)});
    }
    const float dice = random();
    if (dice < 0.25f && here && here->right - here->left > 150) then({Act::Walk, 30, roomOn(*here, between(here->left + 45, here->right - 45))});
    else if (dice < 0.55f) then({Act::Swing, between(5, 11)});
    else if (dice < 0.68f) then({Act::Look, 3.2f});
    else if (dice < 0.76f) then({Act::Juggle, between(7, 12)});
    else if (dice < 0.86f) then({chance(0.5f) ? Act::Read : Act::Draw, between(14, 26)});
    else if (dice < 0.93f) then({Act::Hum, 5});
    else then({Act::Yawn, 2.2f});
    then({Act::Sit, between(4, 9)});
}

void Brain::fall(Say what) {
    speedX_ = std::clamp(windSpeed_ + slip_, -500.f, 500.f), speedY_ = 0;
    thrown_ = false, fell_ = true, bounces_ = 0, impact_ = 0;
    now({{Act::Air, 1e9f, 0, what}});
}

// Sa fenêtre bouge : il part avec elle, glisse si on la secoue, et tombe s'il n'a plus rien sous lui.
void Brain::rideWindow() {
    drift_ = 0;
    if (!perch_ || perch_ == kScreen) return;
    const Ledge* mine = nullptr;
    for (const Ledge& ledge : world_.ledges)
        if (ledge.id == perch_) mine = &ledge;
    if (!mine) return fall(Say::WindowGone);
    // Agrandie d'un seul côté, elle ne l'emporte pas.
    const float left = mine->from - ledge_.from, right = mine->to - ledge_.to, rise = mine->height - ledge_.height;
    const float moved = left * right <= 0 ? 0 : std::fabs(left) < std::fabs(right) ? left : right;
    if (step_ > 0) {
        const float before = windSpeed_;
        windSpeed_ += (moved / step_ - windSpeed_) * (1 - std::exp(-step_ * 18));
        if (aloft_) slip_ -= (windSpeed_ - before) * 0.35f;
        const float grip = 1100 * step_;
        slip_ = std::fabs(slip_) <= grip ? 0 : slip_ - std::copysign(grip, slip_);
    }
    const float shift = moved + (aloft_ ? slip_ * step_ : 0);
    x_ += shift;
    if (aloft_) drift_ = moved;
    if (act_.act == Act::Walk) act_.to += shift, from_ += shift;
    ledge_ = *mine;
    if (!aloft_) return;
    const Ledge* under = ledgeOf(perch_, x_);
    if (!under) return fall(Say::WindowGone);
    ledge_ = *under;
    const bool rough = std::fabs(windSpeed_) > 240 || std::fabs(slip_) > 60 || (step_ > 0 && std::fabs(rise) / step_ > 240);
    if (!rough || act_.act == Act::Bye) return;
    if (act_.act == Act::Cling) actStart_ = std::max(actStart_, now_ - 0.4);
    else now({{Act::Cling, 1.1f, 0, now_ - lastTalk_ > 20 ? Say::Careful : Say::None}});
}

// Personne devant l'ordinateur : la barre des tâches est à lui.
void Brain::chooseRoaming() {
    if (world_.idle > kBedtime || (nature_ == Nature::Lazy && world_.idle > kBedtime / 2)) {
        then({Act::Yawn, 2.2f});
        return then({Act::Bed, 1e9f});
    }
    if (meet()) return;
    if (chance(0.25f) && climbNear(Say::None)) return;
    if (world_.wall > 0 && chance(0.06f) && climbScreen(Say::None)) return;
    const float from = world_.left + 60, to = std::max(from + 1, world_.right - 60);
    const float reach = between(160, 620) * (chance(0.5f) ? -1.f : 1.f);
    float there = x_ + reach;
    if (there < from || there > to) there = x_ - reach;
    then({Act::Walk, 60, std::clamp(there, from, to)});
    const float dice = random();
    bool wanted = false;
    for (int i = 0; i < kMissions; ++i) wanted = wanted || (memory_.mission[i] == Goal::Treasure && !memory_.done(i));
    if (!found_ && dice < (wanted ? 0.5f : 0.14f)) {
        found_ = true;
        ++memory_.treasures;
        then({Act::Find, 3});
    } else if (dice < 0.3f) then({Act::Look, 3.2f});
    else if (dice < 0.36f && nature_ != Nature::Lazy) then({Act::Dance, 5});
    else if (dice < 0.48f) then(habitual());
    else if (dice < 0.55f) then({Act::Ball, 9});
    else if (dice < 0.75f) then({Act::Swing, between(5, 10)});
    else if (dice < 0.85f && memory_.level() >= 4) then({Act::Flip, 1.3f});
    else then({Act::Stand, between(1, 4)});
}

// ————— Ce qui se passe autour —————

void Brain::watchWorld() {
    const Act a = act_.act;
    const bool busy = held_ || a == Act::Air || a == Act::Dizzy || a == Act::PopUp || a == Act::Bye || a == Act::Faint || a == Act::Cling || climbing();
    // Un coup d'œil sur une autre fenêtre ne compte pas.
    if (world_.app != seenApp_) seenApp_ = world_.app, appAt_ = now_;
    const bool settled = app_ != seenApp_ && now_ - appAt_ > (seenApp_ == App::None ? 45 : seenApp_ == App::Call ? 0.3f : 6);
    if (settled) app_ = seenApp_, joined_ = false;
    if (!world_.music) {
        grooving_ = false;
        if (a == Act::Groove) act_.seconds = std::min(act_.seconds, float(now_ - actStart_) + 0.4f);
    }
    if (a == Act::Work && App(int(act_.to)) == App::Code && !world_.studying && app_ != App::Code) act_.seconds = std::min(act_.seconds, float(now_ - actStart_) + 0.4f);
    if (!world_.ringing) {
        rang_ = false;
        if (a == Act::Ring) act_.seconds = std::min(act_.seconds, float(now_ - actStart_) + 0.3f);
    }
    if (busy) return;
    if (world_.ringing && !rang_) {
        // Un appel ! Même s'il dort, même s'il boude : il ne faut pas le manquer.
        rang_ = true;
        lastTouch_ = now_;
        if (asleep()) return now({{Act::Startle, 0.5f}, {Act::Ring, 40, 0, Say::Ring}});
        return now({{Act::Ring, 40, 0, Say::Ring}});
    }
    if (settled && app_ == App::Call && !asleep() && !roaming_ && !memory_.sulking) {
        // On décroche : quoi qu'il fasse, il s'arrête et se tait.
        const bool told = now_ - lastHush_ < 900;
        lastHush_ = now_;
        return now({{Act::Work, 5, float(App::Call), told ? Say::None : Say::Call}});
    }
    if (a == Act::Ring) return;
    if (world_.talking && a == Act::Walk && !roaming_) return now({{Act::Sit, 1.5f}});
    // On étudie dans un livre, on regarde un film, on parle : sans toucher à rien, on est bien là.
    const bool here = world_.studying || app_ == App::Film || app_ == App::Call;
    if (!roaming_ && world_.idle > kAway && stage_ == Note::Quiet && !here && !memory_.sulking) {
        roaming_ = true;
        found_ = false;
        now({{Act::Look, 3.2f}, {Act::Stretch, 2.2f}});
        return;
    }
    if (roaming_ && world_.idle < 2 && stage_ != Note::Quiet) roaming_ = false;  // pris sur le fait, mais ils finissent leur partie
    if (roaming_ && world_.idle < 2) {
        // Il se sauve avant d'être vu, et reprend sa place comme si de rien n'était.
        roaming_ = false;
        lastTouch_ = now_;
        const bool near = aloft_ || std::fabs(x_ - world_.home) < 90;
        const float edge = x_ - world_.left < world_.right - x_ ? world_.left - kOffscreen : world_.right + kOffscreen;
        if (near) now({{Act::Startle, 0.7f, 0, Say::Startled}, {Act::Wave, 1.8f, 0, Say::Hello}});
        else now({{Act::Gasp, 0.45f}, {Act::Run, 8, edge}, {Act::PopUp, 2}});
        if (found_) then({Act::Show, 3.4f, 0, Say::Treasure}), feel(0.3f), advance(Goal::Treasure);
        else if (!near) then({Act::Wave, 2, 0, Say::Caught});
        if (near && !perch_) then({Act::Walk, 60, world_.home});  // même à un pas, il reprend exactement sa place
        return;
    }
    if (roaming_ || asleep() || memory_.sulking) return;
    const bool calm = a == Act::Sit || a == Act::Swing || a == Act::Hum || a == Act::Look || a == Act::Stand || a == Act::Read || a == Act::Draw || habit();
    if (!calm) return;
    if (!joined_ && app_ != App::None && app_ != App::Call && !world_.studying) return now({imitate()});
    if (world_.music && !grooving_ && !world_.studying && app_ != App::Call) {
        grooving_ = true;
        const bool told = now_ - lastGroove_ < 1200;
        lastGroove_ = now_;
        return now({{Act::Groove, between(14, 24), 0, told ? Say::None : Say::Groove}});
    }
    if (world_.busy && now_ - lastBusy_ > 1800) {
        lastBusy_ = now_;
        return now({{Act::Hot, 4, 0, Say::Busy}});
    }
    if (world_.battery >= 0 && !world_.charging && world_.battery <= 20 && now_ - lastBattery_ > 600) {
        lastBattery_ = now_;
        lowTold_ = true;
        now({{Act::Battery, 7, 0, world_.battery <= 10 ? Say::BatteryEmpty : Say::BatteryLow}});
    } else if (lowTold_ && world_.charging) {
        lowTold_ = false;
        lastBattery_ = -9999;
        now({{Act::Relief, 2.4f, 0, Say::Charging}});
    } else if (world_.seasonal && now_ - lastSky_ > 3 * 3600 && now_ - born_ > 20 && (world_.sky == Sky::Rain || world_.sky == Sky::Snow || hot())) {
        lastSky_ = now_;
        if (world_.sky == Sky::Snow) now({{Act::Happy, 2.4f, 0, Say::Snow}});
        else if (world_.sky == Sky::Rain) now({{Act::Look, 3, 0, Say::Rain}});
        else now({{Act::Hot, 4, 0, Say::Hot}});
    }
}

// Ce qu'il ajoute à sa tenue : la fête du jour, le temps qu'il fait, l'heure, ce qu'on fait sur l'ordinateur.
// Ce qu'on lui a choisi passe toujours avant : un vêtement du jour ne fait que remplir une place vide, et jamais le jour
// où on l'a habillé. Sans chapeau, c'est aussi un choix.
void Brain::dress() {
    Wear w;
    const auto item = [](std::string_view name, std::uint32_t main, std::uint32_t second) { return Item{key(name), rgb(main), rgb(second), true}; };
    if (world_.seasonal && memory_.dressed != dateOf(world_)) {
        const int date = dateOf(world_);
        const bool day = world_.minute > 9 * 60 && world_.minute < 18 * 60;
        const bool rain = world_.sky == Sky::Rain, known = world_.celsius < 900;
        if (cold() || world_.sky == Sky::Snow) {
            w.hat = item("tuque", 0xe5243b, 0xfff3c9);
            w.neck = item("scarf", 0xe5243b, 0xfff3c9);
            if (known && world_.celsius < -8) w.top = item("puffer", 0x3f7de0, 0xffc933);
        } else if (rain) {
            w.top = item("raincoat", 0xffc933, 0x2c2a35);
        } else if (day && (known ? world_.celsius > 19 && world_.sky == Sky::Clear : world_.month >= 6 && world_.month <= 8)) {
            w.glasses = item("sunglasses", 0x2c2a35, 0x2c2a35);
            if (hot()) w.hat = item("straw", 0xf3d489, 0xe5243b);
        }
        // Un manteau cache toujours son haut : il ne le met que pour sortir se promener, quand on n'est plus là.
        if (roaming_) w.top.spare = false;
        if (date >= 1210 && date <= 1226) w.hat = item("santa", 0xe5243b, 0xffffff);
        if (date == 1231 || date == 101) w.hat = item("party", 0x7a4dff, 0xffc933);
        if (date >= 1025 && date <= 1031) w.hat = item("pumpkin", 0xff8a1f, 0x3f8f45);
        if (date == 214) w.glasses = item("heartglasses", 0xff6f91, 0xffffff);
        if (night() && date != 1231 && date != 101) w.hat = item("nightcap", 0x6f8fe0, 0xfff3c9), w.glasses = {};
    }
    // Comme toi : ses lunettes pour coder, son béret pour dessiner, son casque pour la musique.
    if (world_.studying || app_ == App::Code) w.glasses = item("glasses", 0x2c2a35, 0x2c2a35);
    else if (app_ == App::Write) w.glasses = item("round", 0xb5622a, 0xb5622a);
    if (app_ == App::Draw) w.hat = item("beret", 0xe5243b, 0xe5243b);
    if (app_ == App::Game || (world_.music && app_ != App::Call)) w.hat = item("headphones", 0x35303d, 0xff6f91);
    // Son cadeau d'amitié, puis la tenue de l'album : on les lui a mis exprès.
    for (const Wear& chosen : {gift(memory_.gift), outfit(memory_.outfit)})
        for (Item Wear::*slot : kWorn)
            if (chosen.*slot) w.*slot = chosen.*slot;
    if (act_.act == Act::Magic) w.hat = item("tophat", 0x2c2a35, 0xe5243b), w.hat.spare = false;
    wear_ = w;
}

// ————— Gestes de l'utilisateur —————

void Brain::hover(float x, bool pet) {
    if (now_ - hoverAt_ > 0.5) hoverTurns_ = hoverWay_ = 0, hoverTurn_ = x;
    hoverAt_ = now_;
    const float travelled = x - hoverTurn_;
    if (hoverWay_ && travelled * float(hoverWay_) > 0) hoverTurn_ = x;
    else if (std::fabs(travelled) >= kStroke) {
        hoverWay_ = travelled > 0 ? 1 : -1;
        hoverTurn_ = x;
        ++hoverTurns_;
    }
    if (hoverTurns_ < 4) return;
    hoverTurns_ = 0;
    if (pet) {
        askPet(Ask::PetLove);
        return;
    }
    // Une caresse !
    if (climbing() || act_.act == Act::Bye || act_.act == Act::PopUp || act_.act == Act::Air || act_.act == Act::Run || act_.act == Act::Butterfly) return;
    lastTouch_ = now_;
    if (asleep()) {
        if (now_ - petAt_ > 8) say(Say::PettedAsleep);
        petAt_ = now_;
        return;
    }
    if (act_.act == Act::Petted) {
        actStart_ = std::max(actStart_, now_ - 1.2);  // tant qu'on continue, il en profite
        return;
    }
    const bool sulked = memory_.sulking || memory_.anger > 0.4f;
    memory_.sulking = false;
    taps_ = 0;
    feel(0.25f, -0.6f);
    now({{Act::Petted, 2.8f, 0, sulked ? Say::Forgiven : Say::Petted}});
    if (now_ - lastPet_ > 45) befriend(1), lastPet_ = now_;
    advance(Goal::Stroke);
    if (sulked) advance(Goal::MakeUp);
}

void Brain::press(float x, float y) {
    if (act_.act == Act::Bye || gone_) return;
    pressed_ = true;
    petPressed_ = critter_.touches(x - x_, -y - height_);
    pressX_ = cursorX_ = x, pressY_ = cursorY_ = y;
    gripX_ = x - x_, gripY_ = y + height_;
    hoverTurns_ = 0;
}

void Brain::move(float x, float y) {
    if (!pressed_) return hover(x, critter_.touches(x - x_, -y - height_));
    cursorX_ = x, cursorY_ = y;
    if (petPressed_ && std::hypot(x - pressX_, y - pressY_) <= 24) return;
    petPressed_ = false;  // on tire : c'est tout le monde qu'on emmène
    if (!held_ && !pulling_ && std::hypot(x - pressX_, y - pressY_) > kDrag) {
        if (pose_.blanket > 0.5f) {
            pulling_ = true;
        } else if (act_.act != Act::PopUp) {
            held_ = true;
            roaming_ = false;
            memory_.sulking = false;
            lastTouch_ = now_;
            speedX_ = speedY_ = 0;
            now({{Act::Held, 1e9f}});
        }
    }
    if (pulling_ && pull_ < 1) {
        pull_ = clamp01((std::hypot(x - pressX_, y - pressY_) - kDrag) / 45);
        if (pull_ >= 1) blanketGone();
    }
}

void Brain::release() {
    if (!pressed_) return;
    pressed_ = false;
    if (std::exchange(petPressed_, false)) {
        askPet(Ask::PetLove);
    } else if (pulling_) {
        pulling_ = false;
        pull_ = 0;
    } else if (held_) {
        held_ = false;
        const float speed = std::hypot(speedX_, speedY_);
        thrown_ = speed > 650;
        bounces_ = 0, impact_ = 0, fell_ = false;
        // Posé sur une fenêtre à la main, ses pieds pendent souvent devant : un petit bond, et il est dessus.
        for (const Ledge& ledge : world_.ledges)
            if (const float rise = ledge.height - height_; !thrown_ && rise > 0 && rise < kLap && x_ > ledge.left + 2 && x_ < ledge.right - 2)
                speedX_ = 0, speedY_ = std::max(speedY_, std::sqrt(2 * kGravity * (rise + 12)));
        now({{Act::Air, 1e9f, 0, thrown_ && chance(0.6f) ? Say::Wheee : Say::None}});
        if (thrown_) thrownOnce_ = true;
    } else {
        tap();
    }
}

void Brain::tap() {
    const Act a = act_.act;
    if (a == Act::PopUp || a == Act::Air || a == Act::Dizzy || climbing()) return;
    lastTouch_ = now_;
    if (a == Act::HighFive) {
        feel(0.3f, -0.3f);
        now({{Act::Cheer, 1.8f, 0, Say::HighFiveYes}});
        befriend(2);
        return advance(Goal::HighFive);
    }
    if (a == Act::Butterfly) {
        feel(-0.3f);
        return now({{Act::Sad, 3.5f, 0, Say::ButterflyGone}});
    }
    if (asleep()) {
        roaming_ = false;
        feel(-0.1f, 0.25f);
        now({{Act::Startle, 0.7f}, {Act::Annoyed, 2, 0, Say::Grumpy}});
        return goHome();
    }
    if (memory_.sulking) {
        actStart_ = now_;  // il se retourne de plus belle
        return say(Say::Sulking, now_ - lastTalk_ > 3 ? 1.f : 0.f);
    }
    if (now_ - firstTap_ > 3) firstTap_ = now_, taps_ = 0;
    ++taps_;
    const float patience = 1 - 0.1f * float(memory_.level());  // un ami se vexe moins vite
    feel(-0.06f, 0.16f * patience);
    if (taps_ >= 3 || memory_.anger >= 0.95f) {
        taps_ = 0;
        befriend(-0.5f);
        memory_.anger = 0.9f;
        memory_.sulking = true;
        sulkSince_ = now_;
        if (nature_ == Nature::Drama) return now({{Act::Faint, 4.5f, 0, Say::Faint}, {Act::Sulk, 4, 0, Say::Sulking}});
        return now({{Act::Annoyed, 0.9f}, {Act::Sulk, 4, 0, Say::Sulking}});
    }
    if (nature_ == Nature::Shy) return now({{Act::Shy, 2.6f, 0, taps_ == 1 ? Say::Ouch : Say::Stop}});
    now({{Act::Annoyed, 1.9f, 0, taps_ == 1 ? Say::Ouch : Say::Stop}});
}

void Brain::blanketGone() {
    ++blanketPulls_;
    pull_ = 1;
    cosy_ = 0;
    blanketOff_ = now_;
    lastTouch_ = now_;
    roaming_ = false;
    feel(-0.12f, 0.2f);
    if (blanketPulls_ >= 3) {
        blanketPulls_ = 0;
        memory_.sulking = true;
        memory_.anger = 0.9f;
        sulkSince_ = now_;
        return now({{Act::Annoyed, 1.4f, 0, Say::BlanketAgain}, {Act::Sulk, 4}});
    }
    now({{Act::Startle, 0.5f}, {Act::Annoyed, 1.8f, 0, blanketPulls_ > 1 ? Say::BlanketAgain : Say::Blanket}, {Act::Shiver, 4.5f, 0, chance(0.5f) ? Say::Cold : Say::None}});
}

void Brain::land(float speed) {
    lastTouch_ = now_;
    const bool rough = impact_ > 900 || thrown_;
    const float half = 40;
    x_ = std::clamp(x_, world_.left + half, world_.right - half);
    if (rough) {
        feel(-0.05f, 0.12f);
        now({{Act::Dizzy, 2.8f, 0, Say::Dizzy}, {Act::Grumble, 1.8f}});
        // Lancé, il revient à sa place ; posé de haut, il s'installe là.
        if (thrown_ || fell_) goHome();
    } else {
        now({{Act::Happy, 1.6f, 0, perch_ ? Say::OnTop : chance(0.35f) && !fell_ ? Say::LandedSoft : Say::None}});
        if (fell_) goHome();
    }
    if (std::exchange(thrownOnce_, false)) advance(Goal::Throw);
    if (perch_ && !fell_) advance(Goal::Ride);
    if (!thrown_ && !fell_ && !perch_) moved_ = true, world_.home = x_;
    thrown_ = fell_ = false;
    (void)speed;
}

void Brain::feed(Snack snack) {
    if (act_.act == Act::Bye || held_ || act_.act == Act::Air || climbing()) return;
    roaming_ = false;
    lastTouch_ = now_;
    if (now_ - lastSnack_ > 240) snacks_ = 0;
    if (snacks_ >= 4) return now({{Act::Refuse, 2.4f, 0, Say::Full}});
    ++snacks_;
    lastSnack_ = now_;
    const bool loved = snack == favourite(), hated = Snack((unsigned(favourite()) + 3) % unsigned(Snack::Count)) == snack;
    const bool sulked = memory_.sulking;
    memory_.sulking = false;
    feel(loved ? 0.45f : hated ? -0.05f : 0.25f, -0.5f);
    now({{snack == Snack::Coffee ? Act::Drink : Act::Eat, 4, float(snack), sulked ? Say::Forgiven : Say::None}});
    if (snack == Snack::Coffee) {
        coffeeUntil_ = now_ + 600;
        then({Act::Dance, 4, 0, Say::Coffee});
    } else if (hated) then({Act::Refuse, 2, 1, Say::Yuck});
    else then({Act::Happy, 2.2f, loved ? 1.f : 0.f, loved ? Say::Favourite : Say::Yum});
    if (snack == Snack::IceCream && cold()) then({Act::Shiver, 2.5f, 0, Say::Cold});
    befriend(loved ? 4.f : 2.f);
    advance(Goal::Snack);
    if (loved) advance(Goal::Favourite);
    if (sulked) advance(Goal::MakeUp);
}

void Brain::wearGift(int level) {
    memory_.gift = level >= 2 && level <= memory_.level() ? level : 0;
    dress();
    if (memory_.gift && !asleep() && !memory_.sulking) now({{Act::Show, 2.2f, 1, Say::Gift}});
}

void Brain::wearOutfit(int number) {
    const auto owned = [&] {
        if (number > kAlbumOutfits) return number <= kOutfits && world_.gifts >= giftsFor(number);
        for (int i = 0; i < kRewards; ++i)
            if (reward(i).prize == Prize::Outfit && reward(i).what == number) return memory_.stars >= reward(i).stars;
        return false;
    };
    memory_.outfit = number && owned() ? number : 0;
    dress();
    if (!memory_.outfit) return;
    showOff();
    advance(Goal::Wear);
}

// On vient de le changer dans l'atelier ou sa garde-robe : le dernier choix gagne. Ce qui le cacherait est enlevé.
void Brain::redress(const Look& before, const Look& after) {
    const auto hides = [&](const Wear& worn) {
        return (worn.hat && before.hat != after.hat) || (worn.glasses && before.glasses != after.glasses) || (worn.neck && before.neck != after.neck) ||
               (worn.top && (before.top != after.top || before.pattern != after.pattern || before.number != after.number)) || (worn.back && before.back != after.back);
    };
    if (hides(gift(memory_.gift))) memory_.gift = 0;
    if (hides(outfit(memory_.outfit))) memory_.outfit = 0;
    memory_.dressed = dateOf(world_);
    dress();
    showOff();
}

void Brain::showOff() {
    if (!asleep() && !memory_.sulking && !held_ && !climbing() && act_.act != Act::Air && act_.act != Act::Bye) now({{Act::Show, 2.4f, 1, Say::Outfit}});
}

// ————— Missions —————

bool Brain::unlocked(Ask trick) const {
    if (trick == Ask::Jig) return world_.gifts >= kJigGifts;
    for (int i = 0; i < kRewards; ++i)
        if (reward(i).prize == Prize::Trick && reward(i).what == int(trick)) return memory_.stars >= reward(i).stars;
    return true;
}

// Un geste rare au hasard parmi ceux qu'il a gagnés.
Brain::Step Brain::trick() {
    Step best{Act::Sit, 0};
    int seen = 0;
    for (const Ask what : {Ask::Bubbles, Ask::Moonwalk, Ask::Magic, Ask::Spin, Ask::Float, Ask::Jig})
        if (unlocked(what) && chance(1 / float(++seen))) best = trick(what), best.say = Say::None;
    return best;
}
Brain::Step Brain::trick(Ask what) {
    switch (what) {
        case Ask::Bubbles: return {Act::Bubbles, 9, 0, Say::Bubbles};
        case Ask::Moonwalk: return {Act::Moonwalk, 5.6f, 0, Say::Moonwalk};
        case Ask::Magic: return {Act::Magic, 6, 0, Say::Magic};
        case Ask::Spin: return {Act::Spin, 4, 0, Say::Spin};
        case Ask::Jig: return {Act::Jig, 8, 0, Say::Jig};
        default: return {Act::Float, 9, 0, Say::Float};
    }
}

// Trois missions : une toute simple, une où il faut chercher un peu, une où il faut du temps.
void Brain::newMissions() {
    const bool first = memory_.missionDay == 0;
    memory_.missionDay = dateOf(world_);
    const Goal before[] = {memory_.mission[0], memory_.mission[1], memory_.mission[2]};
    for (int& step : memory_.progress) step = 0;
    listened_ = studied_ = 0;
    if (first) {
        // Le premier jour, de quoi gagner un animal en deux minutes.
        memory_.mission[0] = Goal::Hug, memory_.mission[1] = Goal::Snack, memory_.mission[2] = Goal::Dance;
        return;
    }
    const int level = memory_.level();
    const auto possible = [&](Goal goal) {
        switch (goal) {
            case Goal::Climb: case Goal::Ride: return world_.climbs;
            case Goal::Listen: return world_.listens;
            case Goal::HighFive: return level >= 2;
            case Goal::Flip: return level >= 4;
            case Goal::Care: case Goal::PetPlay: case Goal::PetDress: return bool(critter_);
            case Goal::Wear: return memory_.stars >= 9;
            case Goal::Rare: return memory_.stars >= 6;
            default: return true;
        }
    };
    const auto pick = [&](int slot, Goal from, Goal to) {
        for (int attempt = 0; attempt < 60; ++attempt) {
            const Goal goal = Goal(int(from) + int(random() * float(int(to) - int(from))));
            if (!possible(goal) || (attempt < 40 && std::find(std::begin(before), std::end(before), goal) != std::end(before))) continue;
            memory_.mission[slot] = goal;
            return;
        }
        memory_.mission[slot] = from;
    };
    pick(0, Goal::Hug, Goal::Favourite);
    pick(1, Goal::Favourite, Goal::Listen);
    pick(2, Goal::Listen, Goal::Count);
}

void Brain::advance(Goal goal, int steps) {
    for (int i = 0; i < kMissions; ++i) {
        if (memory_.mission[i] != goal || memory_.done(i) || memory_.missionDay == 0) continue;
        memory_.progress[i] = std::min(stepsOf(goal), memory_.progress[i] + steps);
        if (!memory_.done(i)) continue;
        ++memory_.stars;
        befriend(1);
        bool surprise = false;
        for (int r = 0; r < kRewards; ++r)
            if (reward(r).stars == memory_.stars) surprise = true, news_ = r;
        const Say praise = surprise ? Say::Unlocked : memory_.doneToday() == kMissions ? Say::AllDone : Say::Star;
        // Endormi, il se réjouira sans se lever.
        if (asleep() || held_ || act_.act == Act::Air) say(praise);
        else then({Act::Cheer, 2.4f, 0, praise});
    }
}

int Brain::takeNews() { return std::exchange(news_, -1); }

// La musique et l'étude se comptent en minutes.
void Brain::countMinutes(float elapsed) {
    const auto count = [&](bool on, float passed, float& seconds, Goal goal) {
        if (on) seconds += passed;
        for (; seconds >= 60; seconds -= 60) advance(goal);
    };
    count(world_.music, step_, listened_, Goal::Listen);
    // Derrière un cours en plein écran, il ne voit pas le temps passer, mais ça compte aussi.
    count(world_.studying, elapsed, studied_, Goal::Study);
}

// ————— Son animal —————

void Brain::adopt(Species species) {
    if (species == Species::None || (!memory_.has(species) && !memory_.mayAdopt())) return;
    const int i = int(species) - 1;
    const bool first = !memory_.has(species);
    memory_.adopted |= 1 << i;
    memory_.pet = species;
    if (first) memory_.pets[i] = {0, natural(species)};
    critter_.become(species, memory_.pets[i].dress, memory_.pets[i].care);
    critter_.begin(Critter::Do::Grow, 2.2f, now_);
    if (!asleep() && !memory_.sulking && !held_ && !climbing() && act_.act != Act::Air && act_.act != Act::Bye) {
        now({{first ? Act::Cheer : Act::Happy, 2.4f, 1, first ? Say::NewPet : Say::None}, {Act::Cuddle, 4}});
        goHome();
    }
    if (first) feel(0.5f, -0.5f);
}

void Brain::dressPet(Slot slot, int what, int tint) {
    if (!critter_ || what < 0 || what >= kChoices[int(slot)] || !mayWear(slot, what)) return;
    Memory::Pet& pet = memory_.pets[int(memory_.pet) - 1];
    const Dress before = pet.dress;
    pet.dress.what[int(slot)] = std::uint8_t(what), pet.dress.tint[int(slot)] = std::uint8_t(std::clamp(tint, 0, kTints - 1));
    if (pet.dress == before) return;
    critter_.become(memory_.pet, pet.dress, pet.care);
    advance(Goal::PetDress);
}

void Brain::surprisePet() {
    if (!critter_) return;
    Memory::Pet& pet = memory_.pets[int(memory_.pet) - 1];
    pet.dress = surprising(random_, memory_.stars);
    critter_.become(memory_.pet, pet.dress, pet.care);
    critter_.begin(Critter::Do::Love, 2.4f, now_);
    advance(Goal::PetDress);
}

void Brain::nurse(float points) {
    const int i = int(memory_.pet) - 1, before = critter_.stage();
    memory_.pets[i].care += points;
    critter_.become(memory_.pet, memory_.pets[i].dress, memory_.pets[i].care);
    if (critter_.stage() == before) return;
    critter_.begin(Critter::Do::Grow, 3, now_);
    say(Say::PetGrew);
}

// On s'occupe de son animal : lui n'a pas besoin de se réveiller pour ça.
void Brain::askPet(Ask what) {
    if (!critter_ || act_.act == Act::Bye) return;
    using Do = Critter::Do;
    const auto tell = [&](Say words, double every) {
        if (now_ - petTalk_ > every) say(words), petTalk_ = now_;
    };
    switch (what) {
        case Ask::PetFeed:
            petMeals_ = std::max(0, petMeals_ - int((now_ - petFed_) / 180));  // il digère
            if (petMeals_ >= 3) return tell(Say::PetFull, 0);
            ++petMeals_;
            petFed_ = now_;
            critter_.begin(Do::Eat, 4.5f, now_);
            tell(Say::PetFed, 0);
            nurse(3);
            advance(Goal::Care);
            break;
        case Ask::PetPlay:
            critter_.begin(Do::Play, 7, now_);
            tell(Say::PetPlay, 0);
            if (now_ - petPlayed_ > 45) nurse(2), petPlayed_ = now_;
            advance(Goal::PetPlay);
            break;
        case Ask::PetTrick:
            if (critter_.stage() == 0) return tell(Say::PetLittle, 0);
            petBig_ = critter_.stage() > 1 && !petBig_;  // le grand tour d'abord, puis l'autre
            critter_.begin(petBig_ ? Do::BigTrick : Do::Trick, 3.2f, now_);
            tell(Say::PetTrick, 0);
            break;
        default:
            critter_.begin(Do::Love, 3, now_);
            tell(Say::PetLove, 25);
            if (now_ - petLove_ > 30) nurse(1), petLove_ = now_;
            advance(Goal::Care);
            break;
    }
    // Il regarde son animal, s'il n'a rien de mieux à faire.
    if (const Act a = act_.act; (a == Act::Sit || a == Act::Swing || a == Act::Look || a == Act::Hum) && !critter_.riding()) now({{Act::Cuddle, 3.5f}});
}

void Brain::walkPet() {
    if (!critter_) return;
    const Act a = act_.act;
    Around w;
    w.now = now_, w.step = step_, w.x = x_, w.drift = drift_, w.facing = facing_, w.pose = pose_;
    w.pace = a == Act::Walk ? pace_ : 0;
    w.carried = a == Act::Climb || a == Act::Leap || a == Act::Glide || a == Act::Held || a == Act::Air || a == Act::Run;
    w.gliding = a == Act::Glide;
    w.still = a == Act::PopUp && now_ - actStart_ < 0.1;
    w.asleep = asleep(), w.lying = a == Act::Bed, w.sad = mood() == Mood::Sad;
    w.roomLeft = roomLeft(), w.roomRight = roomRight();
    // Un voisin prend de la place aussi, et davantage à droite : son animal à lui est de ce côté-ci.
    for (const Neighbour& n : world_.neighbours) {
        if (std::fabs(n.height - height_) > 80) continue;
        if (n.x < x_) w.roomLeft = std::min(w.roomLeft, x_ - n.x - 30);
        else w.roomRight = std::min(w.roomRight, n.x - x_ - 74);
    }
    if (stage_ != Note::Quiet) (onLeft_ ? w.roomRight : w.roomLeft) = 0;  // son copain est là
    if (a == Act::Climb) (side_ > 0 ? w.roomRight : w.roomLeft) = 0;  // le mur est de ce côté
    if (const auto mine = habit(); mine && (mine == Habit::Cards || mine == Habit::Plant || mine == Habit::Egg || mine == Habit::Knit || mine == Habit::PushUps))
        (mirrored_ ? w.roomLeft : w.roomRight) = 0;  // la place est prise
    w.cursor = world_.cursor, w.cursorX = world_.cursorX - x_, w.cursorY = -world_.cursorY - height_;
    w.music = world_.music, w.beat = world_.beat;
    critter_.update(w);
}

void Brain::ask(Ask what) {
    if (what >= Ask::PetLove) return askPet(what);
    if (act_.act == Act::Bye || busy() || !started_) return;
    roaming_ = false;
    lastTouch_ = now_;
    const bool upset = memory_.sulking;
    if (upset && what != Ask::Console && what != Ask::Hug && what != Ask::Hello && what != Ask::Scold && what != Ask::Praise && what != Ask::Study && (what < Ask::Inspect || what > Ask::Wipe)) {
        actStart_ = now_;
        return say(Say::Sulking);
    }
    switch (what) {
        case Ask::Hug:
            memory_.sulking = false;
            feel(0.35f, -0.8f);
            now({{Act::Hug, 3.4f, 0, upset ? Say::Forgiven : Say::Hug}});
            befriend(1.5f), advance(Goal::Hug);
            if (upset) advance(Goal::MakeUp);
            break;
        case Ask::Compliment:
            feel(0.3f, -0.2f);
            now({{Act::Shy, 3, 1, Say::Compliment}, {Act::Happy, 1.8f}});
            befriend(1), advance(Goal::Compliment);
            break;
        case Ask::Console:
            memory_.sulking = false;
            memory_.spirits = std::max(memory_.spirits, 0.1f);
            feel(0.2f, -1);
            now({{Act::Petted, 2.6f, 0, upset ? Say::Forgiven : Say::Consoled}});
            befriend(1);
            if (upset) advance(Goal::MakeUp);
            break;
        case Ask::Scold:
            memory_.sulking = false;
            feel(-0.65f, -0.2f);
            befriend(-1);
            if (nature_ == Nature::Drama) now({{Act::Faint, 4, 0, Say::Faint}, {Act::Scolded, 4}});
            else now({{Act::Scolded, 4.5f, 0, Say::Scolded}});
            break;
        case Ask::Ball: now({{Act::Ball, 10, 0, Say::Play}}), feel(0.2f), befriend(1), advance(Goal::Ball); break;
        case Ask::Dance: now({{Act::Dance, 7, 0, Say::Dance}}), feel(0.2f), befriend(1), advance(Goal::Dance); break;
        case Ask::Juggle: now({{Act::Juggle, 9}}), feel(0.1f), befriend(1), advance(Goal::Juggle); break;
        case Ask::Read: now({{Act::Read, 30}}), advance(Goal::Read); break;
        case Ask::Draw: now({{Act::Draw, 12}, {Act::Show, 3, 2, Say::Drawing}}), befriend(1), advance(Goal::Draw); break;
        case Ask::HighFive: now({{Act::HighFive, 6, 0, Say::HighFive}, {Act::Refuse, 1.8f, 0, Say::HighFiveMissed}}); break;
        case Ask::Flip: now({{Act::Flip, 1.3f, 0, Say::Flip}, {Act::Cheer, 1.4f}}), befriend(1), advance(Goal::Flip); break;
        case Ask::Nap: now({{Act::Yawn, 2.2f}, {Act::Bed, 120}, {Act::WakeUp, 2.6f, 0, Say::WakeUp}}), advance(Goal::Nap); break;
        case Ask::Wake:
            if (asleep()) now({{Act::WakeUp, 2.6f, 0, Say::WakeUp}});
            break;
        case Ask::Blanket:
            if (pose_.blanket > 0.4f) blanketGone(), pull_ = 0;
            break;
        case Ask::Hello: now({{Act::Wave, 2.2f, 0, Say::Hello}}); break;
        case Ask::Music: now({concert(Say::Concert), {Act::Happy, 1.8f, 0, Say::Applause}}), feel(0.2f), befriend(1); break;
        case Ask::Climb:
            if (aloft_) return now({{Act::Glide, 1e9f}});
            plan_.clear();
            if (!climbNear(Say::Climb) && !climbScreen(Say::Climb)) return now({{Act::Look, 3.2f, 0, Say::NoWindow}});
            befriend(1);
            return next();
        case Ask::Study:
            // Même fâché, il s'y met avec nous.
            memory_.sulking = false;
            now({study(Say::Study)});
            break;
        case Ask::Praise:
            // Même fâché, il ne rate pas la fin du travail.
            memory_.sulking = false;
            now({{Act::Cheer, 2.4f, 0, Say::StudyDone}, {Act::Stretch, 2.4f}}), feel(0.3f, -0.6f), befriend(2);
            break;
        case Ask::Unwrap:
            if (world_.gifts >= kSurpriseGifts) return indulge(Habit::Surprise);
            return;
        case Ask::Inspect: return now({habitual(Habit::Inspect)});
        case Ask::Tidy: return now({habitual(Habit::Conduct)});
        case Ask::Hush: return now({habitual(Habit::Hush)});
        case Ask::Wipe: return now({habitual(Habit::Wipe)});
        case Ask::Bubbles: case Ask::Moonwalk: case Ask::Magic: case Ask::Spin: case Ask::Float: case Ask::Jig:
            if (!unlocked(what)) return;
            now({trick(what), {Act::Happy, 1.8f}}), feel(0.2f), befriend(1), advance(Goal::Rare);
            break;
        default: break;
    }
    goHome();
}

void Brain::perform(Instrument instrument) {
    memory_.instrument = int(instrument);
    ask(Ask::Music);
    if (act_.act == Act::Music && int(instrument) == memory_.missionDay % kInstruments) advance(Goal::Concert);
}

void Brain::zoomed(float ratio) {
    x_ *= ratio, lastX_ *= ratio, from_ *= ratio, height_ *= ratio, startY_ *= ratio, middle_ *= ratio;
    ledge_.left *= ratio, ledge_.right *= ratio, ledge_.from *= ratio, ledge_.to *= ratio, ledge_.height *= ratio, ledge_.foot *= ratio;
    if (act_.act == Act::Walk || act_.act == Act::Run) act_.to *= ratio;
    for (Step& step : plan_)
        if (step.act == Act::Walk || step.act == Act::Run) step.to *= ratio;
}

void Brain::leave() {
    if (act_.act != Act::Bye) now({{Act::Bye, 2.6f, 0, Say::Bye}});
}

// ————— Le temps passe —————

void Brain::update(const World& world) {
    const float home = world_.home;
    const bool keepHome = moved_;
    world_ = world;
    if (keepHome) world_.home = home;  // pas encore transmis à l'extérieur
    step_ = std::clamp(float(world.now - now_), 0.f, 0.1f);
    const float elapsed = std::clamp(float(world.now - now_), 0.f, 3600.f);
    const bool jumped = world.now - now_ > 5;  // l'ordinateur sortait de veille
    now_ = world.now;
    if (gone_ || !started_) return;
    if (jumped) actStart_ = now_, lastTouch_ = now_;

    // Les humeurs s'usent en quelques minutes.
    memory_.anger = std::max(0.f, memory_.anger - step_ / 240);
    memory_.spirits *= 1 - step_ / (memory_.spirits < 0 ? 400.f : 1200.f);
    if (memory_.sulking && now_ - sulkSince_ > 600) memory_.sulking = false;
    if (memory_.sulking && memory_.anger < 0.5f) memory_.anger = 0.5f;

    if (world_.missions && memory_.missionDay != dateOf(world_)) newMissions();
    countMinutes(elapsed);
    dress();
    rideWindow();
    watchWorld();
    together();

    float t = float(now_ - actStart_);
    const bool travelling = act_.act == Act::Walk || act_.act == Act::Run;
    if (travelling) {
        const bool eager = !plan_.empty() && (plan_[0].act == Act::Climb || plan_[0].act == Act::Leap);
        // On déplace la fenêtre qu'il voulait escalader : il la suit.
        if (eager && plan_[0].act == Act::Climb)
            for (const Ledge& ledge : world_.ledges)
                if (ledge.id == target_) act_.to = std::clamp(footOf(ledge, plan_[0].to), world_.left + 30, world_.right - 30);
        const float run = std::max(900.f, std::fabs(act_.to - from_) / 1.2f);
        const float stroll = nature_ == Nature::Lively ? 62.f : nature_ == Nature::Lazy ? 34.f : 48.f;
        // Parti de loin, il trotte : rentrer ne prend jamais plus d'une dizaine de secondes.
        const float walk = eager || stage_ == Note::Coming ? std::max(stroll * 1.5f, std::min(330.f, std::fabs(act_.to - from_) / 3)) : roaming_ ? stroll : std::max(stroll, std::min(260.f, std::fabs(act_.to - from_) / 6));
        const float left = act_.to - x_;
        // Il accélère en partant et ralentit avant d'arriver.
        if (act_.act == Act::Run) pace_ = run * ease(t, -0.05f, 0.35f);
        else pace_ += (std::min(walk, std::fabs(left) * 4 + 9) - pace_) * (1 - std::exp(-step_ * 7));
        const float pace = std::min(std::fabs(left), pace_ * step_);
        x_ += left < 0 ? -pace : pace;
        // Le pied posé recule aussi vite que le corps avance : il ne glisse pas.
        gait_ += pace / (act_.act == Act::Run ? 60.f : strideOf(pace_));
        if (std::fabs(act_.to - x_) < 0.5f) x_ = act_.to, pace_ = 0, next();
    } else if (std::fabs(pace_) > 1 && act_.act != Act::Held && act_.act != Act::Air && act_.act != Act::PopUp) {
        // Interrompu en marchant, il finit son élan au lieu de s'arrêter net.
        x_ += facing_ * pace_ * step_;
        pace_ *= std::exp(-step_ * 12);
    }
    t = float(now_ - actStart_);  // arrivé, il commence peut-être déjà autre chose
    if (act_.act == Act::Held) {
        // Il pend à la souris, avec un peu de retard.
        const float k = 1 - std::exp(-step_ * 22), px = x_, ph = height_;
        x_ += (cursorX_ - gripX_ - x_) * k;
        height_ += (std::max(0.f, gripY_ - cursorY_) - height_) * k;
        if (step_ > 0) {
            const float s = 1 - std::exp(-step_ * 16);
            speedX_ += ((x_ - px) / step_ - speedX_) * s, speedY_ += ((height_ - ph) / step_ - speedY_) * s;
        }
    } else if (act_.act == Act::Air) {
        speedY_ -= kGravity * step_;
        x_ += speedX_ * step_, height_ += speedY_ * step_;
        spin_ += speedX_ * step_ * 0.006f;
        // Une fenêtre sur son chemin : il atterrit dessus.
        const Ledge* under = nullptr;
        for (const Ledge& ledge : world_.ledges)
            if (speedY_ < 0 && x_ > ledge.left + 2 && x_ < ledge.right - 2 && ledge.height <= height_ - speedY_ * step_ + 1 && ledge.height >= height_ && (!under || ledge.height > under->height))
                under = &ledge;
        const float floor = under ? under->height : 0;
        const float wall = 38;
        if ((x_ < world_.left + wall && speedX_ < 0) || (x_ > world_.right - wall && speedX_ > 0)) {
            x_ = std::clamp(x_, world_.left + wall, world_.right - wall);
            impact_ = std::max(impact_, std::fabs(speedX_));
            speedX_ *= -0.55f;
        }
        if (height_ <= floor && speedY_ < 0) {
            height_ = floor;
            impact_ = std::max(impact_, -speedY_);
            if (-speedY_ > 260 && bounces_ < 4) {
                ++bounces_;
                speedY_ *= -0.45f, speedX_ *= 0.65f;
            } else {
                spin_ = 0;
                if (under) perch_ = under->id, aloft_ = true, ledge_ = *under, downAt_ = now_ + between(120, 240);
                land(-speedY_);
            }
        }
    } else if (act_.act == Act::Climb) {
        // Une main après l'autre le long du bord, puis un rétablissement.
        const float top = ledge_.height, wall = footOf(ledge_, side_);
        if (t < launch_) {
            const float k = clamp01((t - 0.35f) / (launch_ - 0.35f));
            height_ = (ledge_.foot + 45) * k + 130 * k * (1 - k);
            x_ += (wall - x_) * (1 - std::exp(-step_ * 12));
        } else if (height_ < top - kReach && mantle_ == 0) {
            height_ = std::min(top - kReach, height_ + std::max(230.f, top / 5) * ease(t - launch_, 0, 0.5f) * step_);
            x_ += (wall - x_) * (1 - std::exp(-step_ * 12));
        } else if (perch_ == kScreen || ledge_.roof) {
            if (mantle_ == 0) say(Say::OnTop);
            mantle_ += step_ / 3.6f;
            if (mantle_ >= 1) now({{Act::Glide, 1e9f}}), advance(Goal::Climb);
        } else if (side_ < 0) {
            // À droite, il y a les boutons de la fenêtre : il saute par-dessus.
            const Ledge* seat = &ledge_;
            for (const Ledge& ledge : world_.ledges)
                if (ledge.id == perch_ && ledge.right > seat->right) seat = &ledge;
            const float landing = roomOn(*seat, std::max((seat->left + seat->right) / 2, seat->right - between(45, 110)));
            plan_.insert(plan_.begin(), {Act::Leap, 1e9f, landing - seat->from});
            next();
        } else {
            mantle_ = std::min(1.f, mantle_ + step_ / 0.8f);
            height_ = top - kReach * (1 - ease(mantle_, 0, 0.75f));
            x_ = wall + (kWall + 30) * ease(mantle_, 0.35f, 1);
            if (mantle_ >= 1) reachTop();
        }
    } else if (act_.act == Act::Leap) {
        const float rise = ledge_.height - startY_, k = clamp01((t - 0.35f) / (0.5f + std::fabs(rise) / 1500));
        x_ = from_ + (ledge_.from + act_.to - from_) * k;
        height_ = startY_ + rise * k + (std::max(rise, 0.f) + 180) * k * (1 - k);
        if (k >= 1) reachTop();
    } else if (act_.act == Act::Glide) {
        // Un petit saut, le parapluie s'ouvre, et il descend en se balançant.
        height_ += (t < 0.25f ? 90.f : -std::max(125.f, startY_ / 6) * ease(t, 0.25f, 0.9f)) * step_;
        x_ += (std::clamp(world_.home - x_, -60.f, 60.f) + std::cos(t * 2.4f) * 34) * ease(t, 0.3f, 1.2f) * step_;
        if (height_ <= 0) height_ = 0, next();
    } else if (act_.act == Act::Moonwalk && t < act_.seconds) {
        // Il glisse en arrière, se retourne, et revient en arrière lui aussi.
        const float half = act_.seconds / 2, k = t < half ? ease(t, 0.5f, half - 0.3f) : 1 - ease(t, half + 0.3f, act_.seconds - 0.4f);
        const float way = from_ - world_.left > 200 ? -1.f : 1.f;
        facing_ = t < half ? -way : way;
        const float there = from_ + way * 105 * k;
        gait_ += std::fabs(there - x_) / 15;
        if (step_ > 0) gliding_ = (there - x_) / step_;
        x_ = there;
    } else if (!travelling && t >= act_.seconds) {
        if (act_.act == Act::Bye) {
            gone_ = true;
            return;
        }
        next();
    }
    if (act_.act != Act::Air) spin_ = 0;
    if (act_.act != Act::Run && act_.act != Act::Held) x_ = std::clamp(x_, world_.left + 30, std::max(world_.left + 30, world_.right - 30));
    if (act_.act != Act::Held && act_.act != Act::Air && act_.act != Act::Bye && !climbing()) height_ = aloft_ ? ledge_.height : 0;

    if (act_.act == Act::Music) {
        // Il y a déjà de la musique : il joue au même rythme, une noire par temps.
        float rate = 1;
        if (world_.music) rate = 0.4f / world_.tempo * (1 + 0.8f * float(std::remainder(world_.beat - double(songTime_) / 0.4, 1.0)));
        songTime_ += step_ * rate;
        act_.seconds += step_ * (1 - rate);
    }

    // La couverture sur les épaules : les soirs froids, tant qu'on la lui laisse.
    const bool wants = cold() && night() && !roaming_ && seated(act_.act) && act_.act != Act::Startle && act_.act != Act::Annoyed && act_.act != Act::Shiver &&
                       act_.act != Act::Sulk && act_.act != Act::Music && act_.act != Act::Groove && act_.act != Act::Work && act_.act != Act::Cling && act_.act != Act::Bubbles && act_.act != Act::Magic && act_.act != Act::Float && act_.act != Act::Habit && stage_ == Note::Quiet && !(blanketOff_ > 0 && now_ - blanketOff_ < 12) && now_ - born_ > 8;
    cosy_ += ((wants ? 1.f : 0.f) - cosy_) * (1 - std::exp(-step_ * 4));

    // Vitesse lissée : ce qui pend traîne derrière.
    if (step_ > 0) sway_ += (std::clamp(-(x_ - lastX_) / step_ * 0.045f, -26.f, 26.f) - sway_) * (1 - std::exp(-step_ * 9));
    lastX_ = x_;

    if (const auto mine = habit(); mine && !told_) {
        const Custom& custom = customOf(*mine);
        if (float(now_ - actStart_) >= (custom.at < 0 ? act_.seconds + custom.at : custom.at)) {
            told_ = true;
            if (now_ - lastTalk_ > 40) say(custom.say, *mine >= Habit::Wish ? 1.f : 0.5f);
        }
    }

    Pose target = play(float(now_ - actStart_));
    breathe(target, time());
    blend_ = std::min(1.f, blend_ + step_ / blendFor_);
    if (hop_ && blend_ < 1) {
        target.y -= std::sin(blend_ * kPi) * 16;
        target.squash *= 1 + 0.12f * std::sin(blend_ * kPi * 2);
    }
    // Ce qu'il tient rapetisse avant d'être remplacé par autre chose.
    const Hold wanted = target.hold;
    if (wanted != pose_.hold) {
        if (pose_.grip < 0.15f || nothing(pose_.hold)) pose_.hold = wanted, pose_.mirror = target.mirror, pose_.prop = target.prop, speed_.prop = 0, pose_.grip = 0, speed_.grip = 0;
        else target.grip = 0;
    }
    const Hold held = pose_.hold;
    const bool flying = act_.act == Act::Air || act_.act == Act::Held || act_.act == Act::Flip;
    const float firm = flying ? 60.f : act_.act == Act::Run || act_.act == Act::PopUp ? 55.f : act_.act == Act::Walk || climbing() ? 42.f : 30.f;
    const float soft = std::min(firm, 4.2f / blendFor_);
    follow(pose_, speed_, target, soft + (firm - soft) * ease(blend_, 0.3f, 1), step_);
    if (act_.act == Act::Air || act_.act == Act::Flip) pose_.lean = target.lean, pose_.x = target.x, pose_.y = target.y, speed_.lean = speed_.x = speed_.y = 0;
    pose_.mouth = target.mouth, pose_.hold = held;
    if (pull_ > 0 && pulling_ && pull_ < 1) pose_.blanket *= 1 - pull_ * 0.8f;
    walkPet();
}

// Ce qui ne s'arrête jamais : respirer, cligner des yeux, suivre la souris, l'humeur sur le visage.
void Brain::breathe(Pose& p, float t) {
    const Act a = act_.act;
    p.sway += sway_ * (a == Act::Air || a == Act::Spin ? 0.3f : 1.f) + wave(t, 1.1f) * 0.7f;
    if (a == Act::Held || a == Act::Air) return;
    const float breath = wave(t, asleep() ? 1.5f : 2.1f);
    p.torso *= 1 + breath * 0.016f;
    p.headY -= breath * 0.5f;

    if (now_ > nextBlink_ + 0.17) nextBlink_ = now_ + (chance(0.2f) ? 0.12 : double(between(1.8f, 5.5f)));
    else if (now_ > nextBlink_) p.open = std::min(p.open, 0.05f);

    // Le regard suit la souris, et la tête s'y met si elle est loin sur le côté.
    const bool follows = world_.cursor && !asleep() && (seated(a) || a == Act::Stand || a == Act::HighFive) && a != Act::Read && a != Act::Draw && a != Act::Juggle &&
                         a != Act::Sulk && a != Act::Music && a != Act::Groove && a != Act::Cling && a != Act::Cuddle && a != Act::Bubbles && a != Act::Magic && a != Act::Float && a != Act::Habit && a != Act::Duo && a != Act::Beckon && (a != Act::Work || act_.to == float(App::Call)) && a != Act::Look && a != Act::Butterfly && a != Act::Scolded && a != Act::Shy;
    const float k = 1 - std::exp(-step_ * 9);
    float gx = 0, gy = 0, gt = 0;
    if (follows) {
        const float dx = world_.cursorX - x_, dy = world_.cursorY + height_ - (p.hip - 58), far = std::hypot(dx, dy);
        if (far > 20) {
            gx = dx / (far + 60), gy = dy / (far + 60);
            gt = std::clamp(dx / 700, -1.f, 1.f) * 0.5f;
        }
    }
    gazeX_ += (gx - gazeX_) * k, gazeY_ += (gy - gazeY_) * k, gazeTurn_ += (gt - gazeTurn_) * k * 0.6f;
    p.lookX = std::clamp(p.lookX + gazeX_, -1.f, 1.f), p.lookY = std::clamp(p.lookY + gazeY_, -1.f, 1.f);
    p.turn = std::clamp(p.turn + gazeTurn_, -1.f, 1.f);

    // L'humeur reste sur le visage, même quand il fait autre chose.
    if (p.brow == 0 && p.joy == 0 && !asleep()) {
        const Mood m = mood();
        if (m == Mood::Angry) p.brow = 0.45f, p.mouth = p.mouth == Mouth::Smile ? Mouth::Flat : p.mouth;
        if (m == Mood::Sad) p.brow = -0.55f, p.mouth = p.mouth == Mouth::Smile ? Mouth::Sad : p.mouth;
        if (m == Mood::Happy) p.blush = std::max(p.blush, 0.3f);
    }
    if (a != Act::Bed) p.blanket = std::max(p.blanket, cosy_);
    if (!roaming_ && world_.seasonal && a != Act::Run && a != Act::PopUp) {
        if (world_.sky == Sky::Snow) p.fx[FxSnow] = 1;
        if (world_.sky == Sky::Rain) p.fx[FxRain] = 0.9f;
        if (cold() && world_.celsius < 0 && !asleep()) p.fx[FxBreath] = std::max(p.fx[FxBreath], 0.7f);
    }
}

// Il joue de son instrument.
void musicPose(Pose& p, const Brain::Song& piece, float t, float life) {
    const float on = std::min(ease(t, 0, 0.3f), 1 - ease(t, life - 0.3f, life));
    // Ses mains suivent les notes : la musique et les gestes vont ensemble, avec ou sans le son.
    const Beat beat = beatAt(piece.instrument, piece.tune, piece.since + 0.05f);  // le geste part juste avant la note
    const bool note = beat.index >= 0;
    const float hit = note ? std::exp(-beat.since * 9) : 0.f, way = beat.index % 2 ? 1.f : -1.f, height = beat.height;
    const float swing = wave(piece.since, kPi / 0.8f) * on;  // une mesure à droite, une mesure à gauche
    p.hold = t > life - 0.45f ? Hold::Nothing : Hold(int(Hold::Guitar) + int(piece.instrument));
    p.fx[FxNotes] = ease(t, kSettle, kSettle + 0.5f) * ease(life - t, 0.2f, 0.7f);
    p.tilt = swing * 0.07f, p.headX = swing * 1.4f, p.headY = hit * 1.2f, p.mouth = Mouth::Happy;
    p.joy = note && beat.length > 0.5f ? ease(beat.since, 0.1f, 0.3f) : 0.f;
    p.feet[1].y -= std::max(0.f, wave(piece.since, kPi / 0.4f)) * 4 * on;
    p.lookY = 0.5f;
    switch (piece.instrument) {
        case Instrument::Guitar:
            p.hands[0] = {-10 + way * 1.5f, 18 + way * (note ? 6.f : 0.f)}, p.hands[1] = {31 - height * 18, 2 + height * 10};
            p.lookX = 0.5f;
            break;
        case Instrument::Piano: {
            const int hand = height > 0.4f;
            p.hands[0] = {-16, 15}, p.hands[1] = {16, 15};
            if (note) p.hands[hand] = {-25 + height * 50, 13 + hit * 8};
            p.lookX = height * 1.4f - 0.7f, p.lookY = 0.8f;
            break;
        }
        case Instrument::Drum: {
            const int hand = height > 0.5f;
            p.hands[0] = {-15, 5}, p.hands[1] = {15, 5};
            if (note) p.hands[hand].y += hit * 11, p.hands[1 - hand].y -= 4 * hit;
            p.y = -hit * 1.5f, p.tilt *= 1.5f;
            break;
        }
        case Instrument::Flute:
            p.hands[0] = {12, -6 - (beat.index % 3 == 0 ? hit * 3 : 0)}, p.hands[1] = {31, -5 - (beat.index % 3 == 1 ? hit * 3 : 0)};
            p.turn = 0.3f, p.tilt = swing * 0.05f, p.headX = 0, p.headY = 0, p.mouth = Mouth::Oh, p.lookX = 0.5f;
            break;
        case Instrument::Violin: {
            // L'archet tire, puis pousse, tout le long de la note.
            const float stroke = note ? (ease(beat.since, 0, beat.length) * 2 - 1) * way : 0;
            const float along = 22 + stroke * 9;
            p.hands[0] = {17 - along * 0.8f, -3 + along * 0.6f}, p.hands[1] = {42 - height * 5, -3};
            p.tilt = 0.13f + swing * 0.03f, p.headX = 2, p.turn = 0.2f, p.mouth = Mouth::Smile;
            break;
        }
        default:
            p.hands[0] = {14, -4 - (beat.index % 2 ? hit * 3 : 0)}, p.hands[1] = {26, -7 - (beat.index % 2 ? 0 : hit * 3)};
            p.turn = 0.3f, p.headX = 0, p.headY = 0, p.puff = note ? 0.9f : 0.3f, p.mouth = Mouth::Oh, p.lean = -0.03f - hit * 0.02f;
            break;
    }
    for (int i = 0; i < 2; ++i) {
        const Pt rest = sitting().hands[i];
        p.hands[i] = {rest.x + (p.hands[i].x - rest.x) * on, rest.y + (p.hands[i].y - rest.y) * on};
    }
}

// Une pose pour chaque geste, `t` secondes après son début.
Pose Brain::play(float t) {
    const Act a = act_.act;
    Pose p = seated(a) ? sitting() : standing();
    const float life = act_.seconds;
    const float in = ease(t, 0, 0.3f), out = 1 - ease(t, life - 0.3f, life), on = std::min(in, out);
    p.hold = Hold::Own;
    switch (a) {
        case Act::Sit: {
            p.feet[0].y += wave(t, 1.3f) * 0.8f, p.feet[1].y -= wave(t, 1.3f) * 0.8f;
            break;
        }
        case Act::Swing: {
            // Il balance les jambes.
            for (int i = 0; i < 2; ++i) {
                const float s = std::sin(t * 4.6f + float(i) * kPi) * on;
                p.feet[i].y -= std::max(0.f, s) * 7;
                p.feet[i].x += s * 2.4f;
            }
            p.tilt = wave(t, 2.3f) * 0.05f * on;
            p.hands[0].x -= 4 * on, p.hands[1].x += 4 * on;
            p.hold = Hold::Nothing;
            break;
        }
        case Act::Look: {
            const float side = pulse(t, 0.1f, 0.5f, 1.2f, 1.6f) * -1 + pulse(t, 1.6f, 2, 2.7f, 3.1f);
            p.turn = side * 0.75f, p.lookX = side, p.tilt = side * 0.05f;
            break;
        }
        case Act::Yawn: {
            const float k = pulse(t, 0.1f, 0.7f, 1.5f, 2.1f);
            p.hands[1] = {19 - 11 * k, 22 - 32 * k}, p.hands[0] = {-17 - 10 * k, 22 - 34 * k};
            p.headY = -3 * k, p.tilt = -0.08f * k, p.torso = 1 + 0.07f * k;
            p.open = 1 - k;
            p.mouth = k > 0.35f ? Mouth::Yawn : Mouth::Smile;
            p.hold = Hold::Nothing;
            if (t > 1.5f) p.fx[FxTears] = 0;
            break;
        }
        case Act::Hum: {
            p.tilt = wave(t, 4.2f) * 0.11f * on, p.headX = wave(t, 4.2f) * 1.6f * on;
            p.joy = on, p.fx[FxNotes] = on;
            p.feet[0].y -= std::max(0.f, wave(t, 8.4f)) * 4 * on;
            break;
        }
        case Act::Wave: {
            const float k = on;
            p.hands[1] = {19 + 17 * k + wave(t, 13) * 5 * k, 22 - 42 * k};
            p.tilt = 0.09f * k, p.mouth = Mouth::Happy, p.hold = Hold::Nothing;
            p.blush = nature_ == Nature::Shy ? 0.8f : 0;
            break;
        }
        case Act::Annoyed: {
            const float shake = std::exp(-t * 2.4f) * wave(t, 42);
            p.brow = on, p.puff = on, p.mouth = Mouth::Grump, p.fx[FxAnger] = on, p.x = shake * 3;
            p.squash = 1 + 0.12f * std::exp(-t * 9) * std::cos(t * 30);
            p.hands[0] = {-13, 15}, p.hands[1] = {13, 15}, p.hold = Hold::Nothing;
            p.feet[0].y -= std::max(0.f, wave(t, 16)) * 5 * on, p.feet[1].y -= std::max(0.f, -wave(t, 16)) * 5 * on;
            if (nature_ == Nature::Lazy) p.open = 0.45f;
            break;
        }
        case Act::Sulk: {
            // Bras croisés, il regarde ailleurs.
            const float away = world_.cursor && world_.cursorX > x_ ? -1.f : 1.f;
            p.turn = away * 0.85f, p.brow = 0.8f, p.puff = 0.9f, p.mouth = Mouth::Grump;
            p.hands[0] = {8, 13}, p.hands[1] = {-8, 15}, p.hold = Hold::Nothing;
            p.open = 0.5f, p.headY = 1.5f, p.fx[FxAnger] = pulse(std::fmod(t, 4), 0.2f, 0.5f, 1.6f, 2);
            break;
        }
        case Act::Petted: {
            p.joy = on, p.blush = on, p.mouth = Mouth::Happy, p.fx[FxHearts] = on;
            p.tilt = wave(t, 6) * 0.07f * on, p.headX = wave(t, 6) * 2 * on, p.headY = 2;
            for (int i = 0; i < 2; ++i) p.feet[i].y -= std::max(0.f, std::sin(t * 9 + float(i) * kPi)) * 5 * on;
            break;
        }
        case Act::Hug: {
            const float squeeze = ease(t, 0.5f, 0.9f);
            p.hands[0] = {-28 + 24 * squeeze, 4 + 8 * squeeze}, p.hands[1] = {28 - 24 * squeeze, 4 + 10 * squeeze};
            p.joy = on, p.blush = on, p.mouth = Mouth::Happy, p.fx[FxHearts] = squeeze * out, p.hold = Hold::Nothing;
            p.squash = 1 - 0.05f * squeeze * (1 + wave(t, 5)) * out, p.tilt = 0.1f * wave(t, 2.6f) * out;
            break;
        }
        case Act::Shy: {
            // Il se cache derrière ses mains ; il jette un œil entre ses doigts.
            const float peek = act_.to > 0 ? 1 : pulse(t, life * 0.55f, life * 0.62f, life * 0.85f, life * 0.95f);
            p.blush = on, p.brow = -0.3f * on, p.mouth = Mouth::Wavy, p.hold = Hold::Nothing;
            p.hands[0] = {-11 - 4 * peek, -22 + 12 * peek + 20 * (1 - on)}, p.hands[1] = {11 + 4 * peek, -22 + 12 * peek + 20 * (1 - on)};
            p.headY = 3 * on, p.tilt = 0.08f * on, p.lookX = 0.7f * on, p.lookY = 0.5f * on;
            for (int i = 0; i < 2; ++i) p.feet[i].x *= 1 - 0.35f * on;
            break;
        }
        case Act::Sad:
        case Act::Scolded: {
            p.brow = -on, p.mouth = Mouth::Sad, p.headY = 4 * on, p.tilt = 0.06f * wave(t, 1.3f) * on, p.lookY = 0.8f * on;
            p.torso = 1 - 0.07f * on, p.fx[FxCloud] = a == Act::Sad ? on : 0;
            p.fx[FxTears] = a == Act::Scolded || nature_ == Nature::Drama ? pulse(t, 0.8f, 1.2f, life - 1, life - 0.5f) : 0;
            p.hands[0] = {-10, 21}, p.hands[1] = {10, 21}, p.hold = Hold::Nothing;
            break;
        }
        case Act::Happy:
        case Act::Relief: {
            const float bounce = std::fabs(wave(t, 8)) * on;
            p.joy = on, p.mouth = Mouth::Happy, p.y = -bounce * 5, p.hold = Hold::Nothing;
            p.hands[0] = {-17 - 8 * on, 22 - 34 * on + bounce * 4}, p.hands[1] = {17 + 8 * on, 22 - 34 * on + bounce * 4};
            p.fx[act_.to > 0 ? FxHearts : a == Act::Relief ? FxBolt : FxSparkle] = on;
            break;
        }
        case Act::Cheer: {
            const float cycle = std::fmod(t, 0.6f) / 0.6f, jump = std::sin(cycle * kPi);
            p.y = -jump * 20 * out, p.squash = 1 + 0.1f * (jump - 0.5f), p.joy = on, p.mouth = Mouth::Happy, p.hold = Hold::Nothing;
            p.hands[0] = {-25, -16}, p.hands[1] = {25, -16}, p.fx[FxSparkle] = on, p.fx[FxHearts] = on;
            p.feet[0].x -= jump * 4, p.feet[1].x += jump * 4;
            break;
        }
        case Act::Eat: {
            const Hold food[] = {Hold::Cookie, Hold::Mug, Hold::Apple, Hold::Melon, Hold::IceCream, Hold::Candy};
            const float bite = std::fabs(wave(t, 5)) * on;
            p.hold = t < life - 0.5f ? food[std::clamp(int(act_.to), 0, 5)] : Hold::Nothing;
            p.hands[1] = {17 - 5 * on, 22 - 28 * on + bite * 3}, p.hands[0] = {-14, 18};
            p.mouth = wave(t, 11) > 0 ? Mouth::Chew : Mouth::Smile, p.fx[FxCrumbs] = pulse(t, 0.4f, 0.7f, life - 0.7f, life - 0.3f);
            p.joy = pulse(t, 1, 1.4f, life - 1, life - 0.5f), p.puff = 0.25f * on;
            break;
        }
        case Act::Drink: {
            const float sip = pulse(std::fmod(t, 3), 0.5f, 0.9f, 1.8f, 2.2f) * on;
            p.hold = Hold::Mug, p.hands[1] = {15 - 5 * sip, 17 - 21 * sip}, p.hands[0] = {-10 + 6 * sip, 17 - 20 * sip};
            p.open = 1 - 0.9f * sip, p.mouth = sip > 0.4f ? Mouth::Oh : Mouth::Smile, p.tilt = -0.07f * sip, p.fx[FxBreath] = on * (1 - sip);
            break;
        }
        case Act::Refuse: {
            p.mouth = act_.to > 0 ? Mouth::Tongue : Mouth::Wavy, p.brow = -0.3f * on, p.tilt = wave(t, 9) * 0.09f * on;
            p.hands[0] = {-7, 20}, p.hands[1] = {7, 20}, p.fx[FxSweat] = on, p.hold = Hold::Nothing;
            break;
        }
        case Act::Read: {
            p.hold = Hold::Book, p.hands[0] = {-14, 15}, p.hands[1] = {14, 15}, p.headY = 2;
            p.lookY = 0.85f, p.lookX = std::fmod(t, 2.2f) / 1.1f - 1;
            if (std::fmod(t, 9) > 8.4f) p.hands[1] = {4, 9};  // il tourne la page
            break;
        }
        case Act::Draw: {
            p.hold = Hold::Pad, p.hands[0] = {-15, 16}, p.hands[1] = {9 + wave(t, 7) * 6, 14 + wave(t, 11) * 3};
            p.headY = 2, p.lookY = 0.8f, p.lookX = wave(t, 7) * 0.4f, p.tilt = 0.07f;
            p.mouth = Mouth::Tongue;
            break;
        }
        case Act::Juggle: {
            p.hold = Hold::Juggle, p.lookY = -0.7f, p.lookX = wave(t, 5.6f) * 0.6f, p.mouth = Mouth::Oh;
            p.hands[0] = {-22, 6 + wave(t, 11) * 5}, p.hands[1] = {22, 6 - wave(t, 11) * 5};
            p.headY = -1;
            break;
        }
        case Act::Music: musicPose(p, song(), t, life); break;
        case Act::Groove: {
            // La tête sur chaque temps, les épaules un temps sur deux.
            const float b = beatIn(0.1f), part = b - std::floor(b), hit = std::exp(-part * world_.tempo * 10), side = std::sin(b * kPi + kPi / 2);
            const bool high = std::fmod(b, 16) >= 8;  // une phrase les mains en bas, une phrase les mains en l'air
            p.headY = hit * 3.6f * on, p.tilt = side * 0.13f * on, p.headX = side * 2.6f * on, p.sway = -side * 5;
            p.hands[0] = {-22 - side * 3, (high ? -18.f : 12.f) + side * 7}, p.hands[1] = {22 - side * 3, (high ? -18.f : 12.f) - side * 7};
            p.feet[int(b) % 2].y -= std::sin(part * kPi) * 6 * on;
            p.squash = 1 - hit * 0.035f * on, p.joy = std::fmod(b, 8) >= 4 ? 1.f : 0.f;
            p.mouth = Mouth::Happy, p.fx[FxNotes] = on, p.hold = Hold::Nothing;
            break;
        }
        case Act::Work: {
            const float busy = ease(std::fmod(t, 6), 0.2f, 0.5f) * (1 - ease(std::fmod(t, 6), 4.6f, 5));  // il travaille, il réfléchit
            switch (App(int(act_.to))) {
                case App::Code:
                    p.hold = Hold::Laptop, p.headY = 2, p.lookY = 0.35f + 0.5f * busy, p.lookX = busy > 0.5f ? wave(t, 3) * 0.3f : 0.6f, p.tilt = (1 - busy) * 0.09f;
                    p.hands[0] = {-9, 17 + std::max(0.f, wave(t, 19)) * 3.5f * busy - 3.5f * busy}, p.hands[1] = {9, 17 + std::max(0.f, -wave(t, 23)) * 3.5f * busy - 3.5f * busy};
                    break;
                case App::Film: {
                    const float bite = pulse(std::fmod(t, 2.8f), 0.4f, 0.8f, 1.2f, 1.6f) * on;
                    p.hold = Hold::Popcorn, p.hands[0] = {-7, 17}, p.hands[1] = {13 - 5 * bite, 13 - 25 * bite};
                    p.turn = x_ > (world_.left + world_.right) / 2 ? -0.4f : 0.4f, p.lookX = p.turn, p.lookY = -0.5f;
                    p.mouth = std::fmod(t, 2.8f) > 1.2f && wave(t, 13) > 0 ? Mouth::Chew : Mouth::Smile;
                    p.fx[FxCrumbs] = pulse(std::fmod(t, 2.8f), 1, 1.2f, 1.5f, 1.8f);
                    if (std::fmod(t, 9) > 7.6f) p.mouth = Mouth::Oh;
                    break;
                }
                case App::Game: {
                    const float steer = wave(t, 2.1f) + 0.5f * wave(t, 3.7f);
                    p.hold = Hold::Gamepad, p.hands[0] = {-13 + wave(t, 17) * 0.8f, 16 + steer * 2}, p.hands[1] = {13 + wave(t, 21) * 0.8f, 16 - steer * 2};
                    p.lean = steer * 0.05f * on, p.tilt = steer * 0.05f, p.brow = 0.45f * on, p.mouth = Mouth::Tongue, p.lookY = -0.2f;
                    if (std::fmod(t, 8) > 6.8f) p.y = -std::fabs(wave(t, 9)) * 5 * on, p.brow = 0, p.mouth = Mouth::Happy;
                    break;
                }
                case App::Draw: case App::Write:
                    p.hold = Hold::Pad, p.hands[0] = {-15, 16}, p.hands[1] = {9 + wave(t, 7) * 6 * busy, 14 + wave(t, 11) * 3 * busy};
                    p.headY = 2, p.lookY = 0.25f + 0.55f * busy, p.lookX = busy > 0.5f ? wave(t, 7) * 0.4f : -0.6f, p.tilt = 0.07f;
                    p.mouth = act_.to == float(App::Draw) ? Mouth::Tongue : Mouth::Smile;
                    break;
                default: {
                    const float hush = pulse(t, 0.1f, 0.4f, 2.4f, 2.8f);
                    p.hands[1] = {19 - 15 * hush, 23 - 36 * hush}, p.hands[0] = {-9, 21}, p.mouth = hush > 0.5f ? Mouth::Oh : Mouth::Smile, p.hold = Hold::Nothing;
                    break;
                }
            }
            break;
        }
        case Act::Climb: {
            if (t < launch_) {
                const float crouch = pulse(t, 0, 0.22f, 0.3f, 0.42f), fly = ease(t, 0.34f, 0.5f);
                p.squash = 1 - 0.22f * crouch + 0.1f * fly, p.hip = -36 + 10 * crouch, p.turn = side_ * 0.8f, p.hold = Hold::Nothing, p.mouth = Mouth::Tongue, p.lookY = -0.8f;
                p.hands[0] = {-19 + side_ * 6 * fly, 20 - 46 * fly}, p.hands[1] = {19 + side_ * 6 * fly, 20 - 46 * fly}, p.feet[0].x -= 4 * fly, p.feet[1].x += 4 * fly;
                break;
            }
            const bool screen = perch_ == kScreen, hang = screen || ledge_.roof;
            const float s = std::sin(height_ / 22), up = hang ? 0 : ease(mantle_, 0, 0.7f);
            p.turn = 0.8f, p.mouth = Mouth::Tongue, p.lookY = -0.6f, p.hold = Hold::Nothing;
            for (int i = 0; i < 2; ++i) {
                const float way = i ? s : -s;
                p.hands[i] = {27 - up * 9, -14 - way * 13 + up * 36}, p.feet[i] = {17 - up * 24 + float(i) * up * 16, -10 + way * 9 * (1 - up) + up * 10};
            }
            if (hang) {
                if (screen)
                    for (int i = 0; i < 2; ++i) p.hands[i].x += kAside - kWall - 1, p.feet[i].x += 13;
                // Une main tient le bord, l'autre en visière : tout l'écran est à ses pieds.
                const float view = pulse(mantle_, 0.02f, 0.14f, 0.84f, 0.96f);
                p.turn -= 1.4f * view, p.lookX = -view, p.lookY += 1.1f * view, p.lean = -0.2f * view, p.tilt = 0.08f * std::sin(t * 2) * view;
                p.hands[0].x += (-16 - p.hands[0].x) * view, p.hands[0].y += (-29 - p.hands[0].y) * view;
                if (view > 0.3f) p.mouth = Mouth::Happy;
                p.fx[FxSweat] = ease(t, 1, 2) * (1 - view);
            } else p.lean = 0.07f * s * (1 - up) + 0.35f * pulse(mantle_, 0.1f, 0.4f, 0.6f, 0.95f), p.hip = -36 + 8 * pulse(mantle_, 0.2f, 0.5f, 0.6f, 1), p.fx[FxSweat] = ease(t, 1, 2) * (1 - up);
            if (side_ < 0) {  // le même geste, vu dans un miroir
                std::swap(p.hands[0], p.hands[1]), std::swap(p.feet[0], p.feet[1]);
                for (int i = 0; i < 2; ++i) p.hands[i].x *= -1, p.feet[i].x *= -1;
                p.turn *= -1, p.lean *= -1, p.tilt *= -1, p.lookX *= -1;
            }
            break;
        }
        case Act::Leap: {
            const float crouch = pulse(t, 0, 0.22f, 0.3f, 0.42f), fly = ease(t, 0.34f, 0.5f);
            p.squash = 1 - 0.22f * crouch + 0.1f * fly, p.hip = -36 + 10 * crouch, p.turn = facing_ * 0.6f, p.lean = facing_ * 0.14f * fly, p.hold = Hold::Nothing;
            p.hands[0] = {-22, 20 - 42 * fly}, p.hands[1] = {22, 20 - 42 * fly}, p.mouth = fly > 0.5f ? Mouth::Happy : Mouth::Tongue, p.lookY = -0.7f;
            p.feet[0].x -= 4 * fly, p.feet[1].x += 5 * fly, p.feet[1].y -= 9 * fly;
            break;
        }
        case Act::Glide: {
            const float swing = std::cos(t * 2.4f) * ease(t, 0.3f, 1.2f);
            p.hold = Hold::Umbrella, p.hands[1] = {16, -10}, p.hands[0] = {-22, 8 + swing * 4}, p.lean = -swing * 0.13f, p.mouth = Mouth::Happy;
            p.lookY = 0.6f, p.feet[0] = {-8 - swing * 4, 1 + wave(t, 5) * 2}, p.feet[1] = {7 - swing * 5, -2 - wave(t, 5) * 2}, p.sway = swing * 8;
            break;
        }
        case Act::Cling: {
            const float pull = std::clamp((windSpeed_ + slip_) * 0.0006f, -0.3f, 0.3f);
            p.hands[0] = {-22, 29}, p.hands[1] = {22, 29}, p.lean = -pull, p.tilt = -pull * 0.6f, p.mouth = Mouth::Wavy, p.brow = -0.7f * on, p.fx[FxSweat] = on;
            p.headY = 2, p.hold = Hold::Nothing, p.feet[0].x -= pull * 24, p.feet[1].x -= pull * 24, p.sway = -pull * 60;
            break;
        }
        case Act::Bubbles: {
            // Il trempe son anneau, souffle, et regarde ses bulles monter.
            const float blow = pulse(std::fmod(t, 3), 0.3f, 0.7f, 1.7f, 2.1f) * on;
            p.hold = t < life - 0.4f ? Hold::Blower : Hold::Nothing, p.hands[1] = {20 - 5 * blow, 14 - 20 * blow}, p.hands[0] = {-15, 19};
            p.mouth = blow > 0.4f ? Mouth::Oh : Mouth::Happy, p.puff = 0.9f * blow, p.turn = 0.25f, p.lookX = 0.6f, p.lookY = -0.6f * (1 - blow);
            p.fx[FxBubbles] = on, p.tilt = -0.05f * (1 - blow);
            break;
        }
        case Act::Moonwalk: {
            // Un pied à plat qui glisse, l'autre sur la pointe ; la main au chapeau.
            const float s = std::sin(gait_ * kPi / 2);
            for (int i = 0; i < 2; ++i) {
                const float foot = i ? s : -s;
                p.feet[i] = {foot * 15, foot * facing_ < 0 ? 0.f : -3.f * std::fabs(foot)};
            }
            p.turn = facing_ * 0.85f, p.lean = facing_ * 0.13f * on, p.hip = -34, p.hold = Hold::Nothing, p.fx[FxNotes] = on;
            p.hands[facing_ > 0 ? 1 : 0] = {facing_ * 17, -24}, p.hands[facing_ > 0 ? 0 : 1] = {-facing_ * 17, 20 + s * 2}, p.headY = 2, p.mouth = Mouth::Happy, p.joy = 1;
            break;
        }
        case Act::Magic: {
            const float swirl = pulse(t, 0.4f, 0.8f, 2.2f, 2.6f), shown = ease(t, 2.5f, 2.9f) * (1 - ease(t, life - 0.5f, life - 0.1f));
            p.hold = t < 2.3f ? Hold::Wand : t < life - 0.4f ? Hold::Flower : Hold::Nothing;
            p.hands[1] = {24 + std::cos(t * 7) * 6 * swirl, 4 + std::sin(t * 7) * 8 * swirl - 8 * shown}, p.hands[0] = {-20 - 5 * shown, 14 - 20 * shown};
            p.fx[FxPuff] = pulse(t, 2.2f, 2.5f, 2.6f, 3.2f), p.fx[FxSparkle] = std::max(swirl, shown);
            p.mouth = shown > 0.4f ? Mouth::Happy : Mouth::Oh, p.joy = pulse(t, 3, 3.3f, life - 1, life - 0.6f), p.lookX = 0.6f, p.lookY = 0.2f;
            break;
        }
        case Act::Spin: {
            // Sur la tête, comme une toupie.
            const float over = pulse(t, 0.2f, 0.7f, life - 0.8f, life - 0.2f);
            spinAround(p, over * kPi, 63);
            p.y -= 20 * over, p.turn = std::sin(t * 13) * over, p.hold = Hold::Nothing, p.mouth = Mouth::Happy, p.joy = over;
            p.hands[0] = {-24, 2 + 4 * over}, p.hands[1] = {24, 2 + 4 * over};
            p.feet[0] = {-8 - 13 * over * std::cos(t * 13), -4 * over}, p.feet[1] = {8 + 13 * over * std::cos(t * 13), -4 * over};
            p.fx[FxDust] = over * 0.8f;
            break;
        }
        case Act::Jig: {
            // Accroupi, une jambe puis l'autre, les bras croisés ; puis un grand saut.
            const float leap = pulse(t, life - 1.7f, life - 1.3f, life - 1, life - 0.6f), low = pulse(t, 0.2f, 0.7f, life - 1.9f, life - 1.6f);
            const float beat = t * 6.5f, left = std::max(0.f, std::sin(beat)) * low, right = std::max(0.f, -std::sin(beat)) * low;
            p.hip = -36 + 17 * low, p.y = -std::fabs(std::sin(beat)) * 5 * low - 34 * leap, p.hold = Hold::Nothing;
            p.feet[0] = {-9 - 23 * left - 15 * leap, -9 * left - 4 * leap}, p.feet[1] = {9 + 23 * right + 15 * leap, -9 * right - 4 * leap};
            p.hands[0] = {-17 + 24 * low - 15 * leap, 22 - 10 * low - 50 * leap}, p.hands[1] = {17 - 24 * low + 15 * leap, 22 - 13 * low - 50 * leap};
            p.turn = 0.25f * std::sin(beat) * low, p.headY = 2 * std::fabs(std::sin(beat)) * low, p.mouth = Mouth::Happy, p.joy = std::max(leap, std::fmod(t, 2.4f) > 1.2f ? 1.f : 0.f);
            p.fx[FxNotes] = low, p.fx[FxSparkle] = leap;
            break;
        }
        case Act::Float: {
            const float up = pulse(t, 0.5f, 1.8f, life - 1.3f, life - 0.3f);
            p.y = -up * (30 + wave(t, 2.2f) * 4), p.open = 1 - up, p.mouth = Mouth::Smile, p.fx[FxSparkle] = up, p.hold = Hold::Nothing;
            p.feet[0] = {-10 + 17 * up, 15 - 13 * up}, p.feet[1] = {10 - 17 * up, 15 - 12 * up};  // en tailleur
            p.hands[0] = {-17 - 8 * up, 22 - 4 * up}, p.hands[1] = {17 + 8 * up, 22 - 4 * up}, p.headY = -1.5f * up;
            break;
        }
        case Act::Ring: {
            // Le téléphone à bout de bras : il saute et il vibre jusqu'à ce qu'on réponde.
            const float beat = std::fmod(t, 1.4f), buzz = beat < 0.8f ? 1.f : 0.f;
            p.y = -std::fabs(wave(t, 9)) * 7 * buzz, p.x = wave(t, 47) * 1.6f * buzz, p.hold = Hold::Phone;
            p.hands[1] = {30 + wave(t, 41) * 2 * buzz, -18}, p.hands[0] = {-24, -6 + wave(t, 12) * 8 * buzz};
            p.mouth = Mouth::Oh, p.fx[FxSurprise] = buzz, p.brow = -0.3f, p.squash = 1 + 0.05f * wave(t, 18) * buzz;
            break;
        }
        case Act::Cuddle: {
            const float side = critter_.offset() < 0 ? -1.f : 1.f, down = on;
            p.turn = side * 0.6f * on, p.tilt = side * 0.13f * on, p.lookX = side, p.lookY = 0.7f, p.joy = pulse(t, 1, 1.4f, life - 0.8f, life - 0.4f), p.hold = Hold::Nothing;
            p.hands[side > 0 ? 1 : 0] = {side * (19 + 15 * down + wave(t, 6) * 3 * down), 22 - 5 * down - std::fabs(wave(t, 6)) * 2}, p.lean = side * 0.06f * on;
            p.mouth = Mouth::Happy, p.fx[FxHearts] = pulse(t, 1, 1.6f, life - 1, life - 0.4f) * 0.8f;
            break;
        }
        case Act::Ball: {
            const float push = std::fabs(std::sin((t) * 5.2f));
            p.hold = Hold::Ball, p.hands[1] = {27, 24 - push * 20}, p.hands[0] = {-22, 12}, p.lookX = 0.8f, p.lookY = 0.4f, p.turn = 0.4f;
            p.y = -push * 2, p.mouth = Mouth::Happy;
            break;
        }
        case Act::Battery: {
            p.hold = Hold::Battery, p.hands[0] = {-15, 15}, p.hands[1] = {15, 15}, p.brow = -0.8f * on, p.mouth = Mouth::Wavy;
            p.fx[FxSweat] = on, p.x = wave(t, 30) * 0.7f * on, p.lookY = 0.3f;
            break;
        }
        case Act::Shiver: {
            p.x = wave(t, 46) * 1.3f * on, p.hands[0] = {7, 12}, p.hands[1] = {-7, 14}, p.hold = Hold::Nothing;
            p.mouth = Mouth::Wavy, p.brow = -0.5f * on, p.torso = 1 - 0.06f * on, p.fx[FxBreath] = on, p.headY = 3 * on;
            break;
        }
        case Act::Hot: {
            p.fx[FxSweat] = on, p.mouth = Mouth::Tongue, p.open = 0.55f, p.headY = 2, p.hold = Hold::Nothing;
            p.hands[1] = {20 + wave(t, 15) * 7 * on, -4}, p.hands[0] = {-20, 23};  // il s'évente
            break;
        }
        case Act::Startle:
        case Act::Gasp: {
            const float jump = std::sin(clamp01(t / 0.32f) * kPi);
            p.y = -jump * 16, p.mouth = Mouth::Oh, p.fx[FxSurprise] = on, p.hold = Hold::Nothing;
            p.hands[0] = {-25, -4}, p.hands[1] = {25, -4}, p.squash = 1 + 0.09f * jump, p.lookX = 0;
            break;
        }
        case Act::Blanket: p.blanket = on; break;
        case Act::Nap: {
            // Assis, la tête qui tombe puis se redresse.
            const float nod = ease(std::fmod(t, 4.4f), 0.4f, 3.6f) - ease(std::fmod(t, 4.4f), 3.7f, 4);
            p.open = 0, p.mouth = Mouth::Sleep, p.headY = 2 + nod * 4, p.tilt = 0.07f + nod * 0.14f, p.headX = nod * 3, p.fx[FxZzz] = ease(t, 0.8f, 1.6f);
            p.joy = now_ - petAt_ < 3 ? 1.f : 0.f;
            p.hold = Hold::Nothing;
            break;
        }
        case Act::Bed: {
            p.lie = 1, p.blanket = 1, p.open = 0, p.mouth = Mouth::Sleep, p.hip = -14, p.headX = -36, p.headY = 18, p.tilt = -0.3f, p.torso = 0.7f;
            p.feet[0] = {34, 0}, p.feet[1] = {42, 0}, p.hands[0] = {2, 22}, p.hands[1] = {10, 24}, p.hold = Hold::Nothing;
            p.fx[FxZzz] = ease(t, 0.8f, 1.6f), p.joy = now_ - petAt_ < 3 ? 1.f : 0.f;
            // Couché, il prend plus de place : il se décale pour que le lit ne dépasse pas de l'écran.
            if (const float left = roomLeft(), right = roomRight(); right < 76) p.x = std::max(right - 76, -40.f);
            else if (left < 88) p.x = std::min(88 - left, 40.f);
            break;
        }
        case Act::WakeUp: {
            // Il s'étire au réveil, un bras après l'autre.
            const float k = pulse(t, 0.2f, 0.9f, 1.7f, 2.4f);
            p.open = t < 0.5f ? 0 : t < 1.8f ? 0.3f : 1;
            p.hands[0] = {-17 - 18 * k, 22 - 62 * k}, p.hands[1] = {17 + 17 * k, 22 - 52 * k}, p.torso = 1 + 0.16f * k, p.tilt = 0.12f * k;
            p.mouth = k > 0.4f ? Mouth::Yawn : Mouth::Smile, p.hold = Hold::Nothing;
            break;
        }
        case Act::Stretch: {
            const float k = pulse(t, 0.2f, 0.8f, 1.5f, 2.1f);
            p.hands[0] = {-19 - 15 * k, 23 - 66 * k}, p.hands[1] = {19 + 15 * k, 23 - 66 * k}, p.torso = 1 + 0.18f * k, p.lean = wave(t, 3) * 0.1f * k;
            p.open = 1 - 0.95f * k, p.mouth = k > 0.5f ? Mouth::Happy : Mouth::Smile, p.hold = Hold::Nothing;
            break;
        }
        case Act::Stand: {
            p.lean = wave(t, 0.9f) * 0.02f;
            if (std::fmod(t, 6) > 4) p.feet[1].y -= std::max(0.f, wave(t, 11)) * 4;  // il tape du pied
            break;
        }
        case Act::Dance: {
            // D'un pied sur l'autre : en l'air entre deux temps, il retombe sur chacun.
            const float beat = world_.music ? beatIn(0.05f) * kPi : t * 7, side = std::sin(beat);
            p.x = side * 6 * on, p.lean = side * 0.1f * on, p.y = -std::fabs(side) * 5 * on, p.turn = std::sin(beat / 2) * 0.5f;
            p.hands[0] = {-23, 4 + side * 17}, p.hands[1] = {23, 4 - side * 17}, p.feet[side > 0 ? 0 : 1].y -= std::fabs(side) * 7 * on;
            p.joy = std::fmod(t, 3) > 1.6f ? 1.f : 0.f, p.mouth = Mouth::Happy, p.fx[FxNotes] = on, p.hold = Hold::Nothing, p.sway = -side * 7;
            break;
        }
        case Act::HighFive: {
            p.hands[1] = {35, -20 + wave(t, 3) * 2 + ease(t, 3, life) * 10}, p.mouth = Mouth::Happy, p.tilt = 0.08f, p.hold = Hold::Nothing;
            break;
        }
        case Act::Flip: {
            const float k = clamp01((t - 0.3f) / 0.7f), crouch = pulse(t, 0, 0.2f, 0.25f, 0.35f) + pulse(t, 0.98f, 1.03f, 1.1f, 1.25f);
            spinAround(p, -facing_ * k * 2 * kPi, 62);
            p.y -= std::sin(k * kPi) * 62, p.squash = 1 - 0.18f * crouch, p.hold = Hold::Nothing;
            p.hands[0] = {-15, -6 + 24 * crouch}, p.hands[1] = {15, -6 + 24 * crouch}, p.mouth = Mouth::Happy;
            break;
        }
        case Act::Walk: {
            const float s = std::sin(gait_ * kPi / 2), stride = strideOf(pace_);
            for (int i = 0; i < 2; ++i) {
                const float ph = gait_ * kPi / 2 + float(i) * kPi;
                p.feet[i] = {std::cos(ph) * stride * -facing_, -std::max(0.f, std::sin(ph)) * 7};
                p.hands[i] = {std::cos(ph) * 15 * facing_ * (i ? 1.f : 1.f), 21 - std::fabs(std::cos(ph)) * 3};
            }
            p.turn = facing_ * 0.85f, p.y = -std::fabs(s) * 2.6f, p.lean = facing_ * 0.04f, p.tilt = s * 0.03f, p.mouth = Mouth::Smile, p.hold = Hold::Nothing;
            if (world_.seasonal && world_.sky == Sky::Rain) p.hold = Hold::Umbrella, p.hands[1] = {15, 2};
            break;
        }
        case Act::Run: {
            for (int i = 0; i < 2; ++i) {
                const float ph = gait_ * kPi / 2 + float(i) * kPi;
                p.feet[i] = {std::cos(ph) * 24 * -facing_, -3 - std::max(0.f, std::sin(ph)) * 18};
                p.hands[i] = {std::cos(ph) * 22 * facing_, 10 - std::sin(ph) * 9};
            }
            p.turn = facing_, p.lean = facing_ * 0.26f, p.y = -std::fabs(std::sin(gait_ * kPi / 2)) * 8, p.mouth = Mouth::Oh, p.brow = -0.5f;
            p.fx[FxDust] = 1, p.fx[FxSweat] = 1, p.hold = Hold::Nothing;
            break;
        }
        case Act::Show: {
            p.hands[1] = {24, -8 - std::fabs(wave(t, 5)) * 3}, p.hold = act_.to > 1.5f ? Hold::Pad : act_.to > 0.5f ? Hold::Nothing : Hold::Gem;
            if (act_.to > 1.5f) p.hands[0] = {-13, 12}, p.hands[1] = {13, 12};
            p.joy = pulse(t, 0.6f, 0.9f, life - 0.8f, life - 0.4f), p.mouth = Mouth::Happy, p.fx[FxSparkle] = on;
            if (act_.to == 1) p.turn = wave(t, 3) * 0.6f, p.hands[0] = {-20, 8}, p.hands[1] = {20, 8};
            break;
        }
        case Act::Find: {
            const float bend = pulse(t, 0.2f, 0.6f, 1, 1.4f);
            p.hip = -36 + 14 * bend, p.lean = facing_ * 0.22f * bend, p.turn = facing_ * 0.6f * bend, p.fx[FxSurprise] = pulse(t, 0, 0.15f, 0.4f, 0.6f);
            p.hands[1] = {20, 22 + 8 * bend - 30 * ease(t, 1.2f, 1.7f)}, p.hold = t > 1 ? Hold::Gem : Hold::Nothing;
            p.mouth = t > 1.2f ? Mouth::Happy : Mouth::Oh, p.fx[FxSparkle] = ease(t, 1.3f, 1.7f);
            break;
        }
        case Act::PopUp: {
            // Deux yeux au-dessus de la barre, puis hop.
            const float peek = ease(t, 0.15f, 0.5f), jump = clamp01((t - 1.25f) / 0.5f);
            sunk_ = jump <= 0 ? 150 - 74 * peek : (1 - spring(jump, 0, 1)) * 76;
            if (jump >= 1) sunk_ = 0;
            p.lookX = pulse(t, 0.5f, 0.6f, 0.8f, 0.9f) - pulse(t, 0.85f, 0.95f, 1.15f, 1.25f);
            p.turn = p.lookX * 0.5f, p.hold = Hold::Nothing;
            p.y = -std::sin(jump * kPi) * 12, p.squash = 1 + 0.08f * std::sin(jump * kPi * 2);
            if (jump > 0) p.hands[0] = {-24, -6}, p.hands[1] = {24, -6}, p.mouth = Mouth::Happy;
            break;
        }
        case Act::Faint: {
            // La main sur le front, et il s'écroule.
            const float fall = ease(t, 0.9f, 1.25f), up = ease(t, life - 0.5f, life - 0.1f), k = fall * (1 - up);
            p.hands[1] = {10, -30 + 40 * k}, p.hands[0] = {-22, 14}, p.hold = Hold::Nothing, p.brow = -0.8f;
            p.lean = -1.5f * k, p.x = 62 * k, p.y = -21 * k;
            const bool peek = t > life * 0.55f && t < life * 0.75f;  // il vérifie qu'on regarde
            p.open = t > 0.9f ? (peek ? 0.6f : 0.f) : 1.f, p.mouth = k > 0.5f ? Mouth::Tongue : Mouth::Oh, p.lookX = peek ? 0.8f : 0;
            break;
        }
        case Act::Held: {
            const float swing = std::clamp(-speedX_ * 0.0011f, -0.7f, 0.7f) + wave(t, 5) * 0.05f;
            spinAround(p, swing, 92);  // tenu par le haut du corps : ce sont les jambes qui balancent
            p.hands[0] = {-25, -15 + wave(t, 12) * 4}, p.hands[1] = {25, -15 - wave(t, 12) * 4};
            p.feet[0] = {-9 - swing * 12, 3 + wave(t, 11) * 4}, p.feet[1] = {9 - swing * 12, 3 - wave(t, 11) * 4};
            p.torso = 1.07f, p.mouth = std::hypot(speedX_, speedY_) > 900 ? Mouth::Happy : Mouth::Oh, p.brow = -0.4f, p.fx[FxSweat] = 1, p.hold = Hold::Nothing;
            break;
        }
        case Act::Air: {
            spinAround(p, spin_, 60);
            p.hands[0] = {-26, -14 + wave(t, 20) * 6}, p.hands[1] = {26, -14 - wave(t, 20) * 6}, p.feet[0] = {-13, 2}, p.feet[1] = {13, 2};
            p.mouth = Mouth::Oh, p.squash = height_ < 3 && bounces_ ? 0.82f : 1.04f, p.hold = Hold::Nothing;
            break;
        }
        case Act::Dizzy: {
            p.lean = wave(t, 4) * 0.13f * out, p.tilt = wave(t, 5) * 0.12f, p.open = 0.45f, p.mouth = Mouth::Wavy, p.fx[FxDizzy] = on;
            p.hands[0] = {-22, 12}, p.hands[1] = {12, -26}, p.lookX = wave(t, 6), p.lookY = std::cos(t * 6) * 0.8f, p.hold = Hold::Nothing;
            break;
        }
        case Act::Grumble: {
            p.brow = 0.9f * on, p.puff = 0.7f * on, p.mouth = Mouth::Grump, p.hands[0] = {-16, 14}, p.hands[1] = {16, 14}, p.hold = Hold::Nothing;
            break;
        }
        case Act::Butterfly: {
            // Il ne bouge plus d'un cheveu.
            const float here = ease(t, 0.4f, 2.6f), off = ease(t, life - 1.8f, life);
            p.bug = off > 0 || here < 1 ? 1.f : 2.f;
            p.bugX = (1 - here) * (70 - 30 * wave(t, 5)) - off * 85, p.bugY = -33 - (1 - here) * (40 + wave(t, 7) * 10) - off * 50 + wave(t, 9) * 5 * std::max(1 - here, off);
            p.lookX = std::clamp(p.bugX / 50, -1.f, 1.f), p.lookY = -1, p.mouth = here < 1 ? Mouth::Oh : Mouth::Smile, p.blush = here, p.hold = Hold::Nothing;
            break;
        }
        case Act::Habit:
        case Act::HabitUp:
            habitPose(p, Habit(int(act_.to)), t, life);
            if (mirrored_) p = mirrored(p);
            break;
        case Act::Beckon: {
            // Il fait signe à l'autre, puis il l'attend.
            const float side = act_.to, call = pulse(std::fmod(t, 4), 0.1f, 0.4f, 1.6f, 2);
            p.turn = side * 0.5f, p.lookX = side * 0.9f, p.hold = Hold::Nothing, p.mouth = call > 0.4f ? Mouth::Happy : Mouth::Smile, p.tilt = side * 0.05f;
            p.hands[side > 0 ? 1 : 0] = {side * (19 + 13 * call + wave(t, 12) * 5 * call), 22 - 36 * call};
            break;
        }
        case Act::Duo:
        case Act::DuoUp: duoPoseNow(p, t); break;
        case Act::Bye: {
            // Un dernier signe, puis il tombe à la renverse derrière la barre.
            const float k = pulse(t, 0, 0.25f, 1.2f, 1.4f), fall = clamp01((t - 1.45f) / 0.85f);
            p.hands[1] = {19 + 17 * k + wave(t, 13) * 5 * k, 22 - 44 * k}, p.mouth = fall > 0 ? Mouth::Oh : Mouth::Happy, p.hold = Hold::Nothing;
            if (fall > 0) p.hands[0] = {-26, -12}, p.hands[1] = {26, -12}, p.feet[1].y = -12 * fall;
            p.lean = -fall * fall * 1.1f;
            sunk_ = fall * fall * 210;
            break;
        }
    }
    return p;
}

// Un micro barré, dans un petit rond : tant qu'il est là, personne ne t'entend.
void drawMuted(Pen& pen, float x, float y) {
    pen.at(x, y, 0, 1, 1, [&] {
        pen.draw(circle(0, 0, 14), inked(rgb(0xff8fa3), 0, 2.4f));
        pen.draw(roundRect(-3.6f, -9, 7.2f, 11.5f, 3.6f), flat(kInk));
        pen.line({{-6.5f, -1}, {-4.5f, 4}, {0, 5.6f}, {4.5f, 4}, {6.5f, -1}}, kInk, 2), pen.line({{0, 5.6f}, {0, 9}}, kInk, 2);
        pen.line({{-8.5f, -8.5f}, {8.5f, 8.5f}}, kPaper, 4.6f), pen.line({{-8.5f, -8.5f}, {8.5f, 8.5f}}, kInk, 2.4f);
    });
}

void drawScene(Raster& raster, const Look& look, const Brain& brain, float scale, float ox, float oy) {
    const float time = brain.time();
    Pen pen(raster, {scale, 0, 0, scale, ox, oy}, 0);
    const Look worn = dressed(look, brain.wear());
    const auto everyone = [&] {
        drawFigure(pen, worn, brain.pose(), time);
        brain.critter().draw(pen, time);
        if (brain.muted()) drawMuted(pen, brain.asleep() ? 62 : 48, -brain.face() - 34);
    };
    if (brain.sunk() <= 0) return everyone();
    pen.inside(poly({{-400, -600}, {400, -600}, {400, 0}, {-400, 0}}), [&] { pen.at(0, brain.sunk(), 0, 1, 1, everyone); });
}

}  // namespace grib
