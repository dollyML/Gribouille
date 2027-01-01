#pragma once
#include <string>
#include <string_view>
#include <vector>

// La garde-robe : des tenues, chacune écrite comme un morceau d'apparence (« hat=band,e5243b;top=tee,3f8ae0 »).
// Les mêmes règles que sur le site, dans web/src/data/wardrobe.ts.
namespace core {

inline constexpr std::size_t kOutfits = 60;  // au-delà, la plus ancienne s'en va

// Ce qu'il porte, sans son corps, son visage ni ses cheveux.
std::string outfitOf(std::string_view look);
// La même personne dans cette tenue.
std::string wearing(std::string_view look, std::string_view outfit);

// Une tenue par ligne, la dernière portée en premier. Ce qui n'est pas une tenue est laissé de côté.
std::vector<std::string> readOutfits(std::string_view text);
std::string writeOutfits(const std::vector<std::string>& outfits);
// La range en premier, sans doublon.
void keepOutfit(std::vector<std::string>& outfits, const std::string& outfit);

}  // namespace core
