#include "pose.h"

#include <cmath>

namespace grib {

float spring(float t, float a, float b) {
    const float p = clamp01((t - a) / (b - a));
    return p == 0 || p == 1 ? p : 1 - std::exp(-6 * p) * std::cos(p * 11);
}

Pose mix(const Pose& a, const Pose& b, float t) {
    if (t <= 0) return a;
    if (t >= 1) return b;
    auto m = [t](float p, float q) { return p + (q - p) * t; };
    auto mp = [&](Pt p, Pt q) { return Pt{m(p.x, q.x), m(p.y, q.y)}; };
    Pose r = t < 0.5f ? a : b;  // bouche et objet tenu changent à mi-chemin
    r.x = m(a.x, b.x), r.y = m(a.y, b.y);
    r.squash = m(a.squash, b.squash), r.lean = m(a.lean, b.lean), r.turn = m(a.turn, b.turn);
    r.hip = m(a.hip, b.hip), r.torso = m(a.torso, b.torso);
    for (int i = 0; i < 2; ++i) r.hands[i] = mp(a.hands[i], b.hands[i]), r.feet[i] = mp(a.feet[i], b.feet[i]);
    r.headX = m(a.headX, b.headX), r.headY = m(a.headY, b.headY), r.tilt = m(a.tilt, b.tilt);
    r.sway = m(a.sway, b.sway);
    r.open = m(a.open, b.open), r.lookX = m(a.lookX, b.lookX), r.lookY = m(a.lookY, b.lookY);
    r.brow = m(a.brow, b.brow), r.joy = m(a.joy, b.joy), r.puff = m(a.puff, b.puff), r.blush = m(a.blush, b.blush);
    for (int i = 0; i < FxCount; ++i) r.fx[i] = m(a.fx[i], b.fx[i]);
    r.blanket = m(a.blanket, b.blanket), r.lie = m(a.lie, b.lie);
    r.bug = m(a.bug, b.bug), r.bugX = m(a.bugX, b.bugX), r.bugY = m(a.bugY, b.bugY);
    return r;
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
