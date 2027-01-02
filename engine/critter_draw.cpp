#include <algorithm>
#include <cmath>

#include "critter_build.h"

// Le dessin des animaux. Douze silhouettes, un même squelette : un tronc, une tête, quatre pattes.
namespace grib {
namespace {

constexpr float kPi = 3.14159265f;
constexpr Color kGold = rgb(0xffc933), kPink = rgb(0xff9aa8), kRed = rgb(0xe5243b), kFire = rgb(0xff8a3d), kBeak = rgb(0xffa02e), kLeaf = rgb(0x6cc46a);
constexpr Color kBands[6] = {rgb(0xff9fa6), rgb(0xffc98a), rgb(0xfff09a), rgb(0xa6e7b5), rgb(0xa0cdff), rgb(0xcdb0ff)};

float blend(float a, float b, float k) { return a + (b - a) * k; }
float luma(Color c) { return c.r * 0.3f + c.g * 0.59f + c.b * 0.11f; }

// L'arc-en-ciel donne une couleur à chaque morceau.
Color furOf(const Dress& d, const Coat& c, int part) { return d.of(Slot::Coat) == kRainbow ? kBands[part % 6] : c.fur; }

Color markOf(const Dress& d, const Coat& c) {
    if (const int tint = d.tint[int(Slot::Pattern)]) return tintOf(tint);
    if (const int what = d.of(Slot::Pattern); what >= 6) return what == 6 ? rgb(0xff6f91) : kGold;
    return luma(c.fur) < 0.45f ? shade(c.fur, 0.42f) : mix(c.fur, c.dark, 0.75f);
}
Color sockOf(const Dress& d, const Coat& c) {
    if (const int tint = d.tint[int(Slot::Pattern)]) return tintOf(tint);
    return luma(c.fur) > 0.88f ? c.dark : kPaper;
}

// Le pelage d'un morceau déjà découpé : la tête ou le tronc.
void pelt(Pen& pen, const Dress& d, Pt at, Pt size, float ink, float time) {
    switch (d.of(Slot::Coat)) {
        case kRainbow:
            for (int i = -4; i <= 4; ++i) {
                const float w = size.x * 0.42f, x = at.x + float(i) * w - std::fmod(time * 2, w * 6) * 0;
                pen.draw(poly({{x - w * 0.5f + 3, at.y - size.y * 1.6f}, {x + w * 0.5f + 3.4f, at.y - size.y * 1.6f}, {x + w * 0.5f - 2.6f, at.y + size.y * 1.6f}, {x - w * 0.5f - 3, at.y + size.y * 1.6f}}), flat(kBands[(i + 8) % 6]));
            }
            break;
        case kGalaxy:
            for (int i = 0; i < 9; ++i) {
                const float a = float(i) * 2.4f, r = std::sqrt(float(i) + 0.5f) / 3, glow = 0.55f + 0.45f * wave(time + float(i), 2.2f);
                const float x = at.x + std::cos(a) * r * size.x, y = at.y + std::sin(a) * r * size.y;
                if (i % 3 == 1) pen.draw(star(x, y, 3.2f, 4, 0.35f), flat(rgb(0xfff3b0, glow)));
                else pen.draw(circle(x, y, 1.1f), flat(rgb(0xffffff, glow)));
            }
            break;
        case kGolden: {
            const float x = at.x - size.x * 1.8f + std::fmod(time, 4.f) / 1.2f * size.x * 3.6f;
            pen.draw(poly({{x, at.y - size.y * 1.3f}, {x + 6, at.y - size.y * 1.3f}, {x - 2, at.y + size.y * 1.3f}, {x - 8, at.y + size.y * 1.3f}}), flat(rgb(0xffffff, 0.55f)));
            pen.draw(ellipse(at.x - size.x * 0.4f, at.y - size.y * 0.5f, size.x * 0.4f, size.y * 0.22f, -0.4f), flat(rgb(0xffffff, 0.45f)));
            break;
        }
        case kWrapped: {
            // Du papier cadeau : des pois, et un ruban en croix.
            for (int i = -3; i <= 3; ++i)
                for (int j = -3; j <= 3; ++j) pen.draw(circle(at.x + (float(i) + (j & 1 ? 0.5f : 0)) * size.x * 0.52f, at.y + float(j) * size.y * 0.42f, 1.5f), flat(rgb(0xffffff, 0.85f)));
            pen.draw(roundRect(at.x - size.x * 0.13f, at.y - size.y * 1.6f, size.x * 0.26f, size.y * 3.2f, 0.5f), flat(kGold));
            break;
        }
        default: break;
    }
    (void)ink;
}

void pattern(Pen& pen, const Dress& d, Color mark, Pt at, Pt size, float ink, bool head) {
    switch (d.of(Slot::Pattern)) {
        case 1:
            if (head) for (const float x : {-5.f, 0.f, 5.f}) pen.line({{at.x + x, at.y - size.y - 1}, {at.x + x * 0.8f, at.y - size.y * 0.58f}}, mark, ink * 1.25f);
            else for (const float x : {-0.66f, -0.22f, 0.22f, 0.66f}) pen.line({{at.x + x * size.x - 2, at.y - size.y}, {at.x + x * size.x - 0.5f, at.y - size.y * 0.35f}}, mark, ink * 1.35f);
            break;
        case 2:
            if (head) pen.draw(blob({{at.x + 4, at.y - size.y * 1.2f}, {at.x + size.x * 1.1f, at.y - size.y}, {at.x + size.x, at.y - 2}, {at.x + 8, at.y - 5}}), flat(mark)), pen.draw(ellipse(at.x - size.x * 0.9f, at.y + 5, 6, 4.6f), flat(mark));
            else pen.draw(blob({{at.x - size.x * 1.1f, at.y - size.y * 0.9f}, {at.x - size.x * 0.1f, at.y - size.y * 0.9f}, {at.x - size.x * 0.25f, at.y - 1}, {at.x - size.x, at.y}}), flat(mark)), pen.draw(ellipse(at.x + size.x * 0.75f, at.y + size.y * 0.1f, 5, 5.5f), flat(mark));
            break;
        case 3:
            for (const Pt p : head ? Pts{{-9, -9}, {0, -11}, {9, -9}, {-14, -2}, {14, -2}, {-4.5f, -6.5f}, {4.5f, -6.5f}} : Pts{{-9, -7}, {-2, -9}, {5, -8}, {11, -4}, {-12, 1}, {-5.5f, -2.5f}, {12, 4}, {-11, 8}})
                pen.draw(circle(at.x + p.x * size.x / (head ? 17.5f : 14), at.y + p.y * size.y / (head ? 14 : 12), 1.9f), flat(mark));
            break;
        case 4:
            if (!head) pen.draw(ellipse(at.x - size.x * 0.55f, at.y - size.y * 0.45f, size.x * 0.52f, size.y * 0.5f, -0.3f), flat(mark));
            break;
        case 6:
            if (head) pen.draw(heart(at.x, at.y - size.y * 0.66f, 4.2f), flat(mark));
            else pen.draw(heart(at.x + size.x * 0.1f, at.y - size.y * 0.1f, 6), flat(mark));
            break;
        case 7:
            if (head) pen.draw(star(at.x, at.y - size.y * 0.66f, 4.4f, 5, 0.5f), flat(mark));
            else for (const Pt p : Pts{{-8, -4}, {1, -7}, {9, -1}, {-3, 4}}) pen.draw(star(at.x + p.x * size.x / 14, at.y + p.y * size.y / 12, 3.1f, 5, 0.5f), flat(mark));
            break;
        default: break;
    }
}

// Ce qu'il mange, posé dans sa gamelle ou tenu entre ses pattes.
void food(Pen& pen, Species species, float ink) {
    const auto fill = [&](Color color) { return inked(color, 0.12f, ink); };
    switch (species) {
        case Species::Hamster: pen.draw(blob({{0, -6}, {4, 2}, {0, 5}, {-4, 2}}), fill(rgb(0x6b5744))), pen.line({{0, -4}, {0, 4}}, kPaper, 1); break;
        case Species::Rabbit:
            for (const float x : {-2.5f, 0.f, 2.5f}) pen.line({{0, -6}, {x, -12}}, rgb(0x49ad62), ink * 1.2f);
            pen.draw(blob({{-3.6f, -6}, {3.6f, -6}, {1.5f, 5}, {-0.5f, 8}, {-2, 3}}), fill(rgb(0xff8a3d)));
            break;
        case Species::Panda:
            pen.draw(roundRect(-2, -13, 4.2f, 22, 1.6f), fill(kLeaf));
            pen.line({{-2, -3}, {2, -3}}, kInk, ink * 0.7f);
            pen.draw(blob({{1, -11}, {9, -16}, {7, -9}}), fill(rgb(0x49ad62)));
            break;
        case Species::Dog:
            pen.at(0, -8, -0.35f, 1, 1, [&] {
                pen.draw(blob({{-7, -3.6f}, {-4, -1.6f}, {4, -1.6f}, {7, -3.6f}, {9, 0}, {7, 3.6f}, {4, 1.6f}, {-4, 1.6f}, {-7, 3.6f}, {-9, 0}}), fill(rgb(0xfff8ea)));
            });
            break;
        case Species::Cat: case Species::Penguin:
            pen.draw(blob({{-7, -8}, {0, -12}, {6, -8}, {10, -12}, {10, -4}, {6, -7}, {0, -4}}), fill(rgb(0x7fb6e6))), pen.draw(circle(-3.5f, -8.6f, 0.9f), flat(kInk));
            break;
        case Species::Turtle: pen.draw(blob({{-8, -6}, {-6, -11}, {-1, -9}, {3, -12}, {8, -9}, {8, -5}}), fill(rgb(0x8fd36b))); break;
        case Species::Axolotl: for (const float x : {-4.5f, 0.f, 4.5f}) pen.draw(circle(x, -7.5f, 3), fill(rgb(0xff9c86))); break;
        case Species::Unicorn:
            pen.draw(poly({{-5, -7}, {5, -7}, {3.5f, -2}, {-3.5f, -2}}), fill(rgb(0xffc98a))), pen.draw(blob({{-6, -7}, {-4, -12}, {0, -14}, {4, -12}, {6, -7}}), fill(rgb(0xffa3c7)));
            pen.draw(circle(0, -14.5f, 1.8f), fill(kRed));
            break;
        case Species::Owl: pen.draw(circle(0, -8, 5.6f), fill(rgb(0xd9a066))); for (const Pt p : {Pt{-2, -9}, Pt{2, -10}, Pt{1, -6}}) pen.draw(circle(p.x, p.y, 1), flat(rgb(0x6a4023))); break;
        case Species::Fox: for (const Pt p : {Pt{-4, -6.5f}, Pt{4, -6.5f}, Pt{0, -9.5f}}) pen.draw(circle(p.x, p.y, 3.4f), fill(rgb(0xb04fd0))); break;
        default: pen.draw(blob({{-6, -7}, {0, -12}, {6, -7}, {4, -4}, {-4, -4}}), fill(kRed)); break;
    }
}

}  // namespace

float Critter::ink() const { return 1.72f / std::max(size_, 0.3f); }  // le même trait à toutes les tailles

Pt Critter::trunk() const {
    const Build& b = buildOf(species_);
    const Shape& s = shape_;
    return {blend(blend(0, -6, s.walk), 2, s.curl), blend(blend(1 - b.tall, -b.belly, s.walk), -10, s.curl) - s.rear * 2};
}

Pt Critter::trunkSize() const {
    const Build& b = buildOf(species_);
    const Shape& s = shape_;
    const float flatness = std::max(s.walk, s.curl), more = (b.wide - 11.5f) * 0.5f, breath = wave(float(std::fmod(now_, 1000)), do_ == Do::Nap ? 1.6f : 2.4f) * 0.35f;
    return {blend(b.wide, blend(16 + more, 19, s.curl), flatness) + breath, blend(b.tall, 10 + more * 0.6f, flatness) + s.rear * 2 + breath};
}

Pt Critter::headAt() const {
    const Build& b = buildOf(species_);
    const Shape& s = shape_;
    return {blend(blend(0, b.stride.x, s.walk), 11, s.curl) + s.headX, blend(blend(-b.neck, b.stride.y, s.walk), -13, s.curl) + s.headY - s.rear * 3};
}

// Tout ce qui passe derrière lui : ses ailes, sa queue, sa cape.
void Critter::behind(Pen& pen, float time) const {
    const Coat c = coatOf(species_, dress_.of(Slot::Coat));
    const Shape& s = shape_;
    const float w = ink();
    const Pt at = trunk(), size = trunkSize();
    const auto fill = [&](Color color, float shadow = 0.16f) { return inked(color, shadow, w); };
    const bool flying = wing_ > 0.05f || (buildOf(species_).winged && s.hop > 15);

    if (dress_.of(Slot::Back) != 7 && (species_ == Species::Dragon || (species_ == Species::Owl && (flying || s.hop > 3)))) {
        // Les ailes battent quand il vole, et se replient sinon.
        const bool owl = species_ == Species::Owl;
        const float flap = flying ? std::sin(time * 17) : owl ? std::sin(time * 11) * 0.5f + 0.3f : 0.25f + 0.1f * wave(time, 2), big = 0.75f + 0.25f * std::max(wing_, owl ? 0.6f : 0.f);
        for (const float side : {-1.f, 1.f})
            pen.at(at.x + side * blend(8, 2, s.walk), at.y - 6, 0, side * big, big * (0.55f + 0.45f * flap), [&] {
                if (owl) pen.draw(blob({{0, 4}, {5, -12}, {24, -18}, {30, -11}, {25, -6}, {27, 0}, {20, 1}, {21, 7}, {12, 6}, {8, 9}}), fill(c.dark)), pen.line({{6, -3}, {15, -10}, {24, -13}}, shade(c.dark, 0.25f), w * 0.8f);
                else pen.draw(blob({{0, 2}, {6, -14}, {24, -20}, {20, -9}, {23, -1}, {14, 0}, {9, 6}}), fill(mix(c.fur, c.belly, 0.45f))), pen.line({{3, 0}, {12, -11}, {22, -18}}, shade(c.fur, -0.25f), w * 0.7f);
            });
    }

    const bool glad = do_ == Do::Love || do_ == Do::Play || do_ == Do::Trick || do_ == Do::BigTrick;
    const float still = s.curl > 0.5f || do_ == Do::Nap ? 0.1f : 1.f, swish = wave(time, glad ? 7.f : species_ == Species::Dog ? 5.f : 2) * still;
    const float tx = at.x - size.x * 0.8f, ty = at.y + size.y * 0.45f;
    const Color fur = furOf(dress_, c, 2);
    const auto rope = [&](const Path& tail, float width) { pen.draw(tail, line(kInk, width + w)), pen.draw(tail, line(fur, width - w * 0.9f)); };
    switch (species_) {
        case Species::Cat:
            if (s.curl > 0.5f) rope(curve({{tx, ty}, {tx - 6, 0}, {tx + 8, 3}, {tx + 22, 1}}), 7);
            else rope(curve({{tx + 3, ty}, {tx - 7, ty - 3}, {tx - 10 - swish * 2, ty - 15}, {tx - 5 - swish * 6, ty - 25}}), 7);
            break;
        case Species::Dog:
            if (s.curl > 0.5f) rope(curve({{tx, ty}, {tx - 6, 1}, {tx + 6, 2.5f}}), 7);
            else rope(curve({{tx + 4, ty}, {tx - 4, ty - 4}, {tx - 7 - swish * 2, ty - 11}, {tx - 4 - swish * 7, ty - 18}}), 7);
            break;
        case Species::Fox:
            pen.at(tx + 5, ty + 2, swish * 0.16f - s.curl * 0.95f, 1, 1, [&] {
                const Path tail = blob({{0, 3}, {-12, 5}, {-24, -2}, {-27, -16}, {-20, -28}, {-11, -20}, {-8, -9}, {0, -6}});
                pen.draw(tail, fill(fur));
                pen.inside(tail, [&] { pen.draw(blob({{-34, -14}, {-26, -16}, {-20, -13}, {-13, -17}, {-8, -30}, {-30, -36}}), flat(c.belly)); });
                pen.draw(tail, line(kInk, w));
            });
            break;
        case Species::Rabbit: pen.draw(circle(tx - 1, ty + 1, 5.4f), fill(c.belly, 0.1f)); break;
        case Species::Hamster: pen.draw(ellipse(tx, ty, 4, 3.2f), fill(c.belly, 0)); break;
        case Species::Panda: pen.draw(circle(tx, ty, 4.6f), fill(fur, 0.1f)); break;
        case Species::Penguin: pen.draw(blob({{tx + 6, ty - 3}, {tx - 5, ty + 7}, {tx + 8, ty + 6}}), fill(fur, 0)); break;
        case Species::Owl: pen.draw(blob({{tx + 6, ty - 4}, {tx - 6, ty + 7}, {tx + 1, ty + 7.5f}, {tx + 8, ty + 5}}), fill(c.dark, 0)); break;
        case Species::Turtle: pen.draw(blob({{tx + 5, ty - 2}, {tx - 8, ty + 4}, {tx + 5, ty + 5}}), fill(fur, 0)); break;
        case Species::Axolotl: {
            const float up = swish * 4 - s.curl * 8;
            pen.draw(blob({{tx + 7, ty + 4}, {tx - 9, ty + 5}, {tx - 23, ty - 5 - up}, {tx - 24, ty - 14 - up}, {tx - 11, ty - 9 - up * 0.4f}, {tx + 4, ty - 9}}), fill(mix(c.dark, c.belly, 0.45f), 0.1f));
            pen.draw(limb({tx + 5, ty - 1}, {tx - 9, ty}, {tx - 20, ty - 9 - up}, 8, 2.5f), flat(fur));
            break;
        }
        case Species::Unicorn: {
            const Color other = mix(c.dark, rgb(0x7cc8ff), 0.55f);
            pen.at(tx + 3, ty - 4, swish * 0.13f + 0.15f * s.walk, 1, 1, [&] {
                pen.draw(blob({{2, -4}, {-9, -8}, {-18, 0}, {-18, 14}, {-12, 20}, {-9, 9}, {-3, 4}}), fill(c.dark));
                pen.draw(blob({{0, -1}, {-7, -2}, {-11, 6}, {-9, 16}, {-4, 9}, {0, 4}}), fill(other, 0.1f));
            });
            break;
        }
        case Species::Dragon: {
            const Pt end{tx - 15, ty - 9 - swish * 4};
            pen.draw(limb({tx + 6, ty}, {tx - 7, ty + 6}, end, 11, 3.5f), fill(fur));
            pen.at(end.x - 1, end.y - 1, -0.9f + swish * 0.2f, 1, 1, [&] { pen.draw(heart(0, 0, 5), fill(c.belly, 0)); });
            break;
        }
        default: break;
    }
    if (species_ == Species::Turtle && s.walk < 0.5f && s.curl < 0.5f) {  // assise, sa carapace dépasse derrière elle
        pen.draw(ellipse(at.x - 1, at.y - 2, size.x + 7, size.y + 5.5f), fill(c.dark));
        pen.draw(ellipse(at.x - 1, at.y - 2, size.x + 3.5f, size.y + 2.5f), line(shade(c.dark, 0.35f), w));
    }
    const Pt head = headAt();
    const bool domed = species_ == Species::Turtle && (s.walk >= 0.5f || s.curl >= 0.5f);
    if (!domed || dress_.of(Slot::Back) != 3) drawPetBack(pen, dress_.of(Slot::Back), dress_.tint[int(Slot::Back)], w, at, size, {head.x * 0.6f, head.y + buildOf(species_).chin - 1}, std::max(s.walk, s.curl), swish, time, false);
}

void Critter::body(Pen& pen, float time) const {
    const Build& b = buildOf(species_);
    const Coat c = coatOf(species_, dress_.of(Slot::Coat));
    const Shape& s = shape_;
    const float w = ink();
    const Pt at = trunk(), size = trunkSize();
    const auto fill = [&](Color color, float shadow = 0.16f) { return inked(color, shadow, w); };
    const bool panda = species_ == Species::Panda, turtle = species_ == Species::Turtle, socks = dress_.of(Slot::Pattern) == 5;
    const Color mark = markOf(dress_, c);
    const auto paw = [&](const Path& path, Pt end, int part, float shadow) {
        pen.draw(path, fill(panda ? c.dark : furOf(dress_, c, part), shadow));
        if (!socks) return;
        pen.inside(path, [&] { pen.draw(ellipse(end.x, end.y, 7, 5.6f), flat(sockOf(dress_, c))); });
        pen.draw(path, line(kInk, w));
    };

    // Les pattes, d'abord celles du fond.
    const float stride = std::min(1.f, speed_ / 30), tucked = wing_ * 6;
    const auto leg = [&](float x, float phase, int part) {
        const float ph = gait_ * kPi / 2 + phase, sx = std::cos(ph) * 6 * stride, up = std::max(0.f, std::sin(ph)) * 4 * stride + tucked;
        const float half = blend(at.y + 9, (at.y + 3 - 1.5f) / 2, b.belly > 18 ? 1.f : 0.f);
        paw(limb({x, at.y + 3}, {x + 1, half}, {x - sx, -1.5f - up}, 7.5f, 6.5f), {x - sx, -1.5f - up}, part, 0.1f);
        if (species_ == Species::Unicorn) pen.draw(ellipse(x - sx, -2 - up, 4, 2.6f), fill(kGold, 0));
    };
    if (s.walk > 0.4f) leg(at.x - 6, 0, 3), leg(at.x + 13, kPi, 4);

    const Path trunk = ellipse(at.x, at.y, size.x, size.y, s.curl * 0.05f);
    pen.draw(trunk, fill(c.fur));
    pen.inside(trunk, [&] {
        const Pt front{at.x + s.walk * 5, at.y + 4 + s.walk * 4};
        pelt(pen, dress_, at, size, w, time);
        const bool over = dress_.of(Slot::Pattern) >= 6;  // le cœur et les étoiles se voient sur le ventre
        if (!over) pattern(pen, dress_, mark, at, size, w, false);
        switch (species_) {
            case Species::Penguin: pen.draw(ellipse(at.x, at.y + 3, size.x * 0.76f, size.y * 0.95f), flat(c.belly)); break;
            case Species::Owl:
                pen.draw(ellipse(at.x, at.y + 4, size.x * 0.74f, size.y * 0.86f), flat(c.belly));
                for (const Pt p : {Pt{-4, 0}, Pt{4, 0}, Pt{0, 5}}) pen.line({{at.x + p.x - 2, at.y + p.y}, {at.x + p.x, at.y + p.y + 2}, {at.x + p.x + 2, at.y + p.y}}, mix(c.belly, c.dark, 0.6f), w * 0.9f);
                break;
            case Species::Fox: if (s.curl < 0.5f) pen.draw(blob({{front.x - 7, at.y - size.y}, {front.x + 7, at.y - size.y}, {front.x + 5, front.y + 1}, {front.x, front.y + 7}, {front.x - 5, front.y + 1}}), flat(c.belly)); break;
            case Species::Panda: pen.draw(ellipse(at.x + s.walk * 9, at.y - size.y * 0.9f, size.x * blend(1.2f, 0.6f, s.walk), size.y * blend(0.62f, 1.9f, s.walk)), flat(c.dark)); break;
            case Species::Turtle:
                if (s.walk < 0.5f && s.curl < 0.5f) {
                    pen.draw(ellipse(at.x, at.y + 1, size.x * 0.82f, size.y * 0.9f), flat(c.belly));
                    pen.line({{at.x - 9, at.y}, {at.x, at.y + 1}, {at.x + 9, at.y}}, mix(c.belly, c.dark, 0.35f), w * 0.8f), pen.line({{at.x - 8, at.y + 5.5f}, {at.x, at.y + 6.5f}, {at.x + 8, at.y + 5.5f}}, mix(c.belly, c.dark, 0.35f), w * 0.8f);
                }
                break;
            default: if (s.curl < 0.5f) pen.draw(ellipse(front.x, front.y, size.x * 0.62f, size.y * 0.8f), flat(c.belly)); break;
        }
        if (species_ == Species::Hamster && dress_.of(Slot::Coat) != kRainbow) pen.draw(ellipse(at.x - size.x * 0.8f, at.y - size.y * 0.6f, size.x * 0.7f, size.y * 0.7f), flat(shade(c.fur, -0.14f)));
        if (over) pattern(pen, dress_, mark, {at.x + s.walk * 2, at.y + 1}, size, w, false);
        if (const int back = dress_.of(Slot::Back); back == 1 || back == 2) {
            // Un petit pull, qui laisse voir le ventre tout en bas.
            const int tint = dress_.tint[int(Slot::Back)];
            const Color wool = tint ? tintOf(tint) : back == 1 ? rgb(0xff8a3d) : rgb(0x3f6fe0);
            const float hem = blend(at.y + size.y * 0.5f, at.y + size.y * 0.35f, std::max(s.walk, s.curl)), top = at.y - size.y - 2;
            pen.draw(poly({{at.x - size.x - 2, top}, {at.x + size.x + 2, top}, {at.x + size.x + 2, hem}, {at.x, hem + 2}, {at.x - size.x - 2, hem}}), flat(back == 1 ? wool : kPaper));
            if (back == 2) for (float y = top + 5; y < hem - 1; y += 5) pen.line({{at.x - size.x - 2, y}, {at.x, y + 1.6f}, {at.x + size.x + 2, y}}, wool, 2.3f);
            pen.line({{at.x - size.x - 2, hem}, {at.x, hem + 2}, {at.x + size.x + 2, hem}}, back == 1 ? shade(wool, -0.22f) : wool, 2.6f);
        }
    });
    pen.draw(trunk, line(kInk, w));
    if (species_ == Species::Dragon) for (int i = 0; i < 3; ++i) {
        const float x = at.x - 11 + float(i) * 6 * s.walk, y = at.y - size.y * (0.2f + 0.3f * float(i) * (1 - s.walk) + 0.65f * s.walk);
        if (std::max(s.walk, s.curl) > 0.4f) pen.draw(poly({{x - 3, y + 2}, {x, y - 5}, {x + 4, y + 1}}), fill(c.belly, 0));
    }
    if (s.walk > 0.4f) leg(at.x - 10, kPi, 5), leg(at.x + 9, 0, 0);
    if (turtle && (s.walk >= 0.5f || s.curl >= 0.5f)) {  // le dôme de sa carapace
        const float x = at.x - 1, y = at.y + 3;
        const Path dome = blob({{x - 21, y + 3}, {x - 17, y - 11}, {x, y - 21}, {x + 16, y - 12}, {x + 20, y + 3}, {x, y + 5}});
        pen.draw(dome, fill(c.dark));
        pen.inside(dome, [&] {
            const Color seam = shade(c.dark, 0.35f);
            pen.draw(poly({{x - 6, y - 6}, {x - 3, y - 13}, {x + 4, y - 13}, {x + 7, y - 6}, {x + 4, y}, {x - 3, y}}), line(seam, w));
            pen.line({{x - 6, y - 6}, {x - 18, y - 5}}, seam, w), pen.line({{x + 7, y - 6}, {x + 18, y - 5}}, seam, w), pen.line({{x - 3, y - 13}, {x - 6, y - 21}}, seam, w), pen.line({{x + 4, y - 13}, {x + 6, y - 20}}, seam, w);
            if (const int back = dress_.of(Slot::Back); back == 1 || back == 2) {  // elle tricote pour sa carapace
                const int tint = dress_.tint[int(Slot::Back)];
                const Color wool = tint ? tintOf(tint) : back == 1 ? rgb(0xff8a3d) : rgb(0x3f6fe0);
                pen.draw(poly({{x - 24, y - 24}, {x + 24, y - 24}, {x + 24, y + 6}, {x - 24, y + 6}}), flat(back == 1 ? wool : kPaper));
                for (float k = -16; k < 4; k += 5) pen.line({{x - 24, y + k + 3}, {x, y + k}, {x + 24, y + k + 3}}, back == 1 ? shade(wool, -0.18f) : wool, back == 1 ? 1.3f : 2.4f);
            }
        });
        pen.draw(dome, line(kInk, w));
        pen.draw(blob({{x - 22, y + 2}, {x, y + 1}, {x + 21, y + 2}, {x + 20, y + 6}, {x, y + 6.5f}, {x - 21, y + 6}}), fill(mix(c.dark, c.belly, 0.45f), 0));
        if (dress_.of(Slot::Back) == 3) drawPetBack(pen, 3, dress_.tint[int(Slot::Back)], w, {at.x + 2, at.y - 7}, {13, 9}, {at.x + 16, at.y - 8}, 1, 0, time, false);
    }

    if (b.upright) {
        for (const float side : {-1.f, 1.f}) {
            const float up = std::max(0.f, side * std::sin(gait_ * kPi / 2)) * 4 * stride + tucked * 0.6f;
            pen.draw(blob({{side * 2, -3 - up}, {side * 8, -4 - up}, {side * 11.5f, -0.6f - up}, {side * 6, 0.6f - up}, {side * 1.5f, -0.4f - up}}), fill(kBeak, 0));
        }
        // Les ailerons du pingouin, et les ailes repliées du hibou.
        const float open = std::max({s.rear, std::min(s.paw, 1.f), do_ == Do::Love || do_ == Do::Play || do_ == Do::Trick ? 0.55f + 0.3f * wave(time, 9) : 0.f});
        if (species_ == Species::Penguin || (wing_ < 0.5f && s.hop <= 3))
            for (const float side : {-1.f, 1.f}) {
                const float x = at.x + side * (size.x - 2), y = at.y - size.y * 0.5f;
                if (species_ == Species::Penguin) pen.draw(limb({x, y}, {x + side * (4 + 5 * open), y + 7 - 6 * open}, {x + side * (4 + 10 * open), y + 16 - 17 * open}, 7.5f, 4.5f), fill(furOf(dress_, c, side > 0 ? 1 : 4), 0.1f));
                else pen.at(x - side * 2, y - 1, side * -0.9f * open, 1, 1, [&] { pen.draw(blob({{side * -2, 0}, {side * 4, -1}, {side * 6, 9}, {side * 2, 19}, {side * -2, 13}}), fill(c.dark, 0.1f)); });
            }
    } else if (s.walk <= 0.4f && s.curl < 0.5f) {
        const bool hands = do_ == Do::Eat && (species_ == Species::Hamster || species_ == Species::Rabbit || panda);
        for (const float side : {-1.f, 1.f}) {
            paw(ellipse(side * (b.wide - 3), -2.6f, 5.6f, 3.6f), {side * (b.wide - 1), -2.6f}, side > 0 ? 5 : 3, 0.1f);  // les pieds
            if ((side > 0 && s.paw > 0.1f) || hands) continue;
            const Pt end{side * (4 + s.rear * 9), blend(-4, at.y - 5, s.rear)};
            paw(limb({side * 5, at.y - 2}, {side * 6.5f, at.y + 4}, end, 6, 5.6f), {end.x, end.y + 1}, side > 0 ? 0 : 1, 0.08f);
            if (species_ == Species::Unicorn && s.rear < 0.3f) pen.draw(ellipse(end.x, end.y + 1, 3.6f, 2.5f), fill(kGold, 0));
        }
    }
    const Pt head = headAt();
    drawPetBack(pen, dress_.of(Slot::Back), dress_.tint[int(Slot::Back)], w, at, size, {head.x * 0.6f, head.y + b.chin - 1}, std::max(s.walk, s.curl), 0, time, true);
}

// Les oreilles, les cornes, les branchies. Certaines passent devant la tête.
void Critter::ears(Pen& pen, float time, bool front) const {
    const Coat c = coatOf(species_, dress_.of(Slot::Coat));
    const Shape& s = shape_;
    const float w = ink();
    const auto fill = [&](Color color, float shadow = 0.16f) { return inked(color, shadow, w); };
    for (const float side : {-1.f, 1.f}) {
        const float twitch = std::fmod(time + side, 5.f) < 0.25f ? side * 1.5f : 0;
        const Color fur = furOf(dress_, c, side > 0 ? 4 : 0);
        switch (species_) {
            case Species::Cat:
                if (front) break;
                pen.draw(blob({{side * 15, -4}, {side * 15.5f + twitch, -21}, {side * 12.5f + twitch, -21.5f}, {side * 3, -11}}), fill(fur));
                pen.draw(poly({{side * 12.5f, -8}, {side * 13 + twitch, -17}, {side * 7, -11}}), flat(kPink));
                break;
            case Species::Dog:
                if (!front) break;
                pen.at(side * 11.5f, -10, side * (-0.1f - std::min(s.hop, 14.f) * 0.05f) + twitch * 0.08f, 1, 1, [&] {
                    pen.draw(blob({{side * -3, -1.5f}, {side * 5, -3}, {side * 10.5f, 5}, {side * 10, 16}, {side * 4.5f, 18}, {side * 1.5f, 9}}), fill(dress_.of(Slot::Coat) == kRainbow ? fur : c.dark));
                });
                break;
            case Species::Rabbit: {
                if (front != (s.ears > 0.3f)) break;
                const float lean = (-0.5f * s.walk - 1.1f * s.curl) * (1 - s.ears) + 0.1f * wave(gait_, kPi) * s.walk - s.hop * 0.008f * side;
                pen.at(side * 5.5f, -10, side * (0.13f + s.ears * 2.78f) + lean + twitch * 0.06f, 1, 1, [&] {
                    pen.draw(ellipse(0, -13.5f, 5, 15), fill(fur));
                    pen.draw(ellipse(0, -13, 2.5f, 10.5f), flat(kPink));
                });
                break;
            }
            case Species::Hamster:
                if (front) break;
                pen.draw(circle(side * 12 + twitch * 0.5f, -11, 5.6f), fill(fur));
                pen.draw(circle(side * 12 + twitch * 0.5f, -10.6f, 2.9f), flat(kPink));
                break;
            case Species::Fox: {
                if (front) break;
                const Path ear = blob({{side * 16, -3}, {side * 18 + twitch, -24}, {side * 14.5f + twitch, -25}, {side * 2.5f, -11}});
                pen.draw(ear, fill(fur));
                pen.inside(ear, [&] { pen.draw(poly({{side * 8, -17.5f}, {side * 24, -15}, {side * 24, -32}, {side * 6, -32}}), flat(c.dark)); });
                pen.draw(ear, line(kInk, w));
                pen.draw(poly({{side * 13, -8}, {side * 14 + twitch, -16}, {side * 7.5f, -11}}), flat(c.belly));
                break;
            }
            case Species::Panda: if (!front) pen.draw(circle(side * 13 + twitch * 0.5f, -12, 6.4f), fill(c.dark)); break;
            case Species::Owl: if (!front) pen.draw(blob({{side * 16, -6}, {side * 18.5f + twitch, -22}, {side * 15 + twitch, -22}, {side * 4, -12}}), fill(c.dark)); break;
            case Species::Axolotl:
                if (front) break;
                for (int i = 0; i < 3; ++i) {
                    const float k = float(i - 1), sway = wave(time + float(i) * 0.5f + side, 2.3f) * 1.6f + s.hop * 0.15f;
                    pen.draw(limb({side * 15, k * 5 - 2}, {side * 21, k * 7 - 4}, {side * (28 - std::fabs(k) * 2), k * 10.5f - 5 + sway}, 6, 4.2f), fill(c.dark, 0.1f));
                }
                break;
            case Species::Unicorn:
                if (front) break;
                pen.draw(blob({{side * 13, -7}, {side * 15 + twitch, -19}, {side * 11.5f + twitch, -19}, {side * 5, -11}}), fill(fur));
                pen.draw(poly({{side * 11.5f, -9}, {side * 12.5f + twitch, -15.5f}, {side * 8, -11}}), flat(kPink));
                break;
            case Species::Dragon:
                if (front) break;
                pen.draw(blob({{side * 5, -10}, {side * 9, -22}, {side * 11.5f, -22}, {side * 11, -8}}), fill(rgb(0xfff3c9), 0.1f));
                pen.draw(blob({{side * 14, -5}, {side * 23, -9 - twitch}, {side * 22, -1}, {side * 15, 2}}), fill(mix(c.fur, c.belly, 0.45f), 0.1f));
                break;
            default: break;
        }
    }
}

void Critter::head(Pen& pen, float time) const {
    const Build& b = buildOf(species_);
    const Coat c = coatOf(species_, dress_.of(Slot::Coat));
    const Shape& s = shape_;
    const float w = ink();
    const auto fill = [&](Color color, float shadow = 0.16f) { return inked(color, shadow, w); };
    const bool panda = species_ == Species::Panda, owl = species_ == Species::Owl, penguin = species_ == Species::Penguin, unicorn = species_ == Species::Unicorn;
    const bool dark = luma(c.fur) < 0.45f && !owl && !penguin && !panda;
    const int hat = dress_.of(Slot::Hat), glasses = dress_.of(Slot::Glasses);
    const Color mane = mix(c.dark, rgb(0x7cc8ff), 0.55f);

    // Sous sa carapace, il ne reste que le bout du nez.
    const Pt at = headAt(), inside{blend(at.x, trunk().x + 8 * s.walk, s.tuck), blend(at.y, trunk().y - 1, s.tuck)};
    const float size = 1 - 0.9f * s.tuck;
    if (s.tuck > 0.9f) {
        const bool spinning = do_ == Do::BigTrick;
        if (!spinning) for (const float side : {-1.f, 1.f}) pen.draw(ellipse(inside.x + side * 4, inside.y - 1, 2.9f, 3.2f * s.open + 0.3f), flat(kPaper)), pen.draw(circle(inside.x + side * 4 + s.lookX, inside.y - 1, 1.7f * s.open), flat(kInk));
        return;
    }
    pen.at(inside.x, inside.y, s.tilt + s.curl * 0.22f, size, size, [&] {
        if (unicorn) {  // la crinière tombe d'un côté
            pen.draw(blob({{-3, -15}, {-15, -13}, {-21, -2}, {-20, 13}, {-14, 20}, {-9, 12}, {-9, -2}}), fill(c.dark));
            pen.draw(blob({{-9, -12}, {-16, -6}, {-15.5f, 7}, {-10, 14}, {-7, 4}}), fill(mane, 0.1f));
        }
        ears(pen, time, false);
        const float cheek = b.cheeks + s.puff * 3, low = b.cheeks * b.jaw + s.puff * 2;
        const Path skull = blob({{0, -b.crown}, {b.cheeks * 0.686f, -b.crown * 0.82f}, {cheek, 0}, {low, b.chin * 0.8f}, {0, b.chin}, {-low, b.chin * 0.8f}, {-cheek, 0}, {-b.cheeks * 0.686f, -b.crown * 0.82f}});
        pen.draw(skull, fill(c.fur));
        const float look = s.lookX * 1.8f, around = std::cos(s.face), ey = (unicorn ? -2.5f : owl ? -1 : -0.5f) + s.lookY * 1.3f;
        pen.inside(skull, [&] {
            pelt(pen, dress_, {0, 0}, {b.cheeks, b.crown}, w, time);
            if (around < 0.06f) return;
            pen.at(s.face == 0 ? 0 : std::sin(s.face) * 12, 0, 0, around, 1, [&] {
                pattern(pen, dress_, markOf(dress_, c), {0, 0}, {b.cheeks, b.crown}, w, true);
                if (dress_.of(Slot::Pattern) == 4) pen.draw(ellipse(b.eyes + look, -1, 7.4f, 7.8f, 0.2f), flat(markOf(dress_, c)));
                switch (species_) {
                    case Species::Hamster:
                        for (const float side : {-1.f, 1.f}) pen.draw(ellipse(side * 9 + look, 7, 10, 8.5f), flat(c.belly));
                        pen.draw(ellipse(look, -8, 2.4f, 9), flat(c.belly));
                        break;
                    case Species::Dog: pen.draw(ellipse(look, 8.5f, 9.5f, 7.5f), flat(c.belly)), pen.draw(ellipse(look, -7, 2.6f, 10), flat(c.belly)); break;
                    case Species::Rabbit: pen.draw(ellipse(look, 8.5f, 7.5f, 5.5f), flat(c.belly)); break;
                    case Species::Fox:
                        for (const float side : {-1.f, 1.f}) pen.draw(blob({{side * 20, -2}, {side * 9 + look, 2.5f}, {side * 2.5f + look, 5}, {side * 1 + look, 15}, {side * 14, 14}}), flat(c.belly));
                        break;
                    case Species::Panda:
                        for (const float side : {-1.f, 1.f}) pen.draw(ellipse(side * 8.8f + look, 0.3f, 5.7f, 7, side * 0.45f), flat(c.dark));
                        break;
                    case Species::Penguin:
                        for (const float side : {-1.f, 1.f}) pen.draw(ellipse(side * 6.2f + look, 1.5f, 8, 9.5f), flat(c.belly));
                        pen.draw(ellipse(look, 9, 9, 6.5f), flat(c.belly));
                        break;
                    case Species::Owl:
                        for (const float side : {-1.f, 1.f}) pen.draw(ellipse(side * 7.4f + look, 0, 8.8f, 9.4f), flat(c.belly));
                        break;
                    case Species::Turtle: pen.draw(ellipse(look, 10, 10, 6), flat(mix(c.fur, c.belly, 0.7f))); for (const Pt p : {Pt{-4, -9}, Pt{3, -10.5f}, Pt{0, -7}}) pen.draw(circle(p.x, p.y, 1.1f), flat(shade(c.fur, -0.2f))); break;
                    case Species::Axolotl: pen.draw(ellipse(look, 10, 13, 6), flat(c.belly)); break;
                    case Species::Unicorn: pen.draw(ellipse(look, 10, 10.5f, 6.5f), flat(c.belly)); break;
                    default: pen.draw(ellipse(look, 9, species_ == Species::Dragon ? 11.f : 9.f, 7), flat(c.belly)); break;
                }
                const float blush = penguin || owl ? 9.5f : species_ == Species::Axolotl ? 14.f : 12.5f * b.cheeks / 17.5f;
                for (const float side : {-1.f, 1.f}) pen.draw(ellipse(side * blush + look * 0.5f, 5.8f, 3.5f, 2.4f), flat(rgb(0xff8fa0, 0.55f + 0.3f * s.joy)));
            });
        });
        pen.draw(skull, line(kInk, w));
        if (unicorn && hat == 0) pen.draw(blob({{-7, -13}, {4, -14.5f}, {7, -7}, {1, -5}, {-3, -8}, {-7, -6}}), fill(c.dark, 0.1f));
        if (penguin && hat == 0) for (const Pt p : {Pt{-3.5f, -17.5f}, Pt{0.5f, -19}, Pt{4, -17}}) pen.line({{0, -b.crown + 1}, p}, kInk, w * 1.1f);

        if (around > 0.06f) pen.at(s.face == 0 ? 0 : std::sin(s.face) * 12, 0, 0, around, 1, [&] {
            if (glasses == 5) drawPetGlasses(pen, glasses, dress_.tint[int(Slot::Glasses)], w, look, b.eyes);
            const bool pale = dark || panda;
            for (const float side : {-1.f, 1.f}) {
                const float ex = side * b.eyes + look;
                const Color lid = pale && glasses != 5 ? kPaper : kInk;
                if (s.joy > 0.5f) pen.line({{ex - 3.6f, ey + 1.5f}, {ex, ey - 2.6f}, {ex + 3.6f, ey + 1.5f}}, lid, w * 1.15f);
                else if (s.open < 0.35f) pen.line({{ex - 3.6f, ey}, {ex, ey + 2.2f}, {ex + 3.6f, ey}}, lid, w * 1.1f);
                else if (owl) {
                    pen.draw(ellipse(ex, ey, 5.4f, 5.6f * s.open), fill(kGold, 0)), pen.draw(ellipse(ex + s.lookX, ey + s.lookY, 3.2f, 3.6f * s.open), flat(kInk));
                    pen.draw(circle(ex + 1.2f, ey - 1.8f, 1.3f), flat(kPaper));
                } else {
                    const float small = species_ == Species::Axolotl ? 0.82f : 1;
                    if (pale) pen.draw(ellipse(ex, ey, 4.3f, 4.6f * s.open), flat(panda ? kPaper : kGold));
                    pen.draw(ellipse(ex, ey, (dark ? 2.5f : panda ? 3 : 3.3f) * small, (dark ? 3.9f : panda ? 3.6f : 4.2f) * small * s.open), flat(kInk));
                    pen.draw(circle(ex + 1.1f, ey - 1.5f, 1.25f), flat(kPaper));
                }
            }
            // Le museau, ou le bec.
            const bool agape = s.mouth > 0.3f;
            if (owl || penguin) {
                const float wide = penguin ? 5 : 3.6f, top = penguin ? 3 : 2.2f;
                if (agape) pen.draw(blob({{look - wide * 0.75f, top + 3}, {look + wide * 0.75f, top + 3}, {look, top + 5 + 4 * s.mouth}}), fill(rgb(0xd8455a), 0));
                pen.draw(blob({{look - wide, top + 2.2f}, {look, top}, {look + wide, top + 2.2f}, {look, top + 5.5f}}), fill(kBeak, 0.1f));
            } else {
                const float my = species_ == Species::Dog ? 9 : unicorn ? 9.5f : panda ? 7.8f : species_ == Species::Axolotl ? 5 : species_ == Species::Fox ? 8.5f : 7;
                const float wide = species_ == Species::Axolotl ? 6.5f : 3.8f;
                switch (species_) {
                    case Species::Dragon: case Species::Turtle: case Species::Unicorn:
                        for (const float side : {-1.f, 1.f}) pen.draw(circle(look + side * (unicorn ? 4.5f : 2.4f), unicorn ? 8 : 4.8f, 0.95f), flat(kInk));
                        break;
                    case Species::Dog: pen.draw(ellipse(look, 4.6f, 3.7f, 2.7f), flat(kInk)), pen.draw(ellipse(look - 1, 3.9f, 1.1f, 0.6f), flat(rgb(0xffffff, 0.8f))); break;
                    case Species::Fox: case Species::Panda: pen.draw(ellipse(look, 4.8f, 2.9f, 2.1f), flat(kInk)); break;
                    case Species::Axolotl: break;
                    default: pen.draw(blob({{look - 2.3f, 3.6f}, {look + 2.3f, 3.6f}, {look, 6}}), flat(rgb(0xff6f86))); break;
                }
                if (agape) {
                    pen.draw(blob({{look - 3.4f, my + 0.6f}, {look + 3.4f, my + 0.6f}, {look + 1.8f, my + 0.6f + 4.4f * s.mouth}, {look - 1.8f, my + 0.6f + 4.4f * s.mouth}}), inked(rgb(0xd8455a), 0, w * 0.75f));
                    if (species_ == Species::Dog) pen.draw(blob({{look - 2, my + 3}, {look + 2, my + 3}, {look + 2.1f, my + 8}, {look - 2.1f, my + 8}}), inked(rgb(0xff8fa6), 0, w * 0.7f));
                } else if (wide > 4) pen.line({{look - wide, my - 0.6f}, {look - 3, my + 2.4f}, {look + 3, my + 2.4f}, {look + wide, my - 0.6f}}, kInk, w * 0.9f);
                else pen.line({{look - 3.8f, my}, {look - 2, my + 1.8f}, {look, my + 0.2f}, {look + 2, my + 1.8f}, {look + 3.8f, my}}, kInk, w * 0.85f);
                if (species_ == Species::Hamster || species_ == Species::Rabbit) pen.draw(roundRect(look - 1.5f, 8, 3, 2.8f, 0.6f), inked(kPaper, 0, w * 0.5f));
                if (s.curl < 0.5f && (species_ == Species::Cat || species_ == Species::Hamster || species_ == Species::Rabbit || species_ == Species::Fox))
                    for (const float side : {-1.f, 1.f})
                        for (const float y : {4.5f, 8.f}) pen.line({{side * b.cheeks * 0.74f, y}, {side * b.cheeks * 1.2f, y - 1.5f + (y - 6) * 0.8f}}, dark ? rgb(0xb9b5c8) : kInk, w * 0.45f);
            }
            if (glasses && glasses != 5) pen.at(0, ey + 0.5f - s.lookY * 1.3f, 0, 1, 1, [&] { drawPetGlasses(pen, glasses, dress_.tint[int(Slot::Glasses)], w, look, b.eyes); });
        });
        ears(pen, time, true);
        if (hat) pen.at(0, 14 - b.crown, 0, b.cheeks < 16 ? 0.9f : 1, 1, [&] { drawPetHat(pen, hat, dress_.tint[int(Slot::Hat)], w, look, std::clamp(-speed_ / 90, -1.f, 0.f), time); });
        if (unicorn) {
            const float x = look * 0.4f, up = hat == 4 || hat == 5 || hat == 6 ? 7.f : 0;
            pen.draw(poly({{x - 3.4f, -11.5f - up}, {x + 1, -30.5f - up}, {x + 4, -11.5f - up}}), fill(kGold, 0.12f));
            for (const float y : {-16.f, -21.f}) pen.line({{x - 2.4f + (-16 - y) * 0.25f, y - up}, {x + 3 - (-16 - y) * 0.2f, y - 2 - up}}, shade(kGold, -0.3f), w * 0.7f);
        }
    });

    if (s.paw > 0.1f && s.walk < 0.4f && !b.upright) {
        const float raise = std::min(s.paw, 1.f), far = std::max(0.f, s.paw - 1) * 9;
        const Color arm = panda ? c.dark : furOf(dress_, c, 0);
        if (do_ == Do::Eat) {
            pen.at(0, trunk().y - 7, 0, 1, 1, [&] { food(pen, species_, w); });
            for (const float side : {-1.f, 1.f}) pen.draw(limb({side * 8, trunk().y - 2}, {side * 9, trunk().y - 6}, {side * 4.5f, trunk().y - 6}, 5.5f, 5), fill(arm, 0));
        } else {
            const Pt end{11 + far, -17 - 13 * raise - far};
            const Path raised = limb({7, -15}, {13 + far, -17}, end, 6, 6.4f);
            pen.draw(raised, fill(arm, 0.08f));
            if (dress_.of(Slot::Pattern) == 5) pen.inside(raised, [&] { pen.draw(circle(end.x, end.y - 1, 5), flat(sockOf(dress_, c))); }), pen.draw(raised, line(kInk, w));
            if (panda && do_ == Do::Play) pen.at(end.x, end.y, float(now_ - start_) * 7, 1, 1, [&] {
                pen.draw(roundRect(-20, -2.1f, 40, 4.2f, 2), fill(kLeaf, 0));
                for (const float x : {-9.f, 0.f, 9.f}) pen.line({{x, -2}, {x, 2}}, kInk, w * 0.7f);
            });
        }
    }
}

// Ce qu'il y a autour : sa gamelle, ses jouets, ses tours, et ses cœurs.
void Critter::toys(Pen& pen, float time, bool front) const {
    const float t = float(now_ - start_), in = std::min(ease(t, 0, 0.3f), 1 - ease(t, seconds_ - 0.3f, seconds_)), grow = in + 0.01f;
    const float w = ink();
    const auto fill = [&](Color color, float shadow = 0.16f) { return inked(color, shadow, w); };
    const bool play = do_ == Do::Play, small = do_ == Do::Trick, big = do_ == Do::BigTrick;
    const auto sparkle = [&](float x, float y, float r, Color color, float glow) { pen.alpha = clamp01(glow) * in, pen.draw(star(x, y, r, 4, 0.36f), inked(color, 0, w * 0.7f)), pen.alpha = 1; };
    const auto rainbow = [&](float x, float y, float radius, float amount) {
        constexpr Color kArc[] = {rgb(0xff7f8a), rgb(0xffb35c), rgb(0xffe66b), rgb(0x86dc95), rgb(0x7fbcff), rgb(0xb896ff)};
        for (int i = 0; i < 6; ++i) {
            Pts arc;
            const float r = radius - float(i) * 3.1f;
            for (int k = 0; k <= 18; ++k) {
                const float a = -kPi + kPi * amount * float(k) / 18;
                arc.push_back({x + std::cos(a) * r, y + std::sin(a) * r});
            }
            pen.draw(curve(arc), line(kArc[i], 3.6f));
        }
    };

    if (!front) {
        if (play && species_ == Species::Hamster) pen.at(0, -31, 0, grow, grow, [&] {
            pen.draw(poly({{-4, 0}, {4, 0}, {18, 31}, {-18, 31}}), inked(rgb(0x8fdca6), 0.14f, 2.4f));
            pen.draw(circle(0, 0, 30), {rgb(0xfffbea, 0.9f), kInk, 7});
            pen.draw(circle(0, 0, 30), line(rgb(0xff9d3c), 3.2f));
            for (int i = 0; i < 4; ++i) pen.at(0, 0, t * 9 + float(i) * kPi / 4, 1, 1, [&] { pen.line({{-27, 0}, {27, 0}}, rgb(0xd9c9a0), 1.6f); });
        });
        if (play && species_ == Species::Unicorn) pen.alpha = in, rainbow(0, 1, 33, 1), pen.alpha = 1;
        if (small && species_ == Species::Unicorn) pen.alpha = in, rainbow(-3, -2, 46, ease(t, 0.4f, 1.8f)), pen.alpha = 1;
        if (play && species_ == Species::Rabbit && std::cos(t * 6.6f) < 0) {
            const float y = -24 + 34 * std::cos(t * 6.6f);
            pen.alpha = in, pen.draw(curve({{-13, -16}, {-19, y * 0.7f - 6}, {0, y}, {19, y * 0.7f - 6}, {13, -16}}), line(kRed, w * 1.5f)), pen.alpha = 1;
        }
        return;
    }

    if (do_ == Do::Eat && species_ != Species::Hamster && species_ != Species::Rabbit && species_ != Species::Panda)
        pen.at(17, 0, 0, grow, grow, [&] {
            food(pen, species_, w);
            pen.draw(poly({{-9, -6}, {9, -6}, {7, 1}, {-7, 1}}), inked(rgb(0x7cb8ff), 0.16f, w));
        });
    switch (species_) {
        case Species::Cat:
            if (play) pen.at(17 + wave(t, 4.2f) * 7, -6, t * 5, grow, grow, [&] {
                pen.draw(circle(0, 0, 6.5f), fill(rgb(0xff6f91)));
                pen.line({{-5, -2}, {0, 2}, {5, 0}}, kInk, 1.1f), pen.line({{-2, -6}, {1, 0}, {-1, 6}}, kInk, 1.1f);
            });
            break;
        case Species::Dog:
            if (play) pen.at(24 + wave(t, 2.2f) * 4, -6.5f - std::fabs(wave(t, 4.4f)) * 26, t * 4, grow, grow, [&] {
                pen.draw(circle(0, 0, 6.5f), fill(rgb(0xd7ec4a)));
                pen.draw(curve({{-5, -4}, {-1.5f, 0}, {-5, 4}}), line(kPaper, 1.5f)), pen.draw(curve({{5, -4}, {1.5f, 0}, {5, 4}}), line(kPaper, 1.5f));
            });
            break;
        case Species::Rabbit:
            if (play && std::cos(t * 6.6f) >= 0) {
                const float y = -24 + 27 * std::cos(t * 6.6f);
                pen.alpha = in, pen.draw(curve({{-13, -16}, {-21, y * 0.7f - 2}, {0, y}, {21, y * 0.7f - 2}, {13, -16}}), line(kRed, w * 1.5f)), pen.alpha = 1;
            }
            break;
        case Species::Fox:
            if (play) pen.at(4 + wave(t, 2.1f) * 15, -60 + wave(t, 3.3f) * 6, wave(t, 2.6f) * 0.3f, grow, grow, [&] {
                for (const float side : {-1.f, 1.f}) pen.at(0, 0, 0, side * (0.35f + 0.65f * std::fabs(wave(t, 13))), 1, [&] { pen.draw(blob({{0, 0}, {5, -8}, {11, -6}, {7, 0}, {9, 6}, {3, 5}}), fill(rgb(0x7cb8ff), 0)); });
                pen.line({{0, -4}, {0, 5}}, kInk, w * 1.2f);
            });
            if (small) for (int i = 0; i < 5; ++i) {  // les feuilles volent
                const float k = clamp01((t - 1.25f) / 1.3f), a = -2.6f + float(i) * 0.55f;
                if (k <= 0 || k >= 1) continue;
                pen.alpha = 1 - k;
                pen.at(13 + std::cos(a) * 26 * k, -3 + std::sin(a) * 30 * k + 22 * k * k, t * 5 + float(i), 1, 1, [&] { pen.draw(blob({{-5, 0}, {0, -3}, {5, 0}, {0, 3}}), fill(i % 2 ? rgb(0xff8a3d) : rgb(0xffc933), 0)); });
                pen.alpha = 1;
            }
            break;
        case Species::Panda:
            if (big && wave(t, 6.5f) > 0) sparkle(26, -46, 7.5f, kGold, wave(t, 6.5f) * 1.6f), sparkle(-22, -40, 5, rgb(0xff7fb4), wave(t, 6.5f) * 1.4f);
            break;
        case Species::Penguin:
            if (play) for (int i = 0; i < 3; ++i) {  // un peu de neige
                const float k = std::fmod(t * 1.6f + float(i) / 3, 1.f);
                pen.alpha = in * (1 - k), pen.draw(circle(-26 - k * 12 + wave(t, 2.2f) * 14, -3 - k * 8 - float(i) * 2, 3.6f + k * 2), {rgb(0xeaf6ff), rgb(0x8fc4ee), w * 0.8f}), pen.alpha = 1;
            }
            if (small) for (int i = 0; i < 4; ++i) sparkle(float(i) * 15 - 22, -44 - wave(t * 2 + float(i) * 1.3f, 2) * 8, 4.2f, rgb(0xbfe3ff), 0.6f + 0.4f * wave(t + float(i), 5));
            if (big && t < 1.5f) pen.at(34 - t * 21, -30 - 30 * std::sin(clamp01(t / 1.5f) * kPi * 0.8f) + 6, -0.6f + t, grow, grow, [&] { pen.at(0, 8, 0, 1, 1, [&] { food(pen, species_, w); }); });
            break;
        case Species::Owl:
            if (play) {
                const float x = wave(t, 1.7f) * 19, y = -66 + wave(t, 4) * 5;
                for (int i = 1; i < 4; ++i) pen.alpha = in * (0.5f - float(i) * 0.12f), pen.draw(circle(wave(t - float(i) * 0.09f, 1.7f) * 19, -66 + wave(t - float(i) * 0.09f, 4) * 5, 3.4f - float(i) * 0.6f), flat(kGold));
                pen.alpha = 1, pen.at(x, y, t * 2, grow, grow, [&] { pen.draw(star(0, 0, 7.5f, 5, 0.5f), fill(kGold, 0)); });
            }
            break;
        case Species::Turtle:
            if (play) pen.at(shape_.slide, -std::max(0.f, shape_.hop - 8), shape_.roll, grow, grow, [&] {
                pen.draw(blob({{-21, -8}, {-15, -5}, {15, -5}, {21, -8}, {17, -2.6f}, {-17, -2.6f}}), fill(rgb(0xff8a3d), 0.1f));
                for (const float x : {-10.f, 10.f}) pen.draw(circle(x, -0.6f, 2.7f), fill(kPaper, 0));
            });
            break;
        case Species::Axolotl:
            if (play) for (int i = 0; i < 5; ++i) {
                const float k = std::fmod(t / 2.4f + float(i) / 5, 1.f), r = 2.2f + k * 4.6f + float(i % 2);
                if (t < k * 2.4f) continue;
                pen.alpha = in * std::min(1.f, (1 - k) * 6);
                pen.draw(circle(13 + k * 13 + wave(k * 6 + float(i), 2) * 4, -26 - k * 38, r), {rgb(0xd8f0ff, 0.5f), rgb(0x4f95dd), w * 0.9f});
                pen.alpha = 1;
            }
            if (big) pen.at(0, -20 - shape_.hop, 0, grow, grow, [&] {
                pen.draw(circle(0, 0, 31 + wave(t, 4)), {rgb(0xd8f0ff, 0.28f), rgb(0x4f95dd), w * 1.1f});
                pen.draw(curve({{-22, -12}, {-15, -21}, {-5, -25}}), line(rgb(0xffffff, 0.9f), w * 1.6f));
            });
            break;
        case Species::Unicorn:
            if (small) sparkle(8, -66, 6.5f, kGold, 0.7f + 0.3f * wave(t, 9));
            if (big) for (int i = 0; i < 6; ++i) {
                const float k = std::fmod(t * 1.1f + float(i) / 6, 1.f);
                pen.alpha = in * (1 - k), pen.draw(star(-16 - k * 30, -14 - shape_.hop * (0.3f + 0.6f * float(i % 3) / 2), 5.5f - k * 2.5f, 5, 0.5f), fill(i % 2 ? kGold : rgb(0xff9ec4), 0)), pen.alpha = 1;
            }
            break;
        case Species::Dragon:
            if (small || (play && std::fmod(t, 1.6f) < 1.1f)) {
                const float period = small ? 0.9f : 1.6f, k = std::fmod(t, period) / (small ? 0.9f : 1.1f);
                pen.alpha = in * std::min(1.f, (1 - k) * 3);
                if (small) pen.draw(ellipse(14 + k * 16, -30 - k * 22, 3 + k * 6, 2 + k * 4.5f, -0.5f), line(rgb(0x9fa9bd), w * 1.5f));
                else {
                    const float s = 0.5f + k * 0.9f;
                    pen.at(13 + k * 8, -24 - k * 2, 1.35f, s, s, [&] {
                        pen.draw(blob({{0, -13}, {6, -3}, {4, 5}, {-4, 5}, {-6, -3}}), inked(kFire, 0, w * 0.8f));
                        pen.draw(blob({{0, -6}, {3, 0}, {2, 4}, {-2, 4}, {-3, 0}}), flat(kGold));
                    });
                }
                pen.alpha = 1;
            }
            break;
        default: break;
    }

    const Build& b = buildOf(species_);
    const float over = b.neck + b.crown + b.top * 0.5f + 3;
    if ((do_ == Do::Love || do_ == Do::Grow || big) && t > 0.2f)
        for (int i = 0; i < 3; ++i) {
            const float k = std::fmod(time / 1.7f + float(i) / 3, 1.f);
            pen.alpha = in * std::min({1.f, k * 6, (1 - k) * 3});
            const float x = (float(i) - 1) * 17 + wave(k, 7) * 3, y = -over - k * 18;
            if (do_ == Do::Love) pen.draw(heart(x, y, 5.5f), inked(rgb(0xff6f91), 0, w * 0.8f));
            else pen.draw(star(x, y, 5.5f, 4, 0.36f), inked(kGold, 0, w * 0.7f));
        }
    if (dress_.of(Slot::Coat) == kGolden) sparkle(wave(std::floor(time / 1.4f), 2.3f) * 17, -24 - wave(std::floor(time / 1.4f), 5.1f) * 17, 4.6f, kPaper, std::sin(std::fmod(time, 1.4f) / 1.4f * kPi) / std::max(in, 0.05f));
    if (do_ == Do::Nap && t > 1)
        for (int i = 0; i < 2; ++i) {
            const float k = std::fmod(time / 3 + float(i) / 2, 1.f), s = 2 + k * 3.5f, x = 22 + k * 10, y = -24 - k * 20;
            pen.alpha = std::min({1.f, k * 6, (1 - k) * 3});
            pen.draw(poly({{x - s, y - s}, {x + s, y - s}, {x - s, y + s}, {x + s, y + s}}, false), line(rgb(0x3f7de0), w));
        }
    pen.alpha = 1;
}

void Critter::draw(Pen& pen, float time) const {
    if (species_ == Species::None || size_ <= 0.02f) return;
    const Shape& s = shape_;
    const bool wheel = species_ == Species::Hamster && do_ == Do::Play;
    float spin = std::cos(s.turn);
    if (std::fabs(spin) < 0.12f) spin = spin < 0 ? -0.12f : 0.12f;
    pen.at(x_, -y_, angle_, size_ * (way_ < 0 ? -1.f : 1.f), size_, [&] {
        toys(pen, time, false);
        pen.at(s.slide, -s.hop - (wheel ? 3 : 0), 0, spin, 1, [&] {
            pen.at(0, -18, s.roll, 1, 1, [&] {
                pen.at(0, 18, 0, 1, 1, [&] {
                    behind(pen, time);
                    body(pen, time);
                    const Pt at = headAt();
                    if (s.tuck < 0.5f) pen.at(at.x * 0.72f, at.y + buildOf(species_).chin + 1.4f, 0.25f * s.walk, 1, 1, [&] { drawPetNeck(pen, dress_.of(Slot::Neck), dress_.tint[int(Slot::Neck)], ink(), std::clamp(-speed_ / 60, -1.f, 0.f) + wave(time, 2) * 0.15f); });
                    head(pen, time);
                });
            });
        });
        toys(pen, time, true);
    });
}

void drawCritter(Pen& pen, Species species, const Dress& dress, int stage, float time) {
    Critter one;
    one.become(species, dress, kGrownAt[std::clamp(stage, 0, kStages - 1)]);
    Around around;
    around.still = true;
    one.update(around);
    const float x = one.offset();
    pen.at(-x, 0, 0, 1, 1, [&] { one.draw(pen, time); });
}

float critterHeight(Species species, const Dress& dress, int stage) {
    if (species == Species::None) return 0;
    const Build& b = buildOf(species);
    constexpr float kTall[kChoices[int(Slot::Hat)]] = {0, 7, 4, 16, 16, 9, 8, 26, 16, 21, 7, 16};
    return (b.neck + b.crown + std::max(b.top, kTall[dress.of(Slot::Hat)])) * b.sizes[std::clamp(stage, 0, kStages - 1)];
}

float critterFace(Species species, int stage) { return buildOf(species).neck * buildOf(species).sizes[std::clamp(stage, 0, kStages - 1)]; }

// Cape, sac, tutu, bouée et ailes. `at` et `size` : le tronc ; `neck` : sous le menton.
void drawPetBack(Pen& pen, int back, int tint, float ink, Pt at, Pt size, Pt neck, float walk, float sway, float time, bool front) {
    const auto fill = [&](Color color, float shadow = 0.16f) { return inked(color, shadow, ink); };
    const auto own = [&](Color color) { return tint ? tintOf(tint) : color; };
    switch (back) {
        case 3:
            if (front) break;
            if (walk > 0.5f) pen.draw(blob({{neck.x + 4, neck.y - 5}, {at.x - 4, at.y - size.y - 3}, {at.x - size.x - 7, at.y - size.y * 0.4f - 2 + wave(time, 5) * 2}, {at.x - size.x - 9, at.y + size.y * 0.6f + wave(time, 5) * 2}, {at.x - 3, at.y + size.y * 0.5f}, {neck.x, neck.y + 3}}), fill(own(kRed)));
            else pen.draw(blob({{neck.x - 9, neck.y - 4}, {neck.x + 9, neck.y - 4}, {at.x + size.x + 5, at.y + 4}, {at.x + size.x + 7 + sway, 0}, {at.x, 1.5f}, {at.x - size.x - 7 + sway, 0}, {at.x - size.x - 5, at.y + 4}}), fill(own(kRed)));
            break;
        case 4: {
            const Color c = own(rgb(0x45b9e6));
            if (walk > 0.5f) {
                if (!front) break;
                pen.draw(roundRect(at.x - 18, at.y - size.y - 10, 18, 15, 5), fill(c));
                pen.draw(roundRect(at.x - 15, at.y - size.y - 3.5f, 12, 6, 2), fill(mix(c, kPaper, 0.4f), 0));
            } else if (!front) pen.draw(roundRect(at.x - size.x - 5, at.y - size.y + 1, 2 * size.x + 10, size.y * 1.75f, 7), fill(c));
            else for (const float s : {-1.f, 1.f}) pen.draw(curve({{at.x + s * size.x * 0.45f, at.y - size.y * 0.9f}, {at.x + s * size.x * 0.66f, at.y - 2}, {at.x + s * size.x * 0.9f, at.y + size.y * 0.4f}}), line(c, 2.8f));
            break;
        }
        case 5: {
            if (!front) break;
            const Color c = own(rgb(0xff9ec4));
            const float y = at.y + size.y * 0.3f, r = size.x + 7;
            Pts frill;
            for (int i = 0; i <= 8; ++i) frill.push_back({at.x - r + float(i) * r / 4, y + 4 + (i % 2 ? 4.5f : 1.5f) - std::fabs(float(i) - 4) * 0.7f});
            frill.push_back({at.x + size.x * 0.9f, y - 4}), frill.push_back({at.x, y - 2.5f}), frill.push_back({at.x - size.x * 0.9f, y - 4});
            pen.draw(blob(frill), fill(c, 0.1f));
            for (const float x : {-0.5f, 0.f, 0.5f}) pen.line({{at.x + x * size.x, y - 1}, {at.x + x * r * 1.05f, y + 4}}, mix(c, kPaper, 0.6f), ink * 0.9f);
            break;
        }
        case 6: {
            if (!front) break;
            const Color c = own(kRed);
            const float y = at.y + size.y * 0.25f, r = size.x + 3;
            const Path ring = curve({{at.x - r, y - 2}, {at.x - r * 0.6f, y + 2.6f}, {at.x, y + 4}, {at.x + r * 0.6f, y + 2.6f}, {at.x + r, y - 2}});
            pen.draw(ring, line(kInk, 7.5f + ink * 1.6f)), pen.draw(ring, line(kPaper, 7.5f));
            for (const auto& [a, b] : {std::pair{-1.f, -0.9f}, std::pair{-0.06f, 0.06f}, std::pair{0.9f, 1.f}}) pen.line({{at.x + a * r, y + 4 - a * a * 6}, {at.x + b * r, y + 4 - b * b * 6}}, c, 7.5f);
            break;
        }
        case 7: {
            if (front) break;
            const Color c = own(kPaper);
            const float flap = 0.85f + 0.15f * wave(time, 4);
            for (const float s : {-1.f, 1.f}) pen.at(at.x + s * size.x * 0.5f * (1 - walk), at.y - size.y * 0.4f, 0, s, flap, [&] {
                pen.draw(blob({{0, 3}, {4, -13}, {20, -20}, {26, -13}, {22, -8}, {23, -2}, {17, 1}, {16, 6}, {8, 7}}), fill(c, 0.12f));
                pen.line({{7, 0}, {13, -7}, {20, -10}}, mix(c, rgb(0x9fb4d6), 0.6f), ink * 0.8f), pen.line({{7, 4}, {12, 0}, {17, -2}}, mix(c, rgb(0x9fb4d6), 0.6f), ink * 0.8f);
            });
            break;
        }
        default: break;
    }
}

}  // namespace grib
