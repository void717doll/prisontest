#include "prison/lore.hpp"
#include <cctype>

namespace prison {
namespace {
const Json& rarity(const Game& game, const Json& item) {
    const auto& tiers = game.data.systems["pets"]["tiers"];
    for (const auto& tier : tiers)
        if (tier["id"] == item.get("tier_id", "common"))
            return tier;
    return tiers[0];
}
LoreLine splitValue(const std::string& text, const std::string& prefix, Color foreground, Color value) {
    return {{prefix, foreground}, {text.substr(prefix.size()), value}};
}
} // namespace

LoreLine chatTag(const Json& tag) {
    const std::string name = tag["label"].asString();
    const Color first = hexColor(tag["colors"][0].asString());
    if (tag["colors"].size() < 2)
        return {{"[" + name + "]", first}};
    const Color last = hexColor(tag["colors"][1].asString());
    LoreLine result{{"[", first}};
    for (size_t i = 0; i < name.size(); ++i) {
        const float t = float(i) / std::max<size_t>(1, name.size() - 1);
        result.push_back({name.substr(i, 1), {first.r + (last.r - first.r) * t, first.g + (last.g - first.g) * t,
                                              first.b + (last.b - first.b) * t, 1}});
    }
    result.push_back({"]", last});
    return result;
}

LoreLine roleBadge(const std::string& role) {
    if (role != "Developer" && role != "Moderator")
        return {};
    Json badge;
    badge["label"] = role;
    badge["colors"].append(role == "Developer" ? "#ff3535" : "#ffb900");
    badge["colors"].append(role == "Developer" ? "#ff9999" : "#fff394");
    return chatTag(badge);
}

LoreLine multiplayerChat(const Json& message, const Json& assets) {
    auto line = roleBadge(message["role"].asString());
    const std::string prefix = line.empty() ? "[" : " [";
    line.push_back({prefix + message.get("rank", "A").asString() + "] ", hexColor("#f7c261")});
    const auto& asset = assets[message["tag"].asString()];
    const bool tagged = asset["slot"] == "tag";
    if (tagged) {
        const auto tag = chatTag(asset);
        line.insert(line.end(), tag.begin(), tag.end());
        line.back().text += " ";
    }
    const auto name = message["name"].asString();
    const Color white{1, 1, 1, 1};
    line.push_back({name, white, {}, ChatLink::Player});
    const auto text = ": " + message["text"].asString();
    std::string lower = text;
    for (auto& c : lower)
        c = char(std::tolower(static_cast<unsigned char>(c)));
    std::size_t start = 0;
    for (auto pos = lower.find('['); pos != std::string::npos; pos = lower.find('[', pos + 1)) {
        const auto end = lower.find(']', pos);
        if (end == std::string::npos)
            break;
        const auto token = lower.substr(pos, end - pos + 1);
        TextSpan replacement;
        if (token == "[item]") {
            const auto& item = message["item"];
            replacement.text = "[" + item.get("name", "Empty hand").asString() + "]";
            const auto count = item.get("count", 1).asInt64();
            if (count > 1)
                replacement.text += " (x" + std::to_string(count) + ")";
            replacement.color = hexColor("#f7c261");
            if (item.isObject())
                replacement.link = ChatLink::Item;
        } else if ((token == "[inventory]" || token == "[inv]" || token == "[brag]") &&
                   message["inventory"].isArray()) {
            replacement = {"[" + name + "'s Inventory]", hexColor("#62f3ff"), {}, ChatLink::Inventory};
        } else
            continue;
        if (pos > start)
            line.push_back({text.substr(start, pos - start), white});
        line.push_back(std::move(replacement));
        pos = end;
        start = end + 1;
    }
    if (start < text.size())
        line.push_back({text.substr(start), white});
    return line;
}

std::string enchantLabel(const Game& game, const std::string& id) {
    static constexpr const char* suffix[] = {"", " I", " II", " III", " IV", " V"};
    static_assert(std::size(suffix) == Game::MaxEnchantPrestige + 1);
    return game.data.enchants["defs"][id].get("label", id).asString() + suffix[game.enchantPrestige(id)];
}

LoreLine namedText(const std::string& value, Color foreground) {
    static const char* palette[] = {"#000000", "#0000aa", "#00aa00", "#00aaaa", "#aa0000", "#aa00aa",
                                    "#ffaa00", "#aaaaaa", "#555555", "#5555ff", "#55ff55", "#55ffff",
                                    "#ff5555", "#ff55ff", "#ffff55", "#ffffff"};
    LoreLine result;
    std::string segment;
    Color color = foreground;
    TextStyle style;
    auto markerSize = [&value](std::size_t at) -> std::size_t {
        if (at < value.size() && value[at] == '&')
            return 1;
        return value.compare(at, 2, "§") == 0 ? 2 : 0;
    };
    for (std::size_t i = 0; i < value.size();) {
        std::size_t end = i;
        Color nextColor = color;
        TextStyle nextStyle = style;
        const bool wrapped = value.compare(i, 3, "<&#") == 0;
        const auto marker = markerSize(i);
        const auto prefix = wrapped ? 3 : marker + 1;
        if ((wrapped || (marker && i + marker < value.size() && value[i + marker] == '#')) &&
            i + prefix + 6 <= value.size()) {
            const std::string hex = value.substr(i + prefix, 6);
            auto after = i + prefix + 6;
            bool valid = hex.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos;
            if (wrapped) {
                if (value.compare(after, 2, ";>") == 0)
                    after += 2;
                else if (value.compare(after, 1, ">") == 0)
                    ++after;
                else
                    valid = false;
            }
            if (valid) {
                nextColor = hexColor(hex);
                nextStyle = {};
                end = after;
            }
        } else if (marker && i + marker < value.size()) {
            const char code = char(std::tolower(static_cast<unsigned char>(value[i + marker])));
            const auto tint = std::string("0123456789abcdef").find(code);
            if (tint != std::string::npos) {
                nextColor = hexColor(palette[tint]);
                nextStyle = {};
                end = i + marker + 1;
            } else if (code == 'x') {
                auto after = i + marker + 1;
                std::string hex;
                for (int digit = 0; digit < 6; ++digit) {
                    const auto length = markerSize(after);
                    if (!length || after + length >= value.size() ||
                        !std::isxdigit(static_cast<unsigned char>(value[after + length])))
                        break;
                    hex += value[after + length];
                    after += length + 1;
                }
                if (hex.size() == 6) {
                    nextColor = hexColor(hex);
                    nextStyle = {};
                    end = after;
                }
            } else if (code == 'l' || code == 'o' || code == 'n' || code == 'm' || code == 'r') {
                if (code == 'l')
                    nextStyle.bold = true;
                else if (code == 'o')
                    nextStyle.italic = true;
                else if (code == 'n')
                    nextStyle.underline = true;
                else if (code == 'm')
                    nextStyle.strikethrough = true;
                else {
                    nextColor = foreground;
                    nextStyle = {};
                }
                end = i + marker + 1;
            }
        }
        if (end > i) {
            if (!segment.empty())
                result.push_back({std::move(segment), color, style});
            segment.clear();
            color = nextColor;
            style = nextStyle;
            i = end;
            continue;
        }
        segment += value[i++];
    }
    if (!segment.empty())
        result.push_back({std::move(segment), color, style});
    return result;
}
std::string plainName(const std::string& value) {
    std::string result;
    for (const auto& span : namedText(value, {}))
        result += span.text;
    return result;
}

LoreLine currencyText(const Data& data, const std::string& text, Color foreground) {
    struct Word {
        std::size_t start, end;
        std::string key, currency;
    };
    std::vector<Word> words;
    for (std::size_t start = text.find_first_not_of(" \t\r\n"); start != std::string::npos;) {
        auto end = text.find_first_of(" \t\r\n", start);
        if (end == std::string::npos)
            end = text.size();
        std::string key = text.substr(start, end - start);
        std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) { return std::tolower(c); });
        while (!key.empty() && (key.back() == ':' || key.back() == '.' || key.back() == ','))
            key.pop_back();
        words.push_back({start, end, key, ""});
        start = text.find_first_not_of(" \t\r\n", end);
    }
    auto amount = [](const std::string& value) {
        const auto start = value.find_first_not_of("+-");
        return start != std::string::npos && std::isdigit(static_cast<unsigned char>(value[start]));
    };
    for (std::size_t i = 0; i < words.size(); ++i) {
        auto& word = words[i];
        std::string currency;
        if (word.key == "token" || word.key == "tokens") {
            if (i > 0 && words[i - 1].key == "rename")
                continue;
            currency = "tokens";
        } else if (word.key == "ruby" || word.key == "rubys" || word.key == "rubies")
            currency = "rubies";
        else if (word.key == "sapphire" || word.key == "sapphires")
            currency = "sapphires";
        else
            continue;
        word.currency = currency;
        if (i + 1 < words.size() && words[i + 1].key == "greed") {
            words[i + 1].currency = currency;
            if (i + 2 < words.size() && amount(words[i + 2].key))
                words[i + 2].currency = currency;
        }
        // colon labels refer only to the following amount.
        if (i > 0 && text[word.end - 1] != ':' && amount(words[i - 1].key))
            words[i - 1].currency = currency;
        if (i + 1 < words.size() && amount(words[i + 1].key))
            words[i + 1].currency = currency;
    }
    LoreLine line;
    std::size_t offset = 0;
    for (const auto& word : words) {
        if (word.currency.empty())
            continue;
        if (word.start > offset)
            line.push_back({text.substr(offset, word.start - offset), foreground});
        line.push_back({text.substr(word.start, word.end - word.start), currencyColor(data, word.currency)});
        offset = word.end;
    }
    if (offset < text.size())
        line.push_back({text.substr(offset), foreground});
    return line;
}

std::vector<LoreLine> miningSummaryText(const Data& data, const Json& summary) {
    const Color white{1, 1, 1, 1};
    std::vector<LoreLine> lines;
    auto add = [&](const std::string& label, const char* key, Color ink) {
        const double value = summary.get(key, 0).asDouble();
        const auto amount = value > 9e15 ? compact(value) : groupedCount(std::round(value));
        lines.push_back({{label + " ", white}, {"+" + amount, ink}});
    };
    add("[1m] Money", "money", {.3f, .9f, .3f, 1});
    add("Tokens", "tokens", currencyColor(data, "tokens"));
    add("Blocks mined", "blocks", white);
    for (const char* wallet : {"rubies", "sapphires"})
        if (summary.get(wallet, 0).asDouble() > 0)
            add(data.systems["currencies"][wallet]["label"].asString(), wallet, currencyColor(data, wallet));
    if (summary.get("points", 0).asDouble() > 0)
        add("Points", "points", hexColor("#55ff55"));
    return lines;
}

LoreLine nextRankText(const Game& game) {
    const int rank = game.state.get("rank_index", 0).asInt();
    const Color white{1, 1, 1, 1};
    const bool prestige = rank >= static_cast<int>(game.data.ranks.size()) - 1;
    std::string target = prestige ? "P" + std::to_string(game.nextPrestigeLevel()) : std::string(1, char('B' + rank));
    if (prestige && !game.nextPrestigeLevel())
        target = "R" + compact(progressCount(game.state["rebirth"]) + 1);
    const double cost = prestige ? game.prestigeCost() : game.rankCost(rank + 1);
    return {{target, prestige ? white : rankColor(game.data, rank + 1)},
            {" [", white},
            {compact(cost), hexColor(game.state.get("money", 0).asDouble() >= cost ? "#55ff55" : "#ff5555")},
            {"]", white}};
}

Color itemNameColor(const Game& game, const Json& item, Color fallback) {
    const auto id = item.get("id", "").asString();
    if (id == "pet" || id == "pet_egg") {
        Color color = hexColor(rarity(game, item).get("color", "#44c767").asString());
        return id == "pet" ? hexColor(item.get("pet_color", "").asString(), color) : color;
    }
    if (id == "pickaxe")
        return tierColor(game.state.get("parts_prestige", 0).asInt() + 1);
    if (id == "robot") {
        const auto kind = item.get("boost_type", "money").asString();
        return kind == "token" ? currencyColor(game.data, "tokens")
                               : hexColor(kind == "xp" ? "#66ddff" : "#f0c66a");
    }
    if (id == "crystal" || id == "crystal_dust" || id == "pick_part")
        return tierColor(item.get("tier", 1).asInt());
    if (id == "pouch") {
        const auto size = item.get("tier", "small").asString();
        return tierColor(size == "large" ? 3 : size == "medium" ? 2 : 1);
    }
    const std::pair<const char*, const char*> colors[] = {
        {"rename_token", "#98775d"}, {"enchant_book", "#8d57bb"}, {"minebomb", "#ff5555"},
        {"pet_food", "#8b5a2b"},     {"liquid_xp", "#5796a1"},    {"automine_time", "#c9705f"},
        {"multiplier", "#8fd6ff"},   {"robot_fuel", "#afb6c5"}};
    for (const auto& row : colors)
        if (id == row.first)
            return hexColor(row.second);
    return fallback;
}

LoreLine itemTitle(const Game& game, const Json& item, Color foreground) {
    const auto id = item.get("id", "").asString();
    const Color tint = itemNameColor(game, item, foreground);
    if (id == "pickaxe") {
        auto result = namedText(game.state.get("pick_custom_name", "Prison Tool").asString(), foreground);
        const int tier = game.state.get("parts_prestige", 0).asInt() + 1;
        if (tier > 1) {
            result.push_back({" (", foreground});
            result.push_back({"P" + std::to_string(tier), tint});
            result.push_back({")", foreground});
        }
        return result;
    }
    if (id == "pouch" && !item.get("custom_name", "").asString().empty())
        return namedText(item["custom_name"].asString(), foreground);
    const std::string title = game.itemName(item);
    if (id == "pet_egg")
        return {{title.substr(0, title.size() - 4), tint}, {" Egg", {1, 1, 1, 1}}};
    if (id == "crystal" || id == "crystal_dust" || id == "pick_part" || id == "pouch") {
        const auto split = title.find(' ');
        return {{title.substr(0, split + 1), tint}, {title.substr(split + 1), {1, 1, 1, 1}}};
    }
    return {{title, tint}};
}

std::vector<LoreLine> itemLoreLines(const Game& game, const Json& item, Color foreground,
                                  bool showCrystalTiers) {
    const auto text = game.itemLore(item);
    const auto id = item.get("id", "").asString();
    std::vector<LoreLine> lines;
    for (const auto& line : text)
        lines.push_back({{line, foreground}});
    if (lines.empty())
        return lines;
    lines[0] = itemTitle(game, item, foreground);
    int crystalIndex = 0;
    for (std::size_t i = 1; i < text.size(); ++i) {
        const auto& line = text[i];
        if (id == "pickaxe") {
            if (line.rfind("Level: ", 0) == 0) {
                double ratio = game.state.get("pick_xp", 0).asDouble() /
                               std::max(1.0, game.pickXpNeeded(game.state.get("pick_level", 1).asInt()));
                const int filled = int(std::floor(std::clamp(ratio, 0.0, 1.0) * 12));
                lines[i] = {{line.substr(0, line.find('[') + 1), foreground},
                            {std::string(filled, '|'), hexColor("#55ff55")},
                            {std::string(12 - filled, '|'), hexColor("#ff5555")},
                            {"]", foreground}};
            } else if (line.rfind("> ", 0) == 0) {
                if (line.rfind("> Empty", 0) == 0 || game.crystalSlots() == 0)
                    lines[i] = {{line, hexColor("#919191")}};
                else {
                    const auto& crystal = game.state["equipped_crystals"][crystalIndex];
                    const int tier = crystal.get("tier", 1).asInt();
                    lines[i] = {{"> ", showCrystalTiers ? hexColor("#555555") : tierColor(tier)},
                                {line.substr(2), hexColor("#c6c6c6")}};
                    if (showCrystalTiers)
                        lines[i].insert(lines[i].begin(), {"T" + std::to_string(tier) + " ", tierColor(tier)});
                }
                ++crystalIndex;
            } else {
                for (const auto& key : game.data.enchants["order"]) {
                    const auto& def = game.data.enchants["defs"][key.asString()];
                    const auto label = enchantLabel(game, key.asString());
                    if (line.rfind(label + ": ", 0) != 0)
                        continue;
                    Color value = hexColor(def.get("value_color", def.get("color", "#c6c6c6")).asString());
                    Color tint = {value.r + (1 - value.r) * .45f, value.g + (1 - value.g) * .45f,
                                  value.b + (1 - value.b) * .45f, 1};
                    tint = hexColor(def.get("label_color", "").asString(), tint);
                    if (game.state.get("enchant_colors_enabled", true).asBool()) {
                        tint = hexColor(game.state.get("enchant_label_color", "").asString(), tint);
                        value = hexColor(game.state.get("enchant_value_color", "").asString(), value);
                    }
                    lines[i] = {{label, tint},
                                {":", hexColor("#555555")},
                                {" ", foreground},
                                {line.substr(label.size() + 2), value}};
                    break;
                }
            }
        } else if (id == "enchant_book" && i == 1)
            lines[i] = {{line, hexColor("#9a82b0")}};
        else if (id == "liquid_xp" && line.rfind("EXP:", 0) == 0)
            lines[i] = splitValue(line, "EXP:", foreground, hexColor("#5796a1"));
        else if (id == "automine_time" && line.rfind("Duration: ", 0) == 0)
            lines[i] = splitValue(line, "Duration: ", foreground, hexColor("#c9705f"));
        else if (id == "multiplier" &&
                 (line.rfind("Duration: ", 0) == 0 || line.rfind("Multiplier: ", 0) == 0))
            lines[i] = splitValue(line, line.substr(0, line.find(':') + 2), foreground, hexColor("#8fd6ff"));
        else if (id == "pet" && line.rfind("Mutation: ", 0) == 0)
            lines[i] = splitValue(line, "Mutation: ", foreground,
                                  hexColor(game.petMutation(item).get("color", "#ffffff").asString()));
        else if (id == "pet" && line.rfind("Rarity: ", 0) == 0) {
            const auto& tier = rarity(game, item);
            const auto& gradient = tier["gradient"];
            if (gradient.isArray() && !gradient.empty()) {
                lines[i] = {{"Rarity: ", foreground}};
                for (std::size_t c = 8; c < line.size(); ++c)
                    lines[i].push_back(
                        {line.substr(c, 1),
                         hexColor(gradient[unsigned(std::min<std::size_t>(c - 8, gradient.size() - 1))]
                                      .asString())});
            } else
                lines[i] = splitValue(line, "Rarity: ", foreground,
                                      hexColor(tier.get("color", "#44c767").asString()));
        }
    }
    return lines;
}
} // namespace prison
