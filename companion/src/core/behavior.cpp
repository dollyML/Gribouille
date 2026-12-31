#include "behavior.h"

namespace core {
namespace {
// Trois clics en moins de trois secondes : il ne fait plus que râler, il boude.
constexpr int kClicksToSulk = 3;
constexpr std::int64_t kClickWindowMs = 3000;
}  // namespace

Behavior::Behavior(const Manifest& manifest, std::int64_t nowMs, std::uint32_t seed)
    : manifest_(manifest), lastTouch_(nowMs), random_(seed | 1) {
    enter(State::Hello, nowMs);
}

void Behavior::click(std::int64_t nowMs) {
    if (state_ == State::Bye || state_ == State::Gone || state_ == State::Held) return;
    lastTouch_ = nowMs;
    if (state_ == State::Sulk) return;  // il boude déjà : l'animation va jusqu'au bout
    if (nowMs - firstClick_ > kClickWindowMs) {
        firstClick_ = nowMs;
        clicks_ = 0;
    }
    ++clicks_;
    if (clicks_ >= kClicksToSulk) {
        clicks_ = 0;
        enter(State::Sulk, nowMs);
    } else {
        enter(State::Annoyed, nowMs);
    }
}

// Une caresse le réjouit, et le console s'il boudait. Elle ne réveille pas un compagnon qui dort.
void Behavior::caress(std::int64_t nowMs) {
    if ((state_ != State::Idle && state_ != State::Sulk) || !manifest_.anim("happy")) return;
    lastTouch_ = nowMs;
    clicks_ = 0;
    enter(State::Happy, nowMs);
}

bool Behavior::greet(std::int64_t nowMs) {
    if (state_ == State::Bye || state_ == State::Gone || state_ == State::Held || state_ == State::Hello) return false;
    lastTouch_ = nowMs;
    enter(State::Hello, nowMs);
    return true;
}

void Behavior::grab(std::int64_t nowMs) {
    if (state_ == State::Bye || state_ == State::Gone) return;
    enter(State::Held, nowMs);
}

void Behavior::release(std::int64_t nowMs) {
    if (state_ != State::Held) return;
    lastTouch_ = nowMs;
    enter(State::Idle, nowMs);
}

void Behavior::leave(std::int64_t nowMs) {
    if (state_ != State::Bye && state_ != State::Gone) enter(State::Bye, nowMs);
}

void Behavior::update(std::int64_t nowMs) {
    // Une animation finie peut en lancer une autre, elle-même déjà finie si l'ordinateur sortait de veille.
    // On repart alors de maintenant : chaque tour mène à une animation qui commence.
    if (nowMs - animStart_ >= duration()) {
        switch (state_) {
            case State::Hello:
            case State::Annoyed:
            case State::Sulk:
            case State::Happy:
                enter(State::Idle, nowMs);
                break;
            case State::Wake:
                lastTouch_ = nowMs;
                enter(State::Idle, nowMs);
                break;
            case State::Idle:
                if (nowMs - lastTouch_ >= manifest_.sleepAfterMs) enter(State::Doze, nowMs);
                else playIdle(nowMs);
                break;
            case State::Doze:
                enter(State::Sleep, nowMs);
                break;
            case State::Sleep:
                if (nowMs - stateStart_ >= manifest_.sleepForMs) enter(State::Wake, nowMs);
                else play("sleep", nowMs);
                break;
            case State::Held:
                play("held", nowMs);
                break;
            case State::Bye:
                state_ = State::Gone;
                break;
            case State::Gone:
                break;
        }
    }
    if (state_ == State::Gone) return;
    const Anim* anim = manifest_.anim(anim_);
    frame_ = anim ? int((nowMs - animStart_) * anim->fps / 1000) % anim->frames : 0;
}

void Behavior::enter(State state, std::int64_t nowMs) {
    state_ = state;
    stateStart_ = nowMs;
    switch (state) {
        case State::Hello: play("hello", nowMs); break;
        case State::Idle: play("idle", nowMs); break;
        case State::Annoyed: play("annoyed", nowMs); break;
        case State::Sulk: play("sulk", nowMs); break;
        case State::Happy: play("happy", nowMs); break;
        case State::Doze: play("doze", nowMs); break;
        case State::Sleep: play("sleep", nowMs); break;
        case State::Wake: play("wake", nowMs); break;
        case State::Held: play("held", nowMs); break;
        case State::Bye: play("bye", nowMs); break;
        case State::Gone: break;
    }
}

void Behavior::play(std::string_view anim, std::int64_t nowMs) {
    anim_ = anim;
    animStart_ = nowMs;
    frame_ = 0;
}

void Behavior::playIdle(std::int64_t nowMs) {
    const std::uint32_t dice = random() % 8;
    play(dice == 0 ? "look" : dice <= 3 ? "blink" : "idle", nowMs);
}

std::int64_t Behavior::duration() const {
    const Anim* anim = manifest_.anim(anim_);
    return anim ? anim->durationMs() : 0;
}

std::uint32_t Behavior::random() {
    random_ ^= random_ << 13;
    random_ ^= random_ >> 17;
    random_ ^= random_ << 5;
    return random_;
}

}  // namespace core
