#pragma once
#include <string>
#include <vector>

// L'étagère où l'application range les compagnons : %LOCALAPPDATA%\Gribouille.
// Elle garde le dernier ouvert et ceux qui reviennent avec Windows ; les autres restent
// seulement dans le fichier de l'utilisateur. Désinstaller l'application du Store efface tout.
namespace shelf {

// Range une copie du fichier et renvoie son adresse. En cas de souci, renvoie l'adresse d'origine.
std::wstring keep(const std::wstring& file, const std::string& id);

// Les compagnons à montrer. `returningOnly` : au démarrage de Windows, seulement ceux qui l'ont demandé.
std::vector<std::wstring> pets(bool returningOnly);

}  // namespace shelf
