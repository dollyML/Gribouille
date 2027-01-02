#pragma once
#include "pen.h"
#include "pose.h"

// Son animal à lui. Il a sa petite vie : il le suit, grimpe sur sa tête quand ça bouge, mange, joue et dort contre lui.
// Il grandit quand on s'en occupe, et chaque taille lui apprend un tour. On le choisit, on le colore et on l'habille.
namespace grib {

enum class Species : std::uint8_t { None, Cat, Dog, Rabbit, Hamster, Fox, Panda, Penguin, Owl, Turtle, Axolotl, Unicorn, Dragon };
inline constexpr int kSpecies = 12, kStages = 3;
inline constexpr float kGrownAt[kStages] = {0, 12, 40};  // les soins qu'il faut pour grandir

float roll(std::uint32_t& state);  // un tirage de 0 à 1 ; `state` ne doit pas être nul

// Ce qu'on choisit pour lui. Zéro : rien, ou sa première couleur.
enum class Slot : std::uint8_t { Coat, Pattern, Hat, Glasses, Neck, Back };
inline constexpr int kSlots = 6, kTints = 10;
inline constexpr int kChoices[kSlots] = {13, 8, 12, 8, 8, 8};
struct Dress {
    std::uint8_t what[kSlots] = {}, tint[kSlots] = {};  // teinte zéro : la couleur d'origine
    int of(Slot slot) const { return what[int(slot)]; }
    bool operator==(const Dress&) const = default;
};
Dress natural(Species species);  // comme il arrive
Color tintOf(int tint);
const char* speciesName(Species species, bool french);
const char* choiceName(Slot slot, int what, bool french);
int starsFor(Slot slot, int what);  // les étoiles qu'il faut pour l'avoir ; 0 : tout le monde l'a
Dress surprising(std::uint32_t& state, int stars);  // un look tiré au hasard, parmi ce qui est ouvert

// Ce que l'animal sait de son maître, à chaque image. Tout part des pieds du maître, y vers le haut.
struct Around {
    double now = 0;
    float step = 0;
    float x = 0;       // où est le maître
    float drift = 0;   // de combien la fenêtre qui les porte vient de bouger
    float pace = 0;    // à quelle vitesse il marche
    float facing = 1;
    Pose pose;
    bool carried = false;  // il grimpe, saute, court ou vole : l'animal s'accroche
    bool gliding = false;  // sous le parapluie : il le tient sous le bras
    bool still = false;    // il vient d'apparaître : l'animal est déjà là
    bool asleep = false, lying = false;
    bool sad = false;
    float roomLeft = 1000, roomRight = 1000;  // jusqu'au bout de la barre ou de la fenêtre
    bool cursor = false;
    float cursorX = 0, cursorY = 0;
    bool music = false;
    double beat = 0;
};

class Critter {
public:
    enum class Do : std::uint8_t { Rest, Look, Groom, Nap, Eat, Love, Play, Trick, BigTrick, Grow };

    void become(Species species, const Dress& dress, float care);  // « None » : il n'en a pas
    explicit operator bool() const { return species_ != Species::None; }
    Species species() const { return species_; }
    const Dress& dress() const { return dress_; }
    int stage() const { return stage_; }
    Do doing() const { return do_; }
    float offset() const { return x_; }
    float height() const { return y_; }
    bool riding() const { return where_ == Where::Ride; }
    bool flying() const { return where_ == Where::Fly; }
    bool asleep() const { return do_ == Do::Nap; }

    void update(const Around& around);
    bool touches(float x, float y) const;  // y vers le haut, depuis les pieds du maître
    void begin(Do what, float seconds, double now);

    void draw(Pen& pen, float time) const;

private:
    enum class Where : std::uint8_t { Ground, Ride, Fly };
    // Les nombres de sa pose ; on glisse de l'un à l'autre.
    struct Shape {
        float walk = 0, curl = 0, rear = 0;  // assis ; à quatre pattes, roulé en boule, debout sur ses pattes arrière
        float headX = 0, headY = 0, tilt = 0;
        float open = 1, joy = 0, mouth = 0, puff = 0, paw = 0;
        float lookX = 0, lookY = 0;
        float ears = 0, tuck = 0;  // les oreilles sur les yeux ; rentré dans sa carapace
        // Ceux-là suivent le geste à la lettre : ils font des tours entiers.
        float roll = 0, hop = 0, slide = 0, turn = 0, face = 0;
    };
    Shape wanted(const Around& around, float t) const;
    void play(Shape& shape, float t, float in) const;
    void trick(Shape& shape, float t, float in) const;
    void choose(const Around& around);
    float random();
    float ink() const;
    void behind(Pen& pen, float time) const;  // queue, ailes, cape
    void body(Pen& pen, float time) const;
    void head(Pen& pen, float time) const;
    void ears(Pen& pen, float time, bool front) const;
    void toys(Pen& pen, float time, bool front) const;
    Pt trunk() const;      // le milieu du tronc
    Pt trunkSize() const;  // ses deux rayons
    Pt headAt() const;

    Species species_ = Species::None;
    Dress dress_;
    int stage_ = 0;
    float size_ = 0;  // grandit en douceur
    Do do_ = Do::Rest;
    double start_ = 0, now_ = 0;
    float seconds_ = 2;
    Where where_ = Where::Ground;
    float x_ = 50, y_ = 0, angle_ = 0;
    float fromX_ = 0, fromY_ = 0, jump_ = 1;  // le bond vers son nouvel endroit
    float side_ = 1, way_ = -1;               // de quel côté de son maître ; où il regarde
    float gait_ = 0, speed_ = 0, lastX_ = 0;
    bool placed_ = false;
    Shape shape_;
    float wing_ = 0;
    std::uint32_t random_ = 2463534242u;
};

// Un animal tout seul, assis, pour les boutons et les vignettes. Sa hauteur compte ses oreilles et son chapeau.
void drawCritter(Pen& pen, Species species, const Dress& dress, int stage, float time = 0);
float critterHeight(Species species, const Dress& dress, int stage);
float critterFace(Species species, int stage);  // à quelle hauteur sont ses yeux

// La garde-robe, dans le repère de la tête ou du tronc.
struct Coat {
    Color fur, belly, dark;  // le poil, le ventre, et la troisième couleur : taches, crinière, carapace…
};
Coat coatOf(Species species, int coat);
inline constexpr int kRainbow = 9, kGalaxy = 10, kGolden = 11, kWrapped = 12;  // les trois pelages de l'album, et celui des cadeaux
void drawPetHat(Pen& pen, int hat, int tint, float ink, float look, float sway, float time);
void drawPetGlasses(Pen& pen, int glasses, int tint, float ink, float look, float eyes);
void drawPetNeck(Pen& pen, int neck, int tint, float ink, float sway);

}  // namespace grib
