#include "habits.h"

#include <algorithm>

namespace grib {
namespace {

constexpr float kPi = 3.14159265f;

// timide, vif, paresseux, dramatique : de 0 (jamais) à 9 (souvent).
constexpr Custom kCustoms[] = {
    {14, 28, false, {5, 5, 9, 5}, Say::None, 0},          // Scroll
    {7, 7, false, {1, 6, 2, 9}, Say::Selfie, 1},          // Selfie
    {10, 18, false, {6, 6, 5, 5}, Say::None, 0},          // Text
    {12, 20, false, {1, 5, 3, 8}, Say::Hallo, 1},         // Chat
    {14, 28, false, {6, 7, 7, 3}, Say::None, 0},          // Console
    {10, 16, false, {3, 1, 4, 8}, Say::None, 0},          // Nails
    {7, 10, false, {4, 3, 2, 8}, Say::None, 0},           // Comb
    {8, 11, false, {5, 5, 2, 4}, Say::None, 0},           // Teeth
    {8, 11, false, {2, 2, 2, 9}, Say::Mirror, -2},        // Mirror
    {9, 9, false, {6, 2, 4, 3}, Say::None, 0},            // Glasses
    {16, 26, false, {7, 6, 2, 3}, Say::Solved, -2.2f},    // Cube
    {18, 30, false, {8, 1, 6, 3}, Say::None, 0},          // Knit
    {13, 13, false, {5, 8, 3, 4}, Say::PaperPlane, -1.8f},  // Plane
    {10, 16, true, {2, 9, 2, 4}, Say::None, 0},           // Yoyo
    {17, 17, false, {7, 3, 4, 7}, Say::Cards, -3},        // Cards
    {9, 14, true, {1, 8, 0, 3}, Say::PushUps, 5},         // PushUps
    {14, 20, true, {7, 4, 2, 5}, Say::None, 0},           // Yoga
    {5, 5, true, {1, 9, 0, 5}, Say::None, 0},             // Cartwheel
    {7, 7, false, {4, 6, 2, 3}, Say::None, 0},            // Laces
    {5, 5, false, {5, 4, 5, 6}, Say::Sneeze, 1.9f},       // Sneeze
    {11, 11, false, {4, 4, 4, 6}, Say::Hiccups, 2},       // Hiccups
    {11, 11, false, {2, 8, 5, 5}, Say::None, 0},          // Gum
    {14, 20, false, {4, 5, 7, 4}, Say::None, 0},          // Noodles
    {14, 22, false, {8, 2, 8, 5}, Say::None, 0},          // Cocoa
    {13, 13, false, {8, 3, 6, 7}, Say::Counting, 4},      // Stars
    {13, 13, false, {8, 3, 3, 4}, Say::None, 0},          // Plant
    {14, 22, false, {9, 1, 2, 8}, Say::Diary, -2},        // Diary
    {11, 11, true, {2, 8, 2, 6}, Say::Fly, 1.5f},         // Fly
    {10, 16, true, {6, 4, 0, 2}, Say::None, 0},           // Sweep
    {9, 9, false, {3, 1, 9, 3}, Say::NodOff, -1.8f},      // NodOff
    {8, 8, false, {1, 1, 1, 1}, Say::Wish, 1},            // Wish
    {11, 11, true, {1, 1, 1, 1}, Say::Saucer, -1.6f},     // Saucer
    {13, 13, false, {1, 1, 1, 1}, Say::Egg, 7},           // Egg
    {7, 7, false, {6, 6, 6, 6}, Say::Surprise, 3},        // Surprise
    {9, 9, false, {0, 0, 0, 0}, Say::None, 0},            // Inspect
    {3.4f, 3.4f, false, {0, 0, 0, 0}, Say::None, 0},      // Conduct
    {3.2f, 3.2f, false, {0, 0, 0, 0}, Say::None, 0},      // Hush
    {9, 9, false, {0, 0, 0, 0}, Say::None, 0},            // Wipe
};
static_assert(std::size(kCustoms) == kHabits);

// Une main posée à un endroit du sol, quand tout le corps est penché.
Pt handTo(const Pose& p, Pt ground) {
    const float c = std::cos(p.lean), s = std::sin(p.lean), x = ground.x - p.x, y = ground.y - p.y;
    return {x * c + y * s - p.turn * 1.5f, -x * s + y * c - p.hip + 27 * p.torso};
}

Pt between(Pt a, Pt b, float k) { return {a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k}; }

// Ses jambes pendent et se balancent un peu : il est bien.
void dangle(Pose& p, float t, float much = 1) {
    for (int i = 0; i < 2; ++i) p.feet[i].y -= std::max(0.f, std::sin(t * 2.6f + float(i) * kPi)) * 4 * much;
}

}  // namespace

const Custom& customOf(Habit habit) { return kCustoms[int(habit)]; }

void habitPose(Pose& p, Habit habit, float t, float life) {
    const float on = std::min(ease(t, 0, 0.3f), 1 - ease(t, life - 0.3f, life));
    const bool ending = t > life - 0.4f;  // il range
    const auto take = [&](Hold what) { p.hold = ending ? Hold::Nothing : what; };
    p.hold = Hold::Nothing;
    switch (habit) {
        case Habit::Scroll: {
            // Le pouce monte, encore et encore. De temps en temps, quelque chose le fait rire.
            const float flick = std::fmod(t, 1.7f), up = pulse(flick, 0.1f, 0.25f, 0.45f, 0.7f), laugh = pulse(std::fmod(t, 9), 5.4f, 5.7f, 7.2f, 7.6f) * on;
            take(Hold::Feed), p.prop = 0.35f + 0.65f * laugh;
            p.hands[0] = {-5, 16}, p.hands[1] = {9, 15 - up * 9};
            p.headY = 3, p.tilt = 0.06f - laugh * 0.1f, p.lookY = 0.9f, p.lookX = 0.1f, p.open = 0.75f, p.mouth = laugh > 0.3f ? Mouth::Happy : Mouth::Flat, p.joy = laugh;
            p.squash = 1 + laugh * 0.03f * wave(t, 16);
            dangle(p, t, 0.7f);
            break;
        }
        case Habit::Selfie: {
            // Trois photos, trois têtes.
            const int shot = std::min(2, int(std::max(0.f, t - 0.8f) / 1.7f));
            const float since = std::max(0.f, t - 0.8f) - float(shot) * 1.7f, flash = pulse(since, 1.05f, 1.12f, 1.18f, 1.4f);
            take(Hold::Selfie), p.prop = t < 0.8f || t > 6 ? 0 : flash;
            p.hands[1] = {36, -30}, p.lookX = 0.85f, p.lookY = -0.55f, p.turn = 0.35f;
            p.tilt = shot == 1 ? -0.14f : 0.12f;
            if (shot == 0) p.hands[0] = {-25, -14}, p.mouth = Mouth::Happy;
            if (shot == 1) p.hands[0] = {-10, 14}, p.mouth = Mouth::Tongue, p.brow = 0.3f;
            if (shot == 2) p.hands[0] = {-15, -8}, p.mouth = Mouth::Happy, p.joy = 1, p.blush = 0.8f;
            if (t > 6) p.hands[1] = {12, 8}, p.lookX = 0.2f, p.lookY = 0.8f, p.mouth = Mouth::Happy;
            break;
        }
        case Habit::Text: {
            const float busy = ease(std::fmod(t, 5), 0.3f, 0.6f) * (1 - ease(std::fmod(t, 5), 3.2f, 3.5f)), giggle = pulse(std::fmod(t, 5), 3.4f, 3.7f, 4.6f, 4.9f) * on;
            take(Hold::Chat), p.prop = 0.3f + 0.7f * giggle;
            p.hands[0] = {-8, 15 - std::max(0.f, wave(t, 21)) * 3 * busy}, p.hands[1] = {8, 15 - std::max(0.f, -wave(t, 25)) * 3 * busy};
            p.headY = 3 - giggle * 3, p.lookY = 0.85f, p.mouth = giggle > 0.3f ? Mouth::Happy : Mouth::Smile, p.joy = giggle, p.blush = giggle * 0.7f, p.y = -std::fabs(wave(t, 13)) * 2.5f * giggle;
            dangle(p, t, 0.5f);
            break;
        }
        case Habit::Chat: {
            // Il écoute, il répond, il fait de grands gestes.
            const float part = std::fmod(t, 6), talk = part < 3.4f ? 1.f : 0.f;
            take(Hold::Cell), p.prop = 0.1f;
            p.hands[1] = {28, -19}, p.tilt = 0.12f, p.lookX = talk > 0 ? 0.3f : -0.5f, p.lookY = -0.2f;
            p.hands[0] = talk > 0 ? Pt{-24 + wave(t, 5) * 5, 4 + wave(t, 7) * 9} : Pt{-12, 20};
            p.mouth = talk > 0 ? (wave(t, 12) + wave(t, 7.3f) > 0 ? Mouth::Oh : Mouth::Smile) : part > 4.8f ? Mouth::Happy : Mouth::Smile;
            p.joy = talk > 0 ? 0 : pulse(part, 4.6f, 4.9f, 5.6f, 5.9f);
            p.headY = talk > 0 ? 0 : std::max(0.f, wave(t, 9)) * 2;  // « oui, oui »
            dangle(p, t);
            break;
        }
        case Habit::Console: {
            const float win = pulse(std::fmod(t, 9), 7, 7.2f, 8.4f, 8.8f) * on, steer = (wave(t, 2.3f) + 0.5f * wave(t, 4.1f)) * (1 - win);
            take(Hold::Console);
            p.hands[0] = {-18, 14 + steer * 2 - win * 16}, p.hands[1] = {18, 14 - steer * 2 - win * 16};
            p.lean = steer * 0.05f, p.tilt = steer * 0.06f, p.headY = 2 - win * 3, p.lookY = 0.8f - win, p.brow = 0.4f * (1 - win), p.mouth = win > 0.3f ? Mouth::Happy : Mouth::Tongue, p.joy = win, p.fx[FxSparkle] = win;
            break;
        }
        case Habit::Nails: {
            // Il lime, souffle dessus, et admire.
            const float part = std::fmod(t, 5), file = part < 3.2f ? 1.f : 0.f, blow = pulse(part, 3.3f, 3.5f, 4, 4.2f);
            take(Hold::File);
            p.hands[0] = Pt{-13, 4 - blow * 9}, p.hands[1] = {2 + (file > 0 ? wave(t, 13) * 4 : 8), file > 0 ? 7.f : 14.f};
            p.tilt = -0.12f, p.headX = -1, p.turn = -0.25f, p.lookX = -0.5f, p.lookY = 0.7f - blow * 0.4f, p.mouth = blow > 0.4f ? Mouth::Oh : Mouth::Smile, p.puff = blow * 0.5f;
            p.fx[FxSparkle] = part > 4.2f ? on * 0.8f : 0, p.joy = pulse(part, 4.2f, 4.4f, 4.8f, 5);
            dangle(p, t, 0.6f);
            break;
        }
        case Habit::Comb: {
            const float stroke = std::fmod(t, 1.1f) / 1.1f;
            take(Hold::Comb);
            p.hands[1] = {31 + 4 * stroke, -50 + 30 * ease(stroke, 0.1f, 0.8f)}, p.hands[0] = {-15, 19};
            p.tilt = -0.13f, p.joy = 0.9f * on, p.mouth = Mouth::Smile, p.sway = -6 * stroke, p.fx[FxSparkle] = ease(t, life - 2, life - 1.4f);
            break;
        }
        case Habit::Teeth: {
            const float rinse = ease(t, life - 1.8f, life - 1.5f), scrub = 1 - rinse;
            take(Hold::Toothbrush), p.prop = ease(t, 0.8f, 3) * scrub;
            p.hands[1] = {17 + wave(t, 15) * 4 * scrub, -11 + 24 * rinse}, p.hands[0] = {-14, 17}, p.mouth = rinse > 0.5f ? Mouth::Happy : Mouth::Flat;
            p.tilt = wave(t, 2.1f) * 0.06f * scrub, p.headX = wave(t, 15) * 0.8f * scrub, p.lookY = -0.3f * scrub, p.open = 0.8f, p.fx[FxSparkle] = rinse, p.joy = rinse;
            break;
        }
        case Habit::Mirror: {
            const int look = int(t / 2.2f) % 3;
            take(Hold::Mirror);
            p.hands[1] = {33, 7}, p.turn = 0.45f, p.lookX = 0.8f, p.lookY = 0.1f, p.hands[0] = look == 1 ? Pt{-4, -6} : look == 2 ? Pt{-24, -34} : Pt{-20, 16};
            p.tilt = look == 0 ? 0.1f : look == 1 ? -0.12f : 0.05f, p.brow = look == 1 ? 0.35f : 0, p.mouth = look == 1 ? Mouth::Smile : Mouth::Happy, p.blush = 0.5f * on, p.fx[FxSparkle] = look == 2 ? on : 0;
            break;
        }
        case Habit::Glasses: {
            // Un peu de buée, un coup de chiffon, et il voit enfin clair.
            const float breath = pulse(t, 0.7f, 1, 1.9f, 2.2f), rub = pulse(t, 2.2f, 2.5f, 5.2f, 5.5f), up = ease(t, 5.7f, 6.4f);
            take(Hold::Cloth), p.prop = up;
            p.hands[0] = {-13 + 7 * up, 10 - 8 * breath - 32 * up}, p.hands[1] = {7 + wave(t, 11) * 5 * rub + 3 * up, 10 + std::cos(t * 11) * 2 * rub - 32 * up};
            if (t > 6.8f) p.hands[0] = {-17, 21}, p.hands[1] = {17, 21};
            p.open = up > 0.8f ? 1 : 0.5f, p.lookY = up > 0.8f ? -0.1f : 0.7f, p.headY = 2 * (1 - up), p.mouth = breath > 0.4f ? Mouth::Oh : up > 0.8f ? Mouth::Happy : Mouth::Flat, p.fx[FxBreath] = breath, p.fx[FxSparkle] = ease(t, 6.6f, 7);
            p.lookX = up > 0.8f ? wave(t, 3) * 0.8f : 0;
            break;
        }
        case Habit::Cube: {
            const float won = ease(t, life - 2.8f, life - 2.5f), step = t * 2.2f, twist = step - std::floor(step);
            take(Hold::Cube), p.prop = won > 0.5f ? 99 : std::floor(step) + ease(twist, 0.5f, 1);
            p.hands[0] = {-13, 15 + 4 * twist * (1 - won) - 20 * won}, p.hands[1] = {13, 15 - 4 * twist * (1 - won) - 20 * won};
            p.headY = 2 - 3 * won, p.lookY = 0.8f - won, p.brow = won > 0.5f ? 0 : 0.35f, p.mouth = won > 0.5f ? Mouth::Happy : std::fmod(t, 6) > 4 ? Mouth::Tongue : Mouth::Flat, p.fx[FxSparkle] = won, p.fx[FxQuestion] = pulse(std::fmod(t, 9), 5, 5.3f, 6.6f, 7) * (1 - won), p.joy = won;
            break;
        }
        case Habit::Knit: {
            const float s = wave(t, 8);
            take(Hold::Knitting), p.prop = ease(t, 0, life) * 0.9f + 0.1f;
            p.hands[0] = {-15 - s * 1.5f, 12 + s * 2.5f}, p.hands[1] = {15 - s * 1.5f, 12 - s * 2.5f};
            p.headY = 2, p.lookY = 0.75f, p.lookX = s * 0.15f, p.tilt = wave(t, 1.2f) * 0.05f, p.mouth = Mouth::Smile, p.joy = pulse(std::fmod(t, 8), 5, 5.5f, 6.8f, 7.2f);
            break;
        }
        case Habit::Plane: {
            // Plier, viser, lancer. L'avion fait le tour, et lui revient sur la tête.
            const float fly = clamp01((t - 6.2f) / 4.2f), hit = pulse(t, 10.4f, 10.5f, 11.6f, 12);
            p.hold = t > 10.5f ? Hold::Nothing : Hold::Plane;
            p.prop = t < 4.6f ? ease(t, 0.4f, 4.4f) * 0.96f : t < 6.2f ? 1 : 1.5f + fly;
            if (t < 4.6f) p.hands[0] = {-10 + wave(t, 5) * 2, 13}, p.hands[1] = {10 - wave(t, 5) * 2, 13}, p.headY = 2, p.lookY = 0.8f, p.mouth = Mouth::Tongue;
            else if (t < 6.2f) {
                const float back = pulse(t, 4.8f, 5.4f, 5.95f, 6.1f);
                p.hands[1] = {36 - 12 * back + 8 * ease(t, 5.95f, 6.15f), -11}, p.lookX = 0.9f, p.lookY = -0.2f, p.turn = 0.4f, p.brow = 0.3f, p.mouth = Mouth::Flat;
            } else if (fly < 1) {
                const Pt at = planeAt(fly);
                p.hands[1] = {24, 4}, p.lookX = std::clamp(at.x / 50, -1.f, 1.f), p.lookY = std::clamp((at.y + 64) / 50, -1.f, 1.f), p.turn = p.lookX * 0.4f, p.mouth = fly > 0.8f ? Mouth::Oh : Mouth::Happy;
            }
            if (t > 10.4f) p.headY = 5 * hit, p.tilt = 0.16f * hit, p.mouth = t < 11.4f ? Mouth::Wavy : Mouth::Happy, p.fx[FxDizzy] = hit * 0.8f, p.hands[1] = {10, 22 - 72 * hit}, p.open = 1 - 0.7f * hit;
            break;
        }
        case Habit::Yoyo: {
            const float cycle = std::fmod(t, 6), turn = cycle > 4.2f ? ease(cycle, 4.2f, 5.6f) * 2 * kPi : 0, drop = cycle > 4 ? 1.f : std::fabs(wave(t, 3.1f));
            take(Hold::Yoyo), p.prop = (4 + 38 * drop) * on, p.propX = turn;
            p.hands[1] = {28, cycle > 4.1f ? -12.f : 10 - 6 * std::fabs(wave(t, 3.1f))}, p.hands[0] = {-17, 20};
            p.lookX = 0.7f, p.lookY = cycle > 4.2f ? -0.4f : 0.7f, p.turn = 0.3f, p.mouth = cycle > 4.2f ? Mouth::Happy : Mouth::Smile, p.feet[0].y -= std::max(0.f, wave(t, 6.2f)) * 3;
            break;
        }
        case Habit::Cards: {
            // Il ne respire plus… et tout s'écroule.
            const float fall = life - 4, built = std::min(4.f, std::max(0.f, t - 0.6f) / (fall - 2) * 4), part = built - std::floor(built);
            p.hold = t > life - 1 ? Hold::Nothing : Hold::Cards;
            p.prop = t < fall ? built : 5 + ease(t, fall, fall + 0.5f);
            if (t < fall - 1.3f) {
                const float reach = pulse(part, 0.1f, 0.5f, 0.75f, 0.95f);
                p.hands[1] = between({18, 18}, {41, built > 2 ? -2.f : 12.f}, reach), p.hands[0] = {-16, 20};
            } else if (t < fall) p.hands[0] = {-20, 6}, p.hands[1] = {20, 4};
            p.turn = 0.5f, p.lookX = 0.9f, p.lookY = 0.6f, p.lean = 0.05f, p.mouth = t < fall ? (t > fall - 1.3f ? Mouth::Happy : Mouth::Tongue) : Mouth::Oh;
            if (t >= fall) p.hands[0] = {-24, -30}, p.hands[1] = {24, -30}, p.fx[FxSurprise] = pulse(t, fall, fall + 0.15f, fall + 0.9f, fall + 1.2f), p.brow = -0.6f;
            if (t > fall + 1.2f) p.hands[0] = {-12, 20}, p.hands[1] = {12, 20}, p.mouth = Mouth::Sad, p.headY = 3, p.fx[FxSurprise] = 0;
            break;
        }
        case Habit::PushUps: {
            const float down = 0.5f - 0.5f * std::cos(t * (3.4f - 1.6f * ease(t, life * 0.5f, life))), lie = ease(t, 0, 0.5f) * (1 - ease(t, life - 0.9f, life - 0.4f)), tired = ease(t, life * 0.45f, life * 0.7f);
            p.turn = 0.55f * lie, p.lean = (1.17f + 0.17f * down) * lie, p.x = -46 * lie, p.y = -12 * lie, p.tilt = -0.55f * lie;
            p.feet[0] = {-8 + 10 * lie, 0}, p.feet[1] = {8 + 2 * lie, 0};
            const Pt rest[2] = {{-19, 23}, {19, 23}};
            for (int i = 0; i < 2; ++i) p.hands[i] = between(rest[i], handTo(p, {17 + float(i) * 9, -2}), lie);
            p.mouth = tired > 0.5f ? Mouth::Wavy : Mouth::Flat, p.brow = 0.5f * lie, p.fx[FxSweat] = tired * lie, p.lookX = 0.4f;
            if (t > life - 0.5f) p.mouth = Mouth::Happy;
            break;
        }
        case Habit::Yoga: {
            // L'arbre, puis le guerrier. À la fin de l'arbre, il manque de tomber.
            const float half = life * 0.55f, tree = pulse(t, 0.3f, 1.2f, half - 0.6f, half), warrior = pulse(t, half, half + 0.9f, life - 0.8f, life - 0.2f), slip = pulse(t, half - 1.5f, half - 1.2f, half - 0.8f, half - 0.4f);
            p.feet[1] = {8 - 2 * tree + 15 * warrior, -19 * tree}, p.feet[0] = {-8 + 7 * tree - 16 * warrior, 0}, p.hip = -36 + 8 * warrior;
            p.hands[0] = {-19 + 15 * tree - 21 * warrior, 23 - 16 * tree - 23 * warrior}, p.hands[1] = {19 - 15 * tree + 21 * warrior, 23 - 16 * tree - 23 * warrior};
            p.torso = 1 + 0.06f * tree, p.lean = wave(t, 1.7f) * 0.03f * tree + wave(t, 13) * 0.13f * slip, p.joy = (tree + warrior) * (1 - slip), p.mouth = slip > 0.3f ? Mouth::Oh : Mouth::Smile, p.turn = 0.5f * warrior;
            p.hands[0].x -= 22 * slip, p.hands[1].x += 22 * slip, p.hands[0].y -= 10 * slip, p.hands[1].y -= 10 * slip, p.fx[FxSweat] = slip;
            break;
        }
        case Habit::Cartwheel: {
            // Une roue d'un côté, une roue de l'autre, et on salue.
            const float go = clamp01((t - 0.5f) / 0.9f), back = clamp01((t - 1.9f) / 0.9f), roll = go < 1 ? go : 1 + back, k = go < 1 ? go : back;
            spinAround(p, (go - back) * 2 * kPi, 60);
            p.x += (go - back) * -52, p.y -= std::sin(k * kPi) * 10;
            (void)roll;
            const float open = pulse(t, 0.1f, 0.5f, 2.8f, 3.1f);
            p.feet[0].x -= 9 * open, p.feet[1].x += 9 * open, p.hands[0] = {-19 - 3 * open, 23 - 58 * open}, p.hands[1] = {19 + 3 * open, 23 - 58 * open}, p.mouth = Mouth::Happy;
            if (t > 3.2f) p.hands[0] = {-26, -20}, p.hands[1] = {26, -20}, p.joy = 1, p.fx[FxSparkle] = on;
            break;
        }
        case Habit::Laces: {
            // Le pied monte sur le bord, il s'emmêle, il recommence.
            const float knot = pulse(t, 1, 1.3f, 5.2f, 5.6f), up = pulse(t, 0.2f, 0.8f, 5.6f, 6.2f);
            p.feet[1] = {10 + 3 * up, 15 - 13 * up}, p.torso = 1 - 0.14f * up, p.headY = 7 * up, p.headX = 4 * up, p.tilt = 0.14f * up, p.lookY = 0.9f * up, p.lookX = 0.3f * up;
            p.hands[0] = between({-17, 22}, {8 + wave(t, 9) * 3.4f, 24 + wave(t, 7) * 2}, knot), p.hands[1] = between({17, 22}, {18 - wave(t, 9) * 3.4f, 24 - wave(t, 7) * 2}, knot);
            p.mouth = t > 5.4f ? Mouth::Happy : Mouth::Tongue, p.brow = t > 2.6f && t < 4 ? 0.5f : 0, p.fx[FxQuestion] = pulse(t, 2.6f, 2.8f, 3.6f, 3.9f);
            if (t > 6) p.feet[1].y -= std::fabs(wave(t, 12)) * 5;  // il l'essaie
            break;
        }
        case Habit::Sneeze: {
            // Ah… ah… ATCHOUM !
            const float rise = ease(t, 0.3f, 1.8f) * (1 - ease(t, 1.85f, 1.95f)), burst = pulse(t, 1.88f, 1.96f, 2.1f, 2.5f);
            p.hold = t > 2.8f && !ending ? Hold::Tissue : Hold::Nothing;
            p.headY = -5 * rise + 9 * burst, p.tilt = -0.14f * rise, p.torso = 1 + 0.08f * rise - 0.1f * burst, p.lean = -0.06f * rise + 0.12f * burst, p.open = 1 - 0.8f * rise - burst, p.mouth = t < 1.85f ? Mouth::Yawn : burst > 0.2f ? Mouth::Oh : Mouth::Wavy, p.brow = -0.5f * rise;
            p.hands[1] = {19 - 10 * rise - 5 * burst, 22 - 22 * rise - 30 * burst}, p.y = -7 * burst, p.fx[FxTears] = burst, p.fx[FxSurprise] = burst;
            if (t > 2.8f) p.hands[1] = {7 + wave(t, 14) * 1.5f, -12}, p.hands[0] = {-7, -10}, p.joy = 1, p.blush = 0.8f;
            break;
        }
        case Habit::Hiccups: {
            // Hic ! … hic ! Il gonfle les joues et retient son souffle.
            const float holding = pulse(t, 6, 6.5f, 8.6f, 8.9f), part = std::fmod(t + 0.2f, 1.7f), jump = t < 6 || (t > 9 && t < 9.9f) ? std::exp(-part * 7) * std::min(1.f, part * 25) : 0;
            p.y = -jump * 14, p.headY = -jump * 6, p.mouth = jump > 0.15f ? Mouth::Oh : holding > 0.3f ? Mouth::Flat : t > 9.6f ? Mouth::Happy : Mouth::Wavy, p.fx[FxSurprise] = jump > 0.3f ? 0.8f : 0;
            p.puff = holding, p.blush = holding, p.brow = -0.3f * on, p.open = 1 - 0.3f * holding, p.lookX = holding * wave(t, 5) * 0.8f;
            p.hands[1] = {19 - 17 * std::max(holding, jump), 22 - 32 * std::max(holding, jump)}, p.hands[0] = {-17 + 9 * holding, 22 - 4 * holding}, p.fx[FxSweat] = holding;
            break;
        }
        case Habit::Gum: {
            // Il mâche, la bulle gonfle… paf.
            const float grow = t < 7.6f ? 0.35f * pulse(t, 2, 3, 3.3f, 3.8f) + ease(t, 4.4f, 7.5f) : 0, pop = pulse(t, 7.6f, 7.66f, 9.4f, 9.9f);
            take(Hold::Gum), p.prop = pop > 0 ? -pop : grow;
            p.mouth = t < 2 || (t > 3.9f && t < 4.4f) || t > 9.6f ? (wave(t, 12) > 0 ? Mouth::Chew : Mouth::Smile) : pop > 0.3f ? Mouth::Oh : Mouth::Flat, p.puff = 0.6f * grow, p.lookY = 0.6f * grow, p.headY = -2 * grow;
            p.brow = -0.3f * grow, p.fx[FxSurprise] = pulse(t, 7.6f, 7.7f, 8.1f, 8.4f), p.hands[0] = {-17 - 6 * pop, 22 - 20 * pop}, p.hands[1] = {17 + 6 * pop, 22 - 20 * pop};
            dangle(p, t);
            break;
        }
        case Habit::Noodles: {
            const float part = std::fmod(t, 4), slurp = pulse(part, 1, 1.3f, 2.4f, 2.7f) * on, chew = part > 2.6f ? 1.f : 0.f;
            take(Hold::Noodles), p.prop = slurp;
            p.hands[0] = {-7, 17 - 3 * slurp}, p.hands[1] = {13 - 3 * slurp, 12 - 15 * slurp + wave(t, 9) * 2 * (1 - slurp)}, p.headY = 3 * slurp, p.lookY = 0.7f, p.mouth = slurp > 0.3f ? Mouth::Oh : chew > 0 && wave(t, 12) > 0 ? Mouth::Chew : Mouth::Smile;
            p.puff = 0.5f * chew, p.joy = pulse(part, 2.8f, 3, 3.6f, 3.9f);
            break;
        }
        case Habit::Cocoa: {
            const float sip = pulse(std::fmod(t, 5), 2.2f, 2.7f, 3.7f, 4.2f) * on, blow = pulse(std::fmod(t, 5), 0.6f, 0.9f, 1.6f, 1.9f) * on;
            take(Hold::Cocoa), p.prop = 1 - sip;
            p.hands[0] = {-11, 16 - 20 * sip - 5 * blow}, p.hands[1] = {11, 16 - 20 * sip - 5 * blow}, p.joy = std::max(sip, pulse(std::fmod(t, 5), 4.2f, 4.4f, 4.7f, 4.9f)), p.mouth = blow > 0.3f ? Mouth::Oh : Mouth::Smile, p.puff = blow * 0.5f, p.blush = ease(t, 2, 6) * 0.9f * on, p.torso = 1 - 0.04f * on, p.lookY = 0.6f;
            dangle(p, t, 0.6f);
            break;
        }
        case Habit::Stars: {
            // Il les compte du doigt, une par une, et leur dessin apparaît.
            const float count = clamp01((t - 1) / 7.5f) * 6, part = count - std::floor(count), done = ease(t, 8.6f, 9.4f);
            p.hold = ending ? Hold::Nothing : Hold::Stars, p.prop = std::floor(count) + ease(part, 0.1f, 0.35f) + done * 1.6f;
            constexpr float kAcross[] = {0, -22, -15, 0, 15, 22, 0};
            const float x = kAcross[std::min(6, int(count))];
            p.hands[1] = {34 + x * 0.2f, -42 + wave(t, 10) * 1.5f}, p.headY = -3, p.lookY = -1, p.lookX = x / 26, p.tilt = x * 0.003f, p.mouth = part < 0.4f ? Mouth::Oh : Mouth::Smile;
            if (done > 0.5f) p.hands[1] = {12, 8}, p.hands[0] = {-12, 8}, p.mouth = Mouth::Happy, p.blush = 1, p.fx[FxHearts] = pulse(t, 9.4f, 10, life - 1, life - 0.5f) * 0.8f;
            dangle(p, t);
            break;
        }
        case Habit::Plant: {
            const float pour = pulse(t, 1.2f, 1.7f, 5.6f, 6), bloom = ease(t, 6.6f, 8);
            p.hold = ending ? Hold::Nothing : Hold::Can, p.prop = 0.12f + 0.5f * ease(t, 2, 6) + 0.38f * bloom, p.propX = pour;
            p.hands[1] = {20 + 2 * pour, 16 - 27 * pour + 6 * ease(t, 6, 6.6f)}, p.hands[0] = {-15, 20}, p.turn = 0.5f, p.lookX = 0.9f, p.lookY = 0.5f, p.lean = 0.04f * pour, p.mouth = bloom > 0.5f ? Mouth::Happy : Mouth::Smile, p.joy = pulse(t, 8, 8.3f, 10, 10.4f), p.fx[FxSparkle] = bloom * on, p.blush = bloom * 0.6f;
            if (bloom > 0.5f && t > 10.4f) p.headX = 5, p.tilt = 0.12f, p.lean = 0.07f;  // il la sent
            break;
        }
        case Habit::Diary: {
            const float shut = ease(t, life - 2.4f, life - 2.1f), busy = ease(std::fmod(t, 6), 0.3f, 0.6f) * (1 - ease(std::fmod(t, 6), 4, 4.4f)) * (1 - shut);
            take(Hold::Diary), p.prop = shut;
            p.hands[0] = {-11, 16 - 3 * shut}, p.hands[1] = {7 + wave(t, 8) * 5 * busy, 14 + wave(t, 13) * 2.5f * busy}, p.headY = 2, p.tilt = -0.07f + 0.14f * (1 - busy), p.lookY = busy > 0.5f ? 0.8f : -0.6f, p.lookX = busy > 0.5f ? wave(t, 8) * 0.3f : 0.6f;
            p.blush = std::max(shut, pulse(std::fmod(t, 6), 4.2f, 4.5f, 5.6f, 5.9f)), p.mouth = busy > 0.5f ? Mouth::Tongue : Mouth::Smile, p.fx[FxHearts] = (1 - shut) * pulse(std::fmod(t, 6), 4.4f, 4.7f, 5.4f, 5.9f) * 0.7f * on;
            if (shut > 0.5f) p.lookX = wave(t, 5), p.lookY = 0, p.mouth = Mouth::Wavy, p.hands[1] = {8, 13}, p.tilt = 0;
            break;
        }
        case Habit::Fly: {
            // Elle lui tourne autour, il tape dans le vide, et elle se pose sur son nez.
            const float rest = ease(t, 7.6f, 8), off = ease(t, 9.4f, 10.4f), a = t * 2.4f;
            p.hold = t > 10.5f ? Hold::Nothing : Hold::Fly, p.prop = rest * (1 - off);
            p.propX = (std::sin(a) * 42 + std::sin(a * 2.7f) * 12) * (1 - rest) + p.turn * 6 + 90 * off, p.propY = (-14 + std::cos(a * 1.6f) * 24) * (1 - rest) + 6 * rest - 70 * off;
            const float clap = t < 7.4f ? pulse(std::fmod(t, 1.9f), 1.2f, 1.34f, 1.44f, 1.7f) : 0, x = std::clamp(p.propX * 0.55f, -24.f, 24.f);
            p.hands[0] = {x - 20 + 17 * clap, -20 + p.propY * 0.3f}, p.hands[1] = {x + 20 - 17 * clap, -20 + p.propY * 0.3f}, p.lookX = std::clamp(p.propX / 40, -1.f, 1.f), p.lookY = std::clamp(p.propY / 30, -1.f, 1.f), p.turn = p.lookX * 0.4f, p.y = -12 * clap, p.brow = 0.6f * (1 - rest), p.mouth = clap > 0.5f ? Mouth::Oh : Mouth::Flat;
            if (rest > 0.5f) p.hands[0] = {-19, 20}, p.hands[1] = {19, 20}, p.turn = 0, p.lookX = 0, p.lookY = 0.4f, p.brow = -0.3f, p.mouth = Mouth::Wavy;
            if (off > 0.3f) p.lookX = 1, p.lookY = -0.5f, p.hands[1] = {30, -18 + wave(t, 12) * 6}, p.brow = 0.6f, p.mouth = Mouth::Grump;
            break;
        }
        case Habit::Sweep: {
            const float s = wave(t, 3.4f), lift = std::max(0.f, std::cos(t * 3.4f));
            take(Hold::Broom), p.propX = 24 + s * 20;
            p.hands[1] = {16 + s * 7, 16}, p.hands[0] = {6 + s * 3, -3}, p.lean = s * 0.06f, p.turn = 0.35f, p.lookX = 0.6f, p.lookY = 0.8f, p.x = s * 3, p.propY = lift, p.mouth = std::fmod(t, 7) > 4 ? Mouth::Happy : Mouth::Smile, p.fx[FxNotes] = std::fmod(t, 7) > 4 ? on * 0.8f : 0;
            break;
        }
        case Habit::NodOff: {
            // La tête tombe, remonte, retombe… et il sursaute.
            const float nod = t < 6 ? std::max(0.f, pulse(t, 0.6f, 2, 2.1f, 2.4f) * 0.6f + ease(t, 2.9f, 5.4f)) : 0, start = pulse(t, 6, 6.1f, 6.6f, 7);
            p.headY = 9 * nod - 4 * start, p.tilt = 0.24f * nod, p.headX = 3 * nod, p.open = 1 - nod, p.mouth = t < 6 ? (nod > 0.5f ? Mouth::Sleep : Mouth::Smile) : start > 0.2f ? Mouth::Oh : Mouth::Smile, p.fx[FxZzz] = pulse(t, 4, 4.6f, 5.8f, 6), p.y = -12 * start, p.fx[FxSurprise] = start;
            p.hands[0] = {-15 - 9 * start, 22 - 22 * start}, p.hands[1] = {15 + 9 * start, 22 - 22 * start};
            if (t > 7) p.lookX = wave(t, 4), p.turn = wave(t, 4) * 0.4f, p.blush = on;  // personne n'a rien vu
            break;
        }
        case Habit::Wish: {
            const float pray = pulse(t, 2.6f, 3, 6.2f, 6.6f), fly = clamp01((t - 0.7f) / 1.9f);
            p.hold = t > 3 ? Hold::Nothing : Hold::Wish, p.prop = fly;
            p.lookX = fly * 2 - 1, p.turn = (fly * 2 - 1) * 0.5f * (1 - pray), p.lookY = -1 + pray, p.mouth = pray > 0.4f ? Mouth::Smile : Mouth::Oh, p.headY = -3 + 5 * pray;
            p.hands[0] = {-17 + 14 * pray, 22 - 15 * pray}, p.hands[1] = {17 - 14 * pray, 22 - 15 * pray}, p.joy = pray, p.blush = pray, p.fx[FxSparkle] = pray;
            if (t < 2.6f) p.hands[1] = {26, -26};
            if (t > 6.7f) p.mouth = Mouth::Happy, p.lookX = 0, p.turn = 0;
            break;
        }
        case Habit::Saucer: {
            // Elle arrive, l'emmène un peu, réfléchit, et le repose.
            const float beam = pulse(t, 1.8f, 2.2f, 7.4f, 7.9f), lift = pulse(t, 2.3f, 3.6f, 6, 7.3f), off = ease(t, 8, 9);
            p.hold = t > 9 ? Hold::Nothing : Hold::Saucer, p.prop = beam, p.propX = 64 * (1 - ease(t, 0.3f, 1.7f)) - 90 * off, p.propY = wave(t, 2.2f) * 3;
            p.y = -22 * lift + wave(t, 3) * 2 * lift, p.lean = wave(t, 1.6f) * 0.16f * lift, p.feet[0] = {-9 - 3 * lift, wave(t, 6) * 4 * lift}, p.feet[1] = {9 + 3 * lift, -wave(t, 6) * 4 * lift}, p.hands[0] = {-19 - 7 * lift, 23 - 37 * lift + wave(t, 7) * 5 * lift}, p.hands[1] = {19 + 7 * lift, 23 - 37 * lift - wave(t, 7) * 5 * lift};
            p.lookY = -1 + 1 * ease(t, 9, 9.4f), p.lookX = std::clamp(p.propX / 50, -1.f, 1.f), p.mouth = t > 9 ? Mouth::Happy : Mouth::Oh, p.brow = -0.4f * (1 - ease(t, 9, 9.3f)), p.fx[FxSurprise] = pulse(t, 0.5f, 0.7f, 1.4f, 1.7f);
            if (t > 9) p.hands[1] = {34 + wave(t, 12) * 5, -22}, p.lookX = 0;
            break;
        }
        case Habit::Egg: {
            const float out = ease(t, 6.6f, 7.2f), gone = ease(t, 10.6f, 11.2f);
            p.hold = t > 11.4f ? Hold::Nothing : Hold::Egg;
            p.prop = ease(t, 1, 4) + ease(t, 4.6f, 5) + out + gone;
            p.turn = 0.5f, p.lookX = 0.9f, p.lookY = 0.5f, p.lean = 0.05f, p.mouth = out > 0.3f ? Mouth::Happy : t > 1.5f ? Mouth::Oh : Mouth::Smile, p.fx[FxQuestion] = pulse(t, 1.6f, 1.9f, 3.6f, 4), p.fx[FxSurprise] = pulse(t, 4.6f, 4.7f, 5.3f, 5.6f), p.fx[FxHearts] = pulse(t, 7.4f, 7.8f, 10.2f, 10.6f), p.blush = out;
            p.hands[1] = out > 0.3f ? Pt{28, 14 + std::fabs(wave(t, 6)) * 4} : Pt{22, 12};
            if (gone > 0.4f) p.hands[1] = {31 + wave(t, 12) * 5, -20}, p.mouth = Mouth::Smile, p.brow = -0.3f;
            break;
        }
        case Habit::Surprise: {
            const float shake = pulse(t, 0.6f, 0.8f, 2, 2.2f), open = ease(t, 2.8f, 3.4f);
            take(Hold::Parcel), p.prop = open;
            p.hands[0] = {-14, 16 - std::fabs(wave(t, 14)) * 5 * shake + 6 * open}, p.hands[1] = {14 + 4 * open, 16 - std::fabs(wave(t, 14)) * 5 * shake + 6 * open}, p.tilt = 0.14f * shake, p.lookY = 0.6f - open, p.mouth = open > 0.3f ? Mouth::Happy : Mouth::Oh, p.joy = pulse(t, 4, 4.3f, 6, 6.4f), p.fx[FxSparkle] = open * on, p.fx[FxHearts] = pulse(t, 4, 4.5f, 6, 6.5f);
            break;
        }
        case Habit::Inspect: {
            // Sa loupe passe de gauche à droite, puis devant son œil : il a trouvé.
            const float sweep = wave(t, 2.1f), close = pulse(t, 4.6f, 5, 6.6f, 7), found = ease(t, 7, 7.3f);
            take(Hold::Loupe);
            p.hands[1] = between({20 + sweep * 9, 6 - std::fabs(wave(t, 4.2f)) * 2}, {15, -13}, close), p.hands[0] = {-16, 20};
            p.turn = 0.25f + 0.3f * sweep * (1 - close), p.lookX = 0.8f * (1 - close), p.lookY = 0.7f * (1 - close), p.headY = 2 * (1 - close), p.lean = 0.05f + 0.04f * sweep;
            p.brow = 0.25f * (1 - found), p.mouth = found > 0.5f ? Mouth::Happy : Mouth::Flat, p.fx[FxQuestion] = pulse(t, 1, 1.4f, 3.6f, 4) * on;
            dangle(p, t, 0.5f);
            break;
        }
        case Habit::Conduct: {
            // Un grand geste de baguette, comme un chef d'orchestre, et les fenêtres obéissent.
            const float sweep = ease(t, 0.15f, 1.1f), proud = ease(t, 1.5f, 1.9f);
            take(Hold::Wand);
            p.hands[1] = {28 - 46 * sweep * (1 - proud) - 4 * proud, -8 - 26 * std::sin(sweep * kPi) - 14 * proud}, p.hands[0] = {-22, 14 - 20 * std::sin(sweep * kPi)};
            p.lean = 0.07f * (1 - 2 * sweep) * (1 - proud), p.turn = (0.5f - sweep) * (1 - proud), p.lookX = (0.8f - 1.6f * sweep) * (1 - proud), p.lookY = -0.5f * (1 - proud);
            p.mouth = proud > 0.4f ? Mouth::Happy : Mouth::Oh, p.joy = proud, p.fx[FxSparkle] = pulse(t, 0.2f, 0.5f, 2, 2.6f) * on;
            dangle(p, t, 0.5f);
            break;
        }
        case Habit::Hush: {
            // Un doigt sur la bouche, un clin d'œil complice.
            const float up = pulse(t, 0.1f, 0.5f, 2.5f, 2.9f);
            p.hands[1] = between({17, 21}, {3, -17}, up), p.hands[0] = {-17, 21};
            p.turn = 0.12f * up, p.tilt = 0.08f * up, p.lean = 0.05f * up, p.lookX = 0.3f * up, p.mouth = up > 0.5f ? Mouth::Oh : Mouth::Happy, p.brow = -0.2f * up;
            p.open = 1 - 0.5f * pulse(t, 1.2f, 1.3f, 1.7f, 1.8f);
            break;
        }
        case Habit::Wipe: {
            // De grands gestes de chiffon devant lui, puis tout brille.
            const float rub = pulse(t, 0.3f, 0.7f, 7, 7.4f), done = ease(t, 7.3f, 7.7f);
            take(Hold::Cloth);
            p.hands[1] = {8 + wave(t, 7) * 15 * rub, 14 + std::cos(t * 14) * 3 * rub}, p.hands[0] = {-5 + wave(t, 7) * 15 * rub, 15 + std::cos(t * 14) * 3 * rub};
            p.lean = 0.07f * wave(t, 7) * rub, p.lookX = 0.7f * wave(t, 7) * rub, p.lookY = 0.7f * (1 - done), p.headY = 2 * (1 - done), p.mouth = done > 0.5f ? Mouth::Happy : Mouth::Flat, p.joy = done, p.fx[FxSparkle] = done * on;
            dangle(p, t, 0.5f);
            break;
        }
        default: break;
    }
}

}  // namespace grib
