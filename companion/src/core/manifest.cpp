#include "manifest.h"

#include <charconv>

namespace core {
namespace {

constexpr int kMaxSide = 8192;

std::vector<std::string_view> split(std::string_view text, char separator) {
    std::vector<std::string_view> parts;
    while (true) {
        const auto at = text.find(separator);
        parts.push_back(text.substr(0, at));
        if (at == std::string_view::npos) return parts;
        text.remove_prefix(at + 1);
    }
}

// Lit parts[from..] dans les entiers donnés ; refuse tout ce qui n'est pas un nombre entre 0 et `max`.
template <typename... Ints>
bool readInts(const std::vector<std::string_view>& parts, std::size_t from, int max, Ints&... out) {
    if (parts.size() != from + sizeof...(out)) return false;
    auto one = [&](int& value) {
        const std::string_view part = parts[from++];
        const auto [end, error] = std::from_chars(part.data(), part.data() + part.size(), value);
        return error == std::errc{} && end == part.data() + part.size() && value >= 0 && value <= max;
    };
    return (one(out) && ...);
}

// L'identifiant sert de nom de clé de registre : lettres, chiffres et tirets seulement.
bool validId(std::string_view id) {
    if (id.empty() || id.size() > 64) return false;
    return id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") == std::string_view::npos;
}

}  // namespace

const Anim* Manifest::anim(std::string_view wanted) const {
    for (const Anim& a : anims)
        if (a.name == wanted) return &a;
    return nullptr;
}

const Panel* Manifest::panel(std::string_view wanted) const {
    for (const Panel& p : panels)
        if (p.name == wanted) return &p;
    return nullptr;
}

std::optional<Manifest> Manifest::parse(std::string_view text) {
    Manifest m;
    for (std::string_view line : split(text, '\n')) {
        if (line.empty()) continue;
        const auto equal = line.find('=');
        if (equal == std::string_view::npos) return std::nullopt;
        const std::string_view key = line.substr(0, equal), value = line.substr(equal + 1);
        const auto parts = split(value, ',');
        bool ok = true;
        if (key == "id") {
            m.id = value;
        } else if (key == "name") {
            m.name = value;
        } else if (key == "cell") {
            ok = readInts(parts, 0, kMaxSide, m.cellWidth, m.cellHeight, m.scale);
        } else if (key == "sleep") {
            ok = readInts(parts, 0, 86'400'000, m.sleepAfterMs, m.sleepForMs);
        } else if (key == "anim") {
            Anim a;
            a.name = parts[0];
            ok = readInts(parts, 1, kMaxSide, a.frames, a.columns, a.fps, a.box.x, a.box.y, a.box.w, a.box.h) &&
                 a.frames > 0 && a.columns > 0 && a.fps > 0 && a.box.w > 0 && a.box.h > 0;
            m.anims.push_back(std::move(a));
        } else if (key == "panel") {
            Panel p;
            p.name = parts[0];
            ok = readInts(parts, 1, kMaxSide, p.width, p.height) && p.width > 0 && p.height > 0;
            m.panels.push_back(std::move(p));
        } else if (key == "button") {
            Button b;
            b.name = parts[0];
            ok = !m.panels.empty() && readInts(parts, 1, kMaxSide, b.rect.x, b.rect.y, b.rect.w, b.rect.h);
            if (ok) m.panels.back().buttons.push_back(std::move(b));
        }
        // Une clé inconnue vient d'un site plus récent : on l'ignore.
        if (!ok) return std::nullopt;
    }
    if (!validId(m.id) || m.cellWidth == 0 || m.cellHeight == 0 || m.scale == 0) return std::nullopt;
    if (m.sleepAfterMs == 0 || m.sleepForMs == 0) return std::nullopt;
    return m;
}

}  // namespace core
