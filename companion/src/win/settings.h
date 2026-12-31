#pragma once
#include <string>

// Les rares choses que le compagnon retient, dans HKCU\Software\Gribouille\<id>.
class Settings {
public:
    explicit Settings(const std::string& id);

    int offset(int fallback) const;  // distance au bord droit, en pixels logiques
    void setOffset(int logical) const;

    bool askedAutostart() const;
    void setAskedAutostart() const;

    bool autostart() const;
    void setAutostart(bool on) const;
    // Si le fichier a été déplacé depuis, corrige l'adresse utilisée au démarrage.
    void refreshAutostart() const;

private:
    std::wstring key_, runName_;
};
