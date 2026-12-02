// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/localization.h"
#include "platform/resources.h"
#include "saga2/gdraw.h"
#include <algorithm>
#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <span>

namespace Native {
namespace {
struct FontCopy {
    Saga2::gFont font;
    std::vector<byte> pixels;
};
using FontKey = std::pair<Saga2::gFont*, Language>;
std::map<FontKey, std::unique_ptr<FontCopy>> fonts;
// Only the accent recipes are source assets. Base glyphs come from the user's EXE.
template <class Pixel>
void drawAccent(Pixel&& pixel, char mark, int width, int newTop, int newBottom) {
    const int mid = width / 2;
    const int y = std::max(0, newTop - 3);
    if (mark == 'a') {
        pixel(mid + 1, y);
        pixel(mid, y + 1);
    }
    if (mark == '\'') {
        pixel(width - 1, y);
        pixel(width - 1, y + 1);
        pixel(width - 2, y + 2);
    }
    if (mark == 'v') {
        pixel(mid - 1, y);
        pixel(mid + 1, y);
        pixel(mid, y + 1);
    }
    if (mark == '`') {
        pixel(mid - 1, y);
        pixel(mid, y + 1);
    }
    if (mark == '^') {
        pixel(mid, y);
        pixel(mid - 1, y + 1);
        pixel(mid + 1, y + 1);
    }
    if (mark == ':') {
        pixel(mid - 1, y);
        pixel(mid + 1, y);
    }
    if (mark == '~') {
        pixel(mid - 2, y + 1);
        pixel(mid - 1, y);
        pixel(mid, y + 1);
        pixel(mid + 1, y);
    }
    if (mark == ',') {
        pixel(mid, newBottom + 1);
        pixel(mid - 1, newBottom + 2);
    }
    if (mark == 'o') {
        pixel(mid, y);
        pixel(mid - 1, y + 1);
        pixel(mid + 1, y + 1);
        pixel(mid, y + 2);
    }
}

struct Accent {
    byte target;
    char base;
    char mark;
};
struct AccentLayout {
    Accent accent;
    int stride;
};
template <class SourcePixel>
int accentStemTop(SourcePixel sourcePixel, int top, int bottom, int width) {
    bool gap = false;
    for (int y = top; y <= bottom; ++y) {
        bool ink = false;
        for (int x = 0; x < width; ++x)
            ink |= sourcePixel(x, y);
        if (!ink)
            gap = true;
        else if (gap) {
            return y;
        }
    }
    return top;
}

void extendAccent(FontCopy& copy, const Saga2::gFont& original, AccentLayout layout, int& offset) {
    const auto [a, stride] = layout;
    const byte base = byte(a.base);
    const int width = original.charWidth[base];
    if (width <= 0)
        return;
    auto sourcePixel = [&](int x, int y) {
        return (original.fontdata[y * original.rowMod + original.charXOffset[base] + x / 8] &
                (0x80 >> (x % 8))) != 0;
    };
    auto pixel = [&](int x, int y) {
        if (x >= 0 && x < width && y >= 0 && y < original.height)
            copy.pixels[y * stride + offset + x / 8] |= 0x80 >> (x % 8);
    };
    int top = original.height, bottom = 0;
    for (int y = 0; y < original.height; ++y)
        for (int x = 0; x < width; ++x)
            if (sourcePixel(x, y)) {
                top = std::min(top, y);
                bottom = std::max(bottom, y);
            }
    if (a.base == 'i') {
        // Remove the original dot before drawing an acute accent.
        top = accentStemTop(sourcePixel, top, bottom, width);
    }
    // Reserve accent rows inside the cell while retaining the original bottom/baseline.
    const int newBottom =
        a.mark == ',' ? std::max(top, std::min(bottom, original.height - 3)) : bottom;
    const int newTop = a.mark == ',' || a.mark == '!' ? top : std::min(newBottom, std::max(top, 3));
    for (int y = top; y <= bottom; ++y)
        for (int x = 0; x < width; ++x)
            if (sourcePixel(x, y))
                pixel(a.mark == '!' ? width - 1 - x : x,
                      a.mark == '!'   ? top + bottom - y
                      : bottom == top ? newBottom
                                      : newTop + (y - top) * (newBottom - newTop) / (bottom - top));
    drawAccent(pixel, a.mark, width, newTop, newBottom);
    copy.font.charXOffset[a.target] = offset;
    copy.font.charWidth[a.target] = width;
    copy.font.charKern[a.target] = original.charKern[base];
    copy.font.charSpace[a.target] = original.charSpace[base];
    offset += (width + 7) / 8;
}

struct LigatureLayout {
    byte target;
    char left, right;
    int stride;
};
void extendLigature(FontCopy& copy, const Saga2::gFont& original, LigatureLayout a, int& offset) {
    const int stride = a.stride;
    const int leftWidth = original.charWidth[byte(a.left)];
    const int width = leftWidth + original.charWidth[byte(a.right)];
    for (int y = 0; y < original.height; ++y)
        for (int x = 0; x < width; ++x) {
            const byte base = byte(x < leftWidth ? a.left : a.right);
            const int sx = x < leftWidth ? x : x - leftWidth;
            if (original.fontdata[y * original.rowMod + original.charXOffset[base] + sx / 8] &
                (0x80 >> (sx % 8)))
                copy.pixels[y * stride + offset + x / 8] |= 0x80 >> (x % 8);
        }
    copy.font.charXOffset[a.target] = offset;
    copy.font.charWidth[a.target] = width;
    copy.font.charKern[a.target] = original.charKern[byte(a.left)];
    copy.font.charSpace[a.target] =
        original.charSpace[byte(a.left)] + original.charSpace[byte(a.right)];
    offset += (width + 7) / 8;
}

void extendFont(FontCopy& copy, const Saga2::gFont& original, Language value) {
    static constexpr Accent czechAccents[] = {
        {0xc1, 'A', 'a'},  {0xe1, 'a', 'a'},  {0xc8, 'C', 'v'}, {0xe8, 'c', 'v'}, {0xcf, 'D', 'v'},
        {0xef, 'd', '\''}, {0xc9, 'E', 'a'},  {0xe9, 'e', 'a'}, {0xcc, 'E', 'v'}, {0xec, 'e', 'v'},
        {0xcd, 'I', 'a'},  {0xed, 'i', 'a'},  {0xd2, 'N', 'v'}, {0xf2, 'n', 'v'}, {0xd3, 'O', 'a'},
        {0xf3, 'o', 'a'},  {0xd8, 'R', 'v'},  {0xf8, 'r', 'v'}, {0x8a, 'S', 'v'}, {0x9a, 's', 'v'},
        {0x8d, 'T', 'v'},  {0x9d, 't', '\''}, {0xda, 'U', 'a'}, {0xfa, 'u', 'a'}, {0xd9, 'U', 'o'},
        {0xf9, 'u', 'o'},  {0xdd, 'Y', 'a'},  {0xfd, 'y', 'a'}, {0x8e, 'Z', 'v'}, {0x9e, 'z', 'v'}};
    static constexpr Accent westernAccents[] = {
        {0xc0, 'A', '`'}, {0xe0, 'a', '`'}, {0xc1, 'A', 'a'}, {0xe1, 'a', 'a'}, {0xc2, 'A', '^'},
        {0xe2, 'a', '^'}, {0xc4, 'A', ':'}, {0xe4, 'a', ':'}, {0xc7, 'C', ','}, {0xe7, 'c', ','},
        {0xc8, 'E', '`'}, {0xe8, 'e', '`'}, {0xc9, 'E', 'a'}, {0xe9, 'e', 'a'}, {0xca, 'E', '^'},
        {0xea, 'e', '^'}, {0xcb, 'E', ':'}, {0xeb, 'e', ':'}, {0xcc, 'I', '`'}, {0xec, 'i', '`'},
        {0xcd, 'I', 'a'}, {0xed, 'i', 'a'}, {0xce, 'I', '^'}, {0xee, 'i', '^'}, {0xcf, 'I', ':'},
        {0xef, 'i', ':'}, {0xd1, 'N', '~'}, {0xf1, 'n', '~'}, {0xd2, 'O', '`'}, {0xf2, 'o', '`'},
        {0xd3, 'O', 'a'}, {0xf3, 'o', 'a'}, {0xd4, 'O', '^'}, {0xf4, 'o', '^'}, {0xd6, 'O', ':'},
        {0xf6, 'o', ':'}, {0xd9, 'U', '`'}, {0xf9, 'u', '`'}, {0xda, 'U', 'a'}, {0xfa, 'u', 'a'},
        {0xdb, 'U', '^'}, {0xfb, 'u', '^'}, {0xdc, 'U', ':'}, {0xfc, 'u', ':'}, {0xff, 'y', ':'},
        {0x9f, 'Y', ':'}, {0xa1, '!', '!'}, {0xbf, '?', '!'}};
    const std::span<const Accent> accents = value == Language::Czech
                                                ? std::span<const Accent>(czechAccents)
                                                : std::span<const Accent>(westernAccents);
    copy.font = original;
    int extra = 0;
    for (auto a : accents)
        extra += (original.charWidth[byte(a.base)] + 7) / 8;
    // Reserve four paired Latin ligatures in addition to the accent recipes.
    for (const auto& pair : {std::pair{'O', 'E'}, {'o', 'e'}, {'A', 'E'}, {'a', 'e'}})
        extra +=
            (original.charWidth[byte(pair.first)] + original.charWidth[byte(pair.second)] + 7) / 8;
    const int stride = original.rowMod + extra;
    copy.pixels.assign(stride * original.height, 0);
    for (int y = 0; y < original.height; ++y)
        std::memcpy(copy.pixels.data() + y * stride, original.fontdata + y * original.rowMod,
                    original.rowMod);
    int offset = original.rowMod;
    for (auto a : accents) {
        extendAccent(copy, original, {a, stride}, offset);
    }
    if (value != Language::Czech) {
        struct Ligature {
            byte target;
            char left, right;
        };
        for (auto a :
             {Ligature{0x8c, 'O', 'E'}, {0x9c, 'o', 'e'}, {0xc6, 'A', 'E'}, {0xe6, 'a', 'e'}}) {
            extendLigature(copy, original, {a.target, a.left, a.right, stride}, offset);
        }
    }
    copy.font.rowMod = stride;
    copy.font.fontdata = copy.pixels.data();
}
} // namespace

Saga2::gFont* localizedFont(Saga2::gFont* original, Language value) {
    if (!original)
        return original;
    for (const auto& [key, copy] : fonts)
        if (&copy->font == original)
            return original; // Explicitly bound fonts include radio labels and captured speech.
    if (value == Language::English || !original->fontdata)
        return original;
    auto& copy = fonts[{original, value}];
    if (!copy) {
        copy = std::make_unique<FontCopy>();
        extendFont(*copy, *original, value);
    }
    return &copy->font;
}
void releaseLocalizedFonts() { fonts.clear(); }

} // namespace Native
