#pragma once
#include "pose.h"
#include "words.h"

// Ce que deux compagnons font ensemble. Chacun vit dans son propre programme : ils partagent seulement l'heure du début,
// l'endroit, et un peu de hasard. À partir de là, chacun calcule sa moitié du geste, et les deux moitiés tombent juste.
namespace grib {

enum class Duo : std::uint8_t {
    Ball, Hands, Race, Chess, Wrestle, LeapFrog,      // jouer
    Concert, Dance, Show,                             // la musique
    Five, Secret, Laugh, Selfie, Video, Biscuit,      // complices
    Sleep, Blanket, Umbrella, Console, Comb,          // gentils
    Tickle, Steal, Tiff, Boost,                       // bêtises
    Count
};
inline constexpr int kDuos = int(Duo::Count);
enum class Family : std::uint8_t { Play, Music, Close, Kind, Silly, Count };

struct Pair {
    Family family;
    float seconds;
    float gap;             // entre leurs deux milieux
    bool stands[2];        // celui qui propose, et l'autre
    int bond;              // 0 : même timides ; 1 : il faut être copains ; 2 : meilleurs amis
    Say say;               // dit par celui qui propose…
    float at;              // … à ce moment
};
const Pair& pairOf(Duo duo);
// Leur concert à deux dure autant que l'air choisi.
float lastsFor(Duo duo, std::uint32_t luck);

inline constexpr int kBonds = 3;
inline constexpr float kBondAt[kBonds] = {0, 12, 45};  // timides, copains, meilleurs amis

// Ce qu'ils savent tous les deux. `first` : celui qui commence ; pour courir et sauter, celui qui part de plus loin.
struct Part {
    bool first;
    float gap;
    std::uint32_t luck;   // le même nombre pour les deux : qui gagne, et avec quoi
    float reach;          // jusqu'où ils peuvent courir
};
// La pose de l'un des deux, avec l'autre à sa droite (ou la course vers la droite).
void duoPose(Pose& pose, Duo duo, float t, float life, const Part& part);
// De combien il s'est déplacé depuis le début, dans le sens de la course.
float duoShift(Duo duo, float t, float life, const Part& part);
inline bool travels(Duo duo) { return duo == Duo::Race || duo == Duo::LeapFrog; }

// Ce qu'un compagnon écrit pour que les autres le lisent.
struct Note {
    enum Stage : std::uint8_t { Quiet, Asking, Coming, There, Playing };
    int who = 0;         // lui ; 0 : on ne sait pas qui c'est
    int with = 0;        // à qui il parle
    int duo = 0;
    Stage stage = Quiet;
    bool free = false;   // on peut lui proposer quelque chose
    bool sad = false;
    bool calls = false;  // c'est nous qui l'avons demandé : l'autre pose ce qu'il fait
    int at = 0;          // l'heure du début, en millisecondes
    int place = 0;       // leur lieu de rendez-vous, en dixièmes d'unité
    bool operator==(const Note&) const = default;
};

}  // namespace grib
