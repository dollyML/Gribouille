#pragma once
#include <cstddef>
#include <vector>

// Il écoute la musique de l'ordinateur et trouve le rythme. Rien n'est gardé : chaque son devient
// un seul nombre, « est-ce que ça tape ? », cent fois par seconde.
namespace grib {

class BeatTracker {
public:
    // `samples` : en mono, entre -1 et 1. `now` : l'heure de la dernière, en secondes.
    void feed(const float* samples, std::size_t count, int rate, double now);
    void reset();

    bool music() const { return music_; }       // un rythme régulier, depuis quelques secondes
    float tempo() const { return period_; }      // secondes par temps
    double beat(double now) const;               // le nombre de temps depuis le début, avec la fraction en cours
    float steadiness() const { return steady_; }  // à quel point le rythme est régulier, de 0 à 1

private:
    void frame(double now);
    void listen(double now);

    int rate_ = 0;
    float low_ = 0, low2_ = 0, mid_ = 0;  // filtres
    float energy_[3] = {}, before_[3] = {};
    int inFrame_ = 0, sinceListen_ = 0, good_ = 0, bad_ = 0, doubt_ = 0;
    std::vector<float> taps_;  // les dernières secondes, une valeur toutes les 10 ms
    float period_ = 0.5f, steady_ = 0;
    bool music_ = false, known_ = false;
    double count_ = 0, at_ = 0;  // le nombre de temps à l'instant at_
};

}  // namespace grib
