#include "ui_internal.hpp"
#include "ui_chrome.hpp"
#include "ui_lettering.hpp"
#include <iomanip>
#include <sstream>

namespace prison {
Color UI::Impl::dim(Color color, float amount) {
    color.r *= amount;
    color.g *= amount;
    color.b *= amount;
    return color;
}

std::string UI::Impl::number(double value, int precision) {
    std::ostringstream text;
    text << std::fixed << std::setprecision(precision) << value;
    return text.str();
}

std::string UI::Impl::blockCount(double value) {
    return groupedCount(value);
}

std::string UI::Impl::clockText(double seconds) {
    auto value = static_cast<std::int64_t>(std::clamp(seconds, 0.0, 9e15));
    return std::to_string(value / 3600) + "h " + std::to_string(value / 60 % 60) + "m " +
           std::to_string(value % 60) + "s";
}

UI::Impl::Impl(Game& g, Renderer& r, UiContext& c) : game(g), draw(r), ctx(c) {
    inputs["world_name"] = "Your Mine";
    inputs["filter_pattern"] = "";
    inputs["rename"] = "";
    inputs["enchant_amount"] = "1";
}

void UI::Impl::action(const std::string& kind, const std::string& value) {
    ctx.actions.push_back({kind, value});
}

void UI::Impl::settingsChanged() {
    game.state["settings"]["show_max_labels"] = ctx.settings["show_max_labels"];
    game.state["message_settings"]["show_max_enchant_label"] = ctx.settings["show_max_labels"];
    action("settings");
}

void UI::Impl::back() {
    if (!parents.empty())
        setPage(parents.back());
    else
        setPage(ctx.playing ? (page.empty() ? "pause" : "") : "title");
}

void UI::Impl::setPage(std::string name, bool child) {
    inputs.erase("password");
    inputs.erase("confirm_password");
    registering = false;
    pendingPerk.clear();
    if (name == "milestones" && page != name)
        milestoneTrack = game.data.systems["achievements"][0]["title"].asString();
    if ((name == "statistics" || name == "stats") && page != "statistics" && page != "milestones")
        statisticsCategory = "General";
    if (name == "records")
        statisticsCategory = "Records";
    if (name != "pet_food" && name != "confirm")
        petFoodSelection.clear();
    if (name != "bin" && name != "confirm")
        binSelection.clear();
    if (name != "combinecrystals" && name != "confirm")
        crystalSelection.clear();
    if (ctx.playing)
        game.returnStoredItems();
    if (page == "tutorial" && name.empty() && game.state["tutorial"].get("status", "") == "new") {
        game.tutorialAction("skip");
        action("save");
    }
    ctx.worldError.clear();
    const auto origin = page;
    page = name;
    if (page == "leaderboard")
        leaderboardData = ctx.profile["leaderboard"];
    if (page != "shared_inventory")
        sharedInventory.reset();
    if (page == "stats" || page == "records")
        page = "statistics";
    if (page.empty() && ctx.playing && !inHub() && game.state["tutorial"].get("status", "") == "new")
        page = "tutorial";
    if (page == "inventory")
        game.tutorialEvent("inventory");
    if (page == "pickaxe" || page == "tool")
        page = "pick";
    if (page == "enchant")
        page = "enchants";
    if (page == "pv")
        page = "vault";
    if (page.rfind("vault:", 0) == 0) {
        try {
            vaultIndex = std::stoi(page.substr(6));
        } catch (const std::exception&) {
            vaultIndex = 0;
        }
        page = "vault";
    }
    if (page == "vault") {
        vaultIndex = std::clamp(vaultIndex, 0, game.vaultPages() - 1);
        inputs["vault_name"] = game.vaultName(vaultIndex);
    }
    if (page == "trash" || page == "salvage")
        page = "bin";
    if (page == "autominer" || page == "am")
        page = "automine";
    if (page == "petmerge")
        page = "pets";
    if (page == "controls" || page == "bindings") {
        page = "settings";
        settingsTab = "Controls";
    } else if (page == "settings" && origin != "theme" && origin != "itemviewer" && origin != "hud")
        settingsTab = ctx.playing ? "Gameplay" : "Display";
    if (page == "prestige_confirm")
        page = "confirm_prestige";
    if (page == "rebirth_confirm")
        page = "confirm_rebirth";
    if (page.empty() && !ctx.playing)
        page = "title";
    field.clear();
    listening.clear();
    sliderKey.clear();
    selectedContainer.clear();
    selectedIndex = -1;
    scroll = tooltipScroll = 0;
    buttons.clear();
    slots.clear();
    if (page.rfind("confirm:", 0) == 0) {
        const auto split = page.find(':', 8);
        confirmAction = page.substr(8, split - 8);
        confirmArgs = Json();
        if (split != std::string::npos) {
            try {
                confirmArgs["index"] = std::stoi(page.substr(split + 1));
            } catch (const std::exception&) {
                confirmArgs["index"] = -1;
            }
            const int index = confirmArgs["index"].asInt();
            if (index >= 0 && index < int(game.state["inventory_slots"].size()))
                confirmArgs["item"] = game.state["inventory_slots"][index];
            if (confirmAction == "crystal_dust" || confirmAction == "crystal_craft") {
                const auto quote = game.crystalConversionQuote(index);
                if (quote.isObject())
                    confirmArgs = quote;
            }
        }
        page = "confirm";
    }
    if (page.empty() || page == "title" || page == "chat" || page == "pause")
        parents.clear();
    else if (page != origin) {
        const auto parent = std::find(parents.begin(), parents.end(), page);
        if (parent != parents.end())
            parents.erase(parent, parents.end());
        else if ((child || page == "confirm" || page == "confirm_prestige" || page == "confirm_rebirth") &&
                 !origin.empty() && origin != "chat")
            parents.push_back(origin);
    }
    if (page == "chat") {
        field = "chat";
        inputs[field].clear();
        historyIndex = int(history.size());
    }
    if (page == "rename")
        inputs["rename"] = game.state.get("_rename_old", "Prison Tool").asString();
    if (page == "help") {
        inputs["help_search"] = game.state.get("_help_search", "").asString();
        if (!inputs["help_search"].empty() && inputs["help_search"][0] == '/')
            helpTab = "commands";
        searchHelp();
        helpPage.clear();
        helpListScroll = 0;
        field = "help_search";
    }
    if (page == "theme")
        for (const auto* key : {"background", "foreground", "border", "glint"})
            inputs[key] = ctx.settings[key].asString();
    if (page == "test" || page == "devtools")
        setupDevFields();
    if (page == "chat" || page == "help")
        SDL_StartTextInput();
    else
        SDL_StopTextInput();
}

void UI::Impl::apply(const Result& result) {
    if (result.ok && result.sound != ActionSound::None)
        ctx.playSound(result.sound);
    if (result.ok && result.menu == "mine_upgrades")
        action("mine_options");
    if (!result.message.empty()) {
        ctx.say(result.message, result.ok ? Color{.55f, 1, .55f, 1} : Color{1, .6f, .5f, 1});
    }
    if (result.menu == "tutorial:close") {
        action("save");
        setPage("");
    } else if (result.menu == "rename:preview") {
        ctx.say(namedText(game.state["_rename_pending"].asString(), foreground));
    } else if (result.menu == "test:mine") {
        setPage("test");
        devTab = "mine";
    } else if (result.menu == "test:mine:apply") {
        setPage("");
    } else if (result.menu == "boss_spawn") {
        action("boss_spawn");
        setPage("");
    } else if (result.menu == "milestones:claimed") {
        action("save");
    } else if (result.menu == "daily:claimed") {
        action("save");
        setPage("rewards");
    } else if (result.menu == "autominer:start" || result.menu == "autominer:stop") {
        if (result.menu == "autominer:start")
            action("mine_entry");
        setPage("");
    } else if (result.menu == "clear_chat") {
        ctx.messages.clear();
        setPage("");
    } else if (result.menu.rfind("stress:", 0) == 0) {
        action("stress", result.menu.substr(7));
        setPage("");
    } else if (!result.menu.empty())
        setPage(result.menu);
    if (result.resetMine)
        action("reset");
}

void UI::Impl::command(const std::string& value) {
    action("command", value);
}

bool UI::Impl::visible(Rect box) const {
    return !clipped || (box.y >= clipping.y && box.y + box.h <= clipping.y + clipping.h);
}

void UI::Impl::region(Rect box, std::function<void()> callback) {
    if (visible(box))
        buttons.push_back({box, std::move(callback)});
}

void UI::Impl::label(float x, float y, const std::string& value, int size) {
    draw.text(x, y, value, foreground, size);
}

void UI::Impl::loreLine(float x, float y, const LoreLine& line, int size) {
    for (const auto& span : line) {
        draw.text(x, y, span.text, span.color, size, span.style);
        x += draw.textWidth(span.text, size, span.style);
    }
}

void UI::Impl::currencyLabel(float x, float y, const std::string& text, int size) {
    loreLine(x, y, currencyText(game.data, text, foreground), size);
}

float UI::Impl::loreWidth(const LoreLine& line, int size) {
    float width = 0;
    for (const auto& span : line)
        width += draw.textWidth(span.text, size, span.style);
    return width;
}

void UI::Impl::itemName(float x, float y, const Json& item, int size) {
    loreLine(x, y, itemTitle(game, item, foreground), size);
}

void UI::Impl::centered(float y, const std::string& text, int size) {
    label((draw.width() - draw.textWidth(text, size)) * 0.5f, y, text, size);
}

void UI::Impl::button(Rect box, const std::string& text, std::function<void()> callback, bool enabled) {
    const bool hover = enabled && box.contains(mouseX, mouseY) && visible(box);
    const bool pressed = hover && leftDown && box.contains(downX, downY);
    if (draw.retro()) {
        draw.rect(box, dim(background, hover ? 1.55f : 1.2f));
        draw.border(box, enabled ? outline : dim(outline, .6f));
    } else {
        chrome::plate(draw, box, background, outline, hover, pressed, enabled);
    }
    const float baseline = box.y + (box.h - 18) * .5f + (pressed ? 2 : enabled ? -1 : 0);
    const float x = box.x + (box.w - draw.textWidth(text, 15)) * .5f;
    draw.text(x, baseline, text, enabled ? foreground : chrome::mix(background, foreground, .52f), 15);
    if (enabled)
        region(box, std::move(callback));
}

void UI::Impl::pageButton(Rect box, const std::string& text, const std::string& destination) {
    button(box, text, [this, destination] { setPage(destination, true); });
}

void UI::Impl::toggle(Rect box, const std::string& title, const std::string& key) {
    const bool enabled = ctx.settings.get(key, false).asBool();
    const bool hover = box.contains(mouseX, mouseY) && visible(box);
    const bool pressed = hover && leftDown && box.contains(downX, downY);
    auto change = [this, key] {
        ctx.settings[key] = !ctx.settings.get(key, false).asBool();
        settingsChanged();
    };
    if (draw.retro()) {
        button(box, title + (enabled ? ": On" : ": Off"), change);
        return;
    }
    chrome::plate(draw, box, background, outline, hover, pressed);
    Rect face = box;
    if (pressed)
        face.y += 3;
    const float y = face.y + (face.h - 18) * .5f - 1;
    draw.text(face.x + 14, y, title, foreground, 15);
    chrome::lever(draw, face, enabled, true, outline);
    region(box, change);
}

void UI::Impl::slider(Rect box, const std::string& title, const std::string& key, double minimum,
                      double maximum, const std::string& suffix, double displayScale) {
    double value = std::clamp(ctx.settings.get(key, minimum).asDouble(), minimum, maximum);
    const bool focus = sliderKey == key || (box.contains(mouseX, mouseY) && visible(box));
    chrome::well(draw, box, dim(background, .8f), focus ? brass : outline);
    const auto amount = number(value * displayScale) + suffix;
    draw.text(box.x + 12, box.y + 4, title, foreground, 14);
    draw.text(box.x + box.w - 12 - draw.textWidth(amount, 14), box.y + 4, amount, brass, 14);
    const float track = box.w - 32, y = box.y + box.h - 11;
    const float filled = float((value - minimum) / (maximum - minimum)) * track;
    draw.rect({box.x + 11, y - 3, track + 10, 6}, chrome::ink);
    draw.rect({box.x + 16, y - 2, track, 3}, dim(outline, .75f));
    draw.rect({box.x + 16, y - 2, filled, 3}, brass);
    const float thumb = box.x + 16 + filled;
    draw.rect({thumb - 6, y - 6, 12, 11}, chrome::ink);
    draw.rect({thumb - 4, y - 5, 8, 8}, focus ? brass : foreground);
    draw.rect({thumb - 1, y - 4, 2, 6}, dim(outline, .7f));
    region(box, [this, box, key, minimum, maximum] {
        sliderKey = key;
        sliderBox = {box.x + 16, box.y, box.w - 32, box.h};
        sliderMin = minimum;
        sliderMax = maximum;
        updateSlider();
    });
}

void UI::Impl::input(Rect box, const std::string& key, const std::string& placeholder) {
    const bool hover = box.contains(mouseX, mouseY) && visible(box);
    chrome::well(draw, box, dim(background, .48f), field == key ? brass : hover ? foreground : outline);
    if (field == key)
        draw.rect({box.x + 3, box.y + 5, 2, box.h - 9}, brass);
    const bool secret = key == "password" || key == "confirm_password";
    const std::string value = inputs[key].empty() ? placeholder :
                              secret ? std::string(inputs[key].size(), '*') : inputs[key];
    const float textWidth = box.w - 20;
    draw.clip({box.x + 10, box.y, textWidth, box.h});
    const float offset = field == key ? std::max(0.f, draw.textWidth(value, 15) + 6 - textWidth) : 0;
    draw.text(box.x + 10 - offset, box.y + (box.h - 18) / 2,
              value + (field == key && SDL_GetTicks() % 1000 < 500 ? "|" : ""),
              inputs[key].empty() ? dim(foreground, .65f) : foreground, 15);
    draw.unclip();
    if (clipped)
        draw.clip(clipping);
    region(box, [this, key] {
        field = key;
        SDL_StartTextInput();
    });
}

float UI::Impl::paragraph(float x, float y, float width, const std::string& text, int size) {
    std::istringstream words(text);
    std::string word, line;
    while (words >> word) {
        if (!line.empty() && draw.textWidth(line + " " + word, size) > width) {
            label(x, y, line, size);
            y += size + 6;
            line.clear();
        }
        if (!line.empty())
            line += ' ';
        line += word;
    }
    if (!line.empty()) {
        label(x, y, line, size);
        y += size + 6;
    }
    return y;
}

Rect UI::Impl::panel(const std::string& title, float width, float height) {
    width = std::min(width, draw.width() - 28);
    height = std::min(height, draw.height() - 32);
    Rect box{(draw.width() - width) * 0.5f, (draw.height() - height) * 0.5f, width, height};
    if (page == "itemviewer" && ctx.playing)
        box.y = 16;
    else
        draw.rect({0, 0, draw.width(), draw.height()}, {0, 0, 0, 0.4f});
    if (draw.retro()) {
        draw.rect({box.x + 4, box.y + 4, box.w, box.h}, {0, 0, 0, .28f});
        draw.rect(box, background);
        draw.border(box, outline);
        label(box.x + 18, box.y + 17, title, 19);
    } else {
        // A dark stepped shell, folded steel rim and recessed content area.
        const auto light = chrome::mix(outline, chrome::steel, .38f);
        const auto low = chrome::mix(outline, chrome::ink, .56f);
        const auto header = chrome::mix(background, outline, .20f);
        chrome::cut(draw, {box.x - 8, box.y - 2, box.w + 16, box.h + 15}, {0, 0, 0, .44f}, 8);
        chrome::cut(draw, {box.x - 6, box.y - 6, box.w + 12, box.h + 15}, chrome::ink, 8);
        chrome::cut(draw, {box.x - 3, box.y - 3, box.w + 6, box.h + 9}, low, 6);
        chrome::cut(draw, {box.x - 3, box.y - 3, box.w + 6, box.h + 5}, outline, 6);
        draw.rect({box.x + 3, box.y - 3, box.w - 6, 2}, light);
        draw.rect({box.x - 3, box.y + 3, 2, box.h - 7}, light);
        chrome::cut(draw, box, chrome::ink, 4);
        draw.rect({box.x + 3, box.y + 48, box.w - 6, box.h - 51}, background);
        draw.rect({box.x + 3, box.y + 48, box.w - 6, 3}, dim(background, .57f));
        draw.rect({box.x + 3, box.y + 3, box.w - 6, 42}, header);
        draw.rect({box.x + 3, box.y + 3, box.w - 6, 2}, outline);
        draw.rect({box.x + 3, box.y + 43, box.w - 6, 2}, low);
        for (float x : {box.x + 5, box.x + box.w - 11}) {
            chrome::stud(draw, x, box.y + 7, outline);
            chrome::stud(draw, x, box.y + box.h - 11, outline);
        }
        // Twin brass cuts echo the diagonal warning paint on a lift gate.
        for (int row = 0; row < 4; ++row)
            for (int stripe = 0; stripe < 2; ++stripe)
                draw.rect({box.x + 20 - row * 2 + stripe * 8, box.y + 16 + row * 4, 5, 4}, brass);
        lettering::heading(draw, box.x + 42, box.y + 16, title, foreground, box.w - 140);
    }
    button({box.x + box.w - 84, box.y + 10, 70, 32}, parents.empty() ? "Done" : "Back",
           [this] { back(); });
    return box;
}

void UI::Impl::beginScroll(Rect box) {
    clipping = box;
    clipped = true;
    draw.clip(box);
}

void UI::Impl::endScroll(float contentBottom) {
    draw.unclip();
    clipped = false;
    scrollMaximum = std::max(0.f, contentBottom + scroll - clipping.y - clipping.h);
    scroll = std::clamp(scroll, 0.f, scrollMaximum);
    if (scrollMaximum > 0) {
        float height = std::max(20.f, clipping.h * clipping.h / (clipping.h + scrollMaximum));
        float y = clipping.y + (clipping.h - height) * scroll / scrollMaximum;
        const float x = clipping.x + clipping.w - 5;
        draw.rect({x, clipping.y, 5, clipping.h}, chrome::ink);
        draw.rect({x, y, 5, height}, outline);
        draw.rect({x, y, 5, 3}, brass);
        draw.rect({x + 1, y + 3, 1, height - 4}, chrome::mix(outline, chrome::steel, .45f));
    }
}

Color UI::Impl::itemColor(const Json& item) const {
    return itemNameColor(game, item, foreground);
}

void UI::Impl::slot(Rect box, const std::string& container, int index, const Json& value, bool active) {
    const bool hotbar = container == "hotbar";
    const bool hover = active && container != "preview" && visible(box) && box.contains(mouseX, mouseY);
    bool selected = selectedContainer == container && selectedIndex == index;
    if (page == "pet_food" && container == "inventory")
        selected = petFoodSelection.count(index) != 0;
    else if (page == "bin" && container == "inventory")
        selected = binSelection.count(index) != 0;
    else if (page == "combinecrystals" && container == "inventory")
        selected = crystalSelection.count(index) != 0;
    if (hotbar)
        selected = index == game.state.get("selected_hotbar_index", 0).asInt();
    else if (!active)
        selected = false;
    const Color accent = selected ? brass : foreground;
    if (draw.retro()) {
        draw.rect(box, dim(background, .35f));
        draw.border(box, dim(outline, .6f));
        if (selected || hover)
            draw.border(box, foreground, selected ? 2 : 1);
    } else {
        const Color fill = dim(background, value.isObject() ? .76f : .51f);
        chrome::well(draw, box, fill, selected || hover ? accent : dim(outline, .85f));
        if (selected || hover)
            draw.rect({box.x + 2, box.y + 2, box.w - 4, box.h - 4},
                      {accent.r, accent.g, accent.b, selected ? .19f : .10f});
    }
    const float inset = draw.retro() ? 4 : selected || hover ? 3 : 5;
    const int prestige = container == "preview" && sharedInventory ? value.get("prestige", 0).asInt()
                                                                  : game.state.get("parts_prestige", 0).asInt();
    draw.item({box.x + inset, box.y + inset, box.w - 2 * inset, box.h - 2 * inset}, value, prestige, glint);
    if (!active && !hotbar && value.isObject())
        draw.rect({box.x + 2, box.y + 2, box.w - 4, box.h - 4}, {0, 0, 0, .4f});
    if (!draw.retro() && (selected || hover)) {
        // Short corner brackets keep the stack count and silhouette visible.
        const float arm = selected ? 11.f : 8.f;
        const float weight = selected ? 3.f : 2.f;
        for (int right = 0; right < 2; ++right)
            for (int bottom = 0; bottom < 2; ++bottom) {
                draw.rect({box.x + right * (box.w - arm), box.y + bottom * (box.h - weight), arm, weight}, accent);
                draw.rect({box.x + right * (box.w - weight), box.y + bottom * (box.h - arm), weight, arm}, accent);
            }
    }
    if (selected && !hotbar) {
        draw.rect({box.x + 1, box.y + 1, 14, 13}, brass);
        const Color ink{.12f, .09f, .05f, 1};
        for (int i = 0; i < 3; ++i)
            draw.rect({box.x + 3 + i * 2, box.y + 6 + i * 2, 2, 2}, ink);
        for (int i = 1; i <= 3; ++i)
            draw.rect({box.x + 7 + i * 2, box.y + 10 - i * 2, 2, 2}, ink);
    }
    if (active && visible(box))
        slots.push_back({box, container, index, value});
}

void UI::Impl::inventory(Rect box) {
    const float size = 43;
    const float x = box.x + (box.w - size * 9) * 0.5f;
    const float y = box.y + box.h - 4 * size - 32;
    const float gridWidth = size * 9 - 2;
    const Json& items = sharedInventory ? (*sharedInventory)["inventory"] : game.state["inventory_slots"];
    draw.image({x, y - 29, 22, 22}, "textures/inventory_pack.png");
    label(x + 25, y - 26, "Inventory", 15);
    draw.rect({x + 109, y - 16, gridWidth - 109, 1}, dim(outline, .7f));
    draw.rect({x - 3, y - 3, gridWidth + 6, size * 3 + 4}, dim(background, .29f));
    draw.rect({x - 3, y + 3 * size + 2, gridWidth + 6, size + 4}, dim(outline, .65f));
    for (int row = 0; row < 4; ++row)
        for (int col = 0; col < 9; ++col) {
            int index = row == 3 ? col : 9 + row * 9 + col;
            bool active = true;
            if (page == "pet_food")
                active = index > 0 && items[index]["id"] == "pet";
            else if (page == "combinecrystals")
                active = index > 0 && (items[index]["id"] == "crystal" || items[index]["id"] == "crystal_dust");
            else if (page == "bin")
                active = index > 0 && items[index].isObject() && items[index]["id"] != "pickaxe";
            slot({x + col * size, y + row * size + (row == 3 ? 5.f : 0.f), size - 2, size - 2},
                 sharedInventory ? "preview" : "inventory",
                 index, items[index], active);
        }
}

void UI::Impl::paint() {
    if (ctx.playing && game.state.get("_tutorial_finished", false) == true) {
        ctx.say("Tutorial complete. Use /help for the rest of the game.");
        game.state.removeMember("_tutorial_finished");
    }
    background = hexColor(ctx.settings.get("background", "#242428").asString());
    foreground = hexColor(ctx.settings.get("foreground", "#dddddf").asString());
    outline = hexColor(ctx.settings.get("border", "#68686f").asString());
    glint = hexColor(ctx.settings.get("glint", "#b56cff").asString());
    buttons.clear();
    hints.clear();
    slots.clear();
    clipped = false;
    scrollMaximum = 0;
    hud();
    if (page == "title")
        title();
    else if (page == "multiplayer")
        multiplayer();
    else if (page == "cosmetics" && ctx.online)
        cosmetics();
    else if (page == "credits")
        credits();
    else if (page == "worlds" || page == "create" || page == "rename_world" || page == "delete_world")
        worlds();
    else if (page == "import")
        importWorld();
    else if (page == "help")
        help();
    else if (page == "pause")
        pause();
    else if (page == "leaderboard" && ctx.online)
        leaderboard();
    else if (page == "statistics")
        statistics();
    else if (page == "tutorial")
        tutorial();
    else if (page == "settings" || page == "itemviewer" || page == "theme")
        settings();
    else if (page == "prestige_shop" || page == "skill_tree")
        prestigeShop();
    else if (page == "rank_rewards")
        rankRewards();
    else if (page == "pick")
        tool();
    else if (page == "enchants")
        enchants();
    else if (page == "enchant_detail")
        enchantDetail();
    else if (page == "crystals" || page == "parts")
        equipment();
    else if (page == "pets")
        pets();
    else if (page == "robots")
        robots();
    else if (page == "shared_inventory" && sharedInventory)
        inventory(panel((*sharedInventory)["name"].asString() + "'s inventory", 438, 296));
    else if (page == "inventory" || page == "vault" || page.rfind("pouch:", 0) == 0)
        storage();
    else if (page == "milestones")
        milestones();
    else if (page == "more")
        more();
    else if (page == "mines")
        mines();
    else if (page == "quarry")
        quarry();
    else if (page == "mine_upgrades")
        mineUpgrades();
    else if (page == "bosses")
        bosses();
    else if (page == "shaft")
        shaft();
    else if (page == "contracts")
        contracts();
    else if (page == "expeditions")
        expeditions();
    else if (page == "combinemulti")
        combineMultipliers();
    else if (page == "bin" || page == "pet_food" || page == "combinecrystals")
        itemSelection();
    else if (page == "filter")
        filter();
    else if (page == "pointshop")
        pointshop();
    else if (page == "automine")
        automine();
    else if (page == "confirm" || page == "prestige" || page == "confirm_prestige" || page == "rebirth" ||
             page == "confirm_rebirth")
        confirm();
    else if (page == "rename")
        rename();
    else if (page == "test" || page == "devtools")
        devtools();
    else if (page == "chat")
        input({12, draw.height() - 52, draw.width() - 24, 35}, "chat");
    else if (!page.empty() && page != "hud")
        information();
    if (!ctx.playing && !ctx.worldError.empty())
        centered(draw.height() - 28, fitWorldText(ctx.worldError, draw.width() - 24, 14), 14);
    tooltip();
    if (leftDown && selectedIndex >= 0 && std::abs(mouseX - downX) + std::abs(mouseY - downY) > 5) {
        for (const auto& value : slots)
            if (value.container == selectedContainer && value.index == selectedIndex) {
                draw.item({mouseX - 18, mouseY - 18, 36, 36}, value.item,
                          game.state.get("parts_prestige", 0).asInt(), glint);
                break;
            }
    }
}

UI::UI(Game& game, Renderer& renderer, UiContext& context)
    : p(std::make_unique<Impl>(game, renderer, context)) {}
UI::~UI() = default;
void UI::event(const SDL_Event& event) {
    p->event(event);
}
void UI::draw() {
    p->draw.setRetro(p->ctx.settings.get("retro", false).asBool());
    p->paint();
}
bool UI::capturesInput() const {
    return !p->page.empty();
}
bool UI::paused() const {
    return !p->ctx.online && (p->page == "pause" || (!p->parents.empty() && p->parents.front() == "pause"));
}
bool UI::allowsMovement() const {
    return p->page.empty() || (p->ctx.online && p->page == "pause");
}
std::string UI::menu() const {
    return p->page;
}
void UI::open(const std::string& page) {
    if (page == "help" && p->inHub())
        p->game.state["_help_search"] = "";
    p->parents.clear();
    p->setPage(page);
}
void UI::apply(const Result& result) {
    Result uiResult = result;
    uiResult.resetMine = false;
    p->apply(uiResult);
}
} // namespace prison
