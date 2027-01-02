#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// Données ajoutées par le site à la fin du .exe :
//
//   [ .exe d'origine ][ entrées ][ taille u32 ][ crc32 u32 ][ "GRIBOUI1" ]
//
// Une entrée vaut [ longueur du nom u16 ][ longueur u32 ][ nom ][ données ].
// Tous les entiers sont en petit-boutiste. Le site les écrit de la même façon dans web/src/exe/payload.ts.
namespace core {

using Bytes = std::span<const std::uint8_t>;

std::uint32_t crc32(Bytes data);

class Payload {
public:
    // Renvoie nullopt si le fichier n'a pas de données ou si elles sont abîmées.
    // Le résultat pointe dans `file`, qui doit rester en mémoire.
    static std::optional<Payload> parse(Bytes file);

    std::optional<Bytes> find(std::string_view name) const;
    // Le même contenu dans un fichier .gribouille, avec cette entrée changée ou ajoutée.
    std::vector<std::uint8_t> with(std::string_view name, std::string_view data) const;

private:
    struct Entry {
        std::string_view name;
        Bytes data;
    };
    std::vector<Entry> entries_;
};

}  // namespace core
