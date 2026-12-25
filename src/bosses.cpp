#include "prison/bosses.hpp"
#include "prison/game.hpp"

namespace prison {
namespace {
double savedNumber(const Json& object, const char* key, double maximum) {
    const auto& value = object[key];
    return value.isNumeric() && std::isfinite(value.asDouble()) ? std::clamp(value.asDouble(), 0.0, maximum)
                                                                : 0;
}

const Json& bossDefinition(const Game& game, const std::string& id) {
    for (const auto& row : game.data.balance["bosses"]["variants"])
        if (row["id"] == id)
            return row;
    static const Json empty;
    return empty;
}
int extraHealth(const Json& state, double speed) {
    const double prestige = state["total_prestige"].asDouble();
    const double rebirth = state["rebirth"].asDouble();
    // keep progression within the three-minute fight and count only part of a fast miner's pace.
    const double progression = 180 * prestige / (prestige + 800) + 100 * rebirth / (rebirth + 4);
    return int(std::round(progression + 45 * std::max(0., speed - 4)));
}

void setEncounter(Json& boss, const Json& definition, int extra) {
    for (const char* key : {"id", "label", "color"})
        boss[key] = definition[key];
    const int base = definition["health"].asInt();
    boss["maximum"] = base + extra;
    boss["points"] = int(std::round(definition["points"].asDouble() * (base + extra) / base));
    boss["crystal_tier"] = definition["crystal_tier"].asInt() + extra / 120;
}
} // namespace

const std::array<BossPart, 7>& bossParts() {
    static constexpr std::array<BossPart, 7> parts{{{{-.70f, 0, -.38f}, {-.12f, 1, .38f}},
                                   {{.12f, 0, -.38f}, {.70f, 1, .38f}},
                                   {{-.80f, 1, -.45f}, {.80f, 2.25f, .45f}},
                                   {{-.58f, 2.25f, -.52f}, {.58f, 3.25f, .52f}},
                                   {{-1.4f, .85f, -.40f}, {-.85f, 2.15f, .40f}},
                                   {{.85f, .85f, -.40f}, {1.4f, 2.15f, .40f}},
                                   {{-1.85f, -.45f, -1.45f}, {1.85f, 0, 1.45f}}}};
    return parts;
}

void Game::loadBoss() {
    directHits_.clear();
    const auto& cfg = data.balance["bosses"];
    const Json old = state["boss"].isObject() ? state["boss"] : Json(::Json::objectValue);
    const auto& definition = bossDefinition(*this, old["id"].isString() ? old["id"].asString() : "");
    Json boss(::Json::objectValue);
    boss["active"] = false;
    boss["cooldown"] = savedNumber(old, "cooldown", cfg["cooldown"].asDouble());
    boss["defeated"] = int(savedNumber(old, "defeated", 1000000000));
    boss["crystal_reward"] = 0;
    if (definition.isObject()) {
        // restore the original difficulty and recalculate loot instead of trusting saved payouts.
        const int base = definition["health"].asInt();
        const int maximum = old["maximum"].isInt() ? old["maximum"].asInt() : base;
        const int extra = maximum >= base && maximum <= base + extraHealth(state, 30) ? maximum - base : 0;
        setEncounter(boss, definition, extra);
        boss["health"] = int(savedNumber(old, "health", base + extra));
        boss["remaining"] = savedNumber(old, "remaining", cfg["duration"].asDouble());
        const bool valid = old["health"].isInt() && old["health"].asInt() <= base + extra;
        boss["region"] = old["region"].isString() ? old["region"] : Json("");
        boss["active"] = valid && old["active"].isBool() && old["active"].asBool() &&
                          boss["health"].asInt() > 0 && boss["remaining"].asDouble() > 0 && !inShaft() &&
                          boss["region"] == state["progression"]["mine"];
        if (!boss["active"].asBool() && boss["health"].asInt() == 0 &&
            old["crystal_reward"] == boss["crystal_tier"])
            boss["crystal_reward"] = boss["crystal_tier"];
    }
    state["boss"] = std::move(boss);
}

bool Game::spawnBoss(bool development) {
    const auto& cfg = data.balance["bosses"];
    auto& boss = state["boss"];
    if (inShaft() || state["autominer_active"].asBool() || boss["active"].asBool() ||
        boss.get("crystal_reward", 0).asInt() > 0)
        return false;
    if (development) {
        if (!state["devmode"].asBool())
            return false;
    } else if (state["pick_level"].asInt() < cfg["required_pickaxe_level"].asInt() ||
               boss["cooldown"].asDouble() > 0 ||
               std::generate_canonical<double, 53>(random) >= cfg["chance"].asDouble())
        return false;
    const Json* definition = nullptr;
    for (const auto& row : cfg["variants"])
        if (row["prestige"].asDouble() <= state["total_prestige"].asDouble())
            definition = &row;
    if (!definition)
        return false;
    const double now = state["playtime_seconds"].asDouble();
    while (!directHits_.empty() && directHits_.front() <= now - 30)
        directHits_.pop_front();
    setEncounter(boss, *definition, extraHealth(state, directHits_.size() / 30.));
    boss["region"] = state["progression"]["mine"];
    boss["health"] = boss["maximum"];
    boss["remaining"] = cfg["duration"];
    boss["cooldown"] = cfg["cooldown"];
    boss["active"] = true;
    return true;
}

bool Game::tickBoss(double seconds) {
    if (!std::isfinite(seconds) || seconds <= 0)
        return false;
    auto& boss = state["boss"];
    boss["cooldown"] = std::max(0.0, boss["cooldown"].asDouble() - seconds);
    if (!boss["active"].asBool())
        return false;
    boss["remaining"] = std::max(0.0, boss["remaining"].asDouble() - seconds);
    if (boss["remaining"].asDouble() > 0 && !inShaft() &&
        boss["region"] == state["progression"]["mine"] && !state["autominer_active"].asBool())
        return false;
    boss["active"] = false;
    return true;
}

Result Game::claimBossReward() {
    if (submit)
        return submit("claimBossReward", {});
    auto& boss = state["boss"];
    const int tier = boss.get("crystal_reward", 0).asInt();
    if (tier <= 0)
        return {false, "No boss crystal to collect."};
    Json crystal;
    crystal["id"] = "crystal";
    crystal["count"] = 1;
    crystal["tier"] = tier;
    crystal["identified"] = false;
    if (!giveItem(crystal))
        return {false, "Free an inventory slot to collect your boss crystal.", "bosses"};
    boss["crystal_reward"] = 0;
    return {true, "Collected a T" + std::to_string(tier) + " boss crystal.", "bosses"};
}

std::string Game::mineBossBlock() {
    auto& boss = state["boss"];
    if (inShaft() || boss["region"] != state["progression"]["mine"])
        return {};
    boss["health"] = boss["health"].asInt() - 1;
    if (boss["health"].asInt() > 0)
        return {};
    boss["active"] = false;
    boss["remaining"] = 0;
    boss["defeated"] = std::min(1000000000, boss["defeated"].asInt() + 1);
    addStatistic("bosses_defeated");
    const double before = state["points"].asDouble();
    state["points"] = std::min(9e15, before + boss["points"].asDouble());
    const double points = state["points"].asDouble() - before;
    addStatistic("points_earned", points);
    boss["crystal_reward"] = boss["crystal_tier"];
    const bool delivered = claimBossReward().ok;
    return boss["label"].asString() + " defeated. +" + compact(points) +
                      " points. " + (delivered ? "Crystal added to your inventory."
                                              : "Collect your crystal in /boss when you have space.");
}
} // namespace prison
