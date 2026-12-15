#include "prison/world.hpp"
#include "world_internal.hpp"

namespace prison {
using namespace world_detail;

namespace {
template <class Add>
void gantry(const Add& add, float minX, float maxX, float minZ, float maxZ, float centre) {
    // Inset the gantry corners to leave room for the cart on the bends.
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
void hoist(const Add& add, float tower, float bucket, float boom) {
    // The far hoist marks the opposite side of the loop from the depot.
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
            const float mid = x < centre ? left + 1.1f : right - 1.1f;
            add({mid - .35f, 1.5f, bed - 1.6f}, {mid + .35f, 2.1f, bed + 1.6f}, TerrainTrimTile);
            add({mid - .3f, 2.1f, bed - 1.55f}, {mid + .3f, 2.3f, bed + 1.55f}, TerrainGrassTile);
            for (int j = 0; j < 5; ++j) {
                const int tile = j % 2 ? TerrainTallGrassTile + j % TerrainTallGrassVariants
                                       : TerrainFlowerTile + (j + i) % TerrainFlowerVariants;
                plants_.push_back({{mid, 2.3f, bed - 1.2f + j * .6f}, j % 2 ? .58f : .82f, tile});
            }
        }
    }
    const int endBays = std::max(2, int(std::ceil((right - left - 2) / 8)));
    for (int i = 1; i < endBays; ++i) {
        const float x = left + 1 + (right - left - 2) * i / endBays;
        lamp(x, back + .85f);
        lamp(x, front - .85f);
    }

    gantry(add, minX, maxX, minZ, maxZ, centre);
    oreDepot(add, centre, spawn_.z + 2.6f);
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
    auto pine = [&](float x, float y, float z, float height) {
        add({x - .35f, y, z - .35f}, {x + .35f, y + height - 1, z + .35f}, TerrainTreeTile);
        for (int layer = 0; layer < 4; ++layer) {
            const float half = 2.6f - layer * .6f;
            const float low = y + height - 6 + layer * 1.5f;
            add({x - half, low, z - half}, {x + half, low + 1.6f, z + half}, TerrainLeavesTile);
        }
    };
    const int backBays = int(std::ceil((right - left + 20) / 9));
    for (int i = 0; i <= backBays; ++i) {
        const float x = left - 10 + (right - left + 20) * i / backBays;
        if (i % 2 != 0) {
            const bool nearHoist = x > tower - 8 && x < bucket + 4;
            pine(x + 1, .5f, back - (nearHoist ? 11 : 4), 8 + random(810 + i) * 3);
        } else
            pine(x, .5f, front + 6, 8 + random(1180 + i) * 3);
    }
    const int sideBays = int(std::ceil((front - back - 12) / 10));
    for (int side = 0; side < 2; ++side) {
        const float edge = side == 0 ? left : right;
        const float direction = side == 0 ? -1.f : 1.f;
        for (int i = 0; i <= sideBays; ++i) {
            const int seed = 1400 + side * 100 + i;
            const float z = back + 6 + (front - back - 12) * i / sideBays;
            pine(edge + direction * (4 + random(seed + 400) * 2), .5f, z + 1,
                 8 + random(seed + 600) * 4);
            add({edge + direction * 3 - 1, .5f, z - 3.5f},
                {edge + direction * 3 + 1, 2, z - 1.5f}, TerrainLeavesTile);
        }
    }
    for (float x : {left - 5, right + 5}) {
        add({x - 2.4f, .5f, front - 5}, {x + 2.4f, .75f, front - 2}, TerrainTimberTile);
        for (int layer = 0; layer < 2; ++layer)
            for (int row = 0; row < 3 - layer; ++row) {
                const float z = front - 4.7f + row * .9f + layer * .45f;
                const float y = .75f + layer * .8f;
                add({x - 2, y, z}, {x + 2, y + .75f, z + .75f}, TerrainTimberTile);
            }
    }
    int seed = 4000;
    auto flora = [&](float x1, float z1, float x2, float z2) {
        for (float x = x1 + 1.5f; x < x2 - 1.5f; x += 2.5f)
            for (float z = z1 + 1.5f; z < z2 - 1.5f; z += 2.5f) {
                seed += 5;
                if (random(seed) < .45f)
                    continue;
                const bool flower = random(seed + 1) < .3f;
                const int first = flower ? TerrainFlowerTile : TerrainTallGrassTile;
                const int variants = flower ? TerrainFlowerVariants : TerrainTallGrassVariants;
                const int tile = first + int(random(seed + 2) * variants);
                const float height = flower ? .7f : .9f;
                plants_.push_back({{x + random(seed + 3) - .5f, .5f, z + random(seed + 4) - .5f},
                                   height, tile});
            }
    };
    flora(outerLeft, outerBack, left, outerFront);
    flora(right, outerBack, outerRight, outerFront);
    flora(left, outerBack, right, back);
    flora(left, front, right, outerFront);
}
} // namespace prison
