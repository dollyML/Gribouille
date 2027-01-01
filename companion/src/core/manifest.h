#pragma once
#include <optional>
#include <string>
#include <string_view>

// Description du compagnon, en texte : une ligne « clé=valeur » par information.
// Écrite par le site dans web/src/exe/build.ts.
namespace core {

struct Manifest {
    std::string id;
    std::string name;
    bool french = true;
    std::string nature;  // caractère choisi, ou « surprise »
    std::string look;    // voir engine/look.h

    // Les lignes inconnues viennent d'un site plus récent : on les ignore.
    static std::optional<Manifest> parse(std::string_view text);

    // Un compagnon de la première génération, fait d'images : sa description n'avait pas de version.
    static bool firstGeneration(std::string_view text);
};

}  // namespace core
