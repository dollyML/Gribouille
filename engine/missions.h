#pragma once
#include <string>

#include "figure.h"

// Trois petites missions par jour. Chacune vaut une étoile, et les étoiles ouvrent un album de surprises.
// Un jour manqué ne coûte rien : les étoiles restent.
namespace grib {

enum class Goal : std::uint8_t {
    Hug, Snack, Dance, Stroke, Compliment, Draw, Nap, Ball, Juggle, Read,                           // tout de suite
    Favourite, Throw, Climb, Ride, Concert, HighFive, Flip, MakeUp, Care, PetPlay, PetDress, Wear, Rare,      // il faut chercher un peu
    Listen, Study, Treasure,                                                                        // il faut du temps
    Count
};
inline constexpr int kMissions = 3;

int stepsOf(Goal goal);  // combien de fois, ou de minutes
// `day` choisit l'instrument demandé ce jour-là.
std::string missionText(Goal goal, int day, bool french);

enum class Prize : std::uint8_t { Pet, Outfit, Trick, Dress };
struct Reward {
    int stars;
    Prize prize;
    int what;  // combien d'animaux ; le numéro de la tenue, du geste (enum Ask) ; ou, pour l'animal, son endroit (enum Slot) × 100 + le numéro
    const char *fr, *en;
};
inline constexpr int kRewards = 24, kOutfits = 8;
const Reward& reward(int index);
int petsAllowed(int stars);
// Les vêtements d'une tenue de l'album, de 1 à kOutfits.
Wear outfit(int number);
// Le cadeau d'un niveau d'amitié, de 2 à 5.
Wear gift(int level);

}  // namespace grib
