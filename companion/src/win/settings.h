#pragma once
#include <string>

// Les rares choses que le compagnon retient, dans HKCU\Software\Gribouille\<id>.
class Settings {
public:
    // `command` : ce que Windows doit lancer pour faire revenir ce compagnon.
    explicit Settings(const std::string& id, std::wstring command = {});

    int offset(int fallback) const;  // distance au bord droit, en pixels logiques
    void setOffset(int logical) const;

    bool askedAutostart() const;
    void setAskedAutostart() const;

    bool autostart() const;
    // Faux si Windows ne laisse pas le programme décider : c'est à l'utilisateur de le faire dans les Paramètres.
    bool setAutostart(bool on) const;
    // Si le fichier a été déplacé depuis, corrige l'adresse utilisée au démarrage.
    void refreshAutostart() const;
    // L'utilisateur a dit oui, même si Windows bloque encore le démarrage.
    bool wantsAutostart() const;

private:
    std::wstring key_, runName_, command_;
};

// Le dernier compagnon ouvert, que l'application installée remontre depuis le menu Démarrer.
std::wstring lastPet();
void setLastPet(const std::string& id);
