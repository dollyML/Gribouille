#pragma once
#include <windows.h>

#include <vector>

#include "../core/tiles.h"

// Il range les fenêtres de l'écran principal : elles glissent à leur place, et peuvent toutes revenir d'où elles viennent.
// Il ne regarde que leur taille et leur position, jamais ce qu'elles montrent.
class Tidy {
public:
    static std::vector<HWND> movable();  // celles qu'on peut ranger, de celle de devant à celle du fond
    void arrange(int count, int dpi);    // les `count` premières
    void restore();                      // comme avant
    bool restorable() const;

    void step();  // à chaque image
    bool moving() const { return !trips_.empty(); }

private:
    struct Trip {
        HWND window = nullptr;
        core::Box from, to, sent;  // sans l'ombre : ce qu'on voit
        bool last = false, settled = false;
    };
    struct Before {
        HWND window = nullptr;
        core::Box box;
        WINDOWPLACEMENT placement{};
    };
    void start(std::vector<Trip> trips);

    std::vector<Trip> trips_;
    std::vector<Before> before_;
    ULONGLONG since_ = 0;
};
