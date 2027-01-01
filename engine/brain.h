#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "figure.h"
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
enum class Ask : std::uint8_t { Hug, Compliment, Console, Scold, Ball, Dance, Juggle, Read, Draw, HighFive, Flip, Nap, Wake, Blanket, Hello, Music };
enum class Mood : std::uint8_t { Fine, Happy, Sad, Angry, Shy };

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
    bool concerts = true;  // il sort son instrument de temps en temps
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
    int instrument = -1;  // celui qu'on lui a choisi ; -1 : un peu de tout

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

    void ask(Ask what);
    void feed(Snack snack);
    void perform(Instrument instrument);  // le lui donne, et il en joue
    void wearGift(int level);  // 0 pour l'enlever
    void leave();
    void zoomed(float ratio);  // l'unité a changé de taille à l'écran : il reste où il est

    const Pose& pose() const { return pose_; }
    const Wear& wear() const { return wear_; }
    float x() const { return x_; }
    float height() const { return height_; }  // au-dessus du bord
    float sunk() const { return sunk_; }      // caché derrière la barre : rien ne se dessine sous le bord
    float time() const;  // pour ce qui bouge tout seul ; repart de zéro de temps en temps, sans que ça se voie
    bool gone() const { return gone_; }
    bool asleep() const;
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
        PopUp, Faint, Held, Air, Dizzy, Grumble, Butterfly, Gasp, Bye, Music
    };
    Act act() const { return act_.act; }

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
    Step concert(Say say);
    void watchWorld();
    void hover(float x);
    void tap();
    void blanketGone();
    void land(float speed);
    void befriend(float points);
    void feel(float spirits, float anger = 0);
    void say(Say what, float chance = 1);
    void dress();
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

    bool roaming_ = false, found_ = false, lowTold_ = false, gone_ = false, moved_ = false, started_ = false;
    float cosy_ = 0;  // couverture sur les épaules, 0 à 1
    float gazeX_ = 0, gazeY_ = 0, gazeTurn_ = 0, sway_ = 0, lastX_ = 0;
    float from_ = 0;  // d'où part sa marche
    Say words_ = Say::None;
    std::uint32_t random_;
};

// Le dessin du moment : tenue du jour, tremblement du trait, et rien sous le bord quand il est derrière la barre.
void drawScene(Raster& raster, const Look& look, const Brain& brain, float scale, float ox, float oy);

}  // namespace grib
