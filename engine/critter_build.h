#pragma once
#include "critter.h"

// Ce qui change d'une espèce à l'autre, adulte et assise : l'origine est entre ses pattes, et il fait environ 48 unités de haut.
namespace grib {

struct Build {
    float sizes[kStages];
    float wide, tall;                // les rayons du tronc
    float cheeks, crown, chin, jaw;  // la tête : demi-largeur, sommet, menton, largeur du bas
    float neck;                      // à quelle hauteur est la tête
    float eyes;                      // la moitié de l'écart entre les yeux
    Pt stride;                       // où est la tête quand il marche
    float belly;                     // à quelle hauteur est le tronc quand il marche
    float top;                       // ce qui dépasse du crâne : oreilles, corne
    bool upright;                    // il marche sur deux pattes
    bool winged;                     // il vole dès qu'il a grandi
};
const Build& buildOf(Species species);

// L'habit : d'abord ce qui passe derrière le tronc, puis ce qui passe devant.
void drawPetBack(Pen& pen, int back, int tint, float ink, Pt at, Pt size, Pt neck, float walk, float sway, float time, bool front);

}  // namespace grib
