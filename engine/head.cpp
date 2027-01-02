#include <algorithm>
#include <cmath>

#include "figure.h"

// La tête. Repère : (0, 0) est le centre du visage, qui mesure environ 66 × 60.
namespace grib::parts {
namespace {

constexpr Color kPink = rgb(0xf2a0ad), kMouth = rgb(0x8a2b3c), kTongue = rgb(0xff8b8b), kGold = rgb(0xffc933), kRed = rgb(0xe5243b);

// Tout ce qui est posé sur le visage tourne avec lui.
struct Face {
    Pen& pen;
    const Look& look;
    const Pose& pose;
    float turn = pose.turn;
    Path on(const Path& p) const { return turned(p, turn, 37, 13); }
    Path hair(const Path& p) const { return turned(p, turn, 42, 9); }
    Path hat(const Path& p) const { return turned(p, turn, 54, 7); }
    void draw(const Path& p, const Style& s) const { pen.draw(on(p), s); }
    void seam(const Pts& pts, Color c, float w, float taper = 0) const { pen.draw(on(curve(pts)), line(c, w, taper)); }
};

Path faceShape(const Look& look) {
    switch (look.face.kind) {
        case key("square"): return blob({{0, -30}, {23, -27}, {33, -8}, {32, 13}, {22, 27}, {0, 30}, {-22, 27}, {-32, 13}, {-33, -8}, {-23, -27}});
        case key("long"): return blob({{0, -31}, {20, -26}, {30, -8}, {29, 12}, {18, 29}, {0, 35}, {-18, 29}, {-29, 12}, {-30, -8}, {-20, -26}});
        case key("heart"): return blob({{0, -30}, {23, -26}, {34, -7}, {30, 11}, {15, 26}, {0, 33}, {-15, 26}, {-30, 11}, {-34, -7}, {-23, -26}});
        case key("chubby"): return blob({{0, -29}, {22, -25}, {33, -6}, {37, 11}, {25, 27}, {0, 31}, {-25, 27}, {-37, 11}, {-33, -6}, {-22, -25}});
        default: return ellipse(0, 0, 33, 30);
    }
}

Color rosy(Color skin) { return mix(skin, rgb(0xff5a5f), 0.4f); }

// ————— Yeux —————

void closedEye(const Face& f, float cx, float cy, Color color, float size = 1) {
    const float bend = f.pose.joy > 0.3f ? -5.5f : f.pose.brow > 0.4f ? -1.5f : 3.4f;
    f.seam({{cx - 6.5f * size, cy + 1}, {cx, cy + 1 + bend * size}, {cx + 6.5f * size, cy + 1}}, color, 2.9f);
}

void eyes(const Face& f, float dy = 0, float spread = 13.5f) {
    const Look& look = f.look;
    const Pose& p = f.pose;
    const float open = p.open * (1 - p.joy);
    const Item& kind = look.eyes;
    const bool big = kind.is("big") || kind.is("cat") || kind.is("star");
    for (const float side : {-1.f, 1.f}) {
        const float cx = side * spread, cy = 4 + dy;
        if (look.glasses.is("eyepatch") && side > 0) continue;
        if (open < 0.22f) {
            closedEye(f, cx, cy, kInk);
            if (kind.is("lash")) f.seam({{cx + side * 6, cy + 1}, {cx + side * 9.5f, cy - 1.5f}}, kInk, 2);
            continue;
        }
        const float lx = p.lookX * 2.6f, ly = p.lookY * 2.4f;
        if (big) {
            const float h = 9.8f * open;
            const Path white = f.on(ellipse(cx, cy, 7.8f, h));
            f.pen.draw(white, {kPaper, kNone});
            f.pen.inside(white, [&] {
                const Path iris = ellipse(cx + lx, cy + 1 + ly, 6, 7.8f);
                f.draw(iris, {kind.main, kInk, 1.3f});
                f.draw(ellipse(cx + lx, cy - 3.4f + ly, 6, 4.6f), flat(shade(kind.main, -0.35f)));
                f.draw(ellipse(cx + lx, cy + 5 + ly, 3.6f, 2.4f), flat(shade(kind.main, 0.45f)));
                if (kind.is("cat")) f.draw(ellipse(cx + lx, cy + 1 + ly, 1.5f, 6), flat(kInk));
                else f.draw(ellipse(cx + lx, cy + 1.4f + ly, 2.9f, 4), flat(kInk));
                if (kind.is("star")) f.draw(star(cx + lx + 1.4f, cy - 2.6f + ly, 3.7f, 4, 0.36f), flat(kPaper));
                else f.draw(circle(cx + lx + 2.1f, cy - 2.6f + ly, 2.3f), flat(kPaper));
                f.draw(circle(cx + lx - 2.2f, cy + 4.2f + ly, 1.2f), flat(kPaper));
            });
            f.pen.draw(white, line(kInk, 1.5f));
            f.seam({{cx - 8, cy - h * 0.5f}, {cx - 4, cy - h * 0.93f}, {cx + 1, cy - h - 0.4f}, {cx + 8, cy - h * 0.55f}}, kInk, 3.3f);
            f.seam({{cx + side * 7, cy - h * 0.62f}, {cx + side * 11, cy - h * 0.8f}}, kInk, 2.3f);
        } else if (kind.is("sleepy")) {
            f.draw(ellipse(cx + lx, cy + 1 + ly, 4.2f, 4.4f * open), flat(kInk));
            f.seam({{cx - 7, cy - 2}, {cx + 7, cy - 2}}, kInk, 3);
            f.draw(circle(cx + lx + 1.3f, cy + .6f + ly, 1.2f), flat(kPaper));
        } else {
            const float s = kind.is("tiny") ? 0.62f : 1;
            f.draw(ellipse(cx + lx, cy + ly, 4.4f * s, 6.2f * s * open), {kInk, kInk, 1});
            f.draw(circle(cx + lx + 1.5f * s, cy - 2.3f * s * open + ly, 1.75f * s), flat(kPaper));
            f.draw(circle(cx + lx - 1.3f * s, cy + 2.4f * s * open + ly, 0.9f * s), flat(rgb(0xffffff, 0.75f)));
            if (kind.is("lash"))
                for (float a : {0.f, 1.f, 2.f}) f.seam({{cx + side * (2.5f + a), cy - 5.4f + a * 1.6f}, {cx + side * (5 + a * 2), cy - 9 + a * 2.6f}}, kInk, 1.9f);
        }
    }
}

void brows(const Face& f, float dy = 0, float spread = 13.5f, float size = 1) {
    const Item& kind = f.look.brows;
    const float mood = f.pose.brow;
    if (!kind && std::fabs(mood) < 0.08f) return;
    if (f.look.photo && std::fabs(mood) < 0.3f) return;
    const bool strong = std::fabs(mood) > 0.35f;
    const Color color = strong || !kind ? kInk : kind.main;
    const float width = kind.is("thick") ? 4.6f : kind.is("thin") ? 2 : 3.1f;
    for (const float side : {-1.f, 1.f}) {
        if (f.look.glasses.is("eyepatch") && side > 0) continue;
        const float cx = side * spread, cy = -9.5f * size + dy - std::max(0.f, -mood) * 1.5f, tilt = 5 * mood * size;
        f.seam({{cx + side * 7.5f * size, cy - tilt * 0.8f + 1}, {cx + side * size, cy - 1.8f * size}, {cx - side * 6.5f * size, cy + tilt + 0.6f}}, color, width * size * (1 + 0.2f * std::fabs(mood)));
    }
}

// ————— Bouche —————

void mouth(const Face& f, float dy = 0, Color ink = kInk) {
    const float y = 17 + dy;
    const Pose& p = f.pose;
    const float shift = f.turn * 1.5f;
    const auto at = [&](auto&& content) { f.pen.at(f.turn * 11.5f + shift, y, 0, 1 - std::fabs(f.turn) * 0.22f, 1, content); };
    at([&] {
        Pen& pen = f.pen;
        switch (p.mouth) {
            case Mouth::Smile:
                if (f.look.mouth.is("teeth")) {
                    pen.draw(blob({{-7, -2}, {0, -1}, {7, -2}, {4.5f, 3.6f}, {-4.5f, 3.6f}}), {kPaper, kInk, 2});
                    pen.line({{0, -1}, {0, 3.4f}}, kInk, 1);
                } else if (f.look.mouth.is("smirk")) pen.line({{-5, 1}, {1, 2.4f}, {7, -2.6f}}, ink, 2.6f, 0.4f);
                else if (f.look.mouth.is("cat")) pen.line({{-7, -1}, {-3.5f, 2.6f}, {0, -.6f}, {3.5f, 2.6f}, {7, -1}}, ink, 2.4f, 0.3f);
                else if (f.look.mouth.is("lips")) pen.draw(blob({{-6, 0}, {-2, -2.4f}, {0, -1.2f}, {2, -2.4f}, {6, 0}, {0, 4}}), inked(rgb(0xe0526a), 0.14f, 1.5f));
                else pen.line({{-6.5f, -1.5f}, {0, 3}, {6.5f, -1.5f}}, ink, 2.6f, 0.35f);
                break;
            case Mouth::Happy: {
                const Path open = blob({{-8.5f, -3}, {0, -1.6f}, {8.5f, -3}, {5.6f, 6}, {0, 8}, {-5.6f, 6}});
                pen.draw(open, {kMouth, kInk, 2.1f});
                pen.inside(open, [&] { pen.draw(ellipse(0, 8, 5.6f, 4), flat(kTongue)); pen.draw(poly({{-9, -4}, {9, -4}, {9, -.3f}, {-9, -.3f}}), flat(kPaper)); });
                pen.draw(open, line(kInk, 2.1f));
                break;
            }
            case Mouth::Flat: pen.line({{-5.5f, 1}, {5.5f, 1}}, ink, 2.6f, 0.3f); break;
            case Mouth::Grump: pen.line({{-7, 4.4f}, {-2.5f, .2f}, {2.5f, .2f}, {7, 4.4f}}, ink, 2.7f, 0.3f); break;
            case Mouth::Oh: pen.draw(ellipse(0, 2, 3.8f, 4.8f), {kMouth, kInk, 2.1f}); break;
            case Mouth::Yawn: {
                const Path open = ellipse(0, 3, 7.4f, 9);
                pen.draw(open, {kMouth, kInk, 2.1f});
                pen.inside(open, [&] { pen.draw(ellipse(0, 10, 6, 5), flat(kTongue)); });
                break;
            }
            case Mouth::Sleep: pen.draw(ellipse(0, 2, 2.6f, 2.2f), {kMouth, kInk, 1.7f}); break;
            case Mouth::Sad: pen.line({{-6, 4}, {0, 0}, {6, 4}}, ink, 2.6f, 0.35f); break;
            case Mouth::Chew: pen.draw(ellipse(2, 2, 4.4f, 2.6f), {kMouth, kInk, 2}); break;
            case Mouth::Wavy: pen.line({{-7.5f, 2}, {-4, -.6f}, {-.6f, 2.6f}, {3, -.6f}, {7.5f, 2}}, ink, 2.4f, 0.2f); break;
            case Mouth::Tongue:
                pen.draw(blob({{0, 1}, {6, 1}, {6.4f, 6.4f}, {3, 8.4f}, {0, 6}}), inked(kTongue, 0.14f, 1.8f));
                pen.line({{-7, -1}, {0, 2.4f}, {7.5f, -1.6f}}, ink, 2.6f, 0.3f);
                break;
        }
    });
}

void cheeks(const Face& f) {
    const Pose& p = f.pose;
    const Color base = p.puff > 0.3f ? rgb(0xf0604f) : rosy(f.look.body.is("panda") ? kPaper : f.look.skin);
    const float r = 5.2f + p.puff * 3 + p.blush * 2.6f;
    for (const float side : {-1.f, 1.f}) {
        f.draw(ellipse(side * 22, 13, r, r * 0.68f), flat(mix(base, rgb(0xff4f63), p.blush * 0.5f)));
        if (p.blush > 0.4f)
            for (float dx : {-2.6f, 1.f}) f.seam({{side * 22 + dx, 15}, {side * 22 + dx + 2, 11}}, rgb(0xd83a50), 1.4f);
    }
}

// ————— Détails du visage —————

void marks(const Face& f) {
    const Look& look = f.look;
    const Color dark = shade(look.skin, -0.35f);
    for (const Item& m : look.mark) {
        switch (m.kind) {
            case key("freckles"): for (Pt p : Pts{{-21, 8}, {-16, 11}, {-24, 12}, {21, 8}, {16, 11}, {24, 12}}) f.draw(circle(p.x, p.y, 1.1f), flat(dark)); break;
            case key("bandage"): f.pen.at(f.turn * 12 - 1, -7, -0.22f, 1, 1, [&] { f.pen.draw(roundRect(-9, -3.4f, 18, 6.8f, 3), inked(rgb(0xf7d9b0), 0, 1.6f)); f.pen.draw(roundRect(-3, -3.2f, 6, 6.4f, 1), flat(rgb(0xe8bd8a))); }); break;
            case key("star"): f.draw(star(17, 5, 12), inked(m.main, 0.12f, 1.6f)); break;
            case key("paint"):
                f.draw(poly({{-14, -9}, {-9.5f, 4}, {-14, 18}, {-18.5f, 4}}), flat(m.main));
                f.draw(poly({{14, -9}, {18.5f, 4}, {14, 18}, {9.5f, 4}}), flat(m.second));
                break;
            case key("scar"): f.seam({{17, -12}, {20, 0}, {19, 12}}, dark, 2.4f); for (float y : {-6.f, 1.f, 8.f}) f.seam({{15.5f, y}, {22.5f, y - 1}}, dark, 1.7f); break;
            case key("mole"): f.draw(circle(13, 21, 1.5f), flat(kInk)); break;
            case key("hearts"): for (float s : {-1.f, 1.f}) f.draw(heart(s * 22, 12, 5), flat(m.main)); break;
            case key("stripes"): for (float s : {-1.f, 1.f}) for (float y : {8.f, 13.f}) f.seam({{s * 16, y}, {s * 27, y - 1}}, m.main, 3); break;
            case key("nose"): f.draw(circle(0, 9, 5.6f), inked(m.main, 0.2f, 2)); break;
            case key("glitter"): for (Pt p : Pts{{-24, 5}, {-18, 15}, {23, 4}, {18, 15}, {26, 12}}) f.draw(star(p.x, p.y, 3.2f, 4, 0.34f), flat(m.main)); break;
            default: break;
        }
    }
}

void lowerFace(const Face& f, float mouthY = 0) {
    const Look& look = f.look;
    const Color color = look.beard.main;
    const bool full = look.beard.is("beard") || look.beard.is("long");
    if (full) {
        const float drop = look.beard.is("long") ? 17.f : 0.f;
        f.draw(swung(blob({{-32, 3}, {-24, 11}, {-11, 11}, {0, 13}, {11, 11}, {24, 11}, {32, 3}, {28, 24}, {14, 36 + drop * 0.7f}, {0, 40 + drop}, {-14, 36 + drop * 0.7f}, {-28, 24}}), f.pose.sway, 25), inked(color, 0.2f));
        for (float x : {-13.f, 0.f, 13.f}) f.seam({{x, 27}, {x * 0.8f, 34 + drop * 0.6f}}, shade(color, -0.25f), 1.6f, 0.6f);
    }
    if (look.beard.is("goatee")) f.draw(blob({{-8, 23}, {0, 21.5f}, {8, 23}, {5, 33}, {0, 37}, {-5, 33}}), inked(color, 0.16f, 2));
    if (look.beard.is("stubble")) for (Pt p : Pts{{-22, 17}, {-16, 22}, {-9, 25}, {-2, 27}, {5, 26}, {12, 24}, {19, 20}, {24, 15}}) f.draw(circle(p.x, p.y, 0.9f), flat(shade(look.skin, -0.45f)));
    if (look.glasses.is("mask")) return;  // sa bouche est dessous
    if (!look.marked("nose") && !full && look.human() && !look.beard.is("mustache")) f.seam({{-1.4f, 9.6f}, {1, 11}, {2.2f, 9.4f}}, shade(look.skin, -0.45f), 1.9f);
    mouth(f, mouthY, full && color.r + color.g + color.b < 1.6f ? kPaper : kInk);
    if (look.beard.is("mustache") || look.beard.is("handlebar")) {
        const float up = look.beard.is("handlebar") ? 7.f : 0.f;
        f.draw(blob({{0, 10.5f}, {7, 9}, {15, 12}, {22, 8 - up}, {16, 17}, {6, 16}, {0, 13.5f}, {-6, 16}, {-16, 17}, {-22, 8 - up}, {-15, 12}, {-7, 9}}), inked(color, 0.16f, 1.8f));
    }
    for (const Item& m : look.mark)
        if (m.is("fangs") && f.pose.mouth != Mouth::Sleep)
            for (float dx : {-5.f, 5.f}) f.draw(poly({{dx - 2, 17 + mouthY}, {dx + 2, 17 + mouthY}, {dx, 22 + mouthY}}), {kPaper, kInk, 1.2f});
}

void glasses(const Face& f, float dy = 0) {
    const Item& g = f.look.glasses;
    const auto bridge = [&](float y) { f.seam({{-4, y}, {0, y - 1}, {4, y}}, g.main, 2.4f); };
    switch (g.kind) {
        case key("mask"): f.draw(blob({{-30, 6 + dy}, {0, 4 + dy}, {30, 6 + dy}, {26, 21 + dy}, {13, 29 + dy}, {0, 31 + dy}, {-13, 29 + dy}, {-26, 21 + dy}}), inked(g.main, 0.16f)); return;
        case key("glasses"): case key("round"): case key("catseye"):
            for (float s : {-1.f, 1.f}) {
                const Path lens = g.is("round") ? circle(s * 13.5f, 4 + dy, 10.5f) : g.is("catseye") ? blob({{s * 4, -3 + dy}, {s * 25, -9 + dy}, {s * 23, 9 + dy}, {s * 12, 13 + dy}, {s * 5, 9 + dy}}) : roundRect(s * 13.5f - 10.5f, -6 + dy, 21, 19, 6);
                f.draw(lens, {rgb(0xffffff, 0.18f), g.main, 2.5f});
                f.seam({{s * 13.5f - 6, 0 + dy}, {s * 13.5f - 2, -4 + dy}}, rgb(0xffffff, 0.8f), 1.8f);
            }
            bridge(2 + dy);
            break;
        case key("sunglasses"): case key("heartglasses"): case key("starglasses"):
            f.seam({{-32, -3 + dy}, {0, -3 + dy}, {32, -3 + dy}}, kInk, 2.8f);
            for (float s : {-1.f, 1.f}) {
                const Path lens = g.is("heartglasses") ? heart(s * 14, 4 + dy, 12.5f) : g.is("starglasses") ? star(s * 14, 4 + dy, 14, 5, 0.58f) : blob({{s * 3, -5 + dy}, {s * 25, -5 + dy}, {s * 24, 7 + dy}, {s * 13, 12.5f + dy}, {s * 4, 6 + dy}});
                f.draw(lens, {g.main, kInk, 2.2f});
                f.seam({{s * 14 - 6, 1 + dy}, {s * 14 - 1, -2.4f + dy}}, rgb(0xffffff, 0.85f), 2.2f);
            }
            break;
        case key("goggles"):
            f.draw(roundRect(-29, -8 + dy, 58, 23, 10), inked(g.main, 0.16f));
            f.draw(roundRect(-24, -4 + dy, 48, 15, 7), {g.second, kInk, 1.8f});
            f.seam({{-17, 2 + dy}, {-9, -1 + dy}}, kPaper, 2.4f);
            break;
        case key("monocle"):
            f.draw(circle(13.5f, 4 + dy, 10.5f), {rgb(0xffffff, 0.2f), g.main, 2.5f});
            f.seam({{23, 9 + dy}, {28, 19 + dy}, {26, 30 + dy}}, g.main, 1.5f);
            break;
        case key("eyepatch"):
            f.seam({{-22, -25}, {5, -9}, {33, -3}}, kInk, 2.7f);
            f.draw(blob({{5, -6}, {23, -6}, {22, 7}, {14, 13}, {6, 7}}), inked(kInk, 0));
            break;
        default: break;
    }
}

void earrings(const Face& f) {
    const Item& e = f.look.ears;
    if (!e) return;
    for (const float s : {-1.f, 1.f}) {
        if (s * f.turn > 0.45f) continue;
        const float x = s * 33 + (s * f.turn < 0 ? f.turn * 6 : 0), sway = f.pose.sway * 0.3f;
        if (e.is("hoops")) f.pen.draw(circle(x + sway, 15, 4.6f), line(e.main, 2.4f));
        else if (e.is("stars")) f.pen.draw(star(x + sway, 14, 5), inked(e.main, 0, 1.4f));
        else f.pen.draw(circle(x, 11, 2.7f), inked(e.main, 0, 1.4f));
    }
}

// ————— Cheveux —————

Path cap(const Pts& fringe, float lift = 0) {
    Pts p{{-35.5f, 4}, {-36, -14}, {-25, -30 - lift}, {0, -38 - lift}, {25, -30 - lift}, {36, -14}, {35.5f, 4}, {29, -5}};
    p.insert(p.end(), fringe.begin(), fringe.end());
    p.push_back({-29, -5});
    return blob(p);
}

// Une deuxième couleur choisie, et non déduite de la première.
bool accented(const Item& h) {
    const Color soft = shade(h.main, 0.6f);
    return h.second.r != soft.r || h.second.g != soft.g || h.second.b != soft.b;
}

// Les chapeaux qui couvrent le crâne aplatissent les cheveux dessous.
bool covering(const Item& hat) {
    for (auto n : {"pirate", "cowboy", "beanie", "tuque", "santa", "nightcap", "cap", "backcap", "bucket", "witch", "wizard", "moto", "fedora", "sunhat",
                   "straw", "beret", "chef", "tophat", "grad", "fez", "knight", "turban", "hardhat", "propeller", "bandana", "pumpkin"})
        if (hat.is(n)) return true;
    return false;
}

// Sous un chapeau ou derrière des lunettes, les yeux de la grenouille descendent sur son visage.
bool lowEyes(const Look& look) { return covering(look.hat) || look.glasses; }

void hairBehind(const Face& f) {
    const Item& h = f.look.hair;
    Pen& pen = f.pen;
    const float sway = f.pose.sway, turn = f.turn;
    const Style fill = inked(h.main, 0.2f);
    const Color tips = h.second;
    const auto shifted = [&](float push, auto&& content) { pen.at(-turn * push, 0, 0, 1, 1, content); };
    switch (h.kind) {
        case key("bob"): shifted(3, [&] { pen.draw(swung(blob({{0, -38}, {31, -27}, {40, 0}, {38, 24}, {25, 30}, {0, 27}, {-25, 30}, {-38, 24}, {-40, 0}, {-31, -27}}), sway, 0), fill); }); break;
        case key("long"): case key("straight"): case key("princess"):
            shifted(5, [&] {
                const Path hair = swung(blob({{0, -38}, {31, -28}, {41, 0}, {43, 34}, {39, 62}, {25, 67}, {0, 59}, {-25, 67}, {-39, 62}, {-43, 34}, {-41, 0}, {-31, -28}}), sway, 0);
                pen.draw(hair, fill);
                if (accented(h)) pen.inside(hair, [&] { pen.draw(swung(blob({{-46, 52}, {0, 45}, {46, 52}, {46, 75}, {-46, 75}}), sway, 0), flat(mix(h.main, tips, 0.8f))); });
                pen.draw(hair, line(kInk, 2.4f));
                for (float x : {-33.f, -24.f, 25.f, 34.f}) pen.draw(swung(curve({{x, 22}, {x * 1.02f, 40}, {x * 0.96f, 55}}), sway, 0), line(shade(h.main, -0.28f), 1.8f, 0.7f));
            });
            break;
        case key("wavy"):
            shifted(4, [&] { pen.draw(swung(blob({{0, -40}, {28, -32}, {41, -12}, {38, 2}, {46, 16}, {39, 28}, {46, 42}, {33, 52}, {20, 46}, {0, 48}, {-20, 46}, {-33, 52}, {-46, 42}, {-39, 28}, {-46, 16}, {-38, 2}, {-41, -12}, {-28, -32}}), sway, 0), fill); });
            break;
        case key("ponytail"): case key("highpony"): {
            const float s = turn > 0.15f ? -1.f : 1.f, up = h.is("highpony") ? -10.f : 0.f;
            pen.at(0, up, 0, s, 1, [&] {
                pen.draw(swung(blob({{6, -30}, {18, -38}, {36, -43}, {53, -28}, {55, 3}, {46, 27}, {41, 5}, {30, -10}, {14, -14}}), sway * 1.5f * s, -12), fill);
                pen.draw(swung(curve({{44, -26}, {49, -8}, {47, 10}}), sway * 1.5f * s, -12), line(shade(h.main, 0.4f), 2.4f, 0.7f));
            });
            break;
        }
        case key("twintails"):
            for (const float s : {-1.f, 1.f}) {
                pen.draw(swung(blob({{s * 28, -22}, {s * 47, -30}, {s * 60, -5}, {s * 58, 28}, {s * 47, 48}, {s * 45, 23}, {s * 34, 0}}), sway * 1.8f, -25), fill);
                pen.draw(swung(curve({{s * 49, -18}, {s * 54, 3}, {s * 51, 22}}), sway * 1.8f, -25), line(shade(h.main, 0.4f), 2.4f, 0.7f));
                pen.draw(circle(s * 34, -19, 5), inked(tips, 0.14f, 2));
            }
            break;
        case key("buns"): for (const float s : {-1.f, 1.f}) { pen.draw(circle(s * 26 - turn * 3, -32, 12.5f), fill); pen.line({{s * 26 - turn * 3 - 6, -35}, {s * 26 - turn * 3, -39}, {s * 26 - turn * 3 + 6, -34}}, shade(h.main, -0.28f), 1.8f, 0.6f); } break;
        case key("topknot"): pen.draw(circle(-turn * 5, -46, 11), fill); break;
        case key("lowbun"): pen.draw(circle(-turn * 20, 22, 13), fill); break;
        case key("afro"): {
            Pts puffs;
            for (int i = 0; i < 20; ++i) {
                const float a = float(i) / 20 * 6.2832f, r = i % 2 ? 44.f : 50.f;
                puffs.push_back({std::cos(a) * r, -10 + std::sin(a) * r * 0.9f});
            }
            pen.draw(blob(puffs), fill);
            for (Pt p : Pts{{-30, -32}, {-15, -44}, {3, -48}, {21, -41}, {35, -26}}) pen.line({{p.x - 3, p.y + 2}, {p.x, p.y - 2}, {p.x + 4, p.y + 1}}, shade(h.main, 0.28f), 2, 0.6f);
            break;
        }
        case key("dreads"): case key("locs"):
            for (float x : {-39.f, -32.f, -25.f, 25.f, 32.f, 39.f}) {
                pen.draw(swung(limb({x * 0.8f, -16}, {x * 1.05f, 12}, {x, 46 - std::fabs(x) * 0.3f}, 9, 8), sway * 1.4f, -10), fill);
                pen.draw(swung(circle(x, 36 - std::fabs(x) * 0.25f, 3.6f), sway * 1.4f, -10), inked(tips, 0, 1.3f));
            }
            break;
        case key("braids"): case key("braid"):
            for (const float s : {-1.f, 1.f}) {
                if (h.is("braid") && s < 0) continue;
                for (int i = 0; i < 5; ++i) pen.draw(swung(ellipse(s * (35 + float(i)), 8 + float(i) * 9.5f, 7.4f - float(i) * 0.55f, 6.6f), sway * 1.8f, 5), fill);
                pen.draw(swung(circle(s * 39.5f, 54, 4.2f), sway * 1.8f, 5), inked(tips, 0, 1.6f));
            }
            break;
        case key("saiyan"):  // tout pointe vers le ciel
            pen.draw(poly({{2, -74}, {13, -50}, {29, -64}, {29, -42}, {46, -44}, {39, -24}, {51, -12}, {37, -6}, {36, 12}, {0, 12}, {-36, 12}, {-37, -6}, {-51, -12}, {-39, -24}, {-46, -44}, {-28, -42}, {-24, -62}, {-11, -50}}), fill);
            break;
        case key("wild"):
            pen.draw(poly({{0, -48}, {14, -37}, {30, -45}, {31, -29}, {49, -28}, {39, -11}, {53, 2}, {39, 8}, {46, 26}, {30, 23}, {0, 25}, {-30, 23}, {-46, 26}, {-39, 8}, {-53, 2}, {-39, -11}, {-49, -28}, {-31, -29}, {-30, -45}, {-14, -37}}), fill);
            break;
        case key("mullet"): pen.draw(swung(blob({{-30, 0}, {30, 0}, {36, 26}, {26, 42}, {12, 36}, {0, 43}, {-12, 36}, {-26, 42}, {-36, 26}}), sway, 0), fill); break;
        case key("hijab"): pen.draw(swung(blob({{0, -40}, {33, -29}, {43, 2}, {41, 30}, {33, 48}, {0, 53}, {-33, 48}, {-41, 30}, {-43, 2}, {-33, -29}}), sway * 0.6f, 20), fill); break;
        default: break;
    }
}

// Le tissu autour du visage : un anneau.
void ring(const Face& f, Color color) {
    const Path outer = blob({{0, -40}, {32, -28}, {40, 2}, {32, 27}, {13, 37}, {0, 39}, {-13, 37}, {-32, 27}, {-40, 2}, {-32, -28}});
    const Path inner = f.on(ellipse(0, 3, 27.5f, 25.5f));
    Path joined = outer;
    joined.points.push_back(outer.points.front());
    joined.points.push_back(inner.points.front());
    joined.points.insert(joined.points.end(), inner.points.rbegin(), inner.points.rend());
    f.pen.wobble = 0;
    f.pen.draw(joined, flat(color));
    f.pen.wobble = 0.5f;
    f.pen.draw(inner, line(kInk, 2.1f));
    f.pen.draw(outer, line(kInk, 2.4f));
}

void hairFront(const Face& f) {
    const Item& h = f.look.hair;
    Pen& pen = f.pen;
    const Style fill = inked(h.main, 0.16f);
    const Color light = shade(h.main, 0.42f), dark = shade(h.main, -0.28f);
    const auto front = [&](const Path& p) { pen.draw(f.hair(p), fill); };
    const auto strand = [&](const Pts& pts, Color c, float w = 2) { pen.draw(f.hair(curve(pts)), line(c, w, 0.75f)); };
    const auto shine = [&] { strand({{-24, -22}, {-14, -29}, {-3, -32}}, light, 3.2f); strand({{3, -32}, {7, -31.5f}}, light, 2.8f); };
    // Une mèche d'une autre couleur
    const auto streak = [&](const Pts& pts) { if (accented(h)) pen.draw(f.hair(curve(pts)), line(h.second, 5.5f, 0.8f)); };
    switch (h.kind) {
        case 0: case key("bald"): return;
        case key("hijab"):
            ring(f, h.main);
            strand({{-29, 27}, {-9, 42}, {23, 37}}, dark, 2.2f);
            strand({{-24, -27}, {-6, -35}, {16, -33}}, light, 2.6f);
            return;
        case key("spiky"):
            front(poly({{-36, 4}, {-44, -13}, {-34, -16}, {-38, -35}, {-23, -31}, {-17, -49}, {-3, -35}, {9, -52}, {15, -34}, {33, -43}, {30, -25}, {45, -21}, {35, -9}, {36, 4}, {28, -10}, {19, -5}, {12, -16}, {3, -6}, {-5, -16}, {-13, -5}, {-20, -14}, {-28, -3}}));
            for (const Pts& s : {Pts{{-16, -41}, {-12, -28}}, Pts{{9, -44}, {8, -30}}, Pts{{28, -36}, {22, -26}}}) strand(s, light, 2.4f);
            streak({{8, -46}, {4, -26}, {3, -10}});
            return;
        case key("mohawk"):
            pen.draw(blob({{-32, -2}, {-28, -15}, {-17, -25}, {0, -29}, {17, -25}, {28, -15}, {32, -2}, {26, -13}, {0, -22}, {-26, -13}}), flat(mix(f.look.skin, h.main, 0.35f)));
            front(poly({{-9, -24}, {-16, -44}, {-7, -42}, {-5, -59}, {4, -47}, {12, -58}, {13, -41}, {20, -41}, {10, -23}}));
            strand({{-4, -50}, {-1, -32}}, light, 2.6f);
            return;
        case key("quiff"): case key("pompadour"): {
            const float up = h.is("pompadour") ? 8.f : 0.f;
            front(blob({{-35, 3}, {-37, -16}, {-29, -33}, {-9, -47 - up}, {19, -49 - up}, {36, -38 - up * .6f}, {33, -27}, {36, -14}, {35, 3}, {29, -11}, {12, -19}, {-12, -18}, {-28, -8}}));
            strand({{-22, -27}, {-4, -39 - up}, {18, -41 - up}}, light, 3.2f);
            strand({{-16, -21}, {2, -31}, {24, -32}}, dark, 2);
            streak({{-12, -22}, {4, -38 - up}, {26, -38 - up}});
            return;
        }
        case key("curly"):
            for (const auto& [x, y, r] : {std::tuple{-32.f, -8.f, 9.5f}, {32.f, -8.f, 9.5f}, {-27.f, -23.f, 10.5f}, {27.f, -23.f, 10.5f}, {-14.f, -33.f, 11.5f}, {14.f, -33.f, 11.5f}, {0.f, -36.f, 11.5f}, {-8.f, -22.f, 9.5f}, {8.f, -22.f, 9.5f}, {-20.f, -16.f, 8.5f}, {20.f, -16.f, 8.5f}}) {
                front(circle(x, y, r));
                strand({{x - 4, y - 1}, {x - 1, y - 5}, {x + 3, y - 3}}, light, 1.9f);
            }
            return;
        case key("afro"): pen.draw(f.hair(cap({{16, -18}, {0, -20}, {-16, -18}})), flat(h.main)); return;
        case key("parted"): case key("curtain"):
            front(h.is("curtain") ? cap({{26, 2}, {20, -8}, {9, -19}, {0, -27}, {-9, -19}, {-20, -8}, {-26, 2}}, 1) : cap({{23, -9}, {10, -21}, {-8, -28}, {-16, -17}, {-25, -7}}));
            strand(h.is("curtain") ? Pts{{0, -37}, {0, -27}} : Pts{{-10, -36}, {-8, -28}}, dark, 2.2f);
            shine();
            streak({{10, -33}, {19, -20}, {27, -6}});
            return;
        case key("bob"): case key("straight"):
            front(cap({{25, -6}, {14, -10}, {0, -8}, {-14, -10}, {-25, -6}}, 1));
            for (float x : {-15.f, -3.f, 9.f}) strand({{x, -10}, {x * 1.02f, -19}}, dark, 1.8f);
            shine();
            streak({{16, -34}, {19, -22}, {18, -10}});
            return;
        case key("long"):  // la raie au milieu
            front(cap({{28, 2}, {17, -14}, {0, -27}, {-17, -14}, {-28, 2}}, 1));
            strand({{0, -27}, {0, -36}}, dark, 1.8f);
            shine();
            streak({{3, -35}, {16, -24}, {27, -5}});
            return;
        case key("princess"): case key("wavy"): front(cap({{27, 0}, {18, -14}, {4, -25}, {-12, -15}, {-27, -2}}, 1)); shine(); streak({{6, -36}, {18, -22}, {28, -4}}); return;
        case key("braids"): case key("braid"): case key("ponytail"): case key("highpony"): case key("lowbun"):
            front(cap({{21, -13}, {4, -23}, {-12, -15}, {-25, -8}}));
            strand({{4, -23}, {12, -32}}, dark, 1.8f);
            shine();
            streak({{4, -35}, {-8, -22}, {-20, -12}});
            return;
        case key("twintails"): front(cap({{22, -6}, {13, -15}, {5, -5}, {-3, -15}, {-12, -5}, {-21, -14}})); shine(); streak({{4, -34}, {6, -20}, {5, -8}}); return;
        case key("buns"): case key("topknot"): front(cap({{18, -13}, {0, -22}, {-18, -13}})); shine(); strand({{0, -37}, {0, -23}}, dark, 1.8f); return;
        case key("dreads"): case key("locs"):
            front(cap({{21, -12}, {0, -17}, {-21, -12}}, 2));
            for (float x : {-21.f, -7.f, 7.f, 21.f}) strand({{x, -14}, {x * 0.8f, -35}}, dark, 2);
            return;
        case key("cornrows"):
            front(cap({{20, -16}, {0, -21}, {-20, -16}}));
            for (float x : {-24.f, -14.f, -5.f, 5.f, 14.f, 24.f}) strand({{x, -13 - (24 - std::fabs(x)) * 0.25f}, {x * 0.7f, -35}}, light, 2);
            return;
        case key("saiyan"):
            front(poly({{-36, 2}, {-37, -20}, {-27, -40}, {-12, -47}, {2, -55}, {14, -46}, {28, -39}, {37, -20}, {36, 2}, {27, -16}, {15, -12}, {7, -24}, {-2, -7}, {-9, -21}, {-19, -11}, {-28, -15}}));
            strand({{-18, -26}, {-12, -38}, {-4, -45}}, light, 3);
            strand({{16, -26}, {18, -34}, {24, -38}}, dark, 2);
            streak({{8, -46}, {7, -34}, {4, -18}});
            return;
        case key("wild"):
            front(poly({{-36, 2}, {-35, -16}, {-25, -31}, {0, -39}, {25, -31}, {35, -16}, {36, 2}, {27, -14}, {20, -2}, {11, -15}, {3, -3}, {-6, -15}, {-14, -2}, {-21, -14}, {-28, 0}}));
            strand({{-20, -25}, {-9, -32}, {3, -34}}, light, 3);
            streak({{6, -38}, {5, -22}, {3, -6}});
            return;
        case key("buzz"):
            pen.draw(f.hair(cap({{20, -15}, {0, -19}, {-20, -15}}, -2)), {mix(f.look.skin, h.main, 0.72f), kInk, 2.2f, 0.12f});
            return;
        case key("bowl"): front(cap({{28, -2}, {14, -3}, {0, -2.5f}, {-14, -3}, {-28, -2}}, 2)); shine(); return;
        case key("emo"): front(cap({{24, 6}, {12, 10}, {2, 6}, {-6, -8}, {-18, -14}, {-26, -8}}, 2)); strand({{-12, -32}, {4, -18}, {13, 5}}, dark, 2); shine(); streak({{2, -36}, {16, -18}, {19, 4}}); return;
        case key("undercut"):
            pen.draw(f.hair(cap({{20, -14}, {0, -18}, {-20, -14}})), {mix(f.look.skin, h.main, 0.55f), kInk, 2.2f});
            front(blob({{-26, -24}, {-16, -44}, {8, -48}, {33, -38}, {37, -20}, {30, -8}, {22, -20}, {4, -24}, {-12, -20}}));
            strand({{-12, -35}, {6, -41}, {24, -34}}, light, 3);
            return;
        case key("tintin"): front(cap({{20, -14}, {4, -18}, {-10, -17}, {-22, -13}})); front(blob({{-4, -35}, {-2, -51}, {9, -55}, {7, -46}, {12, -36}})); shine(); return;
        case key("mullet"): default: front(cap({{23, -13}, {10, -11}, {-2, -17}, {-14, -11}, {-25, -13}})); shine(); streak({{2, -37}, {6, -24}, {10, -13}});
    }
}

// ————— Chapeaux —————

void hatBehind(const Face& f) {
    const Item& h = f.look.hat;
    Pen& pen = f.pen;
    if (h.is("hood")) pen.draw(blob({{0, -43}, {32, -32}, {43, 0}, {39, 31}, {0, 40}, {-39, 31}, {-43, 0}, {-32, -32}}), inked(h.main, 0.2f));
    if (h.is("helmet")) pen.draw(ellipse(0, -2, 46, 44), inked(rgb(0xe9f4ff), 0.06f));
    if (h.is("halo")) pen.draw(ellipse(0, -45, 19, 5), line(rgb(0xf2b900), 4));
    if (h.is("sunhat") || h.is("straw")) pen.draw(ellipse(0, -14, 52, 13), inked(shade(h.main, -0.18f), 0));
}

void hatFront(const Face& f, float lift = 0) {
    const Item& hat = f.look.hat;
    if (!hat) return;
    Pen& pen = f.pen;
    const Color main = hat.main, second = hat.second;
    const Style fill = inked(main, 0.18f);
    const auto d = [&](const Path& p, const Style& s) { pen.draw(f.hat(p), s); };
    const auto seam = [&](const Pts& pts, Color c, float w, float taper = 0) { pen.draw(f.hat(curve(pts)), line(c, w, taper)); };
    const float sway = f.pose.sway;
    pen.at(0, lift, 0, 1, 1, [&] {
        switch (hat.kind) {
            case key("pirate"):
                d(blob({{-46, -14}, {-39, -30}, {-20, -45}, {0, -51}, {20, -45}, {39, -30}, {46, -14}, {22, -20}, {0, -22}, {-22, -20}}), fill);
                d(ellipse(0, -36, 6, 5.4f), {kPaper, kInk, 1.4f});
                for (float s : {-1.f, 1.f}) d(circle(s * 2.3f, -36.5f, 1.3f), flat(kInk));
                seam({{-9, -25}, {9, -30}}, kPaper, 2.8f), seam({{-9, -30}, {9, -25}}, kPaper, 2.8f);
                seam({{-41, -18}, {-21, -24}, {0, -26}, {21, -24}, {41, -18}}, second, 1.8f);
                break;
            case key("cowboy"):
                d(blob({{-24, -22}, {-21, -48}, {-7, -53}, {0, -47}, {7, -53}, {21, -48}, {24, -22}}), fill);
                d(poly({{-23, -30}, {23, -30}, {24, -22}, {-24, -22}}), inked(second, 0, 1.7f));
                d(blob({{-53, -31}, {-37, -23}, {0, -25}, {37, -23}, {53, -31}, {46, -15}, {21, -13}, {0, -13}, {-21, -13}, {-46, -15}}), fill);
                break;
            case key("beanie"): case key("tuque"): case key("santa"): case key("nightcap"): {
                if (hat.is("santa") || hat.is("nightcap")) {
                    const float s = f.turn > 0.2f ? -1.f : 1.f;
                    pen.at(0, 0, 0, s, 1, [&] {
                        const float drop = hat.is("nightcap") ? 12.f : 0.f;
                        pen.draw(swung(blob({{-33, -13}, {-27, -35}, {-4, -52}, {22, -50}, {42, -33 + drop}, {48, -14 + drop}, {41, -16 + drop}, {30, -26}, {33, -13}}), sway * s, -40), fill);
                        if (hat.is("nightcap")) for (const Pts& b : {Pts{{-14, -42}, {-8, -20}}, Pts{{6, -51}, {12, -22}}}) pen.draw(curve(b), line(second, 4));
                        pen.draw(swung(circle(45, -10 + drop, 7), sway * s, -40), inked(kPaper, 0.14f, 2.1f));
                    });
                } else {
                    d(blob({{-35, -11}, {-32, -32}, {-15, -46}, {15, -46}, {32, -32}, {35, -11}}), fill);
                    for (float x : {-18.f, -6.f, 6.f, 18.f}) seam({{x * 1.3f, -16}, {x, -42}}, shade(main, -0.25f), 1.8f, 0.5f);
                    if (hat.is("tuque")) seam({{-31, -29}, {-16, -33}, {0, -29}, {16, -33}, {31, -29}}, second, 3.4f);
                    pen.draw(swung(circle(0, -50, 8), sway, -60), inked(second, 0.16f, 2.1f));
                }
                d(roundRect(-38, -20, 76, 12, 6), inked(hat.is("santa") ? kPaper : second, 0.14f));
                break;
            }
            case key("cap"): case key("backcap"):
                d(blob({{-35, -11}, {-31, -33}, {-12, -45}, {12, -45}, {31, -33}, {35, -11}, {0, -17}}), fill);
                seam({{0, -45}, {0, -20}}, shade(main, -0.25f), 1.7f);
                if (hat.is("cap")) pen.at(f.turn * 14, 0, 0, 1, 1, [&] { pen.draw(blob({{-29, -14}, {0, -20}, {29, -14}, {26, -3}, {0, -8}, {-26, -3}}), inked(second, 0.16f)); });
                else d(roundRect(-13, -22, 26, 9, 4), inked(second, 0, 1.8f));
                pen.draw(circle(0, -45.5f, 2.6f), inked(second, 0, 1.5f));
                break;
            case key("bucket"):
                d(blob({{-27, -20}, {-24, -42}, {0, -46}, {24, -42}, {27, -20}}), fill);
                d(blob({{-28, -25}, {0, -22}, {28, -25}, {43, -5}, {20, -7}, {0, -5}, {-20, -7}, {-43, -5}}), fill);
                seam({{-33, -13}, {0, -12}, {33, -13}}, second, 1.9f);
                break;
            case key("witch"): case key("wizard"):
                d(poly({{-26, -17}, {-11, -42}, {4, -66}, {18, -63}, {11, -53}, {16, -39}, {26, -17}}), fill);
                d(poly({{-25, -22}, {25, -22}, {26, -14}, {-26, -14}}), inked(second, 0, 1.7f));
                pen.draw(ellipse(0, -13, 46, 7), fill);
                if (hat.is("wizard")) for (Pt p : Pts{{-5, -36}, {8, -47}, {7, -30}}) d(star(p.x, p.y, 3.6f), flat(second));
                break;
            case key("crown"):
                d(poly({{-24, -20}, {-29, -47}, {-14, -35}, {0, -53}, {14, -35}, {29, -47}, {24, -20}}), fill);
                for (Pt p : Pts{{-29, -48}, {0, -54}, {29, -48}}) d(circle(p.x, p.y, 3.4f), inked(second, 0, 1.6f));
                d(circle(0, -28, 3), inked(second, 0, 1.3f));
                break;
            case key("tiara"):
                d(poly({{-21, -24}, {-16, -34}, {-7, -30}, {0, -44}, {7, -30}, {16, -34}, {21, -24}, {0, -29}}), fill);
                d(circle(0, -34, 2.8f), inked(second, 0, 1.3f));
                break;
            case key("flowercrown"):
                seam({{-33, -16}, {-17, -28}, {0, -32}, {17, -28}, {33, -16}}, rgb(0x3f9c55), 4);
                for (int i = -3; i <= 3; ++i) {
                    const float x = float(i) * 10.5f, y = -32 + x * x * 0.0145f;
                    d(star(x, y, 6.6f, 5, 0.6f), inked(i % 2 ? second : main, 0, 1.6f));
                    d(circle(x, y, 2), flat(kGold));
                }
                break;
            case key("headphones"): case key("earmuffs"): {
                const Pts arc{{-37, 0}, {-35, -25}, {-19, -41}, {0, -45}, {19, -41}, {35, -25}, {37, 0}};
                seam(arc, kInk, 7.4f), seam(arc, main, 4.2f);
                for (float s : {-1.f, 1.f}) {
                    if (s * f.turn > 0.6f) continue;
                    const float x = s * 38 + (s * f.turn < 0 ? f.turn * 8 : 0);
                    if (hat.is("earmuffs")) pen.draw(circle(x, 4, 10), inked(second, 0.16f));
                    else pen.draw(roundRect(x - 7, -8, 14, 25, 6), inked(second, 0.18f));
                }
                break;
            }
            case key("band"): case key("headband"):
                d(poly({{-35.5f, -18}, {0, -24}, {35.5f, -18}, {35.5f, -7}, {0, -12}, {-35.5f, -7}}), fill);
                if (hat.is("band")) {
                    const float s = f.turn > 0.1f ? -1.f : 1.f;
                    pen.at(0, 0, 0, s, 1, [&] {
                        pen.draw(swung(limb({33, -14}, {42, -22}, {51, -19}, 5.4f, 4), sway * 3 * s, -25), fill);
                        pen.draw(swung(limb({34, -12}, {46, -10}, {53, 2}, 6.4f, 4), sway * 3 * s, -25), fill);
                    });
                    d(roundRect(-9, -21, 18, 8, 2), inked(rgb(0xc9ced9), 0.12f, 1.5f));
                } else seam({{-34, -13}, {0, -18}, {34, -13}}, second, 2.6f);
                break;
            case key("bandana"):
                d(blob({{-36, -9}, {-34, -27}, {-16, -41}, {0, -43}, {16, -41}, {34, -27}, {36, -9}, {18, -15}, {0, -17}, {-18, -15}}), fill);
                for (Pt p : Pts{{-22, -24}, {-10, -33}, {4, -35}, {17, -30}, {-4, -23}, {10, -22}, {26, -20}}) d(circle(p.x, p.y, 2), flat(second));
                {
                    const float s = f.turn > 0.1f ? -1.f : 1.f;
                    pen.at(0, 0, 0, s, 1, [&] {
                        pen.draw(swung(blob({{33, -12}, {44, -18}, {48, -10}, {38, -7}}), sway * 2 * s, -20), fill);
                        pen.draw(swung(blob({{34, -10}, {45, -3}, {42, 5}, {34, -4}}), sway * 2 * s, -20), fill);
                    });
                }
                break;
            case key("bow"):
                pen.at(17 + f.turn * 5, -33, 0.3f, 1, 1, [&] {
                    for (float s : {-1.f, 1.f}) pen.draw(blob({{0, 0}, {s * 15, -10}, {s * 18, 2}, {s * 13, 11}}), fill);
                    pen.draw(circle(0, 0, 4.6f), inked(second, 0, 1.8f));
                });
                break;
            case key("helmet"):
                pen.line({{-31, -26}, {-39, -10}, {-40, 6}}, kPaper, 4.4f, 0.5f);
                pen.draw(ellipse(0, -2, 46, 44), line(main, 3.4f));
                pen.draw(ellipse(0, -2, 48, 46), line(kInk, 2));
                break;
            case key("moto"):
                d(blob({{-38, 10}, {-39, -14}, {-27, -36}, {0, -45}, {27, -36}, {39, -14}, {38, 10}, {31, 10}, {30, -8}, {0, -12}, {-30, -8}, {-31, 10}}), fill);
                seam({{0, -45}, {0, -14}}, second, 7);
                break;
            case key("fedora"):
                d(blob({{-26, -20}, {-23, -43}, {-8, -49}, {0, -44}, {8, -49}, {23, -43}, {26, -20}}), fill);
                d(poly({{-25, -28}, {25, -28}, {26, -20}, {-26, -20}}), inked(second, 0, 1.7f));
                pen.draw(ellipse(0, -18, 43, 6.5f), fill);
                break;
            case key("sunhat"): case key("straw"):
                d(blob({{-27, -18}, {-24, -41}, {0, -47}, {24, -41}, {27, -18}}), fill);
                d(poly({{-26, -27}, {26, -27}, {27, -18}, {-27, -18}}), inked(second, 0, 1.7f));
                if (hat.is("straw")) for (float y : {-34.f, -40.f}) seam({{-22, y}, {0, y - 3}, {22, y}}, shade(main, -0.22f), 1.4f);
                else {
                    // Une capeline : un grand bord qui ondule, et un nœud sur le ruban.
                    pen.draw(f.hat(blob({{-56, -8}, {-44, -18}, {-24, -21}, {0, -22}, {24, -21}, {44, -18}, {56, -8}, {46, -3}, {32, -8}, {16, -3}, {0, -8}, {-16, -3}, {-32, -8}, {-46, -3}})), fill);
                    for (float s : {-1.f, 1.f}) d(blob({{20, -24}, {20 + s * 10, -31}, {20 + s * 11, -18}}), inked(second, 0.14f, 1.8f));
                    d(circle(20, -24, 2.6f), inked(shade(second, -0.15f), 0, 1.4f));
                    break;
                }
                pen.draw(f.hat(blob({{-52, -15}, {-27, -20}, {0, -21}, {27, -20}, {52, -15}, {30, -9}, {0, -7}, {-30, -9}})), fill);
                break;
            case key("beret"):
                d(blob({{-37, -14}, {-40, -30}, {-19, -45}, {12, -47}, {40, -36}, {42, -20}, {31, -13}, {0, -19}}), fill);
                seam({{2, -47}, {5, -54}}, kInk, 3);
                break;
            case key("chef"):
                d(blob({{-23, -25}, {-38, -38}, {-28, -55}, {-10, -55}, {0, -62}, {10, -55}, {28, -55}, {38, -38}, {23, -25}}), fill);
                d(roundRect(-26, -30, 52, 14, 3), fill);
                break;
            case key("tophat"):
                d(poly({{-23, -18}, {-27, -60}, {27, -60}, {23, -18}}), fill);
                d(poly({{-24, -30}, {24, -30}, {23, -19}, {-23, -19}}), inked(second, 0, 1.7f));
                pen.draw(ellipse(0, -18, 39, 6), fill);
                break;
            case key("grad"):
                d(blob({{-31, -12}, {-28, -30}, {28, -30}, {31, -12}, {0, -17}}), fill);
                d(poly({{-46, -36}, {0, -50}, {46, -36}, {0, -23}}), fill);
                pen.draw(swung(curve({{0, -37}, {30, -32}, {34, -14}}), sway, -30), line(second, 2.4f));
                pen.draw(swung(ellipse(34, -12, 3, 5), sway, -30), inked(second, 0, 1.4f));
                break;
            case key("giftbox"):
                d(roundRect(-20, -52, 40, 32, 2), fill);
                d(roundRect(-4.5f, -52, 9, 32, 0.5f), inked(second, 0, 1.6f));
                d(roundRect(-24, -60, 48, 11, 2.5f), inked(shade(main, 0.16f), 0.1f));
                d(roundRect(-4.5f, -60, 9, 11, 0.5f), inked(second, 0, 1.6f));
                for (const float s : {-1.f, 1.f}) pen.draw(swung(blob({{0, -60}, {s * 6, -74}, {s * 17, -73}, {s * 15, -61}}), sway, -60), inked(second, 0.12f, 2));
                break;
            case key("party"):
                d(poly({{-19, -23}, {0, -66}, {19, -23}}), fill);
                pen.inside(f.hat(poly({{-19, -23}, {0, -66}, {19, -23}})), [&] { for (float y : {-30.f, -43.f, -55.f}) seam({{-22, y + 4}, {22, y - 5}}, second, 4); });
                d(poly({{-19, -23}, {0, -66}, {19, -23}}), line(kInk, 2.4f));
                pen.draw(star(f.turn * 7, -67, 8, 6, 0.5f), inked(kGold, 0, 1.7f));
                break;
            case key("pumpkin"):
                for (float x : {-22.f, 22.f, 0.f}) d(ellipse(x, -31, x == 0 ? 17.f : 15.f, 17), inked(rgb(0xff8a1f), 0.2f));
                seam({{0, -47}, {3, -56}}, rgb(0x3f8f45), 5);
                for (float s : {-1.f, 1.f}) d(poly({{s * 5, -32}, {s * 15, -32}, {s * 10, -40}}), flat(kInk));
                break;
            case key("fez"):
                d(poly({{-20, -22}, {-16, -49}, {16, -49}, {20, -22}}), fill);
                pen.draw(swung(curve({{0, -49}, {19, -47}, {22, -32}}), sway, -45), line(second, 2.4f));
                pen.draw(swung(ellipse(22, -30, 3, 5), sway, -45), inked(second, 0, 1.4f));
                break;
            case key("hood"): ring(f, main); break;
            case key("knight"):
                d(blob({{-38, 10}, {-39, -14}, {-27, -36}, {0, -45}, {27, -36}, {39, -14}, {38, 10}, {31, 10}, {28, -9}, {0, -13}, {-28, -9}, {-31, 10}}), fill);
                seam({{0, -44}, {0, -14}}, shade(main, 0.4f), 2.6f);
                pen.draw(swung(limb({0, -44}, {14, -66}, {34, -52}, 10, 5), sway, -40), inked(second, 0.2f));
                break;
            case key("turban"):
                d(blob({{-37, -8}, {-42, -28}, {-23, -47}, {6, -52}, {36, -39}, {40, -10}, {18, -17}, {0, -25}, {-18, -15}}), fill);
                seam({{-33, -14}, {-8, -40}, {28, -43}}, shade(main, -0.3f), 2), seam({{35, -14}, {10, -30}, {-6, -44}}, shade(main, -0.3f), 2);
                d(circle(0, -28, 4.4f), inked(second, 0, 1.7f));
                break;
            case key("horns"):
                for (float s : {-1.f, 1.f}) d(blob({{s * 14, -26}, {s * 28, -20}, {s * 40, -37}, {s * 34, -53}, {s * 27, -39}}), fill);
                break;
            case key("catears"): case key("bunnyears"): case key("bearears"):
                for (float s : {-1.f, 1.f}) {
                    if (hat.is("catears")) {
                        d(poly({{s * 31, -16}, {s * 30, -46}, {s * 8, -31}}), fill);
                        d(poly({{s * 27, -22}, {s * 26.5f, -37}, {s * 15, -29}}), flat(second));
                    } else if (hat.is("bunnyears")) {
                        pen.draw(f.hat(swung(ellipse(s * 14, -51, 7.6f, 20, s * 0.16f), -sway * 0.6f, -80)), fill);
                        pen.draw(f.hat(swung(ellipse(s * 14, -50, 3.6f, 14, s * 0.16f), -sway * 0.6f, -80)), flat(second));
                    } else {
                        d(circle(s * 24, -33, 10), fill);
                        d(circle(s * 24, -33, 5), flat(second));
                    }
                }
                break;
            case key("hardhat"):
                d(blob({{-36, -13}, {-32, -35}, {-12, -47}, {12, -47}, {32, -35}, {36, -13}}), fill);
                seam({{0, -46}, {0, -20}}, shade(main, 0.4f), 5);
                d(roundRect(-43, -19, 86, 9, 4), fill);
                d(roundRect(-7.5f, -39, 15, 14, 4), inked(second, 0, 2));
                break;
            case key("propeller"):
                d(blob({{-35, -11}, {-31, -32}, {-12, -44}, {12, -44}, {31, -32}, {35, -11}, {0, -17}}), fill);
                d(blob({{-10, -15.5f}, {-8, -44}, {8, -44}, {10, -15.5f}}), inked(second, 0, 1.6f));
                pen.line({{0, -44}, {0, -52}}, kInk, 2.6f);
                for (float s : {-1.f, 1.f}) pen.draw(ellipse(s * 12, -53, 12, 3.6f), inked(s < 0 ? kRed : kGold, 0, 1.8f));
                break;
            default: break;
        }
    });
}

// ————— Autres têtes —————

void robot(const Face& f) {
    const Look& look = f.look;
    const Pose& p = f.pose;
    Pen& pen = f.pen;
    const Color main = look.body.main, second = look.body.second, glow = rgb(0x8ff5e4);
    if (!look.hat) {
        pen.line({{0, -28}, {0, -42}}, kInk, 3);
        pen.draw(circle(0, -45, 5), inked(p.brow > 0.4f ? kRed : second, 0.2f));
    }
    for (float s : {-1.f, 1.f}) pen.draw(roundRect(s * 36.5f - 5.5f, -8, 11, 20, 3.5f), inked(second, 0.2f));
    pen.draw(roundRect(-34, -30, 68, 61, 15), inked(main, 0.18f));
    pen.line({{-25, -20}, {-17, -24}}, shade(main, 0.6f), 3.4f, 0.4f);
    f.draw(roundRect(-27, -17, 54, 40, 10), inked(rgb(0x27313f), 0));
    for (float s : {-1.f, 1.f}) {
        const float x = s * 13.5f + p.lookX * 3, y = p.lookY * 2.4f;
        if (p.joy > 0.3f) f.seam({{x - 6, 3}, {x, -4}, {x + 6, 3}}, glow, 3.2f);
        else if (p.open < 0.25f) f.seam({{x - 5.5f, 1}, {x + 5.5f, 1}}, glow, 3.2f);
        else {
            const float in = p.brow * 4.5f;
            f.draw(poly({{x - 4.6f, -8 + y + (s > 0 ? in : 0)}, {x + 4.6f, -8 + y + (s < 0 ? in : 0)}, {x + 4.6f, 5.5f + y}, {x - 4.6f, 5.5f + y}}), flat(glow));
        }
    }
    const Mouth m = p.mouth;
    if (m == Mouth::Oh || m == Mouth::Yawn || m == Mouth::Chew) f.draw(ellipse(0, 14, 4.4f, 3.6f), line(glow, 2.2f));
    else if (m == Mouth::Happy || m == Mouth::Tongue) f.draw(blob({{-7, 11}, {7, 11}, {4, 17}, {-4, 17}}), flat(glow));
    else f.seam(m == Mouth::Grump || m == Mouth::Sad ? Pts{{-7, 17}, {0, 12}, {7, 17}} : m == Mouth::Sleep || m == Mouth::Flat ? Pts{{-5, 14}, {5, 14}} : m == Mouth::Wavy ? Pts{{-7, 14}, {-3, 12}, {1, 16}, {7, 13}} : Pts{{-7, 12}, {0, 16}, {7, 12}}, glow, 2.6f);
}

void animal(const Face& f) {
    const Look& look = f.look;
    const Pose& p = f.pose;
    Pen& pen = f.pen;
    const Color fur = look.skin, dark = shade(fur, -0.28f), light = shade(fur, 0.6f);
    const std::uint32_t kind = look.body.kind;
    const float droop = p.brow < 0 ? -p.brow * 0.35f : 0;  // les oreilles tombent quand il est triste
    const auto ears = [&](auto&& shape, auto&& inner, Color color, Color innerColor) {
        for (const float s : {-1.f, 1.f})
            pen.at(0, 0, s * droop, 1, 1, [&] {
                pen.draw(f.hat(shape(s)), inked(color, 0.18f));
                const Path in = inner(s);
                if (!in.points.empty()) pen.draw(f.hat(in), flat(innerColor));
            });
    };
    const auto none = [](float) { return Path{}; };
    const auto pointed = [&](float more) {
        ears([=](float s) { return poly({{s * 31, -8}, {s * (29 + more), -43 - more}, {s * 7, -28}}); },
             [=](float s) { return poly({{s * 27, -15}, {s * (26 + more * .7f), -35 - more * .7f}, {s * 13, -27}}); }, fur, kPink);
    };
    const auto round = [&](float x, float y, float r, Color color, bool hollow) {
        ears([=](float s) { return circle(s * x, y, r); }, [=](float s) { return hollow ? circle(s * x, y, r * 0.52f) : Path{}; }, color, kPink);
    };
    switch (kind) {
        case key("cat"): pointed(0); break;
        case key("fox"): case key("wolf"): case key("raccoon"): pointed(3); break;
        case key("rabbit"):
            ears([&](float s) { return swung(ellipse(s * 14, -42, 8, 21, s * 0.16f), -p.sway * 0.5f, -70); }, [&](float s) { return swung(ellipse(s * 14, -41, 3.8f, 15, s * 0.16f), -p.sway * 0.5f, -70); }, fur, kPink);
            break;
        case key("bear"): case key("pig"): case key("hamster"): round(24, -24, 10.5f, fur, true); break;
        case key("panda"): round(24, -25, 10.5f, kInk, false); break;
        case key("mouse"): round(29, -26, 16, fur, true); break;
        case key("koala"): case key("monkey"): round(34, kind == key("monkey") ? 0.f : -13.f, kind == key("monkey") ? 10.f : 15.f, fur, true); break;
        case key("lion"): {
            Pts mane;
            for (int i = 0; i < 24; ++i) {
                const float a = float(i) / 24 * 6.2832f, r = i % 2 ? 40.f : 50.f;
                mane.push_back({std::cos(a) * r, std::sin(a) * r * 0.93f});
            }
            pen.draw(blob(mane), inked(rgb(0xa8561f), 0.2f));
            round(25, -24, 8.5f, fur, true);
            break;
        }
        case key("frog"): if (!lowEyes(look)) ears([](float s) { return circle(s * 17, -26, 12); }, none, fur, fur); break;
        case key("unicorn"):
            pointed(0);
            pen.draw(f.hat(poly({{-7, -27}, {0, -62}, {7, -27}})), inked(kGold, 0.2f));
            for (float y : {-34.f, -43.f, -52.f}) pen.draw(f.hat(curve({{-6 + (-34 - y) * .2f, y}, {6 - (-34 - y) * .2f, y - 4}})), line(shade(kGold, -0.3f), 1.7f));
            pen.draw(blob({{-30, -20}, {-42, -4}, {-44, 18}, {-35, 30}, {-34, 8}}), inked(rgb(0xc5b0ff), 0.2f));
            break;
        case key("dino"): case key("dragon"):
            for (float y : {-22.f, -4.f, 14.f}) pen.draw(poly({{-29 - turned({{{0, y}}, false}, f.turn, 40, 0).points[0].x, y - 8}, {-45, y - 4}, {-30, y + 8}}), inked(look.body.second, 0.14f));
            if (kind == key("dragon")) for (float s : {-1.f, 1.f}) pen.draw(f.hat(blob({{s * 12, -25}, {s * 22, -22}, {s * 29, -46}, {s * 20, -38}})), inked(rgb(0xfff3c9), 0.16f));
            break;
        case key("deer"):
            for (float s : {-1.f, 1.f}) {
                pen.draw(f.hat(blob({{s * 26, -18}, {s * 47, -24}, {s * 43, -12}, {s * 30, -7}})), inked(fur, 0.18f));
                for (const Pts& q : {Pts{{s * 12, -28}, {s * 20, -43}, {s * 18, -59}}, Pts{{s * 19, -43}, {s * 31, -51}}}) pen.draw(f.hat(curve(q)), line(kInk, 7)), pen.draw(f.hat(curve(q)), line(rgb(0x9a6a42), 3.8f));
            }
            break;
        default: break;
    }
    const bool pale = kind == key("panda");
    pen.draw(ellipse(0, 0, 33.5f, 30), inked(pale ? kPaper : fur, 0.18f));
    if (kind == key("dog")) ears([&](float s) { return swung(blob({{s * 20, -28}, {s * 37, -20}, {s * 42, 7}, {s * 33, 17}, {s * 26, 0}}), p.sway, -10); }, none, dark, dark);
    if (pale) for (float s : {-1.f, 1.f}) f.draw(ellipse(s * 14.5f, 4, 10, 12, s * -0.4f), flat(kInk));
    if (kind == key("raccoon")) for (float s : {-1.f, 1.f}) f.draw(blob({{s * 3, 0}, {s * 16, -8}, {s * 31, 3}, {s * 27, 14}, {s * 12, 13}}), flat(rgb(0x3a3844)));
    if (kind == key("fox") || kind == key("wolf")) for (float s : {-1.f, 1.f}) f.draw(blob({{s * 32, 2}, {s * 19, 7}, {s * 4, 15}, {s * 2, 28.5f}, {s * 18, 24.5f}, {s * 29, 14}}), flat(kPaper));
    if (kind == key("penguin") || kind == key("monkey") || kind == key("owl")) for (float s : {-1.f, 1.f}) f.draw(ellipse(s * 11, 6, 15.5f, 19), flat(kind == key("monkey") ? rgb(0xf6d3ac) : kind == key("owl") ? light : kPaper));
    if (kind == key("hamster")) for (float s : {-1.f, 1.f}) f.draw(ellipse(s * 20, 13, 12, 11), flat(kPaper));
    if (kind == key("cat")) for (float dx : {-7.f, 0.f, 7.f}) f.seam({{dx, -29}, {dx * 0.8f, -19}}, dark, 3.2f, 0.5f);
    if (kind == key("deer")) for (Pt q : Pts{{-9, -20}, {0, -24}, {9, -20}}) f.draw(circle(q.x, q.y, 2.2f), flat(light));

    if (kind == key("frog")) {
        const float top = lowEyes(look) ? -4 : -26;
        for (float s : {-1.f, 1.f}) {
            const float x = s * (top < -20 ? 17 : 13) + f.turn * 7;
            pen.draw(circle(x, top, 8.6f), {kPaper, kInk, 1.7f});
            if (p.open * (1 - p.joy) < 0.25f) {
                pen.draw(circle(x, top, 9), inked(fur, 0.1f, 2));
                pen.line({{x - 6, top + 1}, {x, p.joy > 0.3f ? top - 3 : top + 4}, {x + 6, top + 1}}, kInk, 2.2f);
            } else {
                pen.draw(circle(x + p.lookX * 3, top + p.lookY * 2.4f, 4.8f), flat(kInk));
                pen.draw(circle(x + p.lookX * 3 + 1.5f, top - 2 + p.lookY * 2.4f, 1.6f), flat(kPaper));
            }
        }
        cheeks(f);
        pen.at(0, 0, 0, 1, 1, [&] {
            const Mouth m = p.mouth;
            if (m == Mouth::Happy || m == Mouth::Yawn || m == Mouth::Oh) mouth(f, -8);
            else f.seam(m == Mouth::Grump || m == Mouth::Sad ? Pts{{-15, 12}, {0, 6}, {15, 12}} : m == Mouth::Sleep ? Pts{{-8, 8}, {8, 8}} : Pts{{-18, 4}, {0, 14}, {18, 4}}, kInk, 2.8f, 0.2f);
        });
        Face raised = f;
        brows(raised, lowEyes(look) ? -8 : -30, 17);
        return;
    }
    cheeks(f);
    const bool bird = kind == key("penguin") || kind == key("owl") || kind == key("chick") || kind == key("duck");
    if (!bird && kind != key("fox") && kind != key("wolf") && kind != key("pig") && kind != key("monkey") && kind != key("raccoon")) f.draw(ellipse(0, 15, 13.5f, 10.5f), flat(light));
    if (kind == key("raccoon")) f.draw(ellipse(0, 16, 12, 9), flat(kPaper));
    if (pale || kind == key("raccoon")) {
        for (float s : {-1.f, 1.f}) {
            const float x = s * 13.5f;
            if (p.open * (1 - p.joy) < 0.25f) closedEye(f, x, 3, kPaper, 0.85f);
            else {
                f.draw(ellipse(x + p.lookX * 1.5f, 3.5f + p.lookY, 4.6f, 5.4f * p.open), flat(kPaper));
                f.draw(ellipse(x + p.lookX * 2.8f, 4 + p.lookY * 1.6f, 2.9f, 3.7f * p.open), flat(kInk));
            }
        }
    } else eyes(f);
    brows(f);
    if (bird) {
        const bool agape = p.mouth == Mouth::Yawn || p.mouth == Mouth::Oh || p.mouth == Mouth::Happy || p.mouth == Mouth::Chew;
        const float wide = kind == key("duck") ? 13.f : 8.5f;
        if (agape) f.draw(blob({{-wide * .7f, 13}, {wide * .7f, 13}, {0, 23}}), inked(rgb(0xe07a1f), 0, 1.9f));
        f.draw(blob({{-wide, 11}, {0, 7.5f}, {wide, 11}, {0, agape ? 15.f : 17.5f}}), inked(rgb(0xff9d2e), 0.16f, 2));
    } else if (kind == key("pig")) {
        f.draw(ellipse(0, 12, 10.5f, 8), inked(shade(fur, -0.12f), 0.12f, 2));
        for (float s : {-1.f, 1.f}) f.draw(ellipse(s * 3.6f, 12, 1.7f, 2.8f), flat(kInk));
        mouth(f, 6.5f);
    } else {
        const Path nose = kind == key("koala") ? ellipse(0, 8, 6.6f, 8.6f) : blob({{-5, 7.5f}, {0, 6.6f}, {5, 7.5f}, {0, 12.6f}});
        const bool rosyNose = kind == key("cat") || kind == key("rabbit") || kind == key("mouse") || kind == key("hamster") || kind == key("unicorn");
        f.draw(nose, inked(rosyNose ? kPink : kInk, rosyNose ? 0.14f : 0.f, 1.6f));
        f.draw(ellipse(-1.4f, 8.6f, 1.5f, 0.9f), flat(rgb(0xffffff, 0.75f)));
        mouth(f, 2.5f);
    }
    if (kind == key("cat") || kind == key("mouse") || kind == key("hamster"))
        for (float s : {-1.f, 1.f})
            for (float dy : {0.f, 5.f}) f.pen.line({{s * 24, 12 + dy}, {s * 41, 9 + dy * 1.6f}}, kInk, 1.7f, 0.5f);
}

void photo(const Face& f) {
    const Look& look = f.look;
    const Pose& p = f.pose;
    Pen& pen = f.pen;
    if (!look.picture.rgba) return;
    const float pw = float(look.picture.width), ph = float(look.picture.height), k = std::min(78 / pw, 80 / ph);
    const float w = pw * k, h = ph * k, left = -w / 2, top = 34 - h;
    pen.picture(look.picture, left, top, w, h);
    // Les expressions sont gribouillées par-dessus la photo, là où sont les yeux.
    const float open = p.open * (1 - p.joy);
    if (look.photoEyeCount == 2) {
        const Pt a{left + look.photoEyes[0].x * w, top + look.photoEyes[0].y * h}, b{left + look.photoEyes[1].x * w, top + look.photoEyes[1].y * h};
        const float gap = std::hypot(b.x - a.x, b.y - a.y);
        for (const Pt e : {a, b}) {
            if (open >= 0.25f) continue;
            pen.halo = false;
            pen.draw(ellipse(e.x, e.y, gap * 0.28f, gap * 0.2f), flat(look.skin));
            const float bend = p.joy > 0.3f ? -0.15f : p.brow > 0.4f ? -0.04f : 0.11f;
            pen.line({{e.x - gap * 0.24f, e.y}, {e.x, e.y + gap * bend}, {e.x + gap * 0.24f, e.y}}, kInk, 2.8f);
            pen.halo = true;
        }
        if (std::fabs(p.brow) > 0.3f)
            for (const auto& [e, s] : {std::pair{a, -1.f}, std::pair{b, 1.f}}) {
                const float g = gap / 27, tilt = 5 * p.brow * g;
                pen.line({{e.x + s * 8 * g, e.y - 11 * g - tilt}, {e.x - s * 7 * g, e.y - 11 * g + tilt}}, kInk, 3.8f * g);
            }
        if (p.blush > 0.3f || p.joy > 0.5f)
            for (const auto& [e, s] : {std::pair{a, -1.f}, std::pair{b, 1.f}})
                pen.draw(ellipse(e.x + s * gap * 0.2f, e.y + gap * 0.5f, gap * 0.2f, gap * 0.13f), flat(rgb(0xff5a6e, 0.5f)));
    } else if (open < 0.25f && p.joy < 0.3f) {
        pen.draw(blob({{-23, -8}, {0, -10}, {23, -8}, {21, 5}, {6, 5}, {0, 1}, {-6, 5}, {-21, 5}}), inked(rgb(0x5d7bd6), 0.16f));  // masque de sommeil
    } else {
        brows(f);
    }
}

}  // namespace

void headBack(Pen& pen, const Look& look, const Pose& pose) {
    const Face f{pen, look, pose};
    if (look.human()) hairBehind(f);
    hatBehind(f);
}

void head(Pen& pen, const Look& look, const Pose& pose) {
    const Face f{pen, look, pose};
    if (look.photo) {
        photo(f);
        glasses(f, -2);
        hatFront(f, -12);
        return;
    }
    if (look.body.is("robot")) {
        robot(f);
        glasses(f, -4);
        hatFront(f, -1);
        return;
    }
    if (look.body.is("ghost")) {
        pen.draw(blob({{0, -36}, {25, -28}, {35, -4}, {30, 27}, {0, 36}, {-30, 27}, {-35, -4}, {-25, -28}}), {look.skin, kNone});
        pen.draw(curve({{-29, 28}, {-35, -4}, {-25, -28}, {0, -36}, {25, -28}, {35, -4}, {29, 28}}), line(kInk, 2.4f));
        pen.line({{-24, -14}, {-17, -24}, {-8, -29}}, shade(look.skin, 0.7f), 3.4f, 0.6f);
        cheeks(f);
        marks(f);
        eyes(f);
        brows(f);
        lowerFace(f);
        glasses(f);
        hatFront(f);
        return;
    }
    if (look.animal()) {
        animal(f);
        marks(f);
        glasses(f);
        hatFront(f);
        return;
    }
    const bool covered = look.hair.is("hijab") || look.hat.is("hood");
    if (!covered) {
        for (const float s : {-1.f, 1.f}) {
            if (s * f.turn > 0.55f) continue;  // l'oreille du fond se cache
            const float x = s * 32.5f + (s * f.turn < 0 ? f.turn * 7 : 0);
            const Path ear = look.face.is("elf") ? blob({{x - s * 2, -4}, {x + s * 17, -13}, {x + s * 7, 9}, {x - s * 2, 11}}) : ellipse(x, 5, 5.4f, 7);
            pen.draw(ear, inked(look.skin, 0.2f));
            pen.line({{x + s * 1.5f, 2}, {x - s * 0.5f, 5}, {x + s * 1.2f, 8}}, shade(look.skin, -0.35f), 1.5f);
        }
    }
    pen.draw(faceShape(look), inked(look.skin, 0.15f));
    cheeks(f);
    marks(f);
    eyes(f);
    brows(f);
    lowerFace(f);
    earrings(f);
    glasses(f);
    if (covering(look.hat)) pen.inside(poly({{-70, look.hat.is("fez") ? -24.f : -19.f}, {70, look.hat.is("fez") ? -24.f : -19.f}, {70, 60}, {-70, 60}}), [&] { hairFront(f); });
    else hairFront(f);
    hatFront(f);
}

}  // namespace grib::parts
