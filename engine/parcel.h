#pragma once
#include "figure.h"

// Le cadeau d'un ami : une boîte tombe sur la barre des tâches, on clique, et quelqu'un en sort.
namespace grib {

enum class Box : std::uint8_t { Falling, Waiting, Opening, Open };
inline constexpr float kBoxFalls = 1.5f, kBoxOpens = 1.7f;  // en secondes
inline constexpr float kBoxHalf = 46, kBoxTop = 78;         // sa place, du sol au nœud

// `who` : celui qui est dedans, ou personne (une tenue). `t` : depuis le début de cette étape.
// Le sol est en 0, le milieu de la boîte aussi.
void drawBox(Pen& pen, const Look* who, Box stage, float t, float time);

}  // namespace grib
