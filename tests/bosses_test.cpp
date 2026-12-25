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
        const auto reward = game.mineBlock("tier_a_smooth", false);
        check(reward.bossMessage.empty() == game.state["boss"]["active"].asBool(),
              "only the last block announces the win");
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
        // random finder drops would otherwise count as extra boss crystals.
        game.random.seed(42);
        check(!game.spawnBoss(), "bosses require the pickaxe unlock");
        check(!game.spawnBoss(true) && !game.command("/test boss").ok,
              "development spawning requires devmode");
        check(game.command("/boss").menu == "bosses" && game.command("/bosses").menu == "bosses" &&
                  !game.command("/boss unknown").ok, "boss commands are reachable and validate syntax");
        game.state["pick_level"] = 1000;
        game.state["autominer_active"] = true;
        check(!game.spawnBoss(), "automining cannot summon bosses");
        game.state["autominer_active"] = false;
        game.state["shaft"]["active"] = true;
        check(!game.spawnBoss(), "bosses stay outside the shaft");
        game.state["shaft"]["active"] = false;
        check(game.spawnBoss() && !game.spawnBoss(), "only one encounter can be active");
        check(game.state["boss"]["id"] == "stone" && game.state["boss"]["health"] == 120,
              "early prestige gets the stone titan");
        game.mineBlock("tier_a_smooth", false);
        game.mineBlock("tier_a_ore", false);
        check(game.state["boss"]["health"] == 118, "each direct break counts even within a single tick");
        const auto health = game.state["boss"]["health"];
        game.tickBoss(1);
        game.mineBlock("tier_a_smooth", false, false, "explosive");
        check(game.state["boss"]["health"] == health, "time and enchant clearing cannot damage bosses");
        game.mineBlock("tier_a_ore", false, false, "drill");
        game.finishProc(200, 20, game.captureRewardContext());
        check(game.state["boss"]["health"] == health, "drill and virtual blocks cannot damage bosses");
        Game loaded(data);
        loaded.random.seed(42);
        loaded.loadSnapshot(game.snapshot());
        check(loaded.state["boss"] == game.state["boss"], "reload preserves fight health and timers");
        defeat(loaded);
        check(loaded.state["points"].asDouble() == 3 && loaded.statistic("points_earned") == 3 &&
                  loaded.statistic("bosses_defeated") == 1 && crystals(loaded) == 1,
              "victory pays exactly one point reward and crystal and records statistics");
        const auto paid = loaded.snapshot();
        check(loaded.mineBlock("tier_a_smooth", false).bossMessage.empty() && !loaded.claimBossReward().ok && !loaded.spawnBoss(),
              "defeat cannot pay twice and starts the saved cooldown");
        loaded.loadSnapshot(paid);
        check(loaded.mineBlock("tier_a_smooth", false).bossMessage.empty() && loaded.state["points"].asDouble() == 3 && crystals(loaded) == 1,
              "completed encounters cannot pay again after reload");

        game.newWorld(true);
        game.state["total_prestige"] = 25;
        check(game.command("/test boss").menu == "boss_spawn" && game.spawnBoss(true),
              "devmode exposes a controlled spawn action");
        check(game.state["boss"]["id"] == "crystal" && game.state["boss"]["health"] == 185,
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
        check(!loaded.claimBossReward().ok && !loaded.spawnBoss(true),
              "pending loot persists and cannot be overwritten by another boss");
        loaded.state["inventory_slots"][5] = prison::Json();
        check(loaded.command("/boss claim").ok && !loaded.command("/boss claim").ok &&
                  crystals(loaded) == 1 && loaded.state["points"].asDouble() == 5,
              "pending crystal can be collected only once without repaying points");

        game.newWorld(true);
        game.state["total_prestige"] = 100;
        check(game.spawnBoss(true) && game.state["boss"]["health"] == 260 &&
                  game.state["boss"]["id"] == "ember", "late boss difficulty has a bounded tier");
        game.state["points"] = 9e15 - 1;
        defeat(game);
        check(game.state["points"] == 9e15 && game.statistic("points_earned") == 1,
              "boss rewards respect currency cap and record only accepted points");

        game.newWorld(true);
        game.state["total_prestige"] = 4500;
        check(game.spawnBoss(true) && game.state["boss"]["id"] == "eclipse", "late boss unlock");
        defeat(game);
        check(game.state["points"] == 77.0 && crystals(game) == 1, "late boss payout");

        game.newWorld(true);
        game.state["total_prestige"] = 5000;
        game.state["rebirth"] = 2;
        for (int i = 0; i < 240; ++i)
            game.mineBlock("tier_a_smooth", false);
        check(game.spawnBoss(true) && game.state["boss"]["maximum"] == 909 &&
                  game.state["boss"]["crystal_tier"] == 11, "prestige, rebirth and direct pace stack");
        game.state["total_prestige"] = 6000;
        game.tickBoss(.25);
        game.mineBlock("tier_a_smooth", false);
        loaded.loadSnapshot(game.snapshot());
        check(loaded.state["boss"] == game.state["boss"], "scaled fight stays fixed across progression and reload");
        check(game.tickBoss(180), "scaled fight expires");
        game.state["playtime_seconds"] = 31;
        for (int i = 0; i < 240; ++i)
            game.mineBlock("tier_a_smooth", false, false, "explosive");
        check(game.spawnBoss(true) && game.state["boss"]["maximum"] == 732,
              "expired hits and explosive clears cannot inflate speed");
        game.newWorld(true);
        check(game.spawnBoss(true), "timeout fixture spawns");
        const auto before = game.state["boss"];
        check(!game.tickBoss(std::numeric_limits<double>::infinity()) &&
                  !game.tickBoss(-1) && game.state["boss"] == before, "invalid elapsed time is rejected");
        check(game.tickBoss(180) && !game.state["boss"]["active"].asBool() && game.state["points"].asDouble() == 0 &&
                  game.statistic("bosses_defeated") == 0 && crystals(game) == 0,
              "idle expiry pays nothing and leaves a cooldown");
        check(game.state["boss"]["cooldown"].asDouble() == 1620, "cooldown advances alongside encounter time");
        check(game.spawnBoss(true), "development can bypass cooldown");
        game.state["autominer_active"] = true;
        check(!game.mineBlock("tier_a_smooth", false).ok && game.tickBoss(.01),
              "automining ends a fight without rewards");

        auto bad = game.snapshot();
        bad["boss"]["active"] = true;
        bad["boss"]["health"] = 50000;
        bad["boss"]["points"] = 9e15;
        bad["boss"]["crystal_reward"] = 1000;
        loaded.loadSnapshot(bad);
        check(!loaded.state["boss"]["active"].asBool() && loaded.state["boss"]["health"] == 120 &&
                  loaded.state["boss"]["points"] == 3 && loaded.state["boss"]["crystal_reward"] == 0,
              "malformed saved encounter cannot create invalid health or oversized rewards");
        std::cout << "boss encounters, mining, rewards and persistence passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
