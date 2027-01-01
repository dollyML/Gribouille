#include "critter.h"

#include <algorithm>
#include <cmath>

namespace grib {
namespace {

constexpr float kPi = 3.14159265f;
constexpr float kBeside = 56;   // sa place, à côté de son maître
constexpr float kLeash = 64;    // jamais plus loin : il sortirait du dessin
constexpr float kNeeds = 84;    // la place qu'il lui faut de ce côté-là
constexpr float kSizes[kSpecies][kStages] = {{0.64f, 0.84f, 1.02f}, {0.56f, 0.68f, 0.8f}, {0.62f, 0.84f, 1}};
constexpr Color kGold = rgb(0xffc933), kPink = rgb(0xff9aa8), kRed = rgb(0xe5243b), kFire = rgb(0xff8a3d);

struct Coat {
    Color fur, belly;
};
constexpr Coat kCoatOf[kSpecies][kCoats] = {
    {{rgb(0xf7a94f), rgb(0xfff0d6)}, {rgb(0xa9b1c2), rgb(0xf7f8fb)}, {rgb(0x565266), rgb(0xe9e6f2)}, {rgb(0xfff3df), rgb(0xffffff)}},
    {{rgb(0xeab56f), rgb(0xfff6e6)}, {rgb(0xfdf8ef), rgb(0xffe3e3)}, {rgb(0xb4b9c6), rgb(0xffffff)}, {rgb(0xa9744f), rgb(0xffe9cf)}},
    {{rgb(0x7fd3a0), rgb(0xfff2b8)}, {rgb(0xb49cf5), rgb(0xffe3f1)}, {rgb(0xf5826f), rgb(0xffe7b0)}, {rgb(0x82c6f7), rgb(0xf3fbff)}},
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

void Critter::become(Species species, int coat, float care) {
    if (species != species_) placed_ = false, do_ = Do::Rest, seconds_ = 2, start_ = now_, where_ = Where::Ground, jump_ = 1;
    species_ = species;
    coat_ = std::clamp(coat, 0, kCoats - 1);
    stage_ = care >= kGrownAt[2] ? 2 : care >= kGrownAt[1] ? 1 : 0;
    if (!placed_) size_ = species == Species::None ? 0 : kSizes[int(species) - 1][stage_];
}

float Critter::random() {
    random_ ^= random_ << 13, random_ ^= random_ >> 17, random_ ^= random_ << 5;
    return float(random_ >> 8) / 16777216.f;
}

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
    else if (stage_ > 0) begin(Do::Trick, 3.2f, a.now);
    else begin(Do::Look, 3, a.now);
}

void Critter::update(const Around& a) {
    now_ = a.now;
    if (species_ == Species::None) return;
    const float step = a.step, moved = placed_ ? a.x - lastX_ : 0;
    lastX_ = a.x;
    size_ += (kSizes[int(species_) - 1][stage_] - size_) * (1 - std::exp(-step * 5));

    // De quel côté ? Derrière lui quand il marche ; sinon là où il y a de la place.
    if (a.pace > 20 && !a.carried) side_ = -a.facing;
    const bool left = a.roomLeft > kNeeds, right = a.roomRight > kNeeds;
    if (side_ > 0 && !right && left) side_ = -1;
    if (side_ < 0 && !left && right) side_ = 1;

    const bool winged = species_ == Species::Dragon && stage_ > 0;
    const bool up = a.carried || (!left && !right);
    Where there = !up ? Where::Ground : winged && !a.gliding && (left || right) ? Where::Fly : Where::Ride;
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
        goalX = 32, goalY = 27;
    } else if (a.asleep) goalX = side_ * 40;

    if (jump_ < 1) {
        jump_ = std::min(1.f, jump_ + step / 0.38f);
        const float k = ease(jump_, 0, 1);
        x_ = blend(fromX_, goalX, k), y_ = blend(fromY_, goalY, k) + std::sin(k * kPi) * (species_ == Species::Dragon ? 10.f : 24.f);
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
        gait_ += std::fabs(moved + advance) / (18 * std::max(size_, 0.3f));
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
    if (a.asleep && do_ != Do::Nap && do_ != Do::Love && do_ != Do::Eat) begin(Do::Nap, 8, a.now);
    if (float(a.now - start_) >= seconds_) {
        if (do_ == Do::Nap && a.asleep) start_ = a.now;
        else choose(a);
    }

    const Shape goal = wanted(a, float(a.now - start_));
    const float k = 1 - std::exp(-step * 13);
    for (float Shape::*n : {&Shape::walk, &Shape::curl, &Shape::rear, &Shape::headX, &Shape::headY, &Shape::tilt, &Shape::roll, &Shape::hop, &Shape::open, &Shape::joy,
                            &Shape::mouth, &Shape::puff, &Shape::paw, &Shape::lookX, &Shape::lookY})
        shape_.*n += (goal.*n - shape_.*n) * (n == &Shape::roll || n == &Shape::hop ? 1 : k);
}

Critter::Shape Critter::wanted(const Around& a, float t) const {
    Shape s;
    const float in = std::min(ease(t, 0, 0.3f), 1 - ease(t, seconds_ - 0.3f, seconds_));
    const float clock = float(std::fmod(a.now, 1000));
    s.walk = clamp01((speed_ - 4) / 14);
    if (where_ == Where::Fly) s.walk = 0.75f, s.headY = -2;
    if (where_ == Where::Ride) s.mouth = a.gliding ? 0.6f : 0;
    // Il cligne des yeux à son rythme.
    if (std::fmod(clock, 3.7f) < 0.13f) s.open = 0.05f;
    if (a.cursor && do_ != Do::Nap) {
        const float dx = a.cursorX - x_, dy = a.cursorY - y_ - 25, far = std::hypot(dx, dy) + 40;
        s.lookX = dx / far * way_, s.lookY = -dy / far;
    }
    if (a.music && do_ == Do::Rest && where_ != Where::Fly) {
        const float side = std::sin(float(std::fmod(a.beat, 64)) * kPi);
        s.tilt = side * 0.16f, s.headX = side * 1.5f, s.headY = std::fabs(std::cos(float(std::fmod(a.beat, 64)) * kPi)) * 2;
    }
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
        case Do::Nap: s.curl = 1 - s.walk, s.open = 0, s.headY = wave(clock, 1.6f) * 0.8f; break;
        case Do::Eat:
            s.headY = (species_ == Species::Hamster ? 1 : 6) * in + std::fabs(wave(t, 9)) * 2 * in, s.headX = species_ == Species::Hamster ? 0 : 5 * in, s.joy = t > seconds_ * 0.6f ? 1 : 0, s.lookY = 0.9f;
            s.mouth = wave(t, 13) > 0 ? 0.8f : 0, s.puff = species_ == Species::Hamster ? in * ease(t, 0.5f, 2.5f) : 0.3f * in, s.paw = species_ == Species::Hamster ? 1.f : 0;
            break;
        case Do::Love: s.joy = in, s.tilt = wave(t, 5) * 0.12f * in, s.headY = -1.5f * in, s.mouth = in * 0.7f, s.hop = std::fabs(wave(t, 7)) * 3 * in; break;
        case Do::Play:
            s.walk = std::max(s.walk, in);
            if (species_ == Species::Cat) s.hop = std::max(0.f, wave(t, 4.2f)) * 9 * in, s.headY = 5 * in * (1 - std::max(0.f, wave(t, 4.2f))), s.mouth = 0.5f, s.lookY = 0.6f;
            if (species_ == Species::Hamster) s.mouth = 0.6f;
            if (species_ == Species::Dragon) s.walk = 0, s.headY = -2 * in, s.mouth = std::fmod(t, 1.6f) < 0.8f ? 1.f : 0.f;
            break;
        case Do::Trick:
            if (stage_ >= 2 && std::fmod(float(start_), 2.f) < 1.2f) {
                // Le grand tour : le chat salue de la patte, le hamster danse debout, le dragon fait un looping.
                if (species_ == Species::Cat) s.paw = in * (1.5f + 0.25f * wave(t, 8)), s.joy = in, s.mouth = 0.6f;
                if (species_ == Species::Hamster) s.rear = in, s.tilt = wave(t, 9) * 0.14f * in, s.hop = std::fabs(wave(t, 9)) * 5 * in, s.joy = in, s.mouth = 0.6f;
                if (species_ == Species::Dragon) s.walk = in * 0.8f, s.hop = (34 + 16 * wave(t, 6)) * in, s.roll = ease(t, 0.8f, 2.2f) * 2 * kPi, s.mouth = 0.8f;
            } else {
                // Le premier : une roulade sur le dos, une galipette, ou des ronds de fumée.
                if (species_ == Species::Cat) s.roll = pulse(t, 0.3f, 0.8f, 2.2f, 2.8f) * kPi * 0.94f, s.hop = 15 * std::sin(s.roll / 2) + 5 * pulse(t, 0.3f, 0.5f, 0.6f, 0.8f), s.joy = in, s.mouth = 0.7f;
                if (species_ == Species::Hamster) s.roll = ease(t, 0.4f, 1.3f) * 2 * kPi, s.hop = pulse(t, 0.4f, 0.85f, 0.85f, 1.3f) * 20, s.joy = t > 1.3f ? in : 0, s.rear = t > 1.3f ? in : 0;
                if (species_ == Species::Dragon) s.headY = -3 * in, s.mouth = std::fmod(t, 0.9f) < 0.4f ? 1.f : 0.3f;
            }
            break;
        case Do::Grow: s.rear = in, s.joy = in, s.mouth = 0.8f, s.hop = std::fabs(wave(t, 7)) * 9 * in; break;
    }
    return s;
}

void Critter::grown(int stage) { stage_ = std::clamp(stage, 0, kStages - 1); }

bool Critter::touches(float x, float y) const {
    if (species_ == Species::None) return false;
    const float w = (19 + 4 * shape_.walk) * size_ + 3, h = 24 * size_ + 3;
    const float dx = (x - x_) / w, dy = (y - y_ - shape_.hop - 21 * size_) / h;
    return dx * dx + dy * dy < 1;
}

// ————— Le dessin —————
// Assis de face, l'origine entre ses pattes ; la taille adulte fait environ 48 unités de haut.

void Critter::body(Pen& pen, float time) const {
    const Coat& c = kCoatOf[int(species_) - 1][coat_];
    const Shape& s = shape_;
    const float ink = 2.1f / std::max(size_, 0.3f) * 0.82f;
    const bool cat = species_ == Species::Cat, hamster = species_ == Species::Hamster, dragon = species_ == Species::Dragon;
    const auto fill = [&](Color color, float shadow = 0.16f) { return inked(color, shadow, ink); };
    const float breath = wave(time, s.curl > 0.5f ? 1.6f : 2.4f) * 0.35f;

    // Le tronc passe d'assis à allongé sans changer de forme de base.
    const float flatness = std::max(s.walk, s.curl);
    const float bx = blend(blend(0, -6, s.walk), 2, s.curl), by = blend(blend(-12, -15, s.walk), -10, s.curl) - s.rear * 2;
    const float rx = blend(hamster ? 13.5f : 11.5f, blend(16, 19, s.curl), flatness) + breath, ry = blend(13, 10, flatness) + s.rear * 2 + breath;

    if (dragon) {
        // Les ailes battent quand il vole, et se replient sinon.
        const float flap = wing_ > 0.05f || s.hop > 15 ? std::sin(time * 17) : 0.25f + 0.1f * wave(time, 2), big = 0.75f + 0.25f * wing_;
        for (const float side : {-1.f, 1.f})
            pen.at(bx + side * blend(8, 2, s.walk), by - 6, 0, side * big, big * (0.55f + 0.45f * flap), [&] {
                pen.draw(blob({{0, 2}, {6, -14}, {24, -20}, {20, -9}, {23, -1}, {14, 0}, {9, 6}}), fill(mix(c.fur, c.belly, 0.45f)));
                pen.line({{3, 0}, {12, -11}, {22, -18}}, shade(c.fur, -0.25f), ink * 0.7f);
            });
    }
    // La queue.
    const float swish = wave(time, do_ == Do::Love || do_ == Do::Play ? 7.f : 2) * (s.curl > 0.5f ? 0.1f : 1.f);
    const float tx = bx - rx * 0.8f, ty = by + ry * 0.45f;
    if (cat) {
        const Path tail = s.curl > 0.5f ? curve({{tx, ty}, {tx - 6, 0}, {tx + 8, 3}, {tx + 22, 1}}) : curve({{tx + 3, ty}, {tx - 7, ty - 3}, {tx - 10 - swish * 2, ty - 15}, {tx - 5 - swish * 6, ty - 25}});
        pen.draw(tail, line(kInk, 7 + ink)), pen.draw(tail, line(c.fur, 7 - ink * 0.9f));
        pen.halo = true;
    } else if (dragon) {
        const Pt end{tx - 15, ty - 9 - swish * 4};
        pen.draw(limb({tx + 6, ty}, {tx - 7, ty + 6}, end, 11, 3.5f), fill(c.fur));
        pen.at(end.x - 1, end.y - 1, -0.9f + swish * 0.2f, 1, 1, [&] { pen.draw(heart(0, 0, 5), fill(c.belly, 0)); });
    } else pen.draw(ellipse(tx, ty, 4, 3.2f), fill(c.belly, 0));

    // Les pattes, d'abord celles du fond.
    const auto leg = [&](float x, float phase, float lift) {
        const float ph = gait_ * kPi / 2 + phase, sx = std::cos(ph) * 6 * std::min(1.f, speed_ / 30) * way_ * way_;
        const float up = std::max(0.f, std::sin(ph)) * 4 * std::min(1.f, speed_ / 30);
        pen.draw(limb({x, by + 3}, {x + 1, by + 9}, {x - sx, -1.5f - up - lift}, 7.5f, 6.5f), fill(c.fur, 0.1f));
    };
    const float tucked = wing_ * 6;
    if (s.walk > 0.4f) leg(bx - 6, 0, tucked), leg(bx + 13, kPi, tucked);
    const Path trunk = ellipse(bx, by, rx, ry, s.curl * 0.05f);
    pen.draw(trunk, fill(c.fur));
    pen.inside(trunk, [&] {
        if (s.curl < 0.5f) pen.draw(ellipse(bx + s.walk * 5, by + 4 + s.walk * 4, rx * 0.62f, ry * 0.8f), flat(c.belly));
        if (cat) for (const float x : {-7.f, 0.f, 7.f}) pen.line({{bx + x - 2, by - ry}, {bx + x - 1, by - ry + 6}}, shade(c.fur, -0.28f), ink);
        if (hamster) pen.draw(ellipse(bx - rx * 0.8f, by - ry * 0.6f, rx * 0.7f, ry * 0.7f), flat(shade(c.fur, -0.14f)));
    });
    if (dragon) for (int i = 0; i < 3; ++i) {
        const float x = bx - 11 + float(i) * 6 * s.walk, y = by - ry * (0.2f + 0.3f * float(i) * (1 - s.walk) + 0.65f * s.walk);
        if (flatness > 0.4f) pen.draw(poly({{x - 3, y + 2}, {x, y - 5}, {x + 4, y + 1}}), fill(c.belly, 0));
    }
    if (s.walk > 0.4f) leg(bx - 10, kPi, tucked), leg(bx + 9, 0, tucked);
    else if (s.curl < 0.5f) {
        for (const float side : {-1.f, 1.f}) {
            pen.draw(ellipse(side * 8.5f, -2.6f, 5.6f, 3.6f), fill(c.fur, 0.1f));  // les pieds
            if (side > 0 && s.paw > 0.1f) continue;
            if (hamster && do_ == Do::Eat) continue;
            pen.draw(limb({side * 5, by - 2}, {side * 6.5f, by + 4}, {side * (4 + s.rear * 9), blend(-4, by - 5, s.rear)}, 6, 5.6f), fill(c.fur, 0.08f));
        }
    }
}

void Critter::face(Pen& pen, float time) const {
    const Coat& c = kCoatOf[int(species_) - 1][coat_];
    const Shape& s = shape_;
    const float ink = 2.1f / std::max(size_, 0.3f) * 0.82f;
    const bool cat = species_ == Species::Cat, hamster = species_ == Species::Hamster, dragon = species_ == Species::Dragon, dark = cat && coat_ == 2;
    const auto fill = [&](Color color, float shadow = 0.16f) { return inked(color, shadow, ink); };
    const float hx = blend(blend(0, 11, s.walk), 11, s.curl) + s.headX, hy = blend(blend(-32, -28, s.walk), -13, s.curl) + s.headY - s.rear * 3;
    pen.at(hx, hy, s.tilt + s.curl * 0.22f, 1, 1, [&] {
        // Les oreilles et les cornes.
        for (const float side : {-1.f, 1.f}) {
            const float twitch = std::fmod(time + side, 5.f) < 0.25f ? side * 1.5f : 0;
            if (cat) {
                pen.draw(blob({{side * 15, -4}, {side * 15.5f + twitch, -21}, {side * 12.5f + twitch, -21.5f}, {side * 3, -11}}), fill(c.fur));
                pen.draw(poly({{side * 12.5f, -8}, {side * 13 + twitch, -17}, {side * 7, -11}}), flat(kPink));
            } else if (hamster) {
                pen.draw(circle(side * 12 + twitch * 0.5f, -11, 5.6f), fill(c.fur));
                pen.draw(circle(side * 12 + twitch * 0.5f, -10.6f, 2.9f), flat(kPink));
            } else {
                pen.draw(blob({{side * 5, -10}, {side * 9, -22}, {side * 11.5f, -22}, {side * 11, -8}}), fill(rgb(0xfff3c9), 0.1f));
                pen.draw(blob({{side * 14, -5}, {side * 23, -9 - twitch}, {side * 22, -1}, {side * 15, 2}}), fill(mix(c.fur, c.belly, 0.45f), 0.1f));
            }
        }
        const float w = (hamster ? 18.5f : 17.5f) + s.puff * 3;
        const Path skull = blob({{0, -14}, {12, -11.5f}, {w, 0}, {13 + s.puff * 2, 10.5f}, {0, 13}, {-13 - s.puff * 2, 10.5f}, {-w, 0}, {-12, -11.5f}});
        pen.draw(skull, fill(c.fur));
        const float look = s.lookX * 1.8f;
        pen.inside(skull, [&] {
            if (cat) {
                for (const float x : {-5.f, 0.f, 5.f}) pen.line({{x, -15}, {x * 0.8f, -8.5f}}, shade(c.fur, dark ? 0.2f : -0.28f), ink * 1.1f);
                pen.draw(ellipse(look, 9, 9, 7), flat(c.belly));
            } else if (hamster) {
                pen.draw(ellipse(-9 + look, 7, 10, 8.5f), flat(c.belly)), pen.draw(ellipse(9 + look, 7, 10, 8.5f), flat(c.belly));
                pen.draw(ellipse(look, -8, 2.4f, 9), flat(c.belly));
            } else pen.draw(ellipse(look, 9, 11, 7.5f), flat(c.belly));
            for (const float side : {-1.f, 1.f}) pen.draw(ellipse(side * 12.5f + look * 0.5f, 5.5f, 3.6f, 2.5f), flat(rgb(0xff8fa0, 0.55f + 0.3f * s.joy)));
        });
        // Les yeux.
        const float ey = -0.5f + s.lookY * 1.3f;
        for (const float side : {-1.f, 1.f}) {
            const float ex = side * 7.6f + look;
            if (s.joy > 0.5f) pen.line({{ex - 3.6f, ey + 1.5f}, {ex, ey - 2.6f}, {ex + 3.6f, ey + 1.5f}}, kInk, ink * 1.15f);
            else if (s.open < 0.35f) pen.line({{ex - 3.6f, ey}, {ex, ey + 2.2f}, {ex + 3.6f, ey}}, kInk, ink * 1.1f);
            else {
                if (dark) pen.draw(ellipse(ex, ey, 4.3f, 4.6f * s.open), flat(kGold));
                pen.draw(ellipse(ex, ey, dark ? 2.5f : 3.3f, (dark ? 3.9f : 4.2f) * s.open), flat(kInk));
                pen.draw(circle(ex + 1.1f, ey - 1.6f, 1.25f), flat(kPaper));
            }
        }
        // Le museau.
        if (dragon) {
            pen.draw(circle(look - 2.6f, 5.2f, 0.9f), flat(kInk)), pen.draw(circle(look + 2.6f, 5.2f, 0.9f), flat(kInk));
        } else pen.draw(blob({{look - 2.3f, 3.6f}, {look + 2.3f, 3.6f}, {look, 6}}), flat(rgb(0xff6f86)));
        if (s.mouth > 0.3f) pen.draw(blob({{look - 3.4f, 7.6f}, {look + 3.4f, 7.6f}, {look + 1.8f, 7.6f + 4.4f * s.mouth}, {look - 1.8f, 7.6f + 4.4f * s.mouth}}), inked(rgb(0xd8455a), 0, ink * 0.75f));
        else pen.line({{look - 3.8f, 7}, {look - 2, 8.8f}, {look, 7.2f}, {look + 2, 8.8f}, {look + 3.8f, 7}}, kInk, ink * 0.85f);
        if (hamster) pen.draw(roundRect(look - 1.5f, 8, 3, 2.8f, 0.6f), inked(kPaper, 0, ink * 0.5f));
        if (!dragon && s.curl < 0.5f) for (const float side : {-1.f, 1.f})
            for (const float y : {4.5f, 8.f}) pen.line({{side * 13, y}, {side * 21, y - 1.5f + (y - 6) * 0.8f}}, dark ? rgb(0xb9b5c8) : kInk, ink * 0.45f);
    });
    if (s.paw > 0.1f && s.walk < 0.4f) {
        const float raise = std::min(s.paw, 1.f), far = std::max(0.f, s.paw - 1) * 9;
        if (hamster && do_ == Do::Eat) {
            pen.at(0, -19, 0, 1, 1, [&] { pen.draw(blob({{0, -6}, {4, 2}, {0, 5}, {-4, 2}}), fill(rgb(0x6b5744), 0)), pen.line({{0, -4}, {0, 4}}, kPaper, 1); });
            for (const float side : {-1.f, 1.f}) pen.draw(limb({side * 8, -14}, {side * 9, -18}, {side * 4.5f, -18}, 5.5f, 5), fill(c.fur, 0));
        } else pen.draw(limb({7, -15}, {13 + far, -17}, {11 + far, -17 - 13 * raise - far}, 6, 6.4f), fill(c.fur, 0.08f));
    }
}

// Ce qu'il y a autour : sa gamelle, sa pelote, sa roue, ses flammes, et ses cœurs.
void Critter::toys(Pen& pen, float time) const {
    const float t = float(now_ - start_), in = std::min(ease(t, 0, 0.3f), 1 - ease(t, seconds_ - 0.3f, seconds_));
    const float ink = 2.1f / std::max(size_, 0.3f) * 0.82f;
    if (do_ == Do::Eat && species_ != Species::Hamster)
        pen.at(15, 0, 0, in + 0.01f, in + 0.01f, [&] {
            pen.draw(ellipse(0, -6, 8, 3), flat(species_ == Species::Cat ? rgb(0xc98d4f) : kRed));
            pen.draw(poly({{-9, -6}, {9, -6}, {7, 1}, {-7, 1}}), inked(rgb(0x7cb8ff), 0.16f, ink));
        });
    if (do_ == Do::Play && species_ == Species::Cat)
        pen.at(17 + wave(t, 4.2f) * 7, -6, t * 5, in + 0.01f, in + 0.01f, [&] {
            pen.draw(circle(0, 0, 6.5f), inked(rgb(0xff6f91), 0.16f, ink));
            pen.line({{-5, -2}, {0, 2}, {5, 0}}, kInk, 1.1f), pen.line({{-2, -6}, {1, 0}, {-1, 6}}, kInk, 1.1f);
        });
    const bool rings = do_ == Do::Trick && !(stage_ >= 2 && std::fmod(float(start_), 2.f) < 1.2f);
    if (species_ == Species::Dragon && (rings || (do_ == Do::Play && std::fmod(t, 1.6f) < 1.1f))) {
        const float period = rings ? 0.9f : 1.6f, k = std::fmod(t, period) / (rings ? 0.9f : 1.1f);
        pen.alpha = in * std::min(1.f, (1 - k) * 3);
        if (rings) pen.draw(ellipse(14 + k * 16, -30 - k * 22, 3 + k * 6, 2 + k * 4.5f, -0.5f), line(rgb(0x9fa9bd), ink * 1.5f));
        else {
            const float s = 0.5f + k * 0.9f;
            pen.at(13 + k * 8, -24 - k * 2, 1.35f, s, s, [&] {
                pen.draw(blob({{0, -13}, {6, -3}, {4, 5}, {-4, 5}, {-6, -3}}), inked(kFire, 0, ink * 0.8f));
                pen.draw(blob({{0, -6}, {3, 0}, {2, 4}, {-2, 4}, {-3, 0}}), flat(kGold));
            });
        }
        pen.alpha = 1;
    }
    if ((do_ == Do::Love || do_ == Do::Grow || do_ == Do::Trick) && t > 0.2f)
        for (int i = 0; i < 3; ++i) {
            const float k = std::fmod(time / 1.7f + float(i) / 3, 1.f);
            pen.alpha = in * std::min({1.f, k * 6, (1 - k) * 3});
            const float x = (float(i) - 1) * 17 + wave(k, 7) * 3, y = -50 - k * 20;
            if (do_ == Do::Love) pen.draw(heart(x, y, 5.5f), inked(rgb(0xff6f91), 0, ink * 0.8f));
            else if (!rings) pen.draw(star(x, y, 5.5f, 4, 0.36f), inked(kGold, 0, ink * 0.7f));
        }
    if (do_ == Do::Nap && t > 1)
        for (int i = 0; i < 2; ++i) {
            const float k = std::fmod(time / 3 + float(i) / 2, 1.f), s = 2 + k * 3.5f, x = 22 + k * 10, y = -24 - k * 20;
            pen.alpha = std::min({1.f, k * 6, (1 - k) * 3});
            pen.draw(poly({{x - s, y - s}, {x + s, y - s}, {x - s, y + s}, {x + s, y + s}}, false), line(rgb(0x3f7de0), ink));
        }
    pen.alpha = 1;
}

void Critter::draw(Pen& pen, float time) const {
    if (species_ == Species::None || size_ <= 0.02f) return;
    const Shape& s = shape_;
    const float t = float(now_ - start_);
    const bool wheel = species_ == Species::Hamster && do_ == Do::Play;
    pen.at(x_, -y_, angle_, size_ * (way_ < 0 ? -1.f : 1.f), size_, [&] {
        if (wheel) {
            const float in = std::min(ease(t, 0, 0.3f), 1 - ease(t, seconds_ - 0.3f, seconds_)) + 0.01f;
            pen.at(0, -31, 0, in, in, [&] {
                pen.draw(poly({{-4, 0}, {4, 0}, {18, 31}, {-18, 31}}), inked(rgb(0x8fdca6), 0.14f, 2.4f));
                pen.draw(circle(0, 0, 30), {rgb(0xfffbea, 0.9f), kInk, 7});
                pen.draw(circle(0, 0, 30), line(rgb(0xff9d3c), 3.2f));
                for (int i = 0; i < 4; ++i) pen.at(0, 0, t * 9 + float(i) * kPi / 4, 1, 1, [&] { pen.line({{-27, 0}, {27, 0}}, rgb(0xd9c9a0), 1.6f); });
            });
        }
        pen.at(0, -s.hop - (wheel ? 3 : 0), 0, 1, 1, [&] {
            pen.at(0, -18, s.roll, 1, 1, [&] {
                pen.at(0, 18, 0, 1, 1, [&] {
                    body(pen, time);
                    face(pen, time);
                });
            });
        });
        toys(pen, time);
    });
}

void drawCritter(Pen& pen, Species species, int coat, int stage, float time) {
    Critter one;
    one.become(species, coat, kGrownAt[std::clamp(stage, 0, kStages - 1)]);
    Around around;
    around.still = true;
    one.update(around);
    const float x = one.offset();
    pen.at(-x, 0, 0, 1, 1, [&] { one.draw(pen, time); });
}

}  // namespace grib
