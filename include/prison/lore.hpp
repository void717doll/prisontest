#pragma once
#include "game.hpp"

namespace prison {
enum class ChatLink { None, Player, Item, Inventory };
struct TextSpan {
    std::string text;
    Color color;
    TextStyle style{};
    ChatLink link = ChatLink::None;
};
using LoreLine = std::vector<TextSpan>;
LoreLine chatTag(const Json& tag);
LoreLine roleBadge(const std::string& role);
LoreLine multiplayerChat(const Json& message, const Json& assets);
std::string enchantLabel(const Game& game, const std::string& id);
LoreLine namedText(const std::string& value, Color foreground);
std::string plainName(const std::string& value);
LoreLine currencyText(const Data& data, const std::string& text, Color foreground);
std::vector<LoreLine> miningSummaryText(const Data& data, const Json& summary);
LoreLine nextRankText(const Game& game);
Color itemNameColor(const Game& game, const Json& item, Color fallback);
LoreLine itemTitle(const Game& game, const Json& item, Color foreground);
std::vector<LoreLine> itemLoreLines(const Game& game, const Json& item, Color foreground,
                                  bool showCrystalTiers = false);
} // namespace prison
