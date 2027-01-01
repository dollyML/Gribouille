#pragma once
#include <cstdint>
#include <string_view>
#include <vector>

// Ce que le compagnon déduit de l'ordinateur, sans aucun appel à Windows : les bords de fenêtres où s'asseoir,
// le genre d'un programme d'après son nom, et un téléphone qui sonne.
namespace core {

struct Box {
    int left = 0, top = 0, right = 0, bottom = 0;
};

// Une fenêtre ouverte. `seat` : on peut s'asseoir dessus ; sinon elle ne fait que cacher les autres.
struct Pane {
    std::int64_t id = 0;
    Box box;
    bool seat = false;
};

// Un morceau visible du dessus d'une fenêtre, en pixels.
struct Edge {
    std::int64_t id = 0;
    int left = 0, right = 0, top = 0;
    int from = 0, to = 0;    // les deux côtés de la fenêtre
<<<<<<< HEAD
    bool climbable = false;  // son côté gauche se voit et descend jusqu'à la barre
=======
    bool climbable = false, climbRight = false;  // ses côtés gauche et droit, quand on les voit en entier
    int bottom = 0;                              // le bas de la fenêtre, ou la barre si elle la touche
    bool roof = false;                           // trop haute pour s'asseoir dessus
>>>>>>> ancien-compagnon
};

// `panes` : de la fenêtre de devant à celle du fond. `unit` : la taille d'un pixel logique.
std::vector<Edge> edgesOf(const std::vector<Pane>& panes, const Box& screen, int ground, float unit);

enum class Program : std::uint8_t { Other, Code, Film, Game, Draw, Write, Call, Browser };
// `path` : le chemin du programme, ou seulement son nom.
Program programOf(std::string_view path);

// Un téléphone qui sonne : une application d'appels fait du bruit assez longtemps, alors qu'on ne l'utilise pas.
class Bell {
public:
    // À chaque écoute : `loud`, elle joue un son. `quiet` : le micro sert déjà, ou elle est devant nous.
    void hear(double now, bool loud, bool quiet);
    bool ringing() const { return ringing_; }

private:
    double last_ = -1, heard_ = -99;
    float sound_ = 0;
    bool ringing_ = false;
};

}  // namespace core
