#pragma once
#include <cstdint>
#include <string>
#include <vector>

// Joue un petit air à la fois, sans bloquer le reste.
class Speaker {
public:
    Speaker() = default;
    ~Speaker() { stop(); }
    Speaker(const Speaker&) = delete;
    Speaker& operator=(const Speaker&) = delete;

    void play(const std::vector<std::int16_t>& samples, int rate);
    void stop();
    bool playing() const { return !wave_.empty(); }

private:
    std::string wave_;  // un fichier .wav en mémoire, que Windows lit pendant toute la durée de l'air
};
