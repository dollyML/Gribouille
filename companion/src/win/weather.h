#pragma once
#include <windows.h>

#include <string>

#include "../core/weather.h"

// Interroge Open-Meteo sans bloquer le compagnon. La réponse arrive par un message à `window` ;
// son LPARAM est à reprendre avec online::take, vide si Internet ne répond pas ou si la ville est inconnue.
namespace online {

void findCity(HWND window, UINT message, const std::string& typed, bool french);          // core::City
void askWeather(HWND window, UINT message, const std::string& latitude, const std::string& longitude);  // core::Weather

template <typename T>
std::optional<T> take(LPARAM answer) {
    auto* given = reinterpret_cast<std::optional<T>*>(answer);
    std::optional<T> value = given ? std::move(*given) : std::nullopt;
    delete given;
    return value;
}

}  // namespace online
