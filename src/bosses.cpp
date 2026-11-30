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
} // namespace

std::array<BossPart, 6> bossParts(const Json& boss) {
    const Vec3 origin{boss["x"].asFloat(), boss["y"].asFloat(), boss["z"].asFloat()};
    std::array<BossPart, 6> parts{{{{-.70f, 0, -.38f}, {-.12f, 1, .38f}},
                                   {{.12f, 0, -.38f}, {.70f, 1, .38f}},
                                   {{-.80f, 1, -.45f}, {.80f, 2.25f, .45f}},
                                   {{-.58f, 2.25f, -.52f}, {.58f, 3.25f, .52f}},
                                   {{-1.4f, .85f, -.40f}, {-.85f, 2.15f, .40f}},
                                   {{.85f, .85f, -.40f}, {1.4f, 2.15f, .40f}}}};
    for (auto& part : parts) {
        part.low = part.low + origin;
        part.high = part.high + origin;
    }
    return parts;
}

int bossWeakPart(const Json& boss) {
    const int maximum = std::max(1, boss.get("maximum", 120).asInt());
    const int phase = std::clamp((maximum - boss.get("health", maximum).asInt()) * 3 / maximum, 0, 2);
    constexpr int parts[] = {4, 5, 3};
    return parts[phase];
}

std::string bossWeakName(const Json& boss) {
    const int part = bossWeakPart(boss);
    return part == 4 ? "Left arm" : part == 5 ? "Right arm" : "Head";
}

BossHit raycastBoss(const Json& boss, Vec3 eye, Vec3 direction, float reach) {
    const float length =
        std::sqrt(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
    if (!std::isfinite(length) || length < 1e-6f || !std::isfinite(reach) || reach <= 0 ||
        !std::isfinite(eye.x) || !std::isfinite(eye.y) || !std::isfinite(eye.z))
        return {};
    direction = direction * (1 / length);
    reach = std::min(reach, 512.f);
    BossHit hit{-1, reach};
    if (!boss.get("active", false).asBool())
        return hit;
    const auto parts = bossParts(boss);
    const float origin[] = {eye.x, eye.y, eye.z}, ray[] = {direction.x, direction.y, direction.z};
    for (int i = 0; i < int(parts.size()); ++i) {
        const float low[] = {parts[i].low.x, parts[i].low.y, parts[i].low.z};
        const float high[] = {parts[i].high.x, parts[i].high.y, parts[i].high.z};
        float near = 0, far = hit.distance;
        bool intersects = true;
        for (int axis = 0; axis < 3; ++axis) {
            if (std::abs(ray[axis]) < 1e-6f) {
                if (origin[axis] < low[axis] || origin[axis] > high[axis])
                    intersects = false;
                continue;
            }
            const float a = (low[axis] - origin[axis]) / ray[axis];
            const float b = (high[axis] - origin[axis]) / ray[axis];
            near = std::max(near, std::min(a, b));
            far = std::min(far, std::max(a, b));
            if (near > far)
                intersects = false;
        }
        if (intersects && near <= hit.distance)
            hit = {i, near};
    }
    return hit;
}

void Game::loadBoss() {
    const auto& cfg = data.balance["bosses"];
    const Json old = state["boss"].isObject() ? state["boss"] : Json(::Json::objectValue);
    const auto& definition = bossDefinition(*this, old["id"].isString() ? old["id"].asString() : "");
    Json boss(::Json::objectValue);
    boss["active"] = false;
    boss["cooldown"] = savedNumber(old, "cooldown", cfg["cooldown"].asDouble());
    boss["strike_remaining"] = savedNumber(old, "strike_remaining", cfg["strike_seconds"].asDouble());
    boss["defeated"] = int(savedNumber(old, "defeated", 1000000000));
    boss["crystal_reward"] = 0;
    if (definition.isObject()) {
        for (const char* key : {"id", "label", "color", "points", "crystal_tier"})
            boss[key] = definition[key];
        boss["maximum"] = definition["health"];
        boss["health"] = int(savedNumber(old, "health", definition["health"].asInt()));
        boss["remaining"] = savedNumber(old, "remaining", cfg["duration"].asDouble());
        bool valid = true;
        for (const char* axis : {"x", "y", "z"}) {
            const bool coordinate = old[axis].isNumeric() && std::isfinite(old[axis].asDouble()) &&
                                    std::abs(old[axis].asDouble()) <= 1000;
            valid = valid && coordinate;
            boss[axis] = coordinate ? old[axis].asDouble() : 0.0;
        }
        boss["region"] = old["region"].isString() ? old["region"] : Json("");
        boss["active"] = valid && old["active"].isBool() && old["active"].asBool() &&
                          boss["health"].asInt() > 0 && boss["remaining"].asDouble() > 0 && !inShaft() &&
                          boss["region"] == state["progression"]["mine"];
        if (!boss["active"].asBool() && boss["health"].asInt() == 0 &&
            old["crystal_reward"] == definition["crystal_tier"])
            boss["crystal_reward"] = definition["crystal_tier"];
    }
    state["boss"] = std::move(boss);
}

bool Game::spawnBoss(Vec3 position, bool development) {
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
    if (!std::isfinite(position.x) || !std::isfinite(position.y) || !std::isfinite(position.z) ||
        std::max({std::abs(position.x), std::abs(position.y), std::abs(position.z)}) > 1000)
        return false;
    const Json* definition = nullptr;
    for (const auto& row : cfg["variants"])
        if (row["prestige"].asDouble() <= state["total_prestige"].asDouble())
            definition = &row;
    if (!definition)
        return false;
    for (const char* key : {"id", "label", "color", "points", "crystal_tier"})
        boss[key] = (*definition)[key];
    boss["x"] = position.x;
    boss["y"] = position.y;
    boss["z"] = position.z;
    boss["region"] = state["progression"]["mine"];
    boss["maximum"] = (*definition)["health"];
    boss["health"] = (*definition)["health"];
    boss["remaining"] = cfg["duration"];
    boss["cooldown"] = cfg["cooldown"];
    boss["strike_remaining"] = 0;
    boss["active"] = true;
    return true;
}

bool Game::tickBoss(double seconds) {
    if (!std::isfinite(seconds) || seconds <= 0)
        return false;
    auto& boss = state["boss"];
    boss["cooldown"] = std::max(0.0, boss["cooldown"].asDouble() - seconds);
    boss["strike_remaining"] = std::max(0.0, boss["strike_remaining"].asDouble() - seconds);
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

Result Game::strikeBoss(int part) {
    auto& boss = state["boss"];
    if (!boss["active"].asBool() || inShaft() || state["autominer_active"].asBool() ||
        boss["region"] != state["progression"]["mine"] || boss["strike_remaining"].asDouble() > 0 ||
        part != bossWeakPart(boss))
        return {false};
    boss["health"] = std::max(0, boss["health"].asInt() - 1);
    boss["strike_remaining"] = data.balance["bosses"]["strike_seconds"];
    if (boss["health"].asInt() > 0)
        return {};
    boss["active"] = false;
    boss["remaining"] = 0;
    boss["defeated"] = std::min(1000000000, boss["defeated"].asInt() + 1);
    addStatistic("bosses_defeated");
    const auto& definition = bossDefinition(*this, boss["id"].asString());
    const double before = state["points"].asDouble();
    state["points"] = std::min(9e15, before + definition["points"].asDouble());
    const double points = state["points"].asDouble() - before;
    addStatistic("points_earned", points);
    boss["crystal_reward"] = definition["crystal_tier"];
    const bool delivered = claimBossReward().ok;
    return {true, boss["label"].asString() + " defeated. +" + compact(points) +
                      " points. " + (delivered ? "Crystal added to your inventory."
                                              : "Collect your crystal in /boss when you have space.")};
}
} // namespace prison
