#include "raster.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace grib {

Color mix(Color from, Color to, float t) {
    return {from.r + (to.r - from.r) * t, from.g + (to.g - from.g) * t, from.b + (to.b - from.b) * t,
            from.a + (to.a - from.a) * t};
}

Color shade(Color color, float amount) {
    // Une ombre tire vers le violet de l'encre plutôt que vers le gris.
    const Color target = amount > 0 ? Color{1, 1, 1, color.a} : Color{0.13f, 0.07f, 0.26f, color.a};
    return mix(color, target, std::fabs(amount));
}

Matrix Matrix::then(const Matrix& m) const {
    return {a * m.a + c * m.b, b * m.a + d * m.b, a * m.c + c * m.d, b * m.c + d * m.d, a * m.e + c * m.f + e,
            b * m.e + d * m.f + f};
}

float Matrix::scale() const { return std::sqrt(std::fabs(a * d - b * c)); }

void Raster::resize(int width, int height) {
    width_ = width;
    height_ = height;
    const std::size_t size = std::size_t(width) * std::size_t(height);
    pixels_.assign(size * 4, 0);
    haloMask_.assign(size, 0);
    scratch_.assign(size + std::size_t(height) + 2, 0);
    scratch2_.assign(size + std::size_t(height) + 2, 0);
    clips_.clear();
}

void Raster::clear() {
    std::fill(pixels_.begin(), pixels_.end(), 0.f);
    std::fill(haloMask_.begin(), haloMask_.end(), 0.f);
    clips_.clear();
}

Raster::Area Raster::bounds(const std::vector<Pt>& shape, float margin) const {
    if (shape.empty()) return {};
    float l = shape[0].x, r = l, t = shape[0].y, b = t;
    for (Pt p : shape) l = std::min(l, p.x), r = std::max(r, p.x), t = std::min(t, p.y), b = std::max(b, p.y);
    if (!(r - l < 1e6f) || !(b - t < 1e6f)) return {};  // écarte aussi les NaN
    auto clip = [](float v, int max) { return int(std::clamp(v, 0.f, float(max))); };
    return {clip(std::floor(l - margin), width_), clip(std::floor(t - margin), height_),
            clip(std::ceil(r + margin), width_), clip(std::ceil(b + margin), height_)};
}

// Part de chaque pixel couverte par la forme. Chaque bord ajoute sa surface signée à sa droite,
// puis une somme le long de la ligne donne le remplissage.
Raster::Area Raster::cover(const std::vector<Pt>& shape, std::vector<float>& out) {
    const Area area = bounds(shape, 1);
    if (area.empty() || shape.size() < 3) return {};
    const int w = area.right - area.left;
    for (int y = area.top; y < area.bottom; ++y) std::fill_n(out.begin() + y * width_ + area.left, w, 0.f);

    for (std::size_t i = 0; i < shape.size(); ++i) {
        Pt p = shape[i], q = shape[(i + 1) % shape.size()];
        if (p.y == q.y) continue;
        const float dir = p.y < q.y ? 1.f : -1.f;
        if (dir < 0) std::swap(p, q);
        const float slope = (q.x - p.x) / (q.y - p.y);
        float x = p.x;
        if (p.y < float(area.top)) x += (float(area.top) - p.y) * slope, p.y = float(area.top);
        const int last = std::min(area.bottom, int(std::ceil(q.y)));
        for (int y = int(p.y); y < last; ++y) {
            const float dy = std::min(float(y + 1), q.y) - std::max(float(y), p.y);
            if (dy <= 0) continue;
            const float next = x + slope * dy;
            const float d = dir * dy;
            const float lo = std::clamp(std::min(x, next), float(area.left), float(area.right));
            const float hi = std::clamp(std::max(x, next), float(area.left), float(area.right));
            float* row = &out[std::size_t(y) * width_];
            auto add = [&](int at, float value) {
                if (at < area.right) row[at] += value;
            };
            const int first = int(lo);
            const int end = int(std::ceil(hi));
            if (end <= first + 1) {
                const float mid = 0.5f * (lo + hi) - float(first);
                add(first, d * (1 - mid));
                add(first + 1, d * mid);
            } else {
                const float s = 1 / (hi - lo);
                const float x0f = lo - float(first);
                const float a0 = 0.5f * s * (1 - x0f) * (1 - x0f);
                const float x1f = hi - float(end) + 1;
                const float am = 0.5f * s * x1f * x1f;
                add(first, d * a0);
                if (end == first + 2) {
                    add(first + 1, d * (1 - a0 - am));
                } else {
                    const float a1 = s * (1.5f - x0f);
                    add(first + 1, d * (a1 - a0));
                    for (int xi = first + 2; xi < end - 1; ++xi) add(xi, d * s);
                    const float a2 = a1 + float(end - first - 3) * s;
                    add(end - 1, d * (1 - a2 - am));
                }
                add(end, d * am);
            }
            x = next;
        }
    }
    for (int y = area.top; y < area.bottom; ++y) {
        float sum = 0;
        float* row = &out[std::size_t(y) * width_];
        for (int x = area.left; x < area.right; ++x) {
            sum += row[x];
            row[x] = std::min(1.f, std::fabs(sum));
        }
    }
    return area;
}

// Un trait : chaque pixel retient sa distance au bord du segment le plus proche (négative à l'intérieur).
// Une seule passe donne ainsi le trait et le blanc autour. Les coudes restent ronds et réguliers.
Raster::Area Raster::distance(const std::vector<Pt>& line, bool closed, const std::vector<float>& widths, float grow,
                              std::vector<float>& out) {
    float widest = 0;
    for (float w : widths) widest = std::max(widest, w);
    const Area area = bounds(line, widest / 2 + grow + 1);
    if (area.empty()) return {};
    for (int y = area.top; y < area.bottom; ++y)
        std::fill_n(out.begin() + y * width_ + area.left, area.right - area.left, 1e6f);
    const std::size_t n = line.size();
    const auto widthAt = [&](std::size_t i) { return widths[i % widths.size()] / 2; };
    std::size_t from = 0;
    for (std::size_t i = 1; i <= (closed ? n : std::max<std::size_t>(1, n - 1)); ++i) {
        const Pt a = line[from % n], b = line[i % n];
        const float dx = b.x - a.x, dy = b.y - a.y, len2 = dx * dx + dy * dy;
        // Des points plus serrés qu'un pixel n'ajoutent rien.
        if (len2 < 1.2f && i < (closed ? n : n - 1)) continue;
        const float wa = widthAt(from % n), wb = widthAt(i % n);
        from = i;
        const float reach = std::max(wa, wb) + grow + 1, inverse = len2 > 0 ? 1 / len2 : 0;
        const int x0 = std::max(area.left, int(std::floor(std::min(a.x, b.x) - reach)));
        const int x1 = std::min(area.right, int(std::ceil(std::max(a.x, b.x) + reach)));
        const int y0 = std::max(area.top, int(std::floor(std::min(a.y, b.y) - reach)));
        const int y1 = std::min(area.bottom, int(std::ceil(std::max(a.y, b.y) + reach)));
        for (int y = y0; y < y1; ++y) {
            float* row = &out[std::size_t(y) * width_];
            const float py = float(y) + 0.5f - a.y;
            for (int x = x0; x < x1; ++x) {
                const float px = float(x) + 0.5f - a.x;
                const float t = std::min(1.f, std::max(0.f, (px * dx + py * dy) * inverse));
                const float ex = px - dx * t, ey = py - dy * t;
                const float half = wa + (wb - wa) * t;
                // Un trait plus fin qu'un pixel pâlit au lieu de disparaître.
                const float away = std::sqrt(ex * ex + ey * ey) - half + std::max(0.f, 0.5f - half);
                row[x] = std::min(row[x], away);
            }
        }
    }
    return area;
}

void Raster::blend(const Area& area, std::vector<float>& coverage, Color color) {
    const std::vector<float>* clip = clips_.empty() ? nullptr : &clips_.back();
    for (int y = area.top; y < area.bottom; ++y) {
        for (int x = area.left; x < area.right; ++x) {
            const std::size_t at = std::size_t(y) * width_ + x;
            float a = coverage[at] * color.a;
            if (clip) a *= (*clip)[at];
            if (a <= 0.002f) continue;
            float* p = &pixels_[at * 4];
            const float keep = 1 - a;
            p[0] = p[0] * keep + color.r * a;
            p[1] = p[1] * keep + color.g * a;
            p[2] = p[2] * keep + color.b * a;
            p[3] = p[3] * keep + a;
        }
    }
}

void Raster::fill(const std::vector<Pt>& shape, Color color) {
    if (color.visible()) blend(cover(shape, scratch_), scratch_, color);
}

void Raster::fillOutside(const std::vector<Pt>& shape, const std::vector<Pt>& lit, Color color) {
    const Area area = cover(shape, scratch_), other = cover(lit, scratch2_);
    for (int y = std::max(area.top, other.top); y < std::min(area.bottom, other.bottom); ++y)
        for (int x = std::max(area.left, other.left); x < std::min(area.right, other.right); ++x) {
            const std::size_t at = std::size_t(y) * width_ + x;
            scratch_[at] = std::max(0.f, scratch_[at] - scratch2_[at]);
        }
    blend(area, scratch_, color);
}

void Raster::stroke(const std::vector<Pt>& line, bool closed, const std::vector<float>& widths, Color color) {
    if (line.empty() || !color.visible()) return;
    const bool white = halo_ > 0 && haloOn_ && clips_.empty();
    const Area area = distance(line, closed, widths, white ? halo_ : 0, scratch_);
    for (int y = area.top; y < area.bottom; ++y) {
        float* row = &scratch_[std::size_t(y) * width_];
        if (white) {
            float* mask = &haloMask_[std::size_t(y) * width_];
            for (int x = area.left; x < area.right; ++x) mask[x] = std::max(mask[x], std::min(1.f, std::max(0.f, 0.5f + halo_ - row[x])) * color.a);
        }
        for (int x = area.left; x < area.right; ++x) row[x] = std::min(1.f, std::max(0.f, 0.5f - row[x]));
    }
    blend(area, scratch_, color);
}

void Raster::pushClip(const std::vector<Pt>& shape) {
    std::vector<float> mask(std::size_t(width_) * height_, 0.f);
    const Area area = cover(shape, scratch_);
    for (int y = area.top; y < area.bottom; ++y)
        for (int x = area.left; x < area.right; ++x) {
            const std::size_t at = std::size_t(y) * width_ + x;
            mask[at] = scratch_[at] * (clips_.empty() ? 1.f : clips_.back()[at]);
        }
    clips_.push_back(std::move(mask));
}

void Raster::popClip() {
    if (!clips_.empty()) clips_.pop_back();
}

void Raster::picture(const Picture& picture, const Matrix& m, float alpha) {
    const float det = m.a * m.d - m.b * m.c;
    if (!picture.rgba || picture.width <= 0 || picture.height <= 0 || std::fabs(det) < 1e-9f) return;
    const float w = float(picture.width), h = float(picture.height);
    const Area area = bounds({m({0, 0}), m({w, 0}), m({w, h}), m({0, h})}, 1);
    // Une photo est souvent réduite : on fait la moyenne de plusieurs points par pixel.
    const int samples = std::clamp(int(std::ceil(1 / m.scale())), 1, 6);
    const std::vector<float>* clip = clips_.empty() ? nullptr : &clips_.back();
    for (int y = area.top; y < area.bottom; ++y) {
        for (int x = area.left; x < area.right; ++x) {
            float sum[4] = {0, 0, 0, 0};
            for (int s = 0; s < samples * samples; ++s) {
                const float px = float(x) + (float(s % samples) + 0.5f) / float(samples) - m.e;
                const float py = float(y) + (float(s / samples) + 0.5f) / float(samples) - m.f;
                const float u = (m.d * px - m.c * py) / det - 0.5f, v = (m.a * py - m.b * px) / det - 0.5f;
                if (u < -1 || v < -1 || u >= w || v >= h) continue;
                const int u0 = int(std::floor(u)), v0 = int(std::floor(v));
                const float fu = u - float(u0), fv = v - float(v0);
                for (int k = 0; k < 4; ++k) {
                    const int cu = u0 + (k & 1), cv = v0 + (k >> 1);
                    if (cu < 0 || cv < 0 || cu >= picture.width || cv >= picture.height) continue;
                    const std::uint8_t* c = picture.rgba + (std::size_t(cv) * picture.width + cu) * 4;
                    const float weight = ((k & 1) ? fu : 1 - fu) * ((k >> 1) ? fv : 1 - fv) * float(c[3]) / 255;
                    sum[0] += float(c[0]) / 255 * weight;
                    sum[1] += float(c[1]) / 255 * weight;
                    sum[2] += float(c[2]) / 255 * weight;
                    sum[3] += weight;
                }
            }
            const std::size_t at = std::size_t(y) * width_ + x;
            const float k = alpha / float(samples * samples) * (clip ? (*clip)[at] : 1.f);
            if (sum[3] * k <= 0.002f) continue;
            float* p = &pixels_[at * 4];
            for (int i = 0; i < 4; ++i) p[i] = p[i] * (1 - sum[3] * k) + sum[i] * k;
            edge_.push_back({x, y, sum[3] * k});
        }
    }
    // Le blanc autour d'une photo suit son contour : chaque point du bord en dépose un petit rond.
    const int reach = halo_ > 0 && haloOn_ && !clip ? int(std::ceil(halo_ + 1)) : 0;
    for (const Dot& dot : edge_) {
        if (!reach) break;
        const auto solid = [&](int x, int y) { return x >= 0 && y >= 0 && x < width_ && y < height_ && pixels_[(std::size_t(y) * width_ + x) * 4 + 3] > 0.9f; };
        if (dot.a < 0.5f || (solid(dot.x - 1, dot.y) && solid(dot.x + 1, dot.y) && solid(dot.x, dot.y - 1) && solid(dot.x, dot.y + 1))) continue;
        for (int dy = -reach; dy <= reach; ++dy)
            for (int dx = -reach; dx <= reach; ++dx) {
                const int x = dot.x + dx, y = dot.y + dy;
                if (x < 0 || y < 0 || x >= width_ || y >= height_) continue;
                float& mask = haloMask_[std::size_t(y) * width_ + x];
                mask = std::max(mask, std::clamp(halo_ + 0.5f - std::hypot(float(dx), float(dy)), 0.f, 1.f) * alpha);
            }
    }
    edge_.clear();
}

void Raster::write(std::uint8_t* out, bool bgra, bool premultiplied) const {
    for (std::size_t i = 0; i < haloMask_.size(); ++i) {
        const float* p = &pixels_[i * 4];
        if (p[3] <= 0 && haloMask_[i] <= 0) {  // le vide autour de lui : plus de la moitié de l'image
            std::memset(&out[i * 4], 0, 4);
            continue;
        }
        const float under = haloMask_[i] * (1 - p[3]);  // le blanc passe derrière le dessin
        const float a = p[3] + under;
        const float k = premultiplied || a <= 0 ? 255.f : 255.f / a;
        auto byte = [](float v) { return std::uint8_t(std::clamp(v + 0.5f, 0.f, 255.f)); };
        const std::uint8_t r = byte((p[0] + under) * k), g = byte((p[1] + under) * k), b = byte((p[2] + under) * k);
        out[i * 4] = bgra ? b : r;
        out[i * 4 + 1] = g;
        out[i * 4 + 2] = bgra ? r : b;
        out[i * 4 + 3] = byte(a * 255);
    }
}

}  // namespace grib
