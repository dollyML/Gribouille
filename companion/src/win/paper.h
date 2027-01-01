#pragma once
#include <windows.h>

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "../../../engine/pen.h"

// L'image d'une fenêtre transparente, posée par-dessus le reste.
class Canvas {
public:
    Canvas() = default;
    ~Canvas() { release(); }
    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;

    void resize(int width, int height);
    void take(const grib::Raster& raster);  // de la même taille
    void keepColumns(int from, int to);     // efface ce qui dépasse, par exemple sur l'écran d'à côté
    void present(HWND window, int x, int y, float opacity = 1) const;
    std::uint8_t* row(int y) { return bits_ + std::size_t(y) * std::size_t(width_) * 4; }
    HDC dc() const { return dc_; }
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

// L'écriture du carnet. Tailles en pixels de l'écran.
class Letters {
public:
    explicit Letters(HINSTANCE instance);
    ~Letters();
    Letters(const Letters&) = delete;
    Letters& operator=(const Letters&) = delete;

    struct Hand {
        int size = 16;
        bool bold = false, centered = false, oneLine = false;
    };
    SIZE measure(const std::wstring& text, const Hand& hand, int width);
    void write(Canvas& canvas, const RECT& box, const std::wstring& text, const Hand& hand, grib::Color color);

private:
    HFONT font(const Hand& hand);
    HANDLE loaded_[2]{};
    HDC dc_ = nullptr;
    Canvas ink_;
    std::map<std::pair<int, bool>, HFONT> fonts_;
};
