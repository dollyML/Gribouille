#pragma once
#include <cstdint>
#include <string>
#include <vector>

// Les services qu'il rend à l'ordinateur, sans aucun appel à Windows : qui prend de la place, et quand dormir.
namespace core {

// Un programme en marche. `work` : le temps de processeur utilisé depuis son départ, et `born` son départ, en dixièmes de microseconde.
struct Running {
    std::uint32_t id = 0, parent = 0;
    std::string path;  // vide : Windows ne veut pas le dire, et on n'y touche pas
    std::uint64_t memory = 0, work = 0, born = 0;
};

// Une application, avec tous les programmes qu'elle a lancés.
struct Hog {
    std::string path;
    std::uint64_t memory = 0;
    std::uint64_t work = 0;  // depuis le premier relevé
    std::vector<std::uint32_t> ids;
};

// De la plus lourde à la plus légère, sans ce qui est dans `hidden` : le dossier de Windows et le nôtre.
// `before` : un relevé plus ancien, pour savoir laquelle travaille ; vide s'il n'y en a pas.
std::vector<Hog> hogs(const std::vector<Running>& list, const std::vector<Running>& before, const std::vector<std::string>& hidden);

// « 1,8 Go », « 450 Mo ».
std::string weight(std::uint64_t bytes, bool french);

// L'heure de dormir, choisie d'avance. Il prévient une minute avant.
class Bedtime {
public:
    enum class Step { Nothing, Warn, Sleep };
    static constexpr std::int64_t kWarning = 60000;

    void set(std::int64_t now, std::int64_t wait) { end_ = now + wait, last_ = now, warned_ = false; }
    void cancel() { end_ = 0, warned_ = false; }
    // À demander souvent. Chaque étape n'est annoncée qu'une fois.
    Step step(std::int64_t now);
    bool on() const { return end_ != 0; }
    bool warning() const { return warned_; }
    std::int64_t left(std::int64_t now) const { return end_ > now ? end_ - now : 0; }

private:
    std::int64_t end_ = 0, last_ = 0;
    bool warned_ = false;
};

}  // namespace core
