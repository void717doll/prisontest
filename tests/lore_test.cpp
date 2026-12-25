#include "prison/lore.hpp"
#include <iostream>
#include <stdexcept>

using namespace prison;
namespace {
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
bool same(Color a, Color b) {
    return std::abs(a.r - b.r) < .001 && std::abs(a.g - b.g) < .001 && std::abs(a.b - b.b) < .001;
}
std::string plain(const LoreLine& line) {
    std::string result;
    for (const auto& span : line)
        result += span.text;
    return result;
}
LoreLine find(const std::vector<LoreLine>& lines, const std::string& prefix) {
    for (const auto& line : lines)
        if (plain(line).rfind(prefix, 0) == 0)
            return line;
    throw std::runtime_error("missing lore: " + prefix);
}
} // namespace

int main(int argc, char** argv) {
    try {
        Data data;
        data.load(argc > 1 ? argv[1] : "..");
        Game game(data);
        game.newWorld(true);
        const Color white{1, 1, 1, 1};
        prison::Json assets, message;
        assets["miner"]["slot"] = "tag";
        assets["miner"]["label"] = "Miner";
        assets["miner"]["colors"].append("#9fe1b9");
        assets["ez"]["slot"] = "tag";
        assets["ez"]["label"] = "EZ";
        assets["ez"]["colors"].append("#62f3ff");
        assets["ez"]["colors"].append("#c383ff");
        message["role"] = "Developer";
        message["rank"] = "P1";
        message["tag"] = "ez";
        message["name"] = "Alex";
        message["text"] = "hello";
        const auto developer = multiplayerChat(message, assets);
        check(plain(developer) == "[Developer] [P1] [EZ] Alex: hello" &&
              !same(developer[developer.size() - 5].color, developer[developer.size() - 4].color) &&
              same(developer[developer.size() - 2].color, white), "developer chat preserves tag gradient");
        message["role"] = "Moderator";
        message["rank"] = "R2";
        message["tag"] = "miner";
        const auto moderator = multiplayerChat(message, assets);
        check(plain(moderator) == "[Moderator] [R2] [Miner] Alex: hello" &&
              !same(developer.front().color, moderator.front().color) &&
              !same(moderator[1].color, moderator[9].color), "yellow moderator gradient");
        message["role"] = prison::Json();
        message["rank"] = "C";
        check(plain(multiplayerChat(message, assets)) == "[C] [Miner] Alex: hello", "no empty role prefix");
        message["tag"] = "";
        check(plain(multiplayerChat(message, assets)) == "[C] Alex: hello", "unequipped tag");
        message["text"] = "check [ITEM] out! [brag] [unknown]";
        message["item"]["name"] = "Minebomb";
        message["item"]["count"] = 2;
        message["inventory"].append(message["item"]);
        const auto shares = multiplayerChat(message, assets);
        check(plain(shares) == "[C] Alex: check [Minebomb] (x2) out! [Alex's Inventory] [unknown]" &&
                  shares[1].link == ChatLink::Player && shares[1].text == "Alex" &&
                  shares[3].link == ChatLink::Item && shares[5].link == ChatLink::Inventory &&
                  shares.back().link == ChatLink::None, "inline shares preserve surrounding chat and links");
        message["item"]["name"] = "Prison Tool (P1)";
        message["item"]["count"] = 1;
        message["text"] = "[item][inv][Inventory]";
        check(plain(multiplayerChat(message, assets)) ==
                  "[C] Alex: [Prison Tool (P1)][Alex's Inventory][Alex's Inventory]", "adjacent share aliases");
        message.removeMember("item");
        message["text"] = "[item]";
        const auto empty = multiplayerChat(message, assets);
        check(plain(empty) == "[C] Alex: [Empty hand]" && empty.back().link == ChatLink::None,
              "empty hand has no tooltip");
        const auto gradient = namedText("&#005155&lc&#075657&lh&r!", white);
        check(plain(gradient) == "ch!" && gradient.size() == 3 && gradient[0].style.bold &&
                  gradient[1].style.bold && !gradient[2].style.bold &&
                  same(gradient[0].color, hexColor("#005155")) &&
                  same(gradient[1].color, hexColor("#075657")) && same(gradient[2].color, white),
              "minecraft gradients must retain per-letter colours and reset formatting");
        const auto legacyName = namedText("&a&l&o&n&mTool&f Plain", white);
        check(plain(legacyName) == "Tool Plain" && legacyName[0].style.bold && legacyName[0].style.italic &&
                  legacyName[0].style.underline && legacyName[0].style.strikethrough &&
                  !legacyName[1].style.bold,
              "minecraft style codes must apply and reset on a new colour");
        const auto bungeeName = namedText("&x&1&2&3&4&5&6&lHex", white);
        check(plain(bungeeName) == "Hex" && same(bungeeName[0].color, hexColor("#123456")) &&
                  bungeeName[0].style.bold,
              "bungee hex gradients must render as one colour code");
        check(plainName("§a§lGreen§r & unknown &#bad") == "Green & unknown &#bad",
              "section-sign codes and literal invalid markup must stay consistent");
        prison::Json earnings;
        earnings["blocks"] = 125;
        earnings["money"] = 1850000;
        earnings["tokens"] = 159910000;
        const auto summary = miningSummaryText(data, earnings);
        check(summary.size() == 3 && plain(summary[0]) == "[1m] Money +1,850,000" &&
                  plain(summary[1]) == "Tokens +159,910,000" && plain(summary[2]) == "Blocks mined +125" &&
                  same(summary[0][1].color, {.3f, .9f, .3f, 1}) &&
                  same(summary[1][1].color, currencyColor(data, "tokens")),
              "minute summary labels and groups each mining total");
        earnings["rubies"] = 1200;
        earnings["sapphires"] = 25;
        earnings["points"] = 3;
        const auto extras = miningSummaryText(data, earnings);
        check(extras.size() == 6 && plain(extras[3]) == "Rubies +1,200" &&
                  plain(extras[4]) == "Sapphires +25" && plain(extras[5]) == "Points +3",
              "optional totals use the game's wallet labels and fit the six chat rows");
        auto rank = nextRankText(game);
        check(rank[0].text == "B" && same(rank[0].color, hexColor("#6aa9ff")),
              "next rank B uses the blue of its mine");
        check(rank.size() == 4 && same(rank[1].color, white) && same(rank[3].color, white) &&
                  same(rank[2].color, hexColor("#ff5555")),
              "unaffordable rank price stays red inside white brackets");
        game.state["money"] = game.rankCost(1);
        check(same(nextRankText(game)[2].color, hexColor("#55ff55")),
              "exactly enough money makes the rank price green");
        Game finalRank(data);
        finalRank.newWorld(true);
        finalRank.state["rank_index"] = 24;
        const auto lastLetter = nextRankText(finalRank);
        check(lastLetter[0].text == "Z" && same(lastLetter[0].color, hexColor("#e1979f")),
              "next rank Z uses the rose of its mine");
        finalRank.state["rank_index"] = 25;
        finalRank.state["prestige_level"] = 1;
        finalRank.state["total_prestige"] = 1;
        const double price = finalRank.prestigeCost();
        finalRank.state["money"] = price - 1;
        const auto quote = nextRankText(finalRank);
        check(same(quote[0].color, white), "next prestige matches the white sidebar prestige");
        check(plain(quote) == "P2 [" + compact(price) + "]" && same(quote[2].color, hexColor("#ff5555")),
              "rank Z shows the next prestige with its unaffordable price");
        finalRank.state["money"] = price;
        check(same(nextRankText(finalRank)[2].color, hexColor("#55ff55")), "affordable prestige price turns green");
        finalRank.state["prestige_level"] = data.balance["prestiges_per_rebirth"].asInt() - 1;
        check(nextRankText(finalRank)[0].text == "R1", "show the next rebirth at the cycle boundary");
        const auto greed = currencyText(data, "Token Greed: 1075.", white);
        for (const auto& span : greed)
            if (span.text.find_first_not_of(' ') != std::string::npos)
                check(same(span.color, currencyColor(data, "tokens")),
                      "token greed label and value must share a color");
        for (const std::string text : {"Rubys: 13.00M   Sapphires: 0",
                                       "Sapphires: 0   Rubys: 13.00M",
                                       "13.00M Rubys and 0 Sapphires"}) {
            const auto line = currencyText(data, text, white);
            check(plain(line) == text, "currency formatting preserves the text");
            for (const auto& span : line) {
                if (span.text == "13.00M")
                    check(same(span.color, currencyColor(data, "rubies")),
                          "ruby balance must not inherit the next currency's colour");
                if (span.text == "0")
                    check(same(span.color, currencyColor(data, "sapphires")),
                          "sapphire balance keeps its own colour");
            }
        }
        prison::Json item;
        item["id"] = "crystal";
        item["tier"] = 2;
        auto title = itemTitle(game, item, white);
        check(title.size() == 2 && title[0].text == "T2 " && same(title[0].color, hexColor("#969696")) &&
                  same(title[1].color, white),
              "tier color must be brightened without tinting the whole title");
        check(!same(tierColor(12), tierColor(13)) && !same(tierColor(13), tierColor(14)),
              "higher tiers must keep distinct source colors");
        item["id"] = "pet_egg";
        item["tier_id"] = "common";
        title = itemTitle(game, item, white);
        check(title[0].text == "Common" && same(title[0].color, hexColor("#44c767")) &&
                  title[1].text == " Egg" && same(title[1].color, white),
              "egg rarity color leaks into suffix");
        item["id"] = "pet";
        item["tier_id"] = "overpowered";
        item["pet_color"] = "#123456";
        check(same(itemTitle(game, item, white)[0].color, hexColor("#123456")), "pet name ignores pet color");
        const auto rarity = find(itemLoreLines(game, item, white), "Rarity: ");
        check(rarity.size() > 3 && !same(rarity[1].color, rarity[2].color), "pet rarity gradient lost");

        item = prison::Json();
        item["id"] = "pickaxe";
        game.state["parts_prestige"] = 3;
        game.state["pick_custom_name"] = "<&#ff0000;>Red &#00ff00Green";
        title = itemTitle(game, item, white);
        check(plain(title) == "Red Green (P4)", "rename color codes displayed as text");
        check(same(title[0].color, hexColor("#ff0000")) && same(title[1].color, hexColor("#00ff00")) &&
                  same(title[3].color, tierColor(4)),
              "rename and prestige need independent colors");
        game.state["pick_custom_name"] = "[color=red]literal";
        check(plain(itemTitle(game, item, white)) == "[color=red]literal (P4)",
              "metadata interpreted as markup");
        game.state["pick_xp"] = game.pickXpNeeded(1) / 2;
        game.state["enchants"]["efficiency"] = 3;
        auto lines = itemLoreLines(game, item, white);
        auto meter = find(lines, "Level: ");
        check(meter[1].text == "||||||" && meter[2].text == "||||||" &&
                  same(meter[1].color, hexColor("#55ff55")) && same(meter[2].color, hexColor("#ff5555")),
              "pickaxe progress meter lost its green and red segments");
        auto enchant = find(lines, "Efficiency:");
        check(enchant[0].color.r > enchant[3].color.r && same(enchant[1].color, hexColor("#555555")),
              "enchant label, separator and value need separate colors");
        game.state["enchant_label_color"] = "#102030";
        game.state["enchant_value_color"] = "#304050";
        enchant = find(itemLoreLines(game, item, white), "Efficiency:");
        check(same(enchant[0].color, hexColor("#102030")) && same(enchant[3].color, hexColor("#304050")),
              "custom enchant colors ignored");
        game.state["enchant_prestige"]["efficiency"] = 5;
        game.state["enchants"]["efficiency"] = 100;
        enchant = find(itemLoreLines(game, item, white), "Efficiency V:");
        check(plain(enchant) == "Efficiency V: MAX" && same(enchant[0].color, hexColor("#102030")) &&
                  same(enchant[3].color, hexColor("#304050")), "prestige preserves custom enchant colors");
        game.state["message_settings"]["show_max_enchant_label"] = false;
        check(plain(find(itemLoreLines(game, item, white), "Efficiency V:")) == "Efficiency V: 100",
              "prestige respects numeric level display");
        game.state["enchant_prestige"]["efficiency"] = 4;
        game.state["enchants"]["efficiency"] = 0;
        check(plain(find(itemLoreLines(game, item, white), "Efficiency IV:")) == "Efficiency IV: 0",
              "prestige stays visible after resetting the level");
        game.state["enchant_prestige"].removeMember("efficiency");
        game.state["enchants"]["efficiency"] = 3;
        game.state["enchant_colors_enabled"] = false;
        enchant = find(itemLoreLines(game, item, white), "Efficiency:");
        check(!same(enchant[0].color, hexColor("#102030")), "enchantcolor off retains custom color");

        game.state["pick_level"] = 100;
        prison::Json crystal;
        crystal["id"] = "crystal";
        crystal["tier"] = 12;
        crystal["boost_type"] = "token";
        crystal["boost"] = 45.43;
        game.state["equipped_crystals"][1] = crystal;
        crystal["tier"] = 2;
        crystal["boost_type"] = "exp";
        crystal["boost"] = .2;
        game.state["equipped_crystals"][2] = crystal;
        const auto arrow = find(itemLoreLines(game, item, white), "> 4543% Token Boost");
        check(arrow.size() == 2 && arrow[0].text == "> " && same(arrow[0].color, tierColor(12)),
              "crystal tiers remain hidden by default");
        lines = itemLoreLines(game, item, white, true);
        const auto tier = find(lines, "T12 > 4543% Token Boost");
        check(tier.size() == 3 && tier[0].text == "T12 " && same(tier[0].color, tierColor(12)) &&
                  tier[1].text == "> " && same(tier[1].color, hexColor("#555555")) &&
                  same(tier[2].color, arrow[1].color),
              "coloured tiers precede a dark gray arrow and the original boost");
        check(same(find(lines, "T2 > 20% EXP Boost")[0].color, tierColor(2)),
              "each equipped crystal uses its own tier and boost");
        check(plain(find(lines, "> Empty")) == "> Empty Crystal Slot",
              "empty slots keep their caption and do not shift equipped crystal tiers");
        game.state["pick_level"] = 1;
        check(plain(find(itemLoreLines(game, item, white, true), "> Crystal slots")) ==
                  "> Crystal slots unlock at Level 25",
              "locked crystal slots keep their unlock message");

        for (const auto& row : std::vector<std::pair<std::string, std::string>>{
                 {"liquid_xp", "#5796a1"}, {"automine_time", "#c9705f"}, {"multiplier", "#8fd6ff"}}) {
            item = prison::Json();
            item["id"] = row.first;
            const auto lore = itemLoreLines(game, item, white);
            check(same(lore[0][0].color, hexColor(row.second)) && lore[1].size() == 2 &&
                      same(lore[1][1].color, hexColor(row.second)),
                  "item title and value colors do not match");
        }
        std::cout << "lore color checks passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
