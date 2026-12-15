#include "ui_internal.hpp"
#include "ui_chrome.hpp"
#include "prison/bosses.hpp"
#include <array>

namespace prison {
Rect UI::Impl::hudRect(const std::string& name, Rect fallback) {
    const Json& position = ctx.settings["hud"][name];
    if (position.isObject()) {
        if (position["x"].isNumeric() && std::isfinite(position["x"].asDouble()))
            fallback.x = std::clamp(position["x"].asDouble(), 0.0, 1.0) * draw.width();
        if (position["y"].isNumeric() && std::isfinite(position["y"].asDouble()))
            fallback.y = std::clamp(position["y"].asDouble(), 0.0, 1.0) * draw.height();
    }
    fallback.x = std::clamp(fallback.x, 0.f, std::max(0.f, draw.width() - fallback.w));
    fallback.y = std::clamp(fallback.y, 0.f, std::max(0.f, draw.height() - fallback.h));
    hudBoxes.push_back({name, fallback});
    return fallback;
}

Rect UI::Impl::bossBars() {
    if (!ctx.playing || !page.empty())
        return {};
    Json multiplierNote;
    multiplierNote["id"] = "multiplier";
    const Color multiplierColor = itemColor(multiplierNote);
    struct Bar {
        std::string title;
        double fraction;
        Color color;
    };
    std::vector<Bar> bars;
    const auto& boss = game.state["boss"];
    const bool fighting = boss.get("active", false).asBool();
    const double rushTime = game.state.get("_rush_remaining", 0).asDouble();
    if (rushTime > 0)
        bars.push_back({std::string(RushLabels[game.state["_rush_kind"].asInt()]) + " · " +
                            std::to_string(int(std::ceil(rushTime))) + "s",
                        rushTime / RushSeconds, hexColor("#ffcc44")});
    const double rampageTime = game.state.get("_rampage_remaining", 0).asDouble();
    if (rampageTime > 0 && game.rampageBonus() > .1) {
        const double duration = game.data.balance["rampage"].get("idle_seconds", 30).asDouble();
        bars.push_back({"&cRampage&r · " + compact(game.state.get("_rampage_blocks", 0).asDouble()) +
                            " streak · +" + number(game.rampageBonus(), 2) + "x boost",
                        rampageTime / std::max(1.0, duration), hexColor("#ff5555")});
    }
    const double autominerTime = game.state.get("autominer_time", 0).asDouble();
    if (game.state.get("autominer_active", false).asBool() && autominerTime > 0) {
        Json autominerNote;
        autominerNote["id"] = "automine_time";
        const double duration = game.state.get("_autominer_duration", autominerTime).asDouble();
        bars.push_back({"Autominer · " + clockText(std::ceil(autominerTime / game.autominerTickCost())) +
                            " left",
                        autominerTime / std::max(1.0, duration), itemColor(autominerNote)});
    }
    const char* kinds[] = {"money", "token", "xp"};
    const char* labels[] = {"Sell", "Token", "XP"};
    for (int i = 0; i < 3; ++i) {
        const auto multiplier = game.activeMultiplier(kinds[i]);
        if (multiplier.amount <= 1 || multiplier.remaining <= 0)
            continue;
        bars.push_back({number(multiplier.amount, 2) + "x " + labels[i] + " · " +
                            clockText(std::ceil(multiplier.remaining)),
                        multiplier.remaining / multiplier.duration, multiplierColor});
    }
    for (const auto& entry : game.data.systems["endgame"]) {
        const auto id = entry.asString();
        const double remaining = game.state["endgame"][id].get("remaining", 0).asDouble();
        if (remaining <= 0 || game.endgameMultiplier(id) <= 1)
            continue;
        const auto& def = game.data.enchants["defs"][id];
        bars.push_back({def["label"].asString() + " · " + clockText(std::ceil(remaining)),
                        remaining / std::max(1.0, game.data.enchants["effects"][id]["duration"].asDouble()),
                        hexColor(def["color"].asString())});
    }
    if (bars.empty() && !fighting)
        return {};

    float width = std::min(fighting ? 398.f : 364.f, draw.width() - 32);
    float x = std::floor((draw.width() - width) / 2);
    for (const auto& [name, box] : hudBoxes) {
        if (name != "scoreboard" || box.x >= x + width || box.x + box.w <= x)
            continue;
        const float left = box.x - 24, right = draw.width() - box.x - box.w - 24;
        if (std::max(left, right) >= 240) {
            width = std::min(width, std::max(left, right));
            x = left >= right ? (box.x - width) / 2 : box.x + box.w + (right + 24 - width) / 2;
        }
    }
    Rect bounds{x, 9, width, 0};
    float y = bounds.y;
    if (fighting) {
        const auto tint = hexColor(boss["color"].asString());
        const auto hp = boss["health"].asString() + " / " + boss["maximum"].asString() + " HP";
        const auto time = clockText(std::ceil(boss["remaining"].asDouble()));
        const auto fraction = boss["health"].asDouble() / std::max(1.0, boss["maximum"].asDouble());
        const float right = x + width - 12;
        const int font = width < 320 ? 13 : 16;
        chrome::cut(draw, {x, y, width, 65}, {.045f, .04f, .075f, .94f}, 5);
        draw.text(x + 12, y + 5, boss["label"].asString(), tint, font);
        draw.text(right - draw.textWidth(hp, 13), y + 7, hp, foreground, 13);
        // Each third ends at a change of weak spot.
        chrome::well(draw, {x + 10, y + 26, width - 20, 16}, dim(tint, .22f), dim(tint, .68f));
        const float track = width - 26;
        const float fill = std::round(track * std::clamp(fraction, 0.0, 1.0));
        draw.rect({x + 13, y + 30, fill, 9}, tint);
        draw.rect({x + 13, y + 30, fill, 2}, chrome::mix(tint, foreground, .6f));
        for (int i = 1; i < 3; ++i)
            draw.rect({x + 12 + std::round(track * i / 3), y + 29, 3, 11}, chrome::ink);
        draw.text(x + 12, y + 44, "Weak spot", foreground, 13);
        draw.text(x + 91, y + 44, bossWeakName(boss), brass, 13);
        draw.text(right - draw.textWidth(time, 13), y + 44, time, foreground, 13);
        bounds.h = 65;
        y += 70;
    }
    if (bars.empty())
        return bounds;
    const float spacing = std::min(39.f, (draw.height() * .5f - y - 11) / bars.size());
    const bool compact = spacing < 34;
    for (const auto& bar : bars) {
        const auto title = namedText(bar.title, foreground);
        int font = compact ? 12 : 13;
        while (font > 10 && loreWidth(title, font) > width)
            --font;
        const float textX = x + (width - loreWidth(title, font)) / 2;
        draw.text(textX + 1, y + 1, plainName(bar.title), {0, 0, 0, 1}, font);
        loreLine(textX, y, title, font);
        if (spacing < 24) {
            bounds.h = y + font + 1 - bounds.y;
            y += spacing;
            continue;
        }
        Rect track{x, y + (compact ? 15 : 18), width, compact ? 8.f : 11.f};
        chrome::cut(draw, track, chrome::ink);
        draw.rect({x + 2, track.y + 2, width - 4, track.h - 4}, dim(bar.color, .22f));
        const float fill = std::round((width - 4) * std::clamp(bar.fraction, 0.0, 1.0));
        draw.rect({x + 2, track.y + 2, fill, track.h - 4}, bar.color);
        draw.rect({x + 2, track.y + 2, fill, 1}, chrome::mix(bar.color, foreground, .6f));
        bounds.h = track.y + track.h - bounds.y;
        y += spacing;
    }
    return bounds;
}

void UI::Impl::hud() {
    if (!ctx.playing)
        return;
    hudBoxes.clear();
    const bool editing = page == "hud";
    const float width = draw.width(), height = draw.height();
    if (page.empty()) {
        draw.rect({width / 2 - 5, height / 2, 11, 1}, foreground);
        draw.rect({width / 2, height / 2 - 5, 1, 11}, foreground);
    }
    const bool scoreboard = game.state["settings"].get("show_scoreboard", true).asBool();
    if (scoreboard || editing) {
        Json multiplierNote;
        multiplierNote["id"] = "multiplier";
        const Color multiplierColor = itemColor(multiplierNote);
        const auto multiplier = game.activeMultiplier("money");
        LoreLine multi{{"Multi: ", foreground}};
        if (multiplier.remaining > 0) {
            multi.push_back({clockText(multiplier.remaining), multiplierColor});
            multi.push_back({" (", {1, 1, 1, 1}});
            multi.push_back({number(multiplier.amount, 2) + "x", multiplierColor});
            multi.push_back({")", {1, 1, 1, 1}});
        }
        const double bankedTime = game.state.get("autominer_time", 0).asDouble();
        Json autominerNote;
        autominerNote["id"] = "automine_time";
        const Color autominerColor = itemColor(autominerNote);
        LoreLine autominer{{"Autominer: ", foreground}};
        if (bankedTime > 0) {
            autominer.push_back({clockText(bankedTime), autominerColor});
            autominer.push_back({" (", {1, 1, 1, 1}});
            autominer.push_back({std::to_string(std::clamp(game.state.get("autominer_bps", 3).asInt(), 1, 10)) +
                                    " BPS", autominerColor});
            autominer.push_back({")", {1, 1, 1, 1}});
        }
        const std::string blocks = blockCount(game.state.get("blocks_mined", 0).asDouble());
        const Json& pet = game.state["pet_data"]["active_pet"];
        const std::string petName = pet.isObject() ? pet.get("mood", "Joyful").asString() + " " +
                                                       pet.get("pet_type", "Rabbit").asString()
                                                 : "None";
        const Json& eggs = game.state["pet_data"]["hatchery"];
        int ready = 0;
        for (const auto& egg : eggs)
            if (egg.get("ready", false).asBool())
                ++ready;
        LoreLine hatchery{{"Hatchery: ", foreground},
                          {std::to_string(eggs.size() - ready), {1, 0.8f, 0.2f, 1}},
                          {" hatching", foreground}};
        if (ready > 0) {
            hatchery.push_back({" (", foreground});
            hatchery.push_back({std::to_string(ready), {0.3f, 0.9f, 0.3f, 1}});
            hatchery.push_back({" ready)", foreground});
        }
        const float scoreWidth = std::max({240.f, draw.textWidth("Blocks mined  " + blocks, 14) + 38,
                                           loreWidth(multi, 14) + 24,
                                           loreWidth(autominer, 14) + 24,
                                           draw.textWidth("Pet  " + petName, 14) + 38,
                                           loreWidth(hatchery, 14) + 24});
        const int extra = pet.isObject() + !eggs.empty() + (multiplier.remaining > 0) + (bankedTime > 0);
        Rect score = hudRect("scoreboard", {width - scoreWidth - 15, 55, scoreWidth, 226.f + extra * 21});
        Color color = dim(background, .4f);
        color.a = ctx.settings.get("scoreboard_opacity", .75).asFloat();
        chrome::cut(draw, score, color, 5);
        const float left = score.x + 12, right = score.x + score.w - 12;
        const Color header{.28f, .29f, .39f, color.a * .52f};
        chrome::cut(draw, {score.x, score.y, score.w, 34}, header, 5);
        const auto rank = "Rank " + game.state.get("rank_name", "A").asString();
        const auto prestige = "P" + number(game.state.get("prestige_level", 0).asDouble());
        // Rank chevrons.
        for (float top : {score.y + 9, score.y + 16})
            for (int dx = -3; dx <= 3; ++dx)
                draw.rect({left + 9 + dx * 3, top + std::abs(dx) * 2, 3, 4}, brass);
        draw.text(left + 29, score.y + 7, rank, brass, 17);
        draw.text(right - draw.textWidth(prestige, 16), score.y + 8, prestige, brass, 16);
        const auto next = nextRankText(game);
        draw.text(left, score.y + 39, "Next", foreground, 14);
        loreLine(right - loreWidth(next, 14), score.y + 39, next, 14);
        const double cash = game.state.get("money", 0).asDouble();
        float y = score.y + 64;
        auto row = [&](const std::string& caption, const std::string& value, Color tint) {
            chrome::cut(draw, {left, y + 6, 6, 6}, tint, 1);
            draw.text(left + 13, y, caption, foreground, 14);
            draw.text(right - draw.textWidth(value, 14), y, value, tint, 14);
            y += 21;
        };
        row("Money", compact(cash), {.43f, .9f, .55f, 1});
        for (const char* wallet : {"tokens", "sapphires", "rubies"})
            row(game.currencyName(wallet), compact(game.state.get(wallet, 0).asDouble()),
                currencyColor(game.data, wallet));
        row("Points", compact(game.state.get("points", 0).asDouble()), brass);
        draw.rect({left, y, right - left, 1}, header);
        y += 6;
        row("Blocks mined", blocks, foreground);
        row("Playtime", clockText(game.state.get("playtime_seconds", 0).asDouble()), foreground);
        if (pet.isObject())
            row("Pet", petName, itemColor(pet));
        if (!eggs.empty()) {
            loreLine(left, y, hatchery, 14);
            y += 21;
        }
        if (multiplier.remaining > 0) {
            loreLine(left, y, multi, 14);
            y += 21;
        }
        if (bankedTime > 0)
            loreLine(left, y, autominer, 14);
    }
    const Rect timers = bossBars();
    tutorialHud(timers);
    const float size = 46;
    Rect hotbar = hudRect("hotbar", {(width - size * 9) / 2, height - size - 12, size * 9, size});
    int selected = std::clamp(game.state.get("selected_hotbar_index", 0).asInt(), 0, 8);
    const Rect tray{hotbar.x - 9, hotbar.y - 6, hotbar.w + 16, hotbar.h + 10};
    chrome::plate(draw, tray, dim(background, 1.15f), outline);
    for (float x : {tray.x + 2, tray.x + tray.w - 8})
        chrome::stud(draw, x, tray.y + 24, outline);
    for (int i = 0; i < 9; ++i) {
        Rect box{hotbar.x + i * size, hotbar.y, size - 2, size - 2};
        const Json& item = game.state["inventory_slots"][i];
        slot(box, "hotbar", i, item, false);
        if (selected == i) {
            draw.rect({box.x + 13, box.y - 4, 18, 4}, brass);
            draw.rect({box.x + 17, box.y, 10, 2}, brass);
        }
        if (!item.isObject())
            draw.text(box.x + 18, box.y + 14, std::to_string(i + 1), dim(outline, 1.18f), 13);
    }
    const Json& held = game.state["inventory_slots"][selected];
    if (held.isObject()) {
        const auto name = itemTitle(game, held, foreground);
        loreLine((width - loreWidth(name, 15)) / 2, height - 110, name, 15);
    }
    if (held.get("id", "") == "pickaxe") {
        const int level = game.state.get("pick_level", 1).asInt();
        const double progress = std::clamp(game.state.get("pick_xp", 0).asDouble() /
                                                std::max(1.0, game.pickXpNeeded(level)), 0.0, 1.0);
        const auto label = "Level " + std::to_string(level);
        const float start = (width - draw.textWidth(label, 14) - 128) / 2;
        const float track = start + draw.textWidth(label, 14) + 12;
        chrome::well(draw, {start - 10, height - 92, track - start + 136, 26}, dim(background, .52f), outline);
        draw.text(start, height - 87, label, foreground, 14);
        draw.rect({track, height - 82, 116, 7}, dim(outline, .7f));
        draw.rect({track, height - 82, float(progress * 116), 7}, brass);
        for (int i = 1; i < 8; ++i)
            draw.rect({track + std::floor(i * 14.5f), height - 82, 1, 7}, dim(background, .5f));
    }
    if (ctx.settings.get("show_fps", false).asBool()) {
        std::string text = number(ctx.fps) + " FPS";
        draw.text(width - draw.textWidth(text, 13) - 12, height - 25, text, foreground, 13);
    }
    if (ctx.settings.get("show_inventory_icon", true).asBool()) {
        const auto& slots = game.state["inventory_slots"];
        const bool full = std::all_of(slots.begin(), slots.end(), [](const Json& slot) { return slot.isObject(); });
        const bool pouch = held.get("id", "") == "pouch";
        const Rect pack = hudRect("inventory", {width - 44, height - 104, 28, pouch ? 64.f : 28.f});
        draw.image({pack.x, pack.y, 28, 28},
                   full ? "textures/inventory_pack_full.png" : "textures/inventory_pack.png",
                   full ? Color{1, .38f, .32f, 1} : Color{1, 1, 1, 1});
        if (pouch) {
            draw.item({pack.x, pack.y + 36, 28, 28}, held);
            const auto& contents = held["items"];
            const int used = std::count_if(contents.begin(), contents.end(), [](const Json& item) {
                return item.isObject();
            });
            if (used >= held.get("slots", 18).asInt())
                draw.border({pack.x, pack.y + 36, 28, 28}, {1, .38f, .32f, 1}, 2);
        }
    }
    chat();
    if (editing) {
        for (const auto& box : hudBoxes) {
            draw.border(box.second, foreground, 2);
            draw.text(box.second.x + 5, box.second.y + 3, box.first, foreground, 13);
        }
        draw.rect({0, 0, width, 44}, background);
        label(16, 12, "Edit HUD", 17);
        button({width - 216, 6, 100, 31}, "Reset", [this] {
            ctx.settings["hud"] = Json(::Json::objectValue);
            settingsChanged();
        });
        button({width - 108, 6, 96, 31}, parents.empty() ? "Done" : "Back", [this] {
            back();
            settingsChanged();
        });
    }
    if (ctx.resetting)
        centered(18, "Refilling mine…", 16);
}

void UI::Impl::chat() {
    if (!ctx.playing || page == "pause" || page == "settings" || page == "itemviewer" ||
        page == "theme" || page == "enchant_effects" || page == "title" || page == "worlds" ||
        page == "create" || page == "import")
        return;
    const float width = draw.width(), height = draw.height();
    const bool editing = page == "hud";
    Rect chat = hudRect("chat", {12, height - 210, std::min(510.f, width * 0.48f), 120});
    std::vector<const ChatLine*> recent;
    for (const auto& message : ctx.messages) {
        if (page == "chat" || editing || static_cast<Sint32>(message.expires - SDL_GetTicks()) > 0)
            recent.push_back(&message);
    }
    if (!recent.empty() || editing || page == "chat") {
        Color color = dim(background, 0.4f);
        color.a = ctx.settings.get("chat_opacity", 0.45).asFloat();
        draw.rect(chat, color);
        draw.clip(chat);
        int rows = std::min(6, int(recent.size()));
        for (int i = 0; i < rows; ++i) {
            const auto& message = *recent[recent.size() - rows + i];
            float x = chat.x + 7, y = chat.y + 5 + i * 19;
            if (!message.spans.empty())
                loreLine(x, y, message.spans, 13);
            else if (!message.customColor && message.text.rfind("You: ", 0) == 0) {
                draw.text(x, y, "You: ", {.7f, .85f, 1, 1}, 13);
                draw.text(x + draw.textWidth("You: ", 13), y, message.text.substr(5), foreground, 13);
            } else
                loreLine(
                    x, y,
                    currencyText(game.data, message.text, message.customColor ? message.color : foreground),
                    13);
        }
        draw.unclip();
    }
}

void UI::Impl::tooltip() {
    if (page.empty() || page == "hud" || page == "chat" || leftDown) {
        tooltipTarget.clear();
        tooltipScroll = 0;
        return;
    }
    const Slot* hovered = nullptr;
    for (const auto& value : slots)
        if (value.box.contains(mouseX, mouseY) && value.item.isObject())
            hovered = &value;
    if (!hovered) {
        tooltipTarget.clear();
        tooltipScroll = 0;
        for (const auto& hint : hints)
            if (hint.first.contains(mouseX, mouseY)) {
                float width = std::min(draw.width() - 20, draw.textWidth(hint.second, 14) + 22);
                float x = std::clamp(mouseX + 12, 8.f, draw.width() - width - 8);
                float y = std::min(mouseY + 18, draw.height() - 40);
                draw.rect({x, y, width, 32}, dim(background, .3f));
                draw.border({x, y, width, 32}, outline);
                currencyLabel(x + 10, y + 7, hint.second, 14);
                break;
            }
        return;
    }
    const auto target = hovered->container + ":" + std::to_string(hovered->index);
    if (target != tooltipTarget) {
        tooltipTarget = target;
        tooltipScroll = 0;
    }
    auto lines = itemLoreLines(game, hovered->item, foreground,
                              ctx.settings.get("show_crystal_tiers", false).asBool());
    if (lines.empty())
        return;
    if ((hovered->container == "crystals" || hovered->container == "parts") && lines.size() >= 2) {
        lines.resize(2);
        lines.push_back({{"Right-click to unequip.", foreground}});
        lines.push_back({{"Drag back to inventory to unequip.", foreground}});
    }
    float width = 180;
    for (const auto& line : lines)
        width = std::max(width, loreWidth(line, 16) + 24);
    width = std::min(width, draw.width() - 20);
    auto rowHeight = [](const LoreLine& line) {
        return std::any_of(line.begin(), line.end(), [](const TextSpan& span) { return !span.text.empty(); })
                   ? 18.f
                   : 9.f;
    };
    float height = 16;
    for (const auto& line : lines)
        height += rowHeight(line);
    float x = std::min(mouseX + 16, draw.width() - width - 8);
    const float anchor = std::clamp(mouseY + 17, 8.f, std::max(8.f, draw.height() - height - 8));
    const float y = std::clamp(anchor + tooltipScroll, 36.f - height, draw.height() - 36.f);
    tooltipScroll = y - anchor;
    draw.rect({x + 3, y + 4, width, height}, {0, 0, 0, .45f});
    chrome::well(draw, {x, y, width, height}, dim(background, .47f), outline);
    draw.rect({x, y + 4, 3, height - 8}, itemColor(hovered->item));
    const float clipTop = std::max(y, 0.f);
    draw.clip({x + 5, clipTop, width - 10, std::min(y + height, draw.height()) - clipTop});
    float lineY = y + 8;
    for (const auto& line : lines) {
        loreLine(x + 11, lineY, line, 16);
        lineY += rowHeight(line);
    }
    draw.unclip();
}

} // namespace prison
