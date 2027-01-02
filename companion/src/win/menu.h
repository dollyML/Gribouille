#pragma once
#include <windows.h>

#include <functional>
#include <string>
#include <vector>

#include "../../../engine/figure.h"
#include "../core/placement.h"
#include "paper.h"

// Le contenu d'une bulle : une liste de lignes, de haut en bas. Plusieurs petits éléments partagent une ligne.
struct Entry {
    // Tile : un gros dessin, un mot dessous ; Cell : un dessin seul ; Dot : une couleur ; Picture : une grande image ; Bar : un mot, une valeur, et une barre.
    enum class Kind { Title, Text, Tile, Button, Check, Field, Hearts, Cell, Dot, Picture, Bar };
    // Petits dessins des boutons. Les objets viennent du moteur (grib::Hold).
    enum class Icon { None, Heart, Star, Drop, Bolt, Moon, Sun, Gear, Plus, Wave, Back, Lock, Blanket, Gift, Hand, Loop, Note, Dots, Window, Clock, Bubbles, Pair, Thing };

    Kind kind = Kind::Text;
    std::wstring text;
    std::function<void()> action;  // vide : on ne peut pas cliquer
    std::function<void()> drag;    // la souris l'emporte ailleurs
    int share = 1;                 // 2 : la moitié de la largeur, 3 : le tiers
    bool on = false;               // case cochée, choix en cours
    bool locked = false;           // on le voit, mais il reste à gagner
    float value = 0;               // cœurs pleins, de 0 à 5
    Icon icon = Icon::None;
    grib::Hold thing = grib::Hold::Nothing;
    std::function<void(grib::Pen&)> art;  // un dessin à part, dans un carré de 24 sur 24 autour de l'origine
    grib::Color fill = grib::kPaper;
    bool clickable() const { return bool(action); }
};

struct Sheet {
    std::vector<Entry> items;
    int width = 0;         // en pixels logiques ; 0 : juste ce qu'il faut pour le texte
    bool isSpeech = false;  // il parle : la souris passe au travers
    bool yields = false;    // un voisin parle déjà au même endroit ? Celui-ci se tait
};

// Une feuille mise en page et prête à dessiner, en pixels de l'écran.
class Layout {
public:
    Layout() = default;
    Layout(Sheet sheet, Letters& letters, int dpi);

    int width() const { return width_; }    // la bulle sans sa pointe
    int height() const { return height_; }
    int tail() const;                       // la longueur de la pointe
    const Sheet& sheet() const { return sheet_; }
    int at(POINT point, core::Side side) const;  // l'élément cliquable sous la souris, ou -1
    int next(int from, int step) const;    // le suivant au clavier
    const Entry& item(int index) const { return sheet_.items[std::size_t(index)]; }

    // `side` : de quel côté de lui est la bulle. `tail` : où est sa pointe, le long de ce bord. `typed` : ce qui est écrit dans le champ.
    void paint(Canvas& canvas, Letters& letters, int hot, core::Side side, int tail, const std::wstring& typed) const;

private:
    int px(float logical) const { return int(logical * float(dpi_) / 96 + 0.5f); }
    int shift(core::Side side) const { return side == core::Side::Right ? tail() : 0; }  // sa pointe est à gauche

    Sheet sheet_;
    std::vector<RECT> boxes_;
    int width_ = 0, height_ = 0, dpi_ = 96;
};
