#include "parcel.h"

#include <algorithm>
#include <cmath>

namespace grib {
namespace {

constexpr Color kWrap = rgb(0xff6f91), kLid = rgb(0xff8fab), kRibbon = rgb(0xffc933), kInside = rgb(0xb83c5c);

// Elle tombe du haut, rebondit deux fois, et s'écrase un peu à chaque fois.
struct Fall {
    float height, squash, tilt;
};
Fall falling(float t) {
    constexpr float kHits[] = {0.5f, 0.95f, 1.22f};
    if (t < kHits[0]) return {190 * (1 - t * t / (kHits[0] * kHits[0])), 1.06f, 0.16f * (1 - t / kHits[0])};
    const auto hop = [&](float from, float to, float top) {
        const float u = (t - from) / (to - from);
        return Fall{top * 4 * u * (1 - u), 1 - 0.16f * std::exp(-9 * u) * std::min(1.f, top / 20), 0};
    };
    if (t < kHits[1]) return hop(kHits[0], kHits[1], 30);
    if (t < kHits[2]) return hop(kHits[1], kHits[2], 9);
    return {0, 1 - 0.05f * std::exp(-8 * (t - kHits[2])) * std::cos((t - kHits[2]) * 22), 0};
}

void bow(Pen& pen, float swing) {
    for (const float s : {-1.f, 1.f}) {
        pen.draw(blob({{0, 0}, {s * 9, -17 + s * swing}, {s * 23, -17 + s * swing}, {s * 23, -5 + s * swing}, {s * 10, 0}}), inked(kRibbon, 0.14f, 2.2f));
        pen.line({{s * 5, -3}, {s * 15, -9 + s * swing}}, shade(kRibbon, -0.2f), 1.7f);
    }
    pen.draw(circle(0, -3, 5), inked(shade(kRibbon, -0.06f), 0.1f, 2));
}

}  // namespace

void drawBox(Pen& pen, const Look* who, Box stage, float t, float time) {
    Fall fall{0, 1, 0};
    float shake = 0, open = 0, rise = 0;
    switch (stage) {
        case Box::Falling: fall = falling(t); break;
        case Box::Waiting: {
            // Quelque chose remue là-dedans.
            const float u = std::fmod(t, 2.6f);
            shake = pulse(u, 0.9f, 1, 1.5f, 1.7f);
            fall.tilt = std::sin(u * 34) * 0.05f * shake, fall.height = 3 * std::fabs(std::sin(u * 17)) * shake;
            break;
        }
        case Box::Opening: {
            shake = 1 - ease(t, 0.3f, 0.42f);
            fall.tilt = std::sin(t * 44) * 0.07f * shake, fall.squash = 1 - 0.14f * pulse(t, 0.1f, 0.34f, 0.38f, 0.5f) + 0.06f * pulse(t, 0.42f, 0.5f, 0.54f, 0.7f);
            open = ease(t, 0.4f, 0.95f), rise = ease(t, 0.5f, 1.1f) + 0.16f * pulse(t, 0.6f, 0.85f, 0.9f, 1.3f);
            break;
        }
        case Box::Open: open = rise = 1; break;
    }

    pen.at(0, -fall.height, fall.tilt, 1 / std::sqrt(fall.squash), fall.squash, [&] {
        // Le fond de la boîte, qu'on voit une fois ouverte.
        if (open > 0) pen.draw(roundRect(-36, -54, 72, 22, 2), inked(kInside, 0.3f));
        if (who && rise > 0) {
            Pose p = standing();
            const float hello = stage == Box::Open ? pulse(std::fmod(t, 4.5f), 0.2f, 0.5f, 2, 2.4f) : 0;
            p.hold = Hold::Nothing, p.mouth = Mouth::Happy, p.joy = stage == Box::Opening ? 1.f : hello, p.lookY = -0.1f;
            p.hands[0] = {-24, 4 - 24 * (1 - ease(t, 1.1f, 1.5f)) * float(stage == Box::Opening)}, p.hands[1] = {24 + 3 * hello, 4 - 30 * std::max(hello, float(stage == Box::Opening) * (1 - ease(t, 1.1f, 1.5f))) + 5 * std::sin(t * 12) * hello};
            p.tilt = 0.07f * std::sin(time * 1.7f), p.sway = 2 * std::sin(time * 2.1f);
            const float size = 0.55f + 0.45f * std::min(rise, 1.f);
            pen.inside(poly({{-130, -260}, {130, -260}, {130, -14}, {-130, -14}}), [&] {
                pen.at(0, -20 + 62 * (1 - rise), 0, size, size, [&] { drawFigure(pen, *who, p, time); });
            });
        }
        pen.draw(roundRect(-36, -46, 72, 46, 2.5f), inked(kWrap, 0.18f));
        pen.inside(roundRect(-35, -45, 70, 44, 2), [&] {
            for (int i = 0; i < 12; ++i) pen.draw(circle(-30 + float(i % 6) * 12, i < 6 ? -34.f : -14.f, 2.1f), flat(rgb(0xffffff, 0.75f)));
            pen.draw(roundRect(-6, -50, 12, 54, 0.5f), flat(kRibbon));
        });
        pen.line({{-6, -45}, {-6, -1}}, kInk, 1.4f), pen.line({{6, -45}, {6, -1}}, kInk, 1.4f);
        // Le couvercle : il saute, tourne, et finit posé à gauche, loin des voisins.
        const float side = -62 * open, high = -52 * 4 * open * (1 - open);
        pen.at(side, high - 46 + 44 * open * open, -(open * 2 * 3.14159f + 0.2f * open), 1, 1, [&] {
            pen.draw(roundRect(-40, -11, 80, 15, 3), inked(kLid, 0.12f));
            pen.draw(roundRect(-6, -11, 12, 15, 0.5f), inked(kRibbon, 0, 1.4f));
            pen.at(0, -10, 0, 1, 1, [&] { bow(pen, 2 * std::sin(t * 30) * shake); });
        });
    });
    if (stage != Box::Opening) return;
    // Les confettis.
    constexpr Color kPaperBits[] = {rgb(0xff6f91), rgb(0xffc933), rgb(0x6cc46a), rgb(0x45b9e6), rgb(0x9162e4)};
    const float u = t - 0.42f;
    if (u <= 0) return;
    for (int i = 0; i < 26; ++i) {
        const float a = float(i) * 2.399f, speed = 70 + float((i * 37) % 60), x = std::cos(a) * speed * u * 1.1f, y = -60 - (150 + float((i * 53) % 70)) * u + 210 * u * u;
        const float size = 1 - ease(u, 0.8f, 1.25f);
        if (size > 0 && y < 6) pen.at(x, y, a + u * 9, size, size * std::fabs(std::cos(u * 8 + a)) + 0.15f, [&] { pen.draw(roundRect(-3, -2, 6, 4, 0.6f), {kPaperBits[i % 5], kInk, 1}); });
    }
}

}  // namespace grib
