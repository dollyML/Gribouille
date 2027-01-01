#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

#include "senses.h"

namespace core {

struct Span {
    int left = 0, right = 0;
};

// Où asseoir le compagnon le long de la barre des tâches. `offset` est la distance entre son bord droit
// et le bord droit de l'écran. Les places déjà prises par d'autres compagnons sont évitées vers la gauche.
inline int placeX(Span screen, int width, int offset, std::vector<Span> taken) {
    const int max = screen.right - width;
    const int wanted = std::clamp(max - offset, screen.left, std::max(screen.left, max));
    int x = wanted;
    std::sort(taken.begin(), taken.end(), [](Span a, Span b) { return a.right > b.right; });
    for (const Span& other : taken)
        if (x < other.right && x + width > other.left) x = other.left - width;
    return x >= screen.left ? x : wanted;
}

// Où il est sur l'écran, en pixels.
struct Him {
    int x = 0, top = 0;       // le point au-dessus de sa tête
    int face = 0;             // la hauteur de son visage
    int left = 0, right = 0;  // ses deux côtés, avec son animal
};
enum class Side : std::uint8_t { Above, Right, Left };
struct Spot {
    int x = 0, y = 0;
    Side side = Side::Above;
    int tail = 0;  // où est la pointe : depuis le bord gauche de la bulle, ou depuis son bord haut
};

// Où poser la bulle : au-dessus de sa tête, ou à côté de lui s'il est perché trop haut.
// `width`, `height` : la bulle sans sa pointe, longue de `tail`. `need` : la hauteur de la plus grande page,
// pour que toutes les pages du menu se rangent du même côté.
inline Spot placeBubble(const Box& area, const Him& him, int width, int height, int tail, int need) {
    const int x = std::clamp(him.x - width / 2, area.left, std::max(area.left, area.right - width));
    const Spot above{x, std::max(area.top, him.top - height - tail), Side::Above, him.x - x};
    if (him.top - std::max(need, height) - tail >= area.top) return above;
    const int y = std::clamp(him.face - height / 2, area.top, std::max(area.top, area.bottom - height));
    const bool right = him.right + tail + width <= area.right, left = him.left - tail - width >= area.left;
    // Plutôt du côté où son animal n'est pas : la pointe arrive plus près de lui.
    if (right && (!left || him.right - him.x <= him.x - him.left)) return {him.right, y, Side::Right, him.face - y};
    if (left) return {him.left - tail - width, y, Side::Left, him.face - y};
    return above;
}

}  // namespace core
