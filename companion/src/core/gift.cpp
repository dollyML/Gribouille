#include "gift.h"

#include <algorithm>
#include <cstdio>

#include "outfit.h"

namespace core {
namespace {

constexpr const char* kPhrases[kWords][2] = {
    {"Prends-en bien soin !", "Take good care of them!"},
    {"Un petit cadeau pour toi !", "A little gift for you!"},
    {"Ça m’a fait penser à toi.", "This made me think of you."},
    {"Pour te faire sourire !", "To make you smile!"},
    {"Bon anniversaire !", "Happy birthday!"},
    {"Merci pour tout !", "Thanks for everything!"},
    {"Bon courage !", "Hang in there!"},
    {"Tu me manques !", "I miss you!"},
    {"Félicitations !", "Congratulations!"},
    {"Joyeuses fêtes !", "Happy holidays!"},
};

// Un nom venu d'ailleurs : sans caractères de contrôle, et pas plus long que dans l'atelier.
std::string tidy(std::string_view text) {
    std::string name;
    for (const char c : text)
        if (static_cast<unsigned char>(c) >= 32 && c != 127) name += c;
    if (name.size() > 60) {
        std::size_t end = 60;
        while (end && (static_cast<unsigned char>(name[end]) & 0xC0) == 0x80) --end;  // jamais au milieu d'une lettre accentuée
        name.resize(end);
    }
    return name;
}

bool plain(std::string_view text) { return !text.empty() && text.size() <= 64 && text.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") == std::string_view::npos; }

}  // namespace

std::string Gift::write() const {
    return "version=1\nkind=" + std::string(outfit ? "outfit" : "pet") + "\nfrom=" + from + "\ngiver=" + tidy(giver) + "\nwords=" + std::to_string(words) + (outfit ? "\nwear=" + wear : "");
}

std::optional<Gift> Gift::of(const std::optional<Payload>& payload) {
    const Bytes data = payload ? payload->find("gift").value_or(Bytes{}) : Bytes{};
    if (data.empty()) return std::nullopt;
    std::string_view text(reinterpret_cast<const char*>(data.data()), data.size());
    Gift gift;
    std::string_view kind;
    while (!text.empty()) {
        const std::string_view line = text.substr(0, text.find('\n'));
        text.remove_prefix(std::min(text.size(), line.size() + 1));
        const auto equal = line.find('=');
        if (equal == std::string_view::npos) continue;
        const std::string_view key = line.substr(0, equal), value = line.substr(equal + 1);
        if (key == "kind") kind = value;
        else if (key == "from") gift.from = value;
        else if (key == "giver") gift.giver = tidy(value);
        else if (key == "wear") gift.wear = outfitOf(value);
        else if (key == "words") gift.words = value.size() == 1 && value[0] >= '0' && value[0] <= '9' ? value[0] - '0' : 0;
    }
    gift.outfit = kind == "outfit";
    if (!plain(gift.from) || (kind != "pet" && kind != "outfit")) return std::nullopt;
    if (gift.outfit ? gift.wear.empty() : !Manifest::of(payload)) return std::nullopt;
    return gift;
}

std::string Gift::key(const std::optional<Manifest>& manifest) const {
    const std::string what = outfit ? "outfit:" + from + ":" + wear : "pet:" + (manifest ? manifest->id : std::string());
    char name[9];
    std::snprintf(name, sizeof name, "%08x", unsigned(crc32({reinterpret_cast<const std::uint8_t*>(what.data()), what.size()})));
    return name;
}

const char* wordsOf(int which, bool french) { return kPhrases[which >= 0 && which < kWords ? which : 0][french ? 0 : 1]; }

bool receive(std::string& seen, const std::string& key) {
    if (("," + seen + ",").find("," + key + ",") != std::string::npos) return false;
    seen += (seen.empty() ? "" : ",") + key;
    if (seen.size() > 3600) seen.erase(0, seen.find(',') + 1);  // les plus vieux s'oublient, après quatre cents cadeaux
    return true;
}

}  // namespace core
