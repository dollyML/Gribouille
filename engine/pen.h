#pragma once
#include <initializer_list>

#include "raster.h"

// Le crayon : chaque forme est une suite de points légèrement déplacés, comme un trait fait à la main.
namespace grib {

inline constexpr Color kInk = rgb(0x2c2a35);
inline constexpr Color kPaper = rgb(0xffffff);
inline constexpr Color kNone{};

struct Path {
    std::vector<Pt> points;
    bool closed = true;
};

using Pts = std::vector<Pt>;
Path ellipse(float cx, float cy, float rx, float ry, float rot = 0);
inline Path circle(float cx, float cy, float r) { return ellipse(cx, cy, r, r); }
Path curve(const Pts& through, bool closed = false);  // courbe douce qui passe par tous les points
inline Path blob(const Pts& through) { return curve(through, true); }
Path poly(const Pts& corners, bool closed = true);    // les coins restent des coins
Path roundRect(float x, float y, float w, float h, float r);
Path limb(Pt from, Pt bend, Pt to, float startWidth, float endWidth);
Path star(float cx, float cy, float r, int tips = 5, float inner = 0.45f);
Path heart(float cx, float cy, float r);
Path mirrored(Path path);  // de l'autre côté de l'axe vertical

struct Style {
    Color fill = kNone;
    Color line = kInk;
    float width = 2.4f;
    float shadow = 0;  // force de l'ombre portée à l'intérieur, à l'opposé de la lumière
    float taper = 0;   // 1 : le trait s'affine jusqu'à rien aux deux bouts
};
inline Style flat(Color fill) { return {fill, kNone}; }
inline Style inked(Color fill, float shadow = 0.16f, float width = 2.4f) { return {fill, kInk, width, shadow}; }
inline Style line(Color color, float width, float taper = 0) { return {kNone, color, width, 0, taper}; }

class Pen {
public:
    explicit Pen(Raster& raster, Matrix start, int boil = 0) : raster_(raster), matrix_(start), boil_(boil) {}

    // Le dessin apparaît trait par trait : `amount` de 0 à 1, sur `total` formes.
    void reveal(float amount, int total) { reveal_ = amount, total_ = total; }
    int count() const { return count_; }

    void draw(const Path& path, const Style& style);
    void line(std::initializer_list<Pt> points, Color color, float width, float taper = 0);
    void picture(const Picture& picture, float x, float y, float w, float h);

    template <typename Content>
    void inside(const Path& path, Content&& content) {
        if (!dry()) raster_.pushClip(place(path, 0, 0));
        content();
        if (!dry()) raster_.popClip();
    }
    template <typename Content>
    void at(float x, float y, float rot, float sx, float sy, Content&& content) {
        const Matrix before = matrix_;
        move(x, y, rot, sx, sy);
        content();
        matrix_ = before;
    }

    float alpha = 1;
    float wobble = 0.5f;
    bool halo = true;

private:
    void move(float x, float y, float rot, float sx, float sy);
    std::vector<Pt> place(const Path& path, std::uint32_t seed, float amount) const;
    bool dry() const { return raster_.width() == 0; }

    Raster& raster_;
    Matrix matrix_;
    int boil_ = 0;
    int count_ = 0, total_ = 1;
    float reveal_ = 1;
};

// Bruit doux entre -1 et 1.
float noise(std::uint32_t seed, float x);

}  // namespace grib
