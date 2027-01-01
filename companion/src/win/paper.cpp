#include "paper.h"

#include <algorithm>
#include <cstring>

namespace {

UINT format(const Letters::Hand& hand) {
    return DT_NOPREFIX | (hand.centered ? DT_CENTER : DT_LEFT) |
           (hand.oneLine ? DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS : DT_WORDBREAK);
}

}  // namespace

void Canvas::release() {
    if (dc_) {
        SelectObject(dc_, previous_);
        DeleteObject(bitmap_);
        DeleteDC(dc_);
    }
    dc_ = nullptr;
    bits_ = nullptr;
}

void Canvas::resize(int width, int height) {
    if (dc_ && width == width_ && height == height_) return;
    release();
    width_ = width;
    height_ = height;
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof info.bmiHeader;
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    dc_ = CreateCompatibleDC(nullptr);
    bitmap_ = CreateDIBSection(dc_, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    previous_ = SelectObject(dc_, bitmap_);
    bits_ = static_cast<std::uint8_t*>(bits);
}

void Canvas::take(const grib::Raster& raster) {
    if (bits_) raster.write(bits_, true, true);
}

void Canvas::keepColumns(int from, int to) {
    from = std::clamp(from, 0, width_);
    to = std::clamp(to, from, width_);
    if (!bits_ || (from == 0 && to == width_)) return;
    for (int y = 0; y < height_; ++y) {
        std::memset(row(y), 0, std::size_t(from) * 4);
        std::memset(row(y) + std::size_t(to) * 4, 0, std::size_t(width_ - to) * 4);
    }
}

void Canvas::present(HWND window, int x, int y, float opacity) const {
    POINT to{x, y}, from{0, 0};
    SIZE size{width_, height_};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, BYTE(opacity * 255 + 0.5f), AC_SRC_ALPHA};
    UpdateLayeredWindow(window, nullptr, &to, &size, dc_, &from, 0, &blend, ULW_ALPHA);
}

Letters::Letters(HINSTANCE instance) : dc_(CreateCompatibleDC(nullptr)) {
    for (int i = 0; i < 2; ++i) {
        const HRSRC found = FindResourceW(instance, MAKEINTRESOURCEW(10 + i), RT_RCDATA);
        const HGLOBAL data = found ? LoadResource(instance, found) : nullptr;
        DWORD count = 0;
        if (data) loaded_[i] = AddFontMemResourceEx(LockResource(data), SizeofResource(instance, found), nullptr, &count);
    }
}

Letters::~Letters() {
    for (const auto& [_, font] : fonts_) DeleteObject(font);
    for (const HANDLE font : loaded_)
        if (font) RemoveFontMemResourceEx(font);
    DeleteDC(dc_);
}

HFONT Letters::font(const Hand& hand) {
    HFONT& font = fonts_[{hand.size, hand.bold}];
    // Un prénom en arabe ou en japonais : Windows prend tout seul les signes manquants dans une autre police.
    if (!font)
        font = CreateFontW(-hand.size, 0, 0, 0, hand.bold ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                           CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Shantell Gribouille");
    return font;
}

SIZE Letters::measure(const std::wstring& text, const Hand& hand, int width) {
    const HGDIOBJ before = SelectObject(dc_, font(hand));
    RECT box{0, 0, width, 0};
    DrawTextW(dc_, text.c_str(), int(text.size()), &box, format(hand) | DT_CALCRECT);
    SelectObject(dc_, before);
    return {box.right, box.bottom};
}

// Windows ne sait pas écrire sur une image transparente : on écrit en blanc sur noir à côté,
// et la clarté obtenue devient l'épaisseur de l'encre.
void Letters::write(Canvas& canvas, const RECT& box, const std::wstring& text, const Hand& hand, grib::Color color) {
    const int width = box.right - box.left, height = box.bottom - box.top;
    if (width <= 0 || height <= 0 || text.empty()) return;
    ink_.resize(width, height);
    std::memset(ink_.row(0), 0, std::size_t(width) * std::size_t(height) * 4);
    const HGDIOBJ before = SelectObject(ink_.dc(), font(hand));
    SetBkMode(ink_.dc(), TRANSPARENT);
    SetTextColor(ink_.dc(), RGB(255, 255, 255));
    RECT inside{0, 0, width, height};
    DrawTextW(ink_.dc(), text.c_str(), int(text.size()), &inside, format(hand));
    GdiFlush();
    SelectObject(ink_.dc(), before);

    const float bgr[3] = {color.b * 255, color.g * 255, color.r * 255};
    for (int y = std::max<int>(0, -box.top); y < height && box.top + y < canvas.height(); ++y) {
        const std::uint8_t* from = ink_.row(y);
        std::uint8_t* to = canvas.row(box.top + y) + std::ptrdiff_t(box.left) * 4;
        for (int x = 0; x < width && box.left + x < canvas.width(); ++x) {
            if (box.left + x < 0) continue;
            const float a = float(from[x * 4 + 1]) / 255 * color.a;
            if (a <= 0) continue;
            std::uint8_t* pixel = to + x * 4;
            for (int c = 0; c < 3; ++c) pixel[c] = std::uint8_t(bgr[c] * a + float(pixel[c]) * (1 - a) + 0.5f);
            pixel[3] = std::uint8_t(255 * a + float(pixel[3]) * (1 - a) + 0.5f);
        }
    }
}
