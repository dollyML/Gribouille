#include "payload.h"

#include <array>
#include <cstring>

namespace core {
namespace {

constexpr std::string_view kMagic = "GRIBOUI1";
constexpr std::size_t kFooterSize = 4 + 4 + 8;

std::uint32_t readU32(Bytes b) {
    return std::uint32_t(b[0]) | std::uint32_t(b[1]) << 8 | std::uint32_t(b[2]) << 16 | std::uint32_t(b[3]) << 24;
}

constexpr std::array<std::uint32_t, 256> makeCrcTable() {
    std::array<std::uint32_t, 256> table{};
    for (std::uint32_t i = 0; i < 256; ++i) {
        std::uint32_t c = i;
        for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        table[i] = c;
    }
    return table;
}

}  // namespace

std::uint32_t crc32(Bytes data) {
    static constexpr auto table = makeCrcTable();
    std::uint32_t c = 0xFFFFFFFFu;
    for (std::uint8_t byte : data) c = table[(c ^ byte) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

std::optional<Payload> Payload::parse(Bytes file) {
    if (file.size() < kFooterSize) return std::nullopt;
    const Bytes footer = file.last(kFooterSize);
    if (std::memcmp(footer.data() + 8, kMagic.data(), kMagic.size()) != 0) return std::nullopt;

    const std::size_t size = readU32(footer);
    if (size > file.size() - kFooterSize) return std::nullopt;
    Bytes rest = file.subspan(file.size() - kFooterSize - size, size);
    if (crc32(rest) != readU32(footer.subspan(4))) return std::nullopt;

    Payload payload;
    while (!rest.empty()) {
        if (rest.size() < 6) return std::nullopt;
        const std::size_t nameSize = std::size_t(rest[0]) | std::size_t(rest[1]) << 8;
        const std::size_t dataSize = readU32(rest.subspan(2));
        rest = rest.subspan(6);
        if (nameSize > rest.size() || dataSize > rest.size() - nameSize) return std::nullopt;
        payload.entries_.push_back({
            {reinterpret_cast<const char*>(rest.data()), nameSize},
            rest.subspan(nameSize, dataSize),
        });
        rest = rest.subspan(nameSize + dataSize);
    }
    return payload;
}

std::optional<Bytes> Payload::find(std::string_view name) const {
    for (const Entry& entry : entries_)
        if (entry.name == name) return entry.data;
    return std::nullopt;
}

}  // namespace core
