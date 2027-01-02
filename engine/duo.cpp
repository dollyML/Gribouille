#include "duo.h"

#include <algorithm>

#include "music.h"

namespace grib {
namespace {

constexpr float kPi = 3.14159265f;

constexpr Pair kPairs[] = {
    {Family::Play, 13, 120, {true, true}, 0, Say::Catch, 0.3f},          // Ball
    {Family::Play, 11, 118, {true, true}, 0, Say::Hands, 0.4f},           // Hands
    {Family::Play, 7.5f, 66, {true, true}, 0, Say::Race, 0.2f},          // Race
    {Family::Play, 24, 100, {false, false}, 0, Say::Chess, 0.6f},        // Chess
    {Family::Play, 9, 74, {false, false}, 1, Say::Wrestle, 0.3f},        // Wrestle
    {Family::Play, 7.8f, 72, {true, true}, 1, Say::LeapFrog, 0.1f},      // LeapFrog
    {Family::Music, 16, 104, {false, false}, 0, Say::DuoConcert, 0.2f},  // Concert
    {Family::Music, 14, 88, {true, true}, 0, Say::DuoDance, 0.2f},       // Dance
    {Family::Music, 16, 104, {false, true}, 0, Say::None, 0},            // Show
    {Family::Close, 5, 80, {true, true}, 0, Say::HighFive, 0.2f},        // Five
    {Family::Close, 9, 62, {false, false}, 1, Say::Secret, 0.8f},        // Secret
    {Family::Close, 8, 74, {false, false}, 1, Say::None, 0},             // Laugh
    {Family::Close, 7, 60, {false, false}, 0, Say::Selfie, 1.2f},        // Selfie
    {Family::Close, 15, 62, {false, false}, 0, Say::Video, 0.4f},        // Video
    {Family::Close, 9, 68, {false, false}, 0, Say::Biscuit, 0.5f},       // Biscuit
    {Family::Kind, 26, 60, {false, false}, 1, Say::None, 0},             // Sleep
    {Family::Kind, 18, 60, {false, false}, 1, Say::None, 0},             // Blanket
    {Family::Kind, 16, 60, {false, false}, 0, Say::Umbrella, 0.5f},      // Umbrella
    {Family::Kind, 9, 62, {false, false}, 0, Say::Comfort, 1},           // Console
    {Family::Kind, 11, 76, {false, false}, 1, Say::None, 0},             // Comb
    {Family::Silly, 9, 64, {false, false}, 1, Say::Tickle, 0.3f},        // Tickle
    {Family::Silly, 11, 62, {false, false}, 1, Say::None, 0},            // Steal
    {Family::Silly, 14, 68, {false, false}, 1, Say::Sulking, 0.6f},      // Tiff
    {Family::Silly, 3.4f, 62, {true, true}, 0, Say::Boost, 0.2f},        // Boost
};
static_assert(std::size(kPairs) == kDuos);

// Ses jambes et ses bras quand il court, selon le chemin parcouru.
void sprint(Pose& p, float far) {
    for (int i = 0; i < 2; ++i) {
        const float ph = far / 60 * kPi / 2 + float(i) * kPi;
        p.feet[i] = {-std::cos(ph) * 24, -3 - std::max(0.f, std::sin(ph)) * 18}, p.hands[i] = {std::cos(ph) * 22, 10 - std::sin(ph) * 9};
    }
    p.turn = 1, p.lean = 0.24f, p.y = -std::fabs(std::sin(far / 60 * kPi / 2)) * 8, p.fx[FxDust] = 1;
}

void laugh(Pose& p, float t, float much) {
    p.joy = std::max(p.joy, much), p.mouth = much > 0.3f ? Mouth::Happy : p.mouth, p.y -= std::fabs(wave(t, 11)) * 4 * much, p.tilt += wave(t, 5.5f) * 0.09f * much, p.fx[FxTears] = std::max(p.fx[FxTears], much > 0.9f ? 0.7f : 0);
}

// Le signe de chaque manche, sans égalité : 0 la roche, 1 le papier, 2 les ciseaux.
int signOf(const Part& part, int round) {
    const int one = int(part.luck >> (round * 4)) % 3, winner = int(part.luck >> (round * 4 + 2)) & 1;
    return part.first ? one : (one + (winner ? 1 : 2)) % 3;
}
int wins(const Part& part) {
    int count = 0;
    for (int round = 0; round < 3; ++round) count += (int(part.luck >> (round * 4 + 2)) & 1) != int(part.first);
    return count;
}
bool lucky(const Part& part) { return (part.luck >> 20 & 1) == (part.first ? 0u : 1u); }

}  // namespace

const Pair& pairOf(Duo duo) { return kPairs[int(duo)]; }

float lastsFor(Duo duo, std::uint32_t luck) {
    if (duo != Duo::Concert && duo != Duo::Show) return pairOf(duo).seconds;
    return std::min(24.f, 0.9f + lengthOf(Instrument(luck % kInstruments), int(luck >> 8) % (kTunes - 1)) + 2.2f);
}

float duoShift(Duo duo, float t, float life, const Part& part) {
    if (duo == Duo::Race) {
        // Coude à coude, puis l'un des deux trouve un dernier souffle.
        const float run = clamp01((t - 1.5f) / (life - 4)), goal = part.reach - (part.first ? 0 : part.gap) - (lucky(part) ? 0 : part.gap);
        const float close = std::sin(run * 9 + (part.first ? 0 : 2)) * 16 * std::sin(run * kPi), kick = (lucky(part) ? 1.f : 0.8f);
        return std::max(0.f, goal * (run * 0.35f + run * run * (3 - 2 * run) * 0.65f) * (kick + (1 - kick) * run * run * run) + close);
    }
    if (duo == Duo::LeapFrog) {
        float far = 0;
        for (int leap = part.first ? 0 : 1; leap < 4; leap += 2) far += 2 * part.gap * ease(t, 1 + float(leap) * 1.45f, 1.65f + float(leap) * 1.45f);
        return far;
    }
    return 0;
}

void duoPose(Pose& p, Duo duo, float t, float life, const Part& part) {
    const float on = std::min(ease(t, 0, 0.3f), 1 - ease(t, life - 0.3f, life)), half = part.gap / 2;
    const bool first = part.first;
    p.hold = Hold::Nothing, p.turn = 0.35f, p.lookX = 0.8f;
    const auto celebrate = [&](bool won, float since) {
        if (won) p.hands[0] = {-25, -18 - std::fabs(wave(t, 9)) * 5}, p.hands[1] = {25, -18 - std::fabs(wave(t, 9)) * 5}, p.y = -std::fabs(wave(t, 9)) * 8, p.joy = 1, p.mouth = Mouth::Happy, p.fx[FxSparkle] = since;
        else p.hands[0] = {-9, 15}, p.hands[1] = {9, 16}, p.mouth = since < 0.99f ? Mouth::Sad : Mouth::Smile, p.brow = -0.5f, p.headY = 2;
    };
    switch (duo) {
        case Duo::Ball: {
            // Un aller, un retour : la balle est toujours au même endroit pour les deux.
            const float throws = std::max(0.f, t - 0.9f) / 1.45f;
            const int count = int(throws);
            const float u = throws - float(count), s = (count % 2 == 0) == first ? u : 1 - u;  // 0 : chez moi, 1 : chez lui
            const bool mine = (count % 2 == 0) == first;
            const float fly = ease(u, 0.22f, 0.92f), from = mine ? fly : 1 - fly;
            const bool over = t > life - 1.1f;
            p.hold = over ? Hold::Nothing : Hold::DuoBall;
            p.propX = 27 + from * (part.gap - 54), p.propY = -50 - std::sin(clamp01((u - 0.22f) / 0.7f) * kPi) * 52, p.prop = part.gap;
            (void)s;
            const float push = mine ? pulse(u, 0.1f, 0.25f, 0.35f, 0.7f) : 0, ready = mine ? 1 - ease(u, 0.3f, 0.6f) : ease(u, 0.3f, 0.7f);
            p.hands[0] = {2 + 12 * ready + 8 * push, 16 - 7 * ready - 8 * push}, p.hands[1] = {20 + 8 * ready + 8 * push, 16 - 7 * ready - 8 * push};
            p.lookY = mine ? -0.5f * push : -0.6f * (1 - ready), p.mouth = count % 3 == 2 ? Mouth::Happy : Mouth::Smile, p.y = -4 * push, p.feet[0].y -= 4 * push;
            if (over) celebrate(true, 1);
            break;
        }
        case Duo::Hands: {
            const float play = t - 0.6f;
            const int round = std::min(2, int(std::max(0.f, play) / 2.5f));
            const float part_ = play - float(round) * 2.5f, end = 0.6f + 7.5f;
            if (t < end) {
                const float shake = part_ < 1.2f ? std::fabs(std::sin(part_ / 0.4f * kPi)) : 0, show = pulse(part_, 1.25f, 1.4f, 2.2f, 2.4f);
                const bool won = (int(part.luck >> (round * 4 + 2)) & 1) != int(first);
                p.hold = Hold::Sign, p.prop = float(signOf(part, round)), p.propY = show;
                p.hands[1] = {33, 12 - 12 * shake}, p.hands[0] = {-13, 15}, p.lookY = 0.3f * (1 - show), p.brow = 0.25f * (1 - show), p.mouth = show < 0.5f ? Mouth::Flat : won ? Mouth::Happy : Mouth::Oh, p.y = won ? -4 * show : 0;
            } else celebrate(wins(part) >= 2, ease(t, end, end + 1.6f));
            break;
        }
        case Duo::Race: {
            const float far = duoShift(duo, t, life, part), done = ease(t, life - 2.4f, life - 2.1f);
            if (t < 1.5f) {
                // À vos marques…
                const float set = ease(t, 0.5f, 0.9f);
                p.hip = -36 + 11 * set, p.lean = 0.3f * set, p.feet[0] = {-8 - 10 * set, 0}, p.feet[1] = {8 + 4 * set, 0}, p.hands[0] = {-14, 14 + 6 * set}, p.hands[1] = {16 + 6 * set, 18 + 10 * set}, p.brow = 0.5f * set, p.mouth = Mouth::Flat, p.turn = 0.8f;
            } else if (done < 0.5f) sprint(p, far), p.mouth = Mouth::Oh, p.brow = 0.4f;
            else celebrate(lucky(part), done), p.fx[FxSweat] = 0.6f, p.turn = 0;
            break;
        }
        case Duo::Chess: {
            // Chacun son tour. Celui qui attend s'impatiente un peu.
            const float turns = std::max(0.f, t - 1) / 2.6f;
            const int count = int(turns);
            const float u = turns - float(count), end = life - 3;
            p.hold = first && t < life - 0.5f ? Hold::Chess : Hold::Nothing, p.propX = half, p.prop = std::min(7.f, float(count) + ease(u, 0.65f, 0.75f));
            p.lookY = 0.7f, p.lean = 0.05f, p.hands[0] = {-15, 20};
            if (t < end) {
                const bool mine = (count % 2 == 0) == first;
                const float move = mine ? pulse(u, 0.45f, 0.65f, 0.75f, 0.9f) : 0;
                p.hands[1] = {mine ? 12 + (half - 20) * move : 15.f, mine ? 2 + 18 * move : 20.f}, p.headY = mine ? 2 : 0, p.tilt = mine && move < 0.2f ? 0.1f : 0, p.brow = mine ? 0.3f : 0, p.mouth = mine ? Mouth::Flat : Mouth::Smile;
                if (!mine) p.feet[1].y -= std::max(0.f, wave(t, 10)) * 4, p.lookY = count % 4 > 1 ? 0.7f : 0;
                p.fx[FxQuestion] = mine ? pulse(u, 0.1f, 0.2f, 0.4f, 0.5f) * 0.9f : 0;
            } else if (lucky(part)) p.hands[0] = {-24, -20}, p.hands[1] = {24, -20}, p.joy = 1, p.mouth = Mouth::Happy, p.fx[FxSparkle] = on, p.lookY = 0;
            else p.hands[0] = {-12, -22}, p.hands[1] = {12, -22}, p.mouth = Mouth::Wavy, p.brow = -0.5f, p.lookY = 0.8f;
            break;
        }
        case Duo::Wrestle: {
            // Les mains se tiennent au milieu : ce que l'un gagne, l'autre le perd.
            const float end = life - 2.2f, strain = pulse(t, 0.7f, 1, end, end + 0.2f), win = ease(t, end - 0.7f, end - 0.1f) * 15, sway = (wave(t, 2.3f) * 5 + wave(t, 5.1f) * 3) * strain * (1 - ease(t, end - 1, end - 0.6f));
            const float push = (first ? 1.f : -1.f) * sway + (lucky(part) ? win : -win);
            if (t < end + 0.1f) {
                p.hands[1] = {half + push, 3 + std::fabs(push) * 0.5f}, p.hands[0] = {-13, 21}, p.lean = push * 0.008f + 0.04f, p.brow = 0.8f * strain, p.mouth = strain > 0.5f ? (push > 2 ? Mouth::Flat : Mouth::Wavy) : Mouth::Smile, p.puff = strain * 0.6f, p.blush = strain, p.fx[FxSweat] = strain, p.x = wave(t, 38) * 0.6f * strain;
            } else celebrate(lucky(part), ease(t, end, end + 1.9f)), p.y *= 0.5f;
            break;
        }
        case Duo::LeapFrog: {
            const float since = t - 0.65f;
            const int leap = std::clamp(int(since / 1.45f), 0, 3);
            const float u = since - float(leap) * 1.45f;
            if (since > 0 && since < 4 * 1.45f) {
                if ((leap % 2 == 0) == first) {
                    const float air = pulse(u, 0.34f, 0.6f, 0.75f, 1.02f), crouch = pulse(u, 0.05f, 0.25f, 0.3f, 0.4f);
                    p.y = -66 * air, p.squash = 1 - 0.2f * crouch, p.feet[0] = {-8 - 18 * air, -6 * air}, p.feet[1] = {8 + 18 * air, -6 * air}, p.hands[0] = {-16, 24 - 2 * air}, p.hands[1] = {16, 24 - 2 * air}, p.mouth = Mouth::Happy, p.turn = 0.7f, p.lean = 0.2f * air;
                } else {
                    // Il fait le dos rond.
                    const float bend = pulse(u, 0, 0.2f, 1, 1.25f);
                    p.hip = -36 + 14 * bend, p.torso = 1 - 0.28f * bend, p.headY = 12 * bend, p.headX = 8 * bend, p.turn = 0.7f, p.hands[0] = {-9 + 4 * bend, 20 + 2 * bend}, p.hands[1] = {15 - 4 * bend, 20 + 2 * bend}, p.open = 1 - 0.6f * bend, p.mouth = Mouth::Flat;
                }
            } else if (since > 0) celebrate(true, 1), p.turn = 0;
            break;
        }
        case Duo::Dance: {
            // La même danse, en miroir : pas de côté, mains en l'air, un tour, et on recommence.
            const float beat = t / 0.46f, side = std::sin(beat * kPi), phrase = std::fmod(beat, 16.f);
            p.turn = 0, p.lookX = 0.5f, p.x = side * 7 * on, p.y = -std::fabs(side) * 6 * on, p.sway = -side * 7, p.fx[FxNotes] = on, p.mouth = Mouth::Happy, p.feet[side > 0 ? 0 : 1].y -= std::fabs(side) * 7 * on;
            if (phrase < 4) p.hands[0] = {-23, 4 + side * 17}, p.hands[1] = {23, 4 - side * 17}, p.lean = side * 0.1f;
            else if (phrase < 8) p.hands[0] = {-22 + side * 9, -30}, p.hands[1] = {22 + side * 9, -30}, p.joy = 1;
            else if (phrase < 12) p.hands[0] = {-15, 12}, p.hands[1] = {half - p.x, -4 + std::cos(beat * kPi) * 8}, p.lean = 0.05f;  // main dans la main
            else p.turn = std::sin(phrase * kPi / 2), p.hands[0] = {-27, 2}, p.hands[1] = {27, 2}, p.joy = phrase > 14 ? 1.f : 0.f;
            break;
        }
        case Duo::Show: {
            // Lui danse ; l'autre joue (voir Brain::musicPose).
            const float beat = t / 0.4f, side = std::sin(beat * kPi / 2), bow = ease(t, life - 1.9f, life - 1.5f) * (1 - ease(t, life - 0.6f, life - 0.3f));
            p.x = side * 7 * on * (1 - bow), p.y = -std::fabs(side) * 7 * (1 - bow) * on, p.turn = wave(t, 1.9f) * 0.5f * (1 - bow), p.sway = -side * 7, p.hands[0] = {-24, -6 + side * 22}, p.hands[1] = {24, -6 - side * 22}, p.feet[side > 0 ? 0 : 1].y -= std::fabs(side) * 8 * (1 - bow), p.mouth = Mouth::Happy, p.joy = std::fmod(t, 4) > 2 ? 1.f : 0.f;
            if (bow > 0.05f) p.hands[0] = {-25, 12}, p.hands[1] = {8, 10}, p.headY = 10 * bow, p.torso = 1 - 0.16f * bow;
            break;
        }
        case Duo::Five: {
            // En haut, en bas, et la hanche.
            const float high = pulse(t, 0.5f, 0.95f, 1.1f, 1.4f), low = pulse(t, 1.7f, 2.1f, 2.25f, 2.6f), hip = pulse(t, 2.9f, 3.2f, 3.3f, 3.6f);
            p.hands[1] = {20 + (half - 20) * std::max(high, low), 20 - 54 * high + 6 * low}, p.hands[0] = {-18 - 6 * high, 20 - 10 * hip}, p.y = -14 * high, p.x = 14 * hip, p.lean = -0.12f * hip, p.mouth = Mouth::Happy, p.joy = ease(t, 3.4f, 3.8f);
            p.hold = Hold::Clap, p.propX = half, p.propY = high > 0.1f ? -76 : -32, p.prop = first ? pulse(t, 0.92f, 0.98f, 1.1f, 1.35f) + pulse(t, 2.08f, 2.14f, 2.25f, 2.5f) : 0;
            if (t > 3.7f) p.fx[FxSparkle] = on, p.hands[0] = {-25, -14}, p.hands[1] = {20, -14};
            break;
        }
        case Duo::Secret: {
            const float lean = pulse(t, 0.3f, 0.9f, 4.8f, 5.3f), giggle = ease(t, 5.3f, 5.7f) * on;
            if (first) {
                p.headX = 5 * lean, p.lean = 0.08f * lean, p.tilt = 0.12f * lean, p.hands[1] = {19 + 7 * lean, 20 - 38 * lean}, p.mouth = lean > 0.5f && wave(t, 13) > 0 ? Mouth::Oh : Mouth::Smile, p.turn = 0.6f, p.hold = Hold::Whisper, p.prop = lean, p.propX = half;
            } else p.headX = 4 * lean, p.tilt = 0.14f * lean, p.turn = 0.05f, p.lookX = 0.7f, p.open = 1, p.mouth = t < 3 ? Mouth::Smile : Mouth::Oh, p.brow = -0.5f * ease(t, 3, 3.3f) * lean, p.blush = ease(t, 3, 3.6f), p.fx[FxSurprise] = pulse(t, 3, 3.2f, 3.9f, 4.3f);
            if (giggle > 0) p.hands[0] = {-7, -9}, p.hands[1] = {7, -9}, p.mouth = Mouth::Happy, p.blush = giggle, p.joy = giggle, p.y = -std::fabs(wave(t, 13)) * 3 * giggle;
            break;
        }
        case Duo::Laugh: {
            // L'un pouffe, l'autre aussi, et impossible de s'arrêter.
            const float mine = first ? ease(t, 0.8f, 1.6f) : ease(t, 2, 2.8f), calm = pulse(t, 5, 5.3f, 5.8f, 6);
            laugh(p, t + (first ? 0 : 0.2f), mine * (1 - calm) * on);
            p.lookY = 0, p.hands[0] = first ? Pt{-8, 12} : Pt{-16, 20 - std::fabs(wave(t, 11)) * 8 * mine}, p.hands[1] = first ? Pt{8, 14} : Pt{13, 20 - std::fabs(wave(t, 11)) * 8 * mine}, p.lean = (first ? -0.14f : 0.1f) * mine * (1 - calm) * on;
            if (calm > 0.4f) p.mouth = Mouth::Flat, p.turn = 0.7f, p.puff = 0.9f;  // ils se regardent… et ça repart
            break;
        }
        case Duo::Selfie: {
            const float flash = pulse(t, 2.4f, 2.47f, 2.55f, 2.8f) + pulse(t, 4.6f, 4.67f, 4.75f, 5), up = pulse(t, 0.4f, 1, 5.4f, 5.9f);
            p.hold = first && t < life - 0.4f ? Hold::Selfie : Hold::Nothing, p.prop = flash, p.headX = 3 * up, p.tilt = 0.1f * up, p.lookX = 0.5f, p.lookY = -0.8f * up, p.turn = 0.15f;
            p.hands[1] = first ? Pt{17 + (half - 19) * up, 20 - 66 * up} : Pt{15, 20};
            p.hands[0] = t > 3.4f ? Pt{-24, -12} : Pt{-20, -6}, p.mouth = t > 3.4f ? Mouth::Tongue : Mouth::Happy, p.blush = 0.6f * on;
            if (t > 5.6f) p.lookY = 0.7f, p.mouth = Mouth::Happy, p.joy = 1;
            break;
        }
        case Duo::Video: {
            const float fun = pulse(std::fmod(t, 7), 4, 4.3f, 5.8f, 6.3f) * on;
            p.hold = first && t < life - 0.4f ? Hold::Feed : Hold::Nothing, p.prop = 0.5f + 0.5f * fun, p.propX = half, p.headX = 4 * on, p.tilt = 0.1f * on, p.lookX = 0.55f, p.lookY = 0.85f;
            if (first) p.hands[0] = {half - 15, 15}, p.hands[1] = {half - 3, 14};
            else p.hands[1] = fun > 0.3f ? Pt{half - 8, 6 - std::fabs(wave(t, 8)) * 4} : Pt{15, 20}, p.hands[0] = {-15, 20};
            laugh(p, t + (first ? 0 : 0.15f), fun * 0.85f);
            break;
        }
        case Duo::Biscuit: {
            const float snap = ease(t, 1.9f, 2.1f), give = pulse(t, 2.2f, 2.8f, 3, 3.4f), eat = pulse(t, 3.4f, 3.8f, 6.6f, 7), bite = std::fabs(wave(t, 5)) * eat;
            const bool has = first ? t < 6.8f : t > 2.9f && t < 6.8f;
            p.hold = has ? Hold::Biscuit : Hold::Nothing, p.prop = first ? snap * (t > 2.9f ? 2.f : 1.f) : 2;
            p.hands[1] = {16 + (half - 20) * give - 4 * eat, 14 - 16 * eat + bite * 4}, p.hands[0] = first && t < 2.2f ? Pt{2 - 4 * snap, 14} : Pt{-14, 19};
            p.mouth = eat > 0.5f ? (wave(t, 11) > 0 ? Mouth::Chew : Mouth::Smile) : first ? Mouth::Smile : Mouth::Happy, p.fx[FxCrumbs] = eat * on, p.lookY = give > 0.2f || t < 2.2f ? 0.6f : 0, p.joy = pulse(t, 4.4f, 4.8f, 6, 6.4f), p.fx[FxHearts] = ease(t, 7, 7.4f) * on;
            break;
        }
        case Duo::Sleep: {
            const float down = pulse(t, 0.8f, 3, life - 2, life - 1.2f), yawn = first ? pulse(t, 0.1f, 0.6f, 1.1f, 1.6f) : pulse(t, 0.7f, 1.2f, 1.7f, 2.2f);
            p.turn = 0.1f, p.lookX = 0, p.open = 1 - std::max(down, yawn * 0.8f), p.mouth = yawn > 0.3f ? Mouth::Yawn : down > 0.5f ? Mouth::Sleep : Mouth::Smile, p.headX = 4 * down, p.tilt = 0.2f * down, p.lean = 0.05f * down, p.headY = (first ? 3.f : 5.f) * down + wave(t, 1.5f) * down, p.fx[FxZzz] = first ? 0 : down, p.blanket = ease(t, 2.5f, 3.5f) * (1 - ease(t, life - 1.6f, life - 1)), p.hands[0] = {-13, 21}, p.hands[1] = {13, 21};
            if (t > life - 1.1f) p.hands[0] = {-26, -20}, p.hands[1] = {26, -20}, p.mouth = Mouth::Happy;
            break;
        }
        case Duo::Blanket: {
            const float cosy = pulse(t, 0.6f, 1.2f, life - 1, life - 0.4f);
            p.turn = 0.15f, p.blanket = cosy, p.headX = 3 * cosy, p.tilt = 0.12f * cosy + wave(t, 1.3f) * 0.03f, p.blush = cosy, p.joy = pulse(std::fmod(t, 6), 2, 2.4f, 4.4f, 5) * on, p.fx[FxHearts] = pulse(t, 3, 4, 7, 8) * 0.6f, p.hands[0] = {-10, 14}, p.hands[1] = {10, 14}, p.lookX = std::fmod(t, 6) < 2 ? 0.8f : 0;
            break;
        }
        case Duo::Umbrella: {
            p.turn = 0.15f, p.headX = 3 * on, p.tilt = 0.08f * on, p.blush = 0.6f * on, p.lookY = std::fmod(t, 8) < 3 ? -0.8f : 0, p.mouth = Mouth::Smile, p.joy = pulse(std::fmod(t, 8), 4, 4.4f, 6, 6.5f) * on;
            if (first) p.hold = t < life - 0.5f ? Hold::BigUmbrella : Hold::Nothing, p.hands[1] = {half - 3, 1 + wave(t, 2) * 1.2f};
            else p.hands[1] = std::fmod(t, 8) > 5 ? Pt{20, -6 + wave(t, 5) * 2} : Pt{15, 20};  // il tend la main pour sentir les gouttes
            for (int i = 0; i < 2; ++i) p.feet[i].y -= std::max(0.f, std::sin(t * 2.6f + float(i) * kPi)) * 4;
            break;
        }
        case Duo::Console: {
            const float better = ease(t, 4.6f, 5.4f), hug = pulse(t, 5.6f, 6.2f, 8, 8.6f);
            if (first) p.hands[1] = {18 + (part.gap - 34) * pulse(t, 0.6f, 1, 5.2f, 5.6f), 12 - std::fabs(wave(t, 4)) * 5 * (1 - hug)}, p.mouth = Mouth::Smile, p.brow = -0.3f * (1 - better), p.tilt = 0.1f;
            else p.mouth = better > 0.5f ? Mouth::Smile : Mouth::Sad, p.brow = -0.9f * (1 - better), p.headY = 4 * (1 - better), p.lookY = 0.8f * (1 - better), p.lookX = 0.8f * better, p.fx[FxCloud] = pulse(t, 0.2f, 0.5f, 3.8f, 4.4f), p.hands[0] = {-10, 21}, p.hands[1] = {10, 21};
            if (hug > 0) p.hands[0] = {-10 + 18 * hug, 18}, p.hands[1] = {18 + 16 * hug, 14}, p.x = 5 * hug, p.headX = 3 * hug, p.tilt = 0.12f * hug, p.joy = hug, p.blush = hug, p.mouth = Mouth::Happy, p.fx[FxHearts] = hug;
            break;
        }
        case Duo::Comb: {
            const float stroke = std::fmod(t, 1.2f) / 1.2f, busy = pulse(t, 0.7f, 1.1f, life - 2.6f, life - 2.2f), done = ease(t, life - 2, life - 1.6f);
            if (first) p.hold = busy > 0.1f ? Hold::Comb : Hold::Nothing, p.hands[1] = {18 + (part.gap - 46) * busy, 20 - busy * (68 - 26 * ease(stroke, 0.1f, 0.8f))}, p.lookY = -0.2f * busy, p.mouth = done > 0.5f ? Mouth::Happy : Mouth::Tongue, p.tilt = -0.06f;
            else p.turn = -0.15f * busy, p.lookX = 0, p.joy = busy, p.tilt = -0.1f * busy * (1 - stroke), p.mouth = done > 0.5f ? Mouth::Happy : Mouth::Smile, p.blush = busy, p.sway = 5 * busy * stroke, p.fx[FxSparkle] = done * on, p.lookY = -0.3f * done;
            if (done > 0.5f) p.hands[1] = first ? Pt{22, -12} : Pt{24, -26};
            break;
        }
        case Duo::Tickle: {
            // Chacun son tour !
            const float one = pulse(t, 0.5f, 0.8f, 3.6f, 3.9f), two = pulse(t, 4.5f, 4.8f, 7.6f, 7.9f), mine = first ? one : two, suffer = first ? two : one;
            if (mine > 0) p.hands[0] = {part.gap * 0.45f * mine - 4 + wave(t, 19) * 4, 16}, p.hands[1] = {18 + (part.gap - 36) * mine + wave(t, 23) * 4, 12}, p.lean = 0.1f * mine, p.mouth = Mouth::Happy, p.brow = 0.35f * mine;
            if (suffer > 0) laugh(p, t * 1.4f, suffer), p.lean = -0.17f * suffer, p.x = wave(t, 23) * 2 * suffer, p.hands[0] = {-20 - wave(t, 17) * 6 * suffer, -2}, p.hands[1] = {10 + wave(t, 15) * 6 * suffer, 6};
            if (suffer > 0) for (int i = 0; i < 2; ++i) p.feet[i].y -= std::max(0.f, std::sin(t * 17 + float(i) * kPi)) * 8 * suffer;
            if (t > 8) p.joy = 1, p.mouth = Mouth::Happy;
            break;
        }
        case Duo::Steal: {
            // Zip. — Hé ! — Zip. — Bon, on partage.
            const float gone = pulse(t, 2.2f, 2.5f, 5.4f, 5.7f), share = ease(t, 7.6f, 8.2f);
            const bool warm = first ? gone < 0.5f || share > 0.5f : gone >= 0.5f || share > 0.5f;
            const float sly = first ? pulse(t, 4.6f, 5, 5.4f, 5.8f) : pulse(t, 1.2f, 1.6f, 2.2f, 2.8f), cross = first ? pulse(t, 2.5f, 2.8f, 4.6f, 5) : pulse(t, 5.7f, 6, 7.2f, 7.6f);
            p.blanket = warm ? on : 0, p.turn = 0.15f + 0.4f * std::max(sly, cross), p.lookX = sly > 0.2f ? -0.9f : 0.7f, p.hands[1] = sly > 0.2f ? Pt{part.gap - 26, 10} : cross > 0.2f ? Pt{7, 12} : Pt{13, 20}, p.hands[0] = cross > 0.2f ? Pt{-7, 14} : Pt{-13, 20};
            p.mouth = cross > 0.3f ? Mouth::Grump : sly > 0.2f ? Mouth::Smile : warm ? Mouth::Happy : Mouth::Smile, p.brow = 0.8f * cross, p.x = wave(t, 46) * 1.2f * cross, p.fx[FxAnger] = cross, p.joy = warm && sly < 0.1f && !(cross > 0.1f) ? pulse(std::fmod(t, 3), 0.8f, 1, 2, 2.3f) : 0, p.blush = share, p.headX = 3 * share, p.tilt = 0.1f * share;
            break;
        }
        case Duo::Tiff: {
            // Chacun de son côté. Un regard, et puis une fleur.
            const float back = pulse(t, 0.4f, 0.8f, 7.6f, 8), peek = first ? pulse(t, 3, 3.3f, 4.2f, 4.5f) : pulse(t, 4.9f, 5.2f, 6.1f, 6.4f), flower = pulse(t, 8, 8.5f, 10.2f, 10.6f), hug = pulse(t, 10.6f, 11.1f, 13, 13.5f);
            p.turn = -0.85f * back * (1 - peek) + 0.4f * (1 - back), p.lookX = back > 0.5f ? (peek > 0.3f ? 1.f : -0.8f) : 0.8f, p.brow = 0.8f * back * (1 - peek * 0.6f), p.puff = 0.9f * back * (1 - peek), p.mouth = back > 0.5f ? (peek > 0.5f ? Mouth::Wavy : Mouth::Grump) : Mouth::Smile, p.fx[FxAnger] = pulse(t, 0.6f, 0.9f, 2, 2.4f);
            p.hands[0] = back > 0.5f ? Pt{8, 13} : Pt{-15, 20}, p.hands[1] = back > 0.5f ? Pt{-8, 15} : Pt{15, 20};
            if (first) p.hold = flower > 0.1f ? Hold::Flower : Hold::Nothing, p.hands[1] = flower > 0.1f ? Pt{18 + (half - 20) * flower, 8} : p.hands[1], p.blush = flower;
            else p.mouth = flower > 0.4f ? Mouth::Oh : p.mouth, p.blush = flower, p.fx[FxHearts] = flower * 0.7f;
            if (hug > 0) p.hands[0] = {-10 + 18 * hug, 18}, p.hands[1] = {18 + 16 * hug, 14}, p.x = 8 * hug, p.headX = 3 * hug, p.tilt = 0.12f * hug, p.joy = hug, p.blush = hug, p.mouth = Mouth::Happy, p.fx[FxHearts] = hug;
            break;
        }
        case Duo::Boost: {
            // Il croise les mains ; l'autre pose un pied dessus, et hop.
            const float step = ease(t, 1, 1.6f), lift = ease(t, 1.9f, 2.4f);
            if (first) {
                p.y = -18 * step - 26 * lift, p.x = 30 * step, p.hands[0] = {-18, 20 - 46 * lift}, p.hands[1] = {18 + 6 * step, 20 - 12 * step - 34 * lift}, p.feet[1] = {8, -3 * step}, p.lookY = -0.8f * step, p.mouth = lift > 0.5f ? Mouth::Happy : Mouth::Tongue;
            } else p.hip = -36 + 12 * (1 - lift * 0.8f) * ease(t, 0.3f, 0.8f), p.hands[0] = {20, 28 - 26 * lift}, p.hands[1] = {32, 28 - 26 * lift}, p.mouth = Mouth::Flat, p.brow = 0.5f, p.fx[FxSweat] = step, p.lookY = -0.5f * lift;
            break;
        }
        default: break;
    }
}

}  // namespace grib
