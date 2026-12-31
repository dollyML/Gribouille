#pragma once
#include <windows.h>

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "../core/manifest.h"
#include "../core/payload.h"

struct IWICImagingFactory;

// Une image prête pour UpdateLayeredWindow : BGRA, alpha prémultiplié.
struct Image {
    int width = 0, height = 0;
    std::vector<std::uint8_t> pixels;
    const std::uint8_t* row(int y) const { return pixels.data() + std::size_t(y) * width * 4; }
};

// Décode et redimensionne les PNG contenus dans le .exe.
class Decoder {
public:
    Decoder();
    ~Decoder();
    Decoder(const Decoder&) = delete;
    Decoder& operator=(const Decoder&) = delete;

    bool decode(core::Bytes png, Image& out) const;

private:
    IWICImagingFactory* factory_ = nullptr;
};

// Copie la zone `from` de `source` vers une image width×height, par moyenne de surface.
Image resize(const Image& source, core::Rect from, int width, int height);

// Fenêtre transparente affichée par-dessus le reste.
class Canvas {
public:
    ~Canvas() { release(); }
    void resize(int width, int height);
    void clear();
    void draw(const Image& image, int x, int y);
    void present(HWND window, int x, int y) const;
    int width() const { return width_; }
    int height() const { return height_; }

private:
    void release();
    HDC dc_ = nullptr;
    HBITMAP bitmap_ = nullptr;
    HGDIOBJ previous_ = nullptr;
    std::uint8_t* bits_ = nullptr;
    int width_ = 0, height_ = 0;
};

// Les animations du compagnon à la bonne taille d'écran. Les animations de repos restent en mémoire ;
// des autres, on ne garde que la dernière utilisée.
class Sprites {
public:
    Sprites(const core::Manifest& manifest, const core::Payload& payload, const Decoder& decoder)
        : manifest_(manifest), payload_(payload), decoder_(decoder) {}

    void setDpi(int dpi);
    void draw(std::string_view anim, int frame, Canvas& canvas);
    int px(int logical) const { return MulDiv(logical, dpi_, 96); }

private:
    struct Strip {
        std::vector<Image> frames;
        int x = 0, y = 0;
    };
    const Strip& strip(std::string_view anim);
    Strip load(const core::Anim& anim) const;

    const core::Manifest& manifest_;
    const core::Payload& payload_;
    const Decoder& decoder_;
    int dpi_ = 96;
    std::map<std::string, Strip, std::less<>> cache_;
};
