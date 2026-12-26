#include "ui_internal.hpp"
#include "ui_chrome.hpp"
#include "ui_lettering.hpp"
#include <array>
#include <ctime>

namespace prison {
Rect UI::Impl::hudRect(const std::string& name, Rect fallback) {
    const Json& position = ctx.settings["hud"][name];
    float scale = 1;
    if (position.isObject()) {
        if (position["scale"].isNumeric() && std::isfinite(position["scale"].asDouble()))
            scale = std::clamp(position["scale"].asFloat(), .5f, 2.5f);
        if (position["x"].isNumeric() && std::isfinite(position["x"].asDouble()))
            fallback.x = std::clamp(position["x"].asDouble(), 0.0, 1.0) * draw.width();
        if (position["y"].isNumeric() && std::isfinite(position["y"].asDouble()))
            fallback.y = std::clamp(position["y"].asDouble(), 0.0, 1.0) * draw.height();
    }
    scale = std::min({scale, draw.width() / fallback.w, draw.height() / fallback.h});
    fallback.x = std::clamp(fallback.x, 0.f, std::max(0.f, draw.width() - fallback.w * scale));
    fallback.y = std::clamp(fallback.y, 0.f, std::max(0.f, draw.height() - fallback.h * scale));
    draw.setHudScale(fallback, scale);
    hudBoxes.push_back({name, draw.hudBounds(fallback), scale});
    return fallback;
}

Rect UI::Impl::bossBars() {
    const bool editing = page == "hud";
    if (!ctx.playing || (!page.empty() && !editing))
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
    const double golden = game.state.get("_golden_time", 0).asDouble();
    const double frenzy = game.state.get("_frenzy_time", 0).asDouble();
    if (golden > 0)
        bars.push_back({"Golden block · " + clockText(std::ceil(golden)),
                        golden / game.state["_golden_duration"].asDouble(), brass});
    if (frenzy > 0) {
        const int hits = game.state["_frenzy_hits"].asInt();
        const auto effect = hits ? "Guaranteed enchants · " + std::to_string(hits) + " left" : "Double ore tokens";
        bars.push_back({effect + " · " + clockText(std::ceil(frenzy)),
                        frenzy / game.state["_frenzy_duration"].asDouble(), brass});
    }
    const double rushTime = game.state.get("_rush_remaining", 0).asDouble();
    if (rushTime > 0)
        bars.push_back({std::string(RushLabels[game.state["_rush_kind"].asInt()]) + " · " +
                            std::to_string(int(std::ceil(rushTime))) + "s",
                        rushTime / game.rushDuration(game.state["_rush_kind"].asInt()), hexColor("#ffcc44")});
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
        bars.push_back({"Autominer · " + clockText(game.autominerRuntime()) +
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
    if (bars.empty() && !fighting && !editing)
        return {};

    float width = std::min(398.f, draw.width() - 32);
    float x = std::floor((draw.width() - width) / 2);
    for (const auto& [name, box, scale] : hudBoxes) {
        if (name != "scoreboard" || box.x >= x + width || box.x + box.w <= x)
            continue;
        const float left = box.x - 24, right = draw.width() - box.x - box.w - 24;
        if (std::max(left, right) >= 240) {
            width = std::min(width, std::max(left, right));
            x = left >= right ? (box.x - width) / 2 : box.x + box.w + (right + 24 - width) / 2;
        }
    }
    if (!fighting && bars.empty()) {
        const Rect box = hudRect("bossbar", {x, 9, width, 39});
        label(box.x + 12, box.y + 10, "Boss bar", 15);
        return box;
    }
    const float bossHeight = fighting ? 65.f : 0.f;
    const float spacing = bars.empty() ? 0 : std::min(39.f, (draw.height() * .5f - bossHeight - 25) / bars.size());
    const float stackHeight = bossHeight + (fighting && !bars.empty() ? 5 : 0) + spacing * bars.size();
    Rect bounds = hudRect("bossbar", {x, 9, width, stackHeight});
    x = bounds.x;
    float y = bounds.y;
    if (fighting) {
        const auto tint = hexColor(boss["color"].asString());
        const auto reward = "+" + boss["points"].asString() + " pts · T" + boss["crystal_tier"].asString() + " crystal";
        const auto time = clockText(std::ceil(boss["remaining"].asDouble()));
        const auto fraction = boss["health"].asDouble() / std::max(1.0, boss["maximum"].asDouble());
        const float right = x + width - 12;
        const int font = width < 320 ? 13 : 16;
        chrome::cut(draw, {x, y, width, 65}, {.045f, .04f, .075f, .94f}, 5);
        draw.text(x + 12, y + 5, boss["label"].asString(), tint, font);
        draw.text(right - draw.textWidth(time, 13), y + 7, time, foreground, 13);
        chrome::well(draw, {x + 10, y + 26, width - 20, 16}, dim(tint, .22f), dim(tint, .68f));
        const float track = width - 26;
        const float fill = std::round(track * std::clamp(fraction, 0.0, 1.0));
        draw.rect({x + 13, y + 30, fill, 9}, tint);
        draw.rect({x + 13, y + 30, fill, 2}, chrome::mix(tint, foreground, .6f));
        draw.text(x + 12, y + 44, boss["health"].asString() + " blocks left", brass, 13);
        draw.text(right - draw.textWidth(reward, 13), y + 44, reward, foreground, 13);
        bounds.h = 65;
        y += 70;
    }
    if (bars.empty())
        return bounds;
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

void UI::Impl::scoreboard() {
    struct Row {
        LoreLine label;
        std::string value;
        Color ink;
    };
    const Color white = chrome::mix(foreground, {1, 1, 1, 1}, .8f);
    const Color muted = chrome::mix(foreground, chrome::steel, .55f);
    const auto& state = game.state;
    const double played = state.get("playtime_seconds", 0).asDouble();
    std::vector<Row> rows;
    rows.reserve(11);
    auto addRow = [&](const std::string& label, const std::string& value, Color ink) {
        rows.push_back({{{label, muted}}, value, ink});
    };
    addRow("Money", compact(state.get("money", 0).asDouble()), hexColor("#86edaf"));
    for (const char* wallet : {"tokens", "sapphires", "rubies"})
        addRow(game.currencyName(wallet), compact(state.get(wallet, 0).asDouble()), currencyColor(game.data, wallet));
    addRow("Points", compact(state.get("points", 0).asDouble()), brass);
    const auto wallets = rows.size();
    addRow("Blocks mined", blockCount(state.get("blocks_mined", 0).asDouble()), white);
    addRow("Playtime", formatPlaytime(played), white);
    const auto& pet = state["pet_data"]["active_pet"];
    if (pet.isObject())
        addRow("Pet", pet.get("mood", "Joyful").asString() + " " +
                         pet.get("pet_type", "Rabbit").asString(), itemColor(pet));
    const auto& eggs = state["pet_data"]["hatchery"];
    if (!eggs.empty()) {
        const unsigned ready = std::count_if(eggs.begin(), eggs.end(), [](const Json& egg) {
            return egg.get("ready", false).asBool();
        });
        std::string status;
        if (ready < eggs.size())
            status = std::to_string(eggs.size() - ready) + " hatching";
        if (ready)
            status += (status.empty() ? "" : " / ") + std::to_string(ready) + " ready";
        addRow("Hatchery", status, ready ? hexColor("#86edaf") : brass);
    }
    const auto multi = game.activeMultiplier("money");
    if (multi.remaining > 0) {
        auto amount = number(multi.amount, 2);
        if (amount.back() == '0')
            amount.pop_back();
        Json note;
        note["id"] = "multiplier";
        const Color tint = itemColor(note);
        rows.push_back(
            {{{"Multi (", muted}, {amount + "x", tint}, {")", muted}}, clockText(multi.remaining), tint});
    }
    const double banked = state.get("autominer_time", 0).asDouble();
    if (banked > 0) {
        const int speed = std::clamp(state.get("autominer_bps", 3).asInt(), 1, 10);
        Json note;
        note["id"] = "automine_time";
        const Color tint = itemColor(note);
        rows.push_back({{{"Autominer (", muted}, {std::to_string(speed) + "bps", tint}, {")", muted}},
                        clockText(game.autominerRuntime()),
                        tint});
    }

    const bool advanced = progressCount(state["total_prestige"]) > 0;
    const auto rank = advanced ? "Rebirth " + compact(progressCount(state["rebirth"])) :
                                 "Rank " + state.get("rank_name", "A").asString();
    const auto prestige = "P" + std::to_string(progressCount(state["prestige_level"]));
    const auto next = nextRankText(game);
    const std::string nextLabel = advanced ? "Next" : "Next Rank";
    float width = std::max(224.f, 158 + draw.textWidth(prestige, 14));
    width = std::max(width, 48 + draw.textWidth(nextLabel, 14) + loreWidth(next, 14));
    for (const auto& row : rows)
        width = std::max(width, 48 + loreWidth(row.label, 14) + draw.textWidth(row.value, 14));
    constexpr float step = 22;
    const Rect box = hudRect("scoreboard", {draw.width() - width - 15, 55, width, draw.retro() ? 60 + rows.size() * 21 : 86 + rows.size() * step});
    const float opacity = ctx.settings.get("scoreboard_opacity", .75).asFloat();
    const float left = box.x + 14, right = box.x + width - 14;
    if (draw.retro()) {
        Color color = dim(background, .4f);
        color.a = opacity;
        draw.rect(box, color);
        float y = box.y + 9;
        draw.text(left, y, rank + "  " + prestige, foreground, 14);
        y += 21;
        draw.text(left, y, nextLabel, foreground, 14);
        loreLine(left + draw.textWidth(nextLabel, 14) + 8, y, next, 14);
        for (const auto& row : rows) {
            y += 21;
            loreLine(left, y, row.label, 14);
            draw.text(left + loreWidth(row.label, 14) + 8, y, row.value, row.ink, 14);
        }
        return;
    }
    Color panel = chrome::mix(chrome::ink, background, .24f);
    panel.a = opacity;
    chrome::cut(draw, box, panel, 4);
    const Color rule{.64f, .72f, .83f, opacity * .4f};
    draw.rect({left, box.y + 58, width - 28, 1}, rule);
    for (float top : {box.y + 10, box.y + 17})
        for (int dx = -3; dx <= 3; ++dx)
            draw.rect({left + 9 + dx * 3, top + std::abs(dx) * 2, 3, 4}, brass);
    lettering::heading(draw, left + 29, box.y + 10, rank, brass, 94);
    draw.text(right - draw.textWidth(prestige, 14), box.y + 10, prestige, white, 14);
    draw.text(left, box.y + 33, nextLabel, muted, 14);
    loreLine(right - loreWidth(next, 14), box.y + 33, next, 14);

    float y = box.y + 64;
    for (size_t i = 0; i < rows.size(); ++i) {
        if (i == wallets) {
            draw.rect({left, y + 1, width - 28, 1}, rule);
            y += 8;
        }
        const auto& row = rows[i];
        loreLine(left, y, row.label, 14);
        draw.text(right - draw.textWidth(row.value, 14), y, row.value, row.ink, 14);
        y += step;
    }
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
    if (editing || game.state["settings"].get("show_scoreboard", true).asBool())
        scoreboard();
    draw.setHudScale();
    const Rect timers = draw.hudBounds(bossBars());
    draw.setHudScale();
    tutorialHud(timers);
    const float size = 46;
    Rect hotbar = hudRect("hotbar", {(width - size * 9) / 2, height - size - 12, size * 9, size});
    int selected = std::clamp(game.state.get("selected_hotbar_index", 0).asInt(), 0, 8);
    const Rect tray{hotbar.x - 9, hotbar.y - 6, hotbar.w + 16, hotbar.h + 10};
    if (!draw.retro()) {
        chrome::plate(draw, tray, dim(background, 1.15f), outline);
        for (float x : {tray.x + 2, tray.x + tray.w - 8})
            chrome::stud(draw, x, tray.y + 24, outline);
    }
    for (int i = 0; i < 9; ++i) {
        Rect box{hotbar.x + i * size, hotbar.y, size - 2, size - 2};
        const Json& item = game.state["inventory_slots"][i];
        slot(box, "hotbar", i, item, false);
        if (!draw.retro() && selected == i) {
            draw.rect({box.x + 13, box.y - 4, 18, 4}, brass);
            draw.rect({box.x + 17, box.y, 10, 2}, brass);
        }
        if (!draw.retro() && !item.isObject())
            draw.text(box.x + 18, box.y + 14, std::to_string(i + 1), dim(outline, 1.18f), 13);
    }
    const Json& held = game.state["inventory_slots"][selected];
    const bool showRefill = ctx.resetting || (ctx.resetRemaining > 0 && ctx.resetRemaining <= 5);
    const bool showLevel = held.get("id", "") == "pickaxe";
    const float offset = showLevel ? 59 : 35;
    const float scale = hudBoxes.back().scale;
    const float nameY = tray.y >= (offset + (showRefill ? 35 : 5)) * scale
                            ? tray.y - offset : tray.y + tray.h + (showRefill ? 46 : 16);
    auto aboveHotbar = [&](float textWidth) {
        const float left = hotbar.x + (8 - hotbar.x) / scale;
        const float right = hotbar.x + (width - 8 - hotbar.x) / scale - textWidth;
        return std::clamp(tray.x + (tray.w - textWidth) / 2, left, std::max(left, right));
    };
    if (showRefill) {
        const std::string refill = ctx.resetting ? "Refilling mine…"
            : "Mine refills in " + std::to_string(static_cast<int>(std::ceil(ctx.resetRemaining))) + "s";
        draw.text(aboveHotbar(draw.textWidth(refill, 17)), nameY - 30, refill, brass, 17);
    }
    if (held.isObject()) {
        const auto name = itemTitle(game, held, foreground);
        loreLine(aboveHotbar(loreWidth(name, 15)), nameY, name, 15);
    }
    if (showLevel) {
        std::string level = "Level: " + std::to_string(game.state.get("pick_level", 1).asInt()) + "  [";
        float start = aboveHotbar(draw.textWidth(level, 14) + 96);
        draw.text(start, nameY + 24, level, foreground, 14);
        start += draw.textWidth(level, 14);
        double progress = game.state.get("pick_xp", 0).asDouble() /
                          std::max(1.0, game.pickXpNeeded(game.state.get("pick_level", 1).asInt()));
        progress = std::clamp(progress, 0.0, 1.0);
        for (int i = 0; i < 12; ++i)
            draw.text(start + i * 7, nameY + 24, "|",
                      i < int(progress * 12) ? Color{0.3f, 0.95f, 0.3f, 1} : Color{0.85f, 0.35f, 0.35f, 1},
                      14);
        draw.text(start + 84, nameY + 24, "]", foreground, 14);
    }
    draw.setHudScale();
    if (editing || ctx.settings.get("show_fps", false).asBool()) {
        const std::string text = number(ctx.fps) + " FPS";
        const Rect fps = hudRect("fps", {width - 92, height - 28, 80, 22});
        draw.text(fps.x + fps.w - draw.textWidth(text, 13), fps.y + 3, text, foreground, 13);
        draw.setHudScale();
    }
    if (editing || ctx.settings.get("show_inventory_icon", true).asBool()) {
        const auto& slots = game.state["inventory_slots"];
        const auto occupied = std::count_if(slots.begin(), slots.end(), [](const Json& slot) {
            return slot.isObject();
        });
        const bool full = occupied == int(slots.size());
        const auto count = std::to_string(occupied) + "/" + std::to_string(slots.size());
        const bool pouch = held.get("id", "") == "pouch";
        const Rect pack = hudRect("inventory", {width - 110, height - 104, 98, pouch ? 64.f : 28.f});
        draw.image({pack.x, pack.y, 28, 28},
                   full ? "textures/inventory_pack_full.png" : "textures/inventory_pack.png",
                   full ? Color{1, .38f, .32f, 1} : Color{1, 1, 1, 1});
        label(pack.x + 34, pack.y + 6, count, 14);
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
    draw.setHudScale();
    chat();
    draw.setHudScale();
    if (editing) {
        for (const auto& [name, box, factor] : hudBoxes) {
            const bool hover = movingHud == name || box.contains(mouseX, mouseY);
            const Color edge = hover ? brass : foreground;
            draw.border(box, edge, hover ? 2 : 1);
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j) {
                    if (i == 1 && j == 1) continue;
                    const float x = box.x + box.w * i / 2, y = box.y + box.h * j / 2;
                    draw.rect({x - 4, y - 4, 8, 8}, background);
                    draw.rect({x - 3, y - 3, 6, 6}, edge);
                }
            if (hover)
                label(18, 43, std::to_string(int(std::round(factor * 100))) + "%", 14);
        }
        chrome::cut(draw, {10, 6, 100, 31}, background);
        label(18, 12, "Edit HUD", 17);
        button({width - 216, 6, 100, 31}, "Reset", [this] {
            ctx.settings["hud"] = Json(::Json::objectValue);
            settingsChanged();
        });
        button({width - 108, 6, 96, 31}, parents.empty() ? "Done" : "Back", [this] {
            back();
            settingsChanged();
        });
    }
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
        struct Row {
            const ChatLine* message;
            LoreLine spans;
            float width = 0;
        };
        std::deque<Row> rows;
        for (auto it = recent.rbegin(); it != recent.rend() && rows.size() < 6; ++it) {
            const auto& message = **it;
            if (!message.share) {
                rows.push_front({*it, message.spans.empty() ?
                    currencyText(game.data, message.text, message.customColor ? message.color : foreground) :
                    message.spans});
                continue;
            }
            std::vector<Row> wrapped{{*it, {}}};
            const float limit = chat.w - 14;
            for (const auto& span : message.spans) {
                std::size_t start = 0;
                while (start < span.text.size()) {
                    auto end = span.link == ChatLink::None ? span.text.find(' ', start) : std::string::npos;
                    end = end == std::string::npos ? span.text.size() : end + 1;
                    auto piece = span;
                    piece.text = span.text.substr(start, end - start);
                    float w = draw.textWidth(piece.text, 13, piece.style);
                    if (wrapped.back().width + w > limit && !wrapped.back().spans.empty())
                        wrapped.push_back({*it, {}});
                    while (w > limit && end > start + 1) {
                        do { --end; } while (end > start && (span.text[end] & 0xc0) == 0x80);
                        piece.text = span.text.substr(start, end - start);
                        w = draw.textWidth(piece.text, 13, piece.style);
                    }
                    wrapped.back().width += w;
                    wrapped.back().spans.push_back(std::move(piece));
                    start = end;
                }
            }
            for (auto row = wrapped.rbegin(); row != wrapped.rend() && rows.size() < 6; ++row)
                rows.push_front(std::move(*row));
        }
        float y = chat.y + 5;
        for (const auto& row : rows) {
            float x = chat.x + 7;
            loreLine(x, y, row.spans, 13);
            if (page == "chat" && row.message->share) {
                const auto& share = row.message->share;
                for (const auto& span : row.spans) {
                    const float spanWidth = draw.textWidth(span.text, 13, span.style);
                    const Rect hit = draw.hudBounds({x, y, spanWidth, 18});
                    x += spanWidth;
                    if (span.link == ChatLink::Inventory) {
                        hints.push_back({hit, "Click to view inventory"});
                        region(hit, [this, share] {
                            sharedInventory = share;
                            setPage("shared_inventory");
                        });
                    } else if (span.link == ChatLink::Item || span.link == ChatLink::Player) {
                        const char* key = span.link == ChatLink::Item ? "item" : "stats";
                        if ((*share)[key].isObject())
                            slots.push_back({hit, key, int(row.message->expires), (*share)[key]});
                    }
                }
            }
            y += 19;
        }
        draw.unclip();
    }
}

void UI::Impl::tooltip() {
    if (page.empty() || page == "hud" || leftDown) {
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
    std::vector<LoreLine> lines;
    if (page == "chat" && hovered->container == "stats") {
        const auto& stats = hovered->item;
        const auto white = chrome::mix(foreground, {1, 1, 1, 1}, .8f);
        const auto muted = chrome::mix(foreground, chrome::steel, .55f);
        auto add = [&](const std::string& label, const std::string& value, Color ink) {
            lines.push_back({{label + ": ", muted}, {value, ink}});
        };
        add("Money", compact(stats["money"].asDouble()), hexColor("#86edaf"));
        for (const char* key : {"tokens", "rubies", "sapphires"})
            add(game.currencyName(key), compact(stats[key].asDouble()), currencyColor(game.data, key));
        add("Blocks mined", blockCount(stats["blocks"].asDouble()), white);
        const std::time_t joined = stats["firstseen"].asInt64();
        char date[16] = {};
        if (const auto* utc = std::gmtime(&joined); joined > 0 && utc)
            std::strftime(date, sizeof(date), "%d/%m/%Y", utc);
        add("First Join", date[0] ? date : "Unknown", white);
        add("Playtime", formatPlaytime(stats["playtime"].asDouble()), white);
    } else if (page == "chat" || page == "shared_inventory") {
        for (const auto& line : hovered->item["lore"])
            lines.push_back(namedText(line.asString(), foreground));
    } else
        lines = itemLoreLines(game, hovered->item, foreground,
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
    const float x = std::min(mouseX + 16, draw.width() - width - 8);
    const float top = 8, bottom = draw.height() - 8;
    const float anchor = std::clamp(mouseY + 17, top, std::max(top, bottom - height));
    // Move the whole tooltip, keeping at least one row visible at either end.
    const float y = std::clamp(anchor + tooltipScroll, top + 36 - height, bottom - 36);
    tooltipScroll = y - anchor;
    draw.clip({0, top, draw.width(), bottom - top});
    draw.rect({x + 3, y + 4, width, height}, {0, 0, 0, .45f});
    chrome::well(draw, {x, y, width, height}, dim(background, .47f), outline);
    draw.unclip();
    const float clipTop = std::max(y + 6, top);
    draw.clip({x + 5, clipTop, width - 12, std::min(y + height - 6, bottom) - clipTop});
    float lineY = y + 8;
    for (const auto& line : lines) {
        loreLine(x + 11, lineY, line, 16);
        lineY += rowHeight(line);
    }
    draw.unclip();
}

} // namespace prison
