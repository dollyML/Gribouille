#include "outfit.h"

#include <algorithm>
#include <iterator>

namespace core {
namespace {

// Toujours dans cet ordre : deux tenues pareilles s'écrivent pareil.
constexpr std::string_view kWorn[] = {"hat", "glasses", "top", "pattern", "number", "gloves", "bottom", "shoes", "neck", "back", "hand"};

template <typename Each>
void eachPiece(std::string_view text, char separator, Each each) {
    while (!text.empty()) {
        const std::string_view piece = text.substr(0, text.find(separator));
        text.remove_prefix(std::min(text.size(), piece.size() + 1));
        if (!piece.empty()) each(piece);
    }
}

std::string_view slotOf(std::string_view piece) { return piece.substr(0, piece.find('=')); }
bool isWorn(std::string_view piece) { return std::find(std::begin(kWorn), std::end(kWorn), slotOf(piece)) != std::end(kWorn); }

bool isPiece(std::string_view piece) {
    return piece.size() < 40 && piece.find('=') + 1 < piece.size() && piece.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEF0123456789=,") == std::string_view::npos;
}

void add(std::string& text, std::string_view piece) {
    if (!text.empty()) text += ';';
    text += piece;
}

}  // namespace

std::string outfitOf(std::string_view look) {
    std::string outfit;
    for (const std::string_view slot : kWorn)
        eachPiece(look, ';', [&](std::string_view piece) {
            if (slotOf(piece) == slot && isPiece(piece)) add(outfit, piece);
        });
    return outfit;
}

std::string wearing(std::string_view look, std::string_view outfit) {
    std::string next;
    eachPiece(look, ';', [&](std::string_view piece) {
        if (!isWorn(piece)) add(next, piece);
    });
    if (const std::string worn = outfitOf(outfit); !worn.empty()) add(next, worn);
    return next;
}

std::vector<std::string> readOutfits(std::string_view text) {
    std::vector<std::string> outfits;
    eachPiece(text, '\n', [&](std::string_view line) {
        std::string outfit = outfitOf(line.substr(0, line.find('\r')));
        if (!outfit.empty() && outfits.size() < kOutfits && std::find(outfits.begin(), outfits.end(), outfit) == outfits.end()) outfits.push_back(std::move(outfit));
    });
    return outfits;
}

std::string writeOutfits(const std::vector<std::string>& outfits) {
    std::string text;
    for (const std::string& outfit : outfits) text += outfit + '\n';
    return text;
}

void keepOutfit(std::vector<std::string>& outfits, const std::string& outfit) {
    if (outfit.empty()) return;
    std::erase(outfits, outfit);
    outfits.insert(outfits.begin(), outfit);
    if (outfits.size() > kOutfits) outfits.resize(kOutfits);
}

}  // namespace core
