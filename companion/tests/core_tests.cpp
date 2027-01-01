// Petits tests sans dépendance : chaque CHECK raté est affiché et fait échouer le programme.
#include <cstdio>
#include <string>

#include "../src/core/manifest.h"
#include "../src/core/payload.h"
#include "../src/core/placement.h"
#include "../src/core/weather.h"

using namespace core;

static int failures = 0;
#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            std::printf("%s:%d: %s\n", __FILE__, __LINE__, #condition);        \
            ++failures;                                                        \
        }                                                                      \
    } while (0)

static Bytes bytes(const std::string& s) { return {reinterpret_cast<const std::uint8_t*>(s.data()), s.size()}; }
static std::string u32(std::uint32_t v) {
    return {char(v), char(v >> 8), char(v >> 16), char(v >> 24)};
}
static std::string entry(const std::string& name, const std::string& data) {
    return std::string{char(name.size()), char(name.size() >> 8)} + u32(data.size()) + name + data;
}
static std::string file(const std::string& entries) {
    return "MZ..." + entries + u32(entries.size()) + u32(crc32(bytes(entries))) + "GRIBOUI1";
}

static void payloadTests() {
    CHECK(crc32(bytes("123456789")) == 0xCBF43926u);

    const std::string good = file(entry("manifest", "abc") + entry("vide", ""));
    const auto p = Payload::parse(bytes(good));
    CHECK(p.has_value());
    CHECK(p && p->find("manifest") && p->find("manifest")->size() == 3);
    CHECK(p && p->find("vide") && p->find("vide")->empty());
    CHECK(p && !p->find("absent"));

    CHECK(!Payload::parse({}));
    CHECK(!Payload::parse(bytes("MZ : un .exe sans compagnon, assez long")));
    std::string damaged = good;
    damaged[12] ^= 1;
    CHECK(!Payload::parse(bytes(damaged)));
    // Un téléchargement coupé, à n'importe quel endroit, ne doit jamais être accepté.
    for (std::size_t n = 0; n < good.size(); ++n) CHECK(!Payload::parse(bytes(good.substr(0, n))));
    // Des longueurs mensongères, avec un crc valide.
    CHECK(!Payload::parse(bytes(file(std::string("\xff\xff", 2) + u32(0xFFFFFFFF) + "a"))));
    CHECK(!Payload::parse(bytes(file(entry("a", "b") + "xyz"))));
    const std::string huge = "MZ" + u32(0xFFFFFFF0) + u32(0) + "GRIBOUI1";
    CHECK(!Payload::parse(bytes(huge)));
}

static void manifestTests() {
    const auto m = Manifest::parse("version=2\nid=pet-1\nname=Zoé = la reine\nlang=en\nnature=drama\nplus-tard=1\nbizarre\nlook=skin=fbdcc4;hair=bun,3f3566");
    CHECK(m.has_value());
    if (!m) return;
    CHECK(m->id == "pet-1" && m->name == "Zoé = la reine" && !m->french && m->nature == "drama");
    CHECK(m->look == "skin=fbdcc4;hair=bun,3f3566");

    CHECK(!Manifest::parse(""));
    CHECK(!Manifest::parse("version=2\nid=..\\..\\Run\nname=x\nlook=a"));
    CHECK(!Manifest::parse("version=2\nid=a\nname=x"));
    CHECK(!Manifest::parse("id=a\nname=x\ncell=1,1,1\nsleep=1,1\n"));  // un fichier de la première génération
}

static void weatherTests() {
    CHECK(cityPath("Trois-Rivières &x=1", true) == "/v1/search?count=1&format=json&language=fr&name=Trois-Rivi%C3%A8res%20%26x%3D1");
    const auto city = readCity(R"({"results":[{"id":6077243,"name":"Montr\u00e9al","latitude":45.50884,"longitude":-73.58781,"elevation":216.0,"country_code":"CA","timezone":"America/Toronto","country":"Canada"}],"generationtime_ms":0.5})");
    CHECK(city && city->name == "Montréal" && city->country == "Canada" && city->latitude == "45.51" && city->longitude == "-73.59");
    CHECK(!readCity(R"({"generationtime_ms":0.3})"));
    CHECK(!readCity("") && !readCity("<html>") && !readCity(R"({"results":[{"name":"x","latitude":999,"longitude":0}]})"));

    const auto weather = [](const char* code) {
        return readWeather(std::string(R"({"latitude":45.5,"current_units":{"temperature_2m":"°C","weather_code":"wmo code"},"current":{"time":"2027-01-01T02:00","temperature_2m":-5.3,"weather_code":)") + code + "}}");
    };
    CHECK(weather("0") && weather("0")->sky == Sky::Clear && weather("0")->celsius < -5.2f && weather("0")->celsius > -5.4f);
    CHECK(weather("3")->sky == Sky::Cloudy && weather("61")->sky == Sky::Rain && weather("75")->sky == Sky::Snow && weather("95")->sky == Sky::Rain);
    CHECK(!weather("null") && !readWeather("") && !readWeather(R"({"error":true,"reason":"x"})"));
}

static void placementTests() {
    const Span screen{0, 1920};
    CHECK(placeX(screen, 140, 10, {}) == 1770);
    CHECK(placeX(screen, 140, 10, {{1770, 1910}}) == 1630);
    CHECK(placeX(screen, 140, 10, {{1630, 1770}, {1770, 1910}}) == 1490);
    CHECK(placeX(screen, 140, 10, {{100, 240}}) == 1770);
    CHECK(placeX(screen, 140, 99999, {}) == 0);
    CHECK(placeX({0, 100}, 140, 0, {}) == 0);
    CHECK(placeX({-1920, 0}, 140, 10, {}) == -150);
}

int main() {
    payloadTests();
    manifestTests();
    weatherTests();
    placementTests();
    std::printf(failures ? "%d vérification(s) ratée(s)\n" : "Tous les tests passent\n", failures);
    return failures ? 1 : 0;
}
