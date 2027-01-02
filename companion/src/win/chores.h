#pragma once
#include <windows.h>

#include <string>
#include <vector>

#include "../core/chores.h"

// Les services qu'il rend à l'ordinateur : le mettre en veille, l'en empêcher, et trouver ce qui prend de la place.
// Il ne lit que le nom des programmes et ce qu'ils consomment. Rien n'est gardé, rien n'est envoyé.
namespace chores {

std::vector<core::Running> running();
std::vector<core::Hog> hogs(const std::vector<core::Running>& list, const std::vector<core::Running>& before);
std::wstring nameOf(const std::string& path);  // « Google Chrome »
int memoryUsed();                              // en %

// Les fenêtres ouvertes de ces programmes, celles qui ont une croix.
std::vector<HWND> windowsOf(const std::vector<std::uint32_t>& ids);
// Comme un clic sur la croix : l'application peut encore demander d'enregistrer. Faux si Windows refuse.
bool close(const std::vector<HWND>& windows);

// Rien n'est fermé. Là où Windows ne laisse pas une application l'endormir, on éteint l'écran, et il s'endort ensuite.
void sleep(HWND window);
// Tant que c'est vrai, l'ordinateur ne s'endort pas tout seul ; son écran, si.
void stayAwake(bool on);

}  // namespace chores
