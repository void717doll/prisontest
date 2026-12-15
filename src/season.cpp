#include "prison/render.hpp"
#include "prison/world.hpp"
#include <SDL_opengl.h>

namespace prison {
void seasonTile(Image& image, int tile, const std::string& season) {
    if (season == "off")
        return;
    const bool snow = season == "christmas";
    const bool plant = tile >= TerrainTallGrassTile && tile < TerrainBannerTile;
    const bool leaves = tile == TerrainLeavesTile || plant;
    const bool grass = tile == TerrainGrassTile || tile == TerrainGrassSideTile;
    const bool stone = tile == TerrainPavingTile || tile == TerrainTrimTile || tile == TerrainMasonryTile;
    if (!leaves && !grass && !stone)
        return;
    const Color dye = snow ? hexColor("#e0f2ff") : hexColor(leaves ? "#ec7628" : "#b96a37");
    for (int y = 0; y < image.height; ++y)
        for (int x = 0; x < image.width; ++x) {
            auto* pixel = image.pixels.data() + 4 * (y * image.width + x);
            const int grain = (x * 7 + y * 13 + x * y) % 11;
            const int edge = std::min({x, y, image.width - 1 - x, image.height - 1 - y});
            float coverage = grass ? .89f : .74f;
            if (stone) {
                // Keep the bevels visible through uneven patches of frost.
                const int drift = (x + 2 * y + grain / 3) % 32;
                coverage = edge < 1 + grain / 4 ? .42f : drift < 5 ? .25f : .10f;
                if (!snow)
                    coverage *= .48f;
            } else if (leaves && !plant) {
                coverage = .35f + .49f * (y + grain < 23);
            }
            const float amount = coverage * (.90f + grain * .01f);
            const float shades[] = {dye.r, dye.g, dye.b};
            for (int k = 0; k < 3; ++k)
                pixel[k] = static_cast<unsigned char>(pixel[k] * (1 - amount) + shades[k] * 255 * amount);
        }
}

namespace {
void quad(Vec3 p, Vec3 a, Vec3 b) {
    for (auto v : {p - a - b, p + a - b, p + a + b, p - a + b})
        glVertex3f(v.x, v.y, v.z);
}

constexpr Vec3 up{0, 1, 0};

void face(Vec3 a, Vec3 b, Vec3 c, Vec3 d) {
    for (auto v : {a, b, c, d})
        glVertex3f(v.x, v.y, v.z);
}

void band(Vec3 base, float radius, Vec3 top, float endRadius, Color color) {
    static constexpr Vec3 rim[] = {{1, 0, 0},  {.71f, 0, .71f},   {0, 0, 1},  {-.71f, 0, .71f},
                                   {-1, 0, 0}, {-.71f, 0, -.71f}, {0, 0, -1}, {.71f, 0, -.71f}};
    for (int i = 0; i < 8; ++i) {
        const auto a = rim[i], b = rim[(i + 1) % 8];
        const float shade = .87f - .13f * a.x;
        glColor3f(color.r * shade, color.g * shade, color.b * shade);
        face(base + a * radius, base + b * radius, top + b * endRadius, top + a * endRadius);
    }
}

void light(Vec3 p, Color c, bool winter) {
    constexpr Color iron{.14f, .12f, .16f}, brass{.71f, .48f, .19f};
    const auto cap = p - up * .08f;
    band(p, .014f, cap, .014f, iron);
    const auto neck = cap - up * .055f;
    const Color core{.52f + .58f * c.r, .42f + .72f * c.g, .23f + .87f * c.b};
    if (winter) {
        band(cap, .033f, neck, .038f, brass);
        const auto mid = neck - up * .065f;
        band(neck, .036f, mid, .066f, c);
        band(mid, .066f, mid - up * .039f, .055f, core);
        band(mid - up * .039f, .055f, mid - up * .117f, 0, c);
    } else {
        band(cap, .025f, neck, .113f, iron);
        const auto foot = neck - up * .19f;
        band(neck, .092f, neck - up * .045f, .086f, c);
        band(neck - up * .045f, .086f, foot, .066f, core);
        band(foot, .082f, foot - up * .058f, 0, iron);
        for (Vec3 axis : {Vec3{1, 0, 0}, Vec3{0, 0, 1}})
            for (float side : {-1.f, 1.f})
                band(neck + axis * (.093f * side), .012f, foot + axis * (.068f * side), .01f, iron);
    }
}

void cobweb(Vec3 corner, Vec3 along, float size) {
    constexpr float reach[] = {1, .76f, .72f, .67f, .74f, .88f, 1.16f};
    auto strand = [&](Vec3 a, Vec3 b) {
        const auto d = b - a;
        const auto edge = (along * d.y - up * (d.x * along.x + d.z * along.z)) *
                          (.007f / std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z));
        face(a - edge, a + edge, b + edge, b - edge);
    };
    Vec3 last;
    glColor3ub(196, 194, 184);
    for (int i = 0; i <= 6; ++i) {
        const float angle = i * .2617994f;
        const auto ray = (along * std::cos(angle) - up * std::sin(angle)) * (size * reach[i]);
        strand(corner, corner + ray);
        if (i > 0)
            for (float t : {.2f, .41f, .68f, 1.f}) {
                const auto bend = corner + (last + ray) * (.465f * t);
                strand(corner + last * t, bend);
                strand(bend, corner + ray * t);
            }
        last = ray;
    }
}

void garland(Vec3 start, Vec3 direction, float length, bool winter, bool gate = false) {
    static const Color bulbs[] = {hexColor("#ff344b"), hexColor("#ffc34a"), hexColor("#22e28a"),
                                  hexColor("#74bdff"), hexColor("#ffe6a3")};
    const int spans = static_cast<int>(std::ceil(length / 9));
    const float width = length / spans;
    const int count = winter ? 10 : 6;
    for (int i = 0; i < spans; ++i) {
        const auto post = start + direction * (width * i);
        auto previous = post;
        for (int j = 1; j <= count * 2; ++j) {
            const float t = j / (2.f * count);
            const auto next = post + direction * (width * t) - up * (2.1f * t * (1 - t));
            glColor3ub(34, 34, 38);
            const auto offset = up * .017f;
            face(previous - offset, next - offset, next + offset, previous + offset);
            const Vec3 across{direction.z * .017f, 0, -direction.x * .017f};
            face(previous - across, next - across, next + across, previous + across);
            previous = next;
            if (j % 2 == 0 && j < count * 2) {
                const auto color = winter  ? bulbs[(j / 2 + i) % 5]
                                   : j % 4 ? Color{1, .42f, .035f}
                                           : Color{.67f, .27f, 1};
                light(next, color, winter);
            }
        }
        if (!winter) {
            const auto inset = direction * (gate ? .495f : .395f);
            if (gate || i % 2 == 0)
                cobweb(post + inset, direction, gate ? 1.66f : 1.18f);
            if (gate || i % 2 == 1)
                cobweb(post + direction * width - inset, direction * -1, gate ? 1.25f : 1.5f);
        }
    }
}

void pumpkin(Vec3 base, Vec3 forward, float scale) {
    // Each painted cell extends through the pumpkin to a matching patch of rind.
    constexpr const char* pixels[] = {
        "         gg     ", "       Ggg      ", "       Gg       ", "   3443234433   ",
        "  344432344332  ", " 34333223333322 ", " 33#33223333#22 ", "233#y#3233#y#221",
        "232#YY####YY#321", "2323##3223##2321", "232#332##233#321", " 32#Y######Y#21 ",
        " 22#yYY##YYy#21 ", "  21##yyyy##12  ", "   112####111   ", "     111111     ",
    };
    constexpr int depth[] = {2, 4, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 5, 4, 2};
    constexpr int profile[] = {1, 1, 1, 3, 5, 6, 6, 6, 6, 6, 6, 6, 6, 5, 4, 3};
    constexpr unsigned char palette[][3] = {{115, 36, 10},  {165, 49, 10}, {209, 68, 10},  {243, 105, 16},
                                            {255, 155, 43}, {78, 36, 14},  {255, 166, 34}, {255, 235, 110},
                                            {80, 80, 26},   {146, 145, 47}};
    const auto radius = [&](int x, int y) {
        if (x < 0 || x >= 16 || y < 0 || y >= 16 || pixels[y][x] == ' ')
            return 0;
        return std::min(depth[x], profile[y]);
    };
    const float unit = scale * .055f;
    const Vec3 right = Vec3{forward.z, 0, -forward.x} * unit;
    const auto vertical = up * unit;
    const auto half = [](Vec3 a) { return a * .5f; };
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const int r = radius(x, y);
            if (!r)
                continue;
            const char cell = pixels[y][x];
            const auto center = base + right * (x - 7.5f) + vertical * (15.5f - y);
            const auto rind = cell == 'g'                  ? 8
                              : cell == 'G'                ? 9
                              : cell >= '1' && cell <= '4' ? cell - '0'
                                                           : 2 + x % 2;
            auto paint = [&](int index, float light) {
                const auto& rgb = palette[index];
                glColor3f(rgb[0] * light / 255, rgb[1] * light / 255, rgb[2] * light / 255);
            };
            for (int s : {-1, 1}) {
                const auto axis = forward * (s * unit);
                const int color = s < 0 ? rind : cell == '#' ? 5 : cell == 'y' ? 6 : cell == 'Y' ? 7 : rind;
                paint(color, s < 0 ? .82f : 1.f);
                quad(center + axis * r, half(right), half(vertical));
                for (int side : {-1, 1}) {
                    const int adjacent = radius(x + side, y);
                    if (adjacent < r) {
                        paint(rind, side < 0 ? .87f : .66f);
                        quad(center + half(right) * side + axis * ((r + adjacent) * .5f), half(vertical),
                             axis * ((r - adjacent) * .5f));
                    }
                    const int next = radius(x, y - side);
                    if (next < r) {
                        paint(rind, side > 0 ? 1.22f : .52f);
                        quad(center + half(vertical) * side + axis * ((r + next) * .5f), half(right),
                             axis * ((r - next) * .5f));
                    }
                }
            }
        }
}

void snowfall(Vec3 eye, float seconds) {
    // Wrap a fixed volume around the camera so larger mines keep the same particle budget.
    auto wrap = [](float v) { return v - 32 * std::floor(v / 32 + .5f); };
    glColor3ub(218, 238, 255);
    for (int i = 0; i < 720; ++i) {
        const float phase = seconds * .65f + i;
        const float x = wrap(i * 1.719f + std::sin(phase) - eye.x);
        const float z = wrap(i * 3.037f + .5f * std::cos(phase) - eye.z);
        const float y = 8 + wrap(i * 5.731f - seconds * (1 + .16f * (i % 7)));
        const float range = x * x + z * z;
        if (y < 1.55f || range > 225 || range < 2)
            continue;
        const auto p = Vec3{eye.x + x, y, eye.z + z};
        const float size = .014f + .007f * (i % 4);
        const Vec3 right = Vec3{z, 0, -x} * (size / std::sqrt(range));
        const Vec3 up{0, size, 0};
        quad(p, right, up);
        if (i % 9 == 0) {
            quad(p, right * 3, up * .46f);
            quad(p, right * .46f, up * 3);
        }
    }
}
} // namespace

void drawSeason(const Mine& mine, Vec3 eye, float seconds) {
    const bool winter = mine.quarryStyle()["season"] == "christmas";
    const float left = mine.minimum().x - 1.9f, right = mine.maximum().x + 1.9f;
    const float back = mine.minimum().z - 1.9f, front = mine.maximum().z + 1.9f;
    const float gate = mine.maximum().z + 4;
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    glBegin(GL_QUADS);
    garland({mine.spawn().x - 4, 6, gate}, {1, 0, 0}, 8, winter, true);
    garland({left, 5.5f, back}, {1, 0, 0}, right - left, winter);
    for (float x : {left, right})
        garland({x, 5.5f, back}, {0, 0, 1}, front - back, winter);
    if (winter) {
        glColor3ub(222, 237, 248);
        for (float x : {left, right}) {
            quad({x, 6.025f, (back + front) / 2}, {.41f, 0, 0}, {0, 0, (front - back) / 2 + .4f});
            for (float edge : {x - .405f, x + .405f})
                quad({edge, 5.975f, (back + front) / 2}, {0, .05f, 0}, {0, 0, (front - back) / 2});
        }
        quad({(left + right) / 2, 6.03f, back}, {(right - left) / 2, 0, 0}, {0, 0, .4f});
        quad({(left + right) / 2, 5.98f, back + .405f}, {(right - left) / 2, 0, 0}, {0, .05f, 0});
        snowfall(eye, seconds);
    } else {
        const int spans = static_cast<int>(std::ceil((front - back) / 9));
        for (float side : {-1.f, 1.f}) {
            const auto x = mine.spawn().x + side * 4.12f;
            pumpkin({x, 1.5f, gate + 3.06f}, {0, 0, 1}, 1.17f);
            pumpkin({x - side * .8f, 1.5f, gate + 3.22f}, {-side * .6f, 0, .8f}, .64f);
            for (int i = 0; i <= spans; ++i) {
                const float z = back + i * (front - back) / spans;
                const float step = i == spans ? -1.f : 1.f;
                pumpkin({(side < 0 ? left : right) + side * 1.14f, 1.5f, z + step},
                        {-side * .8f, 0, step * .6f}, 1);
            }
        }
    }
    glEnd();
    glPopAttrib();
}
} // namespace prison
