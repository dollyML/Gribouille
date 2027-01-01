#include "figure.h"

#include <algorithm>
#include <cmath>

namespace grib {
namespace parts {

Path turned(Path path, float turn, float radius, float push) {
    for (Pt& p : path.points) {
        const float k = 1 - (p.x / radius) * (p.x / radius);
        if (k > 0) p.x += turn * push * k;
    }
    return path;
}

Path swung(Path path, float sway, float from) {
    for (Pt& p : path.points)
        if (p.y > from) p.x += sway * (p.y - from) / 40;
    return path;
}

}  // namespace parts

using namespace parts;

Look dressed(const Look& look, const Wear& wear) {
    Look out = look;
    const auto add = [](Item& chosen, const Item& more) {
        if (more && !(more.spare && chosen)) chosen = more;
    };
    add(out.hat, wear.hat), add(out.glasses, wear.glasses), add(out.neck, wear.neck), add(out.top, wear.top), add(out.back, wear.back);
    return out;
}

namespace {

constexpr Color kRed = rgb(0xe5243b), kBlue = rgb(0x3f7de0), kGold = rgb(0xffc933), kSky = rgb(0x7cc4f5);

Pt shoulderOf(const Pose& pose) { return {pose.turn * 1.5f, pose.hip - 27 * pose.torso}; }

// Chaque effet tourne en boucle sur le temps, et son intensité règle sa présence.
void drawEffects(Pen& pen, const Pose& pose, float time, Pt head) {
    const auto cycle = [time](float seconds, float shift) { return std::fmod(time / seconds + shift, 1.f); };
    const float a = pen.alpha;
    const auto show = [&](float amount, float t) { pen.alpha = a * clamp01(amount * 1.4f) * std::min({1.f, t * 6, (1 - t) * 3.5f}); };

    if (const float on = pose.fx[FxZzz]; on > 0.02f)
        for (int i = 0; i < 3; ++i) {
            const float t = cycle(3, float(i) / 3), s = 3 + t * 7;
            show(on, t);
            const float x = head.x + 24 + t * 24 + std::sin(t * 7) * 3, y = head.y - 18 - t * 38;
            pen.draw(poly({{x - s, y - s}, {x + s, y - s}, {x - s, y + s}, {x + s, y + s}}, false), line(kBlue, 3.2f));
        }
    if (const float on = pose.fx[FxHearts]; on > 0.02f)
        for (int i = 0; i < 4; ++i) {
            const float t = cycle(2, float(i) * 0.27f), side = i % 2 ? 1.f : -1.f;
            show(on, t);
            pen.at(head.x + side * (30 + float(i) * 3) + std::sin(t * 7 + float(i)) * 4, head.y + 4 - t * 52, side * 0.22f, 1, 1,
                   [&] { pen.draw(heart(0, 0, 6.5f + float(i % 3) * 1.6f), inked(rgb(0xff6f91), 0.2f, 2)); });
        }
    if (const float on = pose.fx[FxNotes]; on > 0.02f)
        for (int i = 0; i < 3; ++i) {
            const float t = cycle(2.4f, float(i) / 3), side = i == 1 ? -1.f : 1.f;
            show(on, t);
            const float x = head.x + side * (34 + t * 10) + std::sin(t * 9) * 3, y = head.y - 6 - t * 40;
            const Color c = i == 0 ? rgb(0x7a4dff) : i == 1 ? rgb(0xff6a3d) : rgb(0x1fa35a);
            pen.line({{x + 3, y}, {x + 3.5f, y - 13}, {x + 10, y - 10}}, c, 2.6f);
            pen.draw(ellipse(x, y, 4.2f, 3.2f, -0.3f), inked(c, 0, 1.4f));
        }
    if (const float on = pose.fx[FxAnger]; on > 0.02f) {
        pen.alpha = a * clamp01(on * 2);
        const float s = on * (1 + 0.08f * std::sin(time * 14));
        pen.at(head.x + 30, head.y - 27, 0.15f, s, s, [&] {
            for (int i = 0; i < 4; ++i)
                pen.at(0, 0, float(i) * 1.5708f, 1, 1, [&] { pen.line({{-10, -3.4f}, {-3.4f, -3.4f}, {-3.4f, -10}}, kRed, 3.2f); });
        });
    }
    if (const float on = pose.fx[FxSurprise]; on > 0.02f) {
        pen.alpha = a * clamp01(on * 2);
        for (const float angle : {-0.65f, 0.f, 0.65f}) {
            const float from = 45, to = from + 13 * on;
            pen.line({{head.x + std::sin(angle) * from, head.y - std::cos(angle) * from}, {head.x + std::sin(angle) * to, head.y - std::cos(angle) * to}}, kInk, 3.2f);
        }
    }
    if (const float on = pose.fx[FxQuestion]; on > 0.02f) {
        pen.alpha = a * clamp01(on * 2);
        const float x = head.x + 36, y = head.y - 32 + std::sin(time * 4) * 2;
        pen.line({{x - 6, y - 7}, {x - 1, y - 12}, {x + 6, y - 8}, {x + 3, y - 1}, {x, y + 3}}, kBlue, 3.6f);
        pen.draw(circle(x, y + 10, 1.6f), {kBlue, kBlue, 1.5f});
    }
    if (const float on = pose.fx[FxSweat]; on > 0.02f)
        for (int i = 0; i < 2; ++i) {
            const float t = cycle(1.5f, float(i) * 0.5f), side = i ? 1.f : -1.f;
            show(on, t);
            const float x = head.x + side * (31 + t * 7), y = head.y - 18 + t * 24;
            pen.draw(blob({{x, y - 6}, {x + 3.6f, y + 1}, {x, y + 4.6f}, {x - 3.6f, y + 1}}), inked(kSky, 0.1f, 1.8f));
        }
    if (const float on = pose.fx[FxTears]; on > 0.02f)
        for (int i = 0; i < 4; ++i) {
            const float t = cycle(1.1f, float(i) * 0.25f), side = i % 2 ? 1.f : -1.f;
            show(on, t);
            const float x = head.x + pose.turn * 10 + side * (15 + t * 13), y = head.y + 9 - std::sin(t * 2.6f) * 7 + t * t * 26;
            pen.draw(blob({{x, y - 4.6f}, {x + 3, y + .6f}, {x, y + 3.6f}, {x - 3, y + .6f}}), inked(kSky, 0, 1.6f));
        }
    if (const float on = pose.fx[FxDizzy]; on > 0.02f)
        for (int i = 0; i < 4; ++i) {
            const float r = time * 4 + float(i) * 1.5708f;
            pen.alpha = a * clamp01(on * 2) * (std::sin(r) < -0.3f ? 0.45f : 1);
            pen.draw(star(head.x + std::cos(r) * 32, head.y - 37 + std::sin(r) * 8, 6.5f), inked(kGold, 0.12f, 1.7f));
        }
    if (const float on = pose.fx[FxBreath]; on > 0.02f) {
        const float t = cycle(2.6f, 0);
        pen.alpha = a * on * std::min({1.f, t * 5, (1 - t) * 1.6f}) * 0.85f;
        const float s = 4 + t * 9, x = head.x + pose.turn * 12 + 20 + t * 24, y = head.y + 17 - t * 9;
        pen.draw(blob({{x - s, y}, {x - s * .4f, y - s * .8f}, {x + s * .5f, y - s * .6f}, {x + s, y + s * .1f}, {x, y + s * .6f}}), {kPaper, rgb(0x9fb4cc), 1.6f});
    }
    if (const float on = pose.fx[FxSparkle]; on > 0.02f)
        for (int i = 0; i < 5; ++i) {
            const float t = cycle(1.6f, float(i) * 0.2f), angle = float(i) * 1.257f + 0.4f, s = std::sin(t * 3.1416f) * (5 + float(i % 2) * 3);
            pen.alpha = a * clamp01(on * 2);
            if (s > 0.6f)
                pen.draw(star(head.x + std::cos(angle) * 47, head.y - 4 + std::sin(angle) * 36, s, 4, 0.34f), inked(kGold, 0, 1.5f));
        }
    if (const float on = pose.fx[FxCloud]; on > 0.02f) {
        // Le petit nuage gris des jours tristes.
        pen.alpha = a * clamp01(on * 1.6f);
        const float x = head.x + std::sin(time * 1.3f) * 3, y = head.y - 54;
        for (int i = 0; i < 4; ++i) {
            const float t = cycle(0.8f, float(i) * 0.27f), rx = x - 17 + float(i) * 11;
            pen.line({{rx, y + 9 + t * 15}, {rx - 1.5f, y + 14 + t * 15}}, kBlue, 2.2f);
        }
        pen.draw(blob({{x - 25, y + 6}, {x - 27, y - 4}, {x - 15, y - 10}, {x - 4, y - 16}, {x + 9, y - 12}, {x + 22, y - 8}, {x + 26, y + 3}, {x + 15, y + 8}, {x, y + 6}, {x - 13, y + 9}}), inked(rgb(0xb7bfcd), 0.18f));
    }
    if (const float on = pose.fx[FxBolt]; on > 0.02f)
        for (const float side : {-1.f, 1.f}) {
            pen.alpha = a * clamp01(on * 2);
            pen.at(head.x + side * 45, head.y - 14, side * 0.25f, on, on * (1 + 0.12f * std::sin(time * 16)), [&] {
                pen.draw(poly({{2, -13}, {-6, 2}, {0, 1}, {-3, 13}, {7, -3}, {1, -2}}), inked(kGold, 0.12f, 2));
            });
        }
    if (const float on = pose.fx[FxCrumbs]; on > 0.02f)
        for (int i = 0; i < 5; ++i) {
            const float t = cycle(0.7f, float(i) * 0.2f);
            show(on, t);
            pen.draw(circle(head.x + pose.turn * 9 + (float(i) - 2) * (4 + t * 5), head.y + 20 + t * t * 26, 1.5f), {rgb(0xc98d4f), kInk, 0.9f});
        }
    if (const float on = pose.fx[FxDust]; on > 0.02f)
        for (int i = 0; i < 4; ++i) {
            const float t = cycle(0.5f, float(i) * 0.25f), dir = pose.turn > 0 ? -1.f : 1.f;
            show(on, t);
            const float x = dir * (18 + t * 46), size = 3.2f * (1 - t * 0.5f);
            pen.draw(circle(x, -4 - t * 6, size), {rgb(0xf0ead8), rgb(0x9a937f), 1.4f});
            pen.draw(circle(x - dir * 5, -2.5f - t * 3, size * 0.65f), {rgb(0xf0ead8), rgb(0x9a937f), 1.3f});
        }
    if (const float on = pose.fx[FxSnow]; on > 0.02f)
        for (int i = 0; i < 7; ++i) {
            const float t = cycle(4.2f, float(i) * 0.143f), x = -70 + float((i * 53) % 140) + std::sin(t * 8 + float(i)) * 6;
            show(on, t);
            pen.draw(circle(x, -150 + t * 148, 2.6f + float(i % 2)), {kPaper, rgb(0x9fb4cc), 1.3f});
        }
    if (const float on = pose.fx[FxRain]; on > 0.02f)
        for (int i = 0; i < 9; ++i) {
            const float t = cycle(0.75f, float(i) * 0.111f), x = -76 + float((i * 47) % 152);
            show(on * 0.8f, t);
            pen.line({{x, -150 + t * 146}, {x - 2.5f, -139 + t * 146}}, rgb(0x4f95dd), 2.1f, 0.3f);
        }
    if (const float on = pose.fx[FxBubbles]; on > 0.02f)
        for (int i = 0; i < 7; ++i) {
            // Des bulles de savon, de toutes les tailles.
            const float t = cycle(3.4f, float(i) * 0.143f), r = (3.5f + float((i * 5) % 7)) * std::min(1.f, t * 5);
            const float x = head.x + 30 + t * 34 - float(i % 3) * 24 * t + std::sin(t * 6 + float(i)) * 6, y = head.y + 6 - t * 88;
            show(on * 0.9f, t);
            pen.draw(circle(x, y, r), {rgb(0xd8f0ff, 0.45f), rgb(0x6fa8dc), 1.7f});
            pen.line({{x - r * 0.5f, y - r * 0.1f}, {x - r * 0.25f, y - r * 0.5f}}, kPaper, 1.8f);
        }
    if (const float on = pose.fx[FxPuff]; on > 0.02f) {
        // Pouf ! Un nuage de magicien.
        pen.alpha = a * clamp01(on * 1.5f);
        for (int i = 0; i < 7; ++i) {
            const float angle = float(i) * 0.9f + 0.3f, far = 12 * on + 5;
            pen.draw(circle(head.x + 30 + std::cos(angle) * far, head.y + 22 + std::sin(angle) * far, 5 + 5 * on), {i % 2 ? rgb(0xf3e9ff) : kPaper, rgb(0xb9a7dd), 1.5f});
        }
    }
    if (pose.bug > 0.02f) {
        pen.alpha = a * clamp01(pose.bug * 3);
        const float flap = 0.35f + 0.65f * std::fabs(std::sin(time * (pose.bug > 1.5f ? 2.2f : 13)));
        pen.at(head.x + pose.bugX, head.y + pose.bugY, 0.15f, 1, 1, [&] {
            for (const float s : {-1.f, 1.f})
                pen.at(0, 0, 0, s * flap, 1, [&] {
                    pen.draw(blob({{1, 0}, {5, -11}, {15, -12}, {14, -2}}), inked(rgb(0xff9d3c), 0.16f, 1.8f));
                    pen.draw(blob({{1, 1}, {12, 1}, {10, 9}, {3, 8}}), inked(rgb(0x7a4dff), 0.16f, 1.8f));
                });
            pen.line({{0, -6}, {0, 7}}, kInk, 3);
            pen.line({{0, -6}, {-4, -12}}, kInk, 1.3f), pen.line({{0, -6}, {4, -12}}, kInk, 1.3f);
        });
    }
    pen.alpha = a;
}

void drawPillow(Pen& pen, Pt head) {
    pen.draw(blob({{head.x - 34, 1}, {head.x - 37, -10}, {head.x - 20, -15}, {head.x + 8, -14}, {head.x + 27, -12}, {head.x + 26, 1}, {head.x - 4, 3}}), inked(kPaper, 0.1f));
    pen.line({{head.x - 30, -3}, {head.x - 24, -6}}, rgb(0xa9b2c6), 1.6f, 0.5f);
}

// Une couverture en carreaux cousus. `k` : bien bordée (1) ou tirée (vers 0).
void drawBlanket(Pen& pen, const Pose& pose, float breath) {
    const float k = pose.blanket;
    if (k <= 0.02f) return;
    const Color wool = rgb(0x6f8fe0), square = rgb(0xffd95c), trim = rgb(0xfff3c9);
    const bool lying = pose.lie > 0.5f;
    const float slip = (1 - k) * 60;
    Path cover;
    if (lying)
        cover = blob({{-26 + slip, 8}, {-27 + slip, -18}, {-20 + slip, -38 - breath}, {2 + slip, -41 - breath * 1.5f}, {28 + slip, -35 - breath}, {49 + slip, -27}, {58 + slip, -8}, {57 + slip, 9}, {38 + slip, 6}, {18 + slip, 10}, {-4 + slip, 6}});
    else {
        const float top = shoulderOf(pose).y - 2 + slip * 0.5f;
        cover = blob({{-9, top}, {-23, top + 7}, {-31, top + 27}, {-30, 9}, {-15, 7}, {0, 11}, {15, 7}, {30, 9}, {31, top + 27}, {23, top + 7}, {9, top}, {0, top + 5}});
    }
    pen.draw(cover, inked(wool, 0.2f));
    pen.inside(cover, [&] {
        const int shift = lying ? int(slip) : 0;
        for (int row = 0; row < 7; ++row)
            for (int col = -4; col < 7; ++col)
                if ((row + col) % 2 == 0) {
                    const float x = float(col * 15 + shift) - 2, y = float(row * 13) - 58;
                    pen.draw(poly({{x, y}, {x + 15, y + 1}, {x + 14, y + 13}, {x - 1, y + 12}}), flat(mix(wool, square, 0.55f + 0.2f * float((row * 3 + col * 5 + 40) % 3))));
                }
        if (lying) pen.line({{-22 + slip, 9}, {-21 + slip, -18}, {-14 + slip, -42}}, trim, 9);
    });
    pen.draw(cover, line(kInk, 2.4f));
    if (!lying) pen.line({{0, shoulderOf(pose).y + 4}, {2, -8}, {0, 10}}, kInk, 2, 0.5f);
}

// Trois balles en l'air, ou un ballon qui rebondit à côté de lui.
void drawToys(Pen& pen, const Pose& pose, float time, Pt head) {
    if (isProp(pose.hold)) {
        const float way = pose.mirror ? -1.f : 1.f;
        pen.at(0, 0, 0, way, 1, [&] { around(pen, pose.mirror ? mirrored(pose) : pose, time, {head.x * way, head.y}); });
    }
    if (pose.hold == Hold::Juggle)
        for (int i = 0; i < 3; ++i) {
            const float t = std::fmod(time * 0.9f + float(i) / 3, 1.f), side = std::fmod(time * 0.9f + float(i) / 3, 2.f) < 1 ? 1.f : -1.f;
            pen.draw(circle(head.x + side * (1 - 2 * t) * 25, head.y + 24 - std::sin(t * 3.1416f) * 82, 6.5f * pose.grip + 0.1f), inked(i == 0 ? kRed : i == 1 ? kBlue : kGold, 0.2f, 2));
        }
    if (pose.hold == Hold::Ball) {
        const float up = std::fabs(std::sin(time * 5.2f));
        pen.at(pose.x + 36, -9 - up * 26, time * 3, pose.grip, pose.grip, [&] {
            pen.draw(circle(0, 0, 9.5f), inked(rgb(0xff8a3d), 0.2f));
            pen.line({{-9, 0}, {0, 2}, {9, 0}}, kInk, 1.5f), pen.line({{0, -9}, {2, 0}, {0, 9}}, kInk, 1.5f);
        });
    }
}

void drawBody(Pen& pen, const Look& look, const Pose& pose, float time) {
    const Pt shoulder = shoulderOf(pose);
    const float headY = shoulder.y - 31 + pose.headY;
    const auto head = [&](auto&& part) {
        pen.at(shoulder.x + pose.headX + pose.turn * 2, headY, pose.tilt, 1, 1, [&] { part(pen, look, pose); });
    };
    if (look.body.is("ghost")) {
        // Un fantôme n'a pas de jambes : son drap flotte.
        pen.at(0, std::sin(time * 2.2f) * 2.5f - 4, 0, 1, 1, [&] {
            const float top = shoulder.y - 8, sway = pose.sway;
            const float w = std::sin(time * 3) * 2;
            head(headBack);
            pen.draw(swung(blob({{-26, top}, {26, top}, {28, top + 20}, {29, 3 + w}, {19, -3}, {10, 5 - w}, {0, -3}, {-10, 5 + w}, {-19, -3}, {-29, 3 - w}, {-28, top + 20}}), sway * 1.5f, top), inked(look.skin, 0.14f));
            head(parts::head);
            held(pen, look, pose, shoulder, false);
            for (int i = 0; i < 2; ++i) arm(pen, look, pose, shoulder, i);
            held(pen, look, pose, shoulder, true);
        });
        return;
    }
    back(pen, look, pose, shoulder);
    head(headBack);
    tail(pen, look, pose);
    // En marche, le bras du fond passe derrière le corps.
    const int far = pose.turn > 0.25f ? 1 : pose.turn < -0.25f ? 0 : -1;
    if (far >= 0) arm(pen, look, pose, shoulder, far);
    if (pose.hip < -20) legs(pen, look, pose);
    torso(pen, look, pose, shoulder);
    if (pose.hip >= -20) legs(pen, look, pose);
    skirt(pen, look, pose);
    neck(pen, look, pose, shoulder);
    head(parts::head);
    if (pose.lie < 0.5f) drawBlanket(pen, pose, 0);
    if (pose.blanket < 0.5f || pose.lie > 0.5f) {
        held(pen, look, pose, shoulder, false);
        for (int i = 0; i < 2; ++i)
            if (i != far) arm(pen, look, pose, shoulder, i);
        held(pen, look, pose, shoulder, true);
    }
}

}  // namespace

void drawFigure(Pen& pen, const Look& look, const Pose& pose, float time) {
    Pt head{shoulderOf(pose).x + pose.headX + pose.turn * 2, shoulderOf(pose).y - 31 + pose.headY};
    const float c = std::cos(pose.lean), s = std::sin(pose.lean);
    const Pt at{pose.x + head.x * c - head.y * s, pose.y + head.x * s + head.y * c};
    if (const float size = ease(pose.lie, 0.4f, 0.95f); pose.lie > 0.5f) pen.at(at.x, 0, 0, size, size, [&] { drawPillow(pen, {}); });
    pen.at(pose.x, pose.y, pose.lean, 1 / std::sqrt(pose.squash), pose.squash, [&] { drawBody(pen, look, pose, time); });
    if (pose.lie > 0.5f) pen.at(pose.x, 0, 0, 1, 1, [&] { drawBlanket(pen, pose, std::sin(time * 1.8f) * 1.3f); });
    drawToys(pen, pose, time, at);
    drawEffects(pen, pose, time, at);
}

void carry(Pose& pose, const Look& look) {
    if (pose.hold != Hold::Own || !look.hand) return;
    for (auto n : {"guitar", "pad", "popcorn", "camera", "book", "record"})
        if (look.hand.is(n)) {
            pose.hands[0] = {-12, 17}, pose.hands[1] = {13, 16};
            return;
        }
    for (auto n : {"ball", "shield"})
        if (look.hand.is(n)) return;
    if (look.hand.is("sticks")) pose.hands[0] = {-22, 12};
    pose.hands[1] = {22, 12};
}

void drawHeadOnly(Pen& pen, const Look& look, const Pose& pose) {
    headBack(pen, look, pose);
    parts::head(pen, look, pose);
}

void drawThing(Pen& pen, Hold thing) {
    if (thing == Hold::Ball || thing == Hold::Juggle) return pen.draw(circle(0, -6, 9), inked(rgb(0xff6a5c), 0.2f));
    if (isInstrument(thing)) return instrument(pen, thing);
    Pose pose;
    pose.hold = thing;
    pose.hands[0] = pose.hands[1] = {};
    for (const bool front : {false, true}) held(pen, Look{}, pose, {}, front);
}

}  // namespace grib
