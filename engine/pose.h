#pragma once
#include <cmath>

#include "raster.h"

// Une pose complète. Tout est nombre : on passe d'une pose à l'autre sans à-coup (voir follow).
namespace grib {

enum class Mouth : std::uint8_t { Smile, Happy, Flat, Grump, Oh, Sleep, Yawn, Sad, Chew, Wavy, Tongue };

// Ce qui flotte autour de lui. Chaque valeur est une intensité de 0 à 1.
enum Fx : int {
    FxHearts, FxZzz, FxAnger, FxSurprise, FxNotes, FxSweat, FxTears, FxDizzy, FxBreath, FxSparkle, FxCloud, FxQuestion,
    FxBolt, FxCrumbs, FxDust, FxSnow, FxRain, FxBubbles, FxPuff, FxCount
};

// Ce qu'il tient pour un moment, à la place de son objet à lui.
enum class Hold : std::uint8_t { Own, Nothing, Book, Pencil, Ball, Juggle, Mug, Cookie, Apple, Melon, IceCream, Candy, Flag, Gem, Umbrella, Battery, Pad,
    Guitar, Piano, Drum, Flute, Violin, Trumpet,  // dans l'ordre de Instrument
    Laptop, Popcorn, Gamepad, Phone, Wand, Flower, Blower,
    // Ceux de ses petites habitudes, dessinés dans props.cpp.
    Cell, Feed, Chat, Selfie, Console, File, Comb, Toothbrush, Mirror, Cloth, Cube, Knitting, Plane, Yoyo, Cards, Tissue, Gum, Noodles, Cocoa,
    Stars, Can, Diary, Fly, Broom, Wish, Saucer, Egg, Parcel, Loupe,
    DuoBall, Sign, Chess, Clap, Whisper, Biscuit, BigUmbrella };  // à deux
inline bool isProp(Hold hold) { return hold >= Hold::Cell; }
inline bool isInstrument(Hold hold) { return hold >= Hold::Guitar && hold <= Hold::Trumpet; }

struct Pose {
    // Origine : le point du sol, ou du bord, où il est posé. y vers le bas.
    float x = 0, y = 0;
    float squash = 1;  // écrasement, à volume constant
    float lean = 0;    // rotation de tout le corps autour des pieds
    float turn = 0;    // de -1 (vers la gauche) à 1 : il tourne la tête et le corps
    float hip = -36;   // hauteur des hanches : debout -36, assis au bord -5
    float torso = 1;   // longueur du buste
    Pt hands[2] = {{-19, 23}, {19, 23}};  // depuis le milieu des épaules
    Pt feet[2] = {{-8, 0}, {8, 0}};       // depuis l'origine
    float headX = 0, headY = 0, tilt = 0;
    float sway = 0;              // ce qui pend (cheveux, écharpe, cape) traîne de ce côté
    float open = 1;              // paupières
    float lookX = 0, lookY = 0;  // regard
    float brow = 0;              // -1 triste, 1 fâché
    float joy = 0;               // yeux fermés de plaisir
    float puff = 0, blush = 0;
    Mouth mouth = Mouth::Smile;
    Hold hold = Hold::Own;
    float grip = 1;  // taille de ce qu'il tient : ça apparaît dans sa main en grandissant
    float fx[FxCount] = {};
    float blanket = 0;  // couverture : 0 absente, 1 bien bordée
    float bug = 0, bugX = 0, bugY = 0;  // un papillon, depuis le milieu de la tête
    float prop = 0, propX = 0, propY = 0;  // où en est l'objet qu'il tient : le tricot s'allonge, la plante pousse…
    bool mirror = false;                   // ses objets sont à sa gauche
    float lie = 0;      // 1 : couché sur le côté, la tête sur l'oreiller
};

// Avance vers `target` comme au bout d'un ressort bien amorti : ni la position ni la vitesse ne sautent jamais,
// même quand il change d'idée au milieu d'un geste. `speed` garde la vitesse de chaque nombre de la pose.
void follow(Pose& pose, Pose& speed, const Pose& target, float stiffness, float seconds);
Pose still();  // une vitesse nulle partout

Pose standing();
Pose sitting();
Pose mirrored(const Pose& pose);                      // le même geste, vu dans un miroir
void spinAround(Pose& pose, float angle, float middle);  // tourne autour de son milieu, à `middle` du sol

inline float wave(float t, float speed) { return std::sin(t * speed); }
inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
// Avancement de `t` entre a et b, adouci.
inline float ease(float t, float a, float b) {
    const float p = clamp01((t - a) / (b - a));
    return p * p * (3 - 2 * p);
}
// Monte entre a et b, redescend entre c et d.
inline float pulse(float t, float a, float b, float c, float d) { return ease(t, a, b) * (1 - ease(t, c, d)); }
// Dépasse la cible puis revient, comme un ressort.
float spring(float t, float a, float b);

}  // namespace grib
