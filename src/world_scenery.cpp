#include "prison/world.hpp"
#include "world_internal.hpp"

namespace prison {
using namespace world_detail;

namespace {
template <class Add>
void furnishRoom(const Add& box, bool workshop) {
    // leave a clear aisle from the doorway to the back wall.
    for (float x : {-3.7f, 3.7f}) {
        for (float dx : {-1.f, 1.f})
            box(x + dx - .16f, 1.5f, -22, x + dx + .16f, 2.4f, -21, TerrainTimberTile);
        box(x - 1.5f, 2.4f, -22.25f, x + 1.5f, 2.62f, -20.75f, TerrainTimberTile);
        box(x - .2f, 2.62f, -21.7f, x + .2f, 3.15f, -21.3f, TerrainLampTile);
        for (float z : {-23.f, -20.f}) {
            box(x - 1.2f, 1.5f, z - .24f, x + 1.2f, 1.9f, z + .24f, TerrainTimberTile);
            box(x - 1.3f, 1.9f, z - .35f, x + 1.3f, 2.05f, z + .35f,
                workshop ? TerrainTealTile : TerrainClayTile);
        }
    }
    for (float y : {1.5f, 2.8f, 4.08f}) {
        box(-5.8f, y, -25, 5.8f, y + .2f, -24, TerrainTimberTile);
        for (int i = workshop ? -4 : -1; i <= (workshop ? 1 : 4); ++i) {
            const float x = i * 1.2f;
            const int tile = workshop ? (i % 2 ? TerrainCopperTile : TerrainRankOre)
                                      : (i % 2 ? TerrainTealTile : TerrainClayTile);
            box(x - .42f, y + .2f, -24.9f, x + .42f, y + (i % 3 ? .95f : .65f), -24.2f, tile);
        }
    }
}

template <class Add>
void fountain(const Add& add, float x, float z) {
    auto tier = [&](float radius, float y, float top, int tile) {
        add({x - radius, y, z - radius}, {x + radius, top, z + radius}, tile);
    };
    tier(2.8f, 1.5f, 1.8f, TerrainSandstoneTile);
    tier(2.5f, 1.8f, 2.08f, TerrainWaterTile);
    tier(.7f, 1.8f, 3.35f, TerrainPlasterTile);
    tier(1.4f, 3.35f, 3.6f, TerrainCopperTile);
    tier(1.3f, 3.6f, 3.83f, TerrainWaterTile);
    tier(.4f, 3.83f, 4.95f, TerrainWaterTile);
    tier(.25f, 4.95f, 5.42f, TerrainWaterTile);
    for (float side : {-1.f, 1.f}) {
        const float rim = side * 2.6f, fall = side * 1.42f;
        add({x + rim - .16f, 1.8f, z - 2.8f}, {x + rim + .16f, 2.22f, z + 2.8f}, TerrainPlasterTile);
        add({x - 2.44f, 1.8f, z + rim - .16f}, {x + 2.44f, 2.22f, z + rim + .16f}, TerrainPlasterTile);
        add({x + fall - .16f, 2.08f, z - .42f}, {x + fall + .16f, 3.83f, z + .42f}, TerrainWaterTile);
        add({x - .42f, 2.08f, z + fall - .16f}, {x + .42f, 3.83f, z + fall + .16f}, TerrainWaterTile);
        for (float dx : {-2.6f, 2.6f})
            add({x + dx - .25f, 2.22f, z + rim - .25f}, {x + dx + .25f, 2.65f, z + rim + .25f}, TerrainLampTile);
    }
}

template <class Add>
void lodge(const Add& box) {
    box(-7, 1.5f, -26, 7, 8, -25, TerrainTimberTile);
    for (float side : {-1.f, 1.f}) {
        const float wall = side * 6.5f;
        box(wall - .5f, 1.5f, -25, wall + .5f, 8, -17, TerrainPlasterTile);
        for (float z : {-25.f, -21.f, -17.f})
            box(wall - .7f, 1.5f, z - .3f, wall + .7f, 8, z + .3f, TerrainTimberTile);
        const float bay = side * 4;
        box(bay - 2, 1.5f, -18, bay + 2, 2.6f, -17, TerrainMasonryTile);
        box(bay - 2, 2.6f, -18, bay + 2, 6, -17, TerrainPlasterTile);
        box(bay - 1.4f, 3, -17, bay + 1.4f, 5.2f, -16.7f, TerrainLampTile);
        box(bay - 1.6f, 4, -16.7f, bay + 1.6f, 4.2f, -16.5f, TerrainTimberTile);
        for (float dx : {-1.4f, 0.f, 1.4f})
            box(bay + dx - .1f, 3, -16.7f, bay + dx + .1f, 5.2f, -16.5f, TerrainTimberTile);
        box(bay - 1.7f, 2.7f, -17, bay + 1.7f, 3, -16, TerrainClayTile);
        for (float x : {side * 2, wall}) {
            box(x - .25f, 1.5f, -14.4f, x + .25f, 5.6f, -13.9f, TerrainTreeTile);
            box(x - .45f, 1.5f, -14.6f, x + .45f, 2.4f, -13.7f, TerrainMasonryTile);
            box(x - .32f, 4, -14, x + .32f, 4.7f, -13.4f, TerrainLampTile);
        }
        box(bay - 2.45f, 2.55f, -14.3f, bay + 2.45f, 2.8f, -14, TerrainTimberTile);
    }
    box(-7, 5.4f, -18, 7, 8, -17, TerrainTimberTile);
    for (int i = 0; i < 4; ++i)
        box(-7.6f, 5.25f + i * .42f, -14.f - i, 7.6f, 5.7f + i * .42f, -13.f - i, TerrainClayTile);
    box(-7, 7.5f, -26, 7, 8, -17, TerrainTimberTile);
    for (int i = 0; i < 8; ++i) {
        const float y = 8 + .9f * i, span = 8.f - i;
        box(.5f - span, y, -26, span - .5f, y + .9f, -17, TerrainPlasterTile);
        for (float side : {-1.f, 1.f}) {
            const float x = side * (span - .5f);
            box(x - .5f, y, -27, x + .5f, y + .94f, -16, TerrainClayTile);
            box(x - .5f, y, -16, x + .5f, y + .94f, -15.6f, TerrainTimberTile);
        }
    }
    box(-.6f, 15.2f, -27, .6f, 15.55f, -15.6f, TerrainCopperTile);
    box(-6, 7.9f, -17, 6, 8.4f, -16.4f, TerrainTimberTile);
    box(-.24f, 8, -17, .24f, 14.8f, -16.45f, TerrainTimberTile);
    for (float x : {-1.75f, 1.75f}) {
        box(x - .75f, 9, -17, x + .75f, 11, -16.6f, TerrainLampTile);
        box(x - .12f, 9, -16.6f, x + .12f, 11, -16.35f, TerrainTimberTile);
        box(x - 1, 8.8f, -17, x + 1, 9, -16, TerrainCopperTile);
    }
    box(-5, 6, -25, -3.5f, 15, -23, TerrainMasonryTile);
    box(-5.25f, 15, -25.25f, -3.25f, 15.5f, -22.75f, TerrainTrimTile);
    box(-5.6f, 1.5f, -25, -2.4f, 7.5f, -23.9f, TerrainMasonryTile);
    box(-5, 1.5f, -24, -3, 3, -23.8f, TerrainLampTile);
    box(-5.75f, 3, -24, -2.25f, 3.4f, -23.6f, TerrainTimberTile);
}

template <class Add>
void workshop(const Add& box) {
    box(-7, 1.5f, -26, 7, 8, -25, TerrainMasonryTile);
    for (float side : {-1.f, 1.f}) {
        const float wall = side * 6.5f;
        box(wall - .5f, 1.5f, -25, wall + .5f, 3, -17, TerrainMasonryTile);
        for (float z : {-25.f, -21.f, -17.f}) {
            box(wall - .42f, 3, z - .42f, wall + .42f, 8, z + .42f, TerrainMetalTile);
            box(wall - .55f, 6.7f, z - .55f, wall + .55f, 7.2f, z + .55f, TerrainCopperTile);
        }
        const float x = 4.3f * side;
        box(x - 2.65f, 5.7f, -17.4f, x + 2.65f, 7.7f, -16.6f, TerrainTimberTile);
        for (int i = 0; i < 3; ++i)
            box(x - 2.7f, 5.7f + i * .45f, -15.5f - i, x + 2.7f, 6.2f + i * .45f, -14.5f - i,
                TerrainTealTile);
        box(x - 2, 1.5f, -18, x + 2, 2.45f, -17, TerrainTimberTile);
        box(x - 2.2f, 2.45f, -18.2f, x + 2.2f, 2.7f, -16.8f, TerrainCopperTile);
        box(x - .42f, 2.7f, -18, x + .42f, 3.54f, -17.16f, TerrainRankOre);
    }
    box(-7.5f, 7.5f, -26, 7.5f, 8, -16, TerrainMetalTile);
    box(-7.6f, 8, -26.5f, 7.6f, 8.375f, -15.75f, TerrainTimberTile);
    box(-1.65f, 5, -17.4f, 1.65f, 7.5f, -16.6f, TerrainTealTile);
    box(-.8f, 5.2f, -16.6f, .8f, 7.3f, -16.3f, TerrainBannerTile);
    // the furnace flues and loading crane frame the rooftop finish.
    for (float x : {3.f, 5.f}) {
        const float height = 10 + x;
        box(x - .75f, 1.5f, -25, x + .75f, height, -23.5f, TerrainClayTile);
        for (float y : {9.f, height - 1})
            box(x - .9f, y, -25.15f, x + .9f, y + .55f, -23.35f, TerrainMetalTile);
    }
    box(2, 1.5f, -24, 6, 4.5f, -23.5f, TerrainMetalTile);
    box(2.5f, 2, -23.5f, 5.5f, 3.25f, -23.3f, TerrainLampTile);
    box(-6, 8.375f, -21, -5, 15, -20, TerrainTimberTile);
    box(-11, 13.4f, -21, -3, 14, -20, TerrainCopperTile);
    box(-4, 12, -21.4f, -3, 13.4f, -19.6f, TerrainMetalTile);
    box(-10.2f, 8, -20.6f, -10, 13.4f, -20.4f, TerrainMetalTile);
    box(-11, 6, -21.5f, -9, 8, -19.5f, TerrainTimberTile);
    box(-11.1f, 7, -21.6f, -8.9f, 7.3f, -19.4f, TerrainMetalTile);
}

template <class Add>
void rooftopRun(const Add& add) {
    // broken trestle across the millpond, then a turn onto the workshop scaffolding.
    float top = 1.5f;
    int index = 0;
    for (auto [x, z] : {std::pair{17, 4}, {19, 2}, {21, 0}, {21, -3}, {19, -5},
                        {17, -7}, {18, -10}, {21, -10}, {24, -10}, {26, -13}}) {
        top += .625f;
        ++index;
        const bool landing = index == 4 || index == 7;
        const float w = landing ? 1.25f : index % 2 ? .85f : 1.f;
        const float d = landing ? 1.15f : .85f;
        if (index <= 3) {
            add({x - w, 1.5f, z - d}, {x + w, top - .3f, z + d}, TerrainTreeTile);
        } else {
            for (float side : {-1.f, 1.f}) {
                const float post = x + side * (w - .2f);
                add({post - .18f, 1.5f, z - .22f}, {post + .18f, top - .3f, z + .22f}, TerrainTimberTile);
            }
            add({x - w, top - .65f, z - .25f}, {x + w, top - .3f, z + .25f}, TerrainCopperTile);
        }
        add({x - w, top - .3f, z - d}, {x + w, top, z + d}, landing ? TerrainTealTile : TerrainTimberTile);
        add({x - .3f, top - .3f, z + d}, {x + .3f, top, z + d + .08f}, TerrainLampTile);
    }
    for (float x : {24.f, 28.f}) {
        add({x - .3f, 8.375f, -22}, {x + .3f, 12, -21}, TerrainTimberTile);
        add({x - .5f, 12, -22}, {x + .5f, 13, -21}, TerrainLampTile);
    }
    add({23, 13, -22.5f}, {29, 13.5f, -20.5f}, TerrainTrimTile);
    add({25, 11, -22}, {27, 13, -21}, TerrainBannerTile);
}

template <class Add>
void clockTower(const Add& add) {
    add({-4, 1.5f, -39}, {4, 16, -33}, TerrainMasonryTile);
    for (float side : {-1.f, 1.f}) {
        const float x = side * 3.5f;
        add({x - .5f, 1.5f, -33}, {x + .5f, 16, -32}, TerrainTimberTile);
        add({x - .7f, 3, -32}, {x + .7f, 8, -31.9f}, TerrainBannerTile);
    }
    add({-2, 1.5f, -33}, {2, 6, -32.8f}, TerrainTimberTile);
    for (int i = -3; i <= 3; ++i)
        add({i * .6f - .1f, 1.5f, -32.8f}, {i * .6f + .1f, 6, -32.6f}, TerrainMetalTile);
    add({-2.3f, 6, -33}, {2.3f, 6.5f, -32}, TerrainTrimTile);
    add({-4.5f, 8, -39}, {4.5f, 9, -31.5f}, TerrainTrimTile);
    add({-2, 9.5f, -33}, {2, 15.5f, -32.5f}, TerrainLampTile);
    add({-3, 10.5f, -33}, {3, 14.5f, -32.4f}, TerrainLampTile);
    add({-.25f, 12.25f, -32.4f}, {.25f, 15, -32}, TerrainMetalTile);
    add({.25f, 12.25f, -32.4f}, {2, 12.75f, -32}, TerrainMetalTile);
    for (int i = 0; i < 5; ++i)
        add({-5.f + i, 16.f + i, -41.f + i}, {5.f - i, 17.f + i, -31.f - i}, TerrainMetalTile);
}

template <class Add>
void gantry(const Add& add, float minX, float maxX, float minZ, float maxZ, float centre) {
    // Keep the corners of the walkway clear.
    auto support = [&](float x, float z) {
        add({x - .4f, 2, z - .4f}, {x + .4f, 5.5f, z + .4f}, TerrainTimberTile);
        add({x - .5f, 1.5f, z - .5f}, {x + .5f, 2, z + .5f}, TerrainMetalTile);
    };
    const float beamLeft = minX - 1.4f, beamRight = maxX + 1.4f, beamBack = minZ - 1.4f;
    const float beamLength = maxZ + 1.4f - beamBack;
    const int supports = std::max(2, int(std::ceil(beamLength / 9)));
    for (float x : {beamLeft, beamRight}) {
        for (int i = 0; i <= supports; ++i)
            support(x, beamBack + beamLength * i / supports);
        add({x - .4f, 5.5f, beamBack + .4f}, {x + .4f, 6, maxZ + 1.8f}, TerrainTimberTile);
    }
    add({beamLeft - .4f, 5.5f, beamBack - .4f}, {beamRight + .4f, 6, beamBack + .4f}, TerrainTimberTile);
    const int backSupports = std::max(2, int(std::ceil((beamRight - beamLeft) / 9)));
    for (int i = 1; i < backSupports; ++i)
        support(beamLeft + (beamRight - beamLeft) * i / backSupports, beamBack);
    for (float x : {centre - 4, centre + 4}) {
        add({x - .5f, 1.5f, maxZ + 3}, {x + .5f, 6, maxZ + 4}, TerrainTimberTile);
        add({x - .55f, 1.5f, maxZ + 2.95f}, {x + .55f, 2, maxZ + 4.05f}, TerrainMetalTile);
        add({x - .5f, 3.6f, maxZ + 4}, {x + .5f, 5.2f, maxZ + 4.08f}, TerrainBannerTile);
        add({x - .5f, 5.2f, maxZ + 4}, {x + .5f, 5.6f, maxZ + 4.2f}, TerrainLampTile);
    }
    add({centre - 5, 6, maxZ + 3}, {centre + 5, 6.75f, maxZ + 4}, TerrainTimberTile);
}

template <class Add>
void crate(const Add& add, float x, float z) {
    add({x - 1, 1.5f, z - .75f}, {x + 1, 2.9f, z + .75f}, TerrainTimberTile);
    for (float band : {x - .75f, x + .75f})
        add({band - .1f, 1.5f, z - .8f}, {band + .1f, 2.95f, z + .8f}, TerrainMetalTile);
    add({x - .2f, 2.45f, z - .81f}, {x + .2f, 2.9f, z - .75f}, TerrainMetalTile);
}

template <class Add>
void oreDepot(const Add& add, float centre, float platform) {
    // An open-sided ore depot behind the platform, with a stepped metal roof.
    const float depot = centre - 8;
    for (float x : {depot - 3, depot + 3})
        for (float z : {platform - 1, platform + 1})
            add({x - .2f, 1.5f, z - .2f}, {x + .2f, 4.8f, z + .2f}, TerrainTimberTile);
    add({depot - 2.8f, 1.5f, platform + .85f}, {depot + 2.8f, 3, platform + 1.15f}, TerrainMasonryTile);
    add({depot - 3.5f, 4.8f, platform - 1.35f}, {depot + 3.5f, 5.15f, platform + 1.35f}, TerrainTrimTile);
    add({depot - 3.25f, 5.15f, platform - .85f}, {depot + 3.25f, 5.55f, platform + .85f}, TerrainMetalTile);
    add({depot - 3, 5.55f, platform - .35f}, {depot + 3, 5.85f, platform + .35f}, TerrainTrimTile);
    for (float x : {depot - 2, depot + 2})
        add({x - .5f, 3.8f, platform - 1}, {x + .5f, 4.8f, platform}, TerrainLampTile);

    crate(add, depot - 1.5f, platform);
    crate(add, centre + 7, platform);
    crate(add, centre + 9.2f, platform + .35f);
    add({depot + .5f, 1.5f, platform - .5f}, {depot + 2.5f, 2.45f, platform + .5f}, TerrainTrimTile);
    add({depot + .5f, 2.45f, platform - .5f}, {depot + 1.5f, 3.45f, platform + .5f}, TerrainRankStone);
    add({depot + 1.5f, 2.45f, platform - .5f}, {depot + 2.5f, 3.45f, platform + .5f}, TerrainRankOre);
}

template <class Add>
void oreSiding(const Add& add, float left, float right, float z) {
    constexpr int sleepers = 8;
    for (int i = 0; i < sleepers; ++i) {
        const float x = left + .2f + (right - left - .4f) * i / (sleepers - 1);
        add({x - .2f, 1.5f, z - 1.2f}, {x + .2f, 1.65f, z + 1.2f}, TerrainTimberTile);
    }
    for (float rail : {z - .8f, z + .8f})
        add({left, 1.65f, rail - .08f}, {right, 1.85f, rail + .08f}, TerrainMetalTile);

    // A timber crossbeam and two inward-facing steel buffers at each end.
    for (float end : {left + .2f, right - .2f}) {
        const float pad = end < (left + right) * .5f ? end + .3f : end - .3f;
        add({end - .2f, 2.25f, z - 1.15f}, {end + .2f, 2.7f, z + 1.15f}, TerrainTimberTile);
        for (float rail : {z - .8f, z + .8f}) {
            add({end - .15f, 1.85f, rail - .17f}, {end + .15f, 2.25f, rail + .17f}, TerrainMetalTile);
            add({pad - .1f, 2.28f, rail - .2f}, {pad + .1f, 2.67f, rail + .2f}, TerrainMetalTile);
        }
    }

    const float x = left + 4;
    for (float axle : {x - .85f, x + .85f})
        for (float rail : {z - .8f, z + .8f}) {
            add({axle - .3f, 1.85f, rail - .2f}, {axle + .3f, 2.45f, rail + .2f}, TerrainMetalTile);
            add({axle - .12f, 2.03f, rail - .25f}, {axle + .12f, 2.27f, rail + .25f}, TerrainTrimTile);
        }
    add({x - 1.25f, 2.45f, z - .9f}, {x + 1.25f, 3.1f, z + .9f}, TerrainMetalTile);
    add({x - 1.4f, 3.1f, z - 1}, {x + 1.4f, 3.25f, z + 1}, TerrainTrimTile);
    add({x - 1.1f, 3.25f, z - .7f}, {x + 1.1f, 3.55f, z + .7f}, TerrainRankOre);
    add({x - .6f, 3.55f, z - .4f}, {x + .3f, 4, z + .5f}, TerrainRankOre);
}

template <class Add>
void hoist(const Add& add, float tower, float bucket, float boom) {
    // The hoist stands across the pit from the depot.
    for (float x : {tower - 1.5f, tower + 1.5f})
        for (float z : {boom - 1.5f, boom + 1.5f}) {
            add({x - .6f, .5f, z - .6f}, {x + .6f, 2.5f, z + .6f}, TerrainMasonryTile);
            add({x - .4f, 2.5f, z - .4f}, {x + .4f, 13, z + .4f}, TerrainTimberTile);
        }
    for (float y : {5.f, 9.f, 12.5f})
        add({tower - 2, y, boom - 2}, {tower + 2, y + .5f, boom + 2}, TerrainTrimTile);
    add({tower - 4, 13, boom - .75f}, {tower + 9, 14, boom + .75f}, TerrainTimberTile);
    add({tower - 4, 11, boom - 1}, {tower - 2, 13, boom + 1}, TerrainMasonryTile);
    add({tower - 2, 14, boom - 1}, {tower + 2, 14.5f, boom + 1}, TerrainMetalTile);
    add({tower - .5f, 14.5f, boom - .5f}, {tower + .5f, 15.5f, boom + .5f}, TerrainLampTile);
    for (float x : {bucket - 1, bucket + 1})
        add({x - .1f, 8, boom - .1f}, {x + .1f, 13, boom + .1f}, TerrainMetalTile);
    add({bucket - 1.5f, 7, boom - 1}, {bucket + 1.5f, 8, boom + 1}, TerrainMetalTile);
    add({bucket - 1, 6.5f, boom - .75f}, {bucket + 1, 7, boom + .75f}, TerrainTrimTile);
    add({bucket - .75f, 8, boom - .75f}, {bucket + .75f, 8.75f, boom + .75f}, TerrainRankOre);
}

template <class Add, class Plants>
void lightAndPlantWalkways(const Add& add, Plants& plants, Vec3 low, Vec3 high, Vec3 spawn) {
    const float left = low.x, right = high.x, back = low.z, front = high.z;
    auto lamp = [&](float x, float z) {
        add({x - .5f, 1.5f, z - .5f}, {x + .5f, 2, z + .5f}, TerrainTrimTile);
        add({x - .25f, 2, z - .25f}, {x + .25f, 4, z + .25f}, TerrainMetalTile);
        add({x - .45f, 4, z - .45f}, {x + .45f, 4.8f, z + .45f}, TerrainLampTile);
        add({x - .6f, 4.8f, z - .6f}, {x + .6f, 5, z + .6f}, TerrainMetalTile);
    };
    const int sideBays = std::max(2, int(std::ceil((front - back - 2) / 8)));
    for (int i = 0; i <= sideBays; ++i) {
        const float z = back + 1 + (front - back - 2) * i / sideBays;
        for (float x : {left + .85f, right - .85f}) {
            lamp(x, z);
            if (i % 2 == 0)
                continue;
            const float bed = z - (front - back - 2) / (2 * sideBays);
            const float mid = x < spawn.x ? left + 1.1f : right - 1.1f;
            add({mid - .35f, 1.5f, bed - 1.6f}, {mid + .35f, 2.1f, bed + 1.6f}, TerrainTrimTile);
            add({mid - .3f, 2.1f, bed - 1.55f}, {mid + .3f, 2.3f, bed + 1.55f}, TerrainGrassTile);
            for (int j = 0; j < 5; ++j) {
                const int tile = j % 2 ? TerrainTallGrassTile + j % TerrainTallGrassVariants
                                       : TerrainFlowerTile + (j + i) % TerrainFlowerVariants;
                plants.push_back({{mid, 2.3f, bed - 1.2f + j * .6f}, j % 2 ? .58f : .82f, tile});
            }
        }
    }
    auto planter = [&](float x, float z, int variant) {
        add({x - 1.4f, 1.5f, z - .5f}, {x + 1.4f, 2, z + .5f}, TerrainTrimTile);
        add({x - 1.35f, 2, z - .45f}, {x + 1.35f, 2.2f, z + .45f}, TerrainGrassTile);
        for (int j = -2; j <= 2; ++j) {
            const int tile = j % 2 ? TerrainTallGrassTile : TerrainFlowerTile + variant % TerrainFlowerVariants;
            plants.push_back({{x + j * .52f, 2.2f, z}, .82f + random(170 + variant * 5 + j) * .4f, tile});
        }
    };
    for (float x : {spawn.x - 4.8f, spawn.x + 4.8f})
        planter(x, spawn.z - .1f, 1);
    // Extend the loading apron beyond the depot on the left and the siding on the right.
    for (int side : {-1, 1}) {
        const float start = side < 0 ? 12.f : 17.f;
        const float span = (side < 0 ? spawn.x - left : right - spawn.x) - start - 2;
        const int bays = int(span / 8);
        for (int i = 0; i < bays; ++i) {
            const float x = spawn.x + side * (start + span * (i + .5f) / bays);
            const float z = spawn.z + 2.5f;
            planter(x + side * 2.1f, spawn.z - 2.7f, i);
            if (i % 2) {
                crate(add, x - 1.1f, z);
                crate(add, x + 1.1f, z + .35f);
                continue;
            }
            // A short loading jib and a hanging lamp over a pallet of fresh ore.
            const float post = x - side * 2;
            add({post - .45f, 1.5f, z - .45f}, {post + .45f, 2, z + .45f}, TerrainTrimTile);
            add({post - .3f, 2, z - .3f}, {post + .3f, 5.3f, z + .3f}, TerrainTimberTile);
            add({x - 2.4f, 5.3f, z - .35f}, {x + 2.4f, 5.8f, z + .35f}, TerrainTimberTile);
            add({x - .08f, 4.6f, z - .08f}, {x + .08f, 5.3f, z + .08f}, TerrainMetalTile);
            add({x - .35f, 4, z - .35f}, {x + .35f, 4.6f, z + .35f}, TerrainLampTile);
            add({x - 1.25f, 1.5f, z - .7f}, {x + 1.25f, 1.8f, z + .7f}, TerrainTimberTile);
            add({x - 1, 1.8f, z - .5f}, {x, 2.8f, z + .5f}, TerrainRankStone);
            add({x, 1.8f, z - .5f}, {x + 1, 2.8f, z + .5f}, TerrainRankOre);
            add({x - .5f, 2.8f, z - .5f}, {x + .5f, 3.8f, z + .5f}, TerrainRankOre);
        }
    }
    const int endBays = std::max(2, int(std::ceil((right - left - 2) / 8)));
    for (int i = 1; i < endBays; ++i) {
        const float x = left + 1 + (right - left - 2) * i / endBays;
        lamp(x, back + .85f);
        lamp(x, front - .85f);
        if (i % 2)
            planter(x - (right - left - 2) / (2 * endBays), back + 1.35f, i);
    }
}

template <class Add>
void timberStacks(const Add& add, float left, float right, float front) {
    for (float x : {left - 5, right + 5}) {
        add({x - 2.4f, .5f, front - 5}, {x + 2.4f, .75f, front - 2}, TerrainTimberTile);
        for (int layer = 0; layer < 2; ++layer)
            for (int row = 0; row < 3 - layer; ++row) {
                const float z = front - 4.7f + row * .9f + layer * .45f;
                const float y = .75f + layer * .8f;
                add({x - 2, y, z}, {x + 2, y + .75f, z + .75f}, TerrainTimberTile);
            }
    }
}
} // namespace

void Mine::buildScenery() {
    plants_.clear();
    const float minX = minimum_.x - .5f, maxX = maximum_.x + .5f, minZ = minimum_.z - .5f,
                maxZ = maximum_.z + .5f;
    const float bottom = minimum_.y - 1.5f, top = maximum_.y + 1.5f;
    const float left = minX - 6, right = maxX + 6, back = minZ - 6, front = spawn_.z + 5.5f;
    const bool shaft = options_["shaft"].isObject();
    shell_ = {{{minX, bottom, minZ}, {maxX, bottom + 1, maxZ}},
              {{minX - 1, bottom, minZ - 1}, {minX, top, maxZ + 1}},
              {{maxX, bottom, minZ - 1}, {maxX + 1, top, maxZ + 1}},
              {{minX, bottom, minZ - 1}, {maxX, top, minZ}},
              {{minX, bottom, maxZ}, {maxX, top, maxZ + 1}}};
    auto add = [&](Vec3 low, Vec3 high, int tile) { shell_.push_back({low, high, tile}); };
    const float border = shaft ? 1.f : .75f;
    walkMinimum_ = {left + border, bottom + 1, back + border};
    walkMaximum_ = {right - border, top + 50, front - border};
    if (options_.get("hub", false).asBool()) {
        walkMinimum_ = {-39.5f, 1.5f, -39.5f};
        walkMaximum_ = {39.5f, 20, 39.5f};
        shell_.clear();
        auto column = [&](float x, float z, float radius, float y, float topY, int tile) {
            add({x - radius, y, z - radius}, {x + radius, topY, z + radius}, tile);
        };
        for (auto p : {Vec3{-12, 0, 10}, {-7, 0, 3}, {0, 0, 0}, {7, 0, 3}, {12, 0, 10}}) {
            column(p.x, p.z, 1.8f, 1.5f, 1.64f, TerrainMasonryTile);
            column(p.x, p.z, 1.5f, 1.64f, 1.79f, TerrainLampTile);
            column(p.x, p.z, 1.6f, 1.79f, 1.95f, TerrainMetalTile);
            column(p.x, p.z, 1.1f, 1.95f, 2, TerrainTrimTile);
        }
        for (float side : {-1.f, 1.f}) {
            // lanterns and benches face the central mosaic.
            for (float z : {8.f, 14.f}) {
                const float x = side * (z == 8 ? 7 : 5);
                column(x, z, .38f, 1.5f, 2.1f, TerrainTrimTile);
                column(x, z, .15f, 2.1f, 3.7f, TerrainTimberTile);
                column(x, z, .34f, 3.7f, 4.38f, TerrainLampTile);
                column(x, z, .46f, 4.38f, 4.54f, TerrainTealTile);
            }
            const float bench = side * 7.5f;
            for (float dx : {-1.f, 1.f})
                column(bench + dx, 14, .21f, 1.5f, 2, TerrainMetalTile);
            add({bench - 1.5f, 2, 13.6f}, {bench + 1.5f, 2.18f, 14.4f}, TerrainTimberTile);
            add({bench - 1.5f, 2.18f, 14.3f}, {bench + 1.5f, 2.8f, 14.5f}, TerrainTimberTile);
            const float rail = -2 + side * 3.85f;
            for (float z : {32.2f, 35.f, 37.8f}) {
                column(rail, z, .18f, 5.8f, 7.25f, TerrainTimberTile);
                column(rail, z, .23f, 7.25f, 7.38f, TerrainCopperTile);
                if (z != 35) {
                    column(rail, z, .28f, 7.38f, 7.94f, TerrainLampTile);
                    column(rail, z, .35f, 7.94f, 8.08f, TerrainTealTile);
                }
            }
            for (float y : {6.38f, 6.96f}) {
                add({rail - .1f, y, 32.2f}, {rail + .1f, y + .16f, 37.8f}, TerrainTimberTile);
                add({-4 + side * 2, y, 37.7f}, {side * 2, y + .16f, 37.9f}, TerrainTimberTile);
            }
            for (float z : {-34.f, -24.f, -14.f, 23.f}) {
                const float x = side * 4 + (z > 17 ? 4 * std::sin((z - 17) * .23f) : 0.f);
                const float base = hubGround(x, z) - 1.5f;
                column(x, z, .62f, base + 1, base + 2.3f, TerrainMasonryTile);
                column(x, z, .23f, base + 2.3f, base + 4.1f, TerrainMetalTile);
                column(x, z, .46f, base + 4.1f, base + 5, TerrainLampTile);
                column(x, z, .55f, base + 5, base + 5.2f, TerrainTrimTile);
            }
            // twin watchtowers frame the entrance to the north garden.
            const float x = side * 6;
            column(x, -7, 2, 1.46f, 3, TerrainMasonryTile);
            column(x, -7, 1.6f, 3, 10, TerrainPlasterTile);
            for (float dx : {-1.5f, 1.5f})
                for (float dz : {-1.5f, 1.5f})
                    column(x + dx, -7 + dz, .24f, 3, 10, TerrainTimberTile);
            add({x - .8f, 4, -5.4f}, {x + .8f, 9, -5.08f}, TerrainBannerTile);
            column(x, -7, 2.1f, 10, 10.7f, TerrainTimberTile);
            column(x, -7, 1.4f, 10.7f, 12.5f, TerrainLampTile);
            for (int i = 0; i < 4; ++i)
                column(x, -7, 2.4f - i * .6f, 12.5f + i * .6f, 13.1f + i * .6f, TerrainTealTile);
        }
        column(-2, 37.8f, .18f, 6, 7.25f, TerrainTimberTile);
        add({-4.4f, 8, -8}, {4.4f, 9, -6}, TerrainTimberTile);
        for (float x : {-3.f, 0.f, 3.f}) {
            column(x, -7, .1f, 7.3f, 8, TerrainMetalTile);
            column(x, -7, .36f, 6.65f, 7.3f, TerrainLampTile);
            column(x, -7, .42f, 6.5f, 6.65f, TerrainCopperTile);
        }
        for (int i = -4; i <= 4; ++i)
            column(float(i), -6.2f, .12f, 9, 10, TerrainTimberTile);
        add({-4.5f, 10, -6.4f}, {4.5f, 10.2f, -6}, TerrainCopperTile);
        fountain(add, -18, 12);
        fountain(add, 18, 12);
        for (float center : {-26.f, 26.f}) {
            auto box = [&](float x, float y, float z, float right, float top, float front, int tile) {
                add({center + x, y, z}, {center + right, top, front}, tile);
            };
            if (center < 0)
                lodge(box);
            else
                workshop(box);
            furnishRoom(box, center > 0);
        }
        rooftopRun(add);
        clockTower(add);
        buildSurroundings(-41, 41, -41, 41);
        return;
    }
    if (shaft) {
        add({left, -.5f, back}, {minX - 1, .5f, front}, TerrainBedrockTile);
        add({maxX + 1, -.5f, back}, {right, .5f, front}, TerrainBedrockTile);
        add({minX - 1, -.5f, back}, {maxX + 1, .5f, minZ - 1}, TerrainBedrockTile);
        add({minX - 1, -.5f, maxZ + 1}, {maxX + 1, .5f, front}, TerrainBedrockTile);
        add({spawn_.x - 2.5f, .5f, spawn_.z - 2.5f},
            {spawn_.x + 2.5f, 1.5f, spawn_.z + 2.5f}, TerrainBedrockTile);
        add({left, .5f, back}, {walkMinimum_.x, 3.5f, front}, TerrainBedrockTile);
        add({walkMaximum_.x, .5f, back}, {right, 3.5f, front}, TerrainBedrockTile);
        add({walkMinimum_.x, .5f, back}, {walkMaximum_.x, 3.5f, walkMinimum_.z}, TerrainBedrockTile);
        add({walkMinimum_.x, .5f, walkMaximum_.z}, {walkMaximum_.x, 3.5f, front}, TerrainBedrockTile);
        return;
    }

    const float centre = spawn_.x;
    add({left, -.5f, back}, {minX - 1, 1.5f, front}, TerrainPavingTile);
    add({maxX + 1, -.5f, back}, {right, 1.5f, front}, TerrainPavingTile);
    add({minX - 1, -.5f, back}, {maxX + 1, 1.5f, minZ - 1}, TerrainPavingTile);
    add({minX - 1, -.5f, maxZ + 1}, {centre - 3, 1.5f, front}, TerrainPavingTile);
    add({centre + 3, -.5f, maxZ + 1}, {maxX + 1, 1.5f, front}, TerrainPavingTile);
    add({centre - 3, -.5f, maxZ + 3}, {centre + 3, 1.5f, front}, TerrainPavingTile);
    add({centre - 3, -.5f, maxZ + 1}, {centre + 3, .5f, maxZ + 2}, TerrainTrimTile);
    add({centre - 3, -.5f, maxZ + 2}, {centre + 3, 1, maxZ + 3}, TerrainTrimTile);

    add({left, 1.5f, back}, {walkMinimum_.x, 2.5f, front}, TerrainMasonryTile);
    add({walkMaximum_.x, 1.5f, back}, {right, 2.5f, front}, TerrainMasonryTile);
    add({walkMinimum_.x, 1.5f, back}, {walkMaximum_.x, 2.5f, walkMinimum_.z}, TerrainMasonryTile);
    add({walkMinimum_.x, 1.5f, walkMaximum_.z}, {walkMaximum_.x, 2.5f, front}, TerrainMasonryTile);
    for (float y : {2.6f, 3.2f}) {
        for (float x : {left + .25f, right - .5f})
            add({x, y, back + .5f}, {x + .25f, y + .2f, front - .5f}, TerrainMetalTile);
        for (float z : {back + .25f, front - .5f})
            add({left + .5f, y, z}, {right - .5f, y + .2f, z + .25f}, TerrainMetalTile);
    }
    lightAndPlantWalkways(add, plants_, {left, 0, back}, {right, 0, front}, spawn_);
        gantry(add, minX, maxX, minZ, maxZ, centre);
    oreDepot(add, centre, spawn_.z + 2.6f);
    oreSiding(add, centre + 6, std::min(centre + 16, right - 3), maxZ + 3.5f);
    hoist(add, centre - 5, centre + 2, back - 5);
    timberStacks(add, left, right, front);
    buildSurroundings(left, right, back, front);
}
} // namespace prison
