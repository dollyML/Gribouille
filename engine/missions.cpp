#include "missions.h"

#include <algorithm>

#include "brain.h"

namespace grib {
namespace {

struct Task {
    Goal goal;
    int steps;
    const char *fr, *en;
};
constexpr Task kTasks[] = {
    {Goal::Hug, 1, "Fais-lui un câlin", "Give them a hug"},
    {Goal::Snack, 1, "Donne-lui à manger", "Feed them"},
    {Goal::Dance, 1, "Fais-le danser", "Make them dance"},
    {Goal::Stroke, 3, "Caresse-le avec la souris", "Stroke them with the mouse"},
    {Goal::Compliment, 1, "Dis-lui bravo", "Tell them well done"},
    {Goal::Draw, 1, "Demande-lui un dessin", "Ask for a drawing"},
    {Goal::Nap, 1, "Envoie-le faire dodo", "Put them down for a nap"},
    {Goal::Ball, 1, "Joue au ballon avec lui", "Play ball with them"},
    {Goal::Juggle, 1, "Fais-le jongler", "Make them juggle"},
    {Goal::Read, 1, "Donne-lui un livre", "Give them a book"},
    {Goal::Favourite, 1, "Trouve sa collation préférée", "Find their favourite snack"},
    {Goal::Throw, 1, "Attrape-le et lance-le", "Pick them up and throw them"},
    {Goal::Climb, 1, "Fais-le grimper", "Send them climbing"},
    {Goal::Ride, 1, "Pose-le sur une fenêtre", "Set them down on a window"},
    {Goal::Concert, 1, "", ""},
    {Goal::HighFive, 1, "Tape-lui dans la main", "Give them a high five"},
    {Goal::Flip, 1, "Demande-lui un salto", "Ask for a backflip"},
    {Goal::MakeUp, 1, "Fais-le bouder, puis console-le", "Make them sulk, then comfort them"},
    {Goal::Care, 2, "Occupe-toi de son animal", "Look after their pet"},
    {Goal::PetPlay, 1, "Joue avec son animal", "Play with their pet"},
    {Goal::PetDress, 1, "Change le look de son animal", "Give their pet a new look"},
    {Goal::Wear, 1, "Mets-lui une tenue de l’album", "Dress them from the album"},
    {Goal::Rare, 1, "Demande-lui un geste de l’album", "Ask for a move from the album"},
    {Goal::Listen, 5, "Écoutez 5 minutes de musique", "Listen to 5 minutes of music"},
    {Goal::Study, 15, "Étudie 15 minutes avec lui", "Study with them for 15 minutes"},
    {Goal::Treasure, 1, "Laisse-le chercher un trésor", "Let them look for treasure"},
};
static_assert(std::size(kTasks) == std::size_t(Goal::Count));

constexpr int dress(Slot slot, int what) { return int(slot) * 100 + what; }
constexpr Reward kAlbum[] = {
    {3, Prize::Pet, 1, "Un animal", "A pet"},
    {6, Prize::Trick, int(Ask::Bubbles), "Bulles", "Bubbles"},
    {9, Prize::Outfit, 1, "Pirate", "Pirate"},
    {12, Prize::Trick, int(Ask::Moonwalk), "Moonwalk", "Moonwalk"},
    {15, Prize::Pet, 2, "2e animal", "2nd pet"},
    {18, Prize::Outfit, 2, "Astronaute", "Astronaut"},
    {21, Prize::Dress, dress(Slot::Hat, 11), "Couronne", "Crown"},
    {25, Prize::Trick, int(Ask::Magic), "Magie", "Magic"},

    {29, Prize::Outfit, 3, "Magicien", "Wizard"},
    {33, Prize::Pet, 3, "3e animal", "3rd pet"},
    {37, Prize::Dress, dress(Slot::Coat, kRainbow), "Arc-en-ciel", "Rainbow"},
    {41, Prize::Trick, int(Ask::Spin), "Toupie", "Headspin"},
    {45, Prize::Outfit, 4, "Héros", "Hero"},
    {50, Prize::Pet, 4, "4e animal", "4th pet"},
    {55, Prize::Dress, dress(Slot::Back, 7), "Ailes", "Wings"},
    {60, Prize::Trick, int(Ask::Float), "Lévitation", "Levitation"},

    {65, Prize::Outfit, 5, "Chevalier", "Knight"},
    {70, Prize::Pet, 5, "5e animal", "5th pet"},
    {75, Prize::Dress, dress(Slot::Coat, kGalaxy), "Galaxie", "Galaxy"},
    {80, Prize::Outfit, 6, "Dragon", "Dragon"},
    {85, Prize::Dress, dress(Slot::Coat, kGolden), "Pelage d’or", "Gold coat"},
    {90, Prize::Outfit, 7, "Ange", "Angel"},
    {95, Prize::Outfit, 8, "Légende", "Legend"},
    {100, Prize::Pet, kSpecies, "Tous !", "All pets!"},
};
static_assert(std::size(kAlbum) == kRewards);

Item item(std::string_view name, std::uint32_t main, std::uint32_t second) { return {key(name), rgb(main), rgb(second)}; }

}  // namespace

int stepsOf(Goal goal) { return kTasks[std::min(int(goal), int(Goal::Count) - 1)].steps; }

std::string missionText(Goal goal, int day, bool french) {
    if (goal == Goal::Concert) {
        constexpr const char* kPlay[][2] = {{"de la guitare", "the guitar"}, {"du piano", "the piano"}, {"des tambours", "the drums"}, {"de la flûte", "the flute"}, {"du violon", "the violin"}, {"de la trompette", "the trumpet"}};
        const auto& name = kPlay[day % kInstruments];
        return french ? std::string("Fais-lui jouer ") + name[0] : std::string("Have them play ") + name[1];
    }
    const Task& task = kTasks[std::min(int(goal), int(Goal::Count) - 1)];
    return french ? task.fr : task.en;
}

const Reward& reward(int index) { return kAlbum[std::clamp(index, 0, kRewards - 1)]; }

const Thanks& thanks(int index) {
    static constexpr Thanks kAll[kThanks] = {
        {kBowGifts, "Un ruban", "A bow"},
        {kSurpriseGifts, "Il déballe une surprise", "Unwraps a surprise"},
        {kBoxGifts, "Chapeau cadeau", "Gift box hat"},
        {kWrapGifts, "Tenue « Emballé »", "“All wrapped up” outfit"},
        {kJigGifts, "La danse des cadeaux", "The gift dance"},
    };
    return kAll[std::clamp(index, 0, kThanks - 1)];
}

int giftsFor(int outfit) { return outfit == 9 ? kBowGifts : outfit == 10 ? kBoxGifts : kWrapGifts; }

int petsAllowed(int stars) {
    int allowed = 0;
    for (const Reward& r : kAlbum) if (r.prize == Prize::Pet && stars >= r.stars) allowed = r.what;
    return allowed;
}

Wear outfit(int number) {
    Wear w;
    switch (number) {
        case 1: w.hat = item("pirate", 0x35303d, 0xffffff), w.glasses = item("eyepatch", 0x2c2a35, 0x2c2a35), w.top = item("stripes", 0xffffff, 0xe5243b); break;
        case 2: w.hat = item("helmet", 0xffffff, 0x3f7de0), w.top = item("space", 0xf4f6fb, 0xff8a3d); break;
        case 3: w.hat = item("wizard", 0x5a3fd0, 0xffc933), w.top = item("robe", 0x5a3fd0, 0xffc933); break;
        case 4: w.glasses = item("goggles", 0xe5243b, 0xffc933), w.top = item("cape", 0x3f7de0, 0xffc933), w.back = item("cape", 0xe5243b, 0xffc933); break;
        case 5: w.hat = item("knight", 0xb9c3d3, 0xe5243b), w.top = item("armor", 0xb9c3d3, 0xffc933), w.back = item("sword", 0xb9c3d3, 0xb5622a); break;
        case 6: w.hat = item("horns", 0xe5243b, 0xffc933), w.top = item("hoodie", 0x3f9c55, 0xfff2b8), w.back = item("batwings", 0x3f9c55, 0x2c2a35); break;
        case 7: w.hat = item("halo", 0xffc933, 0xffffff), w.top = item("sweater", 0xffffff, 0xffe9a3), w.back = item("wings", 0xffffff, 0xffe9a3); break;
        case 8: w.hat = item("tophat", 0xffc933, 0x2c2a35), w.glasses = item("starglasses", 0xffc933, 0xffc933), w.top = item("tuxedo", 0x2c2a35, 0xffc933), w.back = item("cape", 0xffc933, 0xffffff); break;
        case 9: w.hat = item("bow", 0xe5243b, 0xffc933); break;
        case 10: w.hat = item("giftbox", 0xff8fab, 0xffc933); break;
        case 11: w.hat = item("giftbox", 0xe5243b, 0xffc933), w.top = item("giftwrap", 0xe5243b, 0xffc933); break;
        default: break;
    }
    return w;
}

Wear gift(int level) {
    Wear w;
    switch (level) {
        case 2: w.neck = item("bowtie", 0xe5243b, 0xffc933); break;
        case 3: w.glasses = item("starglasses", 0xff6f91, 0xffc933); break;
        case 4: w.back = item("cape", 0x7a4dff, 0xffc933); break;
        case 5: w.hat = item("crown", 0xffc933, 0xe5243b); break;
        default: break;
    }
    return w;
}

}  // namespace grib
