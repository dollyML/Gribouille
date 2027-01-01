#include "pose.h"

#include <cmath>

namespace grib {

float spring(float t, float a, float b) {
    const float p = clamp01((t - a) / (b - a));
    return p == 0 || p == 1 ? p : 1 - std::exp(-6 * p) * std::cos(p * 11);
}

namespace {

// Tous les nombres d'une pose, un par un, en parallèle avec deux autres poses.
template <typename Each>
void numbers(Pose& a, Pose& b, const Pose& c, Each&& each) {
    for (float Pose::*n : {&Pose::x, &Pose::y, &Pose::squash, &Pose::lean, &Pose::turn, &Pose::hip, &Pose::torso, &Pose::headX, &Pose::headY, &Pose::tilt,
                           &Pose::sway, &Pose::open, &Pose::lookX, &Pose::lookY, &Pose::brow, &Pose::joy, &Pose::puff, &Pose::blush, &Pose::blanket,
                           &Pose::lie, &Pose::bug, &Pose::bugX, &Pose::bugY, &Pose::grip})
        each(a.*n, b.*n, c.*n);
    for (int i = 0; i < 2; ++i) {
        each(a.hands[i].x, b.hands[i].x, c.hands[i].x), each(a.hands[i].y, b.hands[i].y, c.hands[i].y);
        each(a.feet[i].x, b.feet[i].x, c.feet[i].x), each(a.feet[i].y, b.feet[i].y, c.feet[i].y);
    }
    for (int i = 0; i < FxCount; ++i) each(a.fx[i], b.fx[i], c.fx[i]);
}

}  // namespace

void follow(Pose& pose, Pose& speed, const Pose& target, float stiffness, float seconds) {
    const float fade = std::exp(-stiffness * seconds);
    numbers(pose, speed, target, [&](float& value, float& v, float goal) {
        const float gap = value - goal, push = (v + stiffness * gap) * seconds;
        v = (v - stiffness * push) * fade;
        value = goal + (gap + push) * fade;
    });
}

Pose still() {
    Pose p, unused;
    numbers(p, unused, unused, [](float& value, float&, float) { value = 0; });
    return p;
}

Pose standing() { return {}; }

Pose sitting() {
    Pose p;
    p.hip = -6;
    p.hands[0] = {-17, 22}, p.hands[1] = {17, 22};
    p.feet[0] = {-10, 15}, p.feet[1] = {10, 15};
    return p;
}

}  // namespace grib
