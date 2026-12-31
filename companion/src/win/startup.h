#pragma once

// Le démarrage avec Windows d'une application installée par le Microsoft Store.
// Une seule entrée vaut pour toute l'application ; elle s'appelle « Gribouille » dans le Gestionnaire des tâches.
namespace startup {

// Vrai quand le programme a été installé par le Store (ou par un paquet MSIX).
bool packaged();

bool enabled();
// Faux si l'utilisateur l'a désactivée lui-même dans Windows : seul lui peut alors la remettre.
bool enable();
void disable();

}  // namespace startup
