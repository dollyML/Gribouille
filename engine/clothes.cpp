#include <algorithm>
#include <cmath>

#include "figure.h"

// Tout ce qui s'habille sous le menton. Repère du buste : 0 est la ligne des hanches, -27 celle des épaules.
namespace grib::parts {
namespace {

constexpr Color kGold = rgb(0xffc933), kSteel = rgb(0xc9ced9), kWood = rgb(0x8a5a35), kDark = rgb(0x4b4f5c), kRed = rgb(0xe5243b);

const Path& torsoShape() {
    static const Path path = blob({{-11, -27}, {0, -29}, {11, -27}, {15, -13}, {16, 1}, {10, 5}, {0, 6}, {-10, 5}, {-16, 1}, {-15, -13}});
    return path;
}

bool oneOf(const Item& item, std::initializer_list<std::string_view> names) {
    for (auto n : names)
        if (item.is(n)) return true;
    return false;
}

bool shortSleeved(const Look& look) { return !look.gloves && oneOf(look.top, {"tee", "jersey", "stripes", "overalls", "dress", "polo", "apron", "sailor"}); }
bool sleeveless(const Look& look) { return oneOf(look.top, {"tank", "vest"}); }

Color sleeveColor(const Look& look) {
    if (!look.top) return look.skin;
    if (oneOf(look.top, {"overalls", "varsity", "apron"})) return look.top.second;
    if (look.top.is("jersey") && look.pattern.is("sleeves")) return look.top.second;
    return look.top.main;
}

Color handColor(const Look& look) {
    if (look.gloves) return kPaper;
    if (look.top.is("space")) return look.top.second;
    if (look.body.is("robot")) return kSteel;
    return look.skin;
}

Path band(float top, float bottom) { return poly({{-30, top}, {30, top}, {30, bottom}, {-30, bottom}}); }

void drawPattern(Pen& pen, const Look& look, const Pose& pose) {
    const Color main = look.top.main, second = look.top.second;
    const float turn = pose.turn;
    const auto w = [turn](const Path& p) { return turned(p, turn, 17, 5); };
    const auto seam = [&](std::initializer_list<Pt> pts, Color c = kInk, float width = 1.8f) { pen.draw(w(curve(pts)), line(c, width)); };
    const auto button = [&](float x, float y, Color c, float r = 1.5f) { pen.draw(w(circle(x, y, r)), {c, kInk, 0.9f}); };
    switch (look.top.kind) {
        case key("stripes"):
            for (float y = -24; y < 8; y += 8) pen.draw(band(y, y + 4), flat(second));
            break;
        case key("tee"): case key("longtee"):
            pen.draw(w(star(0, -12, 5)), flat(second));
            break;
        case key("polo"):
            seam({{0, -28}, {0, -15}});
            button(1.6f, -19, second, 1);
            pen.draw(w(poly({{-8, -30}, {0, -23}, {8, -30}, {4, -33}, {-4, -33}})), inked(second, 0, 1.6f));
            break;
        case key("tank"):
            pen.draw(band(-3, 0), flat(second));
            break;
        case key("hoodie"):
            pen.draw(w(poly({{-8, -8}, {8, -8}, {11, 2}, {-11, 2}})), inked(shade(main, -0.14f), 0, 1.7f));
            break;
        case key("sweater"):
            for (float y : {-15.f, -7.f})
                for (float x = -18; x < 18; x += 6) seam({{x, y}, {x + 3, y - 4}, {x + 6, y}}, second, 2);
            pen.draw(band(1, 8), flat(second));
            break;
        case key("puffer"):
            for (float y : {-20.f, -12.f, -4.f}) seam({{-18, y}, {0, y + 2.5f}, {18, y}}, shade(main, -0.35f), 2);
            seam({{0, -28}, {0, 6}}, second, 2.6f);
            break;
        case key("raincoat"):
            seam({{0, -28}, {0, 8}});
            for (float y : {-20.f, -11.f, -2.f}) button(3.4f, y, second);
            for (float s : {-1.f, 1.f}) pen.draw(w(roundRect(s * 9 - 3.5f, -7, 7, 7, 1.5f)), inked(shade(main, -0.1f), 0, 1.3f));
            break;
        case key("flannel"):
            for (float x : {-11.f, -3.f, 5.f, 13.f}) pen.draw(w(poly({{x - 1.8f, -32}, {x + 1.8f, -32}, {x + 1.8f, 8}, {x - 1.8f, 8}})), flat(mix(main, second, 0.65f)));
            for (float y : {-21.f, -12.f, -3.f}) pen.draw(band(y, y + 3.4f), flat(mix(main, kInk, 0.35f)));
            seam({{0, -28}, {0, 6}}, kInk, 1.6f);
            break;
        case key("shirt"):
            seam({{0, -28}, {0, 6}}, shade(main, -0.35f), 1.6f);
            for (float y : {-18.f, -10.f, -2.f}) button(0, y, second, 1.2f);
            break;
        case key("suit"): case key("tuxedo"): {
            pen.draw(w(poly({{-7, -31}, {7, -31}, {0, -6}})), inked(kPaper, 0, 1.6f));
            if (look.top.is("suit")) pen.draw(w(poly({{-1.8f, -26}, {1.8f, -26}, {3, -13}, {0, -8}, {-3, -13}})), inked(second, 0, 1.3f));
            for (float s : {-1.f, 1.f}) pen.draw(w(poly({{s * 7, -31}, {s * 11, -24}, {s * 7.5f, -19}, {s * 0.6f, -5}})), inked(shade(main, 0.16f), 0, 1.4f));
            seam({{0, -6}, {0, 6}});
            button(2.4f, -2, kGold, 1.1f);
            break;
        }
        case key("coat"): case key("jacket"): case key("leather"): case key("varsity"): case key("denim"): case key("vest"): {
            pen.draw(w(poly({{-6, -31}, {6, -31}, {3.6f, 8}, {-3.6f, 8}})), flat(look.top.is("varsity") ? kPaper : second));
            for (float s : {-1.f, 1.f}) {
                pen.draw(w(poly({{s * 5.6f, -31}, {s * 11, -23}, {s * 6.5f, -18}, {s * 4.6f, -14}})), inked(shade(main, look.top.is("varsity") ? -0.1f : 0.14f), 0, 1.4f));
                seam({{s * 6, -30}, {s * 4, 8}}, look.top.is("jacket") ? kSteel : kInk, 2);
                if (!look.top.is("coat")) pen.draw(w(roundRect(s * 9.5f - 3, -14, 6, 5.5f, 1)), inked(shade(main, -0.08f), 0, 1.1f));
            }
            if (look.top.is("leather")) seam({{-13, -24}, {-8, -20}}, kSteel, 1.8f);
            break;
        }
        case key("jersey"): {
            const auto column = [&](float x, float width) { pen.draw(w(poly({{x, -32}, {x + width, -32}, {x + width, 8}, {x, 8}})), flat(second)); };
            switch (look.pattern.kind) {
                case key("stripes"): for (float x : {-13.f, -6.f, 2.f, 9.f}) column(x, 3.8f); break;
                case key("halves"): column(0, 20); break;
                case key("hoops"): for (float y : {-25.f, -15.f, -5.f}) pen.draw(band(y, y + 5), flat(second)); break;
                case key("sash"): pen.draw(w(poly({{-13, -32}, {-5, -32}, {15, -3}, {10, 3}})), flat(second)); break;
                case key("chest"): pen.draw(band(-21, -11), flat(second)); break;
                case key("checks"):
                    for (int r = 0; r < 7; ++r)
                        for (int c = 0; c < 7; ++c)
                            if ((r + c) % 2) pen.draw(w(poly({{-18 + float(c) * 5.5f, -30 + float(r) * 5.5f}, {-12.5f + float(c) * 5.5f, -30 + float(r) * 5.5f}, {-12.5f + float(c) * 5.5f, -24.5f + float(r) * 5.5f}, {-18 + float(c) * 5.5f, -24.5f + float(r) * 5.5f}})), flat(second));
                    break;
                default: break;
            }
            // Des chiffres dessinés à la main, sans police.
            static const Pts digits[10] = {
                {{0, 0}, {3, -5}, {0, -10}, {-3, -5}, {0, 0}}, {{-2, -8}, {1, -10}, {1, 0}}, {{-3, -8}, {0, -10}, {3, -7}, {-3, 0}, {3, 0}},
                {{-3, -9}, {2, -10}, {2, -6}, {-1, -5}, {3, -3}, {1, 0}, {-3, -1}}, {{1, 0}, {1, -10}, {-3, -3}, {3, -3}}, {{3, -10}, {-2, -10}, {-2, -6}, {2, -6}, {2, 0}, {-3, 0}},
                {{2, -10}, {-2, -5}, {-2, 0}, {2, 0}, {2, -4}, {-2, -4}}, {{-3, -10}, {3, -10}, {-1, 0}}, {{0, -5}, {3, -8}, {0, -10}, {-3, -8}, {0, -5}, {3, -2}, {0, 0}, {-3, -2}, {0, -5}},
                {{2, -6}, {-2, -6}, {-2, -10}, {2, -10}, {2, -5}, {0, 0}}};
            const int tens = look.number / 10, ones = look.number % 10;
            for (const auto& [color, width] : {std::pair{kInk, 4.6f}, std::pair{kPaper, 2.3f}}) {
                const float x = turn * 4;
                if (tens) pen.at(x - 4.3f, -6, 0, 1, 1, [&] { pen.draw(poly(digits[tens], false), line(color, width)); });
                pen.at(tens ? x + 4.3f : x, -6, 0, 1, 1, [&] { pen.draw(poly(digits[ones], false), line(color, width)); });
            }
            break;
        }
        case key("giftwrap"):
            for (Pt p : Pts{{-14, -23}, {-7, -29}, {8, -28}, {14, -20}, {-10, -14}, {9, -12}, {-14, -4}, {13, -2}, {-8, 3}, {8, 4}}) pen.draw(w(circle(p.x, p.y, 1.7f)), flat(kPaper));
            pen.draw(w(roundRect(-3, -34, 6, 44, 0.5f)), inked(second, 0, 1.4f));
            pen.draw(band(-9, -3), inked(second, 0, 1.4f));
            for (float s : {-1.f, 1.f}) pen.draw(w(blob({{0, -6}, {s * 7, -14}, {s * 12, -9}, {s * 9, -2}})), inked(second, 0.1f, 1.6f));
            pen.draw(w(circle(0, -6, 2.6f)), inked(shade(second, -0.12f), 0, 1.4f));
            break;
        case key("cape"):
            pen.draw(w(ellipse(0, -14, 8, 7)), inked(kGold, 0, 1.6f));
            pen.draw(w(star(0, -14, 4.6f)), flat(second));
            pen.draw(band(-1, 3), flat(second));
            break;
        case key("wrap"):
            seam({{-9, -30}, {0, -15}, {11, -4}}, second, 3.8f);
            seam({{9, -30}, {1, -16}}, second, 3.8f);
            pen.draw(band(-5, 2), inked(second, 0, 1.6f));
            break;
        case key("robe"): case key("djellaba"):
            seam({{-7, -30}, {0, -12}, {7, -30}}, second, 3.2f);
            if (look.top.is("djellaba")) seam({{0, -12}, {0, 8}}, second, 3);
            break;
        case key("space"):
            pen.draw(w(roundRect(-9, -18, 18, 12, 2.5f)), inked(rgb(0xdfe5ee), 0, 1.6f));
            button(-4.6f, -13.5f, kRed, 1.7f), button(0, -13.5f, kGold, 1.7f), button(4.6f, -13.5f, rgb(0x1fa35a), 1.7f);
            seam({{-5, -9}, {5, -9}}, kInk, 1.4f);
            break;
        case key("pyjama"):
            for (Pt p : Pts{{-9, -22}, {3, -24}, {10, -15}, {-3, -14}, {-11, -7}, {5, -6}, {-2, 1}}) pen.draw(w(star(p.x, p.y, 3)), flat(second));
            seam({{0, -28}, {0, 6}}, shade(main, -0.3f), 1.3f);
            break;
        case key("apron"):
            seam({{-7, -19}, {-6, -31}}, main, 3), seam({{7, -19}, {6, -31}}, main, 3);
            pen.draw(w(blob({{-9, -21}, {9, -21}, {12, -9}, {19, -3}, {21, 12}, {0, 14}, {-21, 12}, {-19, -3}, {-12, -9}})), inked(main, 0.12f, 1.8f));
            seam({{-18, -4}, {0, -2}, {18, -4}}, shade(main, -0.35f), 2);
            seam({{-19, 9}, {-9, 11}, {0, 10}, {9, 11}, {19, 9}}, second, 2.2f);
            pen.draw(w(roundRect(-8, 0, 16, 7, 2.5f)), line(shade(main, -0.35f), 1.4f));
            break;
        case key("overalls"):
            pen.draw(band(-34, 8), flat(second));
            pen.draw(w(poly({{-8, -19}, {8, -19}, {10, -7}, {17, -5}, {17, 9}, {-17, 9}, {-17, -5}, {-10, -7}})), inked(main, 0.12f, 1.8f));
            seam({{-7, -19}, {-9, -31}}, main, 3.8f), seam({{7, -19}, {9, -31}}, main, 3.8f);
            button(-6.4f, -17, kGold), button(6.4f, -17, kGold);
            pen.draw(w(roundRect(-4.5f, -14, 9, 6.5f, 1.5f)), line(shade(main, -0.35f), 1.4f));
            break;
        case key("armor"):
            seam({{0, -28}, {0, 0}}, shade(main, -0.4f), 2);
            seam({{-15, -13}, {0, -8}, {15, -13}}, shade(main, -0.4f), 2);
            pen.draw(band(-2, 3), flat(second));
            break;
        case key("metal"):
            pen.draw(w(roundRect(-10, -20, 20, 14, 3)), inked(second, 0.14f, 1.6f));
            seam({{-7, -11}, {-3, -16}, {0, -11}, {5, -17}}, kPaper, 2);
            break;
        case key("dress"):
            pen.draw(band(-9, -5), flat(second));
            break;
        case key("sailor"):
            pen.draw(band(-2, 8), flat(second));
            break;
        default: break;
    }
    if (look.animal() && !look.top) pen.draw(w(ellipse(0, -7, 11, 14)), flat(look.body.second));
}

}  // namespace

void back(Pen& pen, const Look& look, const Pose& pose, Pt shoulder) {
    const float turn = pose.turn, sway = pose.sway;
    const Item cape = look.top.is("cape") && !look.back ? look.top : Item{};
    pen.at(shoulder.x, pose.hip, 0, 1, pose.torso, [&] {
        const float floor = std::min(-pose.hip - 4, 30.f);  // la cape s'arrête avant le sol
        if (cape || look.back.is("cape")) {
            const Color color = cape ? cape.second : look.back.main;
            const float drift = sway * 1.6f - turn * 7;
            pen.draw(swung(blob({{-11, -27}, {11, -27}, {21 + drift * .3f, -4}, {25 + drift, floor}, {8 + drift, floor - 3}, {-8 + drift, floor + 1}, {-25 + drift, floor - 1}, {-21 + drift * .3f, -4}}), sway, -20), inked(color, 0.22f));
        }
        switch (look.back.kind) {
            case key("sword"):
                pen.draw(limb({16, -34}, {0, -14}, {-20, 9}, 5.5f, 5), inked(rgb(0x59606e)));
                pen.line({{9, -36}, {18, -27}}, kGold, 4.4f);
                pen.draw(limb({15, -33}, {19, -38}, {23, -43}, 4.6f, 4.2f), inked(look.back.main));
                break;
            case key("backpack"):
                pen.draw(roundRect(-19 - turn * 8, -27, 38, 31, 10), inked(look.back.main, 0.2f));
                break;
            case key("wings"):
                for (float s : {-1.f, 1.f})
                    pen.draw(blob({{s * 6, -20}, {s * 24, -38}, {s * 38, -34}, {s * 35, -23}, {s * 30, -18}, {s * 27, -9}, {s * 18, -6}, {s * 7, -8}}), inked(look.back.main, 0.12f));
                break;
            case key("batwings"):
                for (float s : {-1.f, 1.f})
                    pen.draw(poly({{s * 6, -22}, {s * 22, -40}, {s * 40, -32}, {s * 34, -24}, {s * 34, -12}, {s * 24, -15}, {s * 18, -5}, {s * 7, -10}}), inked(look.back.main, 0.2f));
                break;
            case key("guitar"):
                pen.draw(limb({-10, -10}, {8, -26}, {26, -44}, 5, 4.6f), inked(kWood));
                pen.draw(blob({{-26, 5}, {-24, -8}, {-14, -12}, {-6, -19}, {2, -11}, {-3, -2}, {-10, 2}, {-15, 11}}), inked(look.back.main));
                break;
            case key("board"):
                pen.draw(limb({-22, 12}, {0, -12}, {24, -38}, 11, 11), inked(look.back.main));
                for (Pt p : Pts{{-15, 6}, {17, -28}}) pen.draw(circle(p.x + 4, p.y + 4, 3.2f), inked(look.back.second, 0, 1.6f));
                break;
            default: break;
        }
    });
}

void tail(Pen& pen, const Look& look, const Pose& pose) {
    if (!look.animal()) return;
    const Color fur = look.skin;
    const float s = pose.turn > 0.2f ? -1.f : 1.f;  // toujours derrière lui
    pen.at(0, pose.hip + 2, 0, s, 1, [&] {
        const float w = pose.sway * 0.5f * s;
        switch (look.body.kind) {
            case key("cat"): pen.draw(limb({11, 0}, {39, 5}, {32 + w, -27}, 8, 6.4f), inked(fur)); break;
            case key("mouse"): pen.line({{12, 1}, {30, 5}, {33, -11}, {41 + w, -14}}, rgb(0xf2a0ad), 3.6f); break;
            case key("dog"): pen.draw(limb({11, -2}, {28, -3}, {30 + w, -20}, 9, 6), inked(fur)); break;
            case key("lion"):
                pen.draw(limb({11, 0}, {34, 5}, {34 + w, -18}, 6.4f, 5), inked(fur));
                pen.draw(ellipse(34 + w, -22, 6, 7), inked(rgb(0xa8561f)));
                break;
            case key("fox"): case key("wolf"):
                pen.draw(blob({{9, 3}, {26, 2}, {39 + w, -15}, {37 + w, -32}, {27 + w, -23}, {17, -11}}), inked(fur, 0.2f));
                pen.draw(blob({{39 + w, -17}, {37 + w, -32}, {29 + w, -26}, {33 + w, -20}}), inked(kPaper, 0, 1.6f));
                break;
            case key("dino"): case key("dragon"):
                pen.draw(blob({{8, -6}, {22, -2}, {36 + w, -3}, {44 + w, -12}, {38 + w, 4}, {22, 8}, {8, 7}}), inked(fur, 0.2f));
                break;
            case key("raccoon"):
                pen.draw(limb({11, 0}, {36, 4}, {34 + w, -24}, 12, 10), inked(fur));
                for (float y : {-6.f, -16.f}) pen.line({{28 + w, y + 2}, {39 + w, y}}, kInk, 3.6f);
                break;
            case key("unicorn"):
                pen.draw(blob({{9, -4}, {24, -8}, {34 + w, 0}, {37 + w, 16}, {28 + w, 13}, {20, 6}}), inked(rgb(0xc5b0ff), 0.2f));
                break;
            default: break;
        }
    });
}

void legs(Pen& pen, const Look& look, const Pose& pose) {
    const bool seated = pose.hip > -20;
    const Color skin = look.skin;
    const bool bare = look.animal() || (!look.bottom && !look.shoes);
    const Color cloth = look.bottom ? look.bottom.main : skin;
    const bool cropped = oneOf(look.bottom, {"shorts", "skirt", "pleated", "kilt"}) && !bare;
    const bool webbed = oneOf(look.body, {"penguin", "duck", "chick"});
    const float width = oneOf(look.bottom, {"joggers", "cargo", "baggy"}) ? 15.5f : look.bottom.is("leggings") || cropped ? 11.5f : 13.5f;

    // Assis, les cuisses viennent vers nous : on n'en voit que le dessus.
    if (seated) {
        const float y = pose.hip, t = pose.turn * 3;
        pen.draw(blob({{-13, y - 5}, {0, y - 6.5f}, {13, y - 5}, {18 + t, y + 1}, {16 + t, y + 9}, {7 + t, y + 9}, {t, y + 5}, {-7 + t, y + 9}, {-16 + t, y + 9}, {-18 + t, y + 1}}), inked(bare ? skin : cloth, 0.14f));
    }
    // La jambe la plus éloignée d'abord.
    const int order[2] = {pose.turn >= 0 ? 1 : 0, pose.turn >= 0 ? 0 : 1};
    for (const int i : order) {
        const float side = i == 0 ? -1.f : 1.f;
        const Pt foot = pose.feet[i];
        const Pt hip{side * (seated ? 9.5f : 7 - std::fabs(pose.turn) * 3) + (seated ? pose.turn * 3 : 0), pose.hip + (seated ? 4.f : 2.f)};
        Pt knee;
        if (seated) {
            knee = {(hip.x + foot.x) / 2 + side * 0.8f, (hip.y + foot.y) / 2};
        } else {
            const float dx = foot.x - hip.x, dy = foot.y - 4 - hip.y, d = std::hypot(dx, dy);
            const float bend = std::sqrt(std::max(0.f, 19.f * 19.f - d * d / 4));
            const float forward = std::fabs(pose.turn) > 0.25f ? (pose.turn > 0 ? 1.f : -1.f) : side * 0.8f;
            knee = {hip.x + dx / 2 + forward * bend, hip.y + dy / 2};
        }
        const Pt ankle{foot.x, foot.y - (seated ? 3 : 6)};
        const Path leg = limb(hip, knee, ankle, seated ? (cropped ? 11.5f : width) : cropped ? 11 : width + 1.5f, cropped || bare ? 9.5f : width - 2);
        pen.draw(leg, inked(cropped || bare ? skin : cloth, 0.2f));
        // Le genou se fond dans la cuisse.
        if (seated) pen.draw(ellipse(hip.x, hip.y - 1.6f, 6, 4.6f), flat(bare ? skin : cropped && !look.bottom.is("shorts") ? skin : cloth));
        if (cropped && look.bottom.is("shorts") && seated) {
            pen.draw(limb(hip, {(hip.x + knee.x) / 2, hip.y + 3}, {knee.x, hip.y + 6}, 13.5f, 14), inked(cloth, 0.16f));
            pen.draw(ellipse(hip.x, hip.y - 1.6f, 6, 4.6f), flat(cloth));
        } else if (cropped && look.bottom.is("shorts")) {
            const Pt end{(knee.x + ankle.x) / 2, (knee.y + ankle.y) / 2 - 2};
            pen.draw(limb(hip, {(hip.x + knee.x) / 2, (hip.y + knee.y) / 2}, {(knee.x * 2 + end.x) / 3, (knee.y * 2 + end.y) / 3 + 2}, 14.5f, 15), inked(cloth, 0.16f));
        }
        if (look.bottom.is("cargo") && !bare) pen.draw(roundRect(knee.x + side * 2 - 4, knee.y, 8, 7, 1.5f), inked(shade(cloth, -0.1f), 0, 1.3f));
        if (look.bottom.is("ripped") && !bare) pen.draw(ellipse(knee.x, knee.y + 4, 4, 2.4f), inked(skin, 0, 1.3f));
        if (look.bottom.is("track") && !bare) pen.line({{hip.x + side * 5, hip.y + 2}, {knee.x + side * 5, knee.y}, {ankle.x + side * 4, ankle.y}}, look.bottom.second, 2);
        if (oneOf(look.bottom, {"jeans", "joggers"}) && !bare) pen.line({{ankle.x - 5.5f, ankle.y - 1}, {ankle.x, ankle.y + .4f}, {ankle.x + 5.5f, ankle.y - 1}}, shade(cloth, 0.45f), 3);

        // Le pied, tourné là où il va
        const float turn = pose.turn, y = seated ? foot.y : foot.y - 5;
        const float rx = seated ? 8.3f : 8.4f + std::fabs(turn) * 3.4f, ry = seated ? 8.2f : 6.2f, x = foot.x + turn * 4.2f;
        const Item& shoe = look.shoes;
        if (look.shoes && !bare && oneOf(shoe, {"boots", "rainboots", "hightops", "cleats"})) {
            const Color sock = shoe.is("cleats") ? look.top.main : shoe.main;
            pen.draw(roundRect(ankle.x - 7, ankle.y - (shoe.is("hightops") ? 3 : 7), 14, 11, 4), inked(sock, 0.16f));
        }
        if (webbed) {
            pen.draw(blob({{x - 8, y + 4}, {x - 4, y - 5}, {x + 4, y - 5}, {x + 8, y + 4}, {x + 3, y + 3}, {x, y + 6}, {x - 3, y + 3}}), inked(rgb(0xff9d2e)));
            continue;
        }
        const Color color = bare ? (look.body.is("panda") ? kInk : skin) : look.shoes ? shoe.main : skin;
        pen.draw(ellipse(x, y, rx, ry), inked(color, 0.2f));
        if (look.animal()) {
            if (seated) {
                pen.draw(ellipse(x, y + 1.6f, 3.1f, 2.7f), flat(rgb(0xf2a0ad)));
                for (float dx : {-3.6f, 0.f, 3.6f}) pen.draw(circle(x + dx, y - 3.4f, 1.3f), flat(rgb(0xf2a0ad)));
            } else
                for (float dx : {-2.4f, 2.4f}) pen.line({{x + turn * 4 + dx, y + 1}, {x + turn * 4 + dx, y + 5}}, shade(skin, -0.4f), 1.5f);
        } else if (look.shoes) {
            if (seated) {
                pen.draw(ellipse(x, y, 5, 4.9f), line(shade(color, -0.3f), 1.5f));  // on voit la semelle
            } else {
                pen.line({{x - rx + 1.2f, y + 2.8f}, {x, y + 4.6f}, {x + rx - 1.2f, y + 2.8f}}, shoe.is("rainboots") ? shade(color, -0.3f) : shoe.second, 2.5f);
                if (oneOf(shoe, {"sneakers", "hightops"}))
                    pen.line({{x + turn * 2 - 3, y - 2.6f}, {x + turn * 2 + 3, y - 1.8f}}, mix(shoe.second, kInk, 0.25f), 1.6f);
                if (shoe.is("sandals")) pen.line({{x - 6, y}, {x, y - 3}, {x + 6, y}}, shoe.second, 2.6f);
                if (shoe.is("slippers")) pen.draw(circle(x + turn * 6, y - 4, 3.2f), inked(shoe.second, 0, 1.4f));
            }
        }
    }
}

void torso(Pen& pen, const Look& look, const Pose& pose, Pt shoulder) {
    pen.at(shoulder.x, pose.hip, 0, 1 - std::fabs(pose.turn) * 0.12f, pose.torso, [&] {
        const Path& shape = torsoShape();
        Color color = look.top ? look.top.main : look.skin;
        if (look.body.is("panda") && !look.top) color = kPaper;
        pen.draw(shape, inked(color, 0.2f));
        pen.inside(shape, [&] { drawPattern(pen, look, pose); });
        pen.draw(shape, line(kInk, 2.3f));
        if (look.back.is("backpack"))
            for (float s : {-1.f, 1.f}) pen.line({{s * 8, -28}, {s * 11, -15}, {s * 9, -4}}, shade(look.back.main, -0.2f), 3.6f);
    });
}

void skirt(Pen& pen, const Look& look, const Pose& pose) {
    const Item gown = oneOf(look.top, {"dress", "robe", "djellaba", "raincoat", "coat"}) ? look.top : Item{};
    const Item item = gown ? gown : oneOf(look.bottom, {"skirt", "pleated", "kilt", "longskirt"}) ? look.bottom : Item{};
    if (!item || look.animal()) return;
    const bool seated = pose.hip > -20, open = oneOf(item, {"raincoat", "coat"});
    const float length = oneOf(item, {"robe", "djellaba", "longskirt"}) ? 27.f : open ? 13.f : 17.f;
    const float y = pose.hip, flare = open ? 17.f : 23.f;
    Path shape = seated ? blob({{-14, y - 9}, {14, y - 9}, {23, y - 1}, {22, y + 8}, {11, y + 6}, {0, y + 9}, {-11, y + 6}, {-22, y + 8}, {-23, y - 1}})
                        : swung(blob({{-13, y - 8}, {13, y - 8}, {19, y + 4}, {flare, y + length}, {flare * 0.5f, y + length + 2}, {0, y + length + 1}, {-flare * 0.5f, y + length + 2}, {-flare, y + length}, {-19, y + 4}}), pose.sway * 0.8f, y);
    pen.draw(shape, inked(item.main, 0.2f));
    const float hem = seated ? y + 4 : y + length - 2.5f;
    pen.inside(shape, [&] {
        if (item.is("pleated")) for (float x : {-13.f, -5.f, 4.f, 12.f}) pen.line({{x * 0.7f, y - 5}, {x * 1.35f, hem + 3}}, shade(item.main, -0.3f), 1.8f);
        if (item.is("kilt"))
            for (float x : {-16.f, -6.f, 5.f, 15.f}) pen.line({{x, y - 8}, {x * 1.3f, hem + 4}}, item.second, 2.4f);
        if (item.is("kilt")) pen.line({{-26, y + 5}, {0, y + 7}, {26, y + 5}}, item.second, 2.4f);
        else if (open) pen.line({{pose.turn * 4, y - 9}, {pose.turn * 4, hem + 6}}, kInk, 2);
        else pen.line({{-flare, hem}, {-10, hem + 1.5f}, {0, hem}, {10, hem + 1.5f}, {flare, hem}}, item.second, 2.8f);
    });
}

void neck(Pen& pen, const Look& look, const Pose& pose, Pt shoulder) {
    const Item& top = look.top;
    const float turn = pose.turn, sway = pose.sway;
    pen.at(shoulder.x, shoulder.y, 0, 1, 1, [&] {
        const auto w = [turn](const Path& p) { return turned(p, turn, 20, 4); };
        if (top.is("hoodie")) {
            pen.draw(blob({{-16, -2}, {0, 3}, {16, -2}, {13, 7}, {0, 11}, {-13, 7}}), inked(shade(top.main, -0.12f), 0.14f, 2));
            for (float x : {-5.f, 5.f}) pen.draw(swung(w(curve({{x, 8}, {x * 1.1f, 18}})), sway, 8), line(top.second, 2.2f));
        }
        if (top.is("sailor")) {
            pen.draw(w(poly({{-14, -3}, {14, -3}, {12, 7}, {0, 14}, {-12, 7}})), inked(top.second, 0.12f, 2));
            pen.draw(w(blob({{0, 11}, {-8, 16}, {-7, 21}, {0, 15}, {7, 21}, {8, 16}})), inked(kRed, 0, 1.8f));
        }
        if (top.is("cape")) pen.draw(w(curve({{-13, 0}, {0, 5}, {13, 0}})), line(top.second, 4.4f));
        if (top.is("tuxedo")) pen.draw(w(blob({{0, 6}, {-8, 2}, {-8, 10}, {0, 7}, {8, 10}, {8, 2}})), inked(top.second, 0, 1.6f));
        if (top.is("space") || top.is("puffer") || top.is("sweater"))
            pen.draw(blob({{-14, -3}, {0, 1}, {14, -3}, {13, 4}, {0, 8}, {-13, 4}}), inked(top.is("puffer") ? shade(top.main, 0.1f) : top.second, 0.12f, 2));

        const Item& item = look.neck;
        switch (item.kind) {
            case key("scarf"): {
                const Path tailEnd = swung(blob({{5, 5}, {13, 5}, {16, 24}, {8, 26}}), sway * 2, 5);
                pen.draw(w(tailEnd), inked(item.main, 0.18f, 2));
                pen.draw(blob({{-17, -5}, {0, 0}, {17, -5}, {17, 4}, {0, 10}, {-17, 4}}), inked(item.main, 0.18f));
                for (float x : {-10.f, -2.f, 6.f}) pen.draw(w(curve({{x, -2}, {x + 1.6f, 6}})), line(item.second, 2.8f));
                break;
            }
            case key("bandana"):
                pen.draw(w(blob({{-15, -3}, {0, 1}, {15, -3}, {12, 5}, {0, 17}, {-12, 5}})), inked(item.main, 0.16f, 2));
                for (Pt p : Pts{{-6, 4}, {1, 5}, {6, 3}, {0, 11}}) pen.draw(w(circle(p.x, p.y, 1.3f)), flat(item.second));
                break;
            case key("tie"):
                pen.draw(w(poly({{-3, 2}, {3, 2}, {4, 17}, {0, 22}, {-4, 17}})), inked(item.main, 0, 1.6f));
                break;
            case key("bowtie"):
                pen.draw(w(blob({{0, 5}, {-9, 0}, {-9, 10}, {0, 6}, {9, 10}, {9, 0}})), inked(item.main, 0.14f, 1.8f));
                pen.draw(w(circle(0, 5.4f, 2.4f)), inked(item.second, 0, 1.4f));
                break;
            case key("necklace"):
                for (int i = -4; i <= 4; ++i) pen.draw(w(circle(float(i) * 2.9f, 8 - float(i * i) * 0.42f, 1.9f)), inked(item.main, 0, 1));
                break;
            case key("chain"): case key("medal"):
                pen.draw(w(curve({{-10, 0}, {0, 13}, {10, 0}})), line(item.is("medal") ? item.second : item.main, 2.6f));
                pen.draw(w(circle(0, 16, 4.8f)), inked(item.main, 0.16f, 1.8f));
                if (item.is("medal")) pen.draw(w(star(0, 16, 3)), flat(kPaper));
                break;
            case key("flowers"):
                for (int i = -3; i <= 3; ++i) pen.draw(w(star(float(i) * 4.4f, 7 - float(i * i) * 0.6f, 4, 5, 0.6f)), inked(i % 2 ? item.second : item.main, 0, 1.2f));
                break;
            case key("bell"):
                pen.draw(w(curve({{-13, 0}, {0, 5}, {13, 0}})), line(item.main, 4.2f));
                pen.draw(w(circle(0, 8.5f, 4)), inked(kGold, 0.16f, 1.7f));
                break;
            default: break;
        }
    });
}

void arm(Pen& pen, const Look& look, const Pose& pose, Pt shoulder, int side) {
    const float out = side == 0 ? -1.f : 1.f;
    const Pt hand{shoulder.x + pose.hands[side].x, shoulder.y + pose.hands[side].y};
    const Pt start{shoulder.x + out * (11 - std::fabs(pose.turn) * 4), shoulder.y + 4};
    const float d = std::hypot(hand.x - start.x, hand.y - start.y);
    const bool raised = hand.y < start.y + 4;
    const float bend = std::max(2.f, 15 - d * 0.5f);
    const Pt elbow{(start.x + hand.x) / 2 + out * bend, (start.y + hand.y) / 2 + (raised ? bend * 0.7f : -1)};
    const Color sleeve = sleeveColor(look);
    if (look.animal() || sleeveless(look) || look.body.is("ghost")) {
        pen.draw(limb(start, elbow, hand, 9.5f, 8.5f), inked(look.skin, 0.16f));
    } else if (shortSleeved(look)) {
        pen.draw(limb(start, elbow, hand, 8.8f, 7.4f), inked(look.skin, 0.16f));
        pen.draw(limb(start, {(start.x + elbow.x) / 2, (start.y + elbow.y) / 2}, {(start.x + elbow.x * 2) / 3, (start.y + elbow.y * 2) / 3}, 11, 11.5f), inked(sleeve, 0.16f));
    } else {
        const float w = look.top.is("puffer") || look.top.is("space") ? 13.f : 10.4f;
        pen.draw(limb(start, elbow, hand, w, look.top.is("robe") || look.top.is("djellaba") ? 13 : w - 0.8f), inked(sleeve, 0.2f));
        if (look.top.is("puffer") || look.top.is("sweater")) {
            const Pt m{(elbow.x + hand.x) / 2, (elbow.y + hand.y) / 2};
            pen.draw(circle(m.x * 0.35f + hand.x * 0.65f, m.y * 0.35f + hand.y * 0.65f, w / 2 - 0.6f), inked(look.top.is("sweater") ? look.top.second : shade(sleeve, -0.1f), 0, 1.5f));
        }
    }
    pen.draw(circle(hand.x, hand.y, look.gloves ? 6.6f : 5.3f), inked(handColor(look), 0.12f, 2.1f));
}

// Ses instruments, dessinés autour de leur milieu.
void guitar(Pen& pen, Color main) {
    pen.draw(limb({2, -1}, {22, -12}, {42, -23}, 5, 4.4f), inked(kWood, 0));
    pen.draw(blob({{-21, 5}, {-18, -7}, {-8, -7}, {0, -13}, {10, -7}, {8, 4}, {-2, 8}, {-10, 16}, {-20, 14}}), inked(main, 0.2f));
    pen.draw(circle(-4, 0, 3.8f), {kInk, kInk, 1});
    pen.draw(poly({{40, -28}, {48, -30}, {49, -24}, {42, -20}}), inked(rgb(0x5e3c22), 0, 2));
    pen.line({{-14, 6}, {42, -23}}, rgb(0xf4f0e6), 1);
}

void instrument(Pen& pen, Hold what) {
    switch (what) {
        case Hold::Guitar: guitar(pen, rgb(0xf0913a)); break;
        case Hold::Piano:
            pen.draw(roundRect(-35, -8, 70, 17, 4), inked(rgb(0x3f7de0), 0.16f));
            pen.draw(roundRect(-31, -4, 62, 11, 1.5f), inked(kPaper, 0.08f, 1.8f));
            for (int i = 1; i < 10; ++i) pen.line({{-31 + float(i) * 6.2f, -3}, {-31 + float(i) * 6.2f, 6.5f}}, kInk, 1);
            for (const int i : {1, 2, 4, 5, 6, 8, 9}) pen.line({{-31 + float(i) * 6.2f, -3}, {-31 + float(i) * 6.2f, 2}}, kInk, 3.2f);
            break;
        case Hold::Drum:
            for (const float side : {-1.f, 1.f}) {
                const float x = side * 14.5f, w = side < 0 ? 14.f : 12.5f;
                pen.draw(poly({{x - w, -6}, {x + w, -6}, {x + w * 0.8f, 12}, {x - w * 0.8f, 12}}), inked(side < 0 ? rgb(0xe0533d) : rgb(0xf0913a), 0.2f));
                pen.line({{x - w * 0.88f, 5}, {x + w * 0.88f, 5}}, kGold, 2.6f);
                pen.draw(ellipse(x, -6, w, 4.6f), inked(rgb(0xfff3dc), 0.06f));
            }
            break;
        case Hold::Flute:
            pen.draw(limb({-10, -1}, {17, 0}, {44, 1}, 5.6f, 5.2f), inked(kSteel, 0.14f));
            for (int i = 0; i < 5; ++i) pen.draw(circle(13 + float(i) * 6, 0, 1.5f), flat(kInk));
            break;
        case Hold::Violin:
            pen.draw(limb({10, 0}, {22, 0}, {34, 0}, 4, 3.4f), inked(kInk, 0));
            pen.draw(blob({{-20, 0}, {-18, -10}, {-9, -11}, {-3, -6}, {5, -10}, {12, -7}, {14, 0}, {12, 7}, {5, 10}, {-3, 6}, {-9, 11}, {-18, 10}}), inked(rgb(0xb5622a), 0.2f));
            pen.line({{-12, 0}, {33, 0}}, rgb(0xf4f0e6), 1.3f);
            pen.line({{-1, -3}, {-1, 3}}, kInk, 1.8f);
            break;
        default:  // la trompette
            pen.draw(ellipse(10, 2, 10, 5.5f), line(shade(kGold, -0.25f), 3));
            pen.draw(limb({-9, 0}, {12, -1}, {30, -2}, 4.4f, 5), inked(kGold, 0.1f, 2));
            pen.draw(poly({{27, -4}, {41, -14}, {44, -2}, {42, 10}, {27, 1}}), inked(kGold, 0.2f));
            for (int i = 0; i < 3; ++i) pen.line({{6 + float(i) * 5, -2}, {6 + float(i) * 5, -8}}, shade(kGold, -0.35f), 2.6f);
            break;
    }
}

// Un archet, vers le haut et la droite depuis la main.
void bow(Pen& pen, Pt hand) {
    pen.line({{hand.x - 3, hand.y + 2}, {hand.x + 42, hand.y - 31.5f}}, kWood, 2.8f);
    pen.line({{hand.x, hand.y + 3}, {hand.x + 42, hand.y - 28}}, kPaper, 1.5f);
}

// `front` : devant les bras ; sinon juste derrière.
void held(Pen& pen, const Look& look, const Pose& pose, Pt shoulder, bool front) {
    const Pt r{shoulder.x + pose.hands[1].x, shoulder.y + pose.hands[1].y}, l{shoulder.x + pose.hands[0].x, shoulder.y + pose.hands[0].y};
    const Pt mid{(r.x + l.x) / 2, (r.y + l.y) / 2};
    const float size = std::max(0.05f, pose.grip);
    if (isProp(pose.hold)) {
        // Dessinés pour sa droite ; à sa gauche, c'est le même dessin dans un miroir.
        const float way = pose.mirror ? -1.f : 1.f;
        const Pose seen = pose.mirror ? mirrored(pose) : pose;
        const Pt at{shoulder.x * way, shoulder.y};
        return pen.at(0, 0, 0, way, 1, [&] { inHands(pen, seen, {at.x + seen.hands[1].x, at.y + seen.hands[1].y}, {at.x + seen.hands[0].x, at.y + seen.hands[0].y}, at, front); });
    }
    const auto hold = [&](Pt p, float rot, auto&& content) { pen.at(p.x, p.y, rot, size, size, content); };
    Item shared;
    if (pose.hold == Hold::Popcorn) shared = {key("popcorn"), kRed, kPaper};
    if (pose.hold == Hold::Gamepad) shared = {key("pad"), kDark, kPaper};
    if (pose.hold == Hold::Phone) shared = {key("phone"), rgb(0x8fdca6), kPaper};
    if (pose.hold == Hold::Wand) shared = {key("wand"), kGold, kPaper};
    if (pose.hold == Hold::Flower) shared = {key("flower"), rgb(0xff6f91), kGold};
    if (shared) {
        // Les mêmes que dans l'atelier. Le sac de maïs reste dans sa main gauche.
        Look other = look;
        Pose same = pose;
        other.hand = shared;
        same.hold = Hold::Own;
        if (pose.hold == Hold::Popcorn) same.hands[1] = same.hands[0];
        return held(pen, other, same, shoulder, front);
    }
    const auto book = [&](Color cover) {
        hold({mid.x, mid.y}, 0, [&] {
            pen.draw(poly({{-16, -13}, {0, -9}, {0, 6}, {-16, 2}}), inked(cover, 0.14f));
            pen.draw(poly({{16, -13}, {0, -9}, {0, 6}, {16, 2}}), inked(shade(cover, 0.18f), 0.1f));
        });
    };
    if (pose.hold != Hold::Own) {
        switch (pose.hold) {
            case Hold::Book: if (!front) book(rgb(0xe0574f)); break;
            case Hold::Pad:
                if (!front) hold(mid, 0, [&] {
                    pen.draw(roundRect(-17, -11, 34, 21, 3), inked(rgb(0xfff6df), 0.08f));
                    pen.line({{-11, 2}, {-6, -5}, {-1, 1}, {5, -6}, {11, 1}}, rgb(0x7a4dff), 2.2f);
                });
                break;
            case Hold::Pencil:
                if (front) hold(r, -0.5f, [&] { pen.draw(poly({{-2, -14}, {2, -14}, {2, 5}, {0, 10}, {-2, 5}}), inked(kGold, 0, 1.6f)); });
                break;
            case Hold::Mug:
                if (!front) hold(r, 0, [&] {
                    pen.draw(ellipse(8.5f, -5, 4, 4.5f), line(kInk, 2));
                    pen.draw(roundRect(-7, -13, 14, 16, 3), inked(rgb(0xff8a5c), 0.18f));
                    pen.draw(ellipse(0, -12.5f, 6, 1.8f), flat(rgb(0x5b3a29)));
                });
                break;
            case Hold::Cookie:
                if (front) hold(r, 0, [&] {
                    pen.draw(circle(0, -7, 8), inked(rgb(0xd99a55), 0.18f));
                    for (Pt p : Pts{{-3, -10}, {3, -8}, {-1, -4}, {4, -4}}) pen.draw(circle(p.x, p.y, 1.5f), flat(rgb(0x5b3a29)));
                });
                break;
            case Hold::Apple:
                if (front) hold(r, 0, [&] {
                    pen.draw(blob({{0, -14}, {6, -16}, {9, -9}, {5, -1}, {0, -2}, {-5, -1}, {-9, -9}, {-6, -16}}), inked(rgb(0xe5414b), 0.2f));
                    pen.line({{0, -14}, {2, -20}}, kWood, 2.4f);
                    pen.draw(blob({{2, -18}, {9, -22}, {8, -16}}), inked(rgb(0x5fbf5a), 0, 1.4f));
                });
                break;
            case Hold::Melon:
                if (front) hold(r, -0.15f, [&] {
                    pen.draw(blob({{-13, -12}, {13, -12}, {9, 0}, {0, 4}, {-9, 0}}), inked(rgb(0x3f9c55), 0));
                    pen.draw(blob({{-11, -13}, {11, -13}, {7, -3}, {0, 0}, {-7, -3}}), flat(rgb(0xff6b6b)));
                    for (Pt p : Pts{{-4, -9}, {3, -8}, {0, -4}}) pen.draw(ellipse(p.x, p.y, 1, 1.6f), flat(kInk));
                });
                break;
            case Hold::IceCream:
                if (front) hold(r, 0.1f, [&] {
                    pen.draw(poly({{-6, -8}, {6, -8}, {0, 8}}), inked(rgb(0xe3ab63), 0.14f));
                    pen.draw(circle(0, -14, 8), inked(rgb(0xffb3cf), 0.16f));
                    pen.draw(circle(1, -22, 2.4f), inked(kRed, 0, 1.4f));
                });
                break;
            case Hold::Candy:
                if (front) hold(r, 0.1f, [&] {
                    pen.line({{0, 7}, {0, -10}}, kInk, 5.4f);
                    pen.line({{0, 6}, {0, -10}}, kPaper, 2.6f);
                    pen.draw(circle(0, -16, 8.5f), inked(rgb(0xff6f91), 0.14f));
                    pen.line({{-4, -16}, {0, -20}, {4, -16}, {0, -12.5f}, {-1, -15.5f}}, kPaper, 2);
                });
                break;
            case Hold::Gem:
                if (front) hold(r, 0, [&] {
                    pen.draw(poly({{-7, -18}, {7, -18}, {11, -12}, {0, 0}, {-11, -12}}), inked(rgb(0x5fd3e8), 0.16f));
                    pen.line({{-10, -12}, {10, -12}}, kPaper, 1.6f);
                });
                break;
            case Hold::Flag:
                if (front) hold(r, 0, [&] {
                    pen.line({{0, 6}, {0, -28}}, kWood, 2.8f);
                    pen.draw(blob({{0, -28}, {12, -31}, {23, -27}, {23, -14}, {12, -17}, {0, -14}}), inked(kGold, 0.14f));
                    pen.draw(heart(12, -22, 4.4f), flat(rgb(0xff6f91)));
                });
                break;
            case Hold::Umbrella:
                if (!front) hold(r, 0, [&] {
                    pen.line({{0, 6}, {0, -56}}, kWood, 3);
                    pen.draw(blob({{-44, -48}, {-32, -68}, {0, -78}, {32, -68}, {44, -48}, {29, -53}, {15, -47}, {0, -53}, {-15, -47}, {-29, -53}}), inked(rgb(0xff6a5c), 0.2f));
                    for (float x : {-15.f, 15.f}) pen.line({{0, -77}, {x * 0.9f, -64}, {x, -48}}, shade(rgb(0xff6a5c), -0.3f), 1.8f);
                });
                break;
            case Hold::Battery:
                if (!front) hold(mid, 0, [&] {
                    pen.draw(roundRect(16, -8, 5, 9, 2), inked(kDark, 0, 1.8f));
                    pen.draw(roundRect(-18, -14, 35, 20, 4), inked(kPaper, 0.06f));
                    pen.draw(roundRect(-15, -11, 7, 14, 2), flat(kRed));
                });
                break;
            case Hold::Blower:
                if (front) hold(r, 0.5f, [&] {
                    pen.line({{0, 5}, {0, -7}}, rgb(0x7a4dff), 3);
                    pen.draw(circle(0, -12, 5), line(rgb(0x7a4dff), 2.6f));
                });
                break;
            case Hold::Laptop:
                // Vu de dos : on ne voit jamais ce qu'il écrit.
                if (front) hold({shoulder.x, shoulder.y + 21}, 0, [&] {
                    pen.draw(poly({{-17, 5}, {17, 5}, {19, 9}, {-19, 9}}), inked(kSteel, 0.1f, 2));
                    pen.draw(roundRect(-16, -13, 32, 19, 3), inked(rgb(0x8d97ab), 0.16f));
                    pen.draw(heart(0, -4, 3.6f), flat(rgb(0xff9aa8)));
                });
                break;
            case Hold::Guitar: case Hold::Piano: case Hold::Drum: case Hold::Flute: case Hold::Violin: case Hold::Trumpet: {
                if (front) break;
                constexpr struct { Pt at; float rot; } kPlaces[] = {{{-3, 20}, 0}, {{0, 25}, 0}, {{0, 25}, 0}, {{10, -10}, 0.06f}, {{22, -3}, -0.1f}, {{11, -9}, -0.08f}};
                const auto& place = kPlaces[int(pose.hold) - int(Hold::Guitar)];
                hold({shoulder.x + place.at.x, shoulder.y + place.at.y}, place.rot, [&] { instrument(pen, pose.hold); });
                if (pose.hold == Hold::Violin) pen.at(l.x, l.y, 0, size, size, [&] { bow(pen, {}); });
                break;
            }
            default: break;
        }
        return;
    }
    const Color main = look.hand.main, second = look.hand.second;
    const float lean = (pose.hands[1].x - 19) * 0.03f;
    switch (look.hand.kind) {
        case key("mic"):
            if (!front) hold(r, lean, [&] {
                pen.draw(limb({0, 3}, {2, -4}, {4, -12}, 4.6f, 5.4f), inked(kDark, 0));
                pen.draw(circle(5.5f, -17, 5.6f), inked(kSteel, 0.2f));
            });
            break;
        case key("guitar"):
            if (!front) hold({mid.x - 2, mid.y + 1}, 0, [&] {
                guitar(pen, main);
            });
            break;
        case key("violin"):
            if (!front) hold(r, 0, [&] {
                pen.draw(limb({1, -5}, {7, -19}, {12, -33}, 3.8f, 3.2f), inked(kInk, 0));
                pen.draw(blob({{-9, 12}, {-7, 3}, {-3, -1}, {-3, -8}, {6, -8}, {6, 0}, {10, 6}, {6, 15}, {-2, 17}}), inked(main, 0.2f));
                pen.line({{-2, 10}, {3, -10}}, rgb(0xf4f0e6), 1.2f);
            });
            break;
        case key("pad"):
            if (!front) hold(mid, 0, [&] {
                pen.draw(blob({{-15, -5}, {-7, -9}, {7, -9}, {15, -5}, {18, 7}, {10, 8}, {6, 2}, {-6, 2}, {-10, 8}, {-18, 7}}), inked(main, 0.2f));
                pen.line({{-10, -3}, {-5, -3}}, kPaper, 2.2f), pen.line({{-7.5f, -5.6f}, {-7.5f, -.4f}}, kPaper, 2.2f);
                pen.draw(circle(6, -5, 1.7f), flat(kRed)), pen.draw(circle(10, -2, 1.7f), flat(kGold));
            });
            break;
        case key("wand"):
            if (!front) hold(r, lean, [&] {
                pen.line({{0, 4}, {9, -19}}, kWood, 4);
                pen.draw(star(11, -25, 8.4f), inked(main, 0.16f, 2));
            });
            break;
        case key("popcorn"):
            if (!front) hold(mid, 0, [&] {
                for (Pt p : Pts{{-8, -13}, {-3, -17}, {4, -16}, {8, -12}}) pen.draw(circle(p.x, p.y, 4.6f), inked(rgb(0xfff3c9), 0, 1.6f));
                pen.draw(poly({{-12, -12}, {12, -12}, {8, 10}, {-8, 10}}), inked(kPaper, 0.1f));
                for (float x : {-8.f, 0.f, 8.f}) pen.line({{x, -10}, {x * 0.75f, 9}}, main, 3.2f);
            });
            break;
        case key("trophy"):
            if (!front) hold(r, 0, [&] {
                pen.draw(ellipse(2, -12, 11, 6.5f), line(shade(kGold, -0.2f), 2.8f));
                pen.draw(blob({{-6, -21}, {10, -21}, {9, -10}, {2, -3}, {-5, -10}}), inked(kGold, 0.2f));
                pen.draw(poly({{-1, -3}, {5, -3}, {9, 5}, {-5, 5}}), inked(shade(kGold, -0.16f), 0, 2));
            });
            break;
        case key("trumpet"):
            if (!front) hold(r, lean, [&] {
                pen.line({{-16, 4}, {4, -4}}, shade(kGold, -0.15f), 4.6f);
                pen.draw(poly({{2, -7}, {15, -17}, {21, -1}, {5, 0}}), inked(kGold, 0.2f));
            });
            break;
        case key("camera"):
            if (!front) hold(mid, 0, [&] {
                pen.draw(roundRect(-14, -12, 28, 18, 3), inked(main, 0.2f));
                pen.draw(circle(0, -3, 6.3f), inked(rgb(0x9fd4ff), 0.2f));
                pen.draw(circle(9.5f, -8.5f, 1.5f), flat(kRed));
            });
            break;
        case key("book"): if (!front) book(main); break;
        case key("brush"):
            if (!front) hold(r, lean, [&] {
                pen.line({{0, 5}, {7, -16}}, kWood, 3.8f);
                pen.draw(blob({{4, -15}, {11, -13}, {13, -25}, {8, -22}}), inked(main, 0, 2));
            });
            break;
        case key("lamp"):
            if (!front) hold(r, 0, [&] {
                pen.draw(poly({{9, -9}, {34, -20}, {38, 4}, {11, 0}}), {rgb(0xfff1a6, 0.75f), kNone});
                pen.draw(limb({-3, 2}, {3, -1}, {9, -4}, 6.4f, 8.6f), inked(kDark));
            });
            break;
        case key("sticks"):
            if (!front) {
                hold(r, 0, [&] { pen.line({{-2, 4}, {12, -20}}, rgb(0xc98d4f), 3.6f); });
                hold(l, 0, [&] { pen.line({{2, 4}, {-12, -20}}, rgb(0xc98d4f), 3.6f); });
            }
            break;
        case key("record"):
            if (!front) hold(mid, 0, [&] {
                pen.draw(circle(0, -2, 13), inked(kInk, 0));
                pen.draw(circle(0, -2, 8.5f), line(rgb(0x6b6877), 1));
                pen.draw(circle(0, -2, 4.4f), inked(main, 0, 1));
            });
            break;
        case key("ball"):
            if (pose.hip > -20 || std::fabs(pose.turn) < 0.3f) hold({pose.hip > -20 ? 34.f : 27.f, -9}, 0, [&] {
                if (front) return;
                pen.draw(circle(0, 0, 9.4f), inked(kPaper, 0.16f));
                pen.draw(star(0, 0, 4.4f, 5, 0.8f), {kInk, kInk, 1});
                for (int i = 0; i < 5; ++i) {
                    const float a = float(i) * 1.2566f - 1.57f;
                    pen.line({{std::cos(a) * 4.4f, std::sin(a) * 4.4f}, {std::cos(a) * 9, std::sin(a) * 9}}, kInk, 1.3f);
                }
            });
            break;
        case key("coffee"):
            if (!front) hold(r, 0, [&] {
                pen.draw(poly({{-6, -14}, {6, -14}, {4.6f, 4}, {-4.6f, 4}}), inked(kPaper, 0.14f));
                pen.draw(poly({{-5.6f, -9}, {5.6f, -9}, {5, -2}, {-5, -2}}), inked(main, 0, 1.3f));
                pen.draw(roundRect(-7, -17, 14, 4, 2), inked(kDark, 0, 1.6f));
            });
            break;
        case key("balloon"):
            if (!front) hold(r, 0, [&] {
                pen.draw(swung(curve({{0, 0}, {6, -20}, {20, -42}}), -pose.sway, -60), line(kInk, 1.4f));
                pen.draw(blob({{21, -78}, {36, -64}, {32, -49}, {21, -41}, {10, -49}, {6, -64}}), inked(main, 0.2f));
                pen.line({{13, -66}, {17, -72}}, kPaper, 2.6f);
            });
            break;
        case key("flower"):
            if (!front) hold(r, lean, [&] {
                pen.line({{0, 5}, {3, -7}, {1, -18}}, rgb(0x3f9c55), 3);
                for (int i = 0; i < 6; ++i) pen.draw(circle(1 + std::cos(float(i) * 1.047f) * 5.6f, -21 + std::sin(float(i) * 1.047f) * 5.6f, 3.8f), inked(main, 0, 1.5f));
                pen.draw(circle(1, -21, 3.4f), inked(second, 0, 1.4f));
            });
            break;
        case key("phone"):
            if (!front) hold(r, 0.12f, [&] {
                pen.draw(roundRect(-5.5f, -18, 11, 20, 2.6f), inked(kInk, 0));
                pen.draw(roundRect(-3.8f, -15.6f, 7.6f, 14, 1), flat(main));
            });
            break;
        case key("teddy"):
            if (!front) hold(r, 0.2f, [&] {
                for (float s : {-1.f, 1.f}) pen.draw(circle(s * 5.4f, -13, 3.4f), inked(main, 0, 1.6f));
                pen.draw(ellipse(0, 5, 7, 8), inked(main, 0.2f, 2));
                pen.draw(circle(0, -7, 7.6f), inked(main, 0.16f, 2));
                pen.draw(ellipse(0, -5, 3, 2.3f), flat(shade(main, 0.6f)));
                for (float s : {-1.f, 1.f}) pen.draw(circle(s * 2.8f, -9, 1), flat(kInk));
            });
            break;
        case key("shield"):
            if (front) hold(l, 0, [&] {
                pen.draw(blob({{0, -15}, {12, -11}, {11, 4}, {0, 15}, {-11, 4}, {-12, -11}}), inked(main, 0.2f));
                pen.draw(star(0, -1, 6), flat(second));
            });
            break;
        default: break;
    }
}

}  // namespace grib::parts
