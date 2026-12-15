#include "prison/quarry.hpp"
#include <array>
#include <map>

namespace prison {
const std::vector<QuarryCategory>& quarryCategories() {
    static const std::vector<QuarryCategory> categories = {
        {"theme", "Surroundings"}, {"path", "Paths"}, {"lamps", "Lamps"},
        {"flowers", "Flowers"}, {"banner", "Banners"}};
    return categories;
}

const std::vector<QuarryChoice>& quarryChoices(const std::string& category) {
    static const auto choices = [] {
        struct Set {
            const char* id;
            int prestige, rebirth;
            std::array<const char*, 5> labels;
        };
        const Set sets[] = {
            {"classic", 0, 0,
             {"Classic quarry", "Stone paving", "Warm lamps", "Meadow flowers", "Rank banners"}},
            {"sakura", 1, 0,
             {"Sakura grove", "Bamboo floor", "Glowstone", "Sakura blossoms", "Blue marble"}},
            {"coral", 5, 0,
             {"Coral grove", "Coral sandstone", "Coral lamps", "Coral blooms", "Carved coral"}},
            {"crystal", 10, 0,
             {"Crystal grove", "Crystal stone", "Crystal lamps", "Crystal lilies", "Carved crystal"}},
            {"frost", 25, 0,
             {"Frost grove", "Snow bricks", "Frost lamps", "Frost plants", "Frozen crystal"}},
            {"mushroom", 50, 0,
             {"Mushroom grove", "Mushroom paving", "Mushroom lamps", "Glow mushrooms", "Spotted mushroom"}},
            {"bamboo", 100, 0,
             {"Bamboo grove", "Bamboo mosaic", "Pyrite lanterns", "Lotus flowers", "Bamboo bundles"}},
            {"volcanic", 0, 1,
             {"Volcanic grove", "Volcanic rock", "Ember lamps", "Firethorn flowers", "Ember crystal"}},
            {"desert", 0, 5,
             {"Desert quarry", "Chiseled desert stone", "Amber lamps", "Desert plants", "Desert engraving"}},
            {"willow", 0, 10,
             {"Willow grove", "Willow boards", "Emerald lamps", "Willow lotus", "Willow rings"}},
            {"cursed", 0, 50,
             {"Cursed grove", "Cursed bricks", "Weeping lamps", "Cursed blooms", "Cursed carvings"}},
            {"golden", 0, 100,
             {"Golden grove", "Golden boards", "Polished pyrite", "Golden meadow", "Golden spirals"}},
            {"birch", 0, 150,
             {"Birch grove", "White sandstone", "Frosted lamps", "White flowers", "Birch rings"}},
            {"jungle", 0, 200,
             {"Jungle grove", "Mossy cobble", "Jungle lanterns", "Jungle blooms", "Banana rings"}},
            {"redwood", 0, 250,
             {"Redwood grove", "Redwood boards", "Amber lanterns", "Red shrubs", "Redwood rings"}},
            {"baobab", 0, 300,
             {"Baobab grove", "Baobab boards", "Savanna lanterns", "Savanna plants", "Baobab rings"}},
            {"emerald", 0, 500,
             {"Emerald grove", "Mineral stone", "Emerald crystals", "Glowing roots", "Ancient emerald"}},
        };
        std::map<std::string, std::vector<QuarryChoice>> result;
        for (const auto& set : sets)
            for (size_t i = 0; i < quarryCategories().size(); ++i)
                result[quarryCategories()[i].id].push_back({set.id, set.labels.at(i), set.prestige, set.rebirth});
        return result;
    }();
    static const std::vector<QuarryChoice> empty;
    const auto it = choices.find(category);
    return it == choices.end() ? empty : it->second;
}

Json sanitizeQuarryStyle(const Json& saved, std::int64_t totalPrestige, std::int64_t rebirths) {
    Json style(::Json::objectValue);
    style["season"] = "off";
    if (saved.isObject() && (saved["season"] == "christmas" || saved["season"] == "halloween"))
        style["season"] = saved["season"];
    for (const auto& category : quarryCategories()) {
        style[category.id] = "classic";
        if (!saved.isObject() || !saved[category.id].isString())
            continue;
        const auto id = saved[category.id].asString();
        for (const auto& choice : quarryChoices(category.id))
            if (choice.id == id && choice.unlocked(totalPrestige, rebirths)) {
                style[category.id] = id;
                break;
            }
    }
    return style;
}
} // namespace prison
