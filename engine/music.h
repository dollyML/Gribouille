#pragma once
#include <cstdint>
#include <vector>

// Ses petits concerts : les airs, le moment de chaque note (pour ses mains) et le son, fabriqué note par note.
// Les airs sont traditionnels ou assez vieux pour appartenir à tout le monde.
namespace grib {

enum class Instrument : std::uint8_t { Guitar, Piano, Drum, Flute, Violin, Trumpet, Count };
inline constexpr int kInstruments = int(Instrument::Count);
inline constexpr int kTunes = 6;  // le dernier, seulement en décembre

struct Beat {
    int index = -1;      // numéro de la note en cours, -1 : aucune
    float since = 99;    // secondes depuis qu'elle a commencé
    float length = 1;    // combien de temps elle dure
    float height = 0.5f;  // de grave (0) à aigu (1)
};
Beat beatAt(Instrument instrument, int tune, float t);
float lengthOf(Instrument instrument, int tune);  // en secondes

inline constexpr int kSampleRate = 22050;
// Le concert entier, en mono. Le volume reste celui d'une musique d'ambiance.
std::vector<std::int16_t> recorded(Instrument instrument, int tune);

}  // namespace grib
