#pragma once
#include "look.h"
#include "pen.h"
#include "pose.h"

namespace grib {

// Ce qu'il ajoute à sa tenue. Un vêtement du jour (`spare`) ne cache jamais ce qu'on lui a choisi ; un cadeau qu'on lui met, oui.
struct Wear {
    Item hat, glasses, neck, top, back;
    bool any() const { return hat || glasses || neck || top || back; }
};
inline constexpr Item Wear::*kWorn[] = {&Wear::hat, &Wear::glasses, &Wear::neck, &Wear::top, &Wear::back};
Look dressed(const Look& look, const Wear& wear);

// La case de dessin, en unités : l'origine de la pose est à `kGround` du haut, au milieu.
inline constexpr float kCellWidth = 190, kCellHeight = 200, kGround = 168;
// Taille normale à l'écran : pixels par unité.
inline constexpr float kUnit = 0.62f;
// Ce qu'il lui faut de chaque côté pour danser, même avec son casque.
inline constexpr float kDanceRoom = 71;

// `time` en secondes, pour ce qui bouge tout seul (cœurs, notes, tremblement du trait).
void drawFigure(Pen& pen, const Look& look, const Pose& pose, float time);
// Place les mains autour de son objet à lui, quand il est au repos.
void carry(Pose& pose, const Look& look);
// Seulement la tête, pour l'icône et les vignettes de l'atelier.
void drawHeadOnly(Pen& pen, const Look& look, const Pose& pose);
// Un objet seul (collation, livre, ballon…), tenu à l'origine : pour les boutons du menu.
void drawThing(Pen& pen, Hold thing);

namespace parts {  // entre head.cpp, clothes.cpp et figure.cpp

// Décale le milieu d'une forme vers le côté où il regarde ; les bords ne bougent pas.
Path turned(Path path, float turn, float radius, float push);
// Fait pencher ce qui pend sous `from`.
Path swung(Path path, float sway, float from);

void headBack(Pen& pen, const Look& look, const Pose& pose);
void head(Pen& pen, const Look& look, const Pose& pose);

void back(Pen& pen, const Look& look, const Pose& pose, Pt shoulder);
void legs(Pen& pen, const Look& look, const Pose& pose);
void torso(Pen& pen, const Look& look, const Pose& pose, Pt shoulder);
void skirt(Pen& pen, const Look& look, const Pose& pose);
void neck(Pen& pen, const Look& look, const Pose& pose, Pt shoulder);
void arm(Pen& pen, const Look& look, const Pose& pose, Pt shoulder, int side);
void held(Pen& pen, const Look& look, const Pose& pose, Pt shoulder, bool front);
void instrument(Pen& pen, Hold what);
// Les objets de ses petites habitudes (props.cpp) : ceux qu'il a dans les mains, et ceux qui vivent autour de lui.
void inHands(Pen& pen, const Pose& pose, Pt right, Pt left, Pt shoulder, bool front);
void around(Pen& pen, const Pose& pose, float time, Pt head);
void tail(Pen& pen, const Look& look, const Pose& pose);

}  // namespace parts
}  // namespace grib
