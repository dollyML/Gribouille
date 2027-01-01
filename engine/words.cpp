#include "words.h"

namespace grib {
namespace {

struct Line {
    Say say;
    std::string_view fr, en;
};

constexpr Line kLines[] = {
    {Say::Hello, "Coucou !", "Hi there!"},
    {Say::Hello, "Me revoilà !", "I'm back!"},
    {Say::Hello, "Tu m'as manqué !", "I missed you!"},
    {Say::Morning, "Bon matin !", "Good morning!"},
    {Say::Morning, "Bien dormi ?", "Sleep well?"},
    {Say::Evening, "Bonsoir !", "Good evening!"},
    {Say::NewYear, "Bonne année !", "Happy New Year!"},
    {Say::Ouch, "Hé !", "Hey!"},
    {Say::Ouch, "Aïe !", "Ouch!"},
    {Say::Ouch, "Ça chatouille !", "That tickles!"},
    {Say::Stop, "Arrête !", "Stop it!"},
    {Say::Stop, "Encore ?!", "Again?!"},
    {Say::Sulking, "Je boude.", "I'm sulking."},
    {Say::Sulking, "Hmpf.", "Hmph."},
    {Say::Forgiven, "Bon… d'accord.", "Fine… okay."},
    {Say::Forgiven, "Je te pardonne !", "I forgive you!"},
    {Say::Petted, "Hihi !", "Hehe!"},
    {Say::Petted, "Encore !", "More!"},
    {Say::Petted, "C'est doux…", "So nice…"},
    {Say::PettedAsleep, "Mmm…", "Mmm…"},
    {Say::Compliment, "Oh… merci !", "Oh… thanks!"},
    {Say::Compliment, "Moi ? Vraiment ?", "Me? Really?"},
    {Say::Scolded, "Pardon…", "Sorry…"},
    {Say::Scolded, "J'ai rien fait…", "I did nothing…"},
    {Say::Consoled, "Ça va mieux.", "I feel better."},
    {Say::Consoled, "Merci d'être là.", "Thanks for being here."},
    {Say::Hug, "Gros câlin !", "Big hug!"},
    {Say::Yum, "Miam !", "Yum!"},
    {Say::Yum, "Merci !", "Thank you!"},
    {Say::Favourite, "Mon préféré !!", "My favourite!!"},
    {Say::Yuck, "Beurk…", "Yuck…"},
    {Say::Full, "J'ai trop mangé…", "I'm so full…"},
    {Say::Coffee, "ÉNERGIE !", "ENERGY!"},
    {Say::Cold, "Brrr…", "Brrr…"},
    {Say::Cold, "Il fait froid…", "It's cold…"},
    {Say::Blanket, "Hé ! Ma couverture !", "Hey! My blanket!"},
    {Say::Blanket, "J'étais si bien…", "I was so cosy…"},
    {Say::BlanketAgain, "Rends-la-moi !", "Give it back!"},
    {Say::Hot, "Quelle chaleur…", "It's so hot…"},
    {Say::Rain, "Il pleut !", "It's raining!"},
    {Say::Snow, "De la neige !", "Snow!"},
    {Say::Sunny, "Quel beau soleil !", "What a sunny day!"},
    {Say::BatteryLow, "La batterie baisse…", "Battery's getting low…"},
    {Say::BatteryEmpty, "Vite, le chargeur !", "Quick, the charger!"},
    {Say::Charging, "Ouf, sauvés !", "Phew, saved!"},
    {Say::Caught, "Je n'ai pas bougé !", "I didn't move!"},
    {Say::Caught, "Oh ! Te revoilà !", "Oh! You're back!"},
    {Say::Treasure, "Regarde ce que j'ai trouvé !", "Look what I found!"},
    {Say::Butterfly, "Chut…", "Shh…"},
    {Say::ButterflyGone, "Oh… il est parti.", "Oh… it flew away."},
    {Say::Wheee, "Wouhouuu !", "Wheee!"},
    {Say::Dizzy, "Ça tourne…", "So dizzy…"},
    {Say::LandedSoft, "J'aime bien ici.", "I like it here."},
    {Say::HighFive, "Tape là !", "High five!"},
    {Say::HighFiveYes, "Ouais !!", "Yeah!!"},
    {Say::HighFiveMissed, "Ma main est lourde…", "My arm is tired…"},
    {Say::Dance, "On danse !", "Let's dance!"},
    {Say::Flip, "Regarde ça !", "Watch this!"},
    {Say::LevelUp, "On est encore plus amis !", "We're even better friends!"},
    {Say::SleepyNight, "Il est tard, non ?", "It's late, isn't it?"},
    {Say::SleepyNight, "On va dormir ?", "Bedtime?"},
    {Say::WakeUp, "Bien dormi !", "Good nap!"},
    {Say::Grumpy, "Je dormais…", "I was sleeping…"},
    {Say::Faint, "Je me meurs…", "I'm dying…"},
    {Say::Faint, "Adieu, monde cruel…", "Farewell, cruel world…"},
    {Say::Startled, "Oh !", "Oh!"},
    {Say::Play, "On joue !", "Let's play!"},
    {Say::Reading, "Bon livre !", "Good book!"},
    {Say::Drawing, "C'est toi !", "It's you!"},
    {Say::Gift, "Ça me va bien ?", "Does it suit me?"},
    {Say::Concert, "Un petit concert !", "A little concert!"},
    {Say::Concert, "Celle-là est pour toi.", "This one is for you."},
    {Say::Applause, "Merci, merci !", "Thank you, thank you!"},
    {Say::Applause, "Ça t'a plu ?", "Did you like it?"},
    {Say::Climb, "Je grimpe !", "Up I go!"},
    {Say::NoWindow, "Je ne vois pas de fenêtre où grimper.", "I can't see a window to climb."},
    {Say::OnTop, "Belle vue !", "What a view!"},
    {Say::OnTop, "Je vois tout d'ici !", "I can see everything!"},
    {Say::Careful, "Doucement !", "Easy!"},
    {Say::Careful, "Ça bouge !", "It's moving!"},
    {Say::WindowGone, "Ma fenêtre !", "My window!"},
    {Say::WindowGone, "Aaah !", "Aaah!"},
    {Say::Groove, "J'adore ce son !", "I love this song!"},
    {Say::Groove, "Monte le son !", "Turn it up!"},
    {Say::Code, "On code !", "Let's code!"},
    {Say::Film, "J'ai le popcorn !", "I've got popcorn!"},
    {Say::Game, "On va gagner !", "We're going to win!"},
    {Say::Paint, "On dessine !", "Let's draw!"},
    {Say::Write, "Je prends des notes.", "I'm taking notes."},
    {Say::Call, "Chut, je me tais.", "Shh, I'll be quiet."},
    {Say::Busy, "Ton PC travaille fort !", "Your PC is working hard!"},
    {Say::Study, "Au travail !", "Let's get to work!"},
    {Say::StudyDone, "Bravo ! On fait une pause ?", "Well done! Time for a break?"},
    {Say::Bye, "Au revoir !", "Goodbye!"},
    {Say::Bye, "À bientôt !", "See you soon!"},
};

}  // namespace

std::string_view words(Say say, bool french, std::uint32_t turn) {
    std::uint32_t count = 0;
    for (const Line& line : kLines) count += line.say == say;
    if (!count) return {};
    turn %= count;
    for (const Line& line : kLines)
        if (line.say == say && turn-- == 0) return french ? line.fr : line.en;
    return {};
}

}  // namespace grib
