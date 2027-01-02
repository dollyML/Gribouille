#include "manifest.h"

#include <algorithm>

namespace core {
namespace {

// L'identifiant sert de nom de clé de registre et de fichier : lettres, chiffres et tirets seulement.
bool validId(std::string_view id) {
    return !id.empty() && id.size() <= 64 &&
           id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") == std::string_view::npos;
}

}  // namespace

std::optional<Manifest> Manifest::parse(std::string_view text) {
    Manifest m;
    std::string_view version;
    while (!text.empty()) {
        const std::string_view line = text.substr(0, text.find('\n'));
        text.remove_prefix(std::min(text.size(), line.size() + 1));
        const auto equal = line.find('=');
        if (equal == std::string_view::npos) continue;
        const std::string_view key = line.substr(0, equal), value = line.substr(equal + 1);
        if (key == "version") version = value;
        else if (key == "id") m.id = value;
        else if (key == "name") m.name = value;
        else if (key == "lang") m.french = value != "en";
        else if (key == "nature") m.nature = value;
        else if (key == "look") m.look = value;
    }
    if (version != "2" || !validId(m.id) || m.look.empty()) return std::nullopt;
    return m;
}

std::optional<Manifest> Manifest::of(const std::optional<Payload>& payload) {
    const auto text = payload ? payload->find("manifest") : std::nullopt;
    if (!text) return std::nullopt;
    return parse({reinterpret_cast<const char*>(text->data()), text->size()});
}

std::string Manifest::with(std::string_view text, std::string_view key, std::string_view value) {
    std::string next;
    while (!text.empty()) {
        const std::string_view line = text.substr(0, text.find('\n'));
        text.remove_prefix(std::min(text.size(), line.size() + 1));
        if (line.substr(0, line.find('=')) != key) next.append(line) += '\n';
    }
    return next.append(key).append("=").append(value);
}

bool Manifest::firstGeneration(std::string_view text) {
    return text.starts_with("id=") && text.find("\ncell=") != std::string_view::npos;
}

}  // namespace core
