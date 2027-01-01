// Lit un fichier fabriqué par le site et affiche « nom langue caractère apparence taille-de-la-photo ».
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

#include "../src/core/manifest.h"
#include "../src/core/payload.h"

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    std::ifstream file(argv[1], std::ios::binary);
    const std::vector<char> data{std::istreambuf_iterator<char>(file), {}};
    const auto payload = core::Payload::parse({reinterpret_cast<const std::uint8_t*>(data.data()), data.size()});
    if (!payload) return std::puts("données illisibles"), 1;
    const auto text = payload->find("manifest");
    const auto manifest = text ? core::Manifest::parse({reinterpret_cast<const char*>(text->data()), text->size()}) : std::nullopt;
    if (!manifest) return std::puts("description illisible"), 1;
    const auto photo = payload->find("photo");
    std::printf("%s %s %s %s %zu\n", manifest->name.c_str(), manifest->french ? "fr" : "en", manifest->nature.c_str(), manifest->look.c_str(), photo ? photo->size() : 0);
}
