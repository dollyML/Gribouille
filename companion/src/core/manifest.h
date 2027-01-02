#pragma once
#include <optional>
#include <string>
#include <string_view>

#include "payload.h"

// Description du compagnon, en texte : une ligne « clé=valeur » par information.
// Écrite par le site dans web/src/exe/build.ts.
namespace core {

struct Manifest {
    std::string id;
    std::string name;
    bool french = true;
    std::string nature;  // caractère choisi, ou « surprise »
    std::string look;    // voir engine/look.h
    bool operator==(const Manifest&) const = default;

    // Les lignes inconnues viennent d'un site plus récent : on les ignore.
    static std::optional<Manifest> parse(std::string_view text);

    // Celle que contient ce fichier.
    static std::optional<Manifest> of(const std::optional<Payload>& payload);

    // Le même texte avec une autre apparence, ou une autre valeur pour cette clé.
    static std::string dressed(std::string_view text, std::string_view look) { return with(text, "look", look); }
    static std::string with(std::string_view text, std::string_view key, std::string_view value);

    // Un compagnon de la première génération, fait d'images : sa description n'avait pas de version.
    static bool firstGeneration(std::string_view text);
};

}  // namespace core
