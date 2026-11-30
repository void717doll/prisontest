#include "prison/bosses.hpp"
#include "prison/game.hpp"
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace prison;

namespace {
void check(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

void defeat(Game& game) {
    int hits = 0;
    while (game.state["boss"]["active"].asBool()) {
        game.tickBoss(.25);
        check(game.strikeBoss(bossWeakPart(game.state["boss"])).ok, "weak spot strike accepted");
        check(++hits <= 1000, "boss fight finishes");
    }
}

int crystals(const Game& game) {
    int count = 0;
    for (const auto& item : game.state["inventory_slots"])
        if (item.isObject() && item.get("id", "") == "crystal")
            count += item.get("count", 1).asInt();
    return count;
}
} // namespace

int main(int argc, char** argv) {
    try {
        Data data;
        data.load(argc > 1 ? argv[1] : "..");
        data.balance["bosses"]["chance"] = 1.0;
        Game game(data);
        const Vec3 position{0, 0, 0};
        check(!game.spawnBoss(position), "bosses require the pickaxe unlock");
        check(!game.spawnBoss(position, true) && !game.command("/test boss").ok,
              "development spawning requires devmode");
        check(game.command("/boss").menu == "bosses" && game.command("/bosses").menu == "bosses" &&
                  !game.command("/boss unknown").ok, "boss commands are reachable and validate syntax");
        game.state["pick_level"] = 1000;
        game.state["autominer_active"] = true;
        check(!game.spawnBoss(position), "automining cannot summon bosses");
        game.state["autominer_active"] = false;
        game.state["shaft"]["active"] = true;
        check(!game.spawnBoss(position), "bosses stay outside the shaft");
        game.state["shaft"]["active"] = false;
        check(!game.spawnBoss({std::numeric_limits<float>::quiet_NaN(), 0, 0}),
              "invalid spawn coordinates are rejected");
        check(game.spawnBoss(position) && !game.spawnBoss(position), "only one encounter can be active");
        check(game.state["boss"]["id"] == "stone" && game.state["boss"]["health"] == 120,
              "early prestige gets the stone titan");
        auto hit = raycastBoss(game.state["boss"], {-1.1f, 1.5f, 5}, {0, 0, -1}, 8);
        check(hit.part == 4 && std::abs(hit.distance - 4.6f) < .001f,
              "picking resolves the correct body part");
        const float invalid = std::numeric_limits<float>::quiet_NaN();
        check(raycastBoss(game.state["boss"], {0, 1.5f, 0}, {}, 8).part == -1 &&
                  raycastBoss(game.state["boss"], {}, {invalid, 0, -1}, 8).part == -1 &&
                  raycastBoss(game.state["boss"], {invalid, 0, 0}, {0, 0, -1}, 8).part == -1 &&
                  raycastBoss(game.state["boss"], {}, {0, 0, -1}, invalid).part == -1 &&
                  raycastBoss(game.state["boss"], {}, {0, 0, -1}, 0).part == -1,
              "invalid rays cannot target a boss");
        check(std::abs(raycastBoss(game.state["boss"], {-1.1f, 1.5f, 5}, {0, 0, -10}, 8).distance -
                       hit.distance) < .001f, "boss ray distances use normalized directions");
        check(raycastBoss(game.state["boss"], {-1.1f, 1.5f, 5}, {0, 0, -1}, 4).part == -1 &&
                  raycastBoss(game.state["boss"], {4, 1.5f, 5}, {0, 0, -1}, 8).part == -1,
              "ray reach, occlusion and parallel misses are respected");
        check(!game.strikeBoss(2).ok && game.strikeBoss(4).ok && !game.strikeBoss(4).ok,
              "only the weak part takes damage and rapid strikes are throttled");
        check(game.state["boss"]["health"] == 119, "rejected hits do not damage the boss");
        const auto health = game.state["boss"]["health"];
        game.tickBoss(1);
        game.mineBlock("tier_a_smooth", false, false, "explosive");
        check(game.state["boss"]["health"] == health, "time and enchant clearing cannot damage bosses");
        auto phase = game.state["boss"];
        phase["health"] = 80;
        check(bossWeakPart(phase) == 5, "second phase exposes the right arm");
        phase["health"] = 40;
        check(bossWeakPart(phase) == 3, "last phase exposes the head");
        Game loaded(data);
        loaded.loadSnapshot(game.snapshot());
        check(loaded.state["boss"] == game.state["boss"], "reload preserves fight health and timers");
        defeat(loaded);
        check(loaded.state["points"].asDouble() == 3 && loaded.statistic("points_earned") == 3 &&
                  loaded.statistic("bosses_defeated") == 1 && crystals(loaded) == 1,
              "victory pays exactly one point reward and crystal and records statistics");
        const auto paid = loaded.snapshot();
        check(!loaded.strikeBoss(3).ok && !loaded.claimBossReward().ok && !loaded.spawnBoss(position),
              "defeat cannot pay twice and starts the saved cooldown");
        loaded.loadSnapshot(paid);
        check(!loaded.strikeBoss(3).ok && loaded.state["points"].asDouble() == 3 && crystals(loaded) == 1,
              "completed encounters cannot pay again after reload");

        game.newWorld(true);
        game.state["total_prestige"] = 25;
        check(game.command("/test boss").menu == "boss_spawn" && game.spawnBoss(position, true),
              "devmode exposes a controlled spawn action");
        check(game.state["boss"]["id"] == "crystal" && game.state["boss"]["health"] == 180,
              "midgame bosses scale with total prestige");
        for (int slot = 1; slot < 36; ++slot) {
            prison::Json pet;
            pet["id"] = "pet";
            pet["count"] = 1;
            pet["uid"] = "boss-full-" + std::to_string(slot);
            pet["tier_id"] = "common";
            game.state["inventory_slots"][slot] = pet;
        }
        defeat(game);
        check(game.state["boss"]["crystal_reward"] == 2 && game.state["points"].asDouble() == 5,
              "full inventory keeps the crystal and still pays points once");
        loaded.loadSnapshot(game.snapshot());
        check(!loaded.claimBossReward().ok && !loaded.spawnBoss(position, true),
              "pending loot persists and cannot be overwritten by another boss");
        loaded.state["inventory_slots"][5] = prison::Json();
        check(loaded.command("/boss claim").ok && !loaded.command("/boss claim").ok &&
                  crystals(loaded) == 1 && loaded.state["points"].asDouble() == 5,
              "pending crystal can be collected only once without repaying points");

        game.newWorld(true);
        game.state["total_prestige"] = 100;
        check(game.spawnBoss(position, true) && game.state["boss"]["health"] == 240 &&
                  game.state["boss"]["id"] == "ember", "late boss difficulty has a bounded tier");
        game.state["points"] = 9e15 - 1;
        defeat(game);
        check(game.state["points"] == 9e15 && game.statistic("points_earned") == 1,
              "boss rewards respect currency cap and record only accepted points");

        game.newWorld(true);
        check(game.spawnBoss(position, true), "timeout fixture spawns");
        const auto before = game.state["boss"];
        check(!game.tickBoss(std::numeric_limits<double>::infinity()) &&
                  !game.tickBoss(-1) && game.state["boss"] == before, "invalid elapsed time is rejected");
        check(game.tickBoss(180) && !game.state["boss"]["active"].asBool() && game.state["points"].asDouble() == 0 &&
                  game.statistic("bosses_defeated") == 0 && crystals(game) == 0,
              "idle expiry pays nothing and leaves a cooldown");
        check(game.state["boss"]["cooldown"].asDouble() == 1620, "cooldown advances alongside encounter time");
        check(game.spawnBoss(position, true), "development can bypass cooldown");
        game.state["autominer_active"] = true;
        check(!game.strikeBoss(bossWeakPart(game.state["boss"])).ok && game.tickBoss(.01),
              "automining ends a fight without rewards");

        auto bad = game.snapshot();
        bad["boss"]["active"] = true;
        bad["boss"]["x"] = std::numeric_limits<double>::quiet_NaN();
        bad["boss"]["health"] = 50000;
        bad["boss"]["points"] = 9e15;
        bad["boss"]["crystal_reward"] = 1000;
        loaded.loadSnapshot(bad);
        check(!loaded.state["boss"]["active"].asBool() && loaded.state["boss"]["health"] == 120 &&
                  loaded.state["boss"]["points"] == 3 && loaded.state["boss"]["crystal_reward"] == 0,
              "malformed saved encounter cannot create invalid geometry or oversized rewards");
        std::cout << "boss encounters, targeting, rewards and persistence passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
