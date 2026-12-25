#include "prison/world.hpp"
#include "world_internal.hpp"

namespace prison {
using namespace world_detail;

namespace {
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
void villageHouse(const Add& add, float center, bool mill) {
    const int walls = mill ? TerrainPlasterTile : TerrainBrickTile;
    const int roof = mill ? TerrainTealTile : TerrainSlateTile;
    auto box = [&](float x, float y, float z, float right, float top, float front, int tile) {
        add({center + x, y, z}, {center + right, top, front}, tile);
    };
    // a long ridge parallel to the canal with a deep overhang above the doors.
    box(-8, 1.5f, -18, 8, 8, -17, walls);
    box(-8, 7.6f, -17, 8, 8, -5, TerrainBoardTile);
    for (int i = 0; i < 7; ++i) {
        const float y = 8 + i * .75f;
        for (float side : {-1.f, 1.f}) {
            const float z = -11.5f + side * (6.5f - i);
            box(-8.75f, y, z - .5f, 8.75f, y + .8f, z + .5f, roof);
            const float x = 7.5f * side;
            box(x - .5f, y, -18 + i, x + .5f, y + .75f, -5 - i, TerrainBoardTile);
        }
    }
    box(-9, 13.25f, -12, 9, 13.65f, -11, TerrainCopperTile);
    for (float side : {-1.f, 1.f}) {
        const float edge = side * 7.5f, bay = side * 4.75f;
        box(edge - .5f, 1.5f, -17, edge + .5f, 8, -5, walls);
        box(bay - 2.75f, 1.5f, -6, bay + 2.75f, 8, -5, walls);
        for (float x : {edge, side * 2}) {
            box(x - .3f, 1.5f, -5.3f, x + .3f, 8, -4.65f, TerrainTimberTile);
            box(x - .45f, 1.5f, -5.5f, x + .45f, 2.5f, -4.5f, TerrainTrimTile);
        }
        // inset shop windows with sills, shutters and striped canvas shades.
        box(bay - 2, 3, -5, bay + 2, 5, -4.78f, TerrainAmberTile);
        box(bay - 2.3f, 2.7f, -5, bay + 2.3f, 3, -4, TerrainTimberTile);
        for (float dx : {-2.f, 2.f})
            box(bay + dx - .25f, 3, -4.9f, bay + dx + .25f, 5, -4.55f, roof);
        for (int i = 0; i < 5; ++i) {
            const float x = bay - 2.5f + i;
            const int fabric = i % 2 ? TerrainPlasterTile : mill ? TerrainTealTile : TerrainClayTile;
            box(x, 5.5f, -5, x + 1, 5.9f, -4, fabric);
            box(x, 5, -4, x + 1, 5.55f, -3, fabric);
        }
        for (float z : {-15.f, -10.f}) {
            box(edge - .65f, 3, z, edge + .65f, 5, z + 2, TerrainAmberTile);
            box(edge - .85f, 2.75f, z - .25f, edge + .85f, 3, z + 2.25f, TerrainTimberTile);
        }
        box(bay - 2, 1.5f, -16, bay + 2, 2.5f, -14.5f, TerrainTimberTile);
        box(bay - 2.2f, 2.5f, -16, bay + 2.2f, 2.8f, -14.25f, TerrainBoardTile);
        for (float dx : {-1.f, 1.f}) {
            box(bay + dx - .4f, 1.5f, -13.5f, bay + dx + .4f, 2, -12.7f, TerrainCopperTile);
            box(bay + dx - .4f, 2, -13.5f, bay + dx + .4f, 2.2f, -12.7f, roof);
        }
    }
    box(-8.5f, 7.25f, -5, 8.5f, 8, -4.25f, TerrainTimberTile);
    box(-2, 5, -6, 2, 7.5f, -5, walls);
    box(-.85f, 5, -5, .85f, 7.5f, -4.6f, TerrainBannerTile);
    if (mill) {
        // stepped windmill tower on the outer wing.
        for (int i = 0; i < 3; ++i) {
            const float span = 3.5f - i * .55f, y = 1.5f + 5 * i;
            const float beam = y + 4.5f;
            box(8 - span, y, -10 - span, 8 + span, beam, -10 + span, TerrainPlasterTile);
            box(7.75f - span, beam, -10.25f - span, 8.25f + span, y + 5, -9.75f + span, TerrainTimberTile);
        }
        for (int i = 0; i < 4; ++i)
            box(4.5f + i, 16.5f + i, -13.5f + i, 11.5f - i, 17.5f + i, -6.5f - i, roof);
        box(7.5f, 12, -8, 8.5f, 13, -3, TerrainCopperTile);
        for (float side : {-1.f, 1.f}) {
            for (int i = 1; i <= 5; ++i) {
                const float d = side * i, w = i < 3 ? .35f : .85f;
                box(7.5f + d, 12.5f + d - w, -4, 8.5f + d, 12.5f + d + w, -3.5f, TerrainBoardTile);
                box(8 + d - w, 12 - d, -4, 8 + d + w, 13 - d, -3.5f, TerrainBoardTile);
            }
        }
    } else {
        for (float x : {-6.f, -3.f}) {
            box(x - .9f, 8, -15, x + .9f, 16 + x * .35f, -13, TerrainBrickTile);
            box(x - 1.1f, 16 + x * .35f, -15.2f, x + 1.1f, 16.5f + x * .35f, -12.8f, TerrainSlateTile);
        }
        box(-2, 1.5f, -17, 2, 6, -16, TerrainMasonryTile);
        box(-1.5f, 2, -16, 1.5f, 4, -15.8f, TerrainAmberTile);
        box(-2, 4, -16, 2, 4.4f, -15.5f, TerrainSlateTile);
        box(-7, 6, -5, 7, 6.55f, -4.75f, TerrainCopperTile);
    }
}

template <class Add>
void stationHall(const Add& add) {
    // one continuous roof over the waiting platform and ticket office.
    for (int i = 0; i < 6; ++i) {
        const float y = 7.5f + i * .55f;
        add({-17, y, -27.f + i}, {17, y + .6f, -15.f - i}, TerrainSlateTile);
    }
    add({-17.2f, 10.8f, -21.6f}, {17.2f, 11.15f, -20.4f}, TerrainCopperTile);
    for (float z : {-25.f, -17.f}) {
        add({-17, 7, z - .4f}, {17, 7.5f, z + .4f}, TerrainTimberTile);
        add({-17, 7.35f, z - .5f}, {17, 7.55f, z + .5f}, TerrainCopperTile);
        for (float x : {-15.f, -6.f, 6.f, 15.f}) {
            add({x - .65f, 1.5f, z - .65f}, {x + .65f, 3, z + .65f}, TerrainMasonryTile);
            add({x - .38f, 3, z - .38f}, {x + .38f, 7, z + .38f}, TerrainTimberTile);
            for (int i = 0; i < 3; ++i) {
                const float w = .8f + i * .6f;
                add({x - w, 5.5f + i * .5f, z - .3f}, {x + w, 6.f + i * .5f, z + .3f}, TerrainTimberTile);
            }
        }
        for (float x : {-10.f, -3.f, 3.f, 10.f}) {
            add({x - .08f, 6, z - .08f}, {x + .08f, 7, z + .08f}, TerrainMetalTile);
            add({x - .4f, 5.25f, z - .4f}, {x + .4f, 6, z + .4f}, TerrainLampTile);
        }
    }
    add({-15, 1.5f, -25}, {-6, 7.5f, -19}, TerrainBrickTile);
    add({-14, 3, -19}, {-7, 5.6f, -18.8f}, TerrainAmberTile);
    for (int i = -14; i <= -7; ++i)
        add({i - .1f, 3, -18.8f}, {i + .1f, 5.6f, -18.6f}, TerrainTimberTile);
    add({-14.5f, 2.8f, -19}, {-6.5f, 3.1f, -18}, TerrainBoardTile);
    add({-12.5f, 6.3f, -15}, {-8.5f, 10.3f, -14.6f}, TerrainCopperTile);
    add({-12.1f, 6.7f, -14.6f}, {-8.9f, 9.9f, -14.4f}, TerrainPlasterTile);
    add({-10.65f, 8.15f, -14.4f}, {-10.35f, 9.7f, -14.2f}, TerrainMetalTile);
    add({-10.5f, 8.15f, -14.4f}, {-9.35f, 8.45f, -14.2f}, TerrainMetalTile);
    for (float x : {8.f, 13.f}) {
        add({x - 1.6f, 1.5f, -23}, {x + 1.6f, 2.25f, -21.8f}, TerrainBoardTile);
        add({x - 1.6f, 2.25f, -23}, {x + 1.6f, 3.2f, -22.7f}, TerrainTealTile);
    }
}

template <class Add>
void lakeRun(const Add& add) {
    // broad rest decks at the turns, narrow beams out over the water.
    float top = 1.5f;
    int step = 0;
    for (auto [x, z] : {std::pair{26, 18}, {29, 20}, {32, 22}, {36, 22}, {40, 22},
                        {43, 24}, {46, 26}, {46, 30}, {46, 34}, {44, 37},
                        {41, 39}, {37, 39}, {33, 39}, {29, 39}, {26, 37},
                        {24, 34}, {24, 30}, {27, 28}, {31, 28}, {34, 30}}) {
        ++step;
        top += step % 4 == 0 ? .25f : .625f;
        const bool rest = step % 5 == 0;
        const float w = rest ? 1.4f : step % 3 ? .72f : .52f;
        const float d = rest ? 1.4f : step % 3 ? .66f : .95f;
        const int tile = rest ? TerrainTealTile : step % 2 ? TerrainBoardTile : TerrainSlateTile;
        add({x - .32f, 1.5f, z - .32f}, {x + .32f, top - .4f, z + .32f}, TerrainTreeTile);
        add({x - w, top - .4f, z - d}, {x + w, top - .24f, z + d}, TerrainAmberTile);
        add({x - w, top - .24f, z - d}, {x + w, top, z + d}, tile);
        if (rest)
            add({x - 1.f, top - .7f, z - 1.f}, {x + 1.f, top - .4f, z + 1.f}, TerrainCopperTile);
    }
    for (float x : {33.f, 35.f}) {
        add({x - .15f, top, 31}, {x + .15f, top + 3, 31.3f}, TerrainCopperTile);
        add({x - .3f, top + 3, 30.9f}, {x + .3f, top + 3.6f, 31.5f}, TerrainLampTile);
    }
    add({33, top + 2.4f, 31}, {35, top + 3.4f, 31.3f}, TerrainBannerTile);
}

template <class Add>
void canalBridge(const Add& add, float x, float half) {
    for (float side : {-1.f, 1.f}) {
        const float edge = x + side * (half - .18f);
        add({edge - .1f, 2.4f, 1}, {edge + .1f, 2.6f, 10}, TerrainBoardTile);
        for (float z : {1.f, 4.f, 7.f, 10.f}) {
            add({edge - .2f, 1.5f, z - .2f}, {edge + .2f, 2.75f, z + .2f}, TerrainTimberTile);
            if (z == 1 || z == 10) {
                add({edge - .28f, 2.75f, z - .28f}, {edge + .28f, 3.4f, z + .28f}, TerrainAmberTile);
                add({edge - .4f, 3.4f, z - .4f}, {edge + .4f, 3.6f, z + .4f}, TerrainSlateTile);
            }
        }
    }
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

Json Mine::buildings() const {
    if (buildings_.isArray())
        return buildings_;
    Json rows(::Json::arrayValue);
    for (std::size_t i = 0; i < std::min(buildingCount_, shell_.size()); ++i) {
        const auto& box = shell_[i];
        Json row;
        for (float value : {box.low.x, box.low.y, box.low.z, box.high.x, box.high.y, box.high.z})
            row.append(value);
        row.append(box.tile);
        rows.append(row);
    }
    return rows;
}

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
        walkMinimum_ = {-55.5f, 1.5f, -55.5f};
        walkMaximum_ = {55.5f, 22, 55.5f};
        shell_.clear();
        if (buildings_.isArray()) {
            if (buildings_.empty() || buildings_.size() > 5000)
                throw std::runtime_error("invalid spawn size");
            for (const auto& row : buildings_) {
                if (!row.isArray() || row.size() != 7 || !row[6].isInt() || row[6].asInt() < 1 ||
                    row[6].asInt() > TerrainBoardTile)
                    throw std::runtime_error("invalid spawn tile");
                for (int axis = 0; axis < 3; ++axis)
                    if (!row[axis].isNumeric() || !row[axis + 3].isNumeric() ||
                        row[axis].asDouble() < -64 || row[axis + 3].asDouble() > 64 ||
                        row[axis].asDouble() >= row[axis + 3].asDouble())
                        throw std::runtime_error("invalid spawn bounds");
                add({row[0].asFloat(), row[1].asFloat(), row[2].asFloat()},
                    {row[3].asFloat(), row[4].asFloat(), row[5].asFloat()}, row[6].asInt());
            }
            buildSurroundings(-57, 57, -57, 57);
            return;
        }
        auto column = [&](float x, float z, float radius, float y, float topY, int tile) {
            add({x - radius, y, z - radius}, {x + radius, topY, z + radius}, tile);
        };
        for (auto p : {Vec3{-11, 0, 14}, {-19, 0, -5}, {0, 0, -8}, {19, 0, -5}, {11, 0, 14}}) {
            column(p.x, p.z, 1.8f, 1.5f, 1.64f, TerrainMasonryTile);
            column(p.x, p.z, 1.5f, 1.64f, 1.79f, TerrainLampTile);
            column(p.x, p.z, 1.6f, 1.79f, 1.95f, TerrainMetalTile);
            column(p.x, p.z, 1.1f, 1.95f, 2, TerrainTrimTile);
        }
        for (float side : {-1.f, 1.f}) {
            canalBridge(add, side * 30, 2);
            villageHouse(add, side * 30, side > 0);
            for (float x : {side * 7, side * 16, side * 24}) {
                column(x, 17, .26f, 1.5f, 4, TerrainTimberTile);
                column(x, 17, .44f, 4, 4.8f, TerrainAmberTile);
                column(x, 17, .55f, 4.8f, 5, TerrainSlateTile);
            }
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
            for (float z : {-31.f, -14.f, 23.f}) {
                const float x = side * 4 + (z > 17 ? 4 * std::sin((z - 17) * .23f) : 0.f);
                const float base = hubGround(x, z) - 1.5f;
                column(x, z, .62f, base + 1, base + 2.3f, TerrainMasonryTile);
                column(x, z, .23f, base + 2.3f, base + 4.1f, TerrainMetalTile);
                column(x, z, .46f, base + 4.1f, base + 5, TerrainLampTile);
                column(x, z, .55f, base + 5, base + 5.2f, TerrainTrimTile);
            }
        }
        column(-2, 37.8f, .18f, 6, 7.25f, TerrainTimberTile);
        stationHall(add);
        crate(add, 14, -19);
        canalBridge(add, 0, 4);
        fountain(add, -34, 22);
        for (float x : {-42.f, -26.f}) {
            for (float z : {19.f, 25.f}) {
                crate(add, x, z);
                for (float dx : {-1.5f, 1.5f})
                    column(x + dx, z, .16f, 1.5f, 4.6f, TerrainTimberTile);
                for (int i = -2; i <= 2; ++i)
                    add({x + i - .5f, 4.5f, z - 1.5f}, {x + i + .5f, 4.85f, z + 1.5f},
                        i % 2 ? TerrainPlasterTile : TerrainClayTile);
            }
        }
        lakeRun(add);
        buildingCount_ = shell_.size();
        buildSurroundings(-57, 57, -57, 57);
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
