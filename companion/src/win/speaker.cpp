#include "speaker.h"

#include <windows.h>
#include <mmsystem.h>

void Speaker::play(const std::vector<std::int16_t>& samples, int rate) {
    stop();
    const auto number = [this](std::uint32_t value, int bytes) {
        for (; bytes > 0; --bytes, value >>= 8) wave_ += char(value & 255);
    };
    const std::uint32_t size = std::uint32_t(samples.size() * sizeof(std::int16_t));
    wave_.reserve(44 + size);
    wave_ += "RIFF", number(36 + size, 4), wave_ += "WAVEfmt ";
    number(16, 4), number(1, 2), number(1, 2), number(std::uint32_t(rate), 4), number(std::uint32_t(rate) * 2, 4), number(2, 2), number(16, 2);
    wave_ += "data", number(size, 4);
    wave_.append(reinterpret_cast<const char*>(samples.data()), size);
    // Sans haut-parleur, il ne se passe rien : il joue en silence.
    PlaySoundW(reinterpret_cast<const wchar_t*>(wave_.data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

void Speaker::stop() {
    if (!playing()) return;
    PlaySoundW(nullptr, nullptr, 0);
    wave_.clear();
}
