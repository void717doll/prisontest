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
        for (int i = -4; i <= 4; ++i) {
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
void prisonWing(const Add& add, float center, float roof) {
    // open the front bays onto a covered walkway.
    auto box = [&](float x, float y, float z, float right, float top, float front, int tile) {
        add({center + x, y, z}, {center + right, top, front}, tile);
    };
    box(-7, 1.5f, -26, 7, roof, -25, TerrainMasonryTile);
    for (float side : {-1.f, 1.f}) {
        const float edge = 6.5f * side;
        box(edge - .5f, 1.5f, -25, edge + .5f, roof, -17, TerrainMasonryTile);
        for (float z : {-24.f, -21.f, -18.f}) {
            const float x = side * 5.8f;
            box(x - .3f, 3, z, x + .3f, 4, z + .6f, TerrainLampTile);
        }
        const float x = 4 * side;
        box(x - 2, 1.5f, -18, x + 2, 2.5f, -17, TerrainMasonryTile);
        box(x - 2, 2.5f, -18, x + 2, roof, -17, TerrainPlasterTile);
        for (float y = 3; y + 2 < roof; y += 3.5f) {
            box(x - 1, y, -17, x + 1, y + 2, -16.9f, TerrainLampTile);
            for (float bar : {x - .75f, x, x + .75f})
                box(bar - .11f, y, -16.9f, bar + .11f, y + 2, -16.7f, TerrainMetalTile);
            box(x - 1.4f, y - .3f, -17, x + 1.4f, y, -16.5f, TerrainTrimTile);
        }
        for (float post : {2.f * side, edge}) {
            box(post - .4f, 1.5f, -17, post + .4f, roof - .5f, -16, TerrainTimberTile);
            box(post - .6f, 1.5f, -17, post + .6f, 2.5f, -15.8f, TerrainTrimTile);
        }
    }
    box(-2, 5, -18, 2, roof, -17, TerrainTimberTile);
    box(-1, 5.2f, -17, 1, roof - .8f, -16.8f, TerrainBannerTile);
    box(-7.5f, roof - .75f, -26.5f, 7.5f, roof - .35f, -15.5f, TerrainTimberTile);
    box(-7.75f, roof - .35f, -26.75f, 7.75f, roof, -15.75f, TerrainTrimTile);
    const bool workshop = center > 0;
    const int shingles = workshop ? TerrainTealTile : TerrainClayTile;
    furnishRoom(box, workshop);
    // a full gable over the lodge, two smaller gables flanking the course finish.
    for (float ridge : {-5.f, 5.f}) {
        if (!workshop && ridge > 0)
            break;
        const float mid = workshop ? ridge : 0;
        const int size = workshop ? 3 : 8;
        for (int i = 0; i < size; ++i) {
            const float span = size - i, y = roof + .65f * i;
            box(mid - span + .6f, y, -26, mid + span - .6f, y + .65f, -16, TerrainPlasterTile);
            for (float side : {-1.f, 1.f}) {
                const float x = mid + side * (span - .5f);
                box(x - .55f, y, -27, x + .55f, y + .68f, -15, shingles);
            }
        }
        box(mid - .55f, roof + size * .65f, -27, mid + .55f, roof + size * .65f + .35f, -15, TerrainCopperTile);
        box(mid - .25f, roof, -16, mid + .25f, roof + size * .65f, -15.7f, TerrainTimberTile);
    }
    if (!workshop) {
        box(-6, roof, -24, -4.5f, 17, -22.5f, TerrainMasonryTile);
        box(-6.25f, 17, -24.25f, -4.25f, 17.4f, -22.25f, TerrainClayTile);
        box(-7.5f, 6, -17, 7.5f, 6.4f, -14, TerrainTimberTile);
        box(-7, 7.25f, -14.5f, 7, 7.5f, -14, TerrainTimberTile);
        for (int i = -7; i <= 7; ++i)
            box(i - .1f, 6.4f, -14.4f, i + .1f, 7.25f, -14.1f, TerrainCopperTile);
    }
}

template <class Add>
void rooftopRun(const Add& add) {
    // broken trestle across the millpond, then a turn onto the workshop scaffolding.
    add({14, 1.5f, -9}, {23.5f, 1.73f, 2}, TerrainWaterTile);
    add({16, 1.5f, -11.5f}, {22, 1.73f, -9}, TerrainWaterTile);
    for (float z : {-8.f, -5.f, -2.f, 1.f}) {
        add({13, 1.5f, z - 1}, {14, 2.1f, z + 1}, TerrainRockTile);
        add({23.5f, 1.5f, z - 1}, {24.5f, 2.2f, z + 1}, TerrainGrassTile);
    }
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
        // stepped corners join the central court to four garden paths.
        for (int z = -40; z < 40; ++z) {
            const int distance = std::abs(z - 6);
            const float width = distance < 3 ? 40 : distance < 15 ? std::min(16, 24 - distance) : 3;
            const float row = float(z);
            for (float side : {-1.f, 1.f}) {
                auto strip = [&](float start, float end, int tile) {
                    add({side < 0 ? -end : start, .5f, row}, {side < 0 ? -start : end, 1.5f, row + 1}, tile);
                };
                if (z >= -26 && z < 3) {
                    const float half = z < -16 ? 7 : 1.75f;
                    strip(width, 26 - half, TerrainGrassTile);
                    strip(26 - half, 26 + half, z < -16 ? TerrainPavingTile : TerrainTimberTile);
                    strip(26 + half, 41, TerrainGrassTile);
                } else if (width < 40)
                    strip(width, 41, TerrainGrassTile);
                const int paving = z % 6 ? TerrainSandstoneTile : TerrainTimberTile;
                if (z >= 2 && z < 20) {
                    strip(0, 2.55f, paving);
                    strip(2.55f, 2.95f, z % 4 == 0 ? TerrainLampTile : TerrainTrimTile);
                    strip(2.95f, width - .5f, paving);
                } else
                    strip(0, width - .5f, paving);
            }
            for (float x : {-width, width - .5f})
                add({x, .5f, row}, {x + .5f, 1.5f, row + 1}, z % 6 ? TerrainTrimTile : TerrainLampTile);
        }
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
            for (int i = 0; i < 7; ++i) {
                const float x = side * (17 + i * .95f);
                const float z = 15 + .45f * (i % 3);
                add({x - .47f, 1.5f, z - .5f}, {x + .47f, 2.05f + .22f * (i % 3), z + .5f}, TerrainLeavesTile);
            }
            for (float z : {8.f, 14.f}) {
                const float x = side * 6;
                add({x - 1.6f, 1.5f, z - 1.4f}, {x + 1.6f, 2.05f, z + 1.4f}, TerrainMasonryTile);
                add({x - 1.5f, 2.05f, z - 1.3f}, {x + 1.5f, 2.22f, z + 1.3f}, TerrainTimberTile);
                add({x - 1.3f, 2.22f, z - 1.1f}, {x + 1.3f, 2.3f, z + 1.1f}, TerrainGrassTile);
                for (int i = 0; i < 12; ++i) {
                    const float dx = (i % 4 - 1.5f) * .61f, dz = (i / 4 - 1) * .72f;
                    plants_.push_back({{x + dx, 2.3f, z + dz}, .6f + (i % 3) * .12f,
                                       TerrainFlowerTile + i % TerrainFlowerVariants});
                }
                column(x, z, .19f, 2.3f, 3.65f, TerrainMetalTile);
                column(x, z, .38f, 3.65f, 4.4f, TerrainLampTile);
                column(x, z, .48f, 4.4f, 4.56f, TerrainTrimTile);
            }
            const float edge = side * 40;
            add({-41, 1.46f, edge - .5f}, {41, 2.5f, edge + .5f}, TerrainMasonryTile);
            add({edge - .5f, 1.46f, -39.5f}, {edge + .5f, 2.5f, 39.5f}, TerrainMasonryTile);
            for (float z : {-34.f, -24.f, -14.f, 23.f, 33.f}) {
                const float x = side * 4;
                column(x, z, .62f, 1.46f, 2.3f, TerrainMasonryTile);
                column(x, z, .23f, 2.3f, 4.1f, TerrainMetalTile);
                column(x, z, .46f, 4.1f, 5, TerrainLampTile);
                column(x, z, .55f, 5, 5.2f, TerrainTrimTile);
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
        add({-4.4f, 8, -8}, {4.4f, 9, -6}, TerrainTimberTile);
        add({-3, 7.6f, -7.5f}, {3, 8, -6.5f}, TerrainLampTile);
        fountain(add, -18, 12);
        fountain(add, 18, 12);
        prisonWing(add, -26, 11);
        prisonWing(add, 26, 8.375f);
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
