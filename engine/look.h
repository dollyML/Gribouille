#pragma once
#include <string>
#include <string_view>

#include "raster.h"

// À quoi ressemble un compagnon. Une ligne de texte suffit, la même sur le site, dans l'adresse de la page
// et dans le fichier : « skin=fbdcc4;hair=spiky,3f3566;hat=band,e5243b ».
namespace grib {

// Le nom d'un style devient un nombre à la compilation, pour choisir vite quoi dessiner.
constexpr std::uint32_t key(std::string_view text) {
    std::uint32_t h = 2166136261u;
    for (char c : text) h = (h ^ std::uint8_t(c)) * 16777619u;
    return h;
}

struct Item {
    std::uint32_t kind = 0;  // 0 : rien
    Color main = kDefaultMain, second = kDefaultSecond;
    bool spare = false;  // seulement s'il n'a rien choisi à cet endroit
    explicit operator bool() const { return kind != 0; }
    bool is(std::string_view name) const { return kind == key(name); }
    bool operator==(const Item&) const = default;

    static constexpr Color kDefaultMain = rgb(0x4d6fa8), kDefaultSecond = rgb(0xffffff);
};

struct Look {
    Color skin = rgb(0xf3c9a5);
    Item body;    // vide : humain ; sinon cat, dog… robot, ghost
    Item face;    // forme du visage
    Item eyes;    // main : couleur de l'iris
    Item brows;
    Item mouth;
    Item hair;
    Item beard;
    Item hat;
    Item glasses;
    Item mark[3];  // taches de rousseur, pansement, étoile…
    Item ears;     // boucles d'oreilles
    Item top;
    Item bottom;
    Item shoes;
    Item neck;
    Item back;
    Item hand;
    Item pattern;  // motif du maillot
    int number = 10;
    bool gloves = false;

    // La tête découpée dans une photo, et la place des yeux (de 0 à 1).
    bool photo = false;
    Picture picture;
    Pt photoEyes[2];
    int photoEyeCount = 0;

    bool human() const { return !body && !photo; }
    bool animal() const { return body && !body.is("robot") && !body.is("ghost"); }
    bool marked(std::string_view name) const {
        for (const Item& m : mark)
            if (m.is(name)) return true;
        return false;
    }

    // Une clé ou un style inconnus viennent d'un site plus récent : on les ignore.
    static Look parse(std::string_view text);
};

}  // namespace grib
