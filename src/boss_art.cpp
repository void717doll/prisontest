#include "prison/bosses.hpp"
#include "prison/render.hpp"
#include <SDL_opengl.h>

namespace prison {
namespace {
// Coordinates are relative to the platform. Mirror the armor around the centre line.
void plate(Vec3 position, Vec3 size, Color c) {
    const float half[] = {size.x * .5f, size.y * .5f, size.z * .5f};
    const float centre[] = {position.x, position.y, position.z};
    for (int axis = 0; axis < 3; ++axis) {
        const int u = (axis + 1) % 3, v = (axis + 2) % 3;
        for (int side : {-1, 1}) {
            const float shade = axis == 1 ? (side > 0 ? 1.f : .55f) : axis == 0 ? .74f : .92f;
            glColor3f(c.r * shade, c.g * shade, c.b * shade);
            for (int i = 0; i < 4; ++i) {
                float point[] = {centre[0], centre[1], centre[2]};
                point[axis] += side * half[axis];
                point[u] += (i == 1 || i == 2) ? half[u] : -half[u];
                point[v] += i >= 2 ? half[v] : -half[v];
                glTexCoord2f(i == 1 || i == 2 ? 1 : 0, i >= 2 ? 1 : 0);
                glVertex3fv(point);
            }
        }
    }
}

struct Finish {
    Color armor, edge, seam, light;
};

void dais(const Finish& f) {
    plate({0, -.21f, 0}, {3.76f, .14f, 2.96f}, f.armor);
    plate({0, -.1f, 0}, {3.78f, .055f, 2.98f}, f.edge);
    for (float x : {-1.6f, 1.6f})
        for (float z : {-1.2f, 1.2f}) {
            plate({x, -.23f, z}, {.54f, .48f, .6f}, f.seam);
            plate({x, -.19f, z}, {.56f, .1f, .62f}, f.light);
        }
    for (float z : {-1.49f, 1.49f})
        for (int i = -2; i <= 2; ++i)
            plate({i * .17f, -.29f + std::abs(i) * .058f, z}, {.15f, .09f, .04f}, f.light);
}

void armor(const Finish& f, bool crystal, bool ember) {
    plate({0, 1.12f, 0}, {1.66f, .21f, .97f}, f.seam);
    plate({0, 1.14f, 0}, {1.69f, .055f, .99f}, f.edge);
    plate({0, 2.23f, 0}, {1.48f, .15f, 1.1f}, f.seam);
    for (float s : {-1.f, 1.f}) {
        plate({s * .41f, .17f, .045f}, {.68f, .34f, .96f}, f.armor);
        plate({s * .41f, .36f, 0}, {.66f, .07f, .84f}, f.edge);
        plate({s * 1.125f, 1.15f, 0}, {.66f, .46f, .94f}, f.armor);
        plate({s * 1.125f, 1.44f, 0}, {.68f, .12f, .96f}, f.edge);
        plate({s * 1.125f, 1.54f, 0}, {.59f, .06f, .84f}, f.light);
        plate({s * 1.13f, 2.02f, 0}, {.79f, .46f, 1.03f}, f.armor);
        plate({s * 1.13f, 2.23f, 0}, {.82f, .09f, 1.06f}, f.edge);
        for (float face : {-1.f, 1.f}) {
            plate({s * .41f, .72f, face * .4f}, {.41f, .36f, .12f}, f.armor);
            for (int i = -1; i <= 1; ++i)
                plate({s * 1.125f + i * .19f, 1.05f, face * .48f}, {.15f, .32f, .09f}, f.seam);
            for (int i = 0; i < 3; ++i)
                plate({s * (.32f + .18f * i), 1.86f + .09f * i, face * .48f}, {.2f, .27f, .15f}, i == 2 ? f.edge : f.armor);
        }
        if (crystal) {
            for (int i = 0; i < 3; ++i) {
                const float x = s * (.9f + i * .22f), h = .24f + i * .2f;
                plate({x, 2.26f + h / 2, 0}, {.2f, h, .48f}, f.edge);
                plate({x, 2.31f + h, 0}, {.09f, .14f, .25f}, f.light);
            }
        } else if (ember) {
            for (int i = 0; i < 4; ++i) {
                plate({s * (.56f + .12f * i), 3.05f + i * .14f, 0}, {.29f - .04f * i, .23f, .34f}, i == 3 ? f.light : f.armor);
                plate({s * 1.13f, 1.85f + i * .09f, .53f}, {.15f + .11f * i, .055f, .04f}, f.light);
            }
        } else {
            plate({s * 1.15f, 2.43f, 0}, {.68f, .31f, .85f}, f.armor);
            plate({s * 1.15f, 2.62f, 0}, {.49f, .08f, .68f}, f.edge);
            plate({s * 1.15f, 2.03f, 0}, {.28f, .29f, 1.07f}, f.seam);
            plate({s * 1.15f, 2.03f, 0}, {.12f, .13f, 1.09f}, f.light);
        }
    }
}

void mask(const Finish& f, bool crystal, bool ember) {
    plate({0, 2.82f, 0}, {1.19f, .36f, 1.08f}, f.seam);
    plate({0, 3.12f, 0}, {1.23f, .24f, 1.17f}, f.armor);
    if (crystal) {
        for (int i = -2; i <= 2; ++i) {
            const float h = .64f - .18f * std::abs(i);
            plate({.22f * i, 3.25f + h / 2, 0}, {.18f, h, .47f}, f.edge);
            plate({.22f * i, 3.27f + h, 0}, {.09f, .12f, .25f}, f.light);
        }
        plate({0, 2.82f, 0}, {.72f, .09f, 1.11f}, f.light);
        plate({0, 2.82f, 0}, {.19f, .28f, 1.14f}, f.light);
    } else {
        for (float side : {-1.f, 1.f}) {
            plate({side * .28f, 2.8f, 0}, {.29f, .13f, 1.12f}, f.light);
            plate({side * .18f, 2.93f, 0}, {.38f, .15f, 1.19f}, f.armor);
            plate({side * .46f, 3, 0}, {.27f, .13f, 1.2f}, f.edge);
        }
    }
    for (float side : {-1.f, 1.f})
        plate({side * .46f, 2.5f, 0}, {.26f, .37f, 1.15f}, f.armor);
    for (int i = -1; i <= 1; ++i)
        plate({i * .16f, 2.47f, 0}, {.075f, .21f, 1.09f}, ember ? f.light : f.seam);
    for (float side : {-1.f, 1.f})
        for (int i = -2; i <= 2; ++i) {
            const float w = .72f - std::abs(i) * .22f;
            plate({0, 1.68f + i * .15f, side * .56f}, {w, .15f, .15f}, f.seam);
            if (std::abs(i) < 2)
                plate({0, 1.68f + i * .15f, side * .65f}, {w - .28f, .15f, .05f}, f.light);
        }
}
} // namespace

void drawTitan(const Json& state, Vec3 origin) {
    const bool crystal = state["id"] == "crystal", ember = state["id"] == "ember";
    const Finish f = crystal ? Finish{hexColor("#4363a6"), hexColor("#72d5ef"), hexColor("#20234d"), hexColor("#ceffff")}
                   : ember ? Finish{hexColor("#552e39"), hexColor("#ce5639"), hexColor("#231824"), hexColor("#ffbb36")}
                           : Finish{hexColor("#897664"), hexColor("#d4af71"), hexColor("#352f33"), hexColor("#81ffcf")};
    const Color stone = hexColor(state["color"].asString());
    glPushMatrix();
    glTranslatef(origin.x, origin.y, origin.z);
    glScalef(BossScale, BossScale, BossScale);
    glBegin(GL_QUADS);
    for (const auto& part : bossParts()) {
        const auto size = part.high - part.low;
        const auto centre = (part.low + part.high) * .5f;
        plate(centre, size, stone);
    }
    glEnd();
    glDisable(GL_TEXTURE_2D);
    glBegin(GL_QUADS);
    dais(f);
    armor(f, crystal, ember);
    mask(f, crystal, ember);
    glEnd();
    glPopMatrix();
}
} // namespace prison
