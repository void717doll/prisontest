#pragma once
#include "prison/render.hpp"
#include <algorithm>
#include <string_view>
#include <vector>

namespace prison::lettering {
// Six columns per row, high bit on the left.
inline constexpr std::string_view alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789&?- "
    "abcdefghijklmnopqrstuvwxyz"
    R"(!"#$%'()*+,./:;<=>@[\]^_`{|}~)";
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
    {0, 0, 30, 3, 31, 51, 51, 31}, // a
    {48, 48, 62, 51, 51, 51, 51, 62},
    {0, 0, 31, 48, 48, 48, 48, 31},
    {3, 3, 31, 51, 51, 51, 51, 31},
    {0, 0, 30, 51, 63, 48, 48, 31},
    {7, 12, 12, 31, 12, 12, 12, 12},
    {0, 0, 31, 51, 51, 31, 3, 30},
    {48, 48, 62, 51, 51, 51, 51, 51},
    {12, 0, 12, 12, 12, 12, 12, 12},
    {3, 0, 3, 3, 3, 3, 3, 14},
    {48, 48, 51, 54, 60, 60, 54, 51},
    {12, 12, 12, 12, 12, 12, 12, 6},
    {0, 0, 54, 63, 45, 45, 45, 45},
    {0, 0, 62, 51, 51, 51, 51, 51},
    {0, 0, 30, 51, 51, 51, 51, 30},
    {0, 0, 62, 51, 51, 62, 48, 48},
    {0, 0, 31, 51, 51, 31, 3, 3},
    {0, 0, 27, 28, 24, 24, 24, 24},
    {0, 0, 31, 48, 30, 3, 3, 62},
    {12, 12, 31, 12, 12, 12, 12, 7},
    {0, 0, 51, 51, 51, 51, 51, 31},
    {0, 0, 51, 51, 51, 51, 18, 12},
    {0, 0, 33, 33, 45, 45, 63, 18},
    {0, 0, 51, 18, 12, 12, 18, 51},
    {0, 0, 51, 51, 51, 31, 3, 30},
    {0, 0, 63, 3, 6, 12, 24, 63}, // z
    {12, 12, 12, 12, 12, 0, 12, 12}, // !
    {27, 27, 27},
    {18, 18, 63, 18, 18, 63, 18, 18},
    {12, 31, 52, 30, 11, 11, 62, 12},
    {49, 50, 6, 12, 24, 16, 35, 35},
    {12, 12, 8},
    {6, 12, 24, 24, 24, 24, 12, 6},
    {24, 12, 6, 6, 6, 6, 12, 24},
    {0, 12, 45, 30, 45, 12},
    {0, 0, 12, 12, 63, 12, 12},
    {0, 0, 0, 0, 0, 12, 12, 8},
    {0, 0, 0, 0, 0, 0, 12, 12},
    {1, 3, 6, 12, 12, 24, 48, 32},
    {0, 0, 12, 12, 0, 0, 12, 12}, // :
    {0, 0, 12, 12, 0, 12, 12, 8},
    {0, 3, 6, 12, 24, 12, 6, 3},
    {0, 0, 63, 0, 0, 63},
    {0, 24, 12, 6, 3, 6, 12, 24},
    {30, 33, 47, 41, 47, 32, 33, 30},
    {30, 24, 24, 24, 24, 24, 24, 30},
    {32, 48, 24, 12, 12, 6, 3, 1},
    {30, 6, 6, 6, 6, 6, 6, 30},
    {12, 18, 33},
    {0, 0, 0, 0, 0, 0, 0, 63},
    {24, 12},
    {7, 12, 12, 24, 24, 12, 12, 7},
    {12, 12, 12, 12, 12, 12, 12, 12},
    {56, 12, 12, 6, 6, 12, 12, 56},
    {0, 0, 0, 25, 38},
};
static_assert(sizeof(letters) / sizeof(letters[0]) == alphabet.size());

struct Bitmap {
    int width = 0, height = 0, advance = 0;
    std::vector<unsigned char> alpha;
};

inline Bitmap rasterize(std::size_t index, int size) {
    const auto& rows = letters[index];
    int mask = 0;
    for (auto row : rows)
        mask |= row;
    if (!mask)
        return {0, 0, (size + 1) / 3, {}};
    int first = 0, last = 5;
    while (!(mask & (32 >> first)))
        ++first;
    while (!(mask & (32 >> last)))
        --last;
    const int columns = last - first + 1;
    const int w = std::max(columns, (columns * size + 6) / 12);
    const int h = std::max(8, (size * 8 + 5) / 11);
    Bitmap bitmap{w, h, w + std::max(1, (size + 4) / 10), {}};
    bitmap.alpha.reserve(w * h);
    // Sample fractional pixel edges once when the atlas caches a new size.
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            int hits = 0;
            for (int v = 1; v < 8; v += 2)
                for (int u = 1; u < 8; u += 2) {
                    int col = first + (8 * x + u) * columns / (8 * w);
                    hits += (rows[(8 * y + v) / h] >> (5 - col)) & 1;
                }
            bitmap.alpha.push_back(hits * 255 / 16);
        }
    }
    return bitmap;
}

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
