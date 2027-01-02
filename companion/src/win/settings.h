#pragma once
#include <string>

#include "../core/weather.h"

// Les rares choses que le compagnon retient, dans HKCU\Software\Gribouille\<id>.
class Settings {
public:
    // `command` : ce que Windows doit lancer pour faire revenir ce compagnon.
    explicit Settings(const std::string& id, std::wstring command = {});

    int offset(int fallback) const;  // distance au bord droit, en pixels logiques
    void setOffset(int logical) const;

    // Son humeur et votre amitié (voir grib::Memory).
    std::string memory() const;
    void setMemory(const std::string& text) const;

    // Le nom de son animal, de 1 à 3 selon l'espèce.
    std::wstring petName(int species) const;
    void setPetName(int species, const std::wstring& name) const;

    bool askedAutostart() const;
    void setAskedAutostart() const;

    bool autostart() const;
    // Faux si Windows ne laisse pas le programme décider : c'est à l'utilisateur de le faire dans les Paramètres.
    bool setAutostart(bool on) const;
    // Si le fichier a été déplacé depuis, corrige l'adresse utilisée au démarrage.
    void refreshAutostart() const;
    // L'utilisateur a dit oui, même si Windows bloque encore le démarrage.
    bool wantsAutostart() const;

    // On le supprime : plus rien de lui ne reste.
    void forget() const;

private:
    std::wstring key_, runName_, command_;
};

// Les réglages communs à tous les compagnons de cet ordinateur.
namespace shared {

int size();  // 0 petit, 1 moyen, 2 grand
void setSize(int size);
bool seasonal();  // « vêtements du jour »
void setSeasonal(bool on);
bool mingles();  // il va jouer avec ses voisins de lui-même
void setMingles(bool on);
bool concerts();  // il joue de la musique de temps en temps
void setConcerts(bool on);
bool sound();  // on l'entend ; non, tant qu'on ne l'a pas demandé
void setSound(bool on);

// Ce qu'il a le droit de remarquer. Tout reste sur l'ordinateur.
bool climbs();  // où sont les fenêtres
void setClimbs(bool on);
enum class Dance { Unasked, Yes, No };
Dance dance();  // le rythme de la musique : il demande d'abord
void setDance(Dance choice);
int danceQuestions();  // combien de fois il l'a demandé, sans compter la réponse
void countDanceQuestion();
bool likeYou();  // quel programme est ouvert
void setLikeYou(bool on);
bool calls();  // un appel qui arrive
void setCalls(bool on);

bool hushes();  // il baisse la musique pendant un appel
void setHushes(bool on);
bool day();  // il compte le temps passé sur chaque application ; non, tant qu'on ne l'a pas demandé
void setDay(bool on);
std::wstring mutedMics();  // les micros qu'il a coupés, et qu'il doit rouvrir
void setMutedMics(const std::wstring& list);
std::wstring lowered();    // les volumes qu'il a baissés, et qu'il doit remonter
void setLowered(const std::wstring& list);

// Les cadeaux d'amis reçus sur cet ordinateur.
int gifts();
// Vrai s'il est nouveau ; il compte alors pour un de plus.
bool receiveGift(const std::string& key);
// Un numéro tiré au hasard la première fois, pour ne pas compter ses propres cadeaux.
std::string here();

// La ville écrite par l'utilisateur ; vide : pas de météo, et rien ne part sur Internet.
core::City city();
void setCity(const core::City& city);
void forgetCity();

// La dernière météo reçue, que les compagnons se partagent. `ageMinutes` est négatif s'il n'y en a pas.
struct Report {
    core::Weather weather;
    int ageMinutes = -1;
};
Report report();
void setReport(const core::Weather& weather);

}  // namespace shared

// Le dernier compagnon ouvert, que l'application installée remontre depuis le menu Démarrer.
std::wstring lastPet();
void setLastPet(const std::string& id);
