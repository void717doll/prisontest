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

    auto crate = [&](float x, float z) {
        add({x - 1, 1.5f, z - .75f}, {x + 1, 2.9f, z + .75f}, TerrainTimberTile);
        for (float band : {x - .75f, x + .75f})
            add({band - .1f, 1.5f, z - .8f}, {band + .1f, 2.95f, z + .8f}, TerrainMetalTile);
        add({x - .2f, 2.45f, z - .81f}, {x + .2f, 2.9f, z - .75f}, TerrainMetalTile);
    };
    crate(depot - 1.5f, platform);
    crate(centre + 7, platform);
    crate(centre + 9.2f, platform + .35f);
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
        for (int j = -1; j <= 1; ++j) {
            const float mid = x + j * .9f;
            const float top = 2.5f + random(170 + variant * 3 + j) * .45f;
            add({mid - .45f, 2, z - .45f}, {mid + .45f, top, z + .45f}, TerrainLeavesTile);
            if (j != 0)
                plants.push_back({{mid, top, z}, .62f, TerrainFlowerTile + variant % TerrainFlowerVariants});
        }
    };
    for (float x : {spawn.x - 4.8f, spawn.x + 4.8f})
        planter(x, spawn.z - .1f, 1);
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
    gantry(add, minX, maxX, minZ, maxZ, centre);
    oreDepot(add, centre, spawn_.z + 2.6f);
    oreSiding(add, centre + 6, std::min(centre + 16, right - 3), maxZ + 3.5f);
    buildSurroundings(left, right, back, front);
}

void Mine::buildSurroundings(float left, float right, float back, float front) {
    auto add = [&](Vec3 low, Vec3 high, int tile) { shell_.push_back({low, high, tile}); };
    constexpr float SceneryWidth = 14;
    const float outerLeft = left - SceneryWidth, outerRight = right + SceneryWidth;
    const float outerBack = back - SceneryWidth, outerFront = front + SceneryWidth;
    auto ground = [&](float x1, float z1, float x2, float z2) {
        add({x1, -3.5f, z1}, {x2, -.5f, z2}, TerrainDirtTile);
        add({x1, -.5f, z1}, {x2, .5f, z2}, TerrainGrassTile);
    };
    ground(outerLeft, outerBack, left, outerFront);
    ground(right, outerBack, outerRight, outerFront);
    ground(left, outerBack, right, back);
    ground(left, front, right, outerFront);

    const float tower = spawn_.x - 5, bucket = tower + 7;
    hoist(add, tower, bucket, back - 5);
    auto crown = [&](Vec3 p, float half, float height) {
        add(p - Vec3{half, 0, half}, p + Vec3{half, height, half}, TerrainLeavesTile);
    };
    // Offset the tree line behind groups of low, flowering shrubs along the fence.
    auto grove = [&](Vec3 origin, Vec3 along, Vec3 outward, float length, int seed) {
        const int count = int(std::ceil(length / 6.1f));
        for (int i = 0; i < count; ++i, seed += 16) {
            const Vec3 base = origin + along * ((i + .35f + random(seed) * .3f) * length / count);
            const bool nearHoist = outward.z < 0 && base.x > tower - 8 && base.x < bucket + 4;
            const bool nearLogs = outward.x != 0 && base.z > front - 7;
            const float depth = nearHoist || nearLogs ? 10.5f : 4 + (i % 2) * 3 + random(seed + 1) * 2.5f;
            const Vec3 trunk = base + outward * depth;
            const bool spruce = random(seed + 2) < .55f;
            const float height = (spruce ? 9 : 6) + random(seed + 3) * 4;
            add(trunk - Vec3{.35f, 0, .35f}, trunk + Vec3{.35f, height - 1, .35f}, TerrainTreeTile);
            if (spruce) {
                for (int layer = 0; layer < 4; ++layer)
                    crown(trunk + Vec3{0, height - 6 + layer * 1.5f, 0}, 2.45f - layer * .6f, 1.5f);
            } else {
                const Vec3 fork = trunk + Vec3{0, height - 4, 0};
                crown(fork, 2.2f, 2.4f);
                crown(fork + along * .45f + Vec3{0, 2.4f, 0}, 1.55f, 1.6f);
                crown(fork - outward * 1.95f - along * .8f + Vec3{0, .35f, 0}, 1.f, 1.45f);
            }
            if (nearLogs)
                continue;
            const Vec3 bush = base + outward * 2.1f;
            const float high = 1.5f + random(seed + 4) * 1.35f;
            crown(bush, 1.f, high);
            crown(bush + along * 1.35f, .8f, high * .68f);
            crown(bush - along * 1.5f + outward * .5f, .85f, high * .5f);
            const Vec3 blooms = bush + Vec3{0, high, 0};
            for (int j = 0; j < 3; ++j)
                plants_.push_back({blooms + along * (.6f * (j - 1)) + outward * (random(seed + j + 5) - .5f),
                                   .55f + random(seed + j + 8) * .35f, TerrainFlowerTile + i % TerrainFlowerVariants});
        }
    };
    grove({left - 7, .5f, back}, {1, 0, 0}, {0, 0, -1}, right - left + 14, 810);
    grove({left - 7, .5f, front}, {1, 0, 0}, {0, 0, 1}, right - left + 14, 1180);
    grove({left, .5f, back}, {0, 0, 1}, {-1, 0, 0}, front - back, 1560);
    grove({right, .5f, back}, {0, 0, 1}, {1, 0, 0}, front - back, 1920);
    timberStacks(add, left, right, front);
    int seed = 4000;
    auto flora = [&](float x1, float z1, float x2, float z2) {
        for (float x = x1 + 2; x < x2 - 1; x += 4)
            for (float z = z1 + 2; z < z2 - 1; z += 4) {
                seed += 16;
                const int flowers = random(seed) > .55f ? 3 : 0;
                for (int i = 0; i < 4; ++i) {
                    const int tile = i < flowers ? TerrainFlowerTile + seed % TerrainFlowerVariants
                                                 : TerrainTallGrassTile + (seed + i) % TerrainTallGrassVariants;
                    const Vec3 point{x + random(seed + i + 1) * 2 - 1, .5f, z + random(seed + i + 5) * 2 - 1};
                    const bool logs = point.z > front - 5.5f && point.z < front - 1.5f &&
                                      (std::abs(point.x - left + 5) < 3 || std::abs(point.x - right - 5) < 3);
                    if (logs || (std::abs(point.x - tower) < 2.5f && std::abs(point.z - back + 5) < 2.5f))
                        continue;
                    plants_.push_back({point, .65f + random(seed + i + 9) * .75f, tile});
                }
            }
    };
    flora(outerLeft, outerBack, left, outerFront);
    flora(right, outerBack, outerRight, outerFront);
    flora(left, outerBack, right, back);
    flora(left, front, right, outerFront);
}
} // namespace prison
