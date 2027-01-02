#include "menu.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

using namespace grib;

namespace {

constexpr float kEdge = 4;    // place du trait et de son halo autour de la bulle
constexpr float kPad = 15;    // marge intérieure
constexpr float kGap = 7;     // entre deux éléments
constexpr float kTail = 12;   // pointe vers le compagnon
constexpr int kSpeechWidth = 190;
constexpr Color kHot = rgb(0xffe27a), kSoft = rgb(0x6d6a78), kOn = rgb(0xffe9a3), kRose = rgb(0xff6f91);

float heightOf(Entry::Kind kind) {
    switch (kind) {
        case Entry::Kind::Title: return 27;
        case Entry::Kind::Check: return 29;
        case Entry::Kind::Hearts: return 21;
        case Entry::Kind::Tile: return 72;
        case Entry::Kind::Cell: return 56;
        case Entry::Kind::Dot: return 21;
        case Entry::Kind::Picture: return 92;
        case Entry::Kind::Bar: return 29;
        default: return 34;
    }
}

Letters::Hand handOf(const Entry& item, bool speech, float scale) {
    const auto size = [&](float logical) { return int(logical * scale + 0.5f); };
    switch (item.kind) {
        case Entry::Kind::Title: return {size(20), true, true, true};
        case Entry::Kind::Tile: return {size(item.share >= 4 ? 13.f : item.share == 3 ? 14.f : 16.f), true, true, true};
        case Entry::Kind::Button: return {size(item.share == 3 ? 14.f : 15.f), true, item.icon == Entry::Icon::None && !item.art, true};
        case Entry::Kind::Check: return {size(15), false, false, true};
        case Entry::Kind::Bar: return {size(14), true, false, true};
        case Entry::Kind::Field: return {size(16), false, false, true};
        default: return {size(speech ? 17.f : 14.f), speech, true, false};
    }
}

// Un petit cadenas, dans le coin de ce qui reste à gagner.
void padlock(Pen& pen, float x, float y) {
    pen.draw(circle(x, y, 8.5f), inked(kPaper, 0, 1.6f));
    pen.draw(ellipse(x, y - 1.8f, 2.6f, 3.4f), line(kSoft, 1.6f));
    pen.draw(roundRect(x - 4, y - 1.2f, 8, 5.8f, 1.5f), flat(kSoft));
}

void heartRow(Pen& pen, float width, float height, float value) {
    for (int i = 0; i < 5; ++i) {
        const float x = width / 2 + float(i - 2) * 23, full = clamp01(value - float(i));
        const Path shape = heart(x, height / 2, 9);
        pen.draw(shape, inked(kPaper, 0));
        if (full > 0) pen.inside(shape, [&] { pen.draw(poly({{x - 12, -5}, {x - 12 + 24 * full, -5}, {x - 12 + 24 * full, 40}, {x - 12, 40}}), flat(kRose)); });
        pen.draw(shape, line(kInk, 2));
    }
}

// Dans un carré de 24 sur 24, depuis son milieu.
void drawIcon(Pen& pen, const Entry& item) {
    using Icon = Entry::Icon;
    const Color gold = rgb(0xffcf4d), blue = rgb(0x7cb8ff);
    if (item.art) return item.art(pen);
    switch (item.icon) {
        case Icon::None: break;
        case Icon::Heart: pen.draw(heart(0, 0, 9), inked(kRose, 0.14f, 2)); break;
        case Icon::Star: pen.draw(star(0, 0, 10.5f), inked(gold, 0.14f, 2)); break;
        case Icon::Drop: pen.draw(blob({{0, -11}, {6.5f, 2}, {0, 9}, {-6.5f, 2}}), inked(blue, 0.14f, 2)); break;
        case Icon::Bolt: pen.draw(poly({{3, -11}, {-7, 2}, {-1, 2}, {-3, 11}, {7, -3}, {1, -3}}), inked(rgb(0xff8a5c), 0, 2)); break;
        case Icon::Moon: pen.draw(blob({{2, -10}, {-7, -5}, {-8, 4}, {-1, 10}, {8, 6}, {0, 4}, {-2, -3}}), inked(gold, 0.1f, 2)); break;
        case Icon::Sun:
            for (int i = 0; i < 8; ++i) {
                const float a = float(i) * 0.785f;
                pen.line({{std::cos(a) * 8.5f, std::sin(a) * 8.5f}, {std::cos(a) * 11.5f, std::sin(a) * 11.5f}}, kInk, 2);
            }
            pen.draw(circle(0, 0, 5.6f), inked(gold, 0.1f, 2));
            break;
        case Icon::Gear:
            for (int i = 0; i < 8; ++i) {
                const float a = float(i) * 0.785f;
                pen.line({{std::cos(a) * 6, std::sin(a) * 6}, {std::cos(a) * 10, std::sin(a) * 10}}, kInk, 4);
            }
            pen.draw(circle(0, 0, 7), inked(rgb(0xb9c3d3), 0.14f, 2));
            pen.draw(circle(0, 0, 2.6f), inked(kPaper, 0, 1.8f));
            break;
        case Icon::Plus:
            pen.draw(circle(0, 0, 9.5f), inked(rgb(0x8fdca6), 0.12f, 2));
            pen.line({{-5, 0}, {5, 0}}, kInk, 2.4f), pen.line({{0, -5}, {0, 5}}, kInk, 2.4f);
            break;
        case Icon::Wave: case Icon::Hand:
            pen.draw(blob({{-7, 2}, {-9, -5}, {-6, -6}, {-4, -2}, {-4, -10}, {-1, -11}, {0, -4}, {2, -11}, {5, -10}, {4, -3}, {8, -6}, {9, -3}, {5, 7}, {-2, 10}}), inked(gold, 0.1f, 2));
            break;
        case Icon::Back: pen.line({{9, 0}, {-8, 0}}, kInk, 2.8f), pen.line({{-2, -6}, {-9, 0}, {-2, 6}}, kInk, 2.8f); break;
        case Icon::Lock:
            pen.draw(ellipse(0, -4, 5, 6), line(kSoft, 2.4f));
            pen.draw(roundRect(-8, -3, 16, 12, 3), {rgb(0xd9d7e0), kSoft, 2});
            break;
        case Icon::Blanket:
            pen.draw(blob({{-10, -7}, {0, -9}, {10, -7}, {9, 7}, {3, 5}, {-3, 8}, {-10, 6}}), inked(blue, 0.14f, 2));
            pen.line({{-4, -7}, {-4, 6}}, kPaper, 2), pen.line({{4, -7}, {4, 5}}, kPaper, 2);
            break;
        case Icon::Gift:
            pen.draw(roundRect(-9, -4, 18, 13, 2), inked(rgb(0xff9aa8), 0.14f, 2));
            pen.line({{0, -4}, {0, 9}}, gold, 3);
            pen.draw(ellipse(-4, -7, 4, 2.8f, 0.4f), inked(gold, 0, 1.8f)), pen.draw(ellipse(4, -7, 4, 2.8f, -0.4f), inked(gold, 0, 1.8f));
            break;
        case Icon::Loop: pen.draw(curve({{-8, 6}, {-8, -5}, {0, -10}, {8, -5}, {7, 5}}), line(kInk, 2.4f)), pen.line({{3, 2}, {7, 7}, {11, 2}}, kInk, 2.4f); break;
        case Icon::Note:
            pen.line({{-4, 6}, {-4, -9}, {7, -11}, {7, 4}}, kInk, 2.4f);
            pen.draw(ellipse(-7, 6.5f, 4, 3.2f, -0.3f), flat(kInk)), pen.draw(ellipse(4, 4.5f, 4, 3.2f, -0.3f), flat(kInk));
            break;
        case Icon::Dots:
            for (const float x : {-7.5f, 0.f, 7.5f}) pen.draw(circle(x, 0, 3.1f), inked(blue, 0, 1.8f));
            break;
        case Icon::Pair:
            for (const float side : {-1.f, 1.f}) {
                pen.draw(circle(side * 5.4f, side * 1.2f, 6.2f), inked(side < 0 ? blue : gold, 0.1f, 1.9f));
                for (const float eye : {-2.f, 2.f}) pen.draw(circle(side * 5.4f + eye, side * 1.2f - 1, 0.9f), flat(kInk));
                pen.line({{side * 5.4f - 2, side * 1.2f + 2}, {side * 5.4f, side * 1.2f + 3.2f}, {side * 5.4f + 2, side * 1.2f + 2}}, kInk, 1.4f);
            }
            break;
        case Icon::Window:
            pen.draw(roundRect(-10, -6, 20, 15, 2.5f), inked(kPaper, 0.08f, 2));
            pen.line({{-9, -2}, {9, -2}}, kInk, 1.8f);
            pen.draw(circle(0, -10, 3.4f), inked(gold, 0.1f, 1.8f));
            break;
        case Icon::Clock:
            pen.draw(circle(0, 0, 10), inked(kPaper, 0.1f, 2));
            pen.line({{0, -6}, {0, 0}, {4.5f, 2.5f}}, kInk, 2.2f);
            break;
        case Icon::Bubbles:
            for (const auto& [x, y, r] : std::initializer_list<std::array<float, 3>>{{-4, 3, 6.5f}, {6, -4, 4.5f}, {-3, -8, 3}, {7, 6, 2.6f}}) pen.draw(circle(x, y, r), {rgb(0xd8f0ff), rgb(0x4f95dd), 1.8f});
            break;
        case Icon::Thing: {
            if (grib::isInstrument(item.thing)) {
                constexpr struct { float size, rot, x, y; } kFits[] = {{0.38f, 0, -5, 2.5f}, {0.36f, 0, 0, 0}, {0.44f, 0, 0, 0}, {0.48f, -0.6f, -6.5f, 4.5f}, {0.48f, -0.6f, -3, 2}, {0.48f, -0.15f, -8, 1.5f}};
                const auto& fit = kFits[int(item.thing) - int(Hold::Guitar)];
                const float more = item.kind == Entry::Kind::Tile ? 1.25f : 1;
                pen.at(fit.x * more, fit.y * more, fit.rot, fit.size * more, fit.size * more, [&] { drawThing(pen, item.thing); });
                break;
            }
            if (item.thing == Hold::Wand) return pen.at(-2, 8, 0, 0.62f, 0.62f, [&] { drawThing(pen, item.thing); });
            const bool tall = item.thing == Hold::IceCream || item.thing == Hold::Gem || item.thing == Hold::Apple || item.thing == Hold::Candy;
            const bool wide = item.thing == Hold::Book || item.thing == Hold::Pad;
            const float size = wide ? 0.66f : tall || item.thing == Hold::Melon ? 0.8f : 0.95f;
            pen.at(item.thing == Hold::Mug ? -2 : 0, tall ? 7.f : wide ? 2.f : 5.5f, 0, size, size, [&] { drawThing(pen, item.thing); });
            break;
        }
    }
}

}  // namespace

// La plus petite largeur qui garde autant de lignes : elles se ressemblent, et aucun mot ne reste seul à la fin.
static int snug(Letters& letters, const Entry& item, const Letters::Hand& hand, int most) {
    const LONG tall = letters.measure(item.text, hand, most).cy;
    int low = 0, high = most;
    while (high - low > 1) {
        const int middle = (low + high) / 2;
        const SIZE size = letters.measure(item.text, hand, middle);
        (size.cy <= tall && size.cx <= middle ? high : low) = middle;
    }
    return high;
}

Layout::Layout(Sheet sheet, Letters& letters, int dpi) : sheet_(std::move(sheet)), dpi_(dpi) {
    const float scale = float(dpi) / 96;
    const int pad = px(kPad + kEdge), gap = px(kGap);
    int widest = 0;
    if (sheet_.width) {
        width_ = px(float(sheet_.width));
    } else {
        for (const Entry& item : sheet_.items)
            widest = std::max<int>(widest, snug(letters, item, handOf(item, sheet_.isSpeech, scale), px(kSpeechWidth)));
        widest += px(2);
        width_ = std::max(widest, px(44)) + 2 * pad - px(6);
    }
    const int inside = width_ - 2 * pad;
    int y = px(sheet_.isSpeech ? 9 + kEdge : 13 + kEdge), x = pad, lineHeight = 0;
    for (const Entry& item : sheet_.items) {
        const int width = (inside - gap * (item.share - 1)) / item.share;
        const int height = item.kind == Entry::Kind::Text
                               ? int(letters.measure(item.text, handOf(item, sheet_.isSpeech, scale), sheet_.width ? inside : px(kSpeechWidth)).cy) + px(2)
                               : px(heightOf(item.kind));
        if (x != pad && x + width > pad + inside + px(1)) x = pad, y += lineHeight + gap, lineHeight = 0;
        // Sans largeur imposée, exactement celle de la mesure : les lignes se coupent aux mêmes endroits.
        int from = sheet_.width ? x : (width_ - widest) / 2, to = from + (sheet_.width ? width : widest);
        if (const Letters::Hand hand = handOf(item, sheet_.isSpeech, scale); sheet_.width && item.kind == Entry::Kind::Text && hand.centered && !hand.oneLine) {
            const int spare = (width - snug(letters, item, hand, width)) / 2;
            from += spare, to -= spare;
        }
        boxes_.push_back({from, y, to, y + height});
        x += width + gap;
        lineHeight = std::max(lineHeight, height);
    }
    height_ = y + lineHeight + px((sheet_.isSpeech ? 9 : 14) + kEdge);
}

int Layout::tail() const { return px(kTail); }

int Layout::at(POINT point, core::Side side) const {
    point.x -= shift(side);
    for (std::size_t i = 0; i < boxes_.size(); ++i)
        if (sheet_.items[i].clickable() && PtInRect(&boxes_[i], point)) return int(i);
    return -1;
}

int Layout::next(int from, int step) const {
    const int count = int(boxes_.size());
    for (int i = 1; i <= count; ++i) {
        const int index = ((from < 0 && step < 0 ? 0 : from) + step * i % count + 2 * count) % count;
        if (sheet_.items[std::size_t(index)].clickable()) return index;
    }
    return -1;
}

void Layout::paint(Canvas& canvas, Letters& letters, int hot, core::Side side, int tail, const std::wstring& typed) const {
    using core::Side;
    const float scale = float(dpi_) / 96, width = float(width_) / scale, bottom = float(height_) / scale - kEdge;
    constexpr float kQuarter = 1.5708f;
    const bool above = side == Side::Above;
    Raster raster;
    raster.resize(width_ + (above ? 0 : this->tail()), height_ + (above ? this->tail() : 0));
    raster.setHalo(1.6f * scale);
    Pen pen(raster, {scale, 0, 0, scale, float(shift(side)), 0});
    const float r = sheet_.isSpeech ? 14 : 16;
    // La pointe se dessine vers le bas ; de côté, on la tourne d'un quart de tour.
    const float along = above ? width : bottom + kEdge, tip = std::clamp(float(tail) / scale, std::min(30.f, along / 2), std::max(along - 30, along / 2));
    const auto pointing = [&](auto&& draw) {
        if (above) pen.at(tip, bottom, 0, 1, 1, draw);
        else if (side == Side::Right) pen.at(kEdge, tip, kQuarter, 1, 1, draw);
        else pen.at(width - kEdge, tip, -kQuarter, 1, 1, draw);
    };
    pointing([&] { pen.draw(blob({{-9, -4}, {-3, 4}, {2, kTail - 1}, {5, 3}, {9, -4}}), inked(kPaper, 0)); });
    pen.draw(roundRect(kEdge, kEdge, width - 2 * kEdge, bottom - kEdge, r), inked(kPaper, 0));
    // La pointe et la bulle ne font qu'un : on efface le trait entre les deux.
    pointing([&] { pen.draw(poly({{-6.5f, -5}, {6.5f, -5}, {5.5f, 2.2f}, {-3.5f, 2.2f}}), flat(kPaper)); });

    pen.halo = false;
    raster.setHaloOn(false);
    for (std::size_t i = 0; i < boxes_.size(); ++i) {
        const Entry& item = sheet_.items[i];
        const float w = float(boxes_[i].right - boxes_[i].left) / scale, h = float(boxes_[i].bottom - boxes_[i].top) / scale;
        pen.at(float(boxes_[i].left) / scale, float(boxes_[i].top) / scale, 0, 1, 1, [&] {
            const bool lit = int(i) == hot;
            if (item.kind == Entry::Kind::Hearts) heartRow(pen, w, h, item.value);
            if (item.kind == Entry::Kind::Bar) {
                const Path whole = roundRect(1, 1, w - 2, h - 2, 7);
                const float full = (w - 2) * clamp01(item.value);
                pen.draw(whole, flat(rgb(0xf4f3f7)));
                pen.inside(whole, [&] { pen.draw(poly({{0, 0}, {full, 0}, {full, h}, {0, h}}), flat(rgb(0xbfe3ff))); });
                pen.draw(whole, line(kInk, 1.8f));
            }
            if (item.kind == Entry::Kind::Field) {
                pen.draw(roundRect(1, 1, w - 2, h - 2, 8), inked(rgb(0xfffbea), 0, 2.2f));
            } else if (item.kind == Entry::Kind::Cell) {
                const Path frame = roundRect(1, 1, w - 2, h - 2, 9);
                pen.draw(frame, flat(lit ? kHot : item.on ? kOn : kPaper));
                pen.inside(frame, [&] { pen.at(w / 2, h / 2, 0, lit ? 2.2f : 2, lit ? 2.2f : 2, [&] { drawIcon(pen, item); }); });
                pen.draw(frame, line(kInk, item.on ? 3.f : 2));
                if (item.locked) padlock(pen, w - 11, h - 11);
                return;
            } else if (item.kind == Entry::Kind::Dot) {
                const float r = h / 2 - (lit || item.on ? 1.6f : 3);
                const Path dot = circle(w / 2, h / 2, r);
                pen.draw(dot, inked(item.fill, 0, item.on ? 3.2f : 1.8f));
                if (item.art) pen.inside(dot, [&] { pen.at(w / 2, h / 2, 0, r / 12, r / 12, [&] { item.art(pen); }); }), pen.draw(dot, line(kInk, item.on ? 3.2f : 1.8f));
                if (item.on) pen.draw(circle(w / 2, h / 2, r - 2.6f), line(kPaper, 1.6f));
                return;
            } else if (item.kind == Entry::Kind::Picture) {
                pen.at(w / 2, h / 2, 0, h / 24, h / 24, [&] { drawIcon(pen, item); });
                return;
            } else if (item.kind == Entry::Kind::Button || item.kind == Entry::Kind::Tile) {
                const Color fill = lit ? kHot : item.on ? kOn : item.fill;
                if (item.clickable()) pen.draw(roundRect(1, 1, w - 2, h - 2, 9), inked(fill, 0, item.on ? 2.8f : 2));
                else pen.draw(roundRect(1, 1, w - 2, h - 2, 9), {rgb(0xf4f3f7), rgb(0xb7b4c2), 1.8f});
            } else if (item.kind == Entry::Kind::Check) {
                if (lit) pen.draw(roundRect(-5, 0, w + 10, h, 9), flat(rgb(0xfff3c9)));
                if (item.icon == Entry::Icon::None) {
                    pen.draw(roundRect(1, h / 2 - 9, 18, 18, 5), inked(item.on ? rgb(0x8fdca6) : kPaper, 0, 2.2f));
                    if (item.on) pen.line({{5, h / 2}, {9, h / 2 + 4.5f}, {17, h / 2 - 7}}, kInk, 2.8f);
                }
            }
            if (item.icon == Entry::Icon::None && !item.art) return;
            if (item.kind == Entry::Kind::Tile) {
                pen.at(w / 2, h / 2 - 11, 0, lit ? 1.65f : 1.5f, lit ? 1.65f : 1.5f, [&] { drawIcon(pen, item); });
                if (item.locked) padlock(pen, w - 11, 12);
            }
            else pen.at(item.kind == Entry::Kind::Check ? 10 : 19, h / 2, 0, 0.92f, 0.92f, [&] { drawIcon(pen, item); });
        });
    }
    canvas.resize(raster.width(), raster.height());
    canvas.take(raster);

    for (std::size_t i = 0; i < boxes_.size(); ++i) {
        const Entry& item = sheet_.items[i];
        if (item.text.empty()) continue;
        const bool dull = (item.kind == Entry::Kind::Button || item.kind == Entry::Kind::Tile || item.kind == Entry::Kind::Check) && !item.clickable();
        RECT box = boxes_[i];
        OffsetRect(&box, shift(side), 0);
        if (item.kind == Entry::Kind::Button) box.left += item.icon == Entry::Icon::None && !item.art ? px(5) : px(34), box.right -= px(5);
        if (item.kind == Entry::Kind::Tile) box.left += px(5), box.right -= px(5), box.top = box.bottom - px(28);
        if (item.kind == Entry::Kind::Check) box.left += px(28);
        Letters::Hand hand = handOf(item, sheet_.isSpeech, scale);
        if (item.kind == Entry::Kind::Bar) {  // « nom, tabulation, valeur » : l'un à gauche, l'autre à droite
            const std::size_t tab = item.text.find(L'\t');
            const std::wstring name = item.text.substr(0, tab), value = tab == std::wstring::npos ? L"" : item.text.substr(tab + 1);
            box.left += px(10), box.right -= px(10);
            const int wide = letters.measure(value, hand, 9999).cx;
            RECT right = box;
            right.left = right.right - wide - px(2), box.right = right.left - px(8);
            letters.write(canvas, right, value, hand, kInk), letters.write(canvas, box, name, hand, kInk);
            continue;
        }
        if (item.kind != Entry::Kind::Field) {
            // Un mot un peu long s'écrit un peu plus petit, plutôt que d'être coupé.
            const int smallest = hand.size * 3 / 4;
            while (hand.oneLine && hand.size > smallest && letters.measure(item.text, hand, 9999).cx > box.right - box.left) --hand.size;
            letters.write(canvas, box, item.text, hand, dull || (item.kind == Entry::Kind::Text && !sheet_.isSpeech && item.on) ? kSoft : kInk);
            continue;
        }
        box.left += px(10), box.right -= px(10);
        // On voit toujours la fin de ce qu'on écrit.
        std::wstring shown = typed + L"|";
        while (shown.size() > 2 && letters.measure(shown, hand, 9999).cx > box.right - box.left) shown.erase(0, 1);
        letters.write(canvas, box, typed.empty() ? item.text : shown, hand, typed.empty() ? kSoft : kInk);
    }
}
