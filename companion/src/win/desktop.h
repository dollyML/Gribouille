#pragma once
#include <windows.h>

// Ce que le compagnon doit savoir du bureau.
struct Desktop {
    RECT screen{};    // écran principal
    int ground = 0;   // hauteur du sol : le haut de la barre des tâches
    int dpi = 96;
    HWND taskbar = nullptr;

    static Desktop read();
};

// Vrai si un film, un jeu ou une présentation occupe tout l'écran principal.
bool fullScreenAppRunning(const RECT& screen);
