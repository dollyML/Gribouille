#pragma once
#include <cstddef>
#include <vector>

#include "senses.h"

// Ranger des fenêtres : les places sur l'écran, et qui va où. Aucun appel à Windows.
namespace core {

// Deux côte à côte, une grande et deux petites, ou quatre en grille. Sur un écran debout, tout tourne d'un quart de tour.
std::vector<Box> places(const Box& area, int count, int gap);
// Pour chaque fenêtre, de celle de devant à celle du fond, le numéro de sa place. Celle de devant a la plus grande ;
// les autres font le moins de chemin possible.
std::vector<std::size_t> seats(const std::vector<Box>& windows, const std::vector<Box>& places);
// Entre deux places, `t` de 0 à 1 : départ vif, arrivée douce.
Box glide(const Box& from, const Box& to, float t);
// Une fenêtre trop grande pour sa place reste au moins dans l'écran, son coin du haut visible.
Box keptInside(const Box& window, const Box& area);

}  // namespace core
