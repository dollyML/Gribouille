#pragma once
#include <algorithm>
#include <vector>

#include "manifest.h"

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

}  // namespace core
