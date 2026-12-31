#pragma once
#include <cstdint>
#include <string_view>

#include "manifest.h"

// L'humeur du compagnon. Aucun appel à Windows ici : l'heure arrive de l'extérieur,
// ce qui permet de tester cinq minutes d'attente en une microseconde.
namespace core {

class Behavior {
public:
    enum class State { Hello, Idle, Annoyed, Sulk, Happy, Doze, Sleep, Wake, Held, Bye, Gone };

    Behavior(const Manifest& manifest, std::int64_t nowMs, std::uint32_t seed = 1);

    void click(std::int64_t nowMs);
    void caress(std::int64_t nowMs);
    // Faux s'il est déjà en train de saluer ou de partir.
    bool greet(std::int64_t nowMs);
    void grab(std::int64_t nowMs);
    void release(std::int64_t nowMs);
    void leave(std::int64_t nowMs);
    void update(std::int64_t nowMs);

    State state() const { return state_; }
    std::string_view anim() const { return anim_; }
    int frame() const { return frame_; }

private:
    void enter(State state, std::int64_t nowMs);
    void play(std::string_view anim, std::int64_t nowMs);
    void playIdle(std::int64_t nowMs);
    std::int64_t duration() const;
    std::uint32_t random();

    const Manifest& manifest_;
    State state_ = State::Hello;
    std::string_view anim_ = "hello";
    int frame_ = 0;
    std::int64_t animStart_ = 0;
    std::int64_t stateStart_ = 0;
    std::int64_t lastTouch_ = 0;
    std::int64_t firstClick_ = 0;
    int clicks_ = 0;
    std::uint32_t random_;
};

}  // namespace core
