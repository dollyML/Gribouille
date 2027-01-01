#include "look.h"

#include <cstdlib>

namespace grib {
namespace {

std::string_view cut(std::string_view& rest, char separator) {
    const auto at = rest.find(separator);
    const std::string_view part = rest.substr(0, at);
    rest = at == std::string_view::npos ? std::string_view{} : rest.substr(at + 1);
    return part;
}

bool readColor(std::string_view text, Color& out) {
    if (text.size() != 6) return false;
    std::uint32_t value = 0;
    for (char c : text) {
        const int digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (digit < 0) return false;
        value = value << 4 | std::uint32_t(digit);
    }
    out = rgb(value);
    return true;
}

// Un nombre entre 0 et 9999, qui vaut des dix-millièmes pour les positions.
int readNumber(std::string_view text) {
    int value = 0;
    for (char c : text.substr(0, 4)) {
        if (c < '0' || c > '9') return 0;
        value = value * 10 + (c - '0');
    }
    return value;
}

// La couleur que chaque chose a d'habitude, quand le texte n'en donne pas.
Color natural(std::uint32_t kind) {
    switch (kind) {
        case key("medal"): case key("bell"): case key("chain"): case key("trophy"): case key("trumpet"): case key("crown"): case key("halo"): case key("wand"): return rgb(0xffd23e);
        case key("necklace"): case key("coffee"): case key("wings"): case key("chef"): return rgb(0xffffff);
        case key("guitar"): case key("violin"): return rgb(0xb5622a);
        case key("teddy"): return rgb(0xc98a54);
        case key("flower"): case key("flowers"): case key("flowercrown"): return rgb(0xff8fc0);
        case key("book"): case key("popcorn"): case key("brush"): case key("balloon"): case key("record"): case key("scarf"): case key("bowtie"): case key("tie"): case key("bandana"): return rgb(0xe5243b);
        case key("mic"): case key("pad"): case key("camera"): case key("phone"): case key("lamp"): case key("mask"): case key("batwings"): return rgb(0x4b4f5c);
        default: return Item::kDefaultMain;
    }
}

Item readItem(std::string_view text) {
    Item item;
    const std::string_view name = cut(text, ',');
    if (name.empty() || name == "none") return item;
    item.kind = key(name);
    item.main = natural(item.kind);
    readColor(cut(text, ','), item.main);
    item.second = shade(item.main, 0.6f);
    readColor(cut(text, ','), item.second);
    return item;
}

}  // namespace

Look Look::parse(std::string_view text) {
    Look look;
    int marks = 0;
    bool bodyColored = false;
    while (!text.empty()) {
        std::string_view value = cut(text, ';');
        const std::string_view name = cut(value, '=');
        switch (key(name)) {
            case key("skin"): readColor(value, look.skin); break;
            case key("body"): look.body = readItem(value), bodyColored = value.find(',') != std::string_view::npos; break;
            case key("face"): look.face = readItem(value); break;
            case key("eyes"): look.eyes = readItem(value); break;
            case key("brows"): look.brows = readItem(value); break;
            case key("mouth"): look.mouth = readItem(value); break;
            case key("hair"): look.hair = readItem(value); break;
            case key("beard"): look.beard = readItem(value); break;
            case key("hat"): look.hat = readItem(value); break;
            case key("glasses"): look.glasses = readItem(value); break;
            case key("mark"):
                if (marks < 3) look.mark[marks++] = readItem(value);
                break;
            case key("ears"): look.ears = readItem(value); break;
            case key("top"): look.top = readItem(value); break;
            case key("bottom"): look.bottom = readItem(value); break;
            case key("shoes"): look.shoes = readItem(value); break;
            case key("neck"): look.neck = readItem(value); break;
            case key("back"): look.back = readItem(value); break;
            case key("hand"): look.hand = readItem(value); break;
            case key("pattern"): look.pattern = readItem(value); break;
            case key("number"): look.number = readNumber(value) % 100; break;
            case key("gloves"): look.gloves = value == "1"; break;
            case key("photo"):
                look.photo = true;
                while (!value.empty() && look.photoEyeCount < 2) {
                    Pt& eye = look.photoEyes[look.photoEyeCount++];
                    eye.x = float(readNumber(cut(value, ','))) / 9999;
                    eye.y = float(readNumber(cut(value, ','))) / 9999;
                }
                break;
            default: break;
        }
    }
    // Sans couleur à lui, le ventre est un peu plus clair que le pelage.
    if (look.body && !bodyColored) look.body.main = look.skin, look.body.second = shade(look.skin, 0.55f);
    // Personne ne sort sans vêtements.
    if (!look.body) {
        if (!look.top) look.top = readItem("tee,ff7a3d,fff3c9");
        if (!look.bottom) {
            const bool gown = look.top.is("dress") || look.top.is("robe") || look.top.is("djellaba");
            look.bottom = gown ? Item{key("bare"), look.skin, look.skin} : readItem("jeans,4a63a8");
        }
        if (!look.shoes) look.shoes = readItem("sneakers,ffffff,4a63a8");
    }
    return look;
}

}  // namespace grib
