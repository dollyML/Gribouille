#pragma once
#include <atomic>
#include <mutex>
#include <thread>

// Ses oreilles : elles disent si l'ordinateur joue de la musique, à quel rythme, et si quelqu'un appelle.
// Le son passe dans le calcul du rythme et disparaît aussitôt : rien n'est enregistré, rien ne sort d'ici.
class Ears {
public:
    ~Ears();

    // Ce qu'elles ont le droit de remarquer : qu'il y a du son, le rythme de la musique, les appels.
    // `hush` : pendant un appel, il baisse le son des autres programmes, et le remonte après.
    // Sans rien à remarquer, tout s'arrête.
    void allow(bool sound, bool music, bool calls, bool hush);
    // Il joue lui-même : ce n'est pas la musique de l'ordinateur.
    void ignore(bool on) { ignored_ = on; }

    bool sound() const { return sound_; }      // l'ordinateur fait du bruit depuis un moment
    bool music() const { return music_; }
    float tempo() const { return tempo_; }
    double beat(double now) const;             // `now` : l'horloge précise de Windows, en secondes
    bool ringing() const { return ringing_; }
    bool talking() const { return talking_; }  // une application d'appels ou un navigateur se sert du micro

private:
    void run();
    void stop();

    std::thread thread_;
    std::atomic<bool> wantMusic_ = false, wantCalls_ = false, wantHush_ = false, quit_ = false, ignored_ = false;
    std::atomic<bool> sound_ = false, music_ = false, ringing_ = false, talking_ = false;
    std::atomic<float> tempo_ = 0.5f;
    mutable std::mutex lock_;
    double count_ = 0, at_ = 0;
};
