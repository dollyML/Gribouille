// Lit un .exe fabriqué par le site et affiche « nom, nombre d'animations, taille de la première ».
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
    const auto manifest =
        text ? core::Manifest::parse({reinterpret_cast<const char*>(text->data()), text->size()}) : std::nullopt;
    if (!manifest || manifest->anims.empty()) return std::puts("description illisible"), 1;
    const auto first = payload->find("anim:" + manifest->anims[0].name);
    std::printf("%s %zu %zu\n", manifest->name.c_str(), manifest->anims.size(), first ? first->size() : 0);
}
