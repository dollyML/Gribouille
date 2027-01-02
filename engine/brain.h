#pragma once
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "critter.h"
#include "duo.h"
#include "figure.h"
#include "habits.h"
#include "missions.h"
#include "music.h"
#include "words.h"

// La vie du compagnon : ses envies, son humeur, ses souvenirs. Aucun appel au système : l'heure, la souris et la météo
// arrivent de l'extérieur, ce qui permet de tester une journée entière en une seconde.
// Distances en unités de dessin, temps en secondes.
namespace grib {

enum class Nature : std::uint8_t { Shy, Lively, Lazy, Drama };
Nature natureNamed(std::string_view name, std::uint32_t seed);  // « surprise » ou inconnu : au hasard, mais toujours le même

enum class Sky : std::uint8_t { Unknown, Clear, Cloudy, Rain, Snow };
enum class Snack : std::uint8_t { Cookie, Coffee, Apple, Melon, IceCream, Candy, Count };
enum class Ask : std::uint8_t { Hug, Compliment, Console, Scold, Ball, Dance, Juggle, Read, Draw, HighFive, Flip, Nap, Wake, Blanket, Hello, Music, Climb, Praise,
    Bubbles, Moonwalk, Magic, Spin, Float,      // les gestes de l'album
    Jig, Unwrap,                                // et ceux des cadeaux
    Inspect, Tidy, Hush, Wipe,                  // il sort sa loupe, sa baguette ; chut ; un coup de chiffon
    Study,
    PetLove, PetFeed, PetPlay, PetTrick };  // son animal
enum class Mood : std::uint8_t { Fine, Happy, Sad, Angry, Shy };

// L'application qu'on utilise, d'après son nom. Il fait comme nous.
enum class App : std::uint8_t { None, Code, Film, Game, Draw, Write, Call };

// Le dessus d'une fenêtre, là où il est visible. Les fenêtres bougent : il suit la sienne par son numéro.
struct Ledge {
    std::int64_t id = 0;
    float left = 0, right = 0;    // ce qu'on en voit
    float height = 0;             // au-dessus du bord de la barre
    float from = 0, to = 0;       // les deux côtés de la fenêtre, même cachés
    bool climbable = false;       // on voit son côté gauche, du bas jusqu'en haut
    bool climbRight = false;      // … et son côté droit
    float foot = 0;               // le bas de la fenêtre : 0 si elle touche la barre, sinon il saute pour l'attraper
    bool roof = false;            // trop près du haut de l'écran pour s'asseoir dessus : il ne fait que l'escalader
};

// Un autre compagnon, sur la barre ou sur une fenêtre.
struct Neighbour {
    float x = 0, height = 0;
    Note note = {};  // ce qu'il a à dire ; les deux doivent partager la même horloge, World::now
};

inline constexpr int kLevels = 5;
inline constexpr float kLevelAt[kLevels] = {0, 15, 45, 100, 200};

struct World {
    double now = 0;
    float left = 0, right = 2000;    // le bord sur lequel il marche
    float home = 1800;               // sa place
    float cursorX = 0, cursorY = 0;  // depuis le même bord, y vers le bas
    bool cursor = false;
    float idle = 0;  // depuis quand personne ne touche à l'ordinateur
    int minute = 12 * 60, month = 5, day = 15;
    int battery = -1;  // en %, -1 : pas de batterie
    bool charging = false;
    Sky sky = Sky::Unknown;
    float celsius = 1000;  // plus de 900 : inconnue
    bool seasonal = true;  // « vêtements du jour »
    bool mingles = true;   // il va vers ses voisins de lui-même
    bool concerts = true;  // il sort son instrument de temps en temps
    std::vector<Ledge> ledges;  // vide s'il n'a pas le droit d'y grimper
    std::vector<Neighbour> neighbours;
    int gifts = 0;              // combien de cadeaux d'amis sont arrivés sur cet ordinateur
    int me = 0;                 // son numéro, pour ses voisins ; 0 : il reste dans son coin
    float wall = 0;             // la hauteur du bord de l'écran, qu'il escalade s'il n'y a pas de fenêtre ; 0 : il n'y touche pas
    bool music = false;         // l'ordinateur joue de la musique
    double beat = 0;            // le nombre de temps battus, avec la fraction en cours
    float tempo = 0.5f;         // la durée d'un temps
    App app = App::None;
    bool studying = false;  // on travaille ensemble : il reste concentré
    bool busy = false;      // le processeur est au maximum
    bool ringing = false;   // un appel arrive
    bool muted = false;     // le micro est coupé : une petite pancarte le rappelle
    bool talking = false;   // son menu est ouvert : il reste là et il écoute
    bool climbs = true, listens = true;  // ce qu'il a le droit de faire : pas de mission impossible
    bool missions = true;                // le site s'en passe
};

// Ce dont il se souvient d'une fois à l'autre.
struct Memory {
    float friendship = 0;
    float spirits = 0;  // -1 triste, 1 content
    float anger = 0;    // 0 à 1
    bool sulking = false;
    int treasures = 0;
    int gift = 0;     // accessoire d'amitié porté, 0 : aucun
    int lastDay = 0;  // mois × 100 + jour du dernier bonjour
    int dressed = 0;      // le jour où on l'a habillé, de la même façon : il n'y ajoute rien jusqu'au lendemain
    int instrument = -1;  // celui qu'on lui a choisi ; -1 : un peu de tout

    int missionDay = 0;
    Goal mission[kMissions] = {};
    int progress[kMissions] = {};
    int stars = 0;
    int outfit = 0;  // la tenue de l'album qu'il porte, 0 : aucune

    Species pet = Species::None;
    int adopted = 0;  // un bit par espèce
    struct Pet {
        float care = 0;
        Dress dress;
    } pets[kSpecies];
    const Pet& petOf(Species species) const { return pets[species == Species::None ? 0 : int(species) - 1]; }

    struct Pal {
        int who = 0;
        float points = 0;
    };
    std::vector<Pal> pals;  // les autres compagnons qu'il connaît
    int bondWith(int who) const;  // 0 : timides, 1 : copains, 2 : meilleurs amis
    float pointsWith(int who) const;
    bool closer(int who, float points);  // vrai si leur amitié vient de grandir

    bool done(int index) const { return progress[index] >= stepsOf(mission[index]); }
    int doneToday() const;
    bool has(Species species) const { return species != Species::None && adopted >> (int(species) - 1) & 1; }
    bool mayAdopt() const;  // il reste une place pour un animal

    int level() const;  // 1 à 5
    std::string write() const;
    static Memory read(std::string_view text);
};

class Brain {
public:
    Brain(Nature nature, std::uint32_t seed, const Memory& memory);

    void start(const World& world);  // il arrive et dit bonjour
    void update(const World& world);

    // La souris, avec les mêmes règles sur le site et sous Windows.
    void press(float x, float y);
    void move(float x, float y);   // bouton enfoncé ou non
    void release();
    bool pressed() const { return pressed_; }
    bool busy() const { return held_ || act_.act == Act::Air || climbing(); }  // il n'entend pas ce qu'on lui demande

    void ask(Ask what);
    void feed(Snack snack);
    void perform(Instrument instrument);  // le lui donne, et il en joue
    void wearGift(int level);  // 0 pour l'enlever
    void wearOutfit(int number);  // 0 pour l'enlever
    void redress(const Look& before, const Look& after);  // on vient de changer ses vêtements
    void setNature(Nature nature) { nature_ = nature, settleManias(); }
    bool unlocked(Ask trick) const;
    void adopt(Species species);  // ou le rappelle, s'il l'a déjà
    void dressPet(Slot slot, int what, int tint);
    void surprisePet();  // un look tiré au hasard, parmi ce qui est ouvert
    bool mayWear(Slot slot, int what) const { return slot == Slot::Coat && what == kWrapped ? world_.gifts >= kJigGifts : memory_.stars >= starsFor(slot, what); }
    const Critter& critter() const { return critter_; }
    int takeNews();  // la surprise de l'album qui vient de s'ouvrir, une seule fois ; -1 : aucune
    // Avec un autre compagnon.
    const Note& note() const { return note_; }          // à montrer à ses voisins
    const Neighbour* company(bool free = true) const;               // celui avec qui il pourrait faire quelque chose
    void invite(std::optional<Family> family = {});     // on le lui demande
    std::optional<Duo> duo() const;                     // ce qu'ils font en ce moment
    int mate() const { return stage_ == Note::Quiet ? 0 : mate_; }
    bool leads() const { return lead_; }
    void leave();
    void zoomed(float ratio);  // l'unité a changé de taille à l'écran : il reste où il est

    const Pose& pose() const { return pose_; }
    const Wear& wear() const { return wear_; }
    float x() const { return x_; }
    float height() const { return height_; }  // au-dessus du bord
    bool muted() const { return world_.muted && act_.act != Act::Bye; }
    float face() const;                       // le milieu de son visage, au-dessus de ses pieds
    float sunk() const { return sunk_; }      // caché derrière la barre : rien ne se dessine sous le bord
    float time() const;  // pour ce qui bouge tout seul ; repart de zéro de temps en temps, sans que ça se voie
    bool gone() const { return gone_; }
    bool asleep() const;
    std::int64_t perch() const { return perch_ == kScreen ? 0 : perch_; }  // la fenêtre où il est, ou vers laquelle il va ; 0 : la barre
    bool away() const { return act_.act == Act::Walk || act_.act == Act::Run || roaming_; }
    Mood mood() const;
    const Memory& memory() const { return memory_; }
    // Une seule fois par phrase ; None s'il n'a rien à dire.
    Say takeWords();
    // Vrai une fois quand on l'a déposé ailleurs : x() devient sa place.
    bool takeMoved();
    Snack favourite() const;
    // Son concert du moment. `tune` est négatif quand il ne joue pas.
    struct Song {
        Instrument instrument = Instrument::Guitar;
        int tune = -1;
        float since = 0;  // secondes depuis la première note, négatif : il s'installe
        bool operator==(const Song& other) const { return instrument == other.instrument && tune == other.tune; }
    };
    Song song() const;

    enum class Act : std::uint8_t {
        Sit, Swing, Look, Yawn, Hum, Wave, Annoyed, Sulk, Petted, Hug, Shy, Sad, Scolded, Happy, Cheer, Eat, Drink, Refuse, Read, Draw, Juggle,
        Ball, Battery, Relief, Shiver, Hot, Startle, Blanket, Nap, Bed, WakeUp, Stand, Stretch, Dance, HighFive, Flip, Walk, Run, Show, Find,
        PopUp, Faint, Held, Air, Dizzy, Grumble, Butterfly, Gasp, Bye, Music,
        Groove, Work, Climb, Leap, Glide, Cling,
        Bubbles, Moonwalk, Magic, Spin, Float, Ring, Cuddle,
        Habit, HabitUp,  // une de ses petites habitudes, assis ou debout ; `to` dit laquelle
        Jig,  // la danse des cadeaux
        Beckon, Duo, DuoUp  // il attend son copain ; ils sont ensemble
    };
    Act act() const { return act_.act; }
    std::optional<Habit> habit() const;  // celle qu'il fait en ce moment
    bool fond(Habit habit) const { return manias_ >> int(habit) & 1; }  // c'est une de ses manies
    void indulge(Habit habit);           // qu'il le fasse maintenant

private:
    struct Step {
        Act act = Act::Sit;
        float seconds = 1;
        float to = 0;  // destination, numéro de ce qu'il mange, ou de l'air et de l'instrument
        Say say = Say::None;
    };
    void now(std::initializer_list<Step> steps);  // laisse tomber le reste
    void then(const Step& step) { plan_.push_back(step); }
    void begin(const Step& step);
    void next();
    void choose();
    void chooseRoaming();
    void chooseAloft();
    Step pastime();
    Step study(Say say);
    Step imitate();
    float beatIn(float soon) const;  // le temps de la musique dans un instant : son corps suit ses gestes avec un peu de retard
    void goHome(float slack = 30);
    bool climbNear(Say say);
    bool hop();
    bool outing();
    bool meet();
    void restFeet();
    bool sideFree(const Ledge& ledge, float side) const;
    bool climbScreen(Say say);
    Ledge screenEdge() const;
    bool taken(const Ledge& ledge, float x, float space) const;
    float roomOn(const Ledge& ledge, float x) const;
    void reachTop();
    void rideWindow();
    void fall(Say say);
    const Ledge* ledgeOf(std::int64_t id, float x) const;
    bool climbing() const { return act_.act == Act::Climb || act_.act == Act::Leap || act_.act == Act::Glide; }
    Step concert(Say say);
    void newMissions();
    void advance(Goal goal, int steps = 1);
    void countMinutes(float elapsed);
    void askPet(Ask what);
    void nurse(float points);
    void walkPet();
    // La place de chaque côté de lui, jusqu'au bout de l'écran ou de sa fenêtre.
    float roomLeft() const { return x_ - (aloft_ ? ledge_.left : world_.left); }
    float roomRight() const { return (aloft_ ? ledge_.right : world_.right) - x_; }
    void together();
    bool willing() const;
    bool sociable() const;
    void answer(const Neighbour& caller);
    const Neighbour* neighbour(int who) const;
    std::optional<grib::Duo> idea(const Neighbour& with, std::optional<Family> family);
    bool propose(const Neighbour& with, std::optional<Family> family);
    bool propose(const Neighbour& with, grib::Duo duo);
    float spot() const;
    float runway(float& way) const;
    const Ledge* shelfNear(float x, float& landing) const;
    void join();
    void partMate();
    void leftAlone(bool playing);
    void finishDuo();
    Part part() const;
    Song piece() const;
    void duoPoseNow(Pose& pose, float t) const;
    Step trick();
    void settleManias();
    float urge(Habit habit) const;  // son envie de le faire, à cette heure-ci ; 0 : pas question
    Step habitual();
    Step habitual(Habit habit) const;
    bool leftHanded(Habit habit) const;
    static Step trick(Ask what);
    void watchWorld();
    void hover(float x, bool pet);
    void tap();
    void blanketGone();
    void land(float speed);
    void befriend(float points);
    void feel(float spirits, float anger = 0);
    void say(Say what, float chance = 1);
    void dress();
    void showOff();
    Pose play(float t);
    void breathe(Pose& pose, float t);
    bool seated(Act act) const;
    bool cold() const;
    bool hot() const;
    bool night() const;
    bool chance(float p) { return random() < p; }
    float random();
    float between(float a, float b) { return a + (b - a) * random(); }

    Nature nature_;
    std::uint32_t seed_;
    Memory memory_;
    World world_;

    double born_ = 0, now_ = 0, actStart_ = 0;
    float step_ = 0;  // durée du dernier pas de temps
    Step act_;
    std::vector<Step> plan_;
    Pose pose_, speed_ = still();
    float blend_ = 0, blendFor_ = 0.2f;  // début d'un geste : il y entre plus doucement
    float pace_ = 0;                     // vitesse de marche
    float gliding_ = 0;                  // … et de sa glissade en arrière
    bool hop_ = false;
    Wear wear_;

    float x_ = 0, height_ = 0, sunk_ = 0, speedX_ = 0, speedY_ = 0, spin_ = 0;
    float gait_ = 0, facing_ = 1;
    int bounces_ = 0;
    float impact_ = 0;
    bool thrown_ = false;

    bool pressed_ = false, held_ = false, pulling_ = false;
    float pressX_ = 0, pressY_ = 0, gripX_ = 0, gripY_ = 0, cursorX_ = 0, cursorY_ = 0;
    float pull_ = 0;

    double lastTouch_ = 0, firstTap_ = 0, lastPet_ = -99, lastSnack_ = -999, lastTalk_ = -99, lastBattery_ = -9999, lastStand_ = 0, lastSky_ = -9999;
    double coffeeUntil_ = -1, blanketOff_ = -1, hoverAt_ = -9, nextBlink_ = 2, sulkSince_ = 0, calmAt_ = 0, lastBug_ = 0, petAt_ = -99, nextSong_ = 0;
    int taps_ = 0, snacks_ = 0, blanketPulls_ = 0;
    float hoverTurn_ = 0;
    int hoverWay_ = 0, hoverTurns_ = 0;

    static constexpr std::int64_t kScreen = -1;  // à la place d'une fenêtre : le bord de l'écran
    std::int64_t perch_ = 0, target_ = 0;  // la fenêtre où il est ou qu'il escalade, et celle où il veut aller
    bool aloft_ = false;                   // arrivé en haut
    Ledge ledge_;                          // sa fenêtre, à l'image d'avant
    float windSpeed_ = 0, slip_ = 0;  // vitesse de la fenêtre, et la sienne par rapport à elle
    float drift_ = 0;                 // de combien elle l'a emporté à cette image
    float side_ = 1, launch_ = 0;     // de quel côté est le mur, et la durée du saut pour l'attraper
    float startY_ = 0, mantle_ = 0;   // d'où part un saut ; son rétablissement en haut du mur
    double nextClimb_ = 0, nextEdge_ = 0, downAt_ = 0, appAt_ = 0, lastApp_ = -9999, lastHush_ = -9999, lastGroove_ = -9999, lastBusy_ = -9999;
    App app_ = App::None, seenApp_ = App::None;
    bool grooving_ = false, joined_ = false, fell_ = false;
    float songTime_ = 0;

    Critter critter_;
    bool petPressed_ = false;
    double petLove_ = -99, petFed_ = -999, petTalk_ = -99;
    double petPlayed_ = -99;
    int petMeals_ = 0, news_ = -1;
    bool petBig_ = false;
    float listened_ = 0, studied_ = 0;  // en secondes, pour les missions
    bool rang_ = false, thrownOnce_ = false;

    bool roaming_ = false, found_ = false, lowTold_ = false, gone_ = false, moved_ = false, started_ = false;
    Note note_;
    Note::Stage stage_ = Note::Quiet;
    int mate_ = 0, at_ = 0;
    grib::Duo duo_ = grib::Duo::Ball, lastDuos_[4] = {grib::Duo::Count, grib::Duo::Count, grib::Duo::Count, grib::Duo::Count};
    bool lead_ = false, onLeft_ = false, asked_ = false;
    Family wish_ = Family::Count;
    double stageAt_ = 0, heardAt_ = 0, playAt_ = 0, nextDuo_ = 0;
    float middle_ = 0, way_ = 1, reach_ = 0, lasting_ = 0;
    std::uint32_t luck_ = 0;
    std::uint64_t manias_ = 0;  // ses huit gestes préférés, un bit chacun
    Habit recent_[3] = {Habit::Count, Habit::Count, Habit::Count};
    bool mirrored_ = false, told_ = false;
    float cosy_ = 0;  // couverture sur les épaules, 0 à 1
    float gazeX_ = 0, gazeY_ = 0, gazeTurn_ = 0, sway_ = 0, lastX_ = 0;
    float from_ = 0;  // d'où part sa marche
    Say words_ = Say::None;
    std::uint32_t random_;
};

// Il joue de son instrument, `t` secondes après l'avoir sorti.
void musicPose(Pose& pose, const Brain::Song& piece, float t, float life);

// Le dessin du moment : tenue du jour, tremblement du trait, et rien sous le bord quand il est derrière la barre.
void drawMuted(Pen& pen, float x, float y);
void drawScene(Raster& raster, const Look& look, const Brain& brain, float scale, float ox, float oy);

}  // namespace grib
