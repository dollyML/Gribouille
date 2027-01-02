#include "tiles.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace core {
namespace {

long long trip(const Box& a, const Box& b) {
    const long long x = (a.left + a.right) / 2 - (b.left + b.right) / 2, y = (a.top + a.bottom) / 2 - (b.top + b.bottom) / 2;
    return x * x + y * y;
}
long long areaOf(const Box& b) { return (long long)(b.right - b.left) * (b.bottom - b.top); }

}  // namespace

std::vector<Box> places(const Box& area, int count, int gap) {
    const bool tall = area.bottom - area.top > area.right - area.left;
    // On raisonne couché ; sur un écran debout, les deux sens s'échangent.
    const int left = tall ? area.top : area.left, right = tall ? area.bottom : area.right, top = tall ? area.left : area.top, bottom = tall ? area.right : area.bottom;
    const auto at = [&](int l, int t, int r, int b) { return tall ? Box{t, l, b, r} : Box{l, t, r, b}; };
    const int share = count == 3 ? 58 : 50;  // la grande prend un peu plus de la moitié
    const int across = left + (right - left) * share / 100, down = (top + bottom) / 2, half = gap / 2, rest = gap - half;
    const int l = left + gap, r = right - gap, t = top + gap, b = bottom - gap;
    if (count == 2) return {at(l, t, across - half, b), at(across + rest, t, r, b)};
    if (count == 3) return {at(l, t, across - half, b), at(across + rest, t, r, down - half), at(across + rest, down + rest, r, b)};
    if (count == 4) return {at(l, t, across - half, down - half), at(across + rest, t, r, down - half), at(l, down + rest, across - half, b), at(across + rest, down + rest, r, b)};
    return {};
}

std::vector<std::size_t> seats(const std::vector<Box>& windows, const std::vector<Box>& places) {
    std::vector<std::size_t> order(places.size());
    std::iota(order.begin(), order.end(), std::size_t(0));
    if (windows.size() != places.size() || places.empty()) return {};
    const long long largest = areaOf(*std::max_element(places.begin(), places.end(), [](const Box& a, const Box& b) { return areaOf(a) < areaOf(b); }));
    std::vector<std::size_t> best;
    long long least = 0;
    do {
        // Un écran impair donne une colonne d'un pixel plus large : ce n'est pas une grande place.
        if (areaOf(places[order[0]]) * 10 < largest * 9) continue;
        long long far = 0;
        for (std::size_t i = 0; i < windows.size(); ++i) far += trip(windows[i], places[order[i]]);
        if (best.empty() || far < least) best = order, least = far;
    } while (std::next_permutation(order.begin(), order.end()));
    return best;
}

Box glide(const Box& from, const Box& to, float t) {
    if (t <= 0) return from;
    if (t >= 1) return to;
    const float k = 1 - std::pow(1 - t, 3.f);
    const auto mix = [k](int a, int b) { return a + int(std::lround(float(b - a) * k)); };
    return {mix(from.left, to.left), mix(from.top, to.top), mix(from.right, to.right), mix(from.bottom, to.bottom)};
}

Box keptInside(const Box& window, const Box& area) {
    const int width = window.right - window.left, height = window.bottom - window.top;
    const int left = std::max(area.left, std::min(window.left, area.right - width)), top = std::max(area.top, std::min(window.top, area.bottom - height));
    return {left, top, left + width, top + height};
}

}  // namespace core
