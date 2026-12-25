#include "prison/world.hpp"
#include "world_internal.hpp"
#include <array>
#include <iterator>

namespace prison {
namespace {
using namespace world_detail;
constexpr float Turn = 6.2831853f;
constexpr int Margin = 22;

// Tint stacked foliage consistently across mesh rebuilds.
Color leafTint(Vec3 centre) {
    const auto x = std::uint32_t(std::lround(centre.x * 2));
    const auto z = std::uint32_t(std::lround(centre.z * 2));
    const auto key = (std::uint64_t(x) << 32) | z;
    constexpr Color shades[] = {
        {1, 1, 1}, {.75f, .94f, 1}, {1, .88f, .62f}, {.68f, .80f, .77f},
        {.86f, 1, .66f}, {.87f, .83f, 1}, {1, .98f, .8f}};
    return shades[hash(key) % std::size(shades)];
}

float trailCenter(float z) {
    return 4 * std::sin(std::clamp(z - 17, 0.f, 15.f) * .23f);
}

struct Hills {
    float left, right, back, front, tower;
    bool plaza = false;

    float meadow(float x, float z) const {
        // blend the hill field down to the foundations and parkour landings.
        const float a = std::abs(x);
        auto clearing = [](float dx, float dz) {
            return std::hypot(std::max(dx, 0.f), std::max(dz, 0.f));
        };
        const float gap = std::min({clearing(a - 10, std::abs(z + 8) - 18),
                                    clearing(a - 40, std::abs(z - 5) - 6),
                                    clearing(a - 33, std::abs(z - 14) - 3),
                                    clearing(a - 32, std::abs(z + 4) - 4),
                                    clearing(std::abs(a - 30) - 9, std::abs(z + 11) - 8),
                                    clearing(std::abs(x - 35) - 16, std::abs(z - 31) - 15),
                                    clearing(std::abs(x + 34) - 10, std::abs(z - 22) - 9)});
        const float distance = std::max(0.f, gap);
        const float ridge = .36f + .09f * std::sin(.23f * x + .15f * z) + .08f * std::cos(.27f * z - .1f * x);
        const float natural = 1.5f + std::min(distance, 20.f) * ridge +
                              std::min(distance * .3f, 1.f) * .32f * std::sin(.68f * x + .4f * z);
        if (z <= 17)
            return natural;
        // grade the entire width of the path, then blend its shoulders back into the meadow.
        const float t = std::clamp((z - 17) / 15, 0.f, 1.f);
        const float grade = 1.5f + 4.5f * t * t * (3 - 2 * t);
        const float path = std::abs(x - trailCenter(z)) - 3;
        const float deck = clearing(std::abs(x + 2) - 4, std::abs(z - 35) - 3);
        const float shoulder = std::clamp(std::min(std::max(path, z - 32), deck) / 6, 0.f, 1.f);
        return grade + (natural - grade) * shoulder;
    }

    bool foundation(float x, float z) const {
        const bool logs = z > front - 6.5f && z < front - 1 &&
                          (std::abs(x - left + 5) < 3.6f || std::abs(x - right - 5) < 3.6f);
        return !plaza && (logs || (std::abs(x - tower) < 3.5f && std::abs(z - back + 5) < 3.5f));
    }

    float height(float x, float z) const {
        if (plaza)
            return meadow(x, z);
        if (foundation(x, z))
            return .5f;
        const float distance = std::max({left - x, x - right, back - z, z - front, 0.f});
        const float ridge = .32f + .14f * std::sin(.23f * x + .15f * z) + .1f * std::cos(.27f * z - .1f * x);
        return .5f + distance * ridge + std::min(1.f, distance * .4f) * .3f * std::sin(.68f * x + .4f * z);
    }

    // sample the same two triangles as the visible slope.
    Vec3 ground(float x, float z) const {
        const float x0 = left + std::floor(x - left), z0 = back + std::floor(z - back);
        const float u = x - x0, v = z - z0;
        const float middle = u > v ? height(x0 + 1, z0) : height(x0, z0 + 1);
        const float y = (1 - std::max(u, v)) * height(x0, z0) + std::abs(u - v) * middle +
                        std::min(u, v) * height(x0 + 1, z0 + 1);
        return {x, y, z};
    }
};

constexpr Hills SpawnHills{-57, 57, -57, 57, -52, true};

int gardenTile(float x, float z) {
    const float a = std::abs(x);
    if (std::abs(a - 30) < 8 && z >= -18 && z < -5)
        return TerrainBoardTile;
    if (z >= 32 && z < 38 && x >= -6 && x < 2)
        return TerrainTimberTile;
    if (z >= 32 || z < -34)
        return TerrainGrassTile;
    // three timber bridges connect the paths on both sides of the canal.
    if (z >= 1 && z < 10 && (a < 4 || std::abs(a - 30) < 2))
        return TerrainBoardTile;
    const float circle = std::hypot(x, z + 8);
    if (circle < 7)
        return circle > 6 ? TerrainSlateTile : circle > 5 ? TerrainCopperTile : TerrainPavingTile;
    const float approach = std::hypot(x, z - 16);
    if (approach < 6)
        return approach > 5 ? TerrainBrickTile : TerrainSandstoneTile;
    const float north = std::abs(z + 4 + 2 * std::cos(.16f * x));
    const float south = std::abs(z - 14 - std::sin(.23f * x));
    if ((a < 32 && (north < 2 || south < 2)) || (z >= -5 && z < 15 && std::abs(a - 30) < 2) ||
        std::abs(x - trailCenter(z)) < (z > 17 ? 2.f : 3.f))
        return TerrainSandstoneTile;
    if (x < -28 && z > 13 && std::hypot(x + 34, z - 22) < 9)
        return TerrainPavingTile;
    return TerrainGrassTile;
}

using Mesh = std::vector<Vertex>;
Vertex vertex(Vec3 p, int tile, float u, float v, Color tint, float light) {
    constexpr float inset = .5f / TerrainTileSize;
    return {p.x, p.y, p.z, (tile % TerrainAtlasColumns + inset + u * (1 - 2 * inset)) / TerrainAtlasColumns,
            (tile / TerrainAtlasColumns + inset + v * (1 - 2 * inset)) / TerrainAtlasRows,
            tint.r * light, tint.g * light, tint.b * light};
}

void hillside(Mesh& mesh, const Hills& hills, float x, float z) {
    const int tile = hills.plaza ? gardenTile(x + .5f, z + .5f) : TerrainGrassTile;
    auto corner = [&](float u, float v) {
        const float y = hills.height(x + u, z + v);
        const float slope = hills.height(x + u - 1, z + v) - hills.height(x + u + 1, z + v);
        const float sun = std::clamp(.89f + .10f * slope + .06f * std::sin((x + u) * .8f + z + v), .62f, 1.f);
        return vertex({x + u, y, z + v}, tile, u, v, {}, sun);
    };
    const auto a = corner(0, 0), b = corner(0, 1), c = corner(1, 1), d = corner(1, 0);
    mesh.insert(mesh.end(), {a, b, c, a, c, d});
}

// Join uneven rings to form tapering branches, leaf clusters and rock outcrops.
struct Ring {
    Vec3 center;
    float radius, light;
};

void shape(Mesh& mesh, int tile, Color tint, int seed, std::initializer_list<Ring> rings) {
    constexpr int sides = 9;
    std::array<Vec3, sides> previous{}, points{};
    const bool wood = tile == TerrainTreeTile;
    float lastLight = 0;
    for (const auto& ring : rings) {
        for (int i = 0; i < sides; ++i) {
            const float angle = Turn * (float(i) / sides + random(seed));
            const float radius = ring.radius * (wood ? 1.f : .84f + .32f * random(seed + 1 + i));
            points[i] = ring.center + Vec3{std::cos(angle) * radius,
                                          wood ? 0.f : radius * .23f * (random(seed + 11 + i) - .5f),
                                          std::sin(angle) * radius};
        }
        if (lastLight > 0) {
            for (int i = 0; i < sides; ++i) {
                const int next = (i + 1) % sides;
                const float shade = .92f - .08f * std::cos(Turn * (float(i) / sides + random(seed)));
                const float w = wood ? .22f : 1.f;
                const auto a = vertex(previous[i], tile, 0, 1, tint, lastLight * shade);
                const auto b = vertex(points[i], tile, 0, 0, tint, ring.light * shade);
                const auto c = vertex(points[next], tile, w, 0, tint, ring.light * shade);
                const auto d = vertex(previous[next], tile, w, 1, tint, lastLight * shade);
                mesh.insert(mesh.end(), {a, b, c, a, c, d});
            }
        }
        previous = points;
        lastLight = ring.light;
    }
}

void cluster(Mesh& mesh, Vec3 center, float radius, Color tint, int seed, int tile = TerrainLeavesTile) {
    const Vec3 up{0, radius, 0};
    shape(mesh, tile, tint, seed, {{center - up * .72f, 0, .52f}, {center - up * .24f, radius, .73f},
                                  {center + up * .4f, radius * .88f, .98f}, {center + up * .82f, 0, 1.f}});
}

void tree(Mesh& mesh, Vec3 foot, int seed, Color tint) {
    const bool fir = random(seed + 2) < .5f;
    const float height = (fir ? 8 : 5) + random(seed + 3) * 4;
    const Vec3 up{0, 1, 0};
    const Vec3 fork = foot + up * (height * .42f);
    const Vec3 top = foot + up * height;
    shape(mesh, TerrainTreeTile, {}, seed, {{foot - up * .65f, .52f, .56f}, {foot + up, .31f, .8f},
                                           {fork, .23f, .92f}, {top - up, .09f, .67f}});
    if (fir) {
        for (int i = 0; i < 5; ++i) {
            const float radius = 2.25f - .34f * i;
            const auto p = top - up * ((5 - i) * height * .13f);
            shape(mesh, TerrainLeavesTile, tint, seed + i * 37,
                  {{p, 0, .46f}, {p - up * .28f, radius, .78f},
                   {p + up * .55f, radius * .63f, 1.f}, {p + up * (i == 4 ? 1.85f : 2.25f), 0, 1.f}});
        }
        return;
    }
    for (int i = 0; i < 4; ++i) {
        const float angle = Turn * (random(seed + 5) + i * .25f);
        const Vec3 side{std::cos(angle), 0, std::sin(angle)};
        const Vec3 tip = top + side * 1.6f - up * (1.75f + random(seed + i + 6));
        shape(mesh, TerrainTreeTile, {}, seed + i, {{fork, .19f, .64f}, {tip, .1f, .94f}});
        cluster(mesh, tip, 1.35f + random(seed + 12 + i) * .6f, tint, seed + i * 23);
    }
    cluster(mesh, top - up * .7f, 2.f, tint, seed + 99);
}
} // namespace

float Mine::hubGround(float x, float z) const {
    return SpawnHills.ground(x, z).y;
}

void Mine::buildSurroundings(float left, float right, float back, float front) {
    using world_detail::random;
    const bool hub = options_.get("hub", false).asBool();
    const Hills hills = hub ? SpawnHills : Hills{left, right, back, front, spawn_.x - 5};
    auto& mesh = shellMesh_.vertices;
    auto nearPumpkin = [&](Vec3 point, float radius) {
        return std::any_of(pumpkins_.begin(), pumpkins_.end(), [&](Vec3 p) {
            return std::abs(p.x - point.x) < radius && std::abs(p.z - point.z) < radius;
        });
    };
    if (quarryStyle_["season"] == "halloween") {
        // Sample the grassy strip between the perimeter wall and the first trees.
        for (int i = 0; i < 32 && pumpkins_.size() < 4; ++i) {
            const auto key = world_detail::hash(width_) + 900 + i * 3;
            const float t = .1f + .8f * random(key);
            const float offset = 1.05f + random(key + 1) * .65f;
            const auto edge = world_detail::hash(key + 2) % 4;
            const float x = edge < 2 ? left + (right - left) * t : edge == 2 ? left - offset : right + offset;
            const float z = edge >= 2   ? back + (front - back) * t
                            : edge == 0 ? back - offset
                                        : front + offset;
            if (hills.foundation(x, z))
                continue;
            const auto spot = hills.ground(x, z);
            if (!nearPumpkin(spot, 7))
                pumpkins_.push_back(spot);
        }
    }
    int seed = 401;
    for (float x = left - Margin; x < right + Margin; ++x) {
        for (float z = back - Margin; z < front + Margin; ++z) {
            const bool interior = x >= left && x < right && z >= back && z < front;
            if (interior && !hub)
                continue;
            hillside(mesh, hills, x, z);
            seed += 11;
            if (interior && (gardenTile(x + .5f, z + .5f) != TerrainGrassTile ||
                             hills.height(x + .5f, z + .5f) < 1.65f))
                continue;
            const float patch = std::sin(x * .38f + z * .17f) + std::cos(z * .53f - x * .13f);
            if (hills.foundation(x + .5f, z + .5f) || random(seed) > .44f + .17f * patch)
                continue;
            const auto p = hills.ground(x + .2f + .6f * random(seed + 1), z + .2f + .6f * random(seed + 2));
            if (nearPumpkin(p, .83f))
                continue;
            const bool flowers = random(seed + 4) < .52f && std::sin(x * .7f) + std::cos(z * .6f) > .65f;
            const int tile = flowers ? TerrainFlowerTile + seed % TerrainFlowerVariants
                                     : TerrainTallGrassTile + seed % TerrainTallGrassVariants;
            const float height = .68f + random(seed + 3) * (flowers ? .65f : .96f + .22f * patch);
            plants_.push_back({p, height, tile});
        }
    }

    if (hub) {
        for (int x = -40; x < 40; ++x) {
            const float a = std::abs(x + .5f);
            if (a < 4 || std::abs(a - 30) < 2)
                continue;
            const float mid = 5.5f + .65f * std::sin(x * .38f);
            const float span = std::min(2.9f, (40 - a) * .42f);
            shell_.push_back({{float(x), 1.5f, mid - span}, {x + 1.f, 1.68f, mid + span}, TerrainWaterTile});
            for (float side : {-1.f, 1.f}) {
                const auto p = hills.ground(x + .5f, mid + side * (span + .25f));
                if (x % 4 == 0)
                    cluster(mesh, p + Vec3{0, .12f, 0}, .55f, {}, x + 42, TerrainRockTile);
                else
                    plants_.push_back({p, .7f + .4f * random(81 + x), TerrainTallGrassTile});
            }
        }
        for (int z = 18; z < 46; ++z) {
            const float t = (z - 31.5f) / 14;
            const float span = 15 * std::sqrt(1 - t * t);
            shell_.push_back({{35 - span, 1.5f, float(z)}, {35 + span, 1.7f, z + 1.f}, TerrainWaterTile});
            for (float side : {-1.f, 1.f}) {
                auto p = hills.ground(35 + side * span, z + .5f);
                if (z % 4 == 0)
                    cluster(mesh, p, .76f, {}, z, TerrainRockTile);
                else
                    plants_.push_back({p, 1, TerrainTallGrassTile});
            }
        }
        for (float side : {-1.f, 1.f}) {
            for (int i = 0; i < 80; ++i) {
                const float x = side * (8 + 17 * random(i + 900));
                const float z = -9 - 3 * random(i + 600) + std::sin(x * .64f);
                if (gardenTile(x, z) == TerrainGrassTile)
                    plants_.push_back({hills.ground(x, z), .7f + random(i) * .55f,
                                       TerrainFlowerTile + i % TerrainFlowerVariants});
            }
        }
        // leave breaks in the canopy around the paths and the skyline of each roof.
        for (int i = 0; i < 430; ++i) {
            const int key = 137 + 13 * i;
            const float x = 108 * random(key) - 54, z = 108 * random(key + 1) - 54;
            const auto foot = hills.ground(x, z);
            if (foot.y < 2.35f || gardenTile(x, z) != TerrainGrassTile ||
                (z > 28 && z < 41 && std::abs(x + 2) < 7) ||
                (z > 17 && std::abs(x - trailCenter(z)) < 3.5f))
                continue;
            if (i % 3 == 0) {
                const bool rock = i % 2 == 0;
                cluster(mesh, foot + Vec3{0, .35f, 0}, .65f + random(key + 2), rock ? Color{} : leafTint(foot),
                        key, rock ? TerrainRockTile : TerrainLeavesTile);
                continue;
            }
            const Color autumn[] = {{1.7f, .85f, .46f}, {1.55f, .58f, .65f}, {1.6f, 1.2f, .5f}};
            tree(mesh, foot, key, i % 5 < 2 ? autumn[key % 3] : leafTint(foot));
            shell_.push_back({foot - Vec3{.22f, .35f, .22f}, foot + Vec3{.22f, 3, .22f}, TerrainTreeTile});
        }
    }
    auto grove = [&](Vec3 origin, Vec3 along, Vec3 outward, float length) {
        for (float d = 2; d < length; d += 5.5f) {
            seed += 101;
            const Vec3 base = origin + along * (d + random(seed) * 1.8f);
            auto root = [&](float depth) {
                const auto p = base + outward * depth;
                return hills.ground(p.x, p.z);
            };
            const auto near = root(4.5f + random(seed + 1) * 5);
            if (!hills.foundation(near.x, near.z))
                tree(mesh, near, seed, leafTint(near));
            const auto farTree = root(13 + random(seed + 4) * 5);
            tree(mesh, farTree, seed + 51, leafTint(farTree));
            const auto bush = root(1.8f + random(seed + 8));
            if (hills.foundation(bush.x, bush.z))
                continue;
            const bool stone = random(seed + 9) < .23f;
            for (int i = -1; i <= 1; ++i) {
                const auto p = bush + along * (i * 1.15f);
                const auto foot = hills.ground(p.x, p.z);
                const float radius = (i == 0 ? 1.f : .62f) + .42f * random(seed + 14 + i);
                if (nearPumpkin(foot, radius + .55f))
                    continue;
                cluster(mesh, foot + Vec3{0, radius * .4f, 0}, radius, stone ? Color{} : leafTint(foot),
                        seed + i * 23, stone ? TerrainRockTile : TerrainLeavesTile);
            }
        }
    };
    grove({left - 9, 0, back}, {1, 0, 0}, {0, 0, -1}, right - left + 18);
    grove({left - 9, 0, front}, {1, 0, 0}, {0, 0, 1}, right - left + 18);
    grove({left, 0, back}, {0, 0, 1}, {-1, 0, 0}, front - back);
    grove({right, 0, back}, {0, 0, 1}, {1, 0, 0}, front - back);
}
} // namespace prison
