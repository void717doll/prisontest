#include "prison/minecart.hpp"
#include <SDL_opengl.h>

namespace prison {
namespace {
constexpr Color coal{.13f, .15f, .19f}, iron{.31f, .37f, .43f}, steel{.62f, .69f, .73f};
constexpr Color paint{.86f, .25f, .16f}, brass{.98f, .67f, .26f};
constexpr float degrees = 180.f / 3.14159265f;

void block(Vec3 center, Vec3 half, Color tint) {
    const float c[] = {center.x, center.y, center.z};
    const float h[] = {half.x, half.y, half.z};
    for (int axis = 0; axis < 3; ++axis) {
        const int u = (axis + 1) % 3, v = (axis + 2) % 3;
        for (int side : {-1, 1}) {
            const float shade = axis == 1 ? (side > 0 ? 1.f : .42f) : axis == 0 ? .76f : .91f;
            glColor3f(tint.r * shade, tint.g * shade, tint.b * shade);
            for (int i = 0; i < 4; ++i) {
                float p[3];
                p[axis] = c[axis] + side * h[axis];
                p[u] = c[u] + ((i == 1 || i == 2) ? h[u] : -h[u]);
                p[v] = c[v] + (i >= 2 ? h[v] : -h[v]);
                glVertex3fv(p);
            }
        }
    }
}

// The bin flares above a narrow footwell.
void rim(float y, float height, float length, float width, Color tint) {
    constexpr float wall = .09f;
    for (int side : {-1, 1}) {
        block({0, y + height / 2, side * (width - wall / 2)}, {length, height / 2, wall / 2}, tint);
        block({side * (length - wall / 2), y + height / 2, 0}, {wall / 2, height / 2, width - wall}, tint);
    }
}

void body() {
    glBegin(GL_QUADS);
    block({0, .36f, 0}, {.83f, .11f, .48f}, coal);
    block({0, .49f, 0}, {.89f, .04f, .62f}, iron);
    rim(.53f, .16f, .89f, .62f, iron);
    rim(.69f, .16f, .93f, .66f, paint);
    rim(.85f, .18f, .96f, .69f, iron);
    rim(1.03f, .05f, .99f, .73f, coal);
    rim(1.08f, .07f, 1.f, .74f, steel);
    for (int side : {-1, 1}) {
        for (float x : {-.76f, .76f}) {
            block({x, .82f, side * .68f}, {.055f, .25f, .07f}, coal);
            for (float y : {.65f, .97f})
                block({x, y, side * .76f}, {.032f, .032f, .02f}, brass);
        }
        block({side * .93f, .39f, 0}, {.1f, .075f, .36f}, coal);
        block({side * 1.04f, .39f, 0}, {.025f, .055f, .32f}, steel);
    }
    block({.96f, .81f, 0}, {.055f, .185f, .18f}, coal);
    block({1.02f, .81f, 0}, {.025f, .14f, .14f}, brass);
    block({1.05f, .81f, 0}, {.025f, .10f, .10f}, {1.f, .97f, .78f});
    glEnd();
}

void wheel(float x, int side, float travel) {
    constexpr float radius = .22f;
    glPushMatrix();
    glTranslatef(x, radius, side * .58f);
    glRotatef(-travel / radius * degrees, 0, 0, 1);
    glBegin(GL_QUADS);
    // Stepped treads and raised cross spokes turn as a single piece around the axle.
    block({}, {radius, .075f, .09f}, coal);
    block({}, {.16f, .16f, .095f}, coal);
    block({}, {.075f, radius, .09f}, coal);
    block({0, 0, side * .11f}, {.185f, .035f, .015f}, steel);
    block({0, 0, side * .112f}, {.035f, .185f, .015f}, steel);
    block({0, 0, side * .136f}, {.075f, .075f, .025f}, iron);
    block({0, 0, side * .17f}, {.045f, .045f, .015f}, brass);
    glEnd();
    glPopMatrix();
}
} // namespace

void drawMinecart(Vec3 center, float yaw, float travel) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_TEXTURE_2D);
    glPushMatrix();
    glTranslatef(center.x, center.y, center.z);
    glRotatef(yaw * degrees, 0, 1, 0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glBegin(GL_QUADS);
    glColor4f(.04f, .035f, .06f, .35f);
    glVertex3f(-1.f, .005f, -.75f);
    glVertex3f(1.f, .005f, -.75f);
    glVertex3f(1.f, .005f, .75f);
    glVertex3f(-1.f, .005f, .75f);
    glEnd();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    body();
    for (float x : {-.61f, .61f})
        for (int side : {-1, 1})
            wheel(x, side, travel);
    glPopMatrix();
    glPopAttrib();
}
} // namespace prison
