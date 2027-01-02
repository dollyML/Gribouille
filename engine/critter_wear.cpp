#include <algorithm>
#include <cmath>

#include "critter.h"
#include "missions.h"

// Ce qui colore et habille les animaux : pelages, chapeaux, lunettes, colliers et habits.
namespace grib {
namespace {

constexpr Color kGold = rgb(0xffc933), kRed = rgb(0xe5243b), kBlue = rgb(0x3f7de0), kPink = rgb(0xff9ec4);

constexpr Coat kNatural[kSpecies][4] = {
    {{rgb(0xf7a94f), rgb(0xfff0d6), rgb(0xd97b1f)}, {rgb(0xa9b1c2), rgb(0xf7f8fb), rgb(0x757f98)}, {rgb(0x565266), rgb(0xe9e6f2), rgb(0x3a3746)}, {rgb(0xfff3df), rgb(0xffffff), rgb(0xd0a06a)}},
    {{rgb(0xe3a96c), rgb(0xfff3e0), rgb(0x9a5c2c)}, {rgb(0xfff8ee), rgb(0xffffff), rgb(0xb5723b)}, {rgb(0x5f5869), rgb(0xf2d3ae), rgb(0x3d3846)}, {rgb(0xaab6c9), rgb(0xffffff), rgb(0x65728d)}},
    {{rgb(0xfdfaf5), rgb(0xffffff), rgb(0xffa9ba)}, {rgb(0xcba27c), rgb(0xfff1de), rgb(0x97693f)}, {rgb(0xb7bccb), rgb(0xffffff), rgb(0x858ca0)}, {rgb(0xf5dcb6), rgb(0xfff8ea), rgb(0xcfa068)}},
    {{rgb(0xeab56f), rgb(0xfff6e6), rgb(0xc4843a)}, {rgb(0xfdf8ef), rgb(0xffe3e3), rgb(0xe3b98a)}, {rgb(0xb4b9c6), rgb(0xffffff), rgb(0x858ca0)}, {rgb(0xa9744f), rgb(0xffe9cf), rgb(0x774c30)}},
    {{rgb(0xf58a3c), rgb(0xfffaf0), rgb(0x4d3a42)}, {rgb(0xf3f8ff), rgb(0xffffff), rgb(0xa8bcd8)}, {rgb(0x747a92), rgb(0xeef1f8), rgb(0x363a4e)}, {rgb(0xf3cf94), rgb(0xfffaf0), rgb(0xb98449)}},
    {{rgb(0xfffdf8), rgb(0xffffff), rgb(0x3b3745)}, {rgb(0xdd7040), rgb(0xfff0dc), rgb(0x5d2f27)}, {rgb(0xf9ead5), rgb(0xffffff), rgb(0x8d5f41)}, {rgb(0xf4f9ff), rgb(0xffffff), rgb(0x5474b4)}},
    {{rgb(0x454d70), rgb(0xffffff), rgb(0x31374f)}, {rgb(0x6fa8e8), rgb(0xffffff), rgb(0x477fc2)}, {rgb(0xaeb6c6), rgb(0xffffff), rgb(0x5a6078)}, {rgb(0x5fc0b4), rgb(0xffffff), rgb(0x378f85)}},
    {{rgb(0xbd8e66), rgb(0xffecd0), rgb(0x835d40)}, {rgb(0xfbfaff), rgb(0xffffff), rgb(0xb9c0d6)}, {rgb(0x959cb3), rgb(0xebeff7), rgb(0x616880)}, {rgb(0x7a69c0), rgb(0xe6dfff), rgb(0x4f4391)}},
    {{rgb(0xa5dc83), rgb(0xfff6c9), rgb(0xb07a48)}, {rgb(0x93dbcb), rgb(0xf4fff7), rgb(0x3f8f8a)}, {rgb(0xf3d98f), rgb(0xfffbe6), rgb(0x86603f)}, {rgb(0xaccbf7), rgb(0xffffff), rgb(0x6075c6)}},
    {{rgb(0xffc4d1), rgb(0xffecf0), rgb(0xf2688d)}, {rgb(0xdccbff), rgb(0xf6f0ff), rgb(0x9f76f2)}, {rgb(0xffe5a0), rgb(0xfff9e2), rgb(0xf0a345)}, {rgb(0x848aa2), rgb(0xd2d6e5), rgb(0x515770)}},
    {{rgb(0xfffdfb), rgb(0xffe9f0), rgb(0xff8fbd)}, {rgb(0xffd3e2), rgb(0xfff4f8), rgb(0xa98bf0)}, {rgb(0xd2e8ff), rgb(0xf6fbff), rgb(0x5fabf2)}, {rgb(0x625c78), rgb(0xdcd6ef), rgb(0x86dccb)}},
    {{rgb(0x7fd3a0), rgb(0xfff2b8), rgb(0x4a9e70)}, {rgb(0xb49cf5), rgb(0xffe3f1), rgb(0x7d63cf)}, {rgb(0xf5826f), rgb(0xffe7b0), rgb(0xc9503d)}, {rgb(0x82c6f7), rgb(0xf3fbff), rgb(0x4a8fd0)}},
};
// Les mêmes pour tout le monde : rose, ciel, menthe, lilas, soleil, puis les trois de l'album.
constexpr Coat kFancy[] = {
    {rgb(0xffa3c7), rgb(0xffe8f1), rgb(0xe8558f)}, {rgb(0x93d2ff), rgb(0xecf8ff), rgb(0x3f8fd8)}, {rgb(0x93e5c0), rgb(0xeefff7), rgb(0x3aa87c)},
    {rgb(0xc8adff), rgb(0xf5eeff), rgb(0x7f5bd9)}, {rgb(0xffdb5c), rgb(0xfff8d6), rgb(0xe89a1a)},
    {rgb(0xffb3c4), rgb(0xffffff), rgb(0x8f7be8)}, {rgb(0x453b82), rgb(0x8f7fe0), rgb(0x2a2358)}, {rgb(0xf9c846), rgb(0xfff3bd), rgb(0xcb8f14)},
    {rgb(0xf0526a), rgb(0xfff3df), rgb(0xa92a44)},
};

constexpr const char* kSpeciesNames[kSpecies][2] = {{"Chat", "Cat"}, {"Chien", "Dog"}, {"Lapin", "Bunny"}, {"Hamster", "Hamster"}, {"Renard", "Fox"}, {"Panda", "Panda"},
    {"Pingouin", "Penguin"}, {"Hibou", "Owl"}, {"Tortue", "Turtle"}, {"Axolotl", "Axolotl"}, {"Licorne", "Unicorn"}, {"Dragon", "Dragon"}};

constexpr const char* kCoatNames[][2] = {{"Au naturel", "Natural"}, {"Au naturel", "Natural"}, {"Au naturel", "Natural"}, {"Au naturel", "Natural"}, {"Rose", "Pink"}, {"Ciel", "Sky"}, {"Menthe", "Mint"},
    {"Lilas", "Lilac"}, {"Soleil", "Sunny"}, {"Arc-en-ciel", "Rainbow"}, {"Galaxie", "Galaxy"}, {"Doré", "Golden"}, {"Papier cadeau", "Gift wrap"}};
constexpr const char* kPatternNames[][2] = {{"Uni", "Plain"}, {"Rayures", "Stripes"}, {"Taches", "Patches"}, {"Pois", "Dots"}, {"Tache sur l’œil", "Eye patch"}, {"Chaussettes", "Socks"},
    {"Cœur", "Heart"}, {"Étoiles", "Stars"}};
constexpr const char* kHatNames[][2] = {{"Rien", "None"}, {"Nœud", "Bow"}, {"Fleur", "Flower"}, {"Petite pousse", "Little sprout"}, {"Bonnet", "Beanie"}, {"Casquette", "Cap"}, {"Béret", "Beret"},
    {"Chapeau de fête", "Party hat"}, {"Haut-de-forme", "Top hat"}, {"Chapeau pointu", "Pointy hat"}, {"Casque audio", "Headphones"}, {"Couronne", "Crown"}};
constexpr const char* kGlassesNames[][2] = {{"Rien", "None"}, {"Rondes", "Round"}, {"Soleil", "Shades"}, {"Cœurs", "Hearts"}, {"Étoiles", "Stars"}, {"Masque de héros", "Hero mask"}, {"Monocle", "Monocle"},
    {"Cache-œil", "Eye patch"}};
constexpr const char* kNeckNames[][2] = {{"Rien", "None"}, {"Grelot", "Bell"}, {"Nœud papillon", "Bow tie"}, {"Bandana", "Bandana"}, {"Écharpe", "Scarf"}, {"Fleurs", "Flowers"}, {"Médaille", "Medal"},
    {"Perles", "Pearls"}};
constexpr const char* kBackNames[][2] = {{"Rien", "None"}, {"Pull", "Jumper"}, {"Marinière", "Sailor top"}, {"Cape", "Cape"}, {"Sac à dos", "Backpack"}, {"Tutu", "Tutu"}, {"Bouée", "Swim ring"},
    {"Ailes", "Wings"}};
static_assert(std::size(kCoatNames) == kChoices[0] && std::size(kPatternNames) == kChoices[1] && std::size(kHatNames) == kChoices[2]);
static_assert(std::size(kGlassesNames) == kChoices[3] && std::size(kNeckNames) == kChoices[4] && std::size(kBackNames) == kChoices[5]);
static_assert(std::size(kFancy) + 4 == kChoices[0]);

Color choose(int tint, Color own) { return tint ? tintOf(tint) : own; }

void flower(Pen& pen, float x, float y, float r, Color petals, float ink) {
    for (int i = 0; i < 5; ++i) {
        const float a = float(i) * 1.2566f - 1.57f;
        pen.draw(circle(x + std::cos(a) * r, y + std::sin(a) * r, r * 0.78f), inked(petals, 0, ink));
    }
    pen.draw(circle(x, y, r * 0.62f), inked(kGold, 0, ink * 0.8f));
}

}  // namespace

Dress natural(Species species) {
    Dress d;
    if (species == Species::Cat) d.what[int(Slot::Pattern)] = 1;
    if (species == Species::Dog) d.what[int(Slot::Pattern)] = 4;
    return d;
}

Color tintOf(int tint) {
    constexpr Color kColors[kTints] = {kPaper, kRed, rgb(0xff8a3d), kGold, rgb(0x49ad62), rgb(0x45b9e6), rgb(0x3f6fe0), rgb(0x9162e4), rgb(0xff7fb4), rgb(0x3a3746)};
    return kColors[std::clamp(tint, 0, kTints - 1)];
}

Coat coatOf(Species species, int coat) {
    if (species == Species::None) return kFancy[0];
    return coat < 4 ? kNatural[int(species) - 1][std::max(coat, 0)] : kFancy[std::min<std::size_t>(std::size_t(coat) - 4, std::size(kFancy) - 1)];
}

const char* speciesName(Species species, bool french) { return species == Species::None ? "" : kSpeciesNames[int(species) - 1][french ? 0 : 1]; }

const char* choiceName(Slot slot, int what, bool french) {
    const char* const(*const kNames[kSlots])[2] = {kCoatNames, kPatternNames, kHatNames, kGlassesNames, kNeckNames, kBackNames};
    return kNames[int(slot)][std::clamp(what, 0, kChoices[int(slot)] - 1)][french ? 0 : 1];
}

int starsFor(Slot slot, int what) {
    if (slot == Slot::Coat && what == kWrapped) return 1 << 24;  // il ne s'achète pas avec des étoiles : il se reçoit
    for (int i = 0; i < kRewards; ++i)
        if (const Reward& one = reward(i); one.prize == Prize::Dress && one.what == int(slot) * 100 + what) return one.stars;
    return 0;
}

Dress surprising(std::uint32_t& state, int stars) {
    Dress dress;
    for (int i = 0; i < kSlots; ++i) {
        const Slot slot = Slot(i);
        // Jamais tout à la fois : un ou deux accessoires, pour qu'on voie encore l'animal.
        const bool bare = slot != Slot::Coat && roll(state) > (slot == Slot::Pattern || slot == Slot::Hat ? 0.6f : 0.35f);
        int what = bare ? 0 : int(roll(state) * float(kChoices[i]));
        while (starsFor(slot, what) > stars) what = int(roll(state) * float(kChoices[i]));
        dress.what[i] = std::uint8_t(what), dress.tint[i] = std::uint8_t(roll(state) < 0.5f ? 0 : int(roll(state) * kTints));
    }
    return dress;
}

// Dans le repère de la tête : le crâne va de -14 en haut à 13 en bas.
void drawPetHat(Pen& pen, int hat, int tint, float ink, float look, float sway, float time) {
    const auto fill = [&](Color color, float shadow = 0.16f) { return inked(color, shadow, ink); };
    const float x = look * 0.4f;
    switch (hat) {
        case 1: {
            const Color c = choose(tint, kRed);
            pen.at(9 + x, -13.5f, 0.28f, 1, 1, [&] {
                for (const float s : {-1.f, 1.f}) pen.draw(blob({{0, 0}, {s * 9, -6.5f}, {s * 11, 1}, {s * 8, 6.5f}}), fill(c));
                pen.draw(circle(0, 0, 3), fill(shade(c, -0.15f), 0));
            });
            break;
        }
        case 2: flower(pen, 10 + x, -11.5f, 4.2f, choose(tint, kPink), ink); break;
        case 3: {
            const Color c = choose(tint, rgb(0x74cc6c));
            const float lean = sway * 2 + std::sin(time * 2) * 0.8f;
            pen.line({{x, -12}, {x + lean * 0.4f, -17}, {x + lean, -21}}, shade(c, -0.25f), ink * 1.7f);
            pen.at(x + lean, -21, lean * 0.06f, 1, 1, [&] {
                for (const float s : {-1.f, 1.f}) pen.draw(blob({{0, 0}, {s * 5, -7}, {s * 12, -7.5f}, {s * 9, -1}}), fill(c));
            });
            break;
        }
        case 4: {
            const Color c = choose(tint, kBlue);
            pen.draw(blob({{-13.5f, -7}, {-12, -18}, {0, -23.5f}, {12, -18}, {13.5f, -7}, {0, -10}}), fill(c));
            for (const float l : {-5.f, 0.f, 5.f}) pen.line({{x + l, -21}, {x + l * 1.15f, -13}}, shade(c, -0.22f), ink * 0.7f);
            pen.draw(blob({{-14.5f, -5.5f}, {-14, -10.5f}, {0, -13.5f}, {14, -10.5f}, {14.5f, -5.5f}, {0, -8.5f}}), fill(mix(c, kPaper, 0.35f), 0.1f));
            pen.draw(circle(x * 0.5f, -25, 4), fill(kPaper, 0.1f));
            break;
        }
        case 5: {
            const Color c = choose(tint, kRed);
            pen.draw(blob({{-13.5f, -7.5f}, {-12, -18}, {0, -22.5f}, {12, -18}, {13.5f, -7.5f}, {0, -10.5f}}), fill(c));
            pen.line({{x, -22}, {x + 1, -11}}, shade(c, -0.22f), ink * 0.7f);
            pen.draw(blob({{2 + x, -11.5f}, {13 + x, -12.5f}, {23 + x, -8.5f}, {20 + x, -5.5f}, {9 + x, -7.5f}}), fill(shade(c, -0.18f), 0.1f));
            break;
        }
        case 6: {
            const Color c = choose(tint, rgb(0xb5304a));
            pen.line({{-2 + x, -19}, {-3 + x, -24}}, kInk, ink * 1.5f);
            pen.draw(blob({{-14, -9}, {-18.5f, -15}, {-9, -21}, {8, -20}, {15, -13}, {13, -8.5f}, {0, -11}}), fill(c));
            break;
        }
        case 7: {
            const Color c = choose(tint, kGold);
            const Path cone = poly({{-9 + x, -10.5f}, {1 + x, -33}, {9.5f + x, -10.5f}});
            pen.draw(cone, fill(c));
            pen.inside(cone, [&] {
                for (const float y : {-25.f, -18.f, -11.f}) pen.line({{-12 + x, y + 2}, {12 + x, y - 3}}, tint == 3 || !tint ? kPink : kPaper, 2.6f);
            });
            pen.draw(cone, line(kInk, ink));
            pen.draw(star(1 + x, -34, 5, 5, 0.5f), fill(kPaper, 0));
            break;
        }
        case 8: {
            const Color c = choose(tint, rgb(0x3a3746));
            pen.draw(poly({{-9 + x, -12}, {-10 + x, -29}, {10 + x, -29}, {9 + x, -12}}), fill(c));
            pen.draw(poly({{-9 + x, -12}, {-9.3f + x, -17}, {9.3f + x, -17}, {9 + x, -12}}), fill(tint == 1 ? kGold : kRed, 0));
            pen.draw(ellipse(x, -11.5f, 15.5f, 3), fill(c, 0.1f));
            break;
        }
        case 9: {
            const Color c = choose(tint, rgb(0x6b4fd0));
            pen.draw(blob({{-9.5f + x, -11}, {-5 + x, -22}, {2 + x, -32}, {10 + x + sway, -34}, {7 + x, -25}, {9.5f + x, -11}}), fill(c));
            pen.draw(poly({{-9.5f + x, -12}, {-8.3f + x, -16}, {8.3f + x, -16}, {9.5f + x, -12}}), fill(kGold, 0));
            pen.draw(ellipse(x, -11, 17.5f, 3.4f), fill(c, 0.1f));
            break;
        }
        case 10: {
            const Color c = choose(tint, rgb(0x45b9e6));
            pen.draw(curve({{-17, -3}, {-13, -15.5f}, {0, -20}, {13, -15.5f}, {17, -3}}), line(kInk, 3.4f + ink));
            pen.draw(curve({{-17, -3}, {-13, -15.5f}, {0, -20}, {13, -15.5f}, {17, -3}}), line(c, 3.2f - ink * 0.4f));
            for (const float s : {-1.f, 1.f}) pen.draw(ellipse(s * 17.5f + x, 0, 4.6f, 6.8f), fill(c));
            break;
        }
        case 11: {
            pen.draw(poly({{-11 + x, -10.5f}, {-13.5f + x, -23.5f}, {-6 + x, -17}, {x, -26.5f}, {6 + x, -17}, {13.5f + x, -23.5f}, {11 + x, -10.5f}}), fill(kGold));
            const Color gem = choose(tint, kRed);
            for (const Pt p : {Pt{-13.5f, -24}, Pt{0, -27}, Pt{13.5f, -24}}) pen.draw(circle(p.x + x, p.y, 2.5f), fill(gem, 0));
            pen.draw(ellipse(x, -14, 2.2f, 2.4f), fill(gem, 0));
            break;
        }
        default: break;
    }
}

// `eyes` : la moitié de l'écart entre les yeux.
void drawPetGlasses(Pen& pen, int glasses, int tint, float ink, float look, float eyes) {
    const auto both = [&](auto&& lens, const Style& style) {
        for (const float s : {-1.f, 1.f}) pen.draw(lens(look + s * eyes), style);
    };
    const auto bridge = [&](Color c) { pen.line({{look - eyes + 4.5f, -1.5f}, {look, -2.6f}, {look + eyes - 4.5f, -1.5f}}, c, ink * 1.2f); };
    switch (glasses) {
        case 1: {
            const Color c = choose(tint, rgb(0xa8602c));
            bridge(c), both([](float x) { return circle(x, -0.5f, 6); }, {rgb(0xffffff, 0.12f), c, ink * 1.25f});
            break;
        }
        case 2: {
            const Color c = choose(tint, rgb(0x2c2a35));
            bridge(kInk), both([](float x) { return blob({{x - 6, -4.5f}, {x, -5.5f}, {x + 6, -4.5f}, {x + 5, 3}, {x, 4.8f}, {x - 5, 3}}); }, inked(c, 0, ink));
            for (const float s : {-1.f, 1.f}) pen.line({{look + s * eyes - 3, -2.8f}, {look + s * eyes - 0.5f, -3.4f}}, rgb(0xffffff, 0.85f), ink * 0.8f);
            break;
        }
        case 3: bridge(kInk), both([](float x) { return heart(x, 0.8f, 7.2f); }, inked(choose(tint, rgb(0xff6f91)), 0, ink)); break;
        case 4: bridge(kInk), both([](float x) { return star(x, -0.5f, 7.6f, 5, 0.55f); }, inked(choose(tint, kGold), 0, ink)); break;
        case 5: {  // sous les yeux : ils se dessinent par-dessus
            const Color c = choose(tint, kRed);
            pen.draw(blob({{look - 18, -3}, {look - 11, -8}, {look, -5}, {look + 11, -8}, {look + 18, -3}, {look + 11, 6}, {look, 2.4f}, {look - 11, 6}}), inked(c, 0, ink));
            break;
        }
        case 6: {
            const Color c = choose(tint, rgb(0xd9a21b));
            pen.draw(circle(look + eyes, -0.5f, 6.4f), {rgb(0xffffff, 0.12f), c, ink * 1.3f});
            pen.draw(curve({{look + eyes + 5, 3.5f}, {look + eyes + 7, 9}, {look + eyes + 3, 15}}), line(c, ink * 0.7f));
            break;
        }
        case 7: {
            const Color c = choose(tint, rgb(0x2c2a35));
            pen.line({{-16, -6}, {look + eyes, -3}, {17, 3}}, c, ink * 1.2f);
            pen.draw(blob({{look + eyes - 5.6f, -4.5f}, {look + eyes + 5.6f, -4.5f}, {look + eyes + 4.5f, 3}, {look + eyes, 5}, {look + eyes - 4.5f, 3}}), inked(c, 0, ink));
            break;
        }
        default: break;
    }
}

// Autour du cou : l'origine est sous le menton.
void drawPetNeck(Pen& pen, int neck, int tint, float ink, float sway) {
    const auto fill = [&](Color color, float shadow = 0.12f) { return inked(color, shadow, ink); };
    const auto band = [&](Color color, float width) {
        const Path path = curve({{-10.5f, -2.5f}, {-5, 1}, {0, 2}, {5, 1}, {10.5f, -2.5f}});
        pen.draw(path, line(kInk, width + ink * 1.6f)), pen.draw(path, line(color, width));
    };
    switch (neck) {
        case 1: band(choose(tint, kRed), 2.6f), pen.draw(circle(sway * 1.5f, 5.5f, 3.6f), fill(kGold)), pen.line({{sway * 1.5f - 1.6f, 6.2f}, {sway * 1.5f + 1.6f, 6.2f}}, kInk, ink * 0.7f); break;
        case 2: {
            const Color c = choose(tint, kBlue);
            for (const float s : {-1.f, 1.f}) pen.draw(blob({{0, 2}, {s * 8.5f, -3}, {s * 9.5f, 3}, {s * 8.5f, 7.5f}}), fill(c));
            pen.draw(circle(0, 2.2f, 2.5f), fill(shade(c, -0.18f), 0));
            break;
        }
        case 3: {
            const Color c = choose(tint, kRed);
            pen.draw(blob({{-11.5f, -3}, {0, 1}, {11.5f, -3}, {7, 4}, {sway, 12}, {-7, 4}}), fill(c));
            for (const Pt p : {Pt{-4.5f, 2.6f}, Pt{4.5f, 2.6f}, Pt{0, 6.6f}}) pen.draw(circle(p.x, p.y, 1.1f), flat(kPaper));
            break;
        }
        case 4: {
            const Color c = choose(tint, rgb(0x49ad62));
            pen.draw(limb({5, 2}, {7 + sway, 8}, {7.5f + sway * 4, 15}, 6, 6.5f), fill(c));
            pen.line({{5 + sway * 3.4f, 12}, {10.5f + sway * 3.4f, 11.4f}}, kPaper, ink * 1.1f);
            band(c, 4.6f);
            for (const float x : {-6.f, 0.f}) pen.line({{x - 0.6f, -1 + std::fabs(x) * -0.05f}, {x + 0.6f, 3.6f - std::fabs(x) * 0.28f}}, kPaper, ink);
            break;
        }
        case 5:
            for (int i = 0; i < 5; ++i) {
                const float x = float(i - 2) * 5.2f;
                flower(pen, x, 2.5f - x * x * 0.045f, 2.3f, i % 2 ? kPaper : choose(tint, kPink), ink * 0.7f);
            }
            break;
        case 6:
            pen.draw(poly({{-7, -3}, {-3.5f, -3}, {1.5f, 5}, {-1.5f, 5}}), fill(choose(tint, kBlue), 0)), pen.draw(poly({{7, -3}, {3.5f, -3}, {-1.5f, 5}, {1.5f, 5}}), fill(choose(tint, kBlue), 0));
            pen.draw(circle(sway, 8, 4.6f), fill(kGold)), pen.draw(star(sway, 8, 2.7f), flat(kPaper));
            break;
        case 7:
            for (int i = 0; i < 7; ++i) {
                const float x = float(i - 3) * 3.5f;
                pen.draw(circle(x, 2.4f - x * x * 0.045f, 2.2f), fill(choose(tint, kPaper), 0.1f));
            }
            break;
        default: break;
    }
}

}  // namespace grib
