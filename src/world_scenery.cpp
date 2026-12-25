#include "prison/world.hpp"
#include "world_internal.hpp"

namespace prison {
using namespace world_detail;

namespace {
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
    if (options_.get("hub", false).asBool()) {
        // the lifted plaza covers the entire pit, including the entry steps.
        add({minX - 1, -.5f, minZ - 1}, {maxX + 1, 1.49f, maxZ + 3}, TerrainPavingTile);
        for (float side : {-1.f, 1.f}) {
            for (float z : {-10.f, -3.f, 4.f, 11.f}) {
                const float x = side * 9;
                add({x - 2, 1.49f, z - 2}, {x + 2, 2, z + 2}, TerrainMasonryTile);
                add({x - 1.8f, 2, z - 1.8f}, {x + 1.8f, 2.15f, z + 1.8f}, TerrainGrassTile);
                add({x - .5f, 2, z - .5f}, {x + .5f, 5, z + .5f}, TerrainTreeTile);
                for (int i = 0; i < 4; ++i) {
                    float r = 2.2f - i * .5f;
                    add({x - r, 4.f + i, z - r}, {x + r, 5.f + i, z + r}, TerrainLeavesTile);
                }
                add({x - side * 3 - .3f, 1.49f, z - .3f}, {x - side * 3 + .3f, 3, z + .3f}, TerrainMetalTile);
                add({x - side * 3 - .45f, 3, z - .45f}, {x - side * 3 + .45f, 3.9f, z + .45f}, TerrainLampTile);
            }
            for (int z = -12; z < 15; ++z)
                add({side * 3 - .2f, 1.49f, float(z)}, {side * 3 + .2f, 1.51f, z + 1.f},
                    z % 4 ? TerrainTrimTile : TerrainLampTile);
            const float x = side * 4;
            add({x - 1, 1.49f, -7}, {x + 1, 10, -5}, TerrainMasonryTile);
            add({x - .5f, 3, -5}, {x + .5f, 9, -4.9f}, TerrainBannerTile);
            add({x - .7f, 10, -6.7f}, {x + .7f, 11.4f, -5.3f}, TerrainLampTile);
        }
        add({-6, 8, -7.5f}, {6, 9, -4.5f}, TerrainTimberTile);
        add({-3, 7.7f, -6.5f}, {3, 8, -5.5f}, TerrainLampTile);
        for (int i = 0; i < 3; ++i) {
            const float r = 2.5f - i * .55f;
            add({-r, 1.49f + i * .5f, 3 - r}, {r, 2.f + i * .5f, 3 + r}, TerrainTrimTile);
        }
        add({-.7f, 3, 2.3f}, {.7f, 5, 3.7f}, TerrainMetalTile);
        for (int i = -2; i <= 2; ++i) {
            const float r = (3 - std::abs(i)) * .55f;
            add({-r, 6.5f + i * .75f, 3 - r}, {r, 7.25f + i * .75f, 3 + r},
                i == 0 ? TerrainLampTile : TerrainRankOre);
        }
    } else
        gantry(add, minX, maxX, minZ, maxZ, centre);
    oreDepot(add, centre, spawn_.z + 2.6f);
    oreSiding(add, centre + 6, std::min(centre + 16, right - 3), maxZ + 3.5f);
    hoist(add, centre - 5, centre + 2, back - 5);
    timberStacks(add, left, right, front);
    buildSurroundings(left, right, back, front);
}
} // namespace prison
