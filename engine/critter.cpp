#include "critter.h"

#include <algorithm>
#include <cmath>

#include "critter_build.h"

// Ce que fait l'animal. Son dessin est dans critter_draw.cpp, sa garde-robe dans critter_wear.cpp.
namespace grib {
namespace {

constexpr float kPi = 3.14159265f;
constexpr float kBeside = 56;   // sa place, à côté de son maître
constexpr float kLeash = 64;    // jamais plus loin : il sortirait du dessin
constexpr float kNeeds = 84;    // la place qu'il lui faut de ce côté-là

constexpr Build kBuilds[kSpecies] = {
    // tailles, tronc, joues, crâne, menton, mâchoire, cou, yeux, tête en marchant, ventre en marchant, oreilles
    {{0.64f, 0.84f, 1.02f}, 11.5f, 13, 17.5f, 14, 13, 0.743f, 32, 7.6f, {11, -28}, 15, 8, false, false},
    {{0.64f, 0.86f, 1.06f}, 12, 13.5f, 17, 13.5f, 13.5f, 0.72f, 33, 7.4f, {12, -29}, 16, 1, false, false},
    {{0.56f, 0.72f, 0.88f}, 11.5f, 12.5f, 15.5f, 13, 12.5f, 0.76f, 31, 7, {10, -27}, 14, 26, false, false},
    {{0.56f, 0.68f, 0.8f}, 13.5f, 13, 18.5f, 14, 13, 0.743f, 32, 7.6f, {11, -28}, 15, 4, false, false},
    {{0.62f, 0.82f, 1}, 11, 13, 18, 13.5f, 14, 0.56f, 32, 8, {12, -27}, 15, 11, false, false},
    {{0.64f, 0.86f, 1.08f}, 15, 14, 19, 15, 13, 0.79f, 34, 8.2f, {12, -28}, 15, 4, false, false},
    {{0.58f, 0.76f, 0.94f}, 13, 16, 15.5f, 14, 12.5f, 0.78f, 37, 6.6f, {0, -37}, 15, 3, true, false},
    {{0.56f, 0.74f, 0.92f}, 13.5f, 15, 17.5f, 14.5f, 13, 0.78f, 35, 7.2f, {0, -35}, 15, 8, true, true},
    {{0.56f, 0.72f, 0.88f}, 12, 11.5f, 14.5f, 13, 12, 0.79f, 29, 6.4f, {21, -20}, 12, 1, false, false},
    {{0.58f, 0.76f, 0.94f}, 10.5f, 12, 19.5f, 12.5f, 11.5f, 0.8f, 29, 10.4f, {12, -24}, 13, 3, false, false},
    {{0.64f, 0.86f, 1.08f}, 11.5f, 14, 15.5f, 13.5f, 14.5f, 0.8f, 36, 8, {14, -36}, 20, 17, false, false},
    {{0.62f, 0.84f, 1}, 11.5f, 13, 17.5f, 14, 13, 0.743f, 32, 7.6f, {11, -28}, 15, 9, false, true},
};

float blend(float a, float b, float k) { return a + (b - a) * k; }
float wave(float t, float speed) { return std::sin(t * speed); }

// Le dessus de la tête du maître, et de combien elle penche.
Pt crown(const Pose& p, float& angle) {
    const float headX = p.turn * 3.5f + p.headX, headY = p.hip - 27 * p.torso - 31 + p.headY;
    const float x = headX + std::sin(p.tilt) * 26, y = (headY - std::cos(p.tilt) * 26) * p.squash;
    angle = p.lean + p.tilt;
    const float c = std::cos(p.lean), s = std::sin(p.lean);
    return {p.x + x * c - y * s, -(p.y + x * s + y * c)};
}

}  // namespace

const Build& buildOf(Species species) { return kBuilds[std::max(int(species), 1) - 1]; }

void Critter::become(Species species, const Dress& dress, float care) {
    if (species != species_) placed_ = false, do_ = Do::Rest, seconds_ = 2, start_ = now_, where_ = Where::Ground, jump_ = 1;
    species_ = species;
    dress_ = dress;
    for (int i = 0; i < kSlots; ++i) dress_.what[i] = std::uint8_t(std::min(int(dress_.what[i]), kChoices[i] - 1)), dress_.tint[i] = std::uint8_t(std::min(int(dress_.tint[i]), kTints - 1));
    stage_ = care >= kGrownAt[2] ? 2 : care >= kGrownAt[1] ? 1 : 0;
    if (!placed_) size_ = species == Species::None ? 0 : buildOf(species).sizes[stage_];
}

float roll(std::uint32_t& state) {
    state ^= state << 13, state ^= state >> 17, state ^= state << 5;
    return float(state >> 8) / 16777216.f;
}

float Critter::random() { return roll(random_); }

void Critter::begin(Do what, float seconds, double now) {
    do_ = what, seconds_ = seconds, start_ = now;
}

void Critter::choose(const Around& a) {
    if (a.asleep) return begin(Do::Nap, 6 + random() * 5, a.now);
    const float dice = random();
    if (a.sad && dice < 0.6f) return begin(Do::Love, 3, a.now);
    if (where_ != Where::Ground || speed_ > 8) return begin(Do::Rest, 1.5f, a.now);
    if (dice < 0.34f) begin(Do::Rest, 3 + random() * 6, a.now);
    else if (dice < 0.54f) begin(Do::Look, 3, a.now);
    else if (dice < 0.7f) begin(Do::Groom, 4, a.now);
    else if (dice < 0.8f) begin(Do::Nap, 14 + random() * 16, a.now);
    else if (dice < 0.93f) begin(Do::Play, 7, a.now);
    else if (stage_ > 0) begin(stage_ > 1 && random() < 0.5f ? Do::BigTrick : Do::Trick, 3.2f, a.now);
    else begin(Do::Look, 3, a.now);
}

void Critter::update(const Around& a) {
    now_ = a.now;
    if (species_ == Species::None) return;
    const Build& build = buildOf(species_);
    const float step = a.step, moved = placed_ ? a.x - lastX_ - a.drift : 0;
    lastX_ = a.x;
    size_ += (build.sizes[stage_] - size_) * (1 - std::exp(-step * 5));

    // De quel côté ? Derrière lui quand il marche ; sinon là où il y a de la place.
    if (a.pace > 20 && !a.carried) side_ = -a.facing;
    const bool left = a.roomLeft > kNeeds, right = a.roomRight > kNeeds;
    if (side_ > 0 && !right && left) side_ = -1;
    if (side_ < 0 && !left && right) side_ = 1;

    const bool up = a.carried || (!left && !right);
    Where there = !up ? Where::Ground : build.winged && stage_ > 0 && !a.gliding && (left || right) ? Where::Fly : Where::Ride;
    const bool cuddled = a.asleep && a.lying;  // il dort sur la couverture, au pied du lit
    if (!placed_ || a.still) {
        placed_ = true, where_ = there, jump_ = 1;
        x_ = side_ * kBeside, y_ = 0;
    } else if (there != where_) {
        where_ = there;
        fromX_ = x_, fromY_ = y_, jump_ = 0;
        if (there == Where::Ground) way_ = -side_;
        if (do_ != Do::Rest) begin(Do::Rest, 1.5f, a.now);
    }

    float goalX = side_ * kBeside, goalY = 0, angle = 0;
    if (where_ == Where::Ride) {
        if (a.gliding) goalX = a.pose.x + a.pose.hands[0].x - 6, goalY = -(a.pose.hip - 27 + a.pose.hands[0].y) - 12, angle = a.pose.lean;
        else {
            const Pt top = crown(a.pose, angle);
            goalX = top.x, goalY = top.y;
        }
    } else if (where_ == Where::Fly) {
        goalX = side_ * 57, goalY = 66 + wave(float(std::fmod(a.now, 1000)), 3) * 5;
    } else if (cuddled) {
        goalX = a.pose.x + 32, goalY = 27;
    } else if (a.asleep) goalX = side_ * 40;

    if (jump_ < 1) {
        jump_ = std::min(1.f, jump_ + step / 0.38f);
        const float k = ease(jump_, 0, 1);
        x_ = blend(fromX_, goalX, k), y_ = blend(fromY_, goalY, k) + std::sin(k * kPi) * (build.winged ? 10.f : 24.f);
        speed_ = 0;
    } else if (where_ == Where::Ground) {
        // Il reste où il est pendant que son maître avance, puis trotte pour le rattraper.
        x_ = std::clamp(x_ - moved, -kLeash, kLeash);
        const float gap = goalX - x_, run = std::min(std::fabs(gap) * 5, 70.f);
        const bool needs = std::fabs(gap) > 1.2f;
        const float advance = needs ? std::copysign(std::min(std::fabs(gap), run * step), gap) : 0;
        x_ += advance;
        y_ += (goalY - y_) * (1 - std::exp(-step * 9));
        const float real = step > 0 ? (moved + advance) / step : 0;
        speed_ += (std::min(std::fabs(real), 400.f) - speed_) * (1 - std::exp(-step * 10));
        gait_ = std::fmod(gait_ + std::fabs(moved + advance) / (18 * std::max(size_, 0.3f)), 4.f);
        if (std::fabs(real) > 12) way_ = real > 0 ? 1.f : -1.f;
        else if (speed_ < 6 && std::fabs(gap) < 3) way_ = -side_;  // il regarde son maître
    } else {
        const float k = where_ == Where::Ride ? 1 : 1 - std::exp(-step * 7);
        x_ = std::clamp(where_ == Where::Ride ? goalX : blend(x_, goalX, k), -72.f, 72.f), y_ = blend(y_, goalY, k);
        speed_ = 0;
        if (where_ == Where::Fly) way_ = a.pace > 20 ? a.facing : -side_;
    }
    angle_ += (angle - angle_) * (where_ == Where::Ride ? 1 : 1 - std::exp(-step * 9));
    wing_ += ((where_ == Where::Fly ? 1.f : 0.f) - wing_) * (1 - std::exp(-step * 8));

    // Réveillé avec lui, ou quand on le fait bouger.
    if (do_ == Do::Nap && !a.asleep && (speed_ > 20 || where_ != Where::Ground)) begin(Do::Rest, 2, a.now);
    // Il s'endort avec son maître, mais finit d'abord ce qu'on lui a demandé.
    if (a.asleep && (do_ == Do::Rest || do_ == Do::Look || do_ == Do::Groom)) begin(Do::Nap, 8, a.now);
    if (float(a.now - start_) >= seconds_) {
        if (do_ == Do::Nap && a.asleep) start_ = a.now;
        else choose(a);
    }

    const Shape goal = wanted(a, float(a.now - start_));
    const float k = 1 - std::exp(-step * 13);
    for (float Shape::*n : {&Shape::walk, &Shape::curl, &Shape::rear, &Shape::headX, &Shape::headY, &Shape::tilt, &Shape::open, &Shape::joy, &Shape::mouth, &Shape::puff, &Shape::paw,
                            &Shape::lookX, &Shape::lookY, &Shape::ears, &Shape::tuck})
        shape_.*n += (goal.*n - shape_.*n) * k;
    for (float Shape::*n : {&Shape::roll, &Shape::hop, &Shape::slide, &Shape::turn, &Shape::face}) shape_.*n = goal.*n;
}

Critter::Shape Critter::wanted(const Around& a, float t) const {
    const Build& build = buildOf(species_);
    Shape s;
    const float in = std::min(ease(t, 0, 0.3f), 1 - ease(t, seconds_ - 0.3f, seconds_));
    const float clock = float(std::fmod(a.now, 1000)), pace = clamp01((speed_ - 4) / 14);
    if (!build.upright) s.walk = pace;
    // Chacun sa démarche : le lapin bondit, les oiseaux se dandinent.
    if (species_ == Species::Rabbit) s.hop = std::fabs(wave(gait_, kPi / 2)) * 8 * pace;
    if (build.upright) s.roll = wave(gait_, kPi / 2) * 0.13f * pace, s.hop = std::fabs(wave(gait_, kPi / 2)) * 2 * pace, s.headX = 2 * pace;
    if (species_ == Species::Unicorn) s.headY = wave(gait_, kPi) * 1.5f * pace;
    if (where_ == Where::Fly) s.walk = build.upright ? 0 : 0.75f, s.headY = -2;
    if (where_ == Where::Ride) s.mouth = a.gliding ? 0.6f : 0;
    // Il cligne des yeux à son rythme.
    if (std::fmod(clock, 3.7f) < 0.13f) s.open = 0.05f;
    if (a.cursor && do_ != Do::Nap) {
        const float dx = a.cursorX - x_, dy = a.cursorY - y_ - 25, far = std::hypot(dx, dy) + 40;
        s.lookX = dx / far * way_, s.lookY = -dy / far;
    }
    if (a.music && do_ == Do::Rest && where_ != Where::Fly) {
        const float side = std::sin(float(std::fmod(a.beat, 64)) * kPi);
        s.tilt = side * 0.16f, s.headX += side * 1.5f, s.headY += std::fabs(std::cos(float(std::fmod(a.beat, 64)) * kPi)) * 2;
    }
    const bool holds = species_ == Species::Hamster || species_ == Species::Rabbit || species_ == Species::Panda;
    switch (do_) {
        case Do::Rest: break;
        case Do::Look: {
            const float side = pulse(t, 0.1f, 0.4f, 1.1f, 1.4f) - pulse(t, 1.4f, 1.8f, 2.5f, 2.9f);
            s.headX += side * 3, s.tilt = side * 0.14f, s.lookX = side;
            break;
        }
        case Do::Groom:
            // Il se débarbouille d'une patte.
            s.paw = in * (0.7f + 0.3f * wave(t, 9)), s.tilt = -0.14f * in, s.headY = 2 * in + wave(t, 9) * 0.8f * in, s.joy = in;
            break;
        case Do::Nap:
            s.curl = build.upright ? 0 : 1 - s.walk, s.open = 0, s.headY = wave(clock, 1.6f) * 0.8f + (build.upright ? 4.f : 0.f);
            if (build.upright) s.tilt = 0.12f;
            if (species_ == Species::Turtle) s.tuck = 0.45f;  // la tête au bord de sa carapace
            break;
        case Do::Eat:
            s.headY = (holds ? 1 : 6) * in + std::fabs(wave(t, 9)) * 2 * in, s.headX = holds ? 0 : 5 * in, s.joy = t > seconds_ * 0.6f ? 1 : 0, s.lookY = 0.9f;
            s.mouth = wave(t, 13) > 0 ? 0.8f : 0, s.puff = species_ == Species::Hamster ? in * ease(t, 0.5f, 2.5f) : 0.3f * in, s.paw = holds ? 1.f : 0;
            break;
        case Do::Love: s.joy = in, s.tilt = wave(t, 5) * 0.12f * in, s.headY = -1.5f * in, s.mouth = in * 0.7f, s.hop = std::fabs(wave(t, 7)) * 3 * in; break;
        case Do::Play: play(s, t, in); break;
        case Do::Trick: case Do::BigTrick: trick(s, t, in); break;
        case Do::Grow: s.rear = in, s.joy = in, s.mouth = 0.8f, s.hop = std::fabs(wave(t, 7)) * 9 * in; break;
    }
    return s;
}

// Son jeu préféré.
void Critter::play(Shape& s, float t, float in) const {
    switch (species_) {
        case Species::Cat: {  // une pelote
            const float leap = std::max(0.f, wave(t, 4.2f));
            s.walk = std::max(s.walk, in), s.hop = leap * 9 * in, s.headY = 5 * in * (1 - leap), s.mouth = 0.5f, s.lookY = 0.6f;
            break;
        }
        case Species::Dog:  // un ballon
            s.walk = std::max(s.walk, in), s.hop = std::fabs(wave(t, 4.4f)) * 8 * in, s.headY = -2 * in, s.mouth = 1, s.lookX = 0.8f, s.lookY = -0.5f * std::fabs(wave(t, 4.4f));
            break;
        case Species::Rabbit:  // la corde à sauter
            s.hop = std::max(0.f, std::cos(t * 6.6f)) * 13 * in, s.rear = 0.6f * in, s.joy = in, s.mouth = 0.6f;
            break;
        case Species::Hamster: s.walk = std::max(s.walk, in), s.mouth = 0.6f; break;  // sa roue
        case Species::Fox:  // un papillon
            s.hop = std::max(0.f, wave(t, 3.1f)) * 13 * in, s.rear = 0.7f * in, s.headY = -3 * in, s.lookX = wave(t, 2.1f), s.lookY = -1, s.mouth = 0.5f;
            break;
        case Species::Panda:  // un bâton de bambou
            s.paw = in * (1.1f + 0.2f * wave(t, 7)), s.rear = 0.4f * in, s.tilt = 0.08f * wave(t, 3.5f) * in, s.joy = in, s.mouth = 0.6f;
            break;
        case Species::Penguin: {  // une glissade sur le ventre
            const float down = pulse(t, 0.2f, 0.7f, seconds_ - 0.8f, seconds_ - 0.3f);
            s.roll = 1.5f * down, s.hop = -4 * down, s.slide = wave(t, 2.2f) * 14 * in, s.joy = in, s.mouth = 0.8f;
            break;
        }
        case Species::Owl:  // une étoile filante
            s.hop = std::fabs(wave(t, 3.4f)) * 10 * in, s.headY = -2 * in, s.lookX = wave(t, 1.7f), s.lookY = -1, s.mouth = 0.6f;
            break;
        case Species::Turtle:  // une planche à roulettes
            s.hop = 8 * in + pulse(std::fmod(t, 3.3f), 2.1f, 2.45f, 2.45f, 2.85f) * 14, s.slide = wave(t, 1.9f) * 15 * in, s.roll = wave(t, 1.9f) * -0.07f, s.joy = in, s.mouth = 0.6f;
            break;
        case Species::Axolotl:  // des bulles
            s.headY = -2 * in, s.tilt = wave(t, 2) * 0.1f * in, s.mouth = std::fmod(t, 1.2f) < 0.5f ? 1.f : 0.f, s.puff = std::fmod(t, 1.2f) > 0.5f ? 0.8f : 0;
            break;
        case Species::Unicorn:  // un galop sur l'arc-en-ciel
            s.walk = std::max(s.walk, in), s.hop = std::fabs(wave(t, 3.6f)) * 13 * in, s.headY = -2 * in, s.mouth = 0.6f;
            break;
        case Species::Dragon: s.walk = 0, s.headY = -2 * in, s.mouth = std::fmod(t, 1.6f) < 0.8f ? 1.f : 0.f; break;  // des flammes
        default: break;
    }
}

// Le premier tour vient avec la deuxième taille, le grand tour avec la dernière.
void Critter::trick(Shape& s, float t, float in) const {
    const bool big = do_ == Do::BigTrick;
    const float circle = 2 * kPi;
    switch (species_) {
        case Species::Cat:
            if (big) s.paw = in * (1.5f + 0.25f * wave(t, 8)), s.joy = in, s.mouth = 0.6f;  // il salue
            else s.roll = pulse(t, 0.3f, 0.8f, 2.2f, 2.8f) * kPi * 0.94f, s.hop = 15 * std::sin(s.roll / 2) + 5 * pulse(t, 0.3f, 0.5f, 0.6f, 0.8f), s.joy = in, s.mouth = 0.7f;  // sur le dos
            break;
        case Species::Dog:
            if (big) s.rear = in, s.paw = in * (1.2f + 0.3f * wave(t, 9)), s.hop = std::fabs(wave(t, 6)) * 4 * in, s.mouth = 1, s.joy = in;  // il fait le beau
            else s.walk = in, s.turn = ease(t, 0.3f, 2.8f) * circle * 4, s.hop = std::fabs(wave(t, 10)) * 4 * in, s.mouth = 0.9f;               // il court après sa queue
            break;
        case Species::Rabbit:
            if (big) s.ears = pulse(t, 0.2f, 0.5f, 1.6f, 1.75f), s.joy = t > 1.7f ? in : 0, s.mouth = t > 1.7f ? 1.f : 0, s.hop = pulse(t, 1.65f, 1.9f, 1.9f, 2.2f) * 13;  // coucou !
            else {
                const float leap = std::sin(ease(t, 0.3f, 1.4f) * kPi) + std::sin(ease(t, 1.6f, 2.7f) * kPi);
                s.walk = in, s.hop = leap * 27, s.roll = 0.5f * std::sin(ease(t, 0.3f, 1.4f) * circle) - 0.5f * std::sin(ease(t, 1.6f, 2.7f) * circle), s.joy = in, s.mouth = 0.7f;
            }
            break;
        case Species::Hamster:
            if (big) s.rear = in, s.tilt = wave(t, 9) * 0.14f * in, s.hop = std::fabs(wave(t, 9)) * 5 * in, s.joy = in, s.mouth = 0.6f;  // il danse debout
            else s.roll = ease(t, 0.4f, 1.3f) * circle, s.hop = pulse(t, 0.4f, 0.85f, 0.85f, 1.3f) * 20, s.joy = t > 1.3f ? in : 0, s.rear = t > 1.3f ? in : 0;
            break;
        case Species::Fox:
            if (big) s.curl = in, s.roll = ease(t, 0.4f, 2.7f) * circle * 4, s.hop = 9 * in + 6 * std::fabs(wave(t, 5)) * in, s.joy = in;  // une toupie rousse
            else {                                                                                                                      // il plonge le nez dans les feuilles
                const float dive = pulse(t, 0.95f, 1.3f, 2.1f, 2.4f);
                s.walk = in, s.hop = std::sin(ease(t, 0.4f, 1.35f) * kPi) * 32 + 4 * dive, s.roll = 1.15f * dive - 0.45f * pulse(t, 0.4f, 0.6f, 0.75f, 0.95f), s.joy = t > 2.3f ? in : 0;
            }
            break;
        case Species::Panda:
            if (big) s.rear = in, s.paw = in * (0.9f + 0.9f * (wave(t, 6.5f) > 0 ? 1.f : 0.f)), s.tilt = 0.12f * wave(t, 6.5f) * in, s.hop = std::max(0.f, wave(t, 6.5f)) * 8 * in, s.mouth = 0.8f;  // kung-fu
            else s.curl = pulse(t, 0.3f, 0.5f, 1.4f, 1.7f) * 0.7f, s.roll = ease(t, 0.4f, 1.6f) * circle, s.slide = (ease(t, 0.4f, 1.6f) - ease(t, 2.1f, 2.9f)) * 15, s.joy = t > 1.6f ? in : 0, s.mouth = 0.6f;
            break;
        case Species::Penguin:
            if (big) s.lookX = 0.6f, s.lookY = t < 1.5f ? -1.f : 0.f, s.mouth = t > 0.9f && t < 1.5f ? 1.f : 0, s.hop = pulse(t, 0.9f, 1.3f, 1.35f, 1.7f) * 15, s.joy = t > 1.6f ? in : 0, s.puff = t > 1.5f ? in : 0;  // il attrape un poisson
            else s.turn = ease(t, 0.3f, 2.8f) * circle * 4, s.hop = 3 * in, s.rear = 0.5f * in, s.joy = in;  // une pirouette
            break;
        case Species::Owl:
            if (big) s.hop = (34 + 16 * wave(t, 6)) * in, s.roll = ease(t, 0.8f, 2.2f) * circle, s.mouth = 0.8f;  // un looping
            else s.face = ease(t, 0.4f, 2.6f) * circle * 2;                                                     // la tête fait le tour
            break;
        case Species::Turtle:
            if (big) s.roll = pulse(t, 0.2f, 0.6f, 2.6f, 3) * kPi, s.turn = ease(t, 0.5f, 2.7f) * circle * 5, s.tuck = s.curl = in, s.hop = -7 * pulse(t, 0.2f, 0.6f, 2.6f, 3);  // sa carapace en toupie
            else s.tuck = s.curl = pulse(t, 0.2f, 0.5f, 1.7f, 1.85f), s.joy = t > 1.8f ? in : 0, s.mouth = t > 1.8f ? 1.f : 0, s.hop = pulse(t, 1.75f, 2, 2, 2.3f) * 9;                   // cache-cache
            break;
        case Species::Axolotl:
            if (big) s.hop = (22 + 3 * wave(t, 3)) * in, s.roll = wave(t, 2.2f) * 0.35f * in, s.joy = in, s.mouth = 0.7f;  // dans une bulle géante
            else s.walk = in, s.hop = (24 + 6 * wave(t, 5)) * in, s.slide = wave(t, 2.6f) * 15 * in, s.roll = wave(t, 5) * 0.25f * in, s.joy = in, s.mouth = 0.6f;  // il nage dans l'air
            break;
        case Species::Unicorn:
            if (big) s.walk = in, s.hop = (28 + 7 * wave(t, 7)) * in, s.roll = 0.14f * wave(t, 7) * in, s.slide = wave(t, 2) * 10 * in, s.joy = in, s.mouth = 0.7f;  // au galop dans les étoiles
            else s.headY = -2 * in, s.tilt = -0.14f * in, s.joy = t > 1.6f ? in : 0, s.mouth = 0.6f;                                                                // un arc-en-ciel
            break;
        case Species::Dragon:
            if (big) s.walk = in * 0.8f, s.hop = (34 + 16 * wave(t, 6)) * in, s.roll = ease(t, 0.8f, 2.2f) * circle, s.mouth = 0.8f;  // un looping
            else s.headY = -3 * in, s.mouth = std::fmod(t, 0.9f) < 0.4f ? 1.f : 0.3f;                                               // des ronds de fumée
            break;
        default: break;
    }
}

bool Critter::touches(float x, float y) const {
    if (species_ == Species::None) return false;
    const float w = (19 + 4 * shape_.walk) * size_ + 3, h = 24 * size_ + 3;
    const float dx = (x - x_) / w, dy = (y - y_ - shape_.hop - 21 * size_) / h;
    return dx * dx + dy * dy < 1;
}

}  // namespace grib
