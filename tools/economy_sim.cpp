#include "prison/game.hpp"
#include "prison/world.hpp"
#include "../src/items_internal.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace prison;

namespace {
// the mean includes the chance of a normal (1x) block when fortune misses.
double fortuneMean(int level) {
    return 1 + double(level) * (level + 1) / (2 * (level + 2));
}

void invest(Game& game, bool automatic, bool mixed) {
    for (const std::string id : {"efficiency", "token_greed", "fortune", "sapphire_greed",
                                 "experienced", "explosive", "jackhammer", "greed"}) {
        if (!mixed && id == "explosive")
            continue;
        if (automatic && (id == "jackhammer" || id == "sapphire_greed" || id == "efficiency"))
            continue;
        if (game.state["pick_level"].asInt() < game.data.enchants["defs"][id]["required_pickaxe_level"].asInt())
            continue;
        const int target = id == "efficiency" ? 5 : game.data.enchants["defs"][id]["max"].asInt();
        if (game.enchantLevel(id) >= target)
            continue;
        const double budget = game.state[game.enchantCurrency(id)].asDouble() * (id == "efficiency" ? 1 : .45);
        int n = 1;
        if (game.enchantCost(id) > budget)
            continue;
        while (n * 2 <= target - game.enchantLevel(id) && game.enchantCost(id, n * 2) <= budget)
            n *= 2;
        const auto purchase = game.buyEnchant(id, n);
        if (!purchase.ok)
            throw std::runtime_error(id + " " + purchase.message);
    }
}

void simulate(const Data& data, int cycles, int hits, const std::string& mode) {
    const bool automatic = mode == "auto";
    const bool mixed = mode == "mixed";
    Game game(data);
    auto& s = game.state;
    s["autominer_bps"] = 10;
    const auto& b = data.balance;
    double elapsed = 0, cycleTime = 0, rampHits = 0;
    double session = 0;
    int crystals = 0;
    for (int p = 0; s["rebirth"].asInt() < cycles; ++p) {
        const int cycle = s["rebirth"].asInt() + 1;
        if (s["prestige_level"].asInt() == 0)
            cycleTime = 0;
        const auto bounds = mineBounds(data, p);
        const int width = bounds.maximum.x - bounds.minimum.x + 1;
        double duration = 0, last = 0;
        for (int rank = s["rank_index"].asInt(); rank <= 25; ++rank) {
            const double price = rank == 25 ? game.prestigeCost() : game.rankCost(rank + 1);
            while (s["money"].asDouble() < price) {
                invest(game, automatic, mixed);
                const auto ctx = game.captureRewardContext();
                const int efficiency = game.enchantLevel("efficiency");
                const double capacity = efficiency ? (2 + efficiency * efficiency) / .28 : 1 / .48;
                const double speed = automatic ? hits : std::min<double>(hits, capacity);
                const int explosive = game.enchantLevel("explosive");
                const int neighbours = explosive >= 2500 ? 124 : explosive >= 250 ? 26 : 4;
                // mixed sessions catch half the golden blocks, with no spawns during a frenzy.
                const bool hammer = game.activeEnchantLevel("jackhammer") > 0;
                const double strikeShare = hammer || explosive ? .5 : 0;
                const int charges = 3 + game.skill("money", 2) + game.skill("money", 3);
                const double interval = 1200 * speed + (1 - strikeShare) * 20 * speed + strikeShare * charges;
                const double forced = mixed ? strikeShare * charges / interval : 0;
                const double doubleOre = mixed ? (1 - strikeShare) * 20 * speed / interval : 0;
                const double hammerChance = hammer ? forced + (1 - forced) * game.procChance("jackhammer") : 0;
                const double chain = hammer ? hammerChance : forced;
                const double blastChance = explosive ? chain + (1 - chain) * game.procChance("explosive") : 0;
                const double blasts = blastChance * neighbours * .7;
                const double blocks = 1 + blasts + hammerChance * width * width * .7;
                const double ore = rank == 25 ? .24 : std::min(.24, .06 + .0016 * (rank + p));
                s["_rampage_remaining"] = 1;
                s["_rampage_blocks"] = rampHits;
                const double ramp = automatic ? 1 : 1 + game.rampageBonus();
                const double chargeRate = game.enchantLevel("token_greed") && game.enchantLevel("experienced")
                                              ? speed * (1 + ore) : speed;
                const double rotation = 3 * RushBlocks / chargeRate + game.rushDuration(1) +
                                        game.rushDuration(2) + game.rushDuration(3);
                const double rush = automatic ? 0 : RushSeconds / rotation;
                const double moneyRush = automatic ? 0 : game.rushDuration(1) / rotation;
                const double sell = data.mine["blocks"][rank * 2]["sell_value"].asDouble();
                const int greed = game.enchantLevel("greed"), token = game.enchantLevel("token_greed");
                const double money = (1 - ore) * blocks * sell * b["mine_sell_value_multiplier"].asDouble() *
                    ctx["money_mult"].asDouble() * ctx["pace_money"].asDouble() * fortuneMean(game.enchantLevel("fortune")) *
                    (greed ? 1 + std::min(1., .05 + greed * .008) : 1) * ramp * (1 + moneyRush);
                const double tokens = (1 + doubleOre) * ore * blocks * (b["token_drop_min"].asDouble() + b["token_drop_max"].asDouble()) *
                    (1 + .02 * token) * fortuneMean(std::min(250, token * 2)) * ctx["token_mult"].asDouble() *
                    ctx["pace_token"].asDouble() * ramp * (1 + 2 * rush);
                const int exp = game.enchantLevel("experienced");
                const double xp = ctx["xp_mult"].asDouble() * ctx["pace_xp"].asDouble() *
                    (exp ? 1 + std::min(7., .028 * std::min(exp, 100) + .0026 * std::clamp(exp - 100, 0, 900) +
                        .0008 * std::max(0, exp - 1000)) : .68) *
                    ramp * (1 + rush) * (1 + blasts);
                if (!(money > 0))
                    throw std::runtime_error("no money from smooth stone");
                const double needed = std::ceil((price - s["money"].asDouble()) / money);
                const double batch = std::min(std::max(100., rampHits * .15), std::max(1., needed));
                s["money"] = std::min(b["currency_cap"].asDouble(), s["money"].asDouble() + std::floor(batch * money));
                s["tokens"] = std::min(b["currency_cap"].asDouble(), s["tokens"].asDouble() + std::floor(batch * tokens));
                const int sapphire = game.enchantLevel("sapphire_greed");
                if (sapphire) {
                    const auto& gem = data.enchants["effects"]["sapphire_greed"];
                    const double rate = std::min(gem["chance_cap"].asDouble(),
                        gem["chance_base"].asDouble() + sapphire * gem["chance_per_level"].asDouble());
                    const double amount = gem["amount"].asDouble() * (1 + std::floor(std::log2(1 + p))) *
                        (1 + .02 * (sapphire - 1)) * ctx["token_mult"].asDouble() * ramp * (1 + 2 * rush);
                    s["sapphires"] = std::min(b["currency_cap"].asDouble(),
                        s["sapphires"].asDouble() + std::floor(rate * batch * amount));
                }
                double progress = s["pick_xp"].asDouble() + xp * batch;
                int level = s["pick_level"].asInt();
                while (level < 10000 && progress >= game.pickXpNeeded(level))
                    progress -= game.pickXpNeeded(level++);
                s["pick_level"] = level;
                s["pick_xp"] = progress;
                rampHits += batch;
                session += batch / speed;
                if ((mixed || mode == "sessions") && session >= 1800) {
                    rampHits = std::floor(rampHits * std::pow(.95, 30));
                    session -= 1800;
                }
                duration += batch / speed;
                if (rank == 25)
                    last += batch / speed;
            }
            if (rank < 25 && !game.rankUp(false).ok)
                throw std::runtime_error("rank failed");
        }
        if (!game.prestige(true).ok)
            throw std::runtime_error("prestige failed");
        while (game.buyPermanent("money", false).ok) {}
        game.buyPermanent("money", true);
        if (mixed || mode == "crystals") {
            for (int i = 0; i < int(data.ranks.size()); ++i) {
                if (!game.rankRewardPending(i) || data.ranks[i]["reward"]["id"] != "crystal")
                    continue;
                const auto reward = game.rankRewardPreview(i)["item"];
                if (!game.claimRankReward(i).ok)
                    throw std::runtime_error("crystal claim failed");
                const auto range = item_detail::boostRange(reward["tier"].asInt(), "crystal");
                if (!game.crystalSlots())
                    continue;
                const char* types[] = {"token", "sell", "exp"};
                auto& slot = s["equipped_crystals"][crystals % game.crystalSlots()];
                slot["boost_type"] = mixed ? types[crystals % 3] : "sell";
                ++crystals;
                slot["boost"] = (range.first + range.second) / 200;
            }
        }
        elapsed += duration;
        cycleTime += duration;
        std::cout << mode << ',' << hits << ',' << p + 1 << ',' << cycle
                  << ',' << duration << ',' << last << ',' << cycleTime << ',' << elapsed << ','
                  << game.enchantLevel("fortune") << ',' << game.enchantLevel("jackhammer") << ','
                  << s["pick_level"].asInt() << ','
                  << (automatic ? duration * game.autominerTickCost() : 0) << '\n';
    }
}
} // namespace

int main(int argc, char** argv) {
    Data data;
    data.load(argc > 1 ? argv[1] : ".");
    const int cycles = argc > 2 ? std::stoi(argv[2]) : 10;
    std::cout << "mode,hits_per_second,prestige,rebirth,seconds,z_seconds,cycle_seconds,"
                 "total_seconds,fortune,jackhammer,pick_level,automine_seconds_spent\n";
    if (cycles < 1 || cycles > 1000)
        throw std::invalid_argument("choose 1 to 1000 rebirths");
    simulate(data, cycles, 6, "manual");
    simulate(data, cycles, 15, "manual");
    simulate(data, cycles, 10, "auto");
    simulate(data, cycles, 6, "sessions");
    simulate(data, cycles, 6, "crystals");
    simulate(data, cycles, 6, "mixed");
}
