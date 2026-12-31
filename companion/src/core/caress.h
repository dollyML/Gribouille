#pragma once
#include <cstdint>

// Reconnaît une caresse : la souris passe et repasse sur le compagnon, sans cliquer.
// Une souris qui ne fait que traverser l'écran ne compte pas. Même règle dans web/src/ui/caress.ts.
namespace core {

class Caress {
public:
    // `x` en pixels logiques. Vrai au moment où le va-et-vient devient une caresse.
    bool move(int x, std::int64_t nowMs) {
        if (nowMs - lastMs_ > kPauseMs) turns_ = direction_ = 0, turn_ = x;
        lastMs_ = nowMs;
        const int travelled = x - turn_;
        if (direction_ != 0 && travelled * direction_ > 0) {
            turn_ = x;  // toujours dans le même sens : le demi-tour se mesurera depuis ici
        } else if (travelled >= kStroke || travelled <= -kStroke) {
            direction_ = travelled > 0 ? 1 : -1;
            turn_ = x;
            ++turns_;
        }
        if (turns_ < kTurns) return false;
        turns_ = 0;
        return true;
    }
    void reset() { lastMs_ = -kPauseMs - 1; }

private:
    static constexpr int kStroke = 14, kTurns = 4;
    static constexpr std::int64_t kPauseMs = 500;
    std::int64_t lastMs_ = -kPauseMs - 1;
    int turn_ = 0, direction_ = 0, turns_ = 0;
};

}  // namespace core
