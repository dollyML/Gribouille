#include "files.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>

namespace core {
namespace {

std::string endingOf(std::string_view name) {
    const std::size_t dot = name.rfind('.');
    if (dot == std::string_view::npos || dot == 0) return {};
    std::string ending(name.substr(dot + 1));
    for (char& c : ending) c = c >= 'A' && c <= 'Z' ? char(c + 32) : c;
    return ending;
}

struct Known {
    Heap heap;
    std::string_view endings;
};
constexpr Known kKnown[] = {
    {Heap::Images, " jpg jpeg jfif png gif webp bmp heic heif avif tif tiff svg ico dng cr2 nef arw psd "},
    {Heap::Documents, " pdf doc docx docm odt rtf txt md tex xls xlsx xlsm ods csv ppt pptx ppsx odp epub mobi pages numbers key ics "},
    {Heap::Videos, " mp4 m4v mov mkv avi webm wmv mpg mpeg 3gp "},
    {Heap::Music, " mp3 wav flac m4a ogg opus aac wma mid midi aiff "},
    {Heap::Installers, " exe msi msix msixbundle appx appxbundle appinstaller "},
    {Heap::Archives, " zip rar 7z tar gz tgz bz2 xz iso "},
};

std::vector<std::string_view> linesOf(std::string_view text) {
    std::vector<std::string_view> lines;
    while (!text.empty()) {
        const std::size_t end = text.find('\n');
        std::string_view line = text.substr(0, end);
        if (line.ends_with('\r')) line.remove_suffix(1);
        lines.push_back(line);
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
    }
    return lines;
}

bool number(std::string_view text, std::uint64_t& value) {
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    return error == std::errc() && end == text.data() + text.size();
}

}  // namespace

Heap heapOf(std::string_view name) {
    const std::string ending = endingOf(name);
    if (ending.empty() || ending.find(' ') != std::string::npos) return Heap::None;
    for (const Known& one : kKnown)
        if (one.endings.find(" " + ending + " ") != std::string_view::npos) return one.heap;
    return Heap::None;
}

std::string_view heapName(Heap heap, bool french) {
    constexpr std::string_view kNames[][2] = {{"", ""}, {"Images", "Pictures"}, {"Documents", "Documents"}, {"Vidéos", "Videos"}, {"Musique", "Music"}, {"Installateurs", "Installers"}, {"Archives", "Archives"}};
    return kNames[int(heap)][french ? 0 : 1];
}

bool isPicture(std::string_view name) {
    const std::string ending = endingOf(name);
    for (const std::string_view one : {"jpg", "jpeg", "jfif", "png", "webp", "bmp", "heic", "heif", "avif", "tif", "tiff", "gif"})
        if (ending == one) return true;
    return false;
}

std::string numbered(std::string_view name, int number) {
    std::size_t dot = name.rfind('.');
    if (dot == std::string_view::npos || dot == 0) dot = name.size();
    return std::string(name.substr(0, dot)) + " (" + std::to_string(number) + ")" + std::string(name.substr(dot));
}

std::string write(const Move& move) { return move.from + "\t" + move.to + "\n"; }
std::vector<Move> readMoves(std::string_view text) {
    std::vector<Move> moves;
    for (const std::string_view line : linesOf(text))
        if (const std::size_t tab = line.find('\t'); tab != std::string_view::npos && tab > 0 && tab + 1 < line.size()) moves.push_back({std::string(line.substr(0, tab)), std::string(line.substr(tab + 1))});
    return moves;
}

std::string write(const Found& found) { return std::to_string(found.size) + "\t" + found.path + "\n"; }
std::vector<Found> readFound(std::string_view text) {
    std::vector<Found> all;
    for (const std::string_view line : linesOf(text)) {
        Found one;
        const std::size_t tab = line.find('\t');
        if (tab == std::string_view::npos || tab + 1 >= line.size() || !number(line.substr(0, tab), one.size)) continue;
        one.path = line.substr(tab + 1);
        all.push_back(std::move(one));
    }
    return all;
}

std::string write(const std::vector<Twins>& all) {
    std::string text;
    for (const Twins& one : all) {
        for (const std::string& path : one.paths) text += write(Found{one.size, path});
        text += '\n';
    }
    return text;
}
std::vector<Twins> readTwins(std::string_view text) {
    std::vector<Twins> all(1);
    for (const std::string_view line : linesOf(text)) {
        if (line.empty()) {
            all.emplace_back();
            continue;
        }
        for (Found& one : readFound(line)) all.back().size = one.size, all.back().paths.push_back(std::move(one.path));
    }
    std::erase_if(all, [](const Twins& one) { return one.paths.size() < 2; });
    return all;
}

Size fitted(Size size, std::uint32_t most) {
    const std::uint32_t side = std::max(size.width, size.height);
    if (side <= most) return size;
    const double k = double(most) / side;
    return {std::max(1u, std::uint32_t(std::lround(size.width * k))), std::max(1u, std::uint32_t(std::lround(size.height * k)))};
}

std::string shortName(std::string_view name, std::size_t most) {
    // On compte les lettres, pas les octets : « é » en prend deux.
    std::vector<std::size_t> letters;
    for (std::size_t i = 0; i < name.size(); ++i)
        if ((static_cast<unsigned char>(name[i]) & 0xC0) != 0x80) letters.push_back(i);
    if (letters.size() <= most || most < 8) return std::string(name);
    const std::size_t tail = most / 3, head = most - tail - 1;
    return std::string(name.substr(0, letters[head])) + "…" + std::string(name.substr(letters[letters.size() - tail]));
}

}  // namespace core
