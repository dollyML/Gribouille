#pragma once
#include <optional>
#include <string>

// Lire ou alléger une image, pour l'aide (helper.h). L'image ne quitte jamais l'ordinateur, et l'original ne change pas.
namespace picture {

// Le texte qu'on y voit, ligne par ligne, trouvé par Windows. « ? » seul : Windows n'a aucune langue pour lire.
std::optional<std::string> read(const std::wstring& path);
// La copie plus légère, posée à côté : taille d'avant, taille d'après, adresse. « = » seul : elle n'aurait rien fait gagner.
std::optional<std::string> lighten(const std::wstring& path);

}  // namespace picture
