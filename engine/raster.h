#pragma once
#include <cstdint>
#include <vector>

// Le papier : transforme des points en pixels, avec des bords lisses. Aucun appel au système :
// le même code dessine dans le .exe et, compilé en WebAssembly, sur le site.
namespace grib {

struct Pt {
    float x = 0, y = 0;
};

struct Color {
    float r = 0, g = 0, b = 0, a = 0;  // de 0 à 1 ; a = 0 : rien à dessiner
    bool visible() const { return a > 0; }
    bool operator==(const Color&) const = default;
};
constexpr Color rgb(std::uint32_t hex, float alpha = 1) {
    return {float(hex >> 16 & 255) / 255, float(hex >> 8 & 255) / 255, float(hex & 255) / 255, alpha};
}
Color mix(Color from, Color to, float amount);
// Éclaircit (amount > 0) ou assombrit (amount < 0), en gardant la couleur vive.
Color shade(Color color, float amount);

struct Matrix {
    float a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;
    Pt operator()(Pt p) const { return {a * p.x + c * p.y + e, b * p.x + d * p.y + f}; }
    Matrix then(const Matrix& inner) const;  // applique `inner`, puis cette matrice
    float scale() const;
};

// Une image RVBA, non prémultipliée.
struct Picture {
    const std::uint8_t* rgba = nullptr;
    int width = 0, height = 0;
};

class Raster {
public:
    void resize(int width, int height);
    void clear();
    int width() const { return width_; }
    int height() const { return height_; }

    void fill(const std::vector<Pt>& shape, Color color);
    // La partie de `shape` que `lit` ne couvre pas : l'ombre d'un objet éclairé de côté.
    void fillOutside(const std::vector<Pt>& shape, const std::vector<Pt>& lit, Color color);
    // `widths` : l'épaisseur en chaque point, pour un trait qui s'affine.
    void stroke(const std::vector<Pt>& line, bool closed, const std::vector<float>& widths, Color color);
    void picture(const Picture& picture, const Matrix& place, float alpha);

    // Rien ne dépasse de la forme jusqu'au popClip().
    void pushClip(const std::vector<Pt>& shape);
    void popClip();

    // Bord d'autocollant : `halo` pixels de blanc autour de tout ce qui a un contour.
    void setHalo(float pixels) { halo_ = pixels; }
    void setHaloOn(bool on) { haloOn_ = on; }
    // Pixels prémultipliés, ligne du haut d'abord. `bgra` : l'ordre de Windows.
    void write(std::uint8_t* out, bool bgra, bool premultiplied) const;

private:
    struct Area {
        int left = 0, top = 0, right = 0, bottom = 0;
        bool empty() const { return left >= right || top >= bottom; }
    };
    Area cover(const std::vector<Pt>& shape, std::vector<float>& out);
    Area distance(const std::vector<Pt>& line, bool closed, const std::vector<float>& widths, float grow, std::vector<float>& out);
    void blend(const Area& area, std::vector<float>& coverage, Color color);
    Area bounds(const std::vector<Pt>& shape, float margin) const;

    int width_ = 0, height_ = 0;
    float halo_ = 0;
    bool haloOn_ = true;
    std::vector<float> pixels_;  // RVBA prémultiplié
    std::vector<float> haloMask_;
    std::vector<float> scratch_, scratch2_;
    std::vector<std::vector<float>> clips_;
    struct Dot {
        int x, y;
        float a;
    };
    std::vector<Dot> edge_;
};

}  // namespace grib
