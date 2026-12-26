#include "prison/game.hpp"
#include "prison/quarry.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void near(double actual, double expected, const char* message) {
    if (std::abs(actual - expected) > std::max(1e-9, std::abs(expected) * 1e-11))
        throw std::runtime_error(message);
}
prison::Json equipped(const char* id, const char* kind, double boost, int tier = 1) {
    prison::Json value;
    value["id"] = id;
    value["boost_type"] = kind;
    value["boost"] = boost;
    value["tier"] = tier;
    value["count"] = 1;
    value["identified"] = true;
    return value;
}

void quarryUnlocks(const prison::Data& data) {
    prison::Game game(data);
    check(!game.command("/quarry").ok, "quarry styles are menu only");
    for (const auto& category : prison::quarryCategories()) {
        for (const auto& choice : prison::quarryChoices(category.id)) {
            prison::Json style;
            style[category.id] = choice.id;
            auto selected = [&](int total, int rebirths) {
                return prison::sanitizeQuarryStyle(style, total, rebirths)[category.id].asString();
            };
            check(selected(choice.prestige, choice.rebirth) == choice.id, "style locked at milestone");
            if (choice.prestige)
                check(selected(choice.prestige - 1, 0) == "classic", "early prestige unlock");
            if (choice.rebirth)
                check(selected(100000, choice.rebirth - 1) == "classic", "prestige bypassed rebirth lock");
        }
    }
    prison::Json desert;
    desert["theme"] = "desert";
    check(prison::sanitizeQuarryStyle(desert, 500, 4)["theme"] == "classic" &&
              prison::sanitizeQuarryStyle(desert, 505, 5)["theme"] == "desert",
          "desert unlocks at the fifth rebirth");
    game.state["rebirth"] = 10;
    game.state["quarry_style"]["theme"] = "willow";
    game.state["quarry_style"]["path"] = "desert";
    game.state["quarry_style"]["season"] = "christmas";
    game.state["quarry_style"]["lamps"] = "cursed";
    game.loadSnapshot(game.snapshot());
    const auto& style = game.state["quarry_style"];
    check(style["season"] == "christmas", "seasonal overlay survives reload");
    auto unknown = style;
    unknown["season"] = "unknown";
    check(prison::sanitizeQuarryStyle(unknown, 0)["season"] == "off", "invalid overlays fall back to off");
    check(style["theme"] == "willow" && style["path"] == "desert" && style["lamps"] == "classic",
          "saved styles respect total prestige and rebirth milestones independently");
}

void mineBombDrops(const prison::Data& source) {
    prison::Data data = source;
    data.systems["lucky"] = prison::Json(::Json::objectValue);
    data.systems["lucky"]["base_chance"] = 1;
    data.systems["lucky"]["chance_cap"] = 1;
    data.systems["lucky"]["cooldown_seconds"] = 0;
    data.systems["lucky"]["minebomb_weight"] = 1;
    const struct {
        double prestige;
        int tier;
    } cases[] = {{0, 1}, {1, 1}, {2, 2}, {5, 5}, {10, 10}, {19, 19}, {20, 20}, {21, 20},
                {101, 20}, {9e15, 20}};
    for (int level : {1, data.enchants["defs"]["lucky"]["max"].asInt()}) {
        for (const auto& row : cases) {
            prison::Game game(data);
            game.random.seed(12345);
            check(game.state["inventory_slots"][1]["tier"] == 1, "starter bomb stays tier one");
            game.state["inventory_slots"][1] = prison::Json();
            game.state["inventory"].removeMember("minebomb");
            game.state["total_prestige"] = row.prestige;
            game.state["prestige_level"] = std::fmod(row.prestige, 1001);
            game.state["rebirth"] = std::floor(row.prestige / 1001);
            game.state["enchants"]["lucky"] = level;
            for (int i = 0; i < 5; ++i)
                check(game.mineBlock("tier_a_smooth").ok, "bomb drop mining succeeds");
            int count = 0;
            for (const auto& slot : game.state["inventory_slots"]) {
                if (slot.get("id", "") != "minebomb")
                    continue;
                check(slot["tier"].asInt() == row.tier, "bomb tier follows total prestige up to tier twenty");
                count += slot["count"].asInt();
            }
            check(count == 5, "lucky awards every forced bomb drop");
        }
    }
}

void rampage(const prison::Data& data) {
    prison::Game game(data);
    const auto base = game.mineBlock("tier_a_smooth", false);
    check(game.state["_rampage_blocks"].asDouble() == 1 && game.state["_rampage_remaining"].asDouble() == 30,
          "direct mining starts the thirty-second idle countdown");
    near(game.rampageBonus(), 0, "rampage begins without a bonus");
    game.state["_rampage_blocks"] = 2499;
    near(game.rampageBonus(), 0, "rampage needs a complete block step");
    game.mineBlock("tier_a_smooth", false);
    near(game.rampageBonus(), .1, "two thousand five hundred blocks unlock ten percent mining rewards");
    auto boosted = game.mineBlock("tier_a_smooth", false);
    near(boosted.money, base.money * 1.1, "rampage increases accepted mining money");
    near(boosted.xp, base.xp * 1.1, "rampage increases mining experience");
    game.state["_rampage_blocks"] = 4999;
    near(game.rampageBonus(), .1, "partial steps do not increase the bonus");
    game.mineBlock("tier_a_smooth", false);
    near(game.rampageBonus(), .2, "each complete step adds another ten percent");
    game.state["_rampage_blocks"] = 49999;
    near(game.rampageBonus(), 1.9, "the last step is needed to reach the cap");
    game.mineBlock("tier_a_smooth", false);
    near(game.rampageBonus(), 2, "fifty thousand blocks reach the bonus cap");
    game.mineBlock("tier_a_smooth", false);
    check(game.state["_rampage_blocks"].asDouble() == 50000, "rampage cannot bank blocks above the bonus cap");
    const auto captured = game.captureRewardContext();
    game.tick(29);
    game.tick(120, true);
    check(game.state["_rampage_remaining"].asDouble() == 1 && game.rampageBonus() == 2,
          "pausing preserves the exact rampage countdown and bonus");
    for (const char* source : {"explosive", "jackhammer", "veinminer", "drill", "manual"})
        game.mineBlock("tier_a_smooth", false, false, source, captured);
    check(game.state["_rampage_blocks"].asDouble() == 50000 && game.state["_rampage_remaining"].asDouble() == 1,
          "enchant and synthetic blocks cannot advance rampage or refresh its timer");
    prison::Json sample;
    sample["smooth"] = "tier_a_smooth";
    sample["ore"] = "tier_a_ore";
    sample["ore_ratio"] = 0;
    game.awardBomb(20, 2, 1, captured, sample);
    check(game.state["_rampage_blocks"].asDouble() == 50000 && game.state["_rampage_remaining"].asDouble() == 1,
          "bombs cannot advance rampage or refresh its timer");
    game.finishProc(1000, 50, captured);
    check(game.state["_rampage_blocks"].asDouble() == 50000, "proc completion cannot advance rampage");
    game.tick(1);
    near(game.rampageBonus(), 1.9, "thirty idle seconds removes five percent of the bonus at its cap");
    check(game.state["_rampage_blocks"].asDouble() == 47500 && game.state["_rampage_remaining"].asDouble() == 30,
          "decay removes five percent of the streak and starts another idle interval");
    boosted = game.mineBlock("tier_a_smooth", false, false, "explosive", captured);
    near(boosted.money, base.money * 3, "queued rewards keep their original rampage bonus");
    near(boosted.xp, base.xp * 3, "queued experience keeps its captured rampage bonus after decay");
    check(game.state["_rampage_blocks"].asDouble() == 47500, "queued rewards cannot rebuild lost rampage");
    game.tick(20);
    game.mineBlock("tier_a_smooth", false);
    check(game.state["_rampage_blocks"].asDouble() == 47501 && game.state["_rampage_remaining"].asDouble() == 30,
          "direct mining rebuilds the streak and resets the idle countdown");
    game.state["_rampage_blocks"] = 4999;
    game.mineBlock("tier_a_smooth", false);
    near(game.rampageBonus(), .2, "mining earns the lost boost back");
    for (const char* source : {"explosive", "jackhammer", "veinminer", "drill"})
        game.mineBlock("tier_a_smooth", false, false, source);
    game.awardBomb(20, 2, 1, game.captureRewardContext(), sample);
    check(game.state["_rampage_blocks"].asDouble() == 5000,
          "only raw mining adds to a streak below the cap");
    game.tick(65);
    check(game.state["_rampage_blocks"].asDouble() == 4512 && game.state["_rampage_remaining"].asDouble() == 25,
          "long frames apply every idle decay and keep the remaining time");
    game.tick(36000);
    check(game.state.get("_rampage_blocks", 0).asDouble() == 0 &&
              game.state.get("_rampage_remaining", 0).asDouble() == 0,
          "fully decayed streak clears its timer");
    game.mineBlock("tier_a_smooth", false, false, "drill");
    check(game.state.get("_rampage_blocks", 0).asDouble() == 0, "enchants cannot start a new streak");
    game.mineBlock("tier_a_smooth", false);
    game.tick(30);
    check(game.state.get("_rampage_blocks", 0).asDouble() == 0, "a single raw block decays to zero");

    prison::Game oreGame(data);
    auto plain = oreGame.captureRewardContext();
    plain["token_mult"] = 2;
    plain["xp_mult"] = 3;
    auto bonus = plain;
    bonus["rampage_mult"] = 101;
    oreGame.random.seed(51);
    const auto plainOre = oreGame.mineBlock("tier_a_ore", false, false, "explosive", plain);
    oreGame.random.seed(51);
    const auto bonusOre = oreGame.mineBlock("tier_a_ore", false, false, "explosive", bonus);
    near(bonusOre.tokens, plainOre.tokens * 101, "rampage stacks with captured token multipliers");
    near(bonusOre.xp, plainOre.xp * 101, "rampage stacks with captured experience multipliers");
    near(bonusOre.money, 0, "rampage does not add money to token ores");
    for (const char* source : {"jackhammer", "veinminer"})
        near(oreGame.mineBlock("tier_a_ore", false, false, source, bonus).xp, 0,
             "rampage preserves sources that award no experience");

    plain["money_mult"] = 2;
    bonus = plain;
    bonus["rampage_mult"] = 101;
    const auto plainMoney = oreGame.mineBlock("tier_a_smooth", false, false, "explosive", plain);
    const auto bonusMoney = oreGame.mineBlock("tier_a_smooth", false, false, "explosive", bonus);
    near(bonusMoney.money, plainMoney.money * 101, "rampage stacks with captured sell multipliers");

    game.state["_rampage_blocks"] = 50000;
    game.state["_rampage_remaining"] = 30;
    game.state["autominer_time"] = 107677;
    game.state["autominer_bps"] = 10;
    near(game.autominerRuntime(), 5667, "ten bps shows only fully funded seconds");
    game.state["autominer_bps"] = 3;
    game.state["autominer_time"] = 100;
    near(game.autominerRuntime(), 20, "changing speed recalculates runtime");
    game.state["autominer_active"] = true;
    const double money = game.state["money"].asDouble();
    const int mined = game.tickAutominer(1, sample);
    check(mined == 3, "autominer fixture mines three blocks");
    near(game.state["money"].asDouble() - money, base.money * mined, "autominer receives no rampage bonus");
    check(game.state["_rampage_blocks"].asDouble() == 50000, "autominer cannot advance rampage");
    game.tick(30);
    game.tickAutominer(1, sample);
    near(game.rampageBonus(), 1.9, "automining cannot prevent rampage decay");

    prison::Game plainMiner(data), boostedMiner(data);
    boostedMiner.state["_rampage_blocks"] = 50000;
    boostedMiner.state["_rampage_remaining"] = 30;
    sample["ore_ratio"] = 1;
    for (auto* miner : {&plainMiner, &boostedMiner}) {
        miner->random.seed(51);
        miner->state["autominer_active"] = true;
        miner->state["autominer_time"] = 100;
        check(miner->tickAutominer(1, sample) == 3, "autominer mines the token ore sample");
    }
    check(plainMiner.state["tokens"].asDouble() > 0 && plainMiner.state["tokens"] == boostedMiner.state["tokens"] &&
              plainMiner.state["xp"] == boostedMiner.state["xp"],
          "active rampage does not multiply automated token or experience rewards");
    game.state["autominer_active"] = false;
    game.tick(36000);
    game.mineBlock("tier_a_smooth", false);
    prison::Game loaded(data);
    loaded.loadSnapshot(game.snapshot());
    near(loaded.rampageBonus(), 0, "rampage does not carry between world sessions");
    check(loaded.state.get("_rampage_blocks", 0) == 0 &&
              loaded.state.get("_rampage_remaining", 0) == 0,
          "loading clears both the rampage count and countdown");
    game.state["rank_index"] = 25;
    game.state["money"] = game.prestigeCost();
    check(game.prestige(true).ok && game.state["_rampage_blocks"].asDouble() == 1 &&
              game.state["_rampage_remaining"].asDouble() == 30,
          "prestiging keeps the active mining streak");
}

void salary(prison::Data data) {
    prison::Game game(data);
    near(game.enchantCost("salary", 1), 36968, "salary starting price");
    game.state["enchants"]["greed"] = 1;
    check(game.enchantCost("greed") < 240000, "second greed level stays below 240k");
    game.state["enchants"]["greed"] = 0;
    game.state["tokens"] = game.enchantCost("greed", 500);
    check(game.buyEnchant("salary", 500).ok && game.state["tokens"].asDouble() == 0,
          "salary follows greed pricing through level 500");
    game.mineBlock("tier_a_ore", false, false, "explosive");
    game.state["disabled_enchants"]["salary"] = true;
    game.mineBlock("tier_a_ore");
    near(game.state["money"].asDouble(), 0, "area clears and disabled salary pay no bonus");
    game.state["disabled_enchants"].removeMember("salary");
    game.mineBlock("tier_a_ore");
    near(game.state["money"].asDouble(), 500000, "max salary pays on ore");
    near(game.enchantProcCount("salary"), 1, "salary activation count");
    game.tick(60);
    near(game.state["mining_summary"]["money"].asDouble(), 500000, "salary appears in mining income");
    game.loadSnapshot(game.snapshot());
    check(game.state["records"]["enchant_payouts"]["money"]["enchant"] == "salary",
          "salary payout record survives reload");
    game.newWorld();
    data.balance["currency_cap"] = 10000;
    game.state["enchants"]["salary"] = 500;
    game.state["money"] = 9900;
    game.mineBlock("tier_a_ore");
    near(game.state["records"]["enchant_payouts"]["money"]["amount"].asDouble(), 100,
         "salary records only money accepted by the wallet");
}

void enchantPrestigeAndRecords(const prison::Data& data) {
    prison::Game game(data);
    for (int tier = 0; tier <= prison::Game::MaxEnchantPrestige; ++tier) {
        check(game.enchantCap("token_greed") == 10000, "token greed cap stays fixed");
        game.state["tokens"] = 1e30;
        check(game.buyEnchant("token_greed", 0).ok && game.enchantLevel("token_greed") == 10000 &&
                  !game.buyEnchant("token_greed", 1).ok, "max purchase stops at 10000 at every tier");
        if (tier < prison::Game::MaxEnchantPrestige)
            check(game.prestigeEnchant("token_greed").ok, "higher tier resets purchased levels");
    }
    for (const auto& key : data.enchants["order"])
        game.state["enchants"][key.asString()] = 50000;
    game.loadSnapshot(game.snapshot());
    for (const auto& key : data.enchants["order"]) {
        const auto id = key.asString();
        const int limit = data.enchants["defs"][id]["max"].asInt();
        check(game.enchantLevel(id) == (limit < 0 ? 50000 : limit), "restore original enchant caps");
    }
    check(game.enchantPrestige("token_greed") == 5, "restoring the cap preserves prestige");
    game.newWorld();
    const int cap = data.enchants["defs"]["greed"]["max"].asInt();
    game.state["enchants"]["speed"] = 2;
    game.state["enchants"]["greed"] = cap - 1;
    check(!game.prestigeEnchant("greed").ok && !game.prestigeEnchant("showoff").ok,
          "only maxed capped enchants can prestige");
    for (const char* id : {"efficiency", "speed", "haste", "jump"}) {
        const int maximum = data.enchants["defs"][id]["max"].asInt();
        game.state["enchants"][id] = maximum;
        check(!game.prestigeEnchant(id).ok && game.enchantLevel(id) == maximum,
              "utility enchants stay maxed without prestige");
    }
    game.state["enchant_prestige"]["speed"] = 1;
    game.loadSnapshot(game.snapshot());
    check(game.enchantPrestige("speed") == 1, "existing utility prestige survives loading");
    game.newWorld();
    game.state["enchants"]["speed"] = 2;
    const double base = game.boost("money");
    for (int tier = 1; tier <= prison::Game::MaxEnchantPrestige; ++tier) {
        game.state["enchants"]["greed"] = game.enchantCap("greed");
        check(game.prestigeEnchant("greed").ok && game.enchantLevel("greed") == 0 &&
                  game.enchantLevel("speed") == 2 && game.enchantPrestige("speed") == 0,
              "prestige resets only the chosen enchant");
        game.loadSnapshot(game.snapshot());
        near(game.boost("money"), base, "enchant prestige never boosts global money");
        check(game.enchantPrestige("greed") == tier, "saved enchant prestige tier");
    }
    game.state["enchants"]["greed"] = game.enchantCap("greed");
    check(!game.prestigeEnchant("greed").ok && game.enchantLevel("greed") == cap,
          "prestige cap preserves levels");
    const auto captured = game.captureRewardContext();
    game.state["disabled_enchants"]["greed"] = true;
    const auto plain = game.mineBlock("tier_a_smooth", false, false, "explosive", game.captureRewardContext());
    const auto boosted = game.mineBlock("tier_a_smooth", false, false, "explosive", captured);
    near(boosted.money, plain.money * 2.5, "greed V adds 50 percent to its own bonus on queued hits");
    near(boosted.xp, plain.xp, "greed does not change xp");
    for (const char* id : {"jackhammer", "explosive", "veinminer", "drill", "food_finder",
                           "fuel_finder", "sapphire_greed", "ruby_greed", "hyper_surge"}) {
        game.state["enchants"][id] = 100;
        const double chance = game.procChance(id);
        check(chance > 0, "active enchant has a chance to trigger");
        game.state["enchant_prestige"][id] = 1;
        near(game.procChance(id), chance * 1.1, "tier one increases activation chance");
        game.state["disabled_enchants"][id] = true;
        near(game.procChance(id), 0, "disabled enchant has no prestige effect");
    }

    game.newWorld();
    game.mineBlock("tier_a_smooth", false);
    game.tick(59);
    game.loadSnapshot(game.snapshot());
    game.awardBomb(20, 0, 0, game.captureRewardContext(), prison::Json());
    game.recordMiningIncome(100, 0);
    near(game.state["records"]["mining_minute_blocks"]["amount"].asDouble(), 21,
         "bombs count after reload and replayed money adds no blocks");
    game.tick(1);
    game.recordMiningIncome(0, 0, 2);
    near(game.state["records"]["mining_minute_blocks"]["amount"].asDouble(), 22,
         "rolling minute expires the first second");
    game.tick(60);
    game.loadSnapshot(game.snapshot());
    near(game.state["records"]["mining_minute_blocks"]["amount"].asDouble(), 22,
         "best block minute persists after the window expires");
}

void pickaxePrestige(const prison::Data& data) {
    prison::Game game(data);
    for (int prestige : {0, 1, 10, 100}) {
        game.state["parts_prestige"] = prestige;
        for (const char* kind : {"money", "token", "xp"})
            near(game.boost(kind), 1 + prestige * .01, "each completed pickaxe prestige adds one percent");
    }
    game.newWorld();
    for (const char* slot : {"head", "binding", "rod"})
        game.state["equipped_parts"][slot] = equipped("pick_part", "sell", .1);
    check(game.prestigeParts().ok, "matching parts can prestige the pickaxe");
    prison::Game restored(data);
    restored.loadSnapshot(game.snapshot());
    for (const char* kind : {"money", "token", "xp"})
        near(restored.boost(kind), 1.01, "pickaxe prestige bonus persists after the parts are consumed");
}

void tutorial(const prison::Data& data) {
    prison::Game game(data);
    check(game.state["tutorial"]["status"] == "new", "new worlds offer onboarding");
    const auto inventory = game.state["inventory_slots"];
    check(game.command("/tutorial skip").ok, "tutorial can be skipped immediately");
    game.loadSnapshot(game.snapshot());
    check(game.state["tutorial"]["status"] == "skipped" && game.state["inventory_slots"] == inventory,
          "skipping persists without taking or granting items");
    check(game.command("/tutorial restart").ok, "skipped tutorial can restart");
    game.mineBlock("tier_a_smooth", false, false, "drill");
    check(game.state["tutorial"]["mined"] == 0, "automatic blocks cannot complete the mining lesson");
    for (int i = 0; i < 10; ++i)
        game.mineBlock("tier_a_smooth", false);
    check(game.tutorialStep() == 2, "manual mining advances the lesson");
    game.tutorialEvent("inventory");
    game.loadSnapshot(game.snapshot());
    check(game.tutorialStep() == 3 && game.state["tutorial"]["status"] == "active",
          "unfinished tutorial resumes after loading");
    check(!game.buyEnchant("efficiency").ok && game.tutorialStep() == 3,
          "failed purchases cannot complete the enchant lesson");
    game.state["tokens"] = game.enchantCost("efficiency");
    check(game.buyEnchant("efficiency").ok && game.tutorialStep() == 4, "purchasing advances the lesson");
    game.state["money"] = game.rankCost(1);
    check(game.rankUp().ok && game.state["tutorial"]["status"] == "completed",
          "ranking up completes onboarding");
    game.loadSnapshot(game.snapshot());
    check(game.state["tutorial"]["status"] == "completed", "completed onboarding stays complete");
    auto legacy = game.snapshot();
    legacy.removeMember("tutorial");
    game.loadSnapshot(legacy);
    check(game.state["tutorial"]["status"] == "skipped", "old worlds are not forced into onboarding");
    game.newWorld(true);
    check(game.state["tutorial"]["status"] == "skipped", "development worlds can opt in");
}

void nativeContent(prison::Data data) {
    prison::Game game(data);
    game.state["pick_level"] = 200;
    for (int i = 0; i < 3; ++i)
        game.state["equipped_crystals"][i] = equipped("crystal", "sell", 0, 5);
    near(game.boost("money"), 1.0, "matching crystals add no resonance bonus");
    for (int i = 0; i < 3; ++i)
        game.state["equipped_crystals"][i]["boost"] = .1;
    near(game.boost("money"), 1.3, "ordinary crystal boosts remain");
    check(!game.command("/resonance").ok && !game.command("/sets").ok,
          "removed equipment menus cannot be opened");

    game.newWorld();
    data.systems["mutations"]["chance"] = 1.0;
    auto pet = equipped("pet", "exp", 0);
    pet["tier_id"] = "mythical";
    pet["required"] = 1;
    game.state["pet_data"]["hatchery"][0] = pet;
    game.tickItems(0, 1);
    const auto hatched = game.state["pet_data"]["hatchery"][0];
    check(game.petMutation(hatched).isObject(), "finished hatch rolls a mutation");
    game.tickItems(0, 10);
    check(game.state["pet_data"]["hatchery"][0] == hatched, "ready hatch cannot reroll");
    game.loadSnapshot(game.snapshot());
    check(game.state["pet_data"]["hatchery"][0]["mutation"] == hatched["mutation"],
          "mutation survives reload");
    for (int i = 1; i <= 5; ++i) {
        pet["mutation"] = i <= 2 ? "efficient" : i == 3 ? "brood" : "none";
        game.state["inventory_slots"][i] = pet;
    }
    check(game.itemAction("merge_pets").ok, "mutated pets can merge");
    check(game.state["inventory_slots"][1]["mutation"] == "efficient" &&
              game.state["inventory_slots"][1]["mutation_rolled"].asBool(),
          "merge inherits the most frequent trait without rerolling");

    pet["mutation"] = "efficient";
    for (int level : {1, 4000})
        for (int fuel : {0, 1, 2, 10, 25})
            for (int credit : {0, 95}) {
                prison::Game single(data), batch(data);
                auto robot = game.makeRobot("sell");
                robot["level"] = level;
                robot["fuel"] = fuel;
                robot["fuel_credit"] = credit;
                single.state["robot_slots"][0] = batch.state["robot_slots"][0] = robot;
                single.state["pet_data"]["active_pet"] = batch.state["pet_data"]["active_pet"] = pet;
                double total = 0;
                for (int i = 0; i < 64; ++i)
                    total += single.consumeRobotFuel(1)["money"].asDouble();
                near(batch.consumeRobotFuel(64)["money"].asDouble(), total / 64,
                     "batching cannot change powered rewards");
                check(single.state["robot_slots"] == batch.state["robot_slots"],
                      "batching cannot change remaining fuel or fractional savings");
            }

    game.loadSnapshot(game.snapshot());
    auto old = game.snapshot();
    old["guardian"]["active"] = true;
    old["equipment_sets"][0]["name"] = "old set";
    const auto inventory = old["inventory_slots"];
    game.loadSnapshot(old);
    check(!game.state.isMember("guardian") && !game.state.isMember("equipment_sets"),
          "retired encounter and equipment reference state is removed");
    check(game.state["inventory_slots"] == inventory, "removing equipment sets preserves owned items");
    game.state["devmode"] = true;
    check(!game.command("/test guardian").ok && !game.command("/guardian").ok,
          "removed guardians cannot be summoned or opened");
    check(game.command("/contracts").ok, "contracts remain available");
}

void goldenBlocks(const prison::Data& data) {
    prison::Game game(data);
    game.mineBlock("tier_a_smooth", false);
    game.tick(1);
    const double wait = game.state["golden_wait"].asDouble();
    check(wait >= 299 && wait <= 899, "golden block starts on a five to fifteen minute timer");
    game.tick(30, true);
    near(game.state["golden_wait"].asDouble(), wait, "pause keeps golden progress");
    game.state["_rampage_blocks"] = 5000;
    game.tick(29);
    game.tick(2);
    near(game.state["golden_wait"].asDouble(), wait - 2, "idle time cannot charge gold");
    game.loadSnapshot(game.snapshot());
    near(game.state["golden_wait"].asDouble(), wait - 2, "golden timer survives reload");
    game.newWorld();
    game.state["_golden_time"] = 12;
    game.state["_rush_remaining"] = 10;
    game.tick(12, true);
    check(!game.collectGoldenBlock().empty() && game.collectGoldenBlock().empty(), "collect once after pause");
    check(!game.state.isMember("secret_eclipse") && game.state["_double_ore"] == true,
          "rush discovery and fallback without area enchants");
    auto boosted = game.captureRewardContext();
    auto plain = boosted;
    plain.removeMember("double_ore");
    game.random.seed(42);
    const auto ore = game.mineBlock("tier_a_ore", false, false, "explosive", plain);
    game.random.seed(42);
    near(game.mineBlock("tier_a_ore", false, false, "explosive", boosted).tokens,
         2 * ore.tokens, "double ore applies to captured enchant drops");
    game.tick(21);
    check(!game.captureRewardContext().isMember("double_ore"), "frenzy expires");
    game.state["enchants"]["token_greed"] = 1;
    game.state["enchants"]["experienced"] = 1;
    game.mineBlock("tier_a_ore", false);
    check(game.state["_rush_blocks"] == 2, "ore pair charges twice");
    game.state["enchants"]["jackhammer"] = 1;
    game.state["enchants"]["explosive"] = 1;
    game.state["rebirth_perks"]["money"] = 3;
    game.random.seed(11);
    for (int i = 0; i < 50; ++i) {
        game.state["_golden_time"] = 12;
        game.collectGoldenBlock();
        if (i >= 8 && game.state["_frenzy_hits"] == 5)
            break;
        game.tick(31);
    }
    check(game.state["_frenzy_hits"] == 5, "money branch adds two charges");
    game.mineBlock("tier_a_smooth", false);
    check(game.state["_frenzy_hits"] == 5, "blocked queue preserves charges");
    for (int i = 0; i < 5; ++i) {
        auto strike = game.mineBlock("tier_a_smooth");
        check(strike.procs.size() == 2 && strike.procs[0].id == "jackhammer" &&
              strike.procs[1].id == "explosive", "hammer chains explosive once");
    }
    check(game.state["_frenzy_time"] == 0, "last charge ends frenzy");
    game.loadSnapshot(game.snapshot());
    check(!game.state.isMember("secret_prism"), "local mining cannot unlock cosmetics");
    auto old = game.snapshot();
    old["cape"] = 1;
    old["owned_cosmetics"]["stars"] = true;
    game.loadSnapshot(old);
    check(!game.state.isMember("cape") && !game.state.isMember("owned_cosmetics"), "ignore old cosmetics");
    check(!game.command("/tags").ok && !game.command("/playername Alex").ok, "no local cosmetics commands");
}

void permanentUpgrades(const prison::Data& data) {
    prison::Game game(data);
    check(game.command("/perks").menu == "prestige_shop" && !game.buyPermanent("token", false).ok &&
              !game.buyPermanent("xp", true).ok, "permanent bonuses require earned progress");
    game.state["total_prestige"] = 1001;
    game.state["rebirth"] = 1;
    for (const char* kind : {"money", "token", "xp"})
        near(game.boost(kind), 11.1, "one thousand prestiges and one rebirth stack once");
    game.state["rebirth"] = 0;
    game.state["total_prestige"] = 3;
    game.state["points"] = 77;
    const double base = game.boost("token");
    check(game.buyPermanent("token", false).ok && game.buyPermanent("token", false).ok &&
              game.permanentBalance(false) == 0 && !game.buyPermanent("money", false).ok,
          "shop prices rise per track");
    near(game.boost("token"), base * 1.1, "permanent shop affects mining");
    game.state["rebirth"] = 1;
    game.state["total_prestige"] = 101;
    check(game.buyPermanent("xp", true).ok && !game.buyPermanent("money", true).ok,
          "one permanent choice per rebirth");
    game.loadSnapshot(game.snapshot());
    check(game.permanentBalance(true) == 0 && game.permanentBalance(false) == 98 &&
              game.state["points"].asDouble() == 77, "permanent costs persist independently of mining points");
    near(game.boost("xp"), game.boost("money") * 1.25, "perk survives reload");
    check(game.rushDuration(3) == 60 && game.rushDuration(1) == 45, "only matching rush extends");
    near(prison::Game::shopPercent(29), 135, "shop tapers after level 25");
    for (int i = 0; i < 16; ++i) {
        game.state["playtime_seconds"] = 60 * i;
        game.recordMiningIncome(10, 20, 3);
        game.recordMiningIncome(20, 40, 5);
        game.recordEnchantPayout("greed", "money", 2);
    }
    game.loadSnapshot(game.snapshot());
    const auto& history = game.state["records"]["mining_history"];
    check(history.size() == 15 && history[0]["minute"].asInt() == 1 && history[14]["money"].asInt() == 30 &&
              history[14]["tokens"].asInt() == 60 && game.blocksPerMinute() == 8,
          "recent mining minutes are bounded and saved");
    check(game.state["records"]["enchant_totals"]["greed"]["money"].asInt() == 32,
          "enchant contributions accumulate");
    game.state["playtime_seconds"] = 960;
    check(game.blocksPerMinute() == 0, "rolling blocks expire when idle");
}

void rankRewards(const prison::Data& data) {
    prison::Game game(data);
    check(!game.rankRewardUnlocked(5) && !game.claimRankReward(5).ok,
          "prestige rewards start locked");
    game.state["money"] = 1e20;
    const auto ranks = game.rankUp(true);
    check(ranks.ok && !game.rankRewardUnlocked(5) && ranks.message.find("/rankrewards") == std::string::npos,
          "ordinary ranks do not unlock or announce prestige rewards");
    game.state["total_prestige"] = 9;
    game.state["prestige_level"] = 9;
    check(game.prestige(true).ok && game.rankRewardUnlocked(5) && !game.rankRewardUnlocked(12),
          "first milestone unlocks at p10");
    auto& slots = game.state["inventory_slots"];
    for (unsigned i = 2; i < slots.size(); ++i)
        slots[i] = slots[1];
    const double before = game.state["points"].asDouble();
    check(!game.claimRankReward(5).ok && !game.rankRewardClaimed(5) && game.state["points"].asDouble() == before,
          "full inventory leaves the rank reward available");
    slots[2] = prison::Json();
    check(game.claimRankReward(5).ok && game.state["inventory_slots"][2]["id"] == "rename_token" &&
              game.rankRewardClaimed(5) && !game.claimRankReward(5).ok && game.state["points"].asDouble() == before + 15,
          "p10 grants one rename token after freeing space");
    game.state["total_prestige"] = 25;
    game.state["prestige_level"] = 25;
    auto saved = game.snapshot();
    saved["inventory_slots"][0]["skin"] = "copper";
    game.loadSnapshot(saved);
    const auto& pick = game.state["inventory_slots"][0];
    check(pick["id"] == "pickaxe" && !pick.isMember("skin"), "legacy pickaxes load without cosmetics");
    check(game.rankRewardUnlocked(12) && !game.rankRewardClaimed(12) && game.rankRewardClaimed(5) &&
              !game.claimRankReward(5).ok,
          "reload preserves claims and unclaimed rank rewards");
    game.newWorld();
    check(!game.rankRewardClaimed(5) && !game.rankRewardUnlocked(25), "rank rewards belong to each world");
    check(game.command("/rankrewards").menu == "rank_rewards", "rank reward command opens the menu");
    game.state["settings"]["auto_rankup"] = true;
    game.state["settings"]["auto_prestige"] = true;
    game.state["money"] = 1e20;
    game.state["prestige_level"] = 1000;
    game.state["total_prestige"] = 1000;
    check(!game.rankRewardUnlocked(25), "crystal stays locked until rebirth");
    const auto result = game.autoProgression();
    check(result.ok && !result.resetMine && result.message.find("/rankrewards") != std::string::npos &&
              game.claimRankReward(12).ok && game.claimRankReward(18).ok && game.claimRankReward(25).ok,
          "automatic rebirth announces and keeps all rewards");
    check(game.state["inventory_slots"][2]["duration"] == 21600 &&
              game.state["inventory_slots"][3]["tier"] == 20 && game.state["inventory_slots"][3]["count"] == 16 &&
              game.state["inventory_slots"][4]["tier"] == 12 && game.state["points"].asDouble() == 375,
          "first cycle pays six hours, max bombs, a crafted tier crystal and points");
    game.state["total_prestige"] = 2512;
    game.state["rebirth"] = 2;
    game.state["prestige_level"] = 10;
    check(game.rankRewardPreview(25)["item"]["tier"] == 13 && game.rankRewardPreview(25)["points"].asInt() == 450,
          "second rebirth improves the crystal and points");
    auto repeated = game.snapshot();
    repeated["rank_claims"]["M"] = true;
    game.loadSnapshot(repeated);
    check(game.rankRewardPending(5) == 3 && game.rankRewardPending(12) == 1 &&
              game.rankRewardPending(25) == 1, "claims stack across rebirths and preserve legacy claims");
    check(game.claimRankReward(5).ok && game.rankRewardPending(5) == 2, "claim one cycle at a time");
    game.loadSnapshot(game.snapshot());
    check(game.rankRewardPending(5) == 2 && game.rankRewardPreview(5)["points"].asInt() == 22,
          "pending rewards survive reload at their earned value");
    game.state["total_prestige"] = 7004;
    game.state["rebirth"] = 4;
    game.state["prestige_level"] = 0;
    check(game.rankRewardPreview(25)["item"]["tier"] == 13, "unclaimed rebirth two keeps its original tier");
    check(game.claimRankReward(25).ok && game.claimRankReward(25).ok &&
              game.rankRewardPreview(25)["item"]["tier"] == 14, "rebirth four advances another tier");
    game.state["points"] = prison::MaxProgress;
    check(!game.claimRankReward(25).ok && game.rankRewardPending(25) == 1, "point cap preserves the pending reward");
}

void prestigeMax(const prison::Data& data) {
    prison::Game game(data);
    game.state["money"] = 1e30;
    check(!game.command("/prestigemax").ok, "prestigemax requires rank z");
    check(game.rankUp(true).ok, "reach z for bulk prestige");
    prison::Game single(data);
    single.loadSnapshot(game.snapshot());
    double cost = 0;
    for (int i = 0; i < 55; ++i) {
        cost += single.prestigeCost();
        check(single.prestige(true).ok, "single prestige comparison");
    }
    game.state["money"] = cost + 123;
    const auto result = game.command("/prestigemax");
    check(result.ok && result.menu.empty() && result.resetMine && game.state["prestige_level"] == 55 &&
              game.state["money"] == 123.0 && game.state["tokens"] == single.state["tokens"] &&
              game.rankRewardPending(18) == 1 && game.statistic("rankups") == single.statistic("rankups"),
          "bulk prestige matches single purchases and grows the mine once");
    check(!game.command("/prestigemax").ok, "cannot afford another prestige");
    game.state["money"] = 1e30;
    check(!game.command("/rebirth").ok, "rebirth cannot skip the prestige target");
    const auto maxed = game.command("/prestigemax");
    check(maxed.ok && !maxed.resetMine && game.state["prestige_level"] == 1000 &&
              !game.command("/prestigemax").ok && game.state["rebirth"].asDouble() == 0,
          "bulk prestige stops before rebirth and keeps max size terrain");
    const auto ready = game.snapshot();
    check(!game.command("/prestige").ok && !game.command("/rebirth 1").ok && game.snapshot() == ready,
          "only an explicit rebirth spends at the target");
    check(!game.command("/rebrith").ok, "rebirth has no misspelled alias");
    const auto bought = game.command("/rebirth");
    check(bought.ok && bought.menu.empty() && game.state["rebirth"].asInt() == 1 &&
              game.state["prestige_level"].asInt() == 0 && game.rebirthTarget() == 1500,
          "rebirth command starts the longer cycle");
}

void autoProgression(const prison::Data& data) {
    prison::Game game(data);
    game.state["money"] = 1e30;
    game.state["total_prestige"] = 49;
    game.state["prestige_level"] = 49;
    check(game.prestige(true).resetMine, "p50 expands the mine once");
    const auto next = game.prestige(true);
    check(next.ok && !next.resetMine, "p51 keeps the max size mine");
    game.newWorld();
    game.state["money"] = game.rankCost(1) + game.rankCost(2);
    check(!game.autoProgression().ok && game.state["rank_index"].asInt() == 0, "automation defaults off");
    game.state["settings"]["auto_rankup"] = true;
    game.loadSnapshot(game.snapshot());
    game.state["boss"]["active"] = true;
    check(!game.autoProgression().ok, "auto rank waits during boss fights");
    game.state["boss"]["active"] = false;
    game.state["shaft"]["active"] = true;
    check(!game.autoProgression().ok, "auto rank waits in the shaft");
    game.state["shaft"]["active"] = false;
    const auto ranks = game.autoProgression();
    check(ranks.ok && !ranks.resetMine && game.state["rank_index"].asInt() == 2 &&
              game.state["money"].asDouble() == 0 && game.statistic("rankups") == 2,
          "buy all affordable ranks at exact cost after reload");
    check(!game.autoProgression().ok, "insufficient cash does not reset the mine");
    game.state["money"] = 1e20;
    check(game.autoProgression().ok && game.state["rank_index"].asInt() == 25 &&
              !game.autoProgression().ok, "auto rank alone stops at Z");
    game.state["settings"]["auto_rankup"] = false;
    game.state["settings"]["auto_prestige"] = true;
    game.loadSnapshot(game.snapshot());
    game.state["money"] = game.prestigeCost() - 1;
    check(!game.autoProgression().ok, "auto prestige waits for full price");
    game.state["money"] = game.prestigeCost();
    check(game.autoProgression().resetMine && game.statistic("prestiges") == 1 &&
              game.state["money"].asDouble() == 0 && game.state["rank_index"].asInt() == 25,
          "auto prestige uses the normal prestige rules");
    game.state["money"] = 1e20;
    check(game.autoProgression().ok && game.state["rank_index"] == 25, "auto prestige works alone after p1");
    game.state["settings"]["auto_rankup"] = true;
    game.state["prestige_level"] = 1000;
    game.state["total_prestige"] = 1000;
    check(game.autoProgression().ok && game.statistic("rebirths") == 1 &&
              game.statistic("prestiges") == 1001 && game.state["rank_index"].asInt() == 25,
          "both switches together can buy through rebirth");
    auto old = game.snapshot();
    old["settings"].removeMember("auto_rankup");
    old["settings"]["auto_prestige"] = "yes";
    game.loadSnapshot(old);
    check(game.state["settings"]["auto_rankup"] == false && game.state["settings"]["auto_prestige"] == false,
          "old and invalid settings cannot enable spending");
}

void continuingChallenges(const prison::Data& data) {
    prison::Game game(data);
    const auto early = game.shaftFloor(256);
    game.state["total_prestige"] = 2000;
    check(game.shaftFloor(256)["points"].asInt() == 3 * early["points"].asInt(), "late shaft bonus");
    game.state["total_prestige"] = 0;
    const auto deep = game.shaftFloor(4096);
    check(early["goal"].asInt() > 2000 && deep["goal"].asInt() > early["goal"].asInt() &&
              deep["dig_scale"].asDouble() > early["dig_scale"].asDouble() &&
              deep["points"].asInt() > early["points"].asInt(), "shaft keeps scaling beyond old caps");
    game.state["total_prestige"] = 1;
    game.state["shaft"]["best_depth"] = ::Json::Int64(3000000000LL);
    prison::Json args;
    args["mine"]["seed"] = 1;
    check(game.shaftAction("start", args).ok, "shaft passes the old depth limit");
    const auto floor = game.state["shaft"]["floor"];
    game.recordShaftMining(5000);
    game.loadSnapshot(game.snapshot());
    check(game.state["shaft"]["floor"] == floor && game.state["shaft"]["progress"].asInt() == 5000,
          "a deep floor preserves its difficulty, payout and progress");
    check(game.recordShaftMining(5000) && !game.recordShaftMining(1) && game.shaftAction("next").ok,
          "a deep floor pays exactly once and permits descent");
    check(game.shaftAction("leave").ok, "return to the original mine");

    game.state["rebirth"] = 10;
    const auto old = game.contractChoices()[0];
    game.state["rebirth"] = 11;
    const auto later = game.contractChoices()[0];
    check(later["goal"].asInt() > old["goal"].asInt() && later["points"].asInt() > old["points"].asInt(),
          "rebirth ten no longer caps contract terms");
    game.state["progression"]["contracts_completed"] = 15;
    game.state["progression"]["contract_serial"] = ::Json::Int64(3000000000LL);
    const auto offer = game.contractChoices()[0];
    check(offer["goal"].asInt() > later["goal"].asInt() && game.progressionAction("contract_accept", offer).ok,
          "contract completions also raise the next offer");
    game.recordMining(10, 0, game.captureRewardContext());
    game.loadSnapshot(game.snapshot());
    const auto contract = game.state["progression"]["contract"];
    check(contract["progress"].asInt() == 10 && contract["goal"] == offer["goal"] &&
              contract["serial"].asInt64() == 3000000001LL, "accepted contract survives reload");
    auto pet = equipped("pet", "sell", .1);
    pet["pet_type"] = "Rabbit";
    pet["level"] = 1;
    game.state["inventory_slots"][1] = pet;
    const auto base = game.expeditionQuote(1);
    game.addStatistic("expeditions_completed", 5);
    const auto trip = game.expeditionQuote(1);
    check(trip["goal"].asInt() > base["goal"].asInt() && trip["points"].asInt() == 2 * base["points"].asInt() &&
              game.progressionAction("expedition_start", trip).ok, "expeditions grow after five returns");
    game.loadSnapshot(game.snapshot());
    check(game.state["progression"]["expeditions"][0]["points"] == trip["points"],
          "scaled expedition points survive reload");
}

void miningRush(const prison::Data& data) {
    prison::Game game(data);
    const auto base = game.mineBlock("tier_a_smooth", false);
    for (int kind = 1; kind <= 3; ++kind) {
        game.state["_rush_blocks"] = prison::RushBlocks - 1;
        game.mineBlock("tier_a_smooth", false, false);
        check(game.state.get("_rush_remaining", 0).asDouble() == 0, "only direct mining starts a rush");
        game.mineBlock("tier_a_smooth", false);
        game.tick(90, true);
        check(game.state["_rush_kind"].asInt() == kind && game.state["_rush_remaining"].asInt() == 45,
              "rush rotates and waits while paused");
        const auto boosted = game.mineBlock("tier_a_smooth", false);
        near(boosted.money, base.money * (kind == 1 ? 2 : 1), "money rush");
        near(boosted.xp, base.xp * (kind == 3 ? 2 : 1), "experience rush");
        const auto random = game.random;
        const auto ore = game.mineBlock("tier_a_ore", false);
        game.tick(45);
        game.random = random;
        const auto plain = game.mineBlock("tier_a_ore", false);
        near(ore.tokens, plain.tokens * (kind == 2 ? 3 : 1), "token rush");
    }
    game.newWorld();
    game.state["blocks_mined"] = 1249999;
    game.mineBlock("tier_a_smooth", false);
    check(game.state["reward_claims"]["1250000"] == true, "automatic bonuses continue beyond one million");
    const auto tokens = game.state["tokens"];
    game.loadSnapshot(game.snapshot());
    game.mineBlock("tier_a_smooth", false);
    check(game.state["tokens"] == tokens, "automatic bonuses cannot repeat on load");
}

void progressionBalance(const prison::Data& data) {
    prison::Game game(data);
    check(game.enchantCost("partfinder") == 6337 && game.enchantCost("crystalfinder") == 380,
          "finder starting prices");
    check(game.enchantCost("partfinder", 10) == 507762 && game.enchantCost("crystalfinder", 10) == 17177,
          "finder bundles apply the price increase before rounding each level");
    const auto density = game.mineUpgradeQuote("ore_density");
    check(density["money"] == 5e11 && density["points"] == 10 && density["rebirth"] == 0,
          "midgame density starts at 500b and ten points before rebirth");
    check(game.mineUpgradeQuote("pocket_size")["money"] == 2.5e12, "pockets start at 2.5t");
    game.state["money"] = 5e11;
    game.state["points"] = 10;
    check(game.itemAction("mine_upgrade", density).ok && game.state["money"] == 0.0 &&
              game.state["points"] == 0.0, "mine upgrade charges its exact quote");
    check(!game.itemAction("mine_upgrade", density).ok, "stale mine quote cannot buy the next level");
    game.loadSnapshot(game.snapshot());
    check(game.mineUpgradeQuote("ore_density")["level"] == 1, "owned upgrade survives loading");
    auto pet = equipped("pet", "sell", .1);
    pet["pet_type"] = "Rabbit";
    pet["tier_id"] = "common";
    pet["level"] = 1;
    pet["exp"] = 0;
    game.state["inventory_slots"][1] = pet;
    check(game.expeditionQuote(1)["points"] == 1, "quarry gives one point");
    game.state["inventory_slots"][1]["tier_id"] = "mythical";
    check(game.expeditionQuote(1)["points"] == 1, "rarity cannot bypass the point reduction");
    game.state["rebirth"] = 5;
    for (const auto& route : data.systems["expeditions"]["routes"])
        if (!route["species"].empty()) {
            game.state["inventory_slots"][1]["pet_type"] = route["species"][0];
            const auto quote = game.expeditionQuote(1);
            check(quote["region"] == route["id"] && quote["points"] == (route["id"] == "ember" ? 2 : 1),
                  "unlocked routes award one or two points");
        }
    check(game.itemAction("expedition_start", game.expeditionQuote(1)).ok, "start expedition");
    auto saved = game.snapshot();
    auto& trip = saved["progression"]["expeditions"][0];
    trip["points"] = 500;
    trip["materials"] = 20;
    trip["progress"] = trip["goal"];
    const auto petBefore = trip["pet"], loot = trip["loot"];
    game.loadSnapshot(saved);
    const auto loaded = game.state["progression"]["expeditions"][0];
    check(loaded["points"] == 2 && loaded["pet"] == petBefore && loaded["loot"] == loot &&
              loaded["progress"] == loaded["goal"], "old unclaimed points are capped without losing trip progress or loot");
    game.loadSnapshot(game.snapshot());
    check(game.state["progression"]["expeditions"][0] == loaded, "expedition migration is idempotent");
    prison::Json args;
    args["serial"] = loaded["serial"];
    check(game.itemAction("expedition_claim", args).ok && game.state["points"] == 2.0 &&
              !game.itemAction("expedition_claim", args).ok, "expedition pays its reduced points once");
}

void retiredContent(const prison::Data& data) {
    prison::Game game(data);
    auto old = game.snapshot();
    auto part = equipped("pick_part", "exp", .22, 4);
    part["slot"] = "head";
    part["uid"] = "stored-guardian-part";
    part["guardian_forged"] = true;
    part["specialization"] = "scholar";
    old["forge_slots"].append(part);
    old["progression"]["materials"]["guardian_core"] = 6;
    old["progression"]["materials"]["stone_shard"] = 11;
    old["progression"]["upgrades"]["crate_quality"] = 2;
    old["progression"]["upgrades"]["ore_density"] = 2;
    old["money"] = 0;
    old["points"] = 0;
    old["cleaner_settings"]["enabled"] = true;
    old["cleaner_settings"]["mode"] = "blacklist";
    old["cleaner_settings"]["default_action"] = "salvage";
    game.loadSnapshot(old);
    near(game.state["money"].asDouble(), 1e18 + 2e21, "removed crate upgrades refund money");
    check(game.state["points"].asDouble() == 8517, "materials and crate upgrade points convert once");
    check(!game.state.isMember("forge_slots") && !game.state["progression"].isMember("materials") &&
              !game.state["progression"]["upgrades"].isMember("crate_quality") &&
              game.state["progression"]["upgrades"]["ore_density"] == 2,
          "retired state is removed while other upgrades stay owned");
    int found = 0;
    for (const auto& row : game.state["inventory_slots"])
        found += row == part;
    check(found == 1, "forge returns preserve metadata and bypass filters");
    const auto migrated = game.snapshot();
    game.loadSnapshot(migrated);
    check(game.snapshot() == migrated, "loading again cannot repeat refunds or return items twice");
    check(!game.command("/forge").ok && !game.itemAction("forge").ok,
          "retired forging cannot be used through commands or actions");

    auto full = old;
    for (unsigned i = 1; i < full["inventory_slots"].size(); ++i) {
        auto item = equipped("pet", "sell", .1);
        item["uid"] = "inventory-" + std::to_string(i);
        full["inventory_slots"][i] = item;
    }
    game.loadSnapshot(full);
    check(game.state["vault_slots"][0] == part && !game.state.isMember("forge_slots"),
          "full inventory returns forge items to the vault");
    for (unsigned i = 0; i < full["vault_slots"].size(); ++i) {
        auto item = equipped("pet", "sell", .1);
        item["uid"] = "vault-" + std::to_string(i);
        full["vault_slots"][i] = item;
    }
    game.loadSnapshot(full);
    check(game.state["forge_slots"][0] == part, "full storage retains pending items");
    game.loadSnapshot(game.snapshot());
    check(game.state["forge_slots"][0] == part, "pending returns survive reload");
    game.state["inventory_slots"][8] = prison::Json();
    game.tick(1);
    check(game.state["inventory_slots"][8] == part && !game.state.isMember("forge_slots"),
          "making room returns pending items during play");
    game.state["equipped_parts"]["head"] = part;
    near(game.specializationModifiers()["xp"].asDouble(), 1.15, "owned part bonuses survive cleanup");

    auto legacy = prison::Game(data).snapshot();
    legacy["progression"]["contract"]["id"] = "caves";
    legacy["progression"]["contract"]["kind"] = "caves";
    legacy["progression"]["contract"]["region"] = "quarry";
    legacy["progression"]["contract"]["goal"] = 2;
    legacy["progression"]["contract"]["progress"] = 2;
    legacy["progression"]["contract"]["points"] = 8;
    legacy["progression"]["contract"]["materials"] = 3;
    game.loadSnapshot(legacy);
    check(game.state["points"].asDouble() == 11 && game.state["progression"]["contract"].isNull(),
          "completed retired contracts pay their accepted reward");
    game.loadSnapshot(game.snapshot());
    check(game.state["points"].asDouble() == 11, "retired contract rewards cannot repeat");
    legacy["progression"]["contract"]["progress"] = 1;
    game.loadSnapshot(legacy);
    check(game.state["points"].asDouble() == 0 && game.state["progression"]["contract"].isNull(),
          "unfinished retired contracts free the active slot");
}

void nativeEconomy(prison::Data data) {
    prison::Game game(data);
    check(game.enchantCurrency("sapphire_greed") == "tokens" && game.enchantCost("sapphire_greed") == 25000,
          "first sapphires are accessible with tokens");
    const double start = game.enchantCost("token_greed");
    double total = 0;
    const int levels = data.enchants["defs"]["sapphire_greed"]["max"].asInt();
    for (int level = 0; level < levels; ++level) {
        game.state["enchants"]["token_greed"] = level;
        const double growth = (game.enchantCost("token_greed") - start) / start;
        const double expected = std::ceil(25000 * (1 + 2.5 * growth));
        game.state["enchants"]["token_greed"] = 0;
        game.state["enchants"]["sapphire_greed"] = level;
        check(game.enchantCost("sapphire_greed") == expected, "SapphireGreed follows matching Token Greed level");
        total += expected;
    }
    game.state["enchants"]["sapphire_greed"] = 0;
    game.state["pick_level"] = 10;
    game.state["tokens"] = total;
    check(game.enchantCost("sapphire_greed", levels) == total &&
              game.buyEnchant("sapphire_greed", levels).ok && game.state["tokens"].asDouble() == 0,
          "bulk purchases charge the sum of individually rounded prices");
    game.newWorld();
    check(game.enchantCurrency("ruby_greed") == "sapphires" &&
              game.enchantCost("ruby_greed") == 3 * data.enchants["effects"]["sapphire_greed"]["amount"].asDouble(),
          "three starting sapphire drops unlock ruby mining");
    check(data.enchants["effects"]["sapphire_greed"]["chance_base"].asDouble() >
              data.enchants["effects"]["ruby_greed"]["chance_base"].asDouble(),
          "sapphires arrive more often than rubies");
    for (const char* id : {"drill", "fuel_finder", "timefinder", "jackhammer"})
        check(game.enchantCurrency(id) == "sapphires" && game.enchantCost(id) <= 1000000,
              "one starting sapphire drop covers an early upgrade");
    for (double progress : {0.0, .1, .5, .99}) {
        for (const auto& id : data.enchants["order"]) {
            const auto key = id.asString();
            if (game.enchantCurrency(key) == "tokens")
                continue;
            game.state["enchants"][key] = int(data.enchants["defs"][key]["max"].asInt() * progress);
            const double cost = game.enchantCost(key);
            check(cost > 0 && cost <= (key == "food_finder" ? 208e9 : 3e9) && game.enchantCost(key, 2) >= cost,
                  "gem prices remain attainable and increase with level");
        }
    }
    game.newWorld();
    game.state["pick_level"] = 2499;
    game.state["sapphires"] = 1e10;
    check(!game.buyEnchant("food_finder").ok, "food finder is locked until pickaxe level 2500");
    game.state["pick_level"] = 2500;
    check(game.buyEnchant("food_finder").ok && game.state["sapphires"].asDouble() == 0,
          "food finder charges ten billion sapphires");
    const auto foodEffect = data.enchants["effects"]["food_finder"];
    data.enchants["effects"]["food_finder"]["chance_base"] = 1.;
    data.enchants["effects"]["food_finder"]["chance_cap"] = 1.;
    const auto foodCount = [&] {
        int count = 0;
        for (const auto& slot : game.state["inventory_slots"])
            if (slot.get("id", "") == "pet_food")
                count += slot["count"].asInt();
        return count;
    };
    game.mineBlock("tier_a_smooth", false, false, "explosive");
    check(foodCount() == 0, "area rewards cannot roll food finder");
    game.mineBlock("tier_a_smooth");
    check(foodCount() == 1, "food finder gives ordinary pet food");
    game.state["disabled_enchants"]["food_finder"] = true;
    game.mineBlock("tier_a_smooth");
    check(foodCount() == 1, "disabled food finder cannot drop food");
    data.enchants["effects"]["food_finder"] = foodEffect;
    game.newWorld();
    auto oldSettings = game.snapshot();
    oldSettings["message_settings"].removeMember("visual_enchants");
    oldSettings["message_settings"]["visual_drill"] = true;
    game.loadSnapshot(oldSettings);
    check(game.state["message_settings"]["visual_enchants"] == true &&
              !game.state["message_settings"].isMember("visual_drill"),
          "individual visual settings migrate to one switch");
    game.state["message_settings"]["visual_enchants"] = false;
    game.loadSnapshot(game.snapshot());
    check(game.state["message_settings"]["visual_enchants"] == false, "visual off survives reload");
    game.state["pick_level"] = 5000;
    game.state["tokens"] = 1e20;
    check(!game.buyEnchant("drill").ok, "tokens cannot buy a sapphire enchant");
    game.state["sapphires"] = game.enchantCost("drill", 2);
    const auto tokens = game.state["tokens"];
    check(game.buyEnchant("drill", 0).ok && game.enchantLevel("drill") == 2,
          "sapphire buy-max uses the sapphire wallet");
    near(game.state["sapphires"].asDouble(), 0, "sapphire buy-max spends exact balance");
    check(game.state["tokens"] == tokens, "sapphire purchase never spends tokens");
    game.state["rubies"] = game.enchantCost("jackpot");
    check(game.buyEnchant("jackpot").ok && game.state["rubies"].asDouble() == 0,
          "ruby purchase charges ruby wallet");
    game.state["pick_level"] = 39;
    game.state["sapphires"] = game.enchantCost("drill", 1);
    check(!game.buyEnchant("drill").ok, "gem funding cannot bypass pick level");

    game.newWorld();
    game.state["pick_level"] = 150;
    for (const char* id : {"ruby_greed", "sapphire_greed"}) {
        game.state["enchants"][id] = 1;
        data.enchants["effects"][id]["chance_per_level"] = 1.0;
        data.enchants["effects"][id]["chance_cap"] = 1.0;
    }
    game.mineBlock("tier_a_smooth", false);
    check(game.state["rubies"].asDouble() == 1000000 && game.state["sapphires"].asDouble() == 1000000,
          "greed pays manual gems");
    const auto context = game.captureRewardContext();
    for (const char* source : {"explosive", "jackhammer", "veinminer", "drill"})
        game.mineBlock("tier_a_smooth", false, false, source, context);
    check(game.state["rubies"].asDouble() == 1000000 && game.state["sapphires"].asDouble() == 1000000,
          "proc blocks cannot mint gems");
    game.state["total_prestige"] = 3;
    game.mineBlock("tier_a_smooth", false);
    check(game.state["rubies"].asDouble() == 4090000 && game.state["sapphires"].asDouble() == 4090000,
          "prestige three stacks the 3m base with the 3 percent token bonus");
    game.state["enchants"]["sapphire_greed"] = 51;
    game.state["enchants"]["ruby_greed"] = 101;
    game.state["boosts"]["token"].append(2.0);
    game.state["_rush_kind"] = 2;
    game.state["_rush_remaining"] = 10;
    game.state["_rampage_blocks"] = 25000;
    game.state["robot_slots"][2] = game.makeRobot("token");
    game.state["robot_slots"][2]["fuel"] = 2;
    game.mineBlock("tier_a_ore", false);
    const double boosted = 3090000 * 2 * 3 * 2 * 1.001;
    near(game.state["sapphires"].asDouble(), 4090000 + boosted * 2, "SapphireGreed scales sapphire drops");
    near(game.state["rubies"].asDouble(), 4090000 + boosted * 3, "RubyGreed scales ruby drops");
    near(game.statistic("rubies_earned"), game.state["rubies"].asDouble(), "stats include gem boosts");
    check(game.state["robot_slots"][2]["fuel"] == 1, "ore and both gems share one fuel charge");

    game.newWorld();
    auto robot = game.makeRobot("sell");
    robot["fuel"] = 2;
    game.state["robot_slots"][0] = robot;
    near(game.robotMultiplier(robot), 1.001, "robot starts at 0.1 percent");
    game.tick(120);
    check(game.state["robot_slots"][0]["fuel"] == 2, "idle time cannot spend robot fuel");
    near(game.consumeRobotFuel(3)["money"].asDouble(), 1 + .001 * 2 / 3,
         "partial batches fund only covered blocks");
    check(game.state["robot_slots"][0]["fuel"] == 0, "funded fuel spent once");
    near(game.consumeRobotFuel(1)["money"].asDouble(), 1, "empty robot gives no boost");
    robot["level"] = 4000;
    near(game.robotMultiplier(robot), 5, "robot multiplier cap");
    check(game.robotFuelCost(robot) == 4, "late robots use four fuel per block");
    game.state["robot_slots"][0] = robot;
    check(game.robotUpgradeQuote(0, 1).isMember("error"), "max robot cannot be upgraded");

    robot["level"] = 99;
    robot["fuel"] = 250;
    game.state["robot_slots"][0] = robot;
    const auto upgrade = game.robotUpgradeQuote(0, 2);
    near(upgrade["rubies"].asDouble(), 2900000000.0, "robot quote scales both crossed level prices");
    near(upgrade["sapphires"].asDouble(), 200000000.0, "robot quote includes the first sapphire level");
    game.state["rubies"] = upgrade["rubies"];
    game.state["sapphires"] = upgrade["sapphires"].asDouble() - 1;
    check(game.robotUpgradeQuote(0, 0)["levels"].asInt() == 1, "max stops before unaffordable sapphire level");
    const auto beforeUpgrade = game.snapshot();
    check(!game.itemAction("robot_upgrade", upgrade).ok && game.snapshot() == beforeUpgrade,
          "insufficient sapphire upgrade cannot spend rubies or change fuel");
    game.state["sapphires"] = upgrade["sapphires"];
    check(game.robotUpgradeQuote(0, 0) == upgrade, "max accepts exact gem balances");
    auto sent = upgrade;
    sent["rubies"] = upgrade["rubies"].asInt64();
    sent["sapphires"] = upgrade["sapphires"].asInt64();
    game.state["robot_slots"][0]["fuel"] = 212;
    game.state["robot_slots"][0]["fuel_credit"] = 12;
    auto changed = sent;
    changed["rubies"] = 1;
    check(!game.itemAction("robot_upgrade", changed).ok, "robot price changes are rejected");
    check(game.itemAction("robot_upgrade", sent).ok && game.state["robot_slots"][0]["level"] == 101 &&
              game.state["robot_slots"][0]["fuel"] == 212 &&
              game.state["robot_slots"][0]["fuel_credit"] == 12,
          "network upgrade preserves live fuel and credit");
    check(!game.itemAction("robot_upgrade", sent).ok, "stale robot level is rejected");

    game.newWorld();
    auto legacy = game.snapshot();
    legacy.removeMember("gem_currency_version");
    legacy["rubies"] = 7;
    legacy["sapphires"] = 3;
    legacy["tokens"] = 50;
    game.loadSnapshot(legacy);
    near(game.state["rubies"].asDouble(), 7000000, "legacy rubies change denomination");
    near(game.state["sapphires"].asDouble(), 3000000, "legacy sapphires change denomination");
    near(game.state["tokens"].asDouble(), 50, "gem migration cannot inflate tokens");
    game.loadSnapshot(game.snapshot());
    near(game.state["rubies"].asDouble(), 7000000, "gem migration only runs once");
    game.state["rubies"] = 1e20;
    game.loadSnapshot(game.snapshot());
    near(game.state["rubies"].asDouble(), 1e20, "large gem wallets survive reload");
    legacy = game.snapshot();
    legacy.removeMember("vault_page_size");
    legacy["vault_slots"].resize(54);
    legacy["vault_slots"][0] = robot;
    auto egg = equipped("pet_egg", "exp", 0);
    egg["tier_id"] = "rare";
    legacy["vault_slots"][27] = egg;
    legacy["vault_names"][0] = "Robots";
    legacy["vault_names"][1] = "Eggs";
    game.loadSnapshot(legacy);
    check(game.vaultPages() == 2 && game.state["vault_slots"].size() == 108,
          "legacy pages expand separately");
    check(game.vaultSlots(0)[0] == robot && game.vaultSlots(1)[0] == egg && game.vaultName(1) == "Eggs",
          "vault migration retains metadata and named page ownership");
    const auto expanded = game.snapshot();
    game.loadSnapshot(expanded);
    check(game.state["vault_slots"] == expanded["vault_slots"], "vault expansion is idempotent");
}

void endgame(prison::Data data) {
    for (const auto& id : data.systems["endgame"]) {
        data.enchants["effects"][id.asString()]["chance_cap"] = 1.0;
        data.enchants["effects"][id.asString()]["chance_per_level"] = 1.0;
    }
    prison::Game game(data);
    std::vector<prison::Proc> procs;
    game.state["enchants"]["hyper_surge"] = 1;
    game.state["pick_level"] = 999;
    game.rollEndgame(procs);
    near(game.endgameMultiplier("hyper_surge"), 1, "endgame pick-level gate");
    game.state["pick_level"] = 1000;
    game.rollEndgame(procs);
    near(game.endgameMultiplier("hyper_surge"), 1.5, "surge fixed income boost");
    game.tick(3);
    game.rollEndgame(procs);
    near(game.state["endgame"]["hyper_surge"]["remaining"].asDouble(), 17,
         "active proc cannot extend itself");
    const auto timers = game.state["endgame"];
    game.loadSnapshot(game.snapshot());
    check(game.state["endgame"] == timers, "remaining effect and cooldown survive reload");
    game.tick(17);
    near(game.endgameMultiplier("hyper_surge"), 1, "surge expires");
    game.rollEndgame(procs);
    near(game.endgameMultiplier("hyper_surge"), 1, "cooldown prevents retriggering");

    game.newWorld();
    game.state["pick_level"] = 3500;
    game.state["enchants"]["rewind"] = 1;
    const auto earned = game.mineBlock("tier_a_smooth", false);
    const auto blocks = game.state["blocks_mined"];
    const double before = game.state["money"].asDouble();
    game.rollEndgame(procs);
    near(game.state["money"].asDouble(), before + earned.money, "rewind repeats original income once");
    check(game.state["blocks_mined"] == blocks, "rewind does not duplicate block rewards");
    game.state["endgame"]["rewind"]["cooldown"] = 0;
    game.rollEndgame(procs);
    near(game.state["money"].asDouble(), before + earned.money, "rewind cannot repeat a replay");
    game.mineBlock("tier_a_smooth", false);
    game.tick(9);
    const auto expired = game.state["money"];
    game.rollEndgame(procs);
    check(game.state["money"] == expired, "rewind ignores expired income");

    game.newWorld();
    game.state["pick_level"] = 5000;
    game.state["enchants"]["energizer"] = 1;
    game.state["enchants"]["overdrive"] = 1;
    data.enchants["effects"]["energizer"]["activates"] = prison::Json(::Json::arrayValue);
    data.enchants["effects"]["energizer"]["activates"].append("overdrive");
    game.rollEndgame(procs);
    near(game.endgameMultiplier("overdrive"), 2, "energizer activates an eligible owned effect");
    game.tick(1);
    game.state["endgame"]["energizer"]["cooldown"] = 0;
    game.rollEndgame(procs);
    near(game.state["endgame"]["overdrive"]["remaining"].asDouble(), 29,
         "energizer respects target cooldown");

    game.newWorld();
    game.state["pick_level"] = 5000;
    game.state["enchants"]["credit_finder"] = 1;
    game.mineBlock("tier_a_smooth", false, false, "drill");
    check(game.state["points"].asDouble() == 0, "drill cannot roll credit finder");
    game.rollEndgame(procs);
    check(game.state["points"].asDouble() == 1, "credit finder awards an existing shop point");
}
} // namespace

int main(int argc, char** argv) {
    try {
        prison::Data data;
        data.load(argc > 1 ? argv[1] : "..");
        check(prison::formatPlaytime(0) == "0 seconds" && prison::formatPlaytime(1.9) == "1 second" &&
                  prison::formatPlaytime(59.99) == "59 seconds" && prison::formatPlaytime(60) == "1 minute" &&
                  prison::formatPlaytime(3599) == "59 minutes" && prison::formatPlaytime(3600) == "1 hour" &&
                  prison::formatPlaytime(3334 * 3600 + 12) == "3,334 hours", "playtime uses whole units");
        nativeContent(data);
        goldenBlocks(data);
        permanentUpgrades(data);
        rankRewards(data);
        prestigeMax(data);
        autoProgression(data);
        continuingChallenges(data);
        miningRush(data);
        progressionBalance(data);
        retiredContent(data);
        nativeEconomy(data);
        tutorial(data);
        quarryUnlocks(data);
        mineBombDrops(data);
        rampage(data);
        pickaxePrestige(data);
        salary(data);
        enchantPrestigeAndRecords(data);
        endgame(data);
        prison::Game game(data);
        game.random.seed(12345);
        check(!game.state["devmode"].asBool(), "old and ordinary worlds must not enable developer mode");
        check(game.state["inventory_slots"].size() == 36 &&
                  game.state["inventory_slots"][0]["id"] == "pickaxe",
              "starter inventory");
        check(game.state["vault_slots"].size() == prison::VaultPageSize, "vault size");
        near(game.pickXpNeeded(1), 180, "source initial pick XP");
        near(game.pickXpNeeded(100), 13120, "source pick XP curve");
        const auto first = game.mineBlock("tier_a_smooth", false);
        near(first.money, 95, "source initial sell reward");
        near(first.xp, .8143, "experienced zero fractional XP");
        near(game.state["pick_xp"].asDouble(), .8143, "fractional XP is retained");
        check(first.procs.empty(), "disabled nested procs");
        game.state["autominer_active"] = true;
        const auto blocked = game.mineBlock("tier_a_smooth");
        check(!blocked.ok && game.state["blocks_mined"].asDouble() == 1, "manual mining while automining");
        check(game.mineBlock("tier_a_smooth", false, false).ok, "automatic mining allowed");
        game.newWorld();

        data.balance["token_drop_min"] = 100;
        data.balance["token_drop_max"] = 100;
        const auto ore = game.mineBlock("tier_a_ore", false);
        near(ore.money, 0, "token ores must not pay sell money");
        near(ore.tokens, 239, "raw token greed roll before token factor and pace");
        game.state["enchants"]["experienced"] = 1000;
        const auto experience = game.mineBlock("tier_a_smooth", false);
        near(experience.xp, 6.14 * 1.1975, "source experienced piecewise curve");
        const auto jackhammer = game.mineBlock("tier_a_smooth", false, false, "jackhammer");
        near(jackhammer.xp, 0, "jackhammer must not produce pick XP");
        const auto veinminer = game.mineBlock("tier_a_smooth", false, false, "veinminer");
        near(veinminer.xp, 0, "veinminer must not produce pick XP");

        game.newWorld();
        near(game.rankCost(1), 1500, "initial B rank cost");
        near(game.rankCost(25), 7372800000.0, "source late-rank cost floor");
        game.state["money"] = 5400;
        const auto ranks = game.rankUp(true);
        check(ranks.ok && !ranks.resetMine && game.state["rank_name"] == "C", "rankmax keeps terrain");
        near(game.state["money"].asDouble(), 0, "rankmax exact expenditure");
        game.state["money"] = 1e20;
        check(game.rankUp(true).ok, "rankmax final rank");
        const auto unconfirmed = game.prestige();
        check(unconfirmed.ok && unconfirmed.menu == "prestige_confirm" &&
                  game.state["total_prestige"].asDouble() == 0,
              "prestige confirmation no mutation");
        game.state["money"] = game.prestigeCost() + 9876;
        const auto direct = game.command("/prestige");
        check(direct.ok && direct.menu.empty(), "prestige command pays immediately without a menu");
        near(game.state["money"].asDouble(), 9876, "prestige preserves change");
        near(game.state["tokens"].asDouble(), 100000000, "first prestige token milestone");
        near(game.rankCost(1), 481, "discounted first prestige rank price");
        double combined = 2 * game.rankCost(25);
        for (int rank = 1; rank <= 25; ++rank)
            combined += game.rankCost(rank);
        game.loadSnapshot(game.snapshot());
        near(game.prestigeCost(), combined, "one quote includes every rank on reload");
        auto legacy = game.snapshot();
        legacy.removeMember("prepaid_rank");
        legacy["rank_index"] = 2;
        game.loadSnapshot(legacy);
        near(game.prestigeCost(), combined - game.rankCost(1) - game.rankCost(2), "credit existing ranks");
        check(!game.rankUp(true).ok && game.state["rank_index"] == 25, "no more manual ranks");
        game.state["rank_index"] = 25;
        game.state["prestige_level"] = 1000;
        game.state["total_prestige"] = 1000;
        game.state["money"] = 1e30;
        check(game.rebirth(true).ok && game.state["rebirth"].asDouble() == 1 &&
                  game.state["prestige_level"].asInt() == 0,
              "prestige cycle automatically rebirths");
        const double previousTokens = game.state["tokens"].asDouble();
        game.state["money"] = 1e30;
        game.state["rank_index"] = 25;
        double nextPrice = 2 * game.rankCost(25);
        for (int rank = 1; rank <= 25; ++rank)
            nextPrice += game.rankCost(rank);
        near(game.prestigeCost(), nextPrice, "combined pricing continues through rebirth");
        check(game.prestige(true).ok, "second cycle starts");
        near(game.state["tokens"].asDouble(), previousTokens + 200000000, "cycle token grant");
        check(game.rankRewardPending(20) == 1 && game.rankRewardPreview(20)["item"]["tier"] == 10,
              "p75 crystal carries into next cycle");
        check(game.rebirthTarget() == 1500, "second cycle needs p1500");
        game.state["prestige_level"] = 1000;
        game.state["total_prestige"] = 2001;
        game.state["money"] = 1e30;
        check(!game.rebirth(true).ok && game.prestige(true).ok && game.state["prestige_level"].asInt() == 1001,
              "p1000 no longer rebirths in cycle two");
        game.loadSnapshot(game.snapshot());
        check(game.state["prestige_level"].asInt() == 1001 && game.state["rebirth"].asInt() == 1 &&
              game.rankRewardPending(25) == 1, "reload preserves p1001 without a second crystal");
        const auto lateTokens = game.state["tokens"].asDouble();
        for (int i = 1001; i < 1500; ++i)
            check(game.prestige(true).ok, "advance through extended cycle");
        check(game.state["tokens"].asDouble() > lateTokens, "late prestige payouts continue past p1000");
        check(game.rebirth(true).ok && game.state["prestige_level"].asInt() == 0 && game.state["rebirth"].asInt() == 2 &&
              game.rebirthTarget() == 2000 && game.state["total_prestige"].asInt() == 2502 &&
              game.rankRewardPending(25) == 2, "second rebirth returns to p0 and raises target again");
        game.state["total_prestige"] = 9e15;
        check(std::isfinite(game.rankCost(25)) && game.rankCost(25) == 9e33,
              "extreme progression cost saturates before pow overflow");

        game.newWorld();
        check(!game.buyEnchant("experienced").ok, "enchant unlock gate");
        game.state["pick_level"] = 8500;
        game.state["tokens"] = 9e33;
        game.state["rubies"] = 9e15;
        game.state["sapphires"] = 9e15;
        game.state["enchants"]["fortune"] = 249;
        const double ordinary = game.enchantCost("fortune");
        game.state["enchants"]["fortune"] = 250;
        check(game.enchantCost("fortune") > ordinary && game.enchantCost("fortune") < ordinary * 1.02,
              "fortune pricing stays smooth past level 250");
        check(game.buyEnchant("fortune", 20000).ok && game.enchantLevel("fortune") == 10000,
              "Fortune 10000 cap");
        check(!game.buyEnchant("fortune").ok, "cannot exceed enchant maximum");
        for (const auto& id : data.enchants["order"]) {
            if (id.asString() == "fortune")
                continue;
            const auto wallet = game.enchantCurrency(id.asString());
            game.state[wallet] = game.enchantCost(id.asString());
            check(game.buyEnchant(id.asString()).ok, "catalogue enchant purchase");
        }
        game.newWorld();
        game.state["tokens"] = game.enchantCost("efficiency", 3);
        check(game.buyEnchant("efficiency", 0).ok && game.enchantLevel("efficiency") == 3,
              "Buy Max exact prefix affordability");

        game.newWorld();
        game.state["pick_level"] = 24;
        game.state["equipped_crystals"].append(equipped("crystal", "sell", .5));
        near(game.boost("money"), 1, "locked crystal must not boost");
        game.state["pick_level"] = 25;
        check(game.crystalSlots() == 1, "first crystal unlock");
        near(game.boost("money"), 1.5, "source fractional crystal boost");
        game.state["equipped_parts"]["head"] = equipped("pick_part", "cash boost", .2);
        game.state["parts_prestige"] = 3;
        near(game.boost("money"), 1.73, "parts plus crystal additive source bonus");
        game.state["pick_level"] = 5000;
        check(game.crystalSlots() == 14, "all fourteen crystal slots unlock");
        game.state["pet_data"]["active_pet"] = equipped("pet", "money", 0);
        game.state["pet_data"]["active_pet"]["base_boost_pct"] = 10;
        game.state["pet_data"]["active_pet"]["level"] = 1;
        near(game.boost("money"), 1.903, "pet percent is separate multiplicative bonus");
        prison::Json timed;
        timed["amount"] = 3;
        timed["remaining"] = 2;
        game.state["boosts"]["money"].append(timed);
        timed["amount"] = 2;
        timed["remaining"] = 20;
        game.state["boosts"]["money"].append(timed);
        near(game.boost("money"), 5.709, "highest timed multiplier only");
        near(game.activeMultiplier("sell").amount, 3, "timer shows sell multi without equipment bonus");
        near(game.activeMultiplier("money").remaining, 2, "timer follows strongest active multi");
        game.tick(3);
        near(game.boost("money"), 3.806, "expired timed boost removed");
        near(game.activeMultiplier("money").remaining, 17, "weaker multi keeps its own countdown");
        for (const char* slot : {"head", "binding", "rod"})
            game.state["equipped_parts"][slot] = equipped("pick_part", "sell", .1, 4);
        check(game.prestigeParts().ok && game.state["parts_prestige"].asInt() == 4,
              "parts prestige uses its own tier");
        check(game.state["equipped_parts"]["head"].isNull(), "parts prestige consumes equipment");

        game.newWorld();
        game.state["enchants"]["fortune"] = 3;
        const double upgradePrice = game.enchantCost("fortune", 1);
        game.state["disabled_enchants"]["fortune"] = true;
        game.loadSnapshot(game.snapshot());
        check(game.activeEnchantLevel("fortune") == 0 && game.enchantLevel("fortune") == 3 &&
                  !game.captureRewardContext()["enchants"].isMember("fortune"),
              "disabled enchants stay owned and inactive after loading");
        near(game.enchantCost("fortune", 1), upgradePrice, "disabled upgrades retain their price");
        game.state["blocks_mined"] = 49;
        game.mineBlock("tier_a_smooth", false);
        near(game.state["money"].asDouble(), 5095, "50 block milestone money");
        near(game.state["tokens"].asDouble(), 2500, "50 block milestone tokens");
        game.tick(60);
        near(game.state["mining_summary"]["money"].asDouble(), 5095, "one minute summary includes milestone");
        near(game.state["mining_summary"]["blocks"].asDouble(), 1, "summary counts this minute only");
        near(game.state["_summary_blocks"].asDouble(), 0, "summary resets the block counter");
        game.state["money"] = game.state["tokens"] = data.balance["currency_cap"];
        game.state["blocks_mined"] = 9999;
        game.mineBlock("tier_a_smooth", false);
        near(game.state["_summary_money"].asDouble(), 0, "capped milestone cash is excluded");
        near(game.state["_summary_tokens"].asDouble(), 0, "capped milestone tokens are excluded");
        near(game.state["points"].asDouble(), 1, "mined block point boundary");
        game.state["pick_xp"] = 1e30;
        const int before = game.state["pick_level"].asInt();
        game.tick(.01);
        check(game.state["pick_level"].asInt() - before == 32, "XP level catchup bounded per frame");

        game.newWorld();
        game.state["parts_prestige"] = 3;
        data.enchants["effects"]["partfinder"]["blocks_per_drop_base"] = 1;
        data.enchants["effects"]["partfinder"]["blocks_per_drop_min"] = 1;
        game.mineBlock("tier_a_smooth", false);
        bool tier4 = false;
        for (const auto& row : game.state["inventory_slots"])
            if (row.isObject() && row["id"] == "pick_part")
                tier4 = row["tier"].asInt() == 4;
        check(tier4, "parts finder drops current parts prestige tier");

        game.newWorld();
        game.state["money"] = -1;
        const auto beforeInvalid = game.snapshot();
        check(!game.rankUp().ok && game.snapshot() == beforeInvalid,
              "invalid rank transaction leaves state untouched");
        game.state["tokens"] = std::numeric_limits<double>::infinity();
        check(!game.buyEnchant("efficiency").ok, "nonfinite token purchase rejected");

        game.newWorld();
        game.state["pet_data"]["hatchery"].append(equipped("pet", "sell", .1));
        game.state["pet_data"]["hatchery"][0]["required"] = 25000;
        game.state["pet_data"]["hatchery"][0]["progress"] = 0;
        game.state["pet_data"]["hatchery"][0]["ready"] = false;
        for (int n = 0; n < 10; ++n)
            game.mineBlock("tier_a_smooth", false, false, "jackhammer");
        near(game.state["pet_data"]["hatchery"][0]["progress"].asDouble(), 0,
             "proc hatchery progress waits for completion");
        game.finishProc(10, 1);
        near(game.state["pet_data"]["hatchery"][0]["progress"].asDouble(), 11,
             "proc awards virtual plus compressed hatchery progress");
        near(game.state["blocks_mined"].asDouble(), 10, "compressed terrain does not double-pay block count");

        prison::Json broken;
        broken["devmode"] = "yes";
        broken["money"] = -12;
        broken["tokens"] = std::numeric_limits<double>::infinity();
        broken["pick_level"] = "bad";
        broken["inventory_slots"] = "bad";
        broken["equipped_parts"] = 8;
        broken["boosts"] = false;
        broken["pet_data"] = "bad";
        broken["cleaner_settings"] = 12;
        broken["mine_state"]["preserve_me"] = 1;
        broken["future_extension"]["value"] = 7;
        broken["parts_prestige"] = 1e100;
        game.loadSnapshot(broken);
        check(!game.state["devmode"].asBool(), "string devmode rejected");
        near(game.state["money"].asDouble(), 0, "negative save currency clamped");
        near(game.state["tokens"].asDouble(), 0, "nonfinite save currency rejected");
        check(game.state["pick_level"].asInt() == 1 && game.state["inventory_slots"].size() == 36,
              "malformed nested save normalized");
        check(game.snapshot()["future_extension"]["value"] == 7 &&
                  game.snapshot()["mine_state"]["preserve_me"] == 1,
              "unknown metadata and mine excavation preserved");
        std::cout << "game progression, rewards, source formulas, and snapshot checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "game_test: " << error.what() << '\n';
        return 1;
    }
}
