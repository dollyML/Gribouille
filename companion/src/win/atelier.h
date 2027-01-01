#pragma once
#include <windows.h>

#include <string>

// L'atelier : les pages du site, livrées avec l'application et montrées dans sa propre fenêtre, sans Internet.
// On y crée et on y change son compagnon. Il vit dans un processus à part, qui s'arrête avec la fenêtre :
// le compagnon reste aussi léger qu'avant.
namespace atelier {

// Faux pour le .exe tout seul, qui n'emporte pas ces pages.
bool available();

// L'ouvre pour changer ce compagnon ; sans identifiant, pour en créer un. Déjà ouvert, il revient devant.
// Renvoie faux s'il n'y en a pas : il reste le site.
bool open(const std::string& id = {});

// Le processus de l'atelier.
int run(HINSTANCE instance, const std::string& id);

inline constexpr wchar_t kCommand[] = L"--atelier";

// Le site, pour ceux qui n'ont pas l'atelier.
void openSite();

}  // namespace atelier
