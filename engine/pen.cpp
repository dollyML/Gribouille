#include "pen.h"

#include <algorithm>
#include <cmath>

namespace grib {
namespace {
constexpr float kPi = 3.14159265f;

float hash(std::uint32_t n) {
    std::uint32_t h = (n ^ 0x9e3779b9u) * 0x85ebca6bu;
    h = (h ^ (h >> 13)) * 0xc2b2ae35u;
    return float((h ^ (h >> 16)) & 0xffffff) / float(0xffffff);
}
float length(Pt a, Pt b) { return std::hypot(b.x - a.x, b.y - a.y); }
}  // namespace

float noise(std::uint32_t seed, float x) {
    const float i = std::floor(x), f = x - i, s = f * f * (3 - 2 * f);
    const auto at = std::uint32_t(int(i));
    const float a = hash(seed * 7919u + at), b = hash(seed * 7919u + at + 1);
    return (a + (b - a) * s) * 2 - 1;
}

Path ellipse(float cx, float cy, float rx, float ry, float rot) {
    const int n = std::max(12, int(std::lround((std::fabs(rx) + std::fabs(ry)) * 0.9f)));
    Path path;
    for (int i = 0; i < n; ++i) {
        const float a = float(i) / float(n) * 2 * kPi - kPi / 2;
        const float x = std::cos(a) * rx, y = std::sin(a) * ry;
        path.points.push_back({cx + x * std::cos(rot) - y * std::sin(rot), cy + x * std::sin(rot) + y * std::cos(rot)});
    }
    return path;
}

Path curve(const Pts& through, bool closed) {
    const int n = int(through.size());
    auto at = [&](int i) { return closed ? through[std::size_t((i + n) % n)] : through[std::size_t(std::clamp(i, 0, n - 1))]; };
    Path path{{}, closed};
    for (int i = 0; i < (closed ? n : n - 1); ++i) {
        const Pt p0 = at(i - 1), p1 = at(i), p2 = at(i + 1), p3 = at(i + 2);
        const int steps = std::max(2, int(std::ceil(length(p1, p2) / 3)));
        for (int s = 0; s < steps; ++s) {
            const float t = float(s) / float(steps);
            auto blend = [t](float a, float b, float c, float d) {
                return 0.5f * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t * t * t);
            };
            path.points.push_back({blend(p0.x, p1.x, p2.x, p3.x), blend(p0.y, p1.y, p2.y, p3.y)});
        }
    }
    if (!closed) path.points.push_back(at(n - 1));
    return path;
}

Path poly(const Pts& corners, bool closed) {
    Path path{{}, closed};
    const std::size_t n = corners.size();
    for (std::size_t i = 0; i < (closed ? n : n - 1); ++i) {
        const Pt a = corners[i], b = corners[(i + 1) % n];
        const int steps = std::max(1, int(std::ceil(length(a, b) / 6)));
        for (int s = 0; s < steps; ++s) {
            const float t = float(s) / float(steps);
            path.points.push_back({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t});
        }
    }
    if (!closed) path.points.push_back(corners.back());
    return path;
}

Path roundRect(float x, float y, float w, float h, float r) {
    r = std::min({r, w / 2, h / 2});
    Pts corners;
    auto corner = [&](float cx, float cy, float from) {
        for (int i = 0; i < 5; ++i) {
            const float a = from + float(i) / 4 * (kPi / 2);
            corners.push_back({cx + std::cos(a) * r, cy + std::sin(a) * r});
        }
    };
    corner(x + r, y + r, kPi);
    corner(x + w - r, y + r, -kPi / 2);
    corner(x + w - r, y + h - r, 0);
    corner(x + r, y + h - r, kPi / 2);
    return poly(corners);
}

Path limb(Pt a, Pt bend, Pt b, float startWidth, float endWidth) {
    constexpr int n = 8;
    Pts left, right;
    for (int i = 0; i <= n; ++i) {
        const float t = float(i) / n, u = 1 - t;
        const float x = u * u * a.x + 2 * u * t * bend.x + t * t * b.x, y = u * u * a.y + 2 * u * t * bend.y + t * t * b.y;
        const float dx = 2 * u * (bend.x - a.x) + 2 * t * (b.x - bend.x), dy = 2 * u * (bend.y - a.y) + 2 * t * (b.y - bend.y);
        const float d = std::max(0.001f, std::hypot(dx, dy)), w = (startWidth + (endWidth - startWidth) * t) / 2;
        left.push_back({x - dy / d * w, y + dx / d * w});
        right.push_back({x + dy / d * w, y - dx / d * w});
    }
    left.insert(left.end(), right.rbegin(), right.rend());
    return {left, true};
}

Path star(float cx, float cy, float r, int tips, float inner) {
    Pts points;
    for (int i = 0; i < tips * 2; ++i) {
        const float a = float(i) / float(tips * 2) * 2 * kPi - kPi / 2, d = i % 2 ? r * inner : r;
        points.push_back({cx + std::cos(a) * d, cy + std::sin(a) * d});
    }
    return poly(points);
}

Path heart(float cx, float cy, float r) {
    Pts p;
    for (Pt q : Pts{{0, 1}, {-.85f, .15f}, {-1, -.45f}, {-.5f, -.85f}, {0, -.42f}, {.5f, -.85f}, {1, -.45f}, {.85f, .15f}})
        p.push_back({cx + q.x * r, cy + q.y * r});
    return blob(p);
}

Path mirrored(Path path) {
    for (Pt& p : path.points) p.x = -p.x;
    return path;
}

void Pen::move(float x, float y, float rot, float sx, float sy) {
    const float c = std::cos(rot), s = std::sin(rot);
    matrix_ = matrix_.then({c * sx, s * sx, -s * sy, c * sy, x, y});
}

std::vector<Pt> Pen::place(const Path& path, std::uint32_t seed, float amount) const {
    std::vector<Pt> out;
    out.reserve(path.points.size());
    float travelled = 0;
    for (std::size_t i = 0; i < path.points.size(); ++i) {
        Pt p = path.points[i];
        if (amount > 0) {
            if (i) travelled += length(path.points[i - 1], p);
            p.x += noise(seed, travelled / 9) * amount;
            p.y += noise(seed + 31, travelled / 9) * amount;
        }
        out.push_back(matrix_(p));
    }
    return out;
}

void Pen::line(std::initializer_list<Pt> points, Color color, float width, float taper) {
    draw(curve(points), grib::line(color, width, taper));
}

void Pen::draw(const Path& path, const Style& style) {
    const std::uint32_t seed = std::uint32_t(count_ + 1);
    const int index = count_++;
    if (dry() || path.points.empty()) return;
    float progress = 1;
    if (reveal_ < 1) progress = std::clamp((reveal_ * float(total_ + 5) - float(index)) / 5, 0.f, 1.f);
    if (progress <= 0) return;

    const auto tint = [&](Color c, float k = 1) { c.a *= alpha * k; return c; };
    std::vector<Pt> trace = place(path, seed + std::uint32_t(boil_) * 101, wobble);
    const float scale = matrix_.scale();
    if (style.fill.visible() && progress > 0.5f) {
        const float in = std::min(1.f, (progress - 0.5f) * 2);
        raster_.fill(trace, tint(style.fill, in));
        if (style.shadow > 0) {
            // La lumière vient d'en haut à gauche, dans le repère de l'écran.
            std::vector<Pt> lit = trace;
            float l = 1e9f, r = -1e9f, t = 1e9f, b = -1e9f;
            for (Pt p : lit) l = std::min(l, p.x), r = std::max(r, p.x), t = std::min(t, p.y), b = std::max(b, p.y);
            const float deep = std::min(std::min(r - l, b - t) * 0.17f, 6 * scale);
            for (Pt& p : lit) p.x -= deep, p.y -= deep * 0.75f;
            Color dark = shade(style.fill, -style.shadow);
            dark.a = style.fill.a;
            raster_.fillOutside(trace, lit, tint(dark, in));
        }
    }
    if (!style.line.visible()) return;

    bool closed = path.closed;
    if (progress < 1) {  // le crayon n'est pas encore au bout
        trace.resize(std::max<std::size_t>(1, std::size_t(float(trace.size()) * std::min(1.f, progress * 1.4f))));
        closed = false;
    }
    std::vector<float> widths(trace.size());
    const float last = float(std::max<std::size_t>(1, trace.size() - 1));
    for (std::size_t i = 0; i < widths.size(); ++i) {
        // La pression de la main varie le long du trait.
        float w = style.width * (1 + 0.22f * noise(seed + 77, float(i) / 5));
        if (style.taper > 0 && !closed) w *= 1 - style.taper * std::pow(std::fabs(float(i) / last * 2 - 1), 2.5f);
        widths[i] = w * scale;
    }
    raster_.setHaloOn(halo);
    raster_.stroke(trace, closed, widths, tint(style.line));
}

void Pen::picture(const Picture& picture, float x, float y, float w, float h) {
    const int index = count_++;
    if (dry() || !picture.rgba) return;
    const float in = reveal_ < 1 ? std::clamp((reveal_ * float(total_ + 5) - float(index)) / 5, 0.f, 1.f) : 1;
    const Matrix m = matrix_.then({w / float(picture.width), 0, 0, h / float(picture.height), x, y});
    if (in > 0) raster_.picture(picture, m, alpha * in);
}

}  // namespace grib
