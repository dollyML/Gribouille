#pragma once
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Description du compagnon, en texte : une ligne « clé=valeur,valeur… » par information.
namespace core {

struct Rect {
    int x = 0, y = 0, w = 0, h = 0;
    bool contains(int px, int py) const { return px >= x && py >= y && px < x + w && py < y + h; }
};

struct Anim {
    std::string name;
    int frames = 0;
    int columns = 0;
    int fps = 0;
    Rect box;  // zone de la case réellement dessinée, en pixels de l'image
    int durationMs() const { return frames * 1000 / fps; }
};

struct Button {
    std::string name;
    Rect rect;  // en pixels logiques
};

struct Panel {
    std::string name;
    int width = 0, height = 0;  // en pixels logiques
    std::vector<Button> buttons;
};

struct Manifest {
    std::string id;
    std::string name;
    int cellWidth = 0, cellHeight = 0;  // en pixels logiques
    int scale = 0;                      // pixels d'image par pixel logique
    int sleepAfterMs = 0, sleepForMs = 0;
    std::vector<Anim> anims;
    std::vector<Panel> panels;

    const Anim* anim(std::string_view name) const;
    const Panel* panel(std::string_view name) const;

    static std::optional<Manifest> parse(std::string_view text);
};

}  // namespace core
