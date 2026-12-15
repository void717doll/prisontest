#include "prison/render.hpp"
#include "prison/world.hpp"
#include <SDL_opengl.h>

namespace prison {
namespace {
void quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d) {
    glVertex3f(a.x, a.y, a.z);
    glVertex3f(b.x, b.y, b.z);
    glVertex3f(c.x, c.y, c.z);
    glVertex3f(d.x, d.y, d.z);
}

// Wind moves only the long blades and seed heads above the static ground cover.
void meadow(const Mine& mine, Vec3 eye, float time) {
    for (const auto& plant : mine.plants()) {
        if (plant.tile < TerrainTallGrassTile || plant.tile >= TerrainFlowerTile || plant.height < 1.f)
            continue;
        const Vec3 root = plant.position, delta = root - eye;
        const float distance2 = delta.x * delta.x + delta.z * delta.z;
        if (distance2 >= 32 * 32)
            continue;
        const float h = plant.height * std::min(1.f, (32 * 32 - distance2) / 448.f);
        const float phase = root.x * .62f + root.z * .31f;
        const float wind = .13f * std::sin(time * 2 + phase) + .05f * std::sin(time * 3.7f + root.z);
        for (int i = -1; i <= 1; ++i) {
            const Vec3 width = Vec3{.025f, 0, .024f * i} * h;
            const Vec3 tip = root + Vec3{wind + i * .17f, i ? .51f : .73f, wind * .55f - i * .12f} * h;
            glColor3ub(116, 143, 63);
            quad(root - width, root + width, tip + width * .18f, tip - width * .18f);
            if (i == 0 && plant.tile == TerrainTallGrassTile + 1) {
                const Vec3 end = tip + (tip - root) * .15f;
                glColor3ub(207, 177, 94);
                quad(tip - width, tip + width, end + width * .5f, end - width * .5f);
            }
        }
    }
}

void gull(Vec3 centre, Vec3 forward, float time) {
    const Vec3 side{-forward.z, 0, forward.x};
    const Vec3 up{0, 1, 0};
    // Fold the tips slightly behind each stroke, with a glide between bursts.
    const float effort = std::clamp(2.f * std::sin(time * .94f), 0.f, 1.f);
    const float beat = time * 9;
    const float stroke = effort * std::sin(beat);
    centre = centre - up * (.06f * stroke);
    const Vec3 nose = centre + forward * .42f;
    const Vec3 tail = centre - forward * .48f;
    const Vec3 belly = centre - up * .14f;
    glColor3ub(218, 223, 232);
    quad(tail, centre + side * .14f, nose, centre - side * .14f);
    glColor3ub(236, 172, 65);
    quad(nose + forward * .13f, nose + up * .06f, nose - forward * .05f, nose - up * .04f);
    for (float sign : {-1.f, 1.f}) {
        const Vec3 across = side * sign;
        glColor3ub(170, 184, 201);
        quad(tail, belly, nose, centre + across * .14f + up * .08f);
        const Vec3 wrist = centre + across * .54f + up * (.15f + .25f * stroke + sign * .06f);
        const Vec3 tip = wrist + across * .51f - forward * .2f +
                         up * (.34f * effort * std::sin(beat - .8f) - .05f + sign * .06f);
        const Vec3 joint = wrist + (tip - wrist) * .63f;
        glColor3ub(246, 246, 234);
        quad(centre + forward * .18f, wrist + forward * .2f, wrist - forward * .12f, centre - forward * .21f);
        glColor3ub(195, 208, 222);
        quad(wrist + forward * .2f, joint + forward * .12f, joint - forward * .09f, wrist - forward * .12f);
        glColor3ub(53, 63, 82);
        quad(joint + forward * .12f, tip + forward * .05f, tip - forward * .06f, joint - forward * .09f);
    }
}

void butterfly(Vec3 origin, float time, bool amber) {
    const float angle = time * 1.4f;
    const Vec3 side{std::cos(angle), 0, std::sin(angle)};
    const Vec3 along{-side.z, 0, side.x};
    const Vec3 centre = origin + side * .74f + Vec3{0, .43f * std::sin(time * 2.2f), 0};
    const float flap = .65f + .62f * std::sin(time * 23);
    for (float sign : {-1.f, 1.f}) {
        const Vec3 wing = side * (sign * .17f * std::cos(flap)) + Vec3{0, .17f * std::sin(flap), 0};
        if (amber)
            glColor3ub(255, 178, 55);
        else
            glColor3ub(80, 222, 238);
        quad(centre + along * .05f, centre + wing + along * .12f,
             centre + wing * .85f - along * .08f, centre - along * .06f);
        glColor3ub(50, 41, 56);
        quad(centre + wing + along * .12f, centre + wing * 1.22f + along * .1f,
             centre + wing * 1.07f - along * .08f, centre + wing * .85f - along * .08f);
    }
}
} // namespace

void drawYardLife(const Mine& mine, Vec3 eye, float seconds) {
    const auto low = mine.minimum(), high = mine.maximum();
    const Vec3 centre{(low.x + high.x) * .5f, 0, (low.z + high.z) * .5f};
    const float halfWidth = mine.width() * .5f, halfDepth = mine.depth() * .5f;
    const float radius = std::hypot(halfWidth, halfDepth) + 7;
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    glBegin(GL_QUADS);
    if (mine.quarryStyle()["season"] != "christmas")
        meadow(mine, eye, seconds);
    for (int flock = 0; flock < 2; ++flock) {
        const float angle = seconds * (5.f + flock) / radius - 1.7f + flock * 3;
        const Vec3 outward{std::cos(angle), 0, std::sin(angle)};
        const Vec3 forward{-outward.z, 0, outward.x};
        for (int i = 0; i < 3; ++i) {
            const float t = seconds + i * 1.7f + flock * 5;
            const float y = 12.5f + flock * 2 + i * .65f + .65f * std::sin(t * .7f);
            const float r = radius + (i == 1 ? -1.7f : i * .9f);
            gull(centre + outward * r - forward * (i * 1.7f) + Vec3{0, y, 0}, forward, t);
        }
    }
    for (float side : {-1.f, 1.f}) {
        butterfly(centre + Vec3{side * (halfWidth + 7.7f), 3.7f, side * halfDepth * .6f}, seconds + side, true);
        butterfly(centre + Vec3{-side * halfWidth * .56f, 3.5f, side * (halfDepth + 10.3f) + 2.5f},
                  seconds + 3 * side, false);
    }
    glEnd();
    glPopAttrib();
    if (mine.quarryStyle()["season"] != "off")
        drawSeason(mine, eye, seconds);
}
} // namespace prison
