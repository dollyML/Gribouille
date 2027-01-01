#pragma once
#include <optional>
#include <string>
#include <string_view>

// Ce qu'on demande au service météo Open-Meteo, et ce qu'on comprend de ses réponses.
// Rien ne part tant que l'utilisateur n'a pas écrit sa ville dans les réglages.
namespace core {

inline constexpr char kCityHost[] = "geocoding-api.open-meteo.com";
inline constexpr char kWeatherHost[] = "api.open-meteo.com";

struct City {
    std::string name, country;
    std::string latitude, longitude;  // en texte, à un centième de degré : assez pour la météo
};

enum class Sky { Unknown, Clear, Cloudy, Rain, Snow };
struct Weather {
    Sky sky = Sky::Unknown;
    float celsius = 1000;  // plus de 900 : inconnue
};

std::string cityPath(std::string_view typed, bool french);
std::string weatherPath(std::string_view latitude, std::string_view longitude);
std::optional<City> readCity(std::string_view json);
std::optional<Weather> readWeather(std::string_view json);

}  // namespace core
