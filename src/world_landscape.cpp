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

// The same two triangles supply the visible slope and the roots of each plant.
struct Hills {
    float left, right, back, front, tower;

    bool foundation(float x, float z) const {
        const bool logs = z > front - 6.5f && z < front - 1 &&
                          (std::abs(x - left + 5) < 3.6f || std::abs(x - right - 5) < 3.6f);
        return logs || (std::abs(x - tower) < 3.5f && std::abs(z - back + 5) < 3.5f);
    }

    float height(float x, float z) const {
        if (foundation(x, z))
            return .5f;
        const float distance = std::max({left - x, x - right, back - z, z - front, 0.f});
        const float ridge = .32f + .14f * std::sin(.23f * x + .15f * z) + .1f * std::cos(.27f * z - .1f * x);
        return .5f + distance * ridge + std::min(1.f, distance * .4f) * .3f * std::sin(.68f * x + .4f * z);
    }

    Vec3 ground(float x, float z) const {
        const float x0 = left + std::floor(x - left), z0 = back + std::floor(z - back);
        const float u = x - x0, v = z - z0;
        const float middle = u > v ? height(x0 + 1, z0) : height(x0, z0 + 1);
        const float y = (1 - std::max(u, v)) * height(x0, z0) + std::abs(u - v) * middle +
                        std::min(u, v) * height(x0 + 1, z0 + 1);
        return {x, y, z};
    }
};

using Mesh = std::vector<Vertex>;
Vertex vertex(Vec3 p, int tile, float u, float v, Color tint, float light) {
    constexpr float inset = .5f / TerrainTileSize;
    return {p.x, p.y, p.z, (tile % TerrainAtlasColumns + inset + u * (1 - 2 * inset)) / TerrainAtlasColumns,
            (tile / TerrainAtlasColumns + inset + v * (1 - 2 * inset)) / TerrainAtlasRows,
            tint.r * light, tint.g * light, tint.b * light};
}

void hillside(Mesh& mesh, const Hills& hills, float x, float z) {
    auto corner = [&](float u, float v) {
        const float y = hills.height(x + u, z + v);
        const float slope = hills.height(x + u - 1, z + v) - hills.height(x + u + 1, z + v);
        const float sun = std::clamp(.89f + .10f * slope + .06f * std::sin((x + u) * .8f + z + v), .62f, 1.f);
        return vertex({x + u, y, z + v}, TerrainGrassTile, u, v, {}, sun);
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

void Mine::buildSurroundings(float left, float right, float back, float front) {
    using world_detail::random;
    const Hills hills{left, right, back, front, spawn_.x - 5};
    auto& mesh = shellMesh_.vertices;
    if (options_.get("hub", false).asBool()) {
        // build the garden banks in short runs so trees and collision use the same steps.
        const auto bankStart = shell_.size();
        for (float side : {-1.f, 1.f}) {
            for (int row = 0; row < 12; ++row) {
                const float z = 14 + row * 2;
                const float edge = 10 + std::abs(6 - row) * 1.8f + std::sin(row * 1.5f + side) * 2;
                for (int level = 0; level < 5; ++level) {
                    const float x = edge + level * 3;
                    if (x >= 38)
                        break;
                    const float y = 1.5f + level * .75f;
                    shell_.push_back({{side < 0 ? -39.f : x, y, z}, {side < 0 ? -x : 39.f, y + .75f, z + 2},
                                      (row + level) % 7 == 0 ? TerrainRockTile : TerrainGrassTile});
                }
            }
            for (int i = 0; i < 6; ++i) {
                const float x = 7 + i * 1.2f, y = 1.5f + i * .75f;
                shell_.push_back({{side < 0 ? -39.f : x, y, -39}, {side < 0 ? -x : 39.f, y + .75f, -28.f - i},
                                  i == 3 ? TerrainRockTile : TerrainGrassTile});
            }
        }
        const auto bankEnd = shell_.size();
        constexpr Color colors[] = {{1.f, 1.f, .68f}, {1.8f, .68f, .54f}, {.56f, .93f, 1.5f},
                                    {1.9f, 1.18f, .45f}, {1.65f, .76f, 1.58f}};
        for (int i = 0; i < 1200; ++i) {
            const int key = 137 + i * 7;
            const float x = 74 * random(key) - 37, z = 74 * random(key + 1) - 37;
            if (std::abs(x) < 6 || std::abs(z - 6) < 4 ||
                (std::abs(x) < 18 && z > -11 && z < 23) ||
                (std::abs(x) > 14 && std::abs(x) < 37 && z > -30 && z < -12) ||
                (std::abs(x) > 21 && std::abs(x) < 31 && z > -16 && z < 6) ||
                (x > 12 && x < 30 && z > -16 && z < 6) || (std::abs(x) < 9 && z < -28))
                continue;
            if (std::abs(std::abs(x) - 18) < 4 && std::abs(z - 12) < 4)
                continue;
            Vec3 foot{x, 1.46f, z};
            for (auto j = bankStart; j < bankEnd; ++j) {
                const auto& bank = shell_[j];
                if (x >= bank.low.x && x < bank.high.x && z >= bank.low.z && z < bank.high.z)
                    foot.y = bank.high.y - .04f;
            }
            if (i < 110) {
                const int grove = int((x + 40) / 12) + 3 * int((z + 40) / 12);
                tree(mesh, foot, key, colors[grove % std::size(colors)]);
                shell_.push_back({foot - Vec3{.24f, 0, .24f}, foot + Vec3{.24f, 3, .24f}, TerrainTreeTile});
            } else {
                const int tile = i % 3 ? TerrainTallGrassTile + i % TerrainTallGrassVariants
                                       : TerrainFlowerTile + key / 3 % TerrainFlowerVariants;
                plants_.push_back({foot, .45f + random(key + 2) * .65f, tile});
            }
        }
    }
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
            if (x >= left && x < right && z >= back && z < front)
                continue;
            hillside(mesh, hills, x, z);
            seed += 11;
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
