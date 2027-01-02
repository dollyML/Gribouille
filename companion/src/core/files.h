#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// Ranger des fichiers, sans aucun appel à Windows : où va chacun, et comment s'écrivent les réponses de l'aide (win/helper.h).
// Tous les textes sont en UTF-8.
namespace core {

enum class Heap : std::uint8_t { None, Images, Documents, Videos, Music, Installers, Archives, Count };
// None : on n'y touche pas. Un téléchargement pas fini, un raccourci, un fichier de Gribouille, ou un genre inconnu.
Heap heapOf(std::string_view name);
std::string_view heapName(Heap heap, bool french);
// Ce qu'on sait alléger et lire.
bool isPicture(std::string_view name);

// « photo.jpg » devient « photo (2).jpg », pour ne rien écraser.
std::string numbered(std::string_view name, int number);

// Un déplacement : d'où, vers où. Une ligne par fichier, écrite avant de le bouger.
struct Move {
    std::string from, to;
};
std::string write(const Move& move);
std::vector<Move> readMoves(std::string_view text);

// Un fichier trouvé, avec sa taille.
struct Found {
    std::uint64_t size = 0;
    std::string path;
};
std::string write(const Found& found);
std::vector<Found> readFound(std::string_view text);

// Des fichiers identiques, séparés par une ligne vide, ceux qui prennent le plus de place d'abord.
struct Twins {
    std::uint64_t size = 0;  // d'un seul
    std::vector<std::string> paths;
    std::uint64_t waste() const { return paths.empty() ? 0 : size * (paths.size() - 1); }
};
std::string write(const std::vector<Twins>& all);
std::vector<Twins> readTwins(std::string_view text);

// La taille d'une image allégée : au plus `most` du grand côté, et jamais agrandie.
struct Size {
    std::uint32_t width = 0, height = 0;
};
Size fitted(Size size, std::uint32_t most);

// Un nom court pour un bouton : le début et la fin, avec son genre de fichier.
std::string shortName(std::string_view name, std::size_t most);

}  // namespace core
