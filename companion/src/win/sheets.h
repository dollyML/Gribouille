#pragma once
#include <functional>
#include <string>
#include <string_view>
#include <utility>

#include "../../../engine/brain.h"
#include "menu.h"

// Les briques de ses pages (pages.cpp, pages_files.cpp).
using grib::Ask;
using grib::Hold;
using Kind = Entry::Kind;
using Icon = Entry::Icon;
using Art = std::function<void(grib::Pen&)>;

inline constexpr int kTipMs = 9000, kTalkMs = 2800;  // le temps de lire
inline constexpr int kPageWidth = 290;
inline constexpr grib::Color kRose = grib::rgb(0xffb3c0), kYellow = grib::rgb(0xffe27a);

inline std::int64_t now() { return std::int64_t(GetTickCount64()); }

// « ? », « ! », « : » et les unités ne vont jamais seuls à la ligne.
inline std::wstring tied(std::wstring text) {
    for (std::size_t i = 1; i + 1 < text.size(); ++i)
        if (text[i] == L' ' && std::wstring_view(L"?!:;").find(text[i + 1]) != std::wstring_view::npos) text[i] = L'\u00a0';
    return text;
}

inline Entry title(std::wstring text) {
    Entry item;
    item.kind = Kind::Title;
    item.text = std::move(text);
    return item;
}
inline Entry words(std::wstring text, bool soft = false) {
    Entry item;
    item.text = tied(std::move(text));
    item.on = soft;
    return item;
}
inline Entry button(std::wstring text, Icon icon, std::function<void()> action, int share = 1) {
    Entry item;
    item.kind = Kind::Button;
    item.text = std::move(text);
    item.icon = icon;
    item.action = std::move(action);
    item.share = share;
    return item;
}
inline Entry tile(std::wstring text, Icon icon, std::function<void()> action, int share = 3) {
    Entry item = button(std::move(text), icon, std::move(action), share);
    item.kind = Kind::Tile;
    return item;
}
inline Entry tile(std::wstring text, Hold what, std::function<void()> action, int share = 3) {
    Entry item = tile(std::move(text), Icon::Thing, std::move(action), share);
    item.thing = what;
    return item;
}
inline Entry drawn(std::wstring text, std::function<void(grib::Pen&)> art, std::function<void()> action, int share = 3) {
    Entry item = tile(std::move(text), Icon::None, std::move(action), share);
    item.art = std::move(art);
    return item;
}
inline Entry check(std::wstring text, bool on, std::function<void()> action) {
    Entry item;
    item.kind = Kind::Check;
    item.text = std::move(text);
    item.on = on;
    item.action = std::move(action);
    return item;
}

// Dessinés dans pages_files.cpp.
void drawFolder(grib::Pen& pen);
void drawPocket(grib::Pen& pen);
