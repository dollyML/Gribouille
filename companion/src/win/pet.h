#pragma once
#include <windows.h>

#include <functional>
#include <string>

#include "../../../engine/brain.h"
#include "../core/manifest.h"
#include "bubble.h"
#include "desktop.h"
#include "photo.h"
#include "settings.h"
#include "speaker.h"

inline constexpr wchar_t kPetClass[] = L"GribouillePet";

// La fenêtre du compagnon : elle relie Windows (souris, écran, heure, batterie) à son cerveau.
class Pet {
public:
    // `command` : ce que Windows lancera pour le faire revenir. `guest` : la mascotte, qui laisse sa place
    // au premier vrai compagnon.
    Pet(HINSTANCE instance, const core::Manifest& manifest, const core::Payload& payload, const std::wstring& command, bool guest);
    ~Pet();
    Pet(const Pet&) = delete;
    Pet& operator=(const Pet&) = delete;

    // Fait avancer sa vie d'une image. Renvoie le temps à attendre avant la suivante, en millisecondes.
    int tick();

    // S'adressent aux compagnons des autres processus.
    static void greet(const std::string& id);
    static void sendGuestsAway();

private:
    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
    LRESULT handle(UINT, WPARAM, LPARAM);

    void lookAtDesktop();
    void findSeat();
    void followWeather();
    void render();
    void playSong();
    void remember(bool force = false);
    grib::World world() const;
    grib::Pt toUnits(LPARAM position) const;  // depuis le bord gauche de l'écran et celui de la barre
    POINT aboveHead() const;
    int sway() const;  // la moitié de la place qu'il prend, en pixels

    const wchar_t* say(const wchar_t* french, const wchar_t* english) const { return manifest_.french ? french : english; }
    void open(Sheet sheet, int forMs = 0);
    void speak(const std::wstring& words, int forMs);
    void askAutostart();
    std::function<void()> asking(grib::Ask what);
    Entry backTo(void (Pet::*page)());
    void openMenu();
    void openMore();
    void openSnacks();
    void openGames();
    void openMusic();
    void openFriendship();
    void openSettings();
    void openCity(const std::wstring& note);
    void cityFound(LPARAM answer);
    void toggleAutostart();
    void openSite();

    HWND window_ = nullptr;
    core::Manifest manifest_;
    Settings settings_;
    Letters letters_;
    Bubble bubble_;
    Photo photo_;
    grib::Look look_;
    grib::Nature nature_;
    grib::Brain brain_;
    grib::Raster raster_;
    Canvas canvas_;
    Desktop desktop_;

    std::wstring badge_;  // écrit sur la fenêtre pour que les autres processus la reconnaissent
    bool guest_ = false;
    float scale_ = 1;  // pixels par unité de dessin
    int home_ = 0;     // le milieu de sa place, en pixels
    int x_ = 0, y_ = 0;
    bool hidden_ = false, searching_ = false, held_ = false, settingsOpen_ = false;
    shared::Report report_;
    int size_ = 1;
    bool seasonal_ = true, concerts_ = true, sound_ = false;
    Speaker speaker_;
    grib::Brain::Song heard_;  // l'air qu'on entend
    std::int64_t nextLook_ = 0, nextAsk_ = 0, nextSave_ = 0, bubbleUntil_ = 0;
    std::string saved_;
    unsigned turn_ = 0;
};
