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

void cube(Vec3 p, float r, Color c) {
    const Vec3 x{r, 0, 0}, y{0, r, 0}, z{0, 0, r};
    glColor3f(c.r, c.g, c.b);
    quad(p + z, x, y);
    quad(p - z, x, y);
    quad(p + y, x, z);
    glColor3f(c.r * .78f, c.g * .78f, c.b * .78f);
    quad(p + x, z, y);
    quad(p - x, z, y);
    quad(p - y, x, z);
}

void garland(Vec3 start, Vec3 direction, float length, bool winter) {
    static const Color bulbs[] = {hexColor("#ff565c"), hexColor("#ffd659"), hexColor("#5bf7ac"),
                                  hexColor("#76c7ff"), hexColor("#f8f4bd")};
    const int spans = std::max(1, int(std::round(length / 8)));
    const Vec3 up{0, 1, 0};
    for (int i = 0; i < spans * 24; ++i) {
        const float u = (i % 24 + .5f) / 24;
        const float step = length / (spans * 24);
        const auto p = start + direction * ((i + .5f) * step) - up * (2.2f * u * (1 - u));
        glColor3ub(28, 52, 49);
        quad(p, direction * (step * .51f), up * .052f);
        if (i % 3 == 1) {
            const auto color = winter ? bulbs[i / 3 % 5] : i % 2 ? Color{1, .42f, .04f} : Color{.7f, .36f, 1};
            cube(p - up * .12f, .105f, color);
        }
    }
}

void pumpkin(Vec3 p) {
    cube(p, .41f, {.89f, .31f, .045f});
    cube(p + Vec3{0, .47f, 0}, .095f, {.32f, .41f, .14f});
    for (float side : {-1.f, 1.f}) {
        const Vec3 face = p + Vec3{0, 0, side * .415f};
        glColor3ub(255, 216, 68);
        for (float x : {-.18f, .18f})
            quad(face + Vec3{x, .115f, 0}, {.08f, 0, 0}, {0, .07f, 0});
        for (int i = -2; i <= 2; ++i)
            quad(face + Vec3{i * .11f, -.21f + .05f * std::abs(i), 0}, {.055f, 0, 0}, {0, .045f, 0});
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
    garland({mine.spawn().x - 4, 6, gate}, {1, 0, 0}, 8, winter);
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
        for (float side : {-1.f, 1.f})
            pumpkin({mine.spawn().x + side * 3, 1.91f, gate});
        for (float x : {left, right})
            for (float z = back + 4; z < front; z += 8)
                pumpkin({x + (x < 0 ? -1.f : 1.f), 1.91f, z});
    }
    glEnd();
    glPopAttrib();
}
} // namespace prison
