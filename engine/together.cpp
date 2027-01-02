// Deux compagnons ensemble : ils se voient, se proposent quelque chose, se rejoignent, et s'arrêtent si l'un des deux doit partir.
// Chacun lit ce que l'autre a écrit (Note) et n'écrit que pour lui : personne n'attend jamais une réponse pour continuer à vivre.
#include <algorithm>
#include <cmath>

#include "brain.h"

namespace grib {
namespace {

constexpr double kAnswer = 2.6;    // le temps de dire oui
constexpr float kPatience = 20;    // quand c'est nous qui l'avons demandé : l'autre est peut-être en haut d'une fenêtre
constexpr double kMeeting = 16;    // … et celui de se rejoindre
constexpr float kFar = 1500;
constexpr int kClock = 1 << 30;    // l'heure partagée tourne sur douze jours
constexpr float kLongRun = 460;

int clockOf(double now) { return int(std::fmod(now * 1000, double(kClock))); }
// L'heure complète la plus proche de maintenant.
double timeOf(int clock, double now) {
    int gap = clock - clockOf(now);
    if (gap > kClock / 2) gap -= kClock;
    if (gap < -kClock / 2) gap += kClock;
    return now + gap / 1000.0;
}
std::uint32_t luckOf(int clock) {
    std::uint32_t n = std::uint32_t(clock) * 2654435761u;
    n ^= n >> 15, n *= 0x85ebca6bu;
    return n ^ n >> 13;
}

}  // namespace

// ————— Leur amitié —————

int Memory::bondWith(int who) const {
    for (const Pal& pal : pals)
        if (pal.who == who) return int(std::upper_bound(std::begin(kBondAt), std::end(kBondAt), pal.points) - std::begin(kBondAt)) - 1;
    return 0;
}

float Memory::pointsWith(int who) const {
    for (const Pal& pal : pals)
        if (pal.who == who) return pal.points;
    return 0;
}

bool Memory::closer(int who, float points) {
    const int before = bondWith(who);
    auto pal = std::find_if(pals.begin(), pals.end(), [&](const Pal& one) { return one.who == who; });
    if (pal == pals.end()) {
        // Il connaît douze amis au plus : le moins proche laisse sa place.
        if (pals.size() >= 12) pals.erase(std::min_element(pals.begin(), pals.end(), [](const Pal& a, const Pal& b) { return a.points < b.points; }));
        pals.push_back({who, 0}), pal = pals.end() - 1;
    }
    pal->points = std::min(9999.f, pal->points + points);
    return bondWith(who) > before;
}

// ————— Se trouver —————

const Neighbour* Brain::neighbour(int who) const {
    for (const Neighbour& n : world_.neighbours)
        if (who && n.note.who == who) return &n;
    return nullptr;
}

const Neighbour* Brain::company(bool free) const {
    const Neighbour* best = nullptr;
    for (const Neighbour& n : world_.neighbours)
        if (n.note.who && n.note.who != world_.me && (n.note.free || !free) && std::fabs(n.x - x_) < kFar && (!best || std::fabs(n.x - x_) < std::fabs(best->x - x_))) best = &n;
    return best;
}

// Rien ne l'empêche de jouer, même s'il faut d'abord poser ce qu'il fait.
bool Brain::willing() const {
    return started_ && stage_ == Note::Quiet && !memory_.sulking && !world_.studying && app_ != App::Call && !world_.talking && !world_.ringing && !pressed_ && now_ - born_ > 6 && mood() != Mood::Angry;
}

bool Brain::sociable() const {
    const Act a = act_.act;
    const bool calm = a == Act::Sit || a == Act::Swing || a == Act::Look || a == Act::Hum || a == Act::Stand || a == Act::Read || a == Act::Draw || a == Act::Yawn || a == Act::Juggle || a == Act::Groove || a == Act::Work || habit();
    return calm && willing() && !aloft_ && height_ == 0;
}

// On l'appelle pour jouer. Il pose ce qu'il fait ; en haut d'une fenêtre, il descend d'abord.
void Brain::answer(const Neighbour& caller) {
    if (act_.act == Act::Bye || busy() || asleep() || sociable() || !willing()) return;
    lastTouch_ = now_, roaming_ = false;
    const Step ready{Act::Look, 6, caller.x > x_ ? 1.f : -1.f};
    if (aloft_) now({{Act::Glide, 1e9f}, ready});
    else now({ready});
}

std::optional<Duo> Brain::duo() const {
    if (act_.act != Act::Duo && act_.act != Act::DuoUp) return {};
    return Duo(int(act_.to));
}

// ————— Choisir —————

// La course et le saute-mouton vont là où il y a de la place, pour les deux.
float Brain::runway(float& way) const {
    const float right = world_.right - 60 - middle_, left = middle_ - world_.left - 60;
    way = right > left ? 1.f : -1.f;
    return std::min(kLongRun, std::max(left, right) - 60);
}

// La fenêtre qu'on peut atteindre en montant sur les mains de l'autre.
const Ledge* Brain::shelfNear(float x, float& landing) const {
    const Ledge* best = nullptr;
    float nearest = 700;
    for (const Ledge& ledge : world_.ledges) {
        if (ledge.roof || ledge.right - ledge.left < 140 || ledge.height < 120) continue;
        const float there = std::clamp(x, ledge.left + 60, ledge.right - 60);
        if (const float far = std::fabs(there - x); far < nearest) nearest = far, best = &ledge, landing = there;
    }
    return best;
}

std::optional<Duo> Brain::idea(const Neighbour& with, std::optional<Family> family) {
    const int bond = memory_.bondWith(with.note.who);
    const bool asked = family.has_value() || asked_;
    float landing = 0, way = 0;
    middle_ = (x_ + with.x) / 2;
    const float room = runway(way);
    const bool wet = world_.sky == Sky::Rain, dark = night(), chilly = cold();
    for (const bool strict : {true, false}) {
        // Il évite ce qu'ils viennent de faire ; s'il ne reste rien d'autre, tant pis.
        float weight[kDuos] = {}, total = 0;
        for (int i = 0; i < kDuos; ++i) {
            const Duo duo = Duo(i);
            const Pair& pair = pairOf(duo);
            if (pair.bond > bond || (family && *family != Family::Count && pair.family != *family)) continue;
            if (strict && std::find(std::begin(lastDuos_), std::end(lastDuos_), duo) != std::end(lastDuos_)) continue;
            float much = 1 + 0.6f * float(pair.bond);  // ce qu'ils ont gagné à force d'être amis, ils le font plus volontiers
            switch (duo) {
                case Duo::Umbrella: much = wet ? 9 : asked ? 0.3f : 0; break;
                case Duo::Blanket: much *= chilly ? 4 : dark ? 1 : asked ? 0.5f : 0.1f; break;
                case Duo::Steal: much *= chilly || dark ? 2 : 0.6f; break;
                case Duo::Sleep: much *= dark ? 4 : 0.5f; break;
                case Duo::Console: much = with.note.sad ? 30 : 0; break;
                case Duo::Race: much = room > 260 ? 1.2f : 0; break;
                case Duo::LeapFrog: much *= room > 360 ? 1 : 0; break;
                case Duo::Concert: case Duo::Show: much = world_.concerts && !world_.music ? 1 : 0; break;
                case Duo::Dance: much = world_.music ? 8 : 1; break;
                case Duo::Boost: much = shelfNear(middle_, landing) ? 1.3f : 0; break;
                default: break;
            }
            total += weight[i] = much;
        }
        if (total <= 0) continue;
        float pick = random() * total;
        for (int i = 0; i < kDuos; ++i)
            if (weight[i] > 0 && (pick -= weight[i]) <= 0) return Duo(i);
    }
    return {};
}

// ————— Proposer, accepter —————

bool Brain::propose(const Neighbour& with, std::optional<Family> family) {
    const auto chosen = idea(with, family);
    if (!chosen) return false;
    return propose(with, *chosen);
}

bool Brain::propose(const Neighbour& with, Duo duo) {
    const Pair& pair = pairOf(duo);
    float there = (x_ + with.x) / 2, landing = 0;
    if (duo == Duo::Boost) {
        if (!shelfNear(there, landing)) return false;
        there = landing;
    }
    const float edge = pair.gap / 2 + 62;
    middle_ = std::clamp(there, world_.left + edge, std::max(world_.left + edge, world_.right - edge));
    mate_ = with.note.who, duo_ = duo, lead_ = true, onLeft_ = x_ < with.x;
    stage_ = Note::Asking, stageAt_ = now_;
    const Say invite = now_ - lastTalk_ > 15 && (asked_ || chance(0.4f)) ? Say::Invite : Say::None;
    plan_.clear();
    then({Act::Beckon, 60, with.x > x_ ? 1.f : -1.f, invite});
    return true;
}

void Brain::invite(std::optional<Family> family) {
    if (act_.act == Act::Bye || busy() || !started_) return;
    asked_ = true;
    roaming_ = false, memory_.sulking = false;
    lastTouch_ = now_;
    partMate();
    wish_ = family ? *family : Family::Count;
    if (const Neighbour* mate = company(); mate && !aloft_ && propose(*mate, wish_)) return next();
    // L'autre est occupé : on l'appelle, et on l'attend un peu.
    if (const Neighbour* mate = company(false)) {
        const Step call{Act::Beckon, kPatience, mate->x > x_ ? 1.f : -1.f, Say::Invite}, sorry{Act::Look, 3.2f, 0, Say::MateBusy};
        if (aloft_) return now({{Act::Glide, 1e9f}, call, sorry});
        return now({call, sorry});
    }
    // Personne en vue ; il regarde à deux fois avant de le dire.
    now({{Act::Beckon, 0.5f, 1}, {Act::Look, 3.2f, 0, Say::MateBusy}});
}

float Brain::spot() const { return middle_ + (onLeft_ ? -1.f : 1.f) * pairOf(duo_).gap / 2; }

void Brain::join() {
    stage_ = Note::Coming, stageAt_ = now_;
    now({{Act::Walk, 30, spot()}, {Act::Beckon, 60, onLeft_ ? 1.f : -1.f}});
}

void Brain::partMate() { stage_ = Note::Quiet, mate_ = 0, lead_ = false; }

// L'autre est parti en plein milieu : on ne reste pas planté là.
void Brain::leftAlone(bool playing) {
    partMate();
    asked_ = false;
    nextDuo_ = now_ + between(60, 140);
    if (playing) now({{Act::Gasp, 0.5f}, {Act::Look, 3.2f, 0, Say::MateGone}});
    else now({{Act::Look, 3.2f}});
    goHome(1);
}

void Brain::finishDuo() {
    const Duo done = duo_;
    const int who = mate_;
    const bool lead = lead_, left = onLeft_;
    std::copy_backward(std::begin(lastDuos_), std::end(lastDuos_) - 1, std::end(lastDuos_));
    lastDuos_[0] = done;
    partMate();
    asked_ = false;
    nextDuo_ = now_ + between(150, 340) * (nature_ == Nature::Lively ? 0.7f : nature_ == Nature::Shy ? 1.4f : nature_ == Nature::Lazy ? 1.3f : 1.f);
    feel(0.25f, -0.3f);
    const bool grew = memory_.closer(who, 1.5f);
    plan_.clear();
    if (grew) then({Act::Cheer, 2.4f, 0, memory_.bondWith(who) > 1 ? Say::BestPals : Say::Pals});
    if (done == Duo::Boost) {
        float landing = 0;
        if (const Ledge* shelf = shelfNear(x_, landing); shelf && lead) {
            // Il part des mains de l'autre : ses pieds sont déjà en l'air.
            const float aside = left ? 30.f : -30.f, lift = 44;
            x_ += aside, lastX_ += aside, pose_.x -= aside, height_ = lift, pose_.y += lift;
            target_ = shelf->id;
            plan_.clear();
            then({Act::Leap, 1e9f, std::clamp(landing, x_ - 130, x_ + 130) - shelf->from});
            then({Act::Wave, 2, 0, Say::OnTop});
            return next();
        }
        then({Act::Look, 3.2f});
        climbNear(Say::None);
    } else if (done == Duo::Sleep) then({Act::Stretch, 2.4f});
    else then({Act::Sit, between(1, 2.5f)});
    if (plan_.empty() || done != Duo::Boost) goHome(1);  // à deux, ils s'étaient un peu poussés
    next();
}

// ————— Chaque image —————

void Brain::together() {
    note_ = {};
    if (!world_.me) return;
    const Act a = act_.act;
    if (stage_ == Note::Playing && now_ >= playAt_ && !duo()) {
        // Le geste est fini ; ou bien on l'a attrapé, et l'autre s'en rendra compte.
        if (now_ - playAt_ > double(lasting_) - 0.15) finishDuo();
        else if (a != Act::Beckon) partMate(), asked_ = false;
    } else if (stage_ != Note::Quiet && !duo() && a != Act::Beckon && !(a == Act::Walk && stage_ == Note::Coming)) partMate(), asked_ = false;

    const Neighbour* mate = neighbour(mate_);
    // Le perdre de vue un instant n'est pas grave ; s'il parle à quelqu'un d'autre, c'est qu'il est parti.
    if (mate) heardAt_ = now_;
    const bool heard = mate ? mate->note.with == world_.me && mate->note.duo == int(duo_) : stage_ != Note::Quiet && now_ - heardAt_ < 0.5;
    const double since = now_ - stageAt_;
    // Quelqu'un lui propose quelque chose. S'ils se parlent en même temps, le plus petit numéro l'emporte.
    if (stage_ == Note::Quiet || stage_ == Note::Asking)
        for (const Neighbour& n : world_.neighbours) {
            if (n.note.with != world_.me || n.note.stage != Note::Asking || n.note.duo < 0 || n.note.duo >= kDuos) continue;
            if (stage_ == Note::Quiet ? !sociable() : n.note.who > world_.me) continue;
            mate_ = n.note.who, duo_ = Duo(n.note.duo), lead_ = false, onLeft_ = !(n.note.place & 1), middle_ = float(n.note.place >> 1) / 10;
            join();
            break;
        }
    if (stage_ == Note::Quiet)
        for (const Neighbour& n : world_.neighbours)
            if (n.note.calls && n.note.with == world_.me) answer(n);
    switch (stage_) {
        case Note::Asking:
            if (mate && heard && lead_ && mate->note.stage >= Note::Coming) join();
            else if (since > (asked_ ? double(kPatience) : kAnswer)) {
                const bool wanted = asked_;
                partMate(), asked_ = false;
                nextDuo_ = now_ + between(40, 90);
                now({{Act::Look, 3.2f, 0, wanted ? Say::MateBusy : Say::None}});
            }
            break;
        case Note::Coming:
            if (act_.act == Act::Beckon && std::fabs(x_ - spot()) < 1) stage_ = Note::There;
            [[fallthrough]];
        case Note::There:
            if ((!heard && since > 0.8) || since > kMeeting) {
                leftAlone(false);
                break;
            }
            if (stage_ != Note::There || !heard || !mate) break;
            if (lead_ && mate->note.stage == Note::There) at_ = clockOf(now_ + 0.35);
            else if (!lead_ && mate->note.stage == Note::Playing) at_ = mate->note.at;
            else break;
            stage_ = Note::Playing;
            playAt_ = timeOf(at_, now_), luck_ = luckOf(at_), lasting_ = lastsFor(duo_, luck_);
            reach_ = runway(way_);
            break;
        case Note::Playing: {
            const double playing = now_ - playAt_;
            if (!heard || (mate && mate->note.stage != Note::Playing && playing > 0.8)) {
                if (playing < double(lasting_) - 0.8) leftAlone(true);
                break;
            }
            if (playing >= 0 && !duo()) {
                const bool up = pairOf(duo_).stands[lead_ ? 0 : 1];
                now({{up ? Act::DuoUp : Act::Duo, lasting_, float(duo_)}});
                actStart_ = playAt_, told_ = !lead_;
                lastTouch_ = now_;
            }
            break;
        }
        default: break;
    }
    if (stage_ == Note::Quiet && asked_ && act_.act != Act::Glide) {
        if (act_.act != Act::Beckon) asked_ = false;
        else if (const Neighbour* ready = company(); ready && propose(*ready, wish_)) next();
        else if (company(false)) act_.seconds = kPatience;
    }
    if (const auto mine = duo()) {
        const float t = float(now_ - actStart_);
        x_ = spot() + way_ * duoShift(*mine, t, lasting_, part());
        facing_ = onLeft_ ? 1.f : -1.f;
        if (!told_ && t >= pairOf(*mine).at) told_ = true, say(pairOf(*mine).say, now_ - lastTalk_ > 8 ? 1.f : 0.f);
    }
    const Neighbour* called = asked_ && stage_ == Note::Quiet ? company(false) : asked_ && stage_ == Note::Asking ? neighbour(mate_) : nullptr;
    note_ = {world_.me, called ? called->note.who : mate_, int(duo_), stage_, sociable(), mood() == Mood::Sad, called != nullptr, at_, (int(std::lround(middle_ * 10)) << 1) | int(onLeft_)};
}

Part Brain::part() const {
    // Pour courir et sauter, celui qui commence est celui qui part de derrière.
    const bool first = travels(duo_) ? (onLeft_ ? 1.f : -1.f) == way_ : lead_;
    return {first, pairOf(duo_).gap, luck_, reach_};
}

Brain::Song Brain::piece() const {
    const auto mine = duo();
    if (!mine || (mine != Duo::Concert && !(mine == Duo::Show && lead_))) return {};
    const int first = int(luck_ % kInstruments), other = (first + 1 + int(luck_ >> 16) % (kInstruments - 1)) % kInstruments;
    return {Instrument(lead_ ? first : other), int(luck_ >> 8) % (kTunes - 1), float(now_ - actStart_) - 0.9f};
}

void Brain::duoPoseNow(Pose& p, float t) const {
    if (piece().tune >= 0) musicPose(p, piece(), t, lasting_), p.turn += 0.2f;
    else duoPose(p, duo_, t, lasting_, part());
    // La musique se joue du même côté pour tous ; le reste est un miroir.
    const float way = travels(duo_) ? way_ : onLeft_ ? 1.f : -1.f;
    if (way < 0 && piece().tune < 0) p = mirrored(p);
}

}  // namespace grib
