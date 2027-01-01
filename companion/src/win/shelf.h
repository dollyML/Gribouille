#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "../core/payload.h"

// L'étagère où l'application range les compagnons : %LOCALAPPDATA%\Gribouille.
// Elle garde le dernier ouvert et ceux qui reviennent avec Windows ; les autres restent
// seulement dans le fichier de l'utilisateur. Désinstaller l'application du Store efface tout.
namespace shelf {

std::wstring pathOf(const std::string& id);

// Range ce compagnon et renvoie son adresse, ou rien en cas de souci.
std::wstring keep(core::Bytes file, const std::string& id);

// Les compagnons à montrer. `returningOnly` : au démarrage de Windows, seulement ceux qui l'ont demandé.
std::vector<std::wstring> pets(bool returningOnly);

std::vector<std::uint8_t> read(const std::wstring& file);
bool write(const std::wstring& file, core::Bytes bytes);

// Sa garde-robe, la même pour tous ses compagnons : garde-robe.txt, une tenue par ligne.
std::vector<std::string> outfits();
void setOutfits(const std::vector<std::string>& outfits);

}  // namespace shelf
