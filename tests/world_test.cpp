#include "prison/world.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace prison;
namespace {
void check(bool result, const char* message) {
    if (!result)
        throw std::runtime_error(message);
}
void finish(Mine& mine) {
    int steps = 0;
    while (mine.resetting()) {
        mine.step(128, 2);
        check(++steps < 10000, "refill failed to complete");
    }
    while (mine.pendingChunks())
        mine.step(0, 2);
}
void checkRooftopRun(const Data& data) {
    Mine hub(data);
    prison::Json options;
    options["hub"] = true;
    hub.configure(options);
    hub.reset(0, 0, 144);
    finish(hub);
    int tiers = 0;
    for (const auto& box : hub.buildings()) {
        if (box[6].asInt() != TerrainPlasterTile || box[0].asFloat() <= 34 || box[3].asFloat() < 40)
            continue;
        check(box[4].asFloat() - box[1].asFloat() == 4.5f, "windmill plaster must stop below the timber cap");
        ++tiers;
    }
    check(tiers == 3, "expected three windmill tiers");
    bool lake = false, canal = false;
    for (const auto& v : hub.shellMesh().vertices) {
        const int tile = int(v.v * TerrainAtlasRows) * TerrainAtlasColumns + int(v.u * TerrainAtlasColumns);
        if (tile != TerrainWaterTile || (v.x < -30 && v.z > 17))
            continue;
        check(std::abs(v.y - 1.5f) < .001f, "spawn water must meet the bank at ground level");
        lake |= v.z >= 18;
        canal |= v.z < 10;
    }
    check(lake && canal, "both spawn waterways must be visible");
    for (float side : {-1.f, 1.f}) {
        const auto aisle = hub.movePlayer({30 * side, 1.5f, 10}, {0, 0, -24}).position;
        check(aisle.z == -14, "both buildings must be accessible on foot");
        const auto edge = hub.movePlayer({0, 18, 0}, {70 * side, 5, 70 * side}).position;
        check(std::abs(edge.x) <= 55.5f && std::abs(edge.z) <= 55.5f && edge.y <= 22,
              "a jump must stay inside the server bounds");
    }
    for (float x : {-5.5f, -2.f, 1.5f})
        for (float z : {32.f, 34.f, 37.f})
            check(std::abs(hub.confinePlayer({x, 1.5f, z}).y - 6) < .001f, "lookout deck must be level");
    Vec3 walker{0, 1.5f, 16};
    for (int step = 0; step < 400; ++step) {
        const float z = step < 200 ? 16 + (step + 1) * .1f : 16 + (399 - step) * .1f;
        const float x = z > 17 ? 4 * std::sin((z - 17) * .23f) : 0.f;
        const auto motion = hub.movePlayer(walker, {x - walker.x, -.005f, z - walker.z});
        check(motion.grounded && std::abs(motion.position.z - z) < .001f &&
              std::abs(motion.position.x - x) < .001f, "garden path must be walkable both ways");
        walker = motion.position;
        if (step == 199) {
            const auto hit = hub.raycast(walker + Vec3{0, 3, 0}, {0, -1, 0}, 4);
            check(walker.y > 4 && hit.hit && std::abs(hit.point.y - walker.y) < .001f &&
                  hub.solidAt(walker - Vec3{0, .01f, 0}) && hub.spaceFree(walker, .3f, 1.8f),
                  "hill surface and player collision must agree");
        }
    }
    Vec3 feet{26, 1.5f, 14};
    int jump = 0;
    for (auto [x, z] : {std::pair{26, 18}, {29, 20}, {32, 22}, {36, 22}, {40, 22},
                        {43, 24}, {46, 26}, {46, 30}, {46, 34}, {44, 37},
                        {41, 39}, {37, 39}, {33, 39}, {29, 39}, {26, 37},
                        {24, 34}, {24, 30}, {27, 28}, {31, 28}, {34, 30}}) {
        const float target = feet.y + (++jump % 4 == 0 ? .25f : .625f);
        const Vec3 goal{float(x), feet.y, float(z)};
        feet = hub.movePlayer(feet, (goal - feet) * .14f).position;
        const Vec3 step = (goal - feet) * (1.f / 36);
        float vertical = 6;
        for (int frame = 0; frame < 44; ++frame) {
            Vec3 delta = frame < 36 ? step : Vec3{};
            delta.y = vertical / 60;
            feet = hub.movePlayer(feet, delta).position;
            vertical -= 18.f / 60;
        }
        check(std::abs(feet.y - target) < .001f && std::abs(feet.x - x) < .01f &&
              std::abs(feet.z - z) < .01f, "spawn jump requires an upgraded pickaxe");
    }
}
void checkMetalBands(const Mine& mine) {
    const auto& vertices = mine.shellMesh().vertices;
    bool found = false, cap = false;
    for (std::size_t i = 0; i + 5 < vertices.size(); i += 6) {
        const auto& a = vertices[i + 1];
        const auto& b = vertices[i + 2];
        const int tile = int(a.v * TerrainAtlasRows) * TerrainAtlasColumns + int(a.u * TerrainAtlasColumns);
        if (tile == TerrainMetalTile && a.y == 5 && b.y == 5 && vertices[i].y == 5 &&
            std::abs(a.x - vertices[i].x) > 0 && std::abs(a.z - b.z) > 0) {
            cap = true;
            check(std::abs(a.x - vertices[i].x - 1.2f) < .001f && std::abs(a.z - b.z - 1.2f) < .001f,
                  "lamp cap must have one continuous top face");
            const float full = 1.f - 1.f / TerrainTileSize;
            check(std::abs((a.u - vertices[i].u) * TerrainAtlasColumns - full) < .001f &&
                      std::abs((a.v - b.v) * TerrainAtlasRows - full) < .001f,
                  "lamp cap must show one complete metal panel");
        }
        const float height = std::abs(a.y - b.y);
        if (tile != TerrainMetalTile || height == 0 || height >= .5f)
            continue;
        found = true;
        const float span = std::abs(a.v - b.v) * TerrainAtlasRows;
        check(std::abs(span - height * (1.f - 1.f / TerrainTileSize)) < .001f,
              "thin metal bands must crop the texture to their height");
    }
    check(cap, "missing walkway lamp cap");
    check(found, "yard needs a thin metal band for texture coverage");
}

void checkMeadow(const Mine& mine) {
    const auto& mesh = mine.shellMesh().vertices;
    auto tile = [](const Vertex& v) {
        return int(v.v * TerrainAtlasRows) * TerrainAtlasColumns + int(v.u * TerrainAtlasColumns);
    };
    std::vector<const Vertex*> grass;
    bool slope = false, flowers = false;
    for (size_t i = 0; i + 5 < mesh.size(); i += 6) {
        const auto* face = &mesh[i];
        if (tile(*face) == TerrainGrassTile) {
            grass.push_back(face);
            slope |= std::abs(face[0].y - face[2].y) > .1f;
        }
        if (tile(*face) < TerrainFlowerTile || tile(*face) >= TerrainFlowerTile + TerrainFlowerVariants)
            continue;
        flowers = true;
        const float x = (face[0].x + face[1].x) / 2, z = (face[0].z + face[1].z) / 2;
        const bool rooted = std::any_of(grass.begin(), grass.end(), [&](const Vertex* g) {
            const float u = (x - g[0].x) / (g[2].x - g[0].x);
            const float v = (z - g[0].z) / (g[2].z - g[0].z);
            if (u < 0 || u > 1 || v < 0 || v > 1)
                return false;
            const float y = g[0].y * (1 - std::max(u, v)) + g[2].y * std::min(u, v) +
                            g[u > v ? 5 : 1].y * std::abs(u - v);
            return std::abs(face[0].y - y) < .001f;
        });
        check(rooted, "each flower stem must meet the grass surface");
        i += 18; // Each sprig has four faces.
    }
    check(slope && flowers, "the mine exterior needs sloped grass and flowers");
}

void checkOreSiding(const Mine& mine) {
    const auto spawn = mine.spawn();
    const float z = mine.maximum().z + 4.f;
    const float left = spawn.x + 6, right = std::min(spawn.x + 16, mine.maximum().x + 3.5f);
    check(mine.solidAt({spawn.x + 10, 2.8f, z}) && mine.solidAt({spawn.x + 10, 3.75f, z}),
          "parked cart and ore load must be solid");
    for (float rail : {z - .8f, z + .8f}) {
        check(mine.solidAt({left + 2, 1.75f, rail}), "short siding needs both rails");
        check(mine.solidAt({left + .5f, 2.45f, rail}) && mine.solidAt({right - .5f, 2.45f, rail}),
              "each rail needs an inward-facing bumper at both ends");
    }
    // The old loop was rendered without collisions, so check the actual mesh.
    for (const auto& v : mine.shellMesh().vertices)
        if (std::abs(v.x - spawn.x) < 2 && std::abs(v.z - spawn.z) < 1)
            check(v.y <= 1.5f, "tracks must not cross the spawn path");
}

Data load(const std::filesystem::path& root) {
    Data data;
    std::ifstream mine(root / "data/mine.json"), balance(root / "data/balance.json");
    check(static_cast<bool>(mine) && static_cast<bool>(balance), "cannot read source data");
    mine >> data.mine;
    balance >> data.balance;
    return data;
}
} // namespace
int main(int argc, char** argv) {
    try {
#ifdef PRISON_SOURCE_DIR
        const std::filesystem::path root = argc > 1 ? argv[1] : PRISON_SOURCE_DIR;
#else
        const std::filesystem::path root = argc > 1 ? argv[1] : ".";
#endif
        Data full;
        full.load(root);
        checkRooftopRun(full);
        Mine shaft(full);
        prison::Json options;
        options["shaft"]["depth"] = ::Json::Int64(3000000001LL);
        options["shaft"]["condition"] = "steady";
        shaft.configure(options);
        shaft.reset(0, 1);
        finish(shaft);
        const auto shaftGeneration = shaft.generation();
        Cell cell;
        while (shaft.minedRatio() < .4 && shaft.nextTarget(cell))
            shaft.dig(cell);
        shaft.tick(20);
        check(shaft.generation() == shaftGeneration, "shaft waits beyond the normal refill threshold");
        while (shaft.minedRatio() < .75 && shaft.nextTarget(cell))
            shaft.dig(cell);
        shaft.tick(20);
        finish(shaft);
        check(shaft.generation() != shaftGeneration && shaft.remaining() == shaft.total(),
              "deep shaft floors refill before running out of blocks");
        const auto data = load(root);
        Mine mine(data);
        mine.reset(0, 0, 1234);
        check(mine.resetting(), "reset must gate gameplay");
        check(mine.dig({0, -1, 0}).empty(), "mining allowed during refill");
        check(mine.snapshot()["refill"].asBool(), "incomplete refill persisted as terrain");
        mine.step(64, 1);
        check(mine.resetting(), "refill ignored work budget");
        const auto generation = mine.generation();
        mine.reset(0);
        check(mine.generation() == generation, "duplicate reset restarted generation");
        finish(mine);
        checkMetalBands(mine);
        checkMeadow(mine);
        checkOreSiding(mine);
        check(mine.remaining() > 0, "empty initial mine");
        check(mine.width() == 25 && mine.depth() == 25 && mine.height() == 7, "source dimensions changed");
        for (int x = -12; x <= 12; ++x)
            for (int z = -12; z <= 12; ++z)
                check(!mine.blockId({x, -1, z}).empty() && !mine.blockId({x, -2, z}).empty(),
                      "top two layers must remain solid");
        const auto original = mine.snapshot();
        Mine same(data);
        same.reset(0, 0, 1234);
        finish(same);
        check(original["cells"] == same.snapshot()["cells"], "seeded generation is not deterministic");
        const auto hit = mine.raycast({0, 4, 0}, {0, -1, 0}, 6);
        check(hit.hit && hit.mineable && hit.cell.y == -1 && std::abs(hit.distance - 4.5f) < .001f,
              "raycast targets wrong surface");
        check(!mine.raycast({0, 4, 0}, {0, -1, 0}, 4).hit, "raycast exceeds reach");
        check(!mine.raycast({0, 4, 0}, {0, 0, 0}, 6).hit, "zero direction ray is invalid");
        const auto before = mine.remaining();
        check(!mine.dig(hit.cell).empty(), "surface block cannot be dug");
        check(mine.remaining() + 1 == before && mine.dig(hit.cell).empty(), "dig duplicated a block");
        check(mine.raycast({0, 4, 0}, {0, -1, 0}, 7).cell.y == -2,
              "raycast did not advance to exposed neighbour");
        check(mine.pendingChunks() > 0, "dig did not dirty geometry");
        const auto unmeshed = mine.snapshot();
        check(mine.pendingChunks() > 0, "snapshot must not rebuild dirty meshes");
        finish(mine);
        const auto saved = mine.snapshot();
        check(unmeshed == saved, "snapshot depends on rendered mesh state");
        Mine restored(data);
        check(restored.loadSnapshot(saved, 0), "valid snapshot rejected");
        check(restored.snapshot() == saved, "pending import lost original snapshot");
        finish(restored);
        check(restored.snapshot()["cells"] == saved["cells"] && restored.remaining() == mine.remaining(),
              "excavations changed across load");
        check(!restored.loadSnapshot(saved, 1), "wrong-rank snapshot accepted");
        auto damaged = saved;
        std::string bad = damaged["cells"].asString();
        bad[0] = '!';
        damaged["cells"] = bad;
        check(!restored.loadSnapshot(damaged, 0) && !restored.resetting(),
              "invalid snapshot mutated live mine");
        damaged = saved;
        damaged["palette"].append(damaged["palette"][0]);
        check(!restored.loadSnapshot(damaged, 0), "duplicate palette accepted");

        auto mixed = saved;
        mixed["palette"].append("tier_b_smooth");
        auto cells = mixed["cells"].asString();
        cells[0] = '3';
        mixed["cells"] = cells;
        Mine imported(data), resumed(data);
        check(imported.loadSnapshot(mixed, 0), "mixed tier save rejected");
        imported.setRank(1);
        check(resumed.loadSnapshot(imported.snapshot(), 1), "rank change during loading duplicated a tile");
        finish(imported);
        finish(resumed);
        check(imported.snapshot() == resumed.snapshot() && resumed.snapshot()["palette"].size() == 2,
              "overlapping imported and upgraded tiles must share one palette entry");

        Mine growing(data);
        growing.reset(0, 1, 1234);
        check(growing.width() == 26 && growing.depth() == 26, "first prestige does not expand the mine");
        growing.reset(0, MineSizePrestigeCap, 1234);
        check(growing.width() == 100 && growing.depth() == 100 && growing.height() == 49,
              "prestige 50 does not match the reference maximum");
        check(growing.spawn().z > growing.maximum().z + 3, "expanded mine swallowed the spawn pad");
        finish(growing);
        checkOreSiding(growing);
        for (int side : {-1, 1}) {
            for (int offset = 12; offset <= 49; ++offset)
                check(growing.spaceFree(growing.spawn() + Vec3{float(side * offset), 0, 0}, .3f, 1.8f),
                      "loading bays must leave the platform path clear");
        }
        check(growing.solidAt(growing.spawn() + Vec3{21.5f, .5f, 2.5f}),
              "expanded platform needs an ore display beyond the siding");
        check(!growing.dig({0, -1, 0}).empty(), "expanded mine surface cannot be dug");
        const auto largeSaved = growing.snapshot();
        Mine largeRestored(data);
        check(largeRestored.loadSnapshot(largeSaved, 0, MineSizePrestigeCap),
              "expanded mine snapshot rejected");
        finish(largeRestored);
        check(largeRestored.width() == 100 && largeRestored.snapshot()["cells"] == largeSaved["cells"],
              "expanded excavation changed after reload");
        const auto largeGeneration = largeRestored.generation();
        const auto shell = largeRestored.shellMesh().revision;
        for (int rank = 1; rank <= 25; ++rank) {
            largeRestored.setRank(rank);
            check(!largeRestored.pendingChunks() && largeRestored.generation() == largeGeneration &&
                      largeRestored.shellMesh().revision == shell && !largeRestored.resetting(),
                  "large mine rank changes must reuse existing meshes");
        }
        check(largeRestored.snapshot()["cells"] == largeSaved["cells"] &&
                  largeRestored.raycast({0, 4, 0}, {0, -1, 0}, 7).block.find("tier_z_") == 0,
              "max-size mine keeps its tunnel and targets the new tier");
        largeRestored.setProgress(25, 51);
        const auto advanced = largeRestored.snapshot();
        check(advanced["total_prestige"] == 51 && advanced["cells"] == largeSaved["cells"] &&
                  largeRestored.generation() == largeGeneration && !largeRestored.pendingChunks() &&
                  largeRestored.shellMesh().revision == shell, "prestige preserves excavation and meshes");
        Mine afterPrestige(data);
        check(afterPrestige.loadSnapshot(advanced, 25, 51), "max size prestige reloads");
        finish(afterPrestige);
        check(afterPrestige.snapshot()["cells"] == advanced["cells"], "reload keeps holes after prestige");
        const auto surface = largeRestored.chunks().back().revision;
        check(!largeRestored.chunks().back().vertices.empty(), "missing mine surface");
        largeRestored.reset(0, MineSizePrestigeCap);
        check(largeRestored.shellMesh().revision == shell &&
                  largeRestored.chunks().back().revision == surface &&
                  !largeRestored.chunks().back().vertices.empty(),
              "refill must keep the yard and visible surface while generating blocks");
        while (largeRestored.resetting() && !largeRestored.pendingChunks())
            largeRestored.step(8192, 0);
        check(largeRestored.pendingChunks() == 400, "full refill should mesh only the 20 by 20 surface");
        finish(largeRestored);
        check(largeRestored.solid({0, -1, 0}), "refill did not close the tunnel");
        auto legacy = saved;
        legacy.removeMember("minimum");
        legacy["total_prestige"] = MineSizePrestigeCap;
        check(largeRestored.loadSnapshot(legacy, 0, MineSizePrestigeCap), "legacy small mine rejected");
        finish(largeRestored);
        check(largeRestored.width() == 25 && largeRestored.snapshot()["cells"] == saved["cells"],
              "legacy login resized or refilled existing excavations");
        largeRestored.reset(0, MineSizePrestigeCap);
        check(largeRestored.width() == 100, "legacy mine failed to grow on its next reset");

        mine.reset(0, 0, 1234);
        finish(mine);
        auto landed = mine.movePlayer({0, 5, 0}, {0, -100, 0});
        check(landed.grounded && std::abs(landed.position.y + .5f) < .001f,
              "swept vertical collision tunneled");
        auto stopped = mine.movePlayer(landed.position, {100, 0, 0});
        check(stopped.position.x <= 12.201f, "swept wall collision tunneled");
        mine.dig({1, -1, 0});
        const auto edge = mine.movePlayer(landed.position, {2, -.01f, 0}, .3f, 1.8f, true);
        check(edge.grounded && edge.position.x >= .74f && edge.position.x < .8f, "sneaking stops at a hole");
        const auto slide = mine.movePlayer(edge.position, {.1f, -.01f, .1f}, .3f, 1.8f, true);
        check(slide.position.x < .8f && slide.position.z > .09f, "sneaking slides along the edge");
        check(mine.movePlayer(edge.position, {.25f, 0, 0}).position.x > .9f, "release allows walking off");
        check(mine.movePlayer(edge.position, {.25f, .1f, 0}, .3f, 1.8f, true).position.x > .9f,
              "jumping clears the sneak guard");
        mine.dig({0, -1, 0});
        check(!mine.movePlayer(edge.position, {0, -.1f, 0}, .3f, 1.8f, true).grounded,
              "sneaking cannot suspend the player after mining the supporting block");
        mine.reset(0, 0, 1234);
        finish(mine);
        auto pad = mine.movePlayer(mine.spawn(), {0, -10, 0});
        check(pad.grounded && std::abs(pad.position.y - 1.5f) < .001f, "spawn pad collision is wrong");
        prison::Json boss;
        boss["active"] = true;
        mine.setBoss(boss);
        const auto centre = mine.bossOrigin();
        check(mine.solidAt(centre + Vec3{0, 2, 0}) && mine.solidAt(centre - Vec3{0, .3f, 0}),
              "boss and platform must be solid");
        const auto below = centre - Vec3{0, 3.95f, 0};
        check(mine.spaceFree(below, .3f, 1.8f) && mine.raycast(below + Vec3{0, 1, 0}, {0,-1,0}, 8).mineable,
              "the central surface remains mineable below the platform");
        auto blocked = mine.movePlayer(centre + Vec3{0, 1.7f, 4}, {0, 0, -7});
        check(blocked.position.z > centre.z + .7f, "player tunneled through boss body");
        boss["active"] = false;
        mine.setBoss(boss);
        check(!mine.solidAt(centre + Vec3{0, 2, 0}) && !mine.solidAt(centre - Vec3{0, .3f, 0}),
              "defeated boss or platform left an invisible obstacle");
        check(mine.spawnYaw() == 0, "spawn must face toward mine");
        check(mine.enchantTargetCount("jackhammer", 1, {0, -1, 0}) == 625,
              "jackhammer layer target count incorrect");
        check(mine.enchantTargetCount("explosive", 1, {0, -1, 0}) == 4,
              "small explosive target count incorrect");
        check(mine.queueBlast({0, -1, 0}, 1), "valid blast rejected");
        const auto blastBefore = mine.remaining();
        std::size_t removed = 0;
        while (mine.pendingBlasts()) {
            auto batch = mine.advanceBlasts(2);
            check(batch.size() <= 2, "blast exceeds work budget");
            removed += batch.size();
        }
        check(removed == 6 && mine.remaining() + removed == blastBefore, "blast sphere removal is wrong");
        check(!mine.queueBlast({0, -1, 0}, 21), "invalid bomb tier accepted");
        const double oldRatio = mine.minedRatio();
        mine.applyVirtualMining(1000, mine.generation() - 1);
        check(mine.minedRatio() == oldRatio, "stale proc depleted new generation");
        mine.applyVirtualMining(mine.total() / 2, mine.generation());
        check(mine.resetRemaining() > 0, "depletion did not schedule reset");
        mine.tick(2);
        const auto timer = mine.resetRemaining();
        const auto depleted = mine.snapshot();
        mine.setRank(25);
        const auto ranked = mine.snapshot();
        check(!mine.resetting() && mine.resetRemaining() == timer &&
                  ranked["virtual_mined"] == depleted["virtual_mined"] && ranked["cells"] == depleted["cells"] &&
                  ranked["pocket_cells"] == depleted["pocket_cells"] && ranked["seed"] == depleted["seed"],
              "ranking up preserves depletion, pockets and the original refill countdown");
        mine.tick(31);
        check(mine.resetting(), "automatic reset never fired");
        finish(mine);
        const auto start = std::chrono::steady_clock::now();
        std::size_t mined = 0;
        for (int pass = 0; pass < 8; ++pass) {
            mine.reset(pass % 26, 0, 2000 + pass);
            finish(mine);
            Cell c;
            while (mined < static_cast<std::size_t>((pass + 1) * 2000) && mine.nextTarget(c)) {
                mine.dig(c);
                ++mined;
                if (mined % 128 == 0)
                    mine.step(0, 2);
            }
            finish(mine);
        }
        const auto ms =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        std::cout << "world: deterministic reset, persisted excavation, bounded meshes/blasts, raycast, "
                     "swept collision passed; "
                  << mined << " digs and 8 resets in " << ms << " ms\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "world test: " << e.what() << '\n';
        return 1;
    }
}
