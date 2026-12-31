#include "sprites.h"

#include <objbase.h>
#include <wincodec.h>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace {

template <typename T>
struct Com {
    T* p = nullptr;
    ~Com() {
        if (p) p->Release();
    }
    T** operator&() { return &p; }
    T* operator->() const { return p; }
};

bool keepInMemory(std::string_view anim) { return anim == "idle" || anim == "blink" || anim == "look"; }

}  // namespace

Decoder::Decoder() {
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory_));
}

Decoder::~Decoder() {
    if (factory_) factory_->Release();
}

bool Decoder::decode(core::Bytes png, Image& out) const {
    if (!factory_) return false;
    Com<IWICStream> stream;
    Com<IWICBitmapDecoder> decoder;
    Com<IWICBitmapFrameDecode> frame;
    Com<IWICFormatConverter> converter;
    UINT width = 0, height = 0;
    if (FAILED(factory_->CreateStream(&stream)) ||
        FAILED(stream->InitializeFromMemory(const_cast<BYTE*>(png.data()), DWORD(png.size()))) ||
        FAILED(factory_->CreateDecoderFromStream(stream.p, nullptr, WICDecodeMetadataCacheOnDemand, &decoder)) ||
        FAILED(decoder->GetFrame(0, &frame)) || FAILED(factory_->CreateFormatConverter(&converter)) ||
        FAILED(converter->Initialize(frame.p, GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0,
                                     WICBitmapPaletteTypeCustom)) ||
        FAILED(converter->GetSize(&width, &height)) || width == 0 || height == 0 || width > 16384 || height > 16384)
        return false;
    out.width = int(width);
    out.height = int(height);
    out.pixels.resize(std::size_t(width) * height * 4);
    return SUCCEEDED(converter->CopyPixels(nullptr, width * 4, UINT(out.pixels.size()), out.pixels.data()));
}

Image resize(const Image& source, core::Rect from, int width, int height) {
    Image out{width, height, std::vector<std::uint8_t>(std::size_t(width) * height * 4)};

    // Chaque pixel d'arrivée fait la moyenne pondérée des pixels qu'il recouvre (au moins 1 de large).
    struct Weights {
        int first;
        std::vector<float> values;
    };
    auto weights = [](int start, int length, int target) {
        std::vector<Weights> all(target);
        const double step = double(length) / target, radius = std::max(step, 1.0);
        for (int i = 0; i < target; ++i) {
            const double center = (i + 0.5) * step - 0.5;
            const int first = std::max(0, int(std::ceil(center - radius)));
            const int last = std::min(length - 1, int(std::floor(center + radius)));
            Weights& w = all[i];
            w.first = start + first;
            double sum = 0;
            for (int s = first; s <= last; ++s) {
                const double value = std::max(0.0, 1.0 - std::abs(s - center) / radius);
                w.values.push_back(float(value));
                sum += value;
            }
            for (float& value : w.values) value = float(value / sum);
        }
        return all;
    };
    const auto columns = weights(from.x, from.w, width), rows = weights(from.y, from.h, height);

    // D'abord les lignes, puis les colonnes.
    std::vector<float> wide(std::size_t(width) * from.h * 4);
    for (int y = 0; y < from.h; ++y) {
        const std::uint8_t* in = source.row(from.y + y);
        float* to = wide.data() + std::size_t(y) * width * 4;
        for (int x = 0; x < width; ++x, to += 4)
            for (std::size_t k = 0; k < columns[x].values.size(); ++k)
                for (int c = 0; c < 4; ++c) to[c] += columns[x].values[k] * in[(columns[x].first + k) * 4 + c];
    }
    std::vector<float> line(std::size_t(width) * 4);
    for (int y = 0; y < height; ++y) {
        std::fill(line.begin(), line.end(), 0.f);
        for (std::size_t k = 0; k < rows[y].values.size(); ++k) {
            const float* in = wide.data() + (rows[y].first - from.y + k) * width * 4;
            for (std::size_t i = 0; i < line.size(); ++i) line[i] += rows[y].values[k] * in[i];
        }
        std::uint8_t* to = out.pixels.data() + std::size_t(y) * width * 4;
        for (std::size_t i = 0; i < line.size(); ++i) to[i] = std::uint8_t(std::min(255.f, line[i] + 0.5f));
    }
    return out;
}

void Canvas::release() {
    if (dc_) {
        SelectObject(dc_, previous_);
        DeleteObject(bitmap_);
        DeleteDC(dc_);
    }
    dc_ = nullptr;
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

void Canvas::clear() {
    if (bits_) std::memset(bits_, 0, std::size_t(width_) * height_ * 4);
}

void Canvas::draw(const Image& image, int x, int y) {
    if (!bits_) return;
    const int left = std::max(0, x), right = std::min(width_, x + image.width);
    for (int row = std::max(0, y); row < std::min(height_, y + image.height) && left < right; ++row)
        std::memcpy(bits_ + (std::size_t(row) * width_ + left) * 4, image.row(row - y) + std::size_t(left - x) * 4,
                    std::size_t(right - left) * 4);
}

void Canvas::present(HWND window, int x, int y) const {
    POINT to{x, y}, from{0, 0};
    SIZE size{width_, height_};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(window, nullptr, &to, &size, dc_, &from, 0, &blend, ULW_ALPHA);
}

void Sprites::setDpi(int dpi) {
    if (dpi == dpi_) return;
    dpi_ = dpi;
    cache_.clear();
}

void Sprites::draw(std::string_view anim, int frame, Canvas& canvas) {
    canvas.clear();
    const Strip& s = strip(anim);
    if (frame >= 0 && std::size_t(frame) < s.frames.size()) canvas.draw(s.frames[frame], s.x, s.y);
}

const Sprites::Strip& Sprites::strip(std::string_view name) {
    if (const auto found = cache_.find(name); found != cache_.end()) return found->second;
    std::erase_if(cache_, [](const auto& item) { return !keepInMemory(item.first); });
    const core::Anim* anim = manifest_.anim(name);
    return cache_.emplace(std::string(name), anim ? load(*anim) : Strip{}).first->second;
}

Sprites::Strip Sprites::load(const core::Anim& anim) const {
    Strip strip;
    Image sheet;
    const auto png = payload_.find("anim:" + anim.name);
    const core::Rect box = anim.box;
    const int rows = (anim.frames + anim.columns - 1) / anim.columns;
    if (!png || !decoder_.decode(*png, sheet)) return strip;
    if (sheet.width < box.w * anim.columns || sheet.height < box.h * rows) return strip;

    // Arrondir les deux bords plutôt que la largeur garde toutes les animations alignées entre elles.
    auto scaled = [&](int v) { return MulDiv(v, dpi_, 96 * manifest_.scale); };
    strip.x = scaled(box.x);
    strip.y = scaled(box.y);
    const int width = std::max(1, scaled(box.x + box.w) - strip.x), height = std::max(1, scaled(box.y + box.h) - strip.y);
    strip.frames.reserve(anim.frames);
    for (int i = 0; i < anim.frames; ++i)
        strip.frames.push_back(resize(
            sheet, {i % anim.columns * box.w, i / anim.columns * box.h, box.w, box.h}, width, height));
    return strip;
}
