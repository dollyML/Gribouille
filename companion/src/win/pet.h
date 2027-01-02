#pragma once
#include <windows.h>

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "../../../engine/brain.h"
#include "../core/manifest.h"
#include "../core/chores.h"
#include "../core/days.h"
#include "../core/files.h"
#include "bubble.h"
#include "desktop.h"
#include "ears.h"
#include "helper.h"
#include "photo.h"
#include "pocket.h"
#include "senses.h"
#include "settings.h"
#include "speaker.h"
#include "text.h"
#include "tools.h"
#include "tidy.h"

inline constexpr wchar_t kPetClass[] = L"GribouillePet";

// Ses trois tailles, en pixels par unité de dessin.
inline constexpr float kSizes[] = {0.5f, grib::kUnit, 0.84f};

// La fenêtre du compagnon : elle relie Windows (souris, écran, heure, batterie) à son cerveau.
class Pet {
public:
    // `file` : où il est rangé, pour se changer ; vide s'il ne le peut pas.
    // `command` : ce que Windows lancera pour le faire revenir. `guest` : la mascotte, qui laisse sa place
    // au premier vrai compagnon. `visitor` : reçu en cadeau, il ne reste que jusqu'à son au revoir.
    Pet(HINSTANCE instance, const core::Manifest& manifest, const core::Payload& payload, const std::wstring& file, const std::wstring& command, bool guest, bool visitor);
    ~Pet();
    Pet(const Pet&) = delete;
    Pet& operator=(const Pet&) = delete;

    // Fait avancer sa vie d'une image. Renvoie le temps à attendre avant la suivante, en millisecondes.
    int tick();

    // S'adressent aux compagnons des autres processus.
    static void greet(const std::string& id);
    static void sendGuestsAway();
    static bool seated(const std::string& id);
    // Le milieu d'une place libre, à côté de ceux qui sont là.
    static int freeSpot(const Desktop& desktop, float scale);

private:
    // Ce que les autres processus et les recherches en ligne lui envoient.
    static constexpr UINT kGreet = WM_APP, kCityFound = WM_APP + 1, kWeatherCame = WM_APP + 2;
    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
    LRESULT handle(UINT, WPARAM, LPARAM);

    void become(const core::Manifest& manifest, const core::Payload& payload);
    void reread();
    void wear(const std::string& outfit);

    void lookAtDesktop();
    void findSeat();
    void followWeather();
    void lookAround();
    void lookAtMates();
    void tellMates();
    void listen();
    void askDance();
    void render();
    void playSong();
    void remember(bool force = false);
    grib::World world() const;
    grib::Pt toUnits(LPARAM position) const;  // depuis le bord gauche de l'écran et celui de la barre
    HWND windowOf(int who) const;
    core::Him him() const;
    core::Box area() const;
    int sway() const;  // la moitié de la place qu'il prend, en pixels

    const wchar_t* say(const wchar_t* french, const wchar_t* english) const { return manifest_.french ? french : english; }
    void open(Sheet sheet, int forMs = 0);
    void speak(const std::wstring& words, int forMs, bool overOthers = false);
    void welcome();
    void askAutostart();
    std::function<void()> asking(grib::Ask what);
    Entry backTo(void (Pet::*page)());
    void openMenu();
    void openMore();
    void openSnacks();
    void openGames();
    void openMusic();
    void openMate();
    void openFriends(int page, bool removing = false);
    void openOffer();
    void offer(bool outfit);
    void openGifts();
    void openFriendship();
    void openMissions();
    void openAlbum(int page);
    Entry surprise(const grib::Reward& one, int page);
    Entry seasons(std::function<void()> again);
    void doMission(grib::Goal goal);
    void openOutfits(int page);
    void openAtelier();
    void openPet();
    void openPetChoice();
    void openPetName();
    void openWardrobe();
    void openChoice(grib::Slot slot, const std::wstring& note = {});
    std::wstring petName(grib::Species species) const;
    void openStudy();
    void openHelp();
    void openSleep();
    void openAwake();
    void openScan();
    void openWindows();
    void openHog(const std::string& path);
    void closeHog(const std::string& path);
    void followClosing();
    void offerScan();
    void stopAwake();
    void watchOver();
    std::wstring lasting(std::int64_t left) const;
    // Ses pages de fichiers (pages_files.cpp).
    void given(std::vector<std::wstring> paths);
    void openPicture(const std::wstring& path);
    void openFiles();
    void openPocket();
    void openSort();
    void openSpace();
    void openBin();
    void openBusy();
    void carry(const std::vector<std::wstring>& paths);
    bool hand(Helper::Work work, const std::vector<std::wstring>& arguments, const wchar_t* french, const wchar_t* english);
    void hear(const Helper::Answer& answer);
    void openText(const std::wstring& text);
    void openBiggest(const std::vector<core::Found>& all, std::size_t from);
    void openTwins(std::size_t at);
    Entry showing(const std::wstring& path);
    std::wstring nameIn(const std::wstring& path, std::size_t most = 24) const;
    std::wstring weigh(unsigned long long bytes) const;
    // Ses outils (pages_tools.cpp).
    void openTools();
    void toggleMic();
    void pickColor();
    void openColor(COLORREF color);
    void openKeyboard();
    void followCleaning();
    void countDay(DWORD front, int seconds);
    void keepDays();
    void openDay(int date);
    void openBattery();
    void openSenses();
    void openSettings();
    void openCity(const std::wstring& note);
    void cityFound(LPARAM answer);
    void toggleAutostart();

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

    std::wstring file_;
    std::wstring badge_;  // écrit sur la fenêtre pour que les autres processus la reconnaissent
    bool guest_ = false, visitor_ = false;
    int gifts_ = 0;  // reçus sur cet ordinateur
    int offerWords_ = 0;  // le petit mot du cadeau qu'on prépare
    float scale_ = 1;  // pixels par unité de dessin
    int home_ = 0;     // le milieu de sa place, en pixels
    int x_ = 0, y_ = 0;
    bool hidden_ = false, searching_ = false, held_ = false, settingsOpen_ = false;
    shared::Report report_;
    int size_ = 1;
    bool seasonal_ = true, concerts_ = true, mingles_ = true, sound_ = false;
    Speaker speaker_;
    Ears ears_;
    senses::Load load_;
    bool climbs_ = true, likeYou_ = true, calls_ = true, busy_ = false, askedDance_ = false;
    shared::Dance dance_ = shared::Dance::Unasked;
    core::Bedtime bedtime_;          // l'heure où il met l'ordinateur en veille
    std::int64_t awakeUntil_ = 0;    // jusque-là, l'ordinateur ne s'endort pas ; 0 : il fait comme il veut
    std::vector<core::Running> before_;  // ce qui tournait quand on a commencé à regarder
    std::int64_t beforeAt_ = 0, offerUntil_ = 0;
    Tidy tidy_;
    core::Hog closing_;              // l'application qu'on vient de lui faire fermer
    std::int64_t closeBy_ = 0, nextClose_ = 0;
    Helper helper_;                  // celui qui fait les gros travaux, à part
    std::optional<Helper::Answer> answer_;  // sa réponse, en attendant que la bulle soit libre
    std::vector<core::Twins> twins_;  // les doublons qui restent à regarder, et où on en est
    std::size_t twinsAt_ = 0;
    pocket::Basket basket_;
    bool dragging_ = false;          // on sort un fichier de sa poche
    bool first_ = false;             // le premier arrivé : lui seul s'occupe de ce qui ne se fait qu'une fois
    bool muted_ = false, dayOn_ = false, hushes_ = true;
    Dropper dropper_;
    std::int64_t cleanBy_ = 0, nextMic_ = 0, nextDays_ = 0, nextCount_ = 0;  // le clavier se débloque à cette heure-là
    int cleanShown_ = 0;
    core::Days days_;
    int questions_ = 0;  // combien de fois on a déjà demandé à danser, quand il est arrivé
    std::vector<core::Edge> edges_;  // où il peut s'asseoir, en pixels
    std::vector<grib::Neighbour> neighbours_;
    std::vector<HWND> around_;       // les fenêtres des compagnons, la sienne comprise
    HWND mate_ = nullptr;            // la fenêtre de celui avec qui il fait quelque chose
    grib::Note told_;
    std::int64_t nextMates_ = 0;
    core::Box seat_;                 // la fenêtre où il est
    grib::App app_ = grib::App::None;
    std::int64_t nextScan_ = 0, nextApp_ = 0, ridingUntil_ = 0, studyEnd_ = 0;
    double beat_ = 0, beatAt_ = 0;
    grib::Brain::Song heard_;  // l'air qu'on entend
    std::int64_t nextLook_ = 0, nextAsk_ = 0, nextSave_ = 0, bubbleUntil_ = 0;
    std::string saved_;
    unsigned turn_ = 0;
    int news_ = -1, stars_ = -1;
};
