#pragma once
#include <windows.h>

#include <string>
#include <vector>

#include "../core/senses.h"

// Ce qu'il voit autour de lui : où sont les fenêtres et quel programme est devant. Jamais leur titre ni leur contenu.
namespace senses {

// De celle de devant à celle du fond, sans les siennes.
std::vector<core::Pane> openWindows();
// La fenêtre telle qu'on la voit, sans son ombre ; faux si elle a disparu.
bool boxOf(HWND window, core::Box& box);

// À qui rendre le clavier quand son menu se ferme : la fenêtre d'avant, sinon la première qui est ouverte, sinon le bureau.
HWND behind(HWND before);

DWORD frontProcess();
DWORD behindWindow(HWND window);  // le vrai programme d'une fenêtre
bool cloaked(HWND window);        // une application endormie, ou sur un autre bureau
std::string pathOf(DWORD process);  // l'adresse du programme, vide si Windows refuse de la donner
// Une application d'appels, ou une page web qui en fait partie.
bool callsFrom(DWORD process);
bool sameFamily(DWORD one, DWORD other);

// Le processeur est au maximum depuis un bon moment, ou la mémoire est pleine.
class Load {
public:
    bool heavy();  // à demander environ deux fois par seconde
    void told();   // on l'a dit : une mémoire toujours pleine ne se répète pas avant trois heures

private:
    unsigned long long idle_ = 0, total_ = 0;
    ULONGLONG calm_ = 0, roomy_ = 0, quiet_ = 0;
};

}  // namespace senses
