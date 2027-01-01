#pragma once
#include <cstdint>
#include <vector>

#include "../../../engine/raster.h"
#include "../core/payload.h"

// La tête découpée par le site, décodée une fois au départ.
struct Photo {
    std::vector<std::uint8_t> pixels;
    int width = 0, height = 0;

    static Photo decode(core::Bytes png);
    grib::Picture picture() const { return {pixels.data(), width, height}; }
    explicit operator bool() const { return width > 0; }
};
