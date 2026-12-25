#pragma once
#include "prison/render.hpp"

namespace prison::chrome {
inline constexpr Color ink{.038f, .043f, .058f, 1};
inline constexpr Color steel{.84f, .90f, .98f, 1};
inline constexpr Color amber{.97f, .76f, .38f, 1};

inline Color mix(Color a, Color b, float t) {
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a};
}

// Cut the four corners without overlapping translucent pixels.
inline void cut(Renderer& d, Rect r, Color color, float notch = 2) {
    d.rect({r.x + notch, r.y, r.w - 2 * notch, notch}, color);
    d.rect({r.x, r.y + notch, r.w, r.h - 2 * notch}, color);
    d.rect({r.x + notch, r.y + r.h - notch, r.w - 2 * notch, notch}, color);
}

inline void stud(Renderer& d, float x, float y, Color metal) {
    cut(d, {x, y, 6, 6}, ink, 1);
    d.rect({x + 1, y + 1, 4, 3}, metal);
    d.rect({x + 1, y + 1, 3, 1}, mix(metal, steel, .65f));
}

inline void well(Renderer& d, Rect box, Color fill, Color edge) {
    if (d.retro()) {
        d.rect(box, fill);
        d.border(box, edge);
        return;
    }
    cut(d, box, edge);
    cut(d, {box.x + 1, box.y + 1, box.w - 2, box.h - 3}, ink, 1);
    d.rect({box.x + 3, box.y + 4, box.w - 5, box.h - 7}, fill);
    d.rect({box.x + 3, box.y + 4, box.w - 5, 2}, mix(fill, ink, .46f));
}

inline void plate(Renderer& d, Rect box, Color fill, Color edge, bool hover = false,
                  bool pressed = false, bool enabled = true) {
    if (d.retro()) {
        d.rect(box, fill);
        d.border(box, hover ? steel : edge);
        return;
    }
    if (!enabled) {
        well(d, box, mix(fill, ink, .35f), mix(edge, ink, .62f));
        return;
    }
    const auto rim = hover ? amber : mix(edge, steel, .23f);
    const auto face = mix(fill, edge, hover ? .54f : .23f);
    const auto light = mix(face, hover ? amber : steel, pressed ? .12f : .30f);
    const auto shade = mix(face, ink, .50f);
    const float x = box.x + 2, y = box.y + (pressed ? 5 : 2);
    const float w = box.w - 4, h = box.h - 7;
    cut(d, box, ink, 4);
    cut(d, {x, y, w, h + (pressed ? 0 : 3)}, shade);
    cut(d, {x, y, w, h}, rim);
    d.rect({x + 2, y + 2, w - 4, h - 4}, face);
    d.rect({x + 2, y + 2, w - 4, 2}, pressed ? shade : light);
    d.rect({x + 2, y + 4, 2, h - 6}, pressed ? shade : light);
    d.rect({x + 4, y + h - 4, w - 6, 2}, shade);
    d.rect({x + w - 4, y + 4, 2, h - 8}, shade);
    if (hover) {
        d.rect({x, y + 5, 3, h - 10}, amber);
        d.rect({x + w - 3, y + 5, 3, h - 10}, amber);
    }
}

inline void lever(Renderer& d, Rect box, bool on, bool enabled, Color edge) {
    const float x = box.x + box.w - 53, y = box.y + (box.h - 20) / 2 - 1;
    const Color mint{.48f, 1.f, .68f, 1};
    const Color label = enabled ? (on ? mint : steel) : edge;
    const std::string state = on ? "On" : "Off";
    d.text(x - 11 - d.textWidth(state, 15), y, state, label, 15);
    cut(d, {x, y, 42, 20}, ink);
    cut(d, {x + 2, y + 2, 38, 16}, on ? Color{.09f, .56f, .33f, 1} : mix(ink, edge, .5f), 1);
    const float thumb = x + (on ? 23 : 3);
    cut(d, {thumb, y + 3, 16, 14}, enabled ? steel : edge, 1);
    d.rect({thumb + 1, y + 15, 14, 2}, edge);
    if (on) {
        for (int i = 0; i < 3; ++i)
            d.rect({x + 5 + i * 2, y + 8 + i * 2, 3, 3}, mint);
        for (int i = 1; i <= 4; ++i)
            d.rect({x + 9 + i * 2, y + 12 - i * 2, 3, 3}, mint);
    }
}

// Recess the active choice and give it a brass rail with two retaining clips.
inline void selectedTab(Renderer& draw, Rect box, Color accent) {
    draw.rect({box.x + 3, box.y + 3, box.w - 6, box.h - 6},
              {accent.r, accent.g, accent.b, .14f});
    draw.rect({box.x + 4, box.y + box.h - 5, box.w - 8, 3}, accent);
    for (float x : {box.x + 2, box.x + box.w - 5})
        draw.rect({x, box.y + 5, 3, box.h - 10}, accent);
}

} // namespace prison::chrome
