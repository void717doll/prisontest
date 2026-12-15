#pragma once
#include "prison/render.hpp"
#include <algorithm>
#include <string_view>

namespace prison::lettering {
// Six columns per row, high bit on the left.
inline constexpr std::string_view alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789&?- ";
inline constexpr unsigned char letters[][8] = {
    {30, 51, 51, 51, 63, 51, 51, 51}, // A
    {62, 51, 51, 62, 51, 51, 51, 62},
    {31, 48, 48, 48, 48, 48, 48, 31},
    {60, 54, 51, 51, 51, 51, 54, 60},
    {63, 48, 48, 62, 48, 48, 48, 63},
    {63, 48, 48, 62, 48, 48, 48, 48},
    {31, 48, 48, 48, 55, 51, 51, 31},
    {51, 51, 51, 63, 51, 51, 51, 51},
    {30, 12, 12, 12, 12, 12, 12, 30},
    {15, 3, 3, 3, 3, 3, 51, 30},
    {51, 51, 54, 60, 60, 54, 51, 51},
    {48, 48, 48, 48, 48, 48, 48, 63},
    {33, 51, 63, 45, 45, 33, 33, 33},
    {51, 51, 59, 59, 55, 55, 51, 51},
    {30, 51, 51, 51, 51, 51, 51, 30},
    {62, 51, 51, 51, 62, 48, 48, 48},
    {30, 51, 51, 51, 51, 55, 54, 29},
    {62, 51, 51, 51, 62, 54, 51, 51},
    {31, 48, 48, 30, 3, 3, 3, 62},
    {63, 12, 12, 12, 12, 12, 12, 12},
    {51, 51, 51, 51, 51, 51, 51, 30},
    {51, 51, 51, 51, 51, 18, 30, 12},
    {33, 33, 33, 45, 45, 63, 51, 33},
    {51, 51, 18, 12, 12, 18, 51, 51},
    {51, 51, 51, 30, 12, 12, 12, 12},
    {63, 3, 6, 12, 24, 48, 48, 63}, // Z
    {30, 51, 51, 55, 59, 51, 51, 30},
    {12, 28, 12, 12, 12, 12, 12, 30},
    {62, 3, 3, 6, 12, 24, 48, 63},
    {62, 3, 3, 14, 3, 3, 3, 62},
    {6, 14, 22, 38, 63, 6, 6, 6},
    {63, 48, 48, 62, 3, 3, 3, 62},
    {30, 48, 48, 62, 51, 51, 51, 30},
    {63, 3, 6, 6, 12, 12, 24, 24},
    {30, 51, 51, 30, 51, 51, 51, 30},
    {30, 51, 51, 51, 31, 3, 3, 30},
    {28, 54, 54, 28, 53, 51, 51, 29},
    {30, 51, 3, 6, 12, 0, 12, 12},
    {0, 0, 0, 30, 30, 0, 0, 0},
    {},
};
static_assert(sizeof(letters) / sizeof(letters[0]) == alphabet.size());

inline void heading(Renderer& draw, float x, float y, std::string_view text, Color ink, float maxWidth) {
    const auto index = [](char ch) { return alphabet.find(ch >= 'a' && ch <= 'z' ? ch - 'a' + 'A' : ch); };
    if (text.size() * 14 > maxWidth || std::any_of(text.begin(), text.end(), [&](char ch) {
            return index(ch) == std::string_view::npos;
        })) {
        draw.text(x, y - 2, std::string(text), ink, 17);
        return;
    }
    for (char ch : text) {
        const auto& rows = letters[index(ch)];
        for (int row = 0; row < 8; ++row) {
            for (int col = 0; col < 6;) {
                if (!(rows[row] & (32 >> col))) {
                    ++col;
                    continue;
                }
                const int start = col;
                while (col < 6 && (rows[row] & (32 >> col)))
                    ++col;
                draw.rect({x + start * 2, y + row * 2, (col - start) * 2.f, 2}, ink);
            }
        }
        x += 14;
    }
}
} // namespace prison::lettering
