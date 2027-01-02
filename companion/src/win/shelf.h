#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "../core/manifest.h"
#include "../core/payload.h"

// L'étagère où l'application range les compagnons : %LOCALAPPDATA%\Gribouille.
// Elle les garde tous, jusqu'à ce qu'on en supprime un : celui qu'on a reçu en cadeau ne chasse personne.
// Désinstaller l'application du Store efface tout.
namespace shelf {

std::wstring pathOf(const std::string& id);

// Range ce compagnon et renvoie son adresse, ou rien en cas de souci.
std::wstring keep(core::Bytes file, const std::string& id);

// Les compagnons à montrer. `returningOnly` : au démarrage de Windows, seulement ceux qui l'ont demandé.
std::vector<std::wstring> pets(bool returningOnly);

// Tous ceux de l'étagère, du plus récent au plus ancien, sans celui-ci.
struct Friend {
    std::string id;
    std::wstring file;
    core::Manifest manifest;
};
std::vector<Friend> others(const std::string& me);
// Le fait venir, dans son propre processus.
bool bring(const std::wstring& file);
void forget(const Friend& one);

// L'habille autrement dans son fichier. Celle qu'il quitte est rangée dans la garde-robe : rien ne se perd.
bool wear(const std::wstring& file, const std::string& outfit);

std::vector<std::uint8_t> read(const std::wstring& file);
bool write(const std::wstring& file, core::Bytes bytes);

// Sa garde-robe, la même pour tous ses compagnons : garde-robe.txt, une tenue par ligne.
std::vector<std::string> outfits();
void setOutfits(const std::vector<std::string>& outfits);

}  // namespace shelf
