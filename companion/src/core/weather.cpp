#include "weather.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace core {
namespace {

// Le texte qui suit « "clé": ». Les réponses d'Open-Meteo sont plates et petites : pas besoin d'un vrai lecteur JSON.
std::string_view after(std::string_view json, std::string_view key) {
    const std::string quoted = "\"" + std::string(key) + "\"";
    auto at = json.find(quoted);
    if (at == std::string_view::npos) return {};
    at = json.find_first_not_of(" \t\r\n:", at + quoted.size());
    return at == std::string_view::npos ? std::string_view{} : json.substr(at);
}

std::optional<double> number(std::string_view json, std::string_view key) {
    const std::string text(after(json, key).substr(0, 32));
    char* end = nullptr;
    const double value = std::strtod(text.c_str(), &end);
    if (end == text.c_str() || !std::isfinite(value)) return std::nullopt;
    return value;
}

void addUtf8(std::string& out, unsigned code) {
    if (code < 0x80) {
        out += char(code);
    } else if (code < 0x800) {
        out += char(0xC0 | code >> 6), out += char(0x80 | (code & 63));
    } else {
        out += char(0xE0 | code >> 12), out += char(0x80 | (code >> 6 & 63)), out += char(0x80 | (code & 63));
    }
}

std::string text(std::string_view json, std::string_view key) {
    std::string_view rest = after(json, key);
    std::string out;
    if (rest.empty() || rest[0] != '"') return out;
    for (std::size_t i = 1; i < rest.size() && rest[i] != '"' && out.size() < 80; ++i) {
        if (rest[i] != '\\') {
            out += rest[i];
        } else if (i + 5 < rest.size() && rest[i + 1] == 'u') {
            addUtf8(out, unsigned(std::strtoul(std::string(rest.substr(i + 2, 4)).c_str(), nullptr, 16)));
            i += 5;
        } else if (i + 1 < rest.size()) {
            out += rest[++i];
        }
    }
    return out;
}

std::string hundredth(double value) {
    char out[32];
    std::snprintf(out, sizeof out, "%.2f", value);
    return out;
}

std::string escaped(std::string_view typed) {
    std::string out;
    for (const char c : typed) {
        const bool plain = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-';
        char code[4];
        std::snprintf(code, sizeof code, "%%%02X", unsigned(static_cast<unsigned char>(c)));
        plain ? out += c : out += code;
    }
    return out;
}

}  // namespace

std::string cityPath(std::string_view typed, bool french) {
    return "/v1/search?count=1&format=json&language=" + std::string(french ? "fr" : "en") + "&name=" + escaped(typed);
}

std::string weatherPath(std::string_view latitude, std::string_view longitude) {
    return "/v1/forecast?current=temperature_2m,weather_code&latitude=" + escaped(latitude) + "&longitude=" + escaped(longitude);
}

std::optional<City> readCity(std::string_view json) {
    const std::string_view results = after(json, "results");
    const auto latitude = number(results, "latitude"), longitude = number(results, "longitude");
    City city{text(results, "name"), text(results, "country"), {}, {}};
    if (!latitude || !longitude || std::fabs(*latitude) > 90 || std::fabs(*longitude) > 180 || city.name.empty()) return std::nullopt;
    city.latitude = hundredth(*latitude);
    city.longitude = hundredth(*longitude);
    return city;
}

std::optional<Weather> readWeather(std::string_view json) {
    const std::string_view current = after(json, "current");
    const auto celsius = number(current, "temperature_2m"), code = number(current, "weather_code");
    if (!celsius || !code || std::fabs(*celsius) > 90) return std::nullopt;
    const int c = int(*code);  // codes de l'Organisation météorologique mondiale
    const Sky sky = c <= 1 ? Sky::Clear
                    : c <= 48 ? Sky::Cloudy
                    : (c >= 71 && c <= 77) || c == 85 || c == 86 ? Sky::Snow
                                                                : Sky::Rain;
    return Weather{sky, float(*celsius)};
}

}  // namespace core
