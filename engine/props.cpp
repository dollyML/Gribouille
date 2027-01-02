#include <algorithm>
#include <cmath>

#include "figure.h"
#include "habits.h"

// Tout ce qu'il sort de ses poches. `pose.grip` : l'objet apparaît en grandissant ; `pose.prop` : où il en est.
// On dessine toujours comme si l'objet était à sa droite (voir Pose::mirror).
namespace grib {

Pt planeAt(float u) {
    // Il part vers la droite, monte, fait une boucle, et revient se planter derrière sa tête.
    const float a = u * 6.2831853f;
    return {34 + 62 * std::sin(a) * (1 - 0.35f * u) - 34 * u * u, -62 - 78 * std::sin(a / 2) + 12 * u - 14 * std::sin(a * 2)};
}

namespace parts {
namespace {

constexpr Color kGold = rgb(0xffc933), kSteel = rgb(0xc9ced9), kWood = rgb(0xb9824f), kDark = rgb(0x4b4f5c), kRed = rgb(0xe5243b), kBlue = rgb(0x3f7de0), kGreen = rgb(0x5fbf5a), kPink = rgb(0xff8fb1),
                kViolet = rgb(0x8a63f0), kSky = rgb(0x9fdcf5);

// Une valeur toujours la même pour un même numéro, de 0 à 1.
float lot(int n) { return float((std::uint32_t(n) * 2654435761u >> 16) % 1000) / 1000; }

void phone(Pen& pen) {
    pen.draw(roundRect(-7, -20, 14, 24, 3.2f), inked(rgb(0x59c3b6), 0.18f, 2.2f));
    pen.draw(roundRect(-4.8f, -17.6f, 5.6f, 6, 2), flat(rgb(0x2f8f86)));
    pen.draw(circle(-2.9f, -15.6f, 1.2f), flat(kInk)), pen.draw(circle(-1, -13.4f, 1), flat(kInk));
    pen.draw(heart(0, -5, 2.6f), flat(kPaper));
}

void spectacles(Pen& pen) {
    for (const float s : {-1.f, 1.f}) pen.draw(circle(s * 8.5f, 0, 6.6f), {rgb(0xd6f1ff, 0.6f), rgb(0x8a4b2a), 2.6f});
    pen.line({{-2.4f, -1}, {0, -2.4f}, {2.4f, -1}}, rgb(0x8a4b2a), 2.4f);
    pen.line({{-10, -3}, {-7, -5}}, kPaper, 1.6f), pen.line({{7, -3}, {10, -5}}, kPaper, 1.6f);
}

// Deux cartes appuyées l'une contre l'autre.
void tent(Pen& pen, float x, float y, float fall, int which) {
    const float drop = fall * (0.6f + lot(which)), side = lot(which + 7) > 0.5f ? 1.f : -1.f;
    for (const float s : {-1.f, 1.f})
        pen.at(x + s * (4 + drop * 9) + side * drop * 6, std::min(-1.5f, y - 8 + drop * 26), s * (-0.42f - drop * (1.1f + 0.4f * lot(which + int(s)))), 1, 1, [&] {
            pen.draw(roundRect(-1.8f, -9.5f, 3.6f, 19, 1), inked(s < 0 ? kPaper : rgb(0xffd9d9), 0.05f, 1.7f));
        });
}

void dino(Pen& pen, float wink) {
    const Color green = rgb(0x8fd66b);
    pen.draw(blob({{-7, 4}, {-8, -5}, {-4, -12}, {4, -13}, {12, -9}, {12, -4}, {5, -2}, {7, 4}}), inked(green, 0.18f, 2));
    for (int i = 0; i < 3; ++i) pen.draw(poly({{-8.5f + float(i) * 2.2f, -5 - float(i) * 3.4f}, {-13 + float(i) * 3, -8 - float(i) * 4}, {-6.5f + float(i) * 3, -9 - float(i) * 3}}), inked(rgb(0xffa64d), 0, 1.4f));
    pen.draw(ellipse(4, -8, 1.5f, 2 * wink + 0.2f), flat(kInk));
    pen.line({{7, -5.4f}, {10, -5}}, kInk, 1.4f);
}

}  // namespace

void inHands(Pen& pen, const Pose& pose, Pt r, Pt l, Pt shoulder, bool front) {
    const Pt mid{(r.x + l.x) / 2, (r.y + l.y) / 2};
    const float size = std::max(0.05f, pose.grip), at = pose.prop;
    const auto hold = [&](Pt p, float rot, auto&& content) { pen.at(p.x, p.y, rot, size, size, content); };
    switch (pose.hold) {
        case Hold::Cell: case Hold::Feed: case Hold::Chat:
            if (!front) hold(pose.hold == Hold::Cell ? r : Pt{mid.x, mid.y + 3}, pose.hold == Hold::Cell ? at : 0, [&] { phone(pen); });
            break;
        case Hold::Selfie:
            if (!front) hold(r, 0.35f, [&] { phone(pen); });
            if (front && at > 0.05f) pen.draw(star(r.x + 3, r.y - 15, 20 * at, 8, 0.3f), {rgb(0xfffbe0), kGold, 1.6f});
            break;
        case Hold::Console:
            if (!front) hold(mid, 0, [&] {
                pen.draw(roundRect(-20, -11, 40, 20, 6), inked(kViolet, 0.16f));
                pen.draw(roundRect(-12, -11, 24, 20, 1), inked(rgb(0x3b3f4c), 0, 1.8f));
                pen.draw(star(0, -1, 4.6f), flat(kGold));
                pen.draw(circle(-16, -4, 1.5f), flat(kPaper)), pen.draw(circle(16, -4, 1.5f), flat(kPaper));
            });
            break;
        case Hold::File:
            if (front) hold(r, -1.15f, [&] { pen.draw(roundRect(-2.4f, -22, 4.8f, 27, 2.2f), inked(rgb(0xffa9c4), 0.1f, 1.8f)); });
            break;
        case Hold::Comb:
            if (front) hold(r, -0.9f, [&] {
                pen.draw(roundRect(-3.4f, -22, 5.6f, 28, 2), inked(kRed, 0.1f, 1.9f));
                for (float y = -20; y < -2; y += 3.4f) pen.line({{-3.4f, y}, {-7.5f, y}}, kInk, 1.3f);
            });
            break;
        case Hold::Toothbrush:
            if (front) hold(r, -1.25f, [&] {
                pen.draw(roundRect(-2, -19, 4, 26, 2), inked(rgb(0x45c4d8), 0.1f, 1.8f));
                pen.draw(roundRect(-6.5f, -19, 5, 8, 1.4f), inked(kPaper, 0.1f, 1.6f));
            });
            break;
        case Hold::Mirror:
            if (!front) hold(r, 0.12f, [&] {
                pen.line({{0, 5}, {0, -7}}, kInk, 6.4f), pen.line({{0, 4}, {0, -7}}, kGold, 3);
                pen.draw(ellipse(0, -18, 11.5f, 13.5f), inked(kGold, 0.14f));
                pen.draw(ellipse(0, -18, 8.2f, 10.2f), {kSky, rgb(0x9a7423), 1.4f});
                pen.line({{-4, -17}, {1, -24}}, kPaper, 2.4f), pen.line({{-1.5f, -14}, {4, -21.5f}}, kPaper, 1.6f);
            });
            break;
        case Hold::Cloth:
            // Ses lunettes passent de ses mains à son nez.
            if (front) {
                const float up = clamp01(at);
                const Pt nose{shoulder.x + pose.headX, shoulder.y - 30 + pose.headY};
                hold({l.x + 7 + (nose.x - l.x - 7) * up, l.y - 2 + (nose.y - l.y + 2) * up}, pose.tilt * up, [&] { spectacles(pen); });
                if (up < 0.5f) hold(r, 0.1f, [&] { pen.draw(blob({{-7, -6}, {1, -8}, {8, -5}, {6, 3}, {9, 9}, {-1, 6}, {-8, 8}, {-6, 1}}), inked(rgb(0xffe08a), 0.14f, 1.8f)); });
            }
            break;
        case Hold::Cube:
            if (!front) hold({mid.x, mid.y - 3}, 0.1f * std::sin(at * 3.1416f), [&] {
                constexpr Color kFaces[] = {kRed, kBlue, kGold, kGreen, kPaper, rgb(0xff8a3d)};
                pen.draw(poly({{-12, -12}, {-7, -17}, {16, -17}, {12, -12}}), inked(rgb(0xffe48a), 0, 1.8f));
                pen.draw(poly({{12, -12}, {16, -17}, {16, 7}, {12, 12}}), inked(rgb(0x3f7de0), 0.1f, 1.8f));
                pen.draw(roundRect(-12, -12, 24, 24, 1.5f), inked(kInk, 0, 2));
                for (int i = 0; i < 9; ++i) {
                    const int mix = int(at) * (i % 3 + 1) + i;
                    pen.draw(roundRect(-10.6f + float(i % 3) * 7.3f, -10.6f + float(i / 3) * 7.3f, 6.2f, 6.2f, 1), flat(at > 90 ? kRed : kFaces[int(lot(mix) * 6) % 6]));
                }
            });
            break;
        case Hold::Knitting:
            if (front) {
                const float long_ = at * 34;
                hold({mid.x, mid.y}, 0, [&] {
                    pen.draw(poly({{-9, -2}, {9, -2}, {9.5f, 3 + long_}, {-9.5f, 3 + long_}}), inked(rgb(0xff7f6b), 0.12f, 2));
                    for (float y = 4; y < long_ + 1; y += 6) pen.line({{-8, y}, {-4, y + 2.4f}, {0, y}, {4, y + 2.4f}, {8, y}}, kPaper, 1.6f);
                });
                pen.line({{r.x + 4, r.y + 3}, {mid.x - 6, mid.y - 6}}, kInk, 3.8f), pen.line({{r.x + 4, r.y + 3}, {mid.x - 6, mid.y - 6}}, kSteel, 1.8f);
                pen.line({{l.x - 4, l.y + 3}, {mid.x + 6, mid.y - 6}}, kInk, 3.8f), pen.line({{l.x - 4, l.y + 3}, {mid.x + 6, mid.y - 6}}, kSteel, 1.8f);
            }
            break;
        case Hold::Plane:
            if (front && at < 1.5f) {
                const float folded = clamp01(at);
                hold(folded < 0.9f ? Pt{mid.x, mid.y - 2} : Pt{r.x, r.y - 3}, folded < 0.9f ? 0 : -0.2f, [&] {
                    if (folded < 0.9f) {
                        // La feuille se plie en deux, puis en pointe.
                        const float half = 12 * (1 - 0.55f * ease(folded, 0, 0.45f)), tip = 9 * ease(folded, 0.45f, 0.9f);
                        pen.draw(poly({{-half, -11 + tip}, {0, -11 - tip * 0.3f}, {half, -11 + tip}, {half, 9}, {-half, 9}}), inked(kPaper, 0.06f, 1.9f));
                        pen.line({{0, -10}, {0, 8}}, rgb(0x9fb4cc), 1.3f);
                    } else {
                        pen.draw(poly({{20, -3}, {-12, -10}, {-7, -2}, {-10, 5}}), inked(kPaper, 0.08f, 1.9f));
                        pen.line({{20, -3}, {-7, -2}}, rgb(0x9fb4cc), 1.5f);
                    }
                });
            }
            break;
        case Hold::Yoyo:
            if (front) {
                const float turn = pose.propX, x = r.x + std::sin(turn) * at, y = r.y + 4 + std::cos(turn) * at;
                pen.line({{r.x, r.y + 3}, {x, y}}, kInk, 1.4f);
                pen.at(x, y, at * 0.22f, size, size, [&] {
                    pen.draw(circle(0, 0, 7.4f), inked(kRed, 0.16f, 2));
                    pen.draw(circle(0, 0, 3), {kGold, kInk, 1.2f});
                    pen.line({{-5.4f, 0}, {-3.4f, 0}}, kPaper, 1.6f);
                });
            }
            break;
        case Hold::Tissue:
            if (front) hold(r, 0, [&] {
                pen.draw(blob({{-8, -12}, {-2, -9}, {5, -13}, {8, -4}, {6, 5}, {0, 2}, {-6, 6}, {-9, -3}}), inked(kPaper, 0.08f, 1.9f));
                pen.line({{-2, -7}, {0, -1}}, rgb(0x9fb4cc), 1.4f);
            });
            break;
        case Hold::Noodles: {
            const Pt mouth{shoulder.x + pose.headX + pose.turn * 9, shoulder.y - 15 + pose.headY};
            if (!front) {
                if (at > 0.03f)
                    for (int i = 0; i < 3; ++i) pen.draw(curve({{mouth.x + float(i - 1) * 2.4f, mouth.y}, {mouth.x + float(i - 1) * 5, (mouth.y + l.y - 8) / 2}, {l.x + 5 + float(i) * 2, l.y - 8}}), line(rgb(0xe9b84a), 2.6f * std::min(1.f, at * 2)));
                hold(l, 0, [&] {
                    pen.draw(ellipse(4, -8, 14, 4.5f), inked(rgb(0xf5d27a), 0, 2));
                    pen.draw(blob({{-10, -8}, {18, -8}, {15, 2}, {9, 6}, {-1, 6}, {-7, 2}}), inked(rgb(0x5aa9e6), 0.18f));
                    pen.line({{-7, -3}, {-2, -1}, {4, -3}, {10, -1}, {15, -3}}, kPaper, 1.8f);
                });
            } else hold(r, -0.9f, [&] { pen.line({{-1.5f, 6}, {-3, -19}}, kWood, 2.6f), pen.line({{2, 6}, {2, -19}}, kWood, 2.6f); });
            break;
        }
        case Hold::Cocoa:
            if (!front) hold({mid.x, mid.y + 2}, 0, [&] {
                pen.draw(roundRect(-10, -14, 20, 20, 4), inked(rgb(0x7cc4f5), 0.18f));
                pen.draw(heart(0, -4, 4), flat(kPaper));
                pen.draw(ellipse(0, -14, 9, 2.8f), inked(rgb(0x7a4a2e), 0, 1.8f));
                for (const float x : {-4.f, 3.f}) pen.draw(roundRect(x - 2.4f, -18, 5, 4.6f, 1.4f), inked(rgb(0xffe3ea), 0, 1.3f));
            });
            break;
        case Hold::Can:
            if (front) hold(r, pose.propX * 0.55f, [&] {
                pen.draw(ellipse(-9, -4, 6, 7), line(kInk, 2.4f));
                pen.draw(poly({{9, -2}, {23, -10}, {25, -6}, {10, 4}}), inked(rgb(0x4fae84), 0.1f, 2));
                pen.draw(roundRect(-9, -11, 20, 18, 3), inked(rgb(0x5cc698), 0.18f));
                pen.draw(ellipse(24, -8.5f, 2.6f, 4.4f, -0.5f), inked(rgb(0x4fae84), 0, 1.7f));
            });
            break;
        case Hold::Diary: {
            const float shut = clamp01(at);
            if (!front) hold({l.x + 8, l.y}, -0.06f, [&] {
                const float w = 13 - 1.5f * shut;
                if (shut < 0.5f) pen.draw(poly({{-w, -14}, {w, -14}, {w, 8}, {-w, 8}}), inked(kPaper, 0.06f, 1.8f));
                pen.at(0, shut < 0.5f ? 4 : 0, 0, 1, 1, [&] {
                    pen.draw(roundRect(-w - 1, -13, 2 * w + 2, 21, 2.4f), inked(rgb(0xb06be0), 0.16f));
                    pen.draw(heart(0, -2, 4.6f), {kGold, kInk, 1.4f});
                });
            });
            else if (shut < 0.5f) hold(r, -0.5f, [&] { pen.draw(poly({{-2, -14}, {2, -14}, {2, 5}, {0, 10}, {-2, 5}}), inked(kGold, 0, 1.6f)); });
            break;
        }
        case Hold::Broom:
            if (!front) {
                // Du bout du manche, entre ses deux mains, jusqu'au sol.
                const Pt foot{pose.propX, -5}, top{r.x + (r.x - foot.x) * 0.45f, r.y + (r.y - foot.y) * 0.45f};
                pen.line({{top.x, top.y}, {foot.x, foot.y - 8}}, kInk, 5.2f), pen.line({{top.x, top.y}, {foot.x, foot.y - 8}}, kWood, 2.6f);
                pen.at(foot.x, foot.y, std::atan2(top.x - foot.x, foot.y - top.y), size, size, [&] {
                    pen.draw(poly({{-4, -12}, {4, -12}, {11, 5}, {-11, 5}}), inked(rgb(0xf0c55a), 0.16f, 2));
                    for (const float x : {-4.f, 0.f, 4.f}) pen.line({{x * 0.6f, -6}, {x * 1.5f, 3}}, rgb(0xa97a22), 1.3f);
                    pen.line({{-4.6f, -8}, {4.6f, -8}}, kRed, 2.4f);
                });
            }
            break;
        case Hold::Sign:
            // Ce qu'il montre, dans une bulle au-dessus de sa main.
            if (front && pose.propY > 0.05f) pen.at(r.x + 4, r.y - 34, 0, pose.propY, pose.propY, [&] {
                pen.draw(blob({{-16, 0}, {-12, -13}, {0, -17}, {12, -13}, {16, 0}, {11, 12}, {3, 14}, {-3, 21}, {-4, 14}, {-12, 11}}), inked(kPaper, 0.04f, 2));
                const int sign = int(at + 0.5f);
                if (sign == 0) pen.draw(blob({{-9, 4}, {-8, -5}, {0, -8}, {8, -5}, {9, 4}, {0, 7}}), inked(rgb(0xa9a7b4), 0.2f, 2));
                else if (sign == 1) pen.draw(poly({{-8, -9}, {5, -9}, {8, -6}, {8, 8}, {-8, 8}}), inked(rgb(0xcdeeff), 0.06f, 2)), pen.line({{-4, -3}, {4, -3}}, kBlue, 1.5f), pen.line({{-4, 2}, {4, 2}}, kBlue, 1.5f);
                else {
                    pen.line({{-5, -9}, {3, 4}}, kInk, 4.4f), pen.line({{5, -9}, {-3, 4}}, kInk, 4.4f), pen.line({{-5, -9}, {3, 4}}, kSteel, 2), pen.line({{5, -9}, {-3, 4}}, kSteel, 2);
                    for (const float s : {-1.f, 1.f}) pen.draw(circle(s * 4.6f, 6.6f, 3.2f), line(kRed, 2.6f));
                }
            });
            break;
        case Hold::Biscuit:
            if (front) hold(r, 0, [&] {
                const Color dough = rgb(0xd99a55), chip = rgb(0x5b3a29);
                if (at < 1.5f) {
                    const float gap = clamp01(at) * 3;
                    for (const float s : {-1.f, 1.f})
                        if (s > 0 || at < 1.4f) pen.at(-8 + s * gap, -6, 0, s, 1, [&] {
                            pen.draw(blob({{0, -11}, {7, -9}, {11, 0}, {7, 9}, {0, 11}, {2, 4}, {-1, 0}, {2, -4}}), inked(dough, 0.16f, 2));
                            pen.draw(circle(5, -4, 1.7f), flat(chip)), pen.draw(circle(5.5f, 3.5f, 1.7f), flat(chip));
                        });
                } else pen.at(-2, -6, 0.3f, 1, 1, [&] {
                    pen.draw(blob({{0, -11}, {7, -9}, {11, 0}, {7, 9}, {0, 11}, {2, 4}, {-1, 0}, {2, -4}}), inked(dough, 0.16f, 2));
                    pen.draw(circle(5, -4, 1.7f), flat(chip)), pen.draw(circle(5.5f, 3.5f, 1.7f), flat(chip));
                });
            });
            break;
        case Hold::BigUmbrella:
            if (!front) hold(r, 0, [&] {
                const Color red = rgb(0xff6a5c);
                pen.line({{0, 6}, {0, -76}}, kWood, 3.4f);
                pen.draw(blob({{-72, -64}, {-54, -86}, {0, -98}, {54, -86}, {72, -64}, {49, -70}, {25, -63}, {0, -70}, {-25, -63}, {-49, -70}}), inked(red, 0.18f));
                for (const float x : {-25.f, 25.f}) pen.line({{0, -97}, {x * 0.9f, -82}, {x, -64}}, shade(red, -0.3f), 1.9f);
                pen.line({{0, -98}, {0, -104}}, kInk, 3);
            });
            break;
        case Hold::Loupe:
            if (front) pen.at(r.x, r.y, 0.5f, size * 1.25f, size * 1.25f, [&] {
                pen.line({{0, 6}, {0, -8}}, kInk, 7), pen.line({{0, 5}, {0, -8}}, kWood, 3.6f);
                pen.draw(circle(0, -19, 11), {rgb(0xd6f1ff, 0.55f), kInk, 5.4f}), pen.draw(circle(0, -19, 11), line(kGold, 2.2f));
                pen.line({{-5.5f, -20}, {-2, -25}}, kPaper, 2.2f);
            });
            break;
        case Hold::Parcel:
            // La boîte qu'il déballe : le couvercle saute, et ce qu'il y a dedans monte.
            if (!front) hold({mid.x, mid.y + 2}, 0, [&] {
                if (at > 0.2f) pen.at(0, -10 - 13 * ease(at, 0.2f, 1), 0, clamp01(at * 2), clamp01(at * 2), [&] { pen.draw(star(0, 0, 9, 5), inked(kGold, 0.14f, 2)); });
                pen.draw(roundRect(-13, -12, 26, 20, 2), inked(rgb(0xff6f91), 0.16f));
                pen.draw(roundRect(-3, -12, 6, 20, 0.5f), flat(kGold));
            });
            else hold({mid.x + at * 22, mid.y + 2 - at * 16}, at * 1.3f, [&] {
                pen.draw(roundRect(-15, -17, 30, 7, 2), inked(rgb(0xff8fab), 0.1f, 2));
                for (const float s : {-1.f, 1.f}) pen.draw(blob({{0, -17}, {s * 5, -26}, {s * 11, -24}, {s * 9, -17}}), inked(kGold, 0.1f, 1.8f));
            });
            break;
        default: break;
    }
}

void around(Pen& pen, const Pose& pose, float time, Pt head) {
    const float size = std::max(0.05f, pose.grip), at = pose.prop, a = pen.alpha;
    const auto cycle = [time](float seconds, float shift) { return std::fmod(time / seconds + shift, 1.f); };
    const auto fade = [&](float amount, float t) { pen.alpha = a * clamp01(amount * 1.4f) * std::min({1.f, t * 6, (1 - t) * 3.5f}); };
    switch (pose.hold) {
        case Hold::Feed: case Hold::Chat:
            // Ce qui s'échappe de son téléphone : des cœurs et des pouces, ou des petits mots.
            if (at > 0.02f)
                for (int i = 0; i < 3; ++i) {
                    const float t = cycle(2.6f, float(i) / 3), shared = pose.propX;  // à deux, tout monte au-dessus d'eux
                    const float x = (shared > 1 ? shared + (float(i) - 1) * 14 : head.x + 33 + t * 16) + std::sin(t * 6 + float(i) * 2) * 4, y = shared > 1 ? head.y - 36 - t * 34 : head.y + 42 - t * 74;
                    fade(at, t);
                    if (pose.hold == Hold::Chat)
                        pen.at(x, y, 0.08f, 1, 1, [&] {
                            pen.draw(blob({{-10, -6}, {0, -8}, {10, -6}, {11, 0}, {8, 5}, {-2, 6}, {-9, 10}, {-7, 4}, {-11, 0}}), inked(i % 2 ? rgb(0xcdeeff) : rgb(0xd9f7c8), 0, 1.7f));
                            for (const float dx : {-4.5f, 0.f, 4.5f}) pen.draw(circle(dx, -1, 1.3f), flat(kInk));
                        });
                    else if (i == 1)
                        pen.at(x, y, -0.15f, 1, 1, [&] {
                            pen.draw(blob({{-3, 6}, {-3, -1}, {0, -4}, {0, -9}, {4, -8}, {4, -2}, {9, -2}, {8, 6}}), inked(kGold, 0.1f, 1.7f));
                            pen.draw(roundRect(-8, -2, 4.4f, 9, 1), inked(kBlue, 0, 1.6f));
                        });
                    else pen.draw(heart(x, y, 6), inked(kPink, 0.16f, 1.8f));
                }
            break;
        case Hold::Toothbrush:
            if (at > 0.02f)
                for (int i = 0; i < 5; ++i) {
                    const float r = (2.6f + lot(i) * 2.4f) * at, x = head.x + pose.turn * 9 + (float(i) - 2) * 4.4f, y = head.y + 17 + std::sin(time * 9 + float(i) * 2) * 1.2f + lot(i + 3) * 3;
                    pen.draw(circle(x, y, r), {kPaper, rgb(0x9fb4cc), 1.3f});
                }
            break;
        case Hold::Knitting:
            pen.line({{24, -4}, {34, -2}, {42, -6}}, rgb(0xff7f6b), 2);
            pen.at(48 - at * 4, -9, at * 9, size, size, [&] {
                pen.draw(circle(0, 0, 9.5f - at * 2), inked(rgb(0xff7f6b), 0.18f, 2));
                pen.draw(curve({{-7, -3}, {0, -6}, {7, -2}}), line(rgb(0xc9503e), 1.5f)), pen.draw(curve({{-7, 2}, {0, -1}, {7, 3}}), line(rgb(0xc9503e), 1.5f));
            });
            break;
        case Hold::Plane:
            if (at >= 1.5f) {
                const float u = clamp01(at - 1.5f);
                const Pt now = planeAt(u), next = planeAt(u + 0.01f);
                for (int i = 1; i < 6; ++i)
                    if (const float before = u - float(i) * 0.05f; before > 0) pen.draw(circle(planeAt(before).x, planeAt(before).y, 1), flat(rgb(0x9fb4cc, 1 - float(i) * 0.15f)));
                pen.at(now.x, now.y, std::atan2(next.y - now.y, next.x - now.x), size, size, [&] {
                    pen.draw(poly({{16, 0}, {-12, -8}, {-7, 0}, {-11, 7}}), inked(kPaper, 0.08f, 1.9f));
                    pen.line({{16, 0}, {-7, 0}}, rgb(0x9fb4cc), 1.5f);
                });
            }
            break;
        case Hold::Cards: {
            // Deux tentes, un toit, et la dernière au-dessus. Puis tout s'écroule.
            const float fall = clamp01(at - 5);
            pen.at(48, 0, 0, size, size, [&] {
                const auto put = [&](float step) { return clamp01(at - step); };
                const auto card = [&](float step, auto&& content) { if (put(step) > 0.02f) pen.at(0, -14 * (1 - put(step)) * (1 - put(step)), 0, 1, 1, content); };
                card(0, [&] { tent(pen, -9, 0, fall, 1); }), card(1, [&] { tent(pen, 9, 0, fall, 2); });
                card(2, [&] { pen.at(fall * 12, std::min(-1.5f, -17.5f + fall * 17), fall * 0.1f, 1, 1, [&] { pen.draw(roundRect(-13, -1.6f, 26, 3.2f, 1), inked(rgb(0xffd9d9), 0, 1.6f)); }); });
                card(3, [&] { tent(pen, 0, -19, fall, 4); });
            });
            break;
        }
        case Hold::Gum: {
            const Pt mouth{head.x + pose.turn * 9, head.y + 15};
            if (at > 0.02f) {
                const float r = at * 19;
                pen.draw(circle(mouth.x, mouth.y + r * 0.55f, r), {rgb(0xff8fc0, 0.92f), kInk, 2.2f, 0.12f});
                pen.line({{mouth.x - r * 0.5f, mouth.y + r * 0.45f}, {mouth.x - r * 0.25f, mouth.y + r * 0.05f}}, kPaper, 2.6f * at);
            } else if (at < -0.05f) {
                pen.alpha = a * clamp01(-at * 2);
                pen.draw(blob({{mouth.x - 13, mouth.y - 6}, {mouth.x - 4, mouth.y - 11}, {mouth.x + 7, mouth.y - 9}, {mouth.x + 14, mouth.y - 2}, {mouth.x + 9, mouth.y + 7}, {mouth.x, mouth.y + 5}, {mouth.x - 10, mouth.y + 9}}), inked(rgb(0xff8fc0), 0.1f, 1.8f));
            }
            break;
        }
        case Hold::Cocoa:
            for (int i = 0; i < 2; ++i) {
                const float t = cycle(2.2f, float(i) / 2), x = head.x - 3 + float(i) * 8, y = head.y + 40 - t * 22;
                fade(0.7f * at, t);
                pen.line({{x, y}, {x + 3, y - 4}, {x - 1, y - 8}, {x + 2, y - 12}}, rgb(0x9fb4cc), 2.2f, 0.5f);
            }
            break;
        case Hold::Stars: {
            // Les étoiles qu'il compte s'allument, et leur dessin apparaît : un cœur.
            constexpr Pt kSky7[] = {{0, 24}, {-22, 2}, {-15, -15}, {0, -5}, {15, -15}, {22, 2}, {0, 24}};
            const float y = -158 + 20;
            const float whole = clamp01(at - 6.5f);
            if (whole > 0)
                for (int i = 0; i < 6; ++i) pen.alpha = a * whole, pen.line({{kSky7[i].x, y + kSky7[i].y}, {kSky7[i + 1].x, y + kSky7[i + 1].y}}, rgb(0x8fb6ff), 1.8f);
            for (int i = 0; i < 6; ++i) {
                const float lit = clamp01(at - float(i));
                pen.alpha = a * (0.45f + 0.55f * lit) * size;
                pen.draw(star(kSky7[i].x, y + kSky7[i].y, (3.4f + 3.6f * spring(lit, 0, 1)) * (1 + 0.12f * std::sin(time * 5 + float(i) * 2)), 4 + i % 2, 0.42f), {lit > 0 ? kGold : rgb(0xfff3c4), kInk, 1.5f});
            }
            break;
        }
        case Hold::Can: {
            const float grow = clamp01(at), x = 50;
            pen.at(x, 0, 0, size, size, [&] {
                const float tall = 7 + 21 * grow, lean = std::sin(time * 1.6f) * 1.5f * grow;
                pen.draw(curve({{0, -12}, {lean * 0.5f - 1, -12 - tall / 2}, {lean, -12 - tall}}), line(rgb(0x3f8f4a), 3));
                for (const float s : {-1.f, 1.f})
                    if (const float leaf = clamp01(grow * 2 - (s > 0 ? 0.4f : 0.f)); leaf > 0.05f)
                        pen.at(lean * 0.4f, -14 - tall * (s > 0 ? 0.55f : 0.3f), s * 0.5f, s * leaf, leaf, [&] { pen.draw(blob({{0, 0}, {6, -6}, {12, -4}, {7, 1}}), inked(kGreen, 0.14f, 1.6f)); });
                if (const float bloom = clamp01(grow * 3 - 2); bloom > 0.03f)
                    pen.at(lean, -13 - tall, 0, bloom, bloom, [&] {
                        for (int i = 0; i < 5; ++i) pen.draw(circle(std::cos(float(i) * 1.2566f) * 6, std::sin(float(i) * 1.2566f) * 6, 4.4f), inked(kPink, 0, 1.6f));
                        pen.draw(circle(0, 0, 4), inked(kGold, 0, 1.5f));
                    });
                pen.draw(poly({{-10, -12}, {10, -12}, {7.5f, 0}, {-7.5f, 0}}), inked(rgb(0xd9793f), 0.2f));
                pen.draw(roundRect(-11.5f, -15, 23, 5, 1.5f), inked(rgb(0xe58b50), 0, 2));
            });
            if (pose.propX > 0.3f)
                for (int i = 0; i < 4; ++i) {
                    const float t = cycle(0.6f, float(i) / 4);
                    fade(pose.propX, t);
                    pen.line({{x - 8 + float(i) * 3.4f, -50 + t * 32}, {x - 7.6f + float(i) * 3.4f, -45 + t * 32}}, rgb(0x4f95dd), 2.2f);
                }
            break;
        }
        case Hold::Broom:
            for (int i = 0; i < 4; ++i) {
                const float t = cycle(0.9f, float(i) / 4), x = pose.x + pose.propX + 12 + t * 26, s = 2.6f + t * 3.4f;
                fade(0.8f * size, t);
                pen.draw(circle(x, -3 - t * (4 + lot(i) * 12), s), {rgb(0xf4eddb), rgb(0xa79f88), 1.4f});
            }
            break;
        case Hold::Fly: {
            const float x = head.x + pose.propX, y = head.y + pose.propY, flap = at > 0.5f ? 0.3f : 0.5f + 0.5f * std::sin(time * 60);
            pen.at(x, y, 0, size, size, [&] {
                for (const float s : {-1.f, 1.f}) pen.draw(ellipse(s * 3.4f, -3.4f - flap * 1.6f, 3.8f, 2.4f, s * (0.3f + flap * 0.5f)), {rgb(0xe6f4ff), kInk, 1.2f});
                pen.draw(ellipse(0, 0, 3.6f, 3), flat(kInk));
                for (const float s : {-1.f, 1.f}) pen.draw(circle(s * 1.7f, -1, 1), flat(kRed));
            });
            break;
        }
        case Hold::Wish: {
            // Une étoile filante, de gauche à droite.
            const float t = clamp01(at);
            if (t > 0.01f && t < 0.99f) {
                const Pt p{-88 + 176 * t, -172 + 66 * t * t};
                pen.alpha = a * std::min({1.f, t * 8, (1 - t) * 4});
                for (int i = 0; i < 3; ++i) pen.line({{p.x - 5, p.y - 3 + float(i) * 3}, {p.x - 46 + float(i) * 5, p.y - 25 + float(i) * 6}}, i == 1 ? kGold : rgb(0xffe48a), 3 - float(i % 2), 0.6f);
                pen.at(p.x, p.y, time * 3, 1, 1, [&] { pen.draw(star(0, 0, 10), inked(kGold, 0.12f, 2)); });
            }
            break;
        }
        case Hold::Saucer: {
            const float y = -180 - pose.propY, x = pose.propX;
            pen.alpha = a * clamp01(at);
            if (at > 0.05f) pen.draw(poly({{x - 15, y + 8}, {x + 15, y + 8}, {40, 0}, {-40, 0}}), flat(rgb(0xfff3a0, 0.42f)));
            pen.alpha = a;
            pen.at(x, y, std::sin(time * 3) * 0.07f, size, size, [&] {
                pen.draw(blob({{-14, -3}, {-12, -13}, {0, -18}, {12, -13}, {14, -3}}), inked(rgb(0xbfeefb), 0.12f));
                pen.draw(ellipse(0, -7, 4.6f, 5.4f), inked(rgb(0x9be56f), 0.1f, 1.6f));
                for (const float s : {-1.f, 1.f}) pen.draw(ellipse(s * 1.9f, -8, 1.2f, 2), flat(kInk));
                pen.draw(blob({{-31, 1}, {-15, -6}, {15, -6}, {31, 1}, {14, 9}, {-14, 9}}), inked(rgb(0xb8b4d9), 0.2f));
                for (int i = 0; i < 4; ++i) pen.draw(circle(-18 + float(i) * 12, 2.4f, 2.4f), {std::sin(time * 9 + float(i) * 1.6f) > 0 ? kGold : kPink, kInk, 1.2f});
            });
            break;
        }
        case Hold::DuoBall:
            // Chacun ne la dessine que de son côté : elle passe d'une fenêtre à l'autre.
            if (pose.propX <= at / 2 + 0.5f)
                pen.at(pose.propX, pose.propY, time * 5, size, size, [&] {
                    pen.draw(circle(0, 0, 9.5f), inked(rgb(0xff8a3d), 0.2f));
                    pen.line({{-9, 0}, {0, 2}, {9, 0}}, kInk, 1.5f), pen.line({{0, -9}, {2, 0}, {0, 9}}, kInk, 1.5f);
                });
            break;
        case Hold::Chess:
            pen.at(pose.propX, 0, 0, size, size, [&] {
                pen.draw(poly({{-20, -7}, {20, -7}, {25, 0}, {-25, 0}}), inked(rgb(0xe3b778), 0.1f, 2));
                for (int i = 0; i < 4; ++i) pen.draw(poly({{-17 + float(i) * 9.4f, -6}, {-12.3f + float(i) * 9.4f, -6}, {-13 + float(i) * 10, -3.4f}, {-18 + float(i) * 10, -3.4f}}), flat(rgb(0x8a5a35)));
                // Les pièces avancent, et le roi tombe à la fin.
                const auto piece = [&](float x, Color color, float tall) {
                    pen.draw(poly({{x - 3.4f, -5}, {x + 3.4f, -5}, {x + 1.6f, -5 - tall * 0.6f}, {x - 1.6f, -5 - tall * 0.6f}}), inked(color, 0.1f, 1.5f));
                    pen.draw(circle(x, -6 - tall * 0.8f, 2.9f), inked(color, 0.1f, 1.5f));
                };
                piece(-18, kPaper, 15), piece(18, rgb(0x6b5b95), 15);
                piece(-10 + 4 * clamp01(at) + 4 * clamp01(at - 2), kPaper, 9), piece(10 - 4 * clamp01(at - 1) - 2 * clamp01(at - 3), rgb(0x6b5b95), 9);
            });
            break;
        case Hold::Clap:
            if (at > 0.05f) pen.draw(star(pose.propX, pose.propY, 17 * at, 8, 0.42f), inked(kGold, 0, 2));
            break;
        case Hold::Whisper:
            if (at > 0.3f)
                for (int i = 0; i < 2; ++i) {
                    const float t = cycle(1.1f, float(i) / 2), x = pose.propX - 4 + t * 8, y = head.y - 20 - t * 16;
                    fade(at, t);
                    pen.line({{x - 4, y}, {x - 1, y - 3}, {x + 2, y}, {x + 5, y - 3}}, kInk, 2.2f);
                }
            break;
        case Hold::Egg: {
            // 0 : un œuf ; 1 : il bouge ; 2 : il se fend ; 3 : un petit dinosaure ; 4 : il file.
            const float away = clamp01(at - 3), out = clamp01(at - 2), shake = pulse(at, 0.2f, 1, 1.8f, 2);
            pen.at(50 + away * 4, 0, std::sin(time * 24) * 0.09f * shake, size, size, [&] {
                if (out > 0.02f) pen.at(0, -12 - 14 * out + away * 44 - 6 * std::sin(away * 3.1416f), 0, 1, 1, [&] { pen.inside(poly({{-40, -60}, {40, -60}, {40, 12 + 14 * out - away * 44 - 2}, {-40, 12 + 14 * out - away * 44 - 2}}), [&] { dino(pen, std::fabs(std::sin(time * 1.7f)) > 0.1f ? 1.f : 0.f); }); });
                const Color shell = rgb(0xfff1d0);
                if (out < 0.02f) {
                    pen.draw(blob({{-11, -10}, {-8, -23}, {0, -29}, {8, -23}, {11, -10}, {7, -1}, {-7, -1}}), inked(shell, 0.14f));
                    if (at > 1) pen.line({{-10, -15}, {-5, -12}, {-1, -17}, {4, -12}, {10, -16}}, kInk, 2 * clamp01(at - 1));
                } else pen.at(13 * out, -30 * std::sin(out * 2.6f), out * 2.2f, 1 - away, 1 - away, [&] { pen.draw(blob({{-10, 0}, {-7, -10}, {0, -14}, {7, -10}, {10, 0}, {4, -3}, {0, 1}, {-5, -3}}), inked(shell, 0.1f)); });
                if (out >= 0.02f) pen.draw(poly({{-11, -13}, {-6, -9}, {-2, -14}, {3, -9}, {7, -13}, {11, -10}, {7, -1}, {-7, -1}}), inked(shell, 0.14f));
                for (const Pt p : Pts{{-4, -6}, {4, -5}}) pen.draw(circle(p.x, p.y, 1.7f), flat(rgb(0x9bd18a)));
            });
            break;
        }
        default: break;
    }
    pen.alpha = a;
}

}  // namespace parts
}  // namespace grib
