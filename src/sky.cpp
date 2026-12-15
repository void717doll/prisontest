#include "prison/render.hpp"
#include <SDL_opengl.h>
#include <map>

namespace prison {
namespace {
struct Sky {
    Color horizon, dusk, zenith;
    Sky(const char* a, const char* b, const char* c) : horizon(hexColor(a)), dusk(hexColor(b)), zenith(hexColor(c)) {}
};

const Sky& palette(const std::string& theme) {
    static const std::map<std::string, Sky> skies = {
        {"classic", {"#dea481", "#556690", "#111b3e"}},
        {"sakura", {"#ffbdad", "#a56891", "#382d61"}},
        {"coral", {"#ffab86", "#537d9d", "#123355"}},
        {"crystal", {"#a1ebf4", "#676ac1", "#211959"}},
        {"frost", {"#c2d9ec", "#428e9c", "#15284c"}},
        {"mushroom", {"#ffad85", "#864576", "#221839"}},
        {"bamboo", {"#f0c88e", "#549781", "#12384a"}},
        {"desert", {"#ffd27c", "#b2645d", "#422c55"}},
        {"volcanic", {"#ff7339", "#823548", "#200f29"}},
        {"willow", {"#dbc195", "#537373", "#18283a"}},
        {"cursed", {"#b56fce", "#562c70", "#160e2b"}},
        {"golden", {"#ffe69f", "#bb815d", "#3a2942"}},
        {"birch", {"#fdd1a1", "#738fa7", "#253b62"}},
        {"jungle", {"#ffbe72", "#387672", "#102e3e"}},
        {"redwood", {"#e89b76", "#835469", "#232341"}},
        {"baobab", {"#ffbf64", "#b25255", "#482643"}},
        {"emerald", {"#a1f1bc", "#23837e", "#082037"}},
    };
    const auto it = skies.find(theme);
    return it == skies.end() ? skies.at("classic") : it->second;
}

constexpr float turn = 6.2831853f;

void horizon(const Sky& sky) {
    // A closed dome follows camera rotation but never moves as the player walks.
    const Color colors[] = {sky.horizon, sky.horizon, sky.dusk, sky.zenith, sky.zenith};
    const float angles[] = {-1.571f, .035f, .36f, 1.05f, 1.571f};
    for (int ring = 0; ring < 4; ++ring) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 48; ++i) {
            const float az = i * turn / 48;
            for (int k : {ring, ring + 1}) {
                const auto c = colors[k];
                glColor3f(c.r, c.g, c.b);
                const float radius = 100 * std::cos(angles[k]);
                glVertex3f(radius * std::cos(az), 100 * std::sin(angles[k]), radius * std::sin(az));
            }
        }
        glEnd();
    }
}

void stars(float time) {
    for (int size : {1, 2, 3}) {
        glPointSize(float(size));
        glBegin(GL_POINTS);
        const int count = 1152 / (size * size * size);
        for (int i = 0; i < count; ++i) {
            const float y = .12f + .88f * (i + .5f) / count;
            const float radius = std::sqrt(1 - y * y), a = 2.399963f * i + size;
            const float glow = .49f + .2f * std::sin(time * 1.2f + a) + .08f * size;
            glColor4f(.96f, .96f, 1, glow * std::min(1.f, (y - .12f) * 4));
            glVertex3f(radius * std::sin(a), y, radius * std::cos(a));
        }
        glEnd();
    }
}

void clouds(const Sky& sky, float time) {
    glBegin(GL_QUADS);
    for (int i = 0; i < 24; ++i) {
        const float a = i * 2.399963f + time * (.0025f + .001f * (i % 3));
        const float x = std::sin(a), z = std::cos(a);
        const float height = .14f + (i * 17 % 31) * .023f;
        const float width = .018f + (i % 4) * .005f;
        auto strip = [&](int left, int right, int row, Color c, float alpha) {
            glColor4f(c.r, c.g, c.b, alpha);
            for (int n : {left, right}) {
                const float y = height + row * width * .55f;
                const float dy = width * .55f;
                const float u = x + z * n * width, v = z - x * n * width;
                glVertex3f(u, n == left ? y : y + dy, v);
                glVertex3f(u, n == left ? y + dy : y, v);
            }
        };
        const int shift = i % 5 - 2;
        const Color shadow{sky.dusk.r * .63f + sky.zenith.r * .37f,
                           sky.dusk.g * .63f + sky.zenith.g * .37f,
                           sky.dusk.b * .63f + sky.zenith.b * .37f};
        strip(-7, 8, 0, shadow, .87f);
        strip(-6, 7, 1, shadow, .93f);
        strip(-5, 6, 2, sky.dusk, .94f);
        strip(-4 + shift, 4 + shift, 3, sky.dusk, .94f);
        strip(-3 + shift, 3 + shift, 4, sky.dusk, .94f);
        if (i % 3) {
            strip(-2 + shift, 2 + shift, 5, sky.dusk, .94f);
            strip(-1 + shift, 2 + shift, 6, sky.horizon, .32f);
        }
        strip(-6, -3, 3, sky.horizon, .22f);
        strip(-7, 8, 0, sky.horizon, .23f);
        if (i % 2)
            strip(9, 12, 0, shadow, .64f);
    }
    glEnd();
}
} // namespace

void drawSky(const std::string& theme, float seconds) {
    const auto& sky = palette(theme);
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POINT_BIT | GL_COLOR_BUFFER_BIT | GL_LIGHTING_BIT);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_SMOOTH);
    horizon(sky);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    stars(seconds);
    clouds(sky, seconds);
    glPopAttrib();
}
} // namespace prison
