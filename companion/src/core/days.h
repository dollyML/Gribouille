#pragma once
#include <string>
#include <string_view>
#include <vector>

// Ta journée : combien de temps chaque application a été devant. Seulement son adresse et une durée, jamais un titre,
// et sept jours au plus. Tout reste dans un petit fichier, sur l'ordinateur.
namespace core {

struct Spent {
    std::string path;
    int seconds = 0;
};

class Days {
public:
    static constexpr int kKept = 7;
    // `date` : année × 10 000 + mois × 100 + jour.
    void add(int date, const std::string& path, int seconds);
    // De la plus longue à la plus courte.
    std::vector<Spent> of(int date) const;
    int total(int date) const;
    int before(int date) const;  // le dernier jour connu avant celui-là ; 0 : aucun
    bool empty() const { return days_.empty(); }

    std::string write() const;
    static Days read(std::string_view text);

private:
    struct Day {
        int date = 0;
        std::vector<Spent> apps;
    };
    std::vector<Day> days_;  // dans l'ordre
};

// « 2 h 05 », « 12 min », « < 1 min ».
std::string lasted(int seconds);

}  // namespace core
