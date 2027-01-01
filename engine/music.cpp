#include "music.h"

#include <algorithm>
#include <cmath>
#include <string_view>

namespace grib {
namespace {

constexpr float kTurn = 6.2831853f;
constexpr float kStep = 0.2f;  // une case, soit une demi-noire
constexpr float kRing = 0.7f;  // la dernière note s'éteint

// Une lettre par case : x y z sous le do, c d e f g a b, puis C D E au-dessus ; un tiret prolonge la note.
constexpr std::string_view kSongs[kTunes] = {
    "c-c-c-d-e---d---c-e-d-d-c-------c-c-c-d-e---d---c-e-d-d-c-------",  // Au clair de la lune
    "c-d-e-c-c-d-e-c-e-f-g---e-f-g---gagfe-c-gagfe-c-c-x-c---c-x-c---",  // Frère Jacques
    "e-e-f-g-g-f-e-d-c-c-d-e-e--dd---e-e-f-g-g-f-e-d-c-c-d-e-d--cc---",  // L'hymne à la joie
    "c-c-g-g-a-a-g---f-f-e-e-d-d-c---g-g-f-f-e-e-d---f-f-e-e-d-d-c---",  // Ah ! vous dirai-je, maman
    "c-c-c---d-d-d---e-f-g-c-z-c-d-x-c-c-c---d-d-d---e-f-g-c-d-z-c---",  // Sur le pont d'Avignon
    "e-e-e---e-e-e---e-g-c--de-------f-f-f--ff-e-e-eeg-g-f-d-c-------",  // Vive le vent
};
// Pour le tambour : o au milieu de la peau, t sur le bord.
constexpr std::string_view kRhythms[] = {
    "ot-to-t-ot-to-t-ot-to-t-ot-tottt",
    "o-ttotttotototttto-ttotttottotttto",
    "oo-t-ottoo-t-ottoo-t-ottooot-tot",
};
constexpr std::string_view kScale = "xyzcdefgabCDE";
constexpr int kSemitones[] = {-5, -3, -1, 0, 2, 4, 5, 7, 9, 11, 12, 14, 16};

std::string_view songOf(Instrument instrument, int tune) {
    if (instrument == Instrument::Drum) return kRhythms[std::size_t(tune) % std::size(kRhythms)];
    return kSongs[std::size_t(tune) % kTunes];
}
int timesOf(Instrument instrument) { return instrument == Instrument::Drum ? 2 : 1; }
bool held(char c) { return c == '-'; }

// Quelques harmoniques suffisent à reconnaître un instrument ; une table évite de recalculer chaque sinus.
struct Timbre {
    float table[1025];
    explicit Timbre(std::initializer_list<float> harmonics) {
        for (int i = 0; i <= 1024; ++i) {
            table[i] = 0;
            int n = 1;
            for (const float level : harmonics) table[i] += level * std::sin(kTurn * float(i) * float(n++) / 1024);
        }
    }
    float at(float phase) const {
        const float x = (phase - std::floor(phase)) * 1024;
        const int i = int(x);
        return table[i] + (table[i + 1] - table[i]) * (x - float(i));
    }
};

class Recorder {
public:
    explicit Recorder(float seconds) : sound_(std::size_t(seconds * kSampleRate) + 1) {}

    template <class Wave>
    void add(float from, float seconds, Wave&& wave) {
        const std::size_t first = std::size_t(from * kSampleRate), count = std::size_t(seconds * kSampleRate);
        for (std::size_t i = 0; i < count && first + i < sound_.size(); ++i) sound_[first + i] += wave(float(i) / kSampleRate);
    }
    // Corde pincée : un petit bruit qui tourne en rond et s'adoucit à chaque tour.
    void pluck(float from, float seconds, float pitch) {
        std::vector<float> string(std::size_t(kSampleRate / pitch));
        for (float& x : string) x = noise();
        for (int pass = 0; pass < 2; ++pass)
            for (std::size_t i = 1; i < string.size(); ++i) string[i] = (string[i] + string[i - 1]) / 2;
        // La corde compte un nombre entier de cases : on la lit un rien plus vite ou plus lentement pour qu'elle sonne juste.
        const float pace = pitch * (float(string.size()) + 0.5f) / kSampleRate;
        std::size_t i = 0;
        float before = 0, after = 0, part = 1;
        add(from, seconds, [&](float t) {
            for (part += pace; part >= 1; --part) {
                const std::size_t next = i + 1 < string.size() ? i + 1 : 0;
                before = after, after = string[i];
                string[i] = (string[i] + string[next]) * 0.4985f;
                i = next;
            }
            return (before + (after - before) * part) * std::min(1.f, (seconds - t) * 20);
        });
    }
    float noise() {
        seed_ = seed_ * 1664525 + 1013904223;
        return float(seed_ >> 8) / 8388608.f - 1;
    }
    std::vector<std::int16_t> finish() {
        // Un soupçon d'écho, comme dans une petite pièce.
        const std::size_t late = kSampleRate * 11 / 100;
        for (std::size_t i = late; i < sound_.size(); ++i) sound_[i] += sound_[i - late] * 0.16f;
        // Tous les instruments à la même force, et jamais plus haut qu'une musique d'ambiance.
        float loudest = 0.001f, energy = 0;
        for (const float x : sound_) loudest = std::max(loudest, std::fabs(x)), energy += x * x;
        const float gain = std::min(1300 / std::sqrt(energy / float(sound_.size()) + 1e-6f), 9000 / loudest);
        std::vector<std::int16_t> out(sound_.size());
        const float fade = kSampleRate * 0.25f;
        for (std::size_t i = 0; i < out.size(); ++i) out[i] = std::int16_t(sound_[i] * gain * std::min(1.f, float(out.size() - 1 - i) / fade));
        return out;
    }

private:
    std::vector<float> sound_;
    std::uint32_t seed_ = 7;
};

}  // namespace

float lengthOf(Instrument instrument, int tune) { return float(songOf(instrument, tune).size()) * float(timesOf(instrument)) * kStep; }

Beat beatAt(Instrument instrument, int tune, float t) {
    const std::string_view song = songOf(instrument, tune);
    if (t < 0 || t >= lengthOf(instrument, tune)) return {};
    const int cell = int(t / kStep), size = int(song.size());
    int start = cell % size;
    while (start > 0 && held(song[std::size_t(start)])) --start;
    int end = start + 1;
    while (end < size && held(song[std::size_t(end)])) ++end;
    Beat beat;
    beat.index = 0;
    for (int i = 0; i < start; ++i) beat.index += !held(song[std::size_t(i)]);
    beat.since = t - float(cell / size * size + start) * kStep;
    beat.length = float(end - start) * kStep;
    const char note = song[std::size_t(start)];
    beat.height = instrument == Instrument::Drum ? float(note == 't') : float(kScale.find(note)) / float(kScale.size() - 1);
    return beat;
}

std::vector<std::int16_t> recorded(Instrument instrument, int tune) {
    const std::string_view song = songOf(instrument, tune);
    const float total = lengthOf(instrument, tune);
    Recorder recorder(total + kRing);
    const Timbre piano{1, 0.45f, 0.22f, 0.12f, 0.05f}, flute{1, 0.22f, 0.06f}, violin{1, 0.55f, 0.42f, 0.28f, 0.16f, 0.1f, 0.06f}, trumpet{0.8f, 0.9f, 0.7f, 0.5f, 0.3f, 0.16f};
    for (int cell = 0; cell < int(song.size()) * timesOf(instrument); ++cell) {
        const char note = song[std::size_t(cell) % song.size()];
        if (held(note)) continue;
        const float from = float(cell) * kStep, length = beatAt(instrument, tune, from + kStep / 2).length;
        if (instrument == Instrument::Drum) {
            const bool edge = note == 't';
            recorder.add(from, 0.4f, [&, edge](float t) {
                // La peau se détend : la note descend un peu juste après la frappe.
                const float pitch = edge ? 310.f : 105.f, drop = edge ? 2.2f : 3.2f;
                const float skin = std::sin(kTurn * (pitch * t + drop * (1 - std::exp(-t * 32)))) * std::exp(-t * (edge ? 17.f : 10.f));
                return skin * (edge ? 0.55f : 1.f) + recorder.noise() * (edge ? 0.3f : 0.1f) * std::exp(-t * 75);
            });
            continue;
        }
        const int octave = instrument == Instrument::Guitar ? -12 : instrument == Instrument::Flute ? 12 : 0;
        const float pitch = 261.63f * std::exp2(float(kSemitones[kScale.find(note)] + octave) / 12);
        switch (instrument) {
            case Instrument::Guitar: recorder.pluck(from, length + 0.6f, pitch); break;
            case Instrument::Piano:
                recorder.add(from, length + 0.35f, [&](float t) { return piano.at(pitch * t) * std::min(1.f, t * 220) * std::exp(-t * 2.8f) * std::min(1.f, (length + 0.35f - t) * 5); });
                break;
            default: {
                const bool bow = instrument == Instrument::Violin, brass = instrument == Instrument::Trumpet;
                const Timbre& timbre = bow ? violin : brass ? trumpet : flute;
                const float attack = bow ? 9.f : brass ? 24.f : 15.f;
                recorder.add(from, length, [&](float t) {
                    const float shake = std::sin(kTurn * 5.4f * t) * std::min(1.f, t * 2.5f) * (brass ? 0.02f : 0.045f);
                    const float level = std::min({1.f, t * attack, (length - t) * 16}) * (1 - 0.25f * t / length);
                    return (timbre.at(pitch * t + shake * pitch / 260) + (bow || brass ? 0.f : recorder.noise() * 0.035f)) * level;
                });
            }
        }
    }
    return recorder.finish();
}

}  // namespace grib
