#pragma once
#include "pose.h"
#include "words.h"

// Ses petites habitudes : ce qu'il fait tout seul, quand personne ne lui demande rien.
// Chaque geste est une suite de poses calculées à partir du temps ; les objets qu'il sort sont dans props.cpp.
namespace grib {

enum class Habit : std::uint8_t {
    Scroll, Selfie, Text, Chat, Console,              // le téléphone et les écrans
    Nails, Comb, Teeth, Mirror, Glasses,              // la toilette
    Cube, Knit, Plane, Yoyo, Cards,                   // ses mains
    PushUps, Yoga, Cartwheel, Laces, Sneeze, Hiccups, // son corps
    Gum, Noodles, Cocoa,                              // à table
    Stars, Plant, Diary, Fly, Sweep, NodOff,          // dans la lune
    Wish, Saucer, Egg,                                // les très rares
    Surprise,                                         // gagné avec trois cadeaux reçus
    Inspect, Conduct, Hush, Wipe,                     // jamais de lui-même : il cherche ce qui ralentit l'ordinateur ; il range les fenêtres ; chut ; il nettoie
    Count
};
inline constexpr int kHabits = int(Habit::Count), kCommonHabits = int(Habit::Wish);

struct Custom {
    float least, most;       // combien de temps il y passe
    bool stands;             // debout, sinon assis au bord
    std::uint8_t likes[4];   // selon son caractère : timide, vif, paresseux, dramatique
    Say say;                 // ce qu'il en dit parfois
    float at;                // et à quel moment ; négatif : avant la fin
};
const Custom& customOf(Habit habit);

// La pose `t` secondes après le début d'un geste qui dure `life`, avec ses objets à sa droite.
void habitPose(Pose& pose, Habit habit, float t, float life);

// Où vole son avion en papier, de 0 à 1 : il fait le tour et lui revient sur la tête.
Pt planeAt(float u);

}  // namespace grib
