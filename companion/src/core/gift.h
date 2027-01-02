#pragma once
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "manifest.h"
#include "payload.h"

// Un cadeau pour un ami : un fichier .gribouille avec une entrée « gift » de plus.
//  - un compagnon : son fichier en entier ;
//  - une tenue : seulement l'entrée « gift ».
// On l'envoie soi-même, comme n'importe quel fichier. Rien ne passe par un serveur.
namespace core {

struct Gift {
    bool outfit = false;  // une tenue ; sinon, le compagnon du même fichier
    std::string from;     // un numéro tiré au hasard sur l'ordinateur d'où il vient : il ne dit rien de personne
    std::string giver;    // le nom du compagnon qui l'offre
    int words = 0;        // quel petit mot, parmi kWords
    std::string wear;     // la tenue
    bool operator==(const Gift&) const = default;

    std::string write() const;
    // Rien si le fichier n'est pas un cadeau, ou s'il est incomplet.
    static std::optional<Gift> of(const std::optional<Payload>& payload);
    // Le même cadeau a toujours la même clé : il ne compte qu'une fois.
    std::string key(const std::optional<Manifest>& manifest) const;
};

// Les petits mots, tout prêts : on ne peut rien écrire d'autre, et chacun les lit dans sa langue.
inline constexpr int kWords = 10;
const char* wordsOf(int which, bool french);

// Ce que cet ordinateur a déjà reçu : des clés séparées par des virgules. Renvoie vrai si celui-ci est nouveau, et l'ajoute.
bool receive(std::string& seen, const std::string& key);

}  // namespace core
