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
    const Vec3 right{forward.z, 0, -forward.x};
    const auto point = [&](float x, float y, float z) {
        return base + (right * x + up * y + forward * z) * scale;
    };
    // Ribbed shell with a flat central carving panel.
    constexpr float contour[][2] = {{-.43f, 0},    {-.4f, .21f}, {-.29f, .35f}, {-.22f, .36f}, {-.18f, .35f},
                                    {-.06f, .35f}, {0, .34f},    {.06f, .35f},  {.18f, .35f},  {.22f, .36f},
                                    {.29f, .35f},  {.4f, .21f},  {.43f, 0}};
    constexpr float rings[][2] = {{0, .63f},    {.09f, .91f}, {.18f, 1},    {.54f, 1},
                                  {.65f, .92f}, {.72f, .65f}, {.69f, .23f}, {.68f, 0}};
    constexpr float shade[] = {.54f, .81f, 1, .95f, 1.09f, .94f, .6f};
    for (float side : {-1.f, 1.f}) {
        auto vertex = [&](int x, int y) {
            return point(contour[x][0] * rings[y][1], rings[y][0], side * contour[x][1] * rings[y][1]);
        };
        for (int i = 0; i < 12; ++i)
            for (int j = 0; j < 7; ++j) {
                const float value = shade[j] * (i % 2 ? .82f : 1.f) * (i < 2 || i >= 10 ? .78f : 1);
                glColor3f(value, value * value * .44f, .036f);
                face(vertex(i, j), vertex(i + 1, j), vertex(i + 1, j + 1), vertex(i, j + 1));
            }
    }
    const auto tip = point(.065f, .88f, 0);
    band(point(0, .675f, 0), .102f * scale, tip, .054f * scale, {.39f, .39f, .12f});
    band(tip, .054f * scale, tip + up * (.012f * scale), 0, {.65f, .57f, .23f});
    for (bool glow : {false, true}) {
        const float z = glow ? .366f : .362f;
        const float inset = glow ? .017f : 0;
        if (glow)
            glColor3ub(255, 222, 85);
        else
            glColor3ub(91, 28, 6);
        for (float s : {-1.f, 1.f}) {
            const auto peak = point(s * .196f, .555f - inset * 2, z);
            face(peak, peak, point(s * (.254f - inset), .413f + inset, z),
                 point(s * (.043f + inset * 2), .391f + inset, z));
        }
        for (int i = -3; i <= 3; ++i) {
            const int k = std::abs(i);
            const float y = .235f + .013f * k * k;
            const float h = k == 1 ? .026f : .049f;
            const float x = i * .075f;
            face(point(x - .0375f, y - h + inset, z), point(x + .0375f, y - h + inset, z),
                 point(x + .0375f, y + h - inset, z), point(x - .0375f, y + h - inset, z));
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
            const auto x = mine.spawn().x + side * 2.92f;
            pumpkin({x, 1.5f, gate}, {0, 0, 1}, 1.17f);
            pumpkin({x - side * .65f, 1.5f, gate + .26f}, {-side * .6f, 0, .8f}, .64f);
            for (int i = 0; i <= spans; ++i) {
                const float z = back + i * (front - back) / spans;
                const float step = i == spans ? -1.f : 1.f;
                pumpkin({(side < 0 ? left : right) - side * .36f, 1.5f, z + step},
                        {-side * .8f, 0, step * .6f}, 1);
            }
        }
    }
    glEnd();
    glPopAttrib();
}
} // namespace prison
