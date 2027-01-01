#pragma once
#include <string>

#include "figure.h"

// Trois petites missions par jour. Chacune vaut une étoile, et les étoiles ouvrent un album de surprises.
// Un jour manqué ne coûte rien : les étoiles restent.
namespace grib {

enum class Goal : std::uint8_t {
    Hug, Snack, Dance, Stroke, Compliment, Draw, Nap, Ball, Juggle, Read,                           // tout de suite
    Favourite, Throw, Climb, Ride, Concert, HighFive, Flip, MakeUp, Care, PetPlay, Wear, Rare,      // il faut chercher un peu
    Listen, Study, Treasure,                                                                        // il faut du temps
    Count
};
inline constexpr int kMissions = 3;

int stepsOf(Goal goal);  // combien de fois, ou de minutes
// `day` choisit l'instrument demandé ce jour-là.
std::string missionText(Goal goal, int day, bool french);

enum class Prize : std::uint8_t { Pet, Outfit, Trick };
struct Reward {
    int stars;
    Prize prize;
    int what;  // numéro de la tenue, ou du geste (enum Ask) ; rien pour un animal
    const char *fr, *en;
};
inline constexpr int kRewards = 16, kOutfits = 8;
const Reward& reward(int index);
int petsAllowed(int stars);
// Les vêtements d'une tenue de l'album, de 1 à kOutfits.
Wear outfit(int number);

}  // namespace grib
