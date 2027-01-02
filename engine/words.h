#pragma once
#include <cstdint>
#include <string_view>

// Ce qu'il dit, en français et en anglais. Il parle peu : surtout quand on s'occupe de lui.
namespace grib {

enum class Say : std::uint8_t {
    None, Hello, Morning, Evening, NewYear, Ouch, Stop, Sulking, Forgiven, Petted, PettedAsleep, Compliment, Scolded, Consoled, Hug,
    Yum, Favourite, Yuck, Full, Coffee, Cold, Blanket, BlanketAgain, Hot, Rain, Snow, Sunny, BatteryLow, BatteryEmpty, Charging,
    Caught, Treasure, Butterfly, ButterflyGone, Wheee, Dizzy, LandedSoft, HighFive, HighFiveYes, HighFiveMissed, Dance, Flip, LevelUp,
    SleepyNight, WakeUp, Grumpy, Faint, Startled, Play, Reading, Drawing, Gift, Concert, Applause, Climb, NoWindow, OnTop, Careful, WindowGone, Groove, Code, Film, Game, Paint, Write, Call, Busy, Study, StudyDone, Star, AllDone, Unlocked, Outfit, Bubbles, Moonwalk, Magic, Spin, Float, Jig, Ring, NewPet, PetLove, PetFed, PetPlay, PetTrick, PetFull, PetGrew, PetLittle,
    Selfie, Hallo, Mirror, Solved, PaperPlane, Cards, PushUps, Sneeze, Hiccups, Counting, Diary, Fly, NodOff, Wish, Saucer, Egg, Surprise,
    Catch, Hands, Race, Chess, Wrestle, LeapFrog, DuoConcert, DuoDance, Secret, Video, Biscuit, Umbrella, Comfort, Tickle, Boost, Invite, MateBusy, MateGone, Pals, BestPals, Bye, Count
};

// `turn` choisit une variante. Renvoie du texte UTF-8.
std::string_view words(Say say, bool french, std::uint32_t turn);

}  // namespace grib
