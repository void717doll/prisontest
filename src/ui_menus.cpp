#include "prison/quarry.hpp"
#include "prison/world.hpp"
#include "prison/save.hpp"
#include "ui_chrome.hpp"
#include "ui_internal.hpp"
#include "ui_lettering.hpp"
#include <array>
#include <cctype>
#include <charconv>
#include <ctime>
#include <iomanip>

namespace prison {
namespace {
const std::array<std::string, 5> filterActions = {"keep", "void", "salvage", "vault", "apply"};

void enchantBook(Renderer& draw, Rect box, Color glint) {
    Json book;
    book["id"] = "enchant_book";
    draw.item(box, book, 0, glint);
}

bool validColor(const std::string& value) {
    if (value.size() != 7 || value[0] != '#')
        return false;
    return std::all_of(value.begin() + 1, value.end(), [](unsigned char c) { return std::isxdigit(c); });
}
} // namespace

void UI::Impl::title() {
    draw.image({0, 0, draw.width(), draw.height()}, "ui/prisontest_menu_overlay.png");
    draw.rect({0, 0, draw.width(), draw.height()}, {0, 0, 0, 0.3f});
    const float logoWidth = std::min(500.f, draw.width() - 70);
    draw.image({(draw.width() - logoWidth) * 0.5f, std::max(35.f, draw.height() * 0.12f), logoWidth,
                logoWidth * 101 / 512},
               "ui/prisontest_header.png");
    const float x = (draw.width() - 300) * .5f;
    const float y = std::max(210.f, draw.height() * .42f);
    struct Entry {
        const char* label;
        const char* page;
        unsigned char icon[7];
    };
    static constexpr Entry entries[] = {
        {"Singleplayer", "worlds", {64, 112, 124, 127, 124, 112, 64}},
        {"Multiplayer", "multiplayer", {34, 119, 34, 0, 119, 119, 85}},
        {"Settings", "settings", {16, 127, 16, 0, 4, 127, 4}},
        {"Credits", "credits", {62, 107, 107, 62, 8, 8, 62}},
        {"Quit", "", {8, 42, 73, 73, 65, 34, 28}},
    };
    if (draw.retro()) {
        for (int i = 0; i < int(std::size(entries)); ++i) {
            const auto& entry = entries[i];
            const Rect hit{x, y + 48 * i, 300, 38};
            if (*entry.page)
                pageButton(hit, entry.label, entry.page);
            else
                button(hit, entry.label, [this] { action("quit"); });
        }
        draw.text(12, draw.height() - 25, "prisontest " PRISON_VERSION, foreground, 13);
        return;
    }
    const Rect housing{x - 24, y - 20, 348, 272};
    chrome::plate(draw, housing, dim(background, 1.28f), outline);
    chrome::well(draw, {x - 8, y - 7, 316, 245}, dim(background, .42f), outline);
    for (float side : {housing.x + 6, housing.x + housing.w - 12}) {
        for (float top : {housing.y + 7, housing.y + housing.h - 15})
            chrome::stud(draw, side, top, outline);
        for (int i = 0; i < 5; ++i) {
            const float top = y + 73 + 8 * i;
            draw.rect({side, top, 6, 4}, dim(background, .5f));
            draw.rect({side, top + 4, 6, 1}, outline);
        }
    }
    for (int i = 0; i < int(std::size(entries)); ++i) {
        const auto& entry = entries[i];
        const Rect hit{x, y + 48 * i, 300, 40};
        const bool hover = hit.contains(mouseX, mouseY);
        const bool pressed = hover && leftDown;
        const float top = hit.y + (pressed ? 3 : 0);
        const Color ink = i == 0 ? Color{.16f, .12f, .08f, 1} : hover ? brass : foreground;
        chrome::plate(draw, hit, i == 0 ? brass : dim(background, 1.55f),
                      i == 0 ? brass : outline, hover, pressed);
        chrome::well(draw, {x + 8, top + 5, 30, 28}, dim(background, .54f), outline);
        const Color symbol = i == 0 || hover ? brass : foreground;
        for (int row = 0; row < 7; ++row)
            for (int col = 0; col < 7; ++col)
                if (entry.icon[row] & (64 >> col))
                    draw.rect({x + 16 + 2 * col, top + 12 + 2 * row, 2, 2}, symbol);
        lettering::heading(draw, x + 55, top + 11, entry.label, ink, 216);
        if (hover)
            for (int j = -2; j <= 2; ++j)
                draw.rect({x + 280 - std::abs(j) * 2, top + 18 + j * 2, 4, 2}, ink);
        region(hit, [this, dest = entry.page] {
            if (*dest)
                setPage(dest, true);
            else
                action("quit");
        });
    }
    draw.text(12, draw.height() - 25, "prisontest " PRISON_VERSION, foreground, 13);
}

void UI::Impl::multiplayer() {
    const bool official = std::getenv("PRISON_OFFICIAL");
    inputs.try_emplace("server_ip", official ? "play.prisontest.com" : "127.0.0.1");
    inputs.try_emplace("server_port", official ? "443" : std::getenv("PRISON_LOCAL_TEST") ? "18787" : "8787");
    const auto box = panel(registering ? "Register" : "Multiplayer", 520, registering ? 460 : 410);
    const float x = box.x + 24, y = box.y + 60;
    label(x, y, "IP or hostname", 15);
    label(x + 354, y, "Port", 15);
    input({x, y + 24, 342, 38}, "server_ip", "Server address");
    input({x + 354, y + 24, 118, 38}, "server_port", "Port");
    input({x, y + 74, 472, 38}, "account", "Username (2-16 letters, numbers or _)");
    input({x, y + 124, 472, 38}, "password", "Password (12-128 characters)");
    if (registering)
        input({x, y + 174, 472, 38}, "confirm_password", "Re-enter password");
    const float buttonsY = y + (registering ? 236 : 186);
    const auto submit = [this] {
        auto host = inputs["server_ip"];
        const auto& port = inputs["server_port"];
        unsigned number = 0;
        const auto end = port.data() + port.size();
        const auto parsed = std::from_chars(port.data(), end, number);
        if (parsed.ec != std::errc() || parsed.ptr != end || !number || number > 65535) {
            ctx.worldError = "Enter a port from 1 to 65535.";
            return;
        }
        std::transform(host.begin(), host.end(), host.begin(), [](unsigned char c) { return std::tolower(c); });
        if (host.size() > 2 && host.front() == '[' && host.back() == ']')
            host = host.substr(1, host.size() - 2);
        const bool ipv6 = host.find(':') != std::string::npos;
        const char* valid = ipv6 ? "0123456789abcdef:." : "abcdefghijklmnopqrstuvwxyz0123456789-.";
        if (host.empty() || host.size() > 253 || host.find_first_not_of(valid) != std::string::npos ||
            (ipv6 && std::count(host.begin(), host.end(), ':') < 2)) {
            ctx.worldError = "Enter an IP or hostname without a port or URL.";
            return;
        }
        if (host == "localhost" || host == "api.prisontest.localhost")
            host = "127.0.0.1";
        const bool local = host == "127.0.0.1" || host == "::1";
        if (ipv6)
            host = "[" + host + "]";
        ctx.serverUrl = (local ? "http://" : "https://") + host + ":" + std::to_string(number);
        if (registering && inputs["password"] != inputs["confirm_password"]) {
            ctx.worldError = "Passwords do not match.";
            inputs.erase("confirm_password");
            field = "confirm_password";
            SDL_StartTextInput();
            return;
        }
        ctx.actions.push_back({registering ? "register" : "login", inputs["account"], inputs["password"]});
        inputs.erase("password");
        inputs.erase("confirm_password");
        field.clear();
        SDL_StopTextInput();
        ctx.connecting = true;
    };
    button({x, buttonsY, 230, 38}, registering ? "Back to login" : "Login", [this, submit] {
        if (!registering)
            return submit();
        registering = false;
        ctx.worldError.clear();
        inputs.erase("password");
        inputs.erase("confirm_password");
        field.clear();
        SDL_StopTextInput();
    }, !ctx.connecting);
    button({x + 242, buttonsY, 230, 38}, registering ? "Create account" : "Register", [this, submit] {
        if (registering)
            return submit();
        registering = true;
        ctx.worldError.clear();
        field = inputs["account"].empty() ? "account" : inputs["password"].empty() ? "password" : "confirm_password";
        SDL_StartTextInput();
    }, !ctx.connecting);
    paragraph(x, buttonsY + 56, 472, ctx.connecting ? "Connecting..." : ctx.worldError, 14);
}

void UI::Impl::cosmetics() {
    const bool capes = cosmeticSlot == "cape", tags = cosmeticSlot == "tag";
    const bool grid = capes || cosmeticSlot == "skin" || cosmeticSlot == "wings";
    const auto box = panel("Cosmetics", 690, grid ? 526 : 444);
    const auto& assets = ctx.assets;
    const auto& owned = ctx.profile["owned"];
    const auto& equipped = ctx.profile["equipped"][cosmeticSlot];
    float left = box.x + 20;
    static constexpr std::pair<const char*, const char*> tabs[] = {
        {"cape", "Capes"}, {"effect", "Effects"}, {"skin", "Skins"}, {"tag", "Tags"}, {"wings", "Wings"}};
    for (const auto& [slot, label] : tabs) {
        const Rect tab{left, box.y + 52, 95, 32};
        button(tab, label, [this, id = slot] { cosmeticSlot = id; capePage = 0; });
        if (slot == cosmeticSlot)
            chrome::selectedTab(draw, tab, brass);
        left += 102;
    }
    auto unlocked = [&](const std::string& id) {
        return std::find(owned.begin(), owned.end(), Json(id)) != owned.end();
    };
    std::vector<std::string> ids;
    for (auto it = assets.begin(); it != assets.end(); ++it) {
        if ((*it)["slot"] != cosmeticSlot)
            continue;
        if (!unlocked(it.name()) && (it->isMember("secret") || it->isMember("month") || it->isMember("role")))
            continue;
        ids.push_back(it.name());
    }
    std::stable_sort(ids.begin(), ids.end(), [&](const auto& a, const auto& b) {
        if (unlocked(a) != unlocked(b))
            return unlocked(a);
        return assets[a].get("blocks", 0).asDouble() < assets[b].get("blocks", 0).asDouble();
    });
    const int count = int(ids.size());
    const int last = std::max(0, count - 1) / 10;
    if (grid)
        capePage = std::min(capePage, last);
    if (grid && last) {
        button({box.x + 538, box.y + 52, 60, 32}, "Prev", [this] { --capePage; }, capePage > 0);
        button({box.x + 608, box.y + 52, 60, 32}, "Next", [this] { ++capePage; }, capePage < last);
    }
    const int first = grid ? capePage * 10 : 0;
    for (int i = first; i < (grid ? std::min(first + 10, count) : count); ++i) {
        const auto& id = ids[i];
        const auto& item = assets[id];
        const bool have = unlocked(id), active = equipped == id;
        const auto name = item["label"].asString();
        Rect area;
        if (grid) {
            const float x = box.x + 20 + (i % 5) * 131;
            const float y = box.y + 92 + ((i - first) / 5) * 211;
            PlayerRenderState preview;
            if (capes)
                preview.cape = &item;
            else if (cosmeticSlot == "wings")
                preview.wings = &item;
            else
                preview.skin = &item;
            preview.lockedCapePreview = !have;
            draw.previewPlayer({x, y, 124, 142}, preview, x + 62, y + 21, cosmeticSlot != "skin");
            draw.text(x + (124 - draw.textWidth(name, 15)) / 2, y + 143, name, active ? brass : foreground, 15);
            area = {x, y + 166, 124, 32};
        } else if (tags) {
            const float x = box.x + 22 + (i % 2) * 330, y = box.y + 103 + (i / 2) * 55;
            loreLine(x, y + 11, chatTag(item), 16);
            area = {x + 142, y, 160, 38};
        } else {
            const float x = box.x + 22, y = box.y + 103 + i * 46;
            draw.text(x, y, name, active ? brass : foreground, 16);
            label(x, y + 21, item["description"].asString(), 13);
            area = {box.x + box.w - 184, y, 160, 38};
        }
        const auto locked = item.isMember("blocks") ? compact(item["blocks"].asDouble()) + " blocks" : "Locked";
        button(area, have ? (active ? "Remove" : "Equip") : locked,
               [this, id, active] { ctx.actions.push_back({"equip", cosmeticSlot, active ? "" : id}); }, have);
    }
}

void UI::Impl::credits() {
    Rect box = panel("Credits", 490, 454);
    float y = box.y + 58;
    auto credit = [&](const char* name, const char* description) {
        label(box.x + 24, y, name, 17);
        label(box.x + 24, y + 22, description, 14);
        y += 55;
    };
    credit("Pramsing", "Game direction inspired by VexedMC");
    credit("void717doll", "Game adaptation");
    credit("themightyglider", "Block breaking sound");
    credit("Mojang Studios", "Player movement and first-person animation references");
    credit("Luanti contributors", "Multiplayer direction");
    credit("Cookie Clicker (Steam)", "Inspired golden blocks and reward pacing");
    credit("Codex", "Code assistance");
}

std::string UI::Impl::fitWorldText(std::string text, float width, int size) {
    if (draw.textWidth(text, size) <= width)
        return text;
    while (!text.empty() && draw.textWidth(text + "...", size) > width)
        eraseLast(text);
    return text + "...";
}

void UI::Impl::worlds() {
    if (page == "rename_world" || page == "delete_world") {
        const bool rename = page == "rename_world";
        Rect box = panel(rename ? "Rename World" : "Delete World?", 520, 270);
        const float x = box.x + 24, width = box.w - 48;
        label(x, box.y + 62, fitWorldText(selectedWorldName, width, 17), 17);
        label(x, box.y + 89, selectedPlaytime, 13);
        const float half = (width - 12) / 2, y = box.y + box.h - 62;
        button({x, y, half, 38}, "Cancel", [this] { back(); });
        Rect submit{x + half + 12, y, half, 38};
        if (rename) {
            input({x, box.y + 128, width, 38}, "rename_world", "World name");
            const auto name = SaveStore::worldName(inputs["rename_world"]);
            button(submit, "Save Name", [this] {
                const auto title = SaveStore::worldName(inputs["rename_world"]);
                if (!title.empty() && title != selectedWorldName)
                    ctx.actions.push_back({"rename_world", selectedWorld, title});
            }, !name.empty() && name != selectedWorldName);
        } else {
            paragraph(x, box.y + 132, width, "This permanently deletes the world and its backup.", 15);
            button(submit, "Delete World", [this] { action("delete_world", selectedWorld); });
        }
        return;
    }
    Rect box = panel("Singleplayer", 610, 480);
    if (page == "create") {
        label(box.x + 28, box.y + 82, "World name");
        input({box.x + 28, box.y + 112, box.w - 56, 38}, "world_name");
        toggle({box.x + 28, box.y + 173, box.w - 56, 38}, "Devmode", "new_devmode");
        paragraph(box.x + 28, box.y + 230, box.w - 56, "Devmode enables /give and /test.");
        button({box.x + 28, box.y + box.h - 67, box.w - 56, 38}, "Create World", [this] {
            const auto name = SaveStore::worldName(inputs["world_name"]);
            if (!name.empty())
                action("new", name);
        }, !SaveStore::worldName(inputs["world_name"]).empty());
        return;
    }
    Rect list{box.x + 22, box.y + 62, box.w - 44, box.h - 142};
    beginScroll(list);
    float y = list.y - scroll;
    for (const auto& world : ctx.worlds) {
        const auto id = world["id"].asString();
        const auto name = world.get("name", "Unnamed world").asString();
        const float right = list.x + list.w - 12;
        const float actions = right - 218;
        const float width = actions - list.x - 12;
        const auto time = clockText(world.get("playtime_seconds", 0).asDouble());
        Rect info{list.x, y, width, 52};
        const bool hover = info.contains(mouseX, mouseY) && visible(info);
        chrome::well(draw, {list.x, y, list.w - 6, 57}, dim(background, hover ? 1.18f : .72f),
                     hover ? brass : outline);
        draw.image({list.x + 9, y + 12, 32, 32}, "ui/world.png");
        draw.text(list.x + 50, y + 7, fitWorldText(name, width - 50, 17), hover ? brass : foreground, 17);
        draw.text(list.x + 50, y + 31, time, dim(foreground, .78f), 13);
        if (visible(info) && draw.textWidth(name, 17) > width - 50)
            hints.push_back({info, name});
        region(info, [this, id] { action("load", id); });
        auto manage = [this, id, name, time](const std::string& destination) {
            selectedWorld = id;
            selectedPlaytime = time;
            selectedWorldName = inputs["rename_world"] = name;
            setPage(destination, true);
        };
        button({actions, y + 8, 56, 36}, "Play", [this, id] { action("load", id); });
        button({actions + 62, y + 8, 80, 36}, "Rename", [manage] { manage("rename_world"); });
        button({actions + 148, y + 8, 70, 36}, "Delete", [manage] { manage("delete_world"); });
        y += 68;
    }
    if (ctx.worlds.empty()) {
        chrome::well(draw, list, dim(background, .7f), outline);
        const float middle = list.y + list.h / 2;
        draw.image({list.x + list.w / 2 - 32, middle - 55, 64, 64}, "ui/world.png");
        centered(middle + 24, "Create a world or import a save.", 16);
    }
    endScroll(y);
    const float half = (box.w - 54) / 2;
    pageButton({box.x + 22, box.y + box.h - 63, half, 38}, "Create World", "create");
    pageButton({box.x + 32 + half, box.y + box.h - 63, half, 38}, "Import World", "import");
}

void UI::Impl::importWorld() {
    Rect box = panel("Import World", 610, 320);
    label(box.x + 24, box.y + 65, "Save file (.json)");
    input({box.x + 24, box.y + 93, box.w - 48, 36}, "import_path", "Paste a file path, or drop a save here");
    paragraph(box.x + 24, box.y + 148, box.w - 48,
              "Import a Godot or native world as a separate copy. The original file stays unchanged.", 15);
    button(
        {box.x + 24, box.y + box.h - 72, box.w - 48, 38}, "Import",
        [this] { action("import", inputs["import_path"]); }, !inputs["import_path"].empty());
}

void UI::Impl::pause() {
    Rect box = panel(ctx.online ? "Multiplayer" : "Game Paused", 370, ctx.online && !inHub() ? 448 : 400);
    float x = box.x + 28, y = box.y + 67, width = box.w - 56;
    label(x, box.y + 49, fitWorldText(ctx.worldName, width, 14), 14);
    pageButton({x, y, width, 38}, "Back to Game", "");
    pageButton({x, y + 48, width, 38}, "Settings", "settings");
    pageButton({x, y + 96, width, 38}, "Help", "help");
    if (ctx.online) {
        const float half = (width - 8) / 2;
        if (!inHub()) {
            pageButton({x, y + 144, half, 38}, "Tutorial", "tutorial");
            pageButton({x + half + 8, y + 144, half, 38}, "Statistics", "statistics");
            y += 48;
        }
        pageButton({x, y + 144, half, 38}, "Cosmetics", "cosmetics");
        button({x + half + 8, y + 144, half, 38}, "Leaderboard", [this] { action("say", "/leaderboard"); });
        button({x, y + 192, width, 38}, ctx.profile["mine"].asBool() ? "Spawn" : "My mine", [this] {
            action("say", ctx.profile["mine"].asBool() ? "/spawn" : "/mine");
            setPage("");
        });
        button({x, y + 240, width, 38}, "Disconnect", [this] { action("title"); });
        return;
    }
    pageButton({x, y + 144, width, 38}, "Tutorial", "tutorial");
    pageButton({x, y + 192, width, 38}, "Statistics", "statistics");
    button({x, y + 240, width, 38}, "Save & Return to Title", [this] { action("title"); });
}

void UI::Impl::leaderboard() {
    const auto& categories = leaderboardCategories;
    const Rect box = panel("Leaderboard", 730, 540);
    const float left = box.x + 22, top = box.y + 66;
    const float step = std::min(34.f, (box.h - 84) / std::size(categories));
    for (int i = 0; i < int(std::size(categories)); ++i) {
        const Rect tab{left, top + i * step, 166, step - 5};
        button(tab, categories[i].title, [this, i] { leaderboardCategory = i; });
        if (i == leaderboardCategory)
            chrome::selectedTab(draw, tab, brass);
    }
    const auto& category = categories[leaderboardCategory];
    const auto& rows = leaderboardData[category.id];
    const float x = left + 184, end = box.x + box.w - 28;
    draw.text(x, top + 5, "Rank", brass, 14);
    draw.text(x + 78, top + 5, "Player", brass, 14);
    draw.text(end - draw.textWidth(category.title, 14), top + 5, category.title, brass, 14);
    draw.rect({x, top + step - 3, end - x, 1}, outline);
    if (rows.empty())
        label(x, top + step + 8, "No scores yet.", 14);
    for (unsigned i = 0; i < rows.size(); ++i) {
        const auto& row = rows[i];
        const float y = top + step * (i + 1);
        const Color tint = row["name"] == ctx.profile["name"] ? brass : foreground;
        if (i == 10)
            draw.rect({x, y - 2, end - x, 1}, outline);
        if (i % 2 == 0)
            draw.rect({x, y, end - x, step - 3}, dim(background, .78f));
        const double total = row["value"].asDouble();
        const auto value = category.format == StatisticFormat::Time ? formatPlaytime(total)
                         : category.format == StatisticFormat::Currency ? compact(total) : blockCount(total);
        draw.text(x + 4, y + 6, "#" + std::to_string(row.get("rank", i + 1).asUInt()), tint, 14);
        draw.text(x + 78, y + 6, row["name"].asString(), tint, 14);
        draw.text(end - draw.textWidth(value, 14), y + 6, value, tint, 14);
    }
    label(x, top + step * 12 + 5, "Top 10 by latest save", 14);
}

void UI::Impl::statistics() {
    Rect box = panel("Statistics", 730, 570);
    pageButton({box.x + box.w - 230, box.y + 10, 134, 32}, "Milestones", "milestones");
    const float x = box.x + 22, width = box.w - 44;
    label(x, box.y + 60,
          statisticsCategory == "Mining" ? "Blocks in the last 60 seconds: " + blockCount(game.state.get("_blocks_per_minute", game.blocksPerMinute()).asDouble())
          : statisticsCategory == "Records" ? "Personal records for this world" : "Totals for this world", 14);
    std::vector<std::string> categories;
    for (const auto& entry : statisticDefinitions())
        if (std::find(categories.begin(), categories.end(), entry.category) == categories.end())
            categories.push_back(entry.category);
    categories.push_back("Records");
    categories.push_back("Mining");
    categories.push_back("Payouts");
    if (std::find(categories.begin(), categories.end(), statisticsCategory) == categories.end())
        statisticsCategory = categories.front();
    const float categoryWidth = std::min(152.f, width * .25f);
    for (unsigned i = 0; i < categories.size(); ++i) {
        const auto category = categories[i];
        Rect tab{x, box.y + 94 + i * 34, categoryWidth, 28};
        button(tab, category, [this, category] {
            statisticsCategory = category;
            scroll = 0;
        });
        if (category == statisticsCategory)
            chrome::selectedTab(draw, tab, brass);
    }
    const float listX = x + categoryWidth + 18;
    Rect list{listX, box.y + 127, x + width - listX, box.h - 187};
    const bool enchants = statisticsCategory == "Enchants";
    const bool records = statisticsCategory == "Records";
    const bool mining = statisticsCategory == "Mining";
    const bool payouts = statisticsCategory == "Payouts";
    auto rightText = [&](float column, float top, const std::string& value, Color tint) {
        const float end = list.x + (list.w - 10) * column;
        draw.text(end - draw.textWidth(value, 14), top, value, tint, 14);
    };
    const float heading = box.y + 95;
    draw.text(list.x, heading, records ? "Record" : mining ? "Playtime" : payouts ? "Enchant" : "Statistic", brass, 14);
    if (mining) {
        rightText(.5f, heading, "Blocks", brass);
        rightText(.75f, heading, "Money", brass);
    }
    rightText(1, heading, records ? "Best" : mining ? "Tokens" : "Total", brass);
    draw.rect({list.x, box.y + 118, list.w, 1}, outline);
    beginScroll(list);
    float y = list.y - scroll;
    auto row = [&](const std::string& name, const std::string& value) {
        label(list.x, y + 5, name, 14);
        rightText(1, y + 5, value, foreground);
        y += 32;
    };
    if (mining) {
        const auto& history = game.state["records"]["mining_history"];
        if (history.empty())
            row("Mine blocks to start tracking", "");
        for (auto i = history.size(); i > 0; --i) {
            const auto& entry = history[i - 1];
            if ((history.size() - i) % 2 == 0)
                draw.rect({list.x, y, list.w, 30}, dim(background, .78f));
            label(list.x + 5, y + 5, clockText(entry["minute"].asDouble() * 60), 14);
            rightText(.5f, y + 5, blockCount(entry["blocks"].asDouble()), foreground);
            rightText(.75f, y + 5, compact(entry["money"].asDouble()), foreground);
            rightText(1, y + 5, compact(entry["tokens"].asDouble()), foreground);
            y += 32;
        }
    }
    if (payouts) {
        const auto& totals = game.state["records"]["enchant_totals"];
        if (totals.empty())
            row("No enchant payouts yet", "");
        for (const auto& id : totals.getMemberNames()) {
            const auto name = game.data.enchants["defs"][id].get("label", id).asString();
            for (const auto& wallet : totals[id].getMemberNames())
                row(name + " · " + wallet, compact(totals[id][wallet].asDouble()));
        }
    }
    if (records) {
        const auto& best = game.state["records"];
        auto amount = [&](const Json& record) {
            if (!record["amount"].isNumeric())
                return std::string("Not set");
            const double total = record["amount"].asDouble();
            auto value = compact(total);
            if (draw.textWidth(value, 14) > list.w * .45f) {
                std::ostringstream text;
                text << std::scientific << std::setprecision(2) << total;
                value = text.str();
            }
            return value;
        };
        const auto& prestige = best["fastest_prestige"];
        row("Fastest prestige", prestige["seconds"].isNumeric()
                                    ? clockText(prestige["seconds"].asDouble()) : "Not set");
        if (prestige["seconds"].isNumeric()) {
            label(list.x, y, "Prestige " + blockCount(prestige["prestige"].asDouble()), 12);
            y += 24;
        }
        for (const auto* currency : {"money", "tokens"}) {
            const auto& minute = best[std::string("mining_minute_") + currency];
            row(std::string("Best mining minute · ") + currency, amount(minute));
        }
        const auto& blocks = best["mining_minute_blocks"]["amount"];
        row("Best mining minute · blocks", blocks.isNumeric() ? blockCount(blocks.asDouble()) : "Not set");
        y += 8;
        label(list.x, y + 5, "Biggest enchant payouts", 14);
        y += 32;
        for (const auto* currency : {"money", "tokens", "rubies", "sapphires", "points"}) {
            const auto& payout = best["enchant_payouts"][currency];
            const auto id = payout.get("enchant", "").asString();
            const auto& definition = game.data.enchants["defs"][id];
            const auto name = payout["amount"].isNumeric()
                                  ? definition.get("label", id).asString() : "Not set";
            row(currency, amount(payout));
            if (payout["amount"].isNumeric()) {
                label(list.x, y - 3, name, 12);
                y += 24;
            }
        }
    }
    for (const auto& entry : statisticDefinitions()) {
        if (entry.category != statisticsCategory)
            continue;
        const double total = game.statistic(entry.id);
        std::string value = entry.format == StatisticFormat::Time ? clockText(total)
                            : entry.format == StatisticFormat::Currency ? compact(total)
                                                                       : blockCount(total);
        if (entry.format == StatisticFormat::Currency && draw.textWidth(value, 14) > list.w * .45f) {
            std::ostringstream text;
            text << std::scientific << std::setprecision(2) << total;
            value = text.str();
        }
        row(entry.label, value);
    }
    if (enchants) {
        y += 8;
        label(list.x, y + 5, "Enchantment activations", 14);
        y += 32;
        for (const auto& id : procEnchantIds()) {
            const auto& definition = game.data.enchants["defs"][id];
            if (definition.isObject())
                row(definition.get("label", id).asString(), blockCount(game.enchantProcCount(id)));
        }
    }
    endScroll(y);
    paragraph(x, box.y + box.h - 43, width,
              (mining || payouts) && game.state.get("devmode", false).asBool() ? "Tracking is off in devmode."
              : mining ? "Last 15 active minutes by playtime. The current minute is partial."
              : payouts ? "Direct payouts only. Bonuses can overlap with block-clearing enchants."
              : records ? game.state.get("devmode", false).asBool()
                            ? "Devmode worlds do not set records."
                            : "Older worlds start prestige timing after their next prestige."
                      : "Older worlds only include activity that was recorded.", 12);
}

void UI::Impl::settings() {
    Rect box = panel(page == "itemviewer" ? "Item Viewer" : page == "theme" ? "Theme" : "Settings",
                     690, page == "itemviewer" ? 270 : 555);
    float x = box.x + 22, y = box.y + 62;
    float width = box.w - 44, half = (width - 12) * 0.5f;
    if (page == "itemviewer") {
        slider({x, y, width, 38}, "Hand View", "hand_fov", 35, 110);
        slider({x, y + 50, width, 38}, "Item Size", "held_item_scale", 0.5, 2, "%", 100);
        slider({x, y + 100, width, 38}, "Tool Rotation", "tool_angle", 0, 180);
        toggle({x, y + 150, width, 38}, "Left Hand", "left_handed");
        return;
    }
    if (page == "theme") {
        const char* keys[] = {"background", "foreground", "border", "glint"};
        const char* names[] = {"Background", "Foreground", "Border", "Enchant Glint"};
        for (int i = 0; i < 4; ++i) {
            std::string key = keys[i];
            label(x, y + 9, names[i]);
            input({x + 160, y, width - 220, 38}, key);
            draw.rect({x + width - 48, y + 2, 36, 34}, hexColor(inputs[key], foreground));
            y += 52;
        }
        button({x, y + 16, width, 38}, "Apply Colors", [this] {
            for (const auto* key : {"background", "foreground", "border", "glint"})
                if (!validColor(inputs[key])) {
                    apply({false, "Use a color such as #68686f.", ""});
                    return;
                }
            for (const auto* key : {"background", "foreground", "border", "glint"})
                ctx.settings[key] = inputs[key];
            settingsChanged();
        });
        toggle({x, y + 68, width, 38}, "Retro", "retro");
        return;
    }
    const float tabWidth = (width - 32) / 5;
    float left = x;
    for (const std::string tab : {"Gameplay", "Auto Combine", "Display", "Sound", "Controls"}) {
        Rect area{left, y, tabWidth, 36};
        button(area, tab, [this, tab] { settingsTab = tab; });
        if (settingsTab == tab)
            chrome::selectedTab(draw, area, brass);
        left += tabWidth + 8;
    }
    y += 62;
    const float right = x + half + 12;
    if (settingsTab == "Gameplay" || settingsTab == "Auto Combine") {
        label(x, y, ctx.playing ? "Saved with this world" : "Open a world to change these settings", 17);
        auto worldToggle = [&](float top, const std::string& group, const std::string& key,
                               const std::string& title, const std::string& description) {
            chrome::well(draw, {x, top - 6, width - 110, 85}, dim(background, .76f), outline);
            label(x + 12, top + 5, title, 17);
            paragraph(x + 12, top + 32, width - 137, description, 14);
            const bool on = ctx.playing && game.state[group][key] == true;
            const Rect control{x + width - 100, top, 100, 36};
            button(control, "", [this, group, key, on] {
                if (game.submit) {
                    game.submit("setting", intentArgs({key, !on}));
                    return;
                }
                game.state[group][key] = !on;
                if (!on && settingsTab == "Auto Combine")
                    game.autoCombine();
                action("save");
            }, ctx.playing);
            Rect face = control;
            if (ctx.playing && leftDown && control.contains(mouseX, mouseY) && control.contains(downX, downY))
                face.y += 3;
            chrome::lever(draw, face, on, ctx.playing, outline);
        };
        if (settingsTab == "Auto Combine") {
            worldToggle(y + 46, "settings", "auto_combine_multipliers", "Multipliers",
                        "Combine four matching sell multipliers. Stops at 25x.");
            worldToggle(y + 150, "settings", "auto_combine_crystals", "Crystals",
                        "Combine four same-tier crystals or dust. Identified crystals stay untouched.");
            return;
        }
        if (!progressCount(game.state["total_prestige"])) {
            worldToggle(y + 46, "settings", "auto_rankup", "Auto Rank Up",
                        "Buy every rank you can afford, up to Z.");
            y += 104;
        }
        worldToggle(y + 46, "settings", "auto_prestige", "Auto Prestige",
                    "Pay the displayed cost automatically, including rebirths. Keep leftover money.");
        worldToggle(y + 150, "message_settings", "visual_enchants", "Enchant block removal",
                    "Let area enchants break blocks in the mine. You earn the rewards either way.");
    } else if (settingsTab == "Display") {
        label(x, y, "Screen", 17);
        slider({x, y + 30, width, 36}, "Field of view", "fov", 50, 120);
        button({x, y + 74, half, 36},
               std::string("Fullscreen: ") + (ctx.settings["fullscreen"].asBool() ? "On" : "Off"), [this] {
                   ctx.settings["fullscreen"] = !ctx.settings["fullscreen"].asBool();
                   action("fullscreen", ctx.settings["fullscreen"].asBool() ? "on" : "off");
                   settingsChanged();
               });
        toggle({right, y + 74, half, 36}, "VSync", "vsync");
        label(x, y + 130, "Interface", 17);
        slider({x, y + 160, half, 36}, "Scoreboard opacity", "scoreboard_opacity", 0, 1, "%", 100);
        slider({right, y + 160, half, 36}, "Chat opacity", "chat_opacity", 0, 1, "%", 100);
        toggle({x, y + 204, half, 36}, "Show FPS", "show_fps");
        toggle({right, y + 204, half, 36}, "Inventory icon", "show_inventory_icon");
        toggle({x, y + 248, half, 36}, "Max enchant labels", "show_max_labels");
        toggle({right, y + 248, half, 36}, "Crystal tiers", "show_crystal_tiers");
        toggle({x, y + 292, half, 36}, "Pet companion", "show_pet_companion");
        hints.push_back({{x, y + 292, half, 36}, "Your pet keeps its boost when hidden."});
        button({right, y + 292, half, 36}, "Edit HUD", [this] { setPage("hud", true); }, ctx.playing);
        label(x, y + 345, "Seasonal Overlay", 15);
        int index = 0;
        for (const auto& [id, name] : {std::pair{"off", "Off"}, {"halloween", "Halloween"},
                                      {"christmas", "Christmas"}}) {
            Rect tab{right - 135 + index++ * 153, y + 336, 147, 36};
            button(tab, name, [this, season = id] {
                game.state["quarry_style"]["season"] = season;
                action("quarry_style");
                action("save");
            }, ctx.playing);
            if (ctx.playing && game.state["quarry_style"]["season"] == id)
                chrome::selectedTab(draw, tab, brass);
        }
        const float third = (width - 16) / 3;
        pageButton({x, y + 380, third, 36}, "Item Viewer", "itemviewer");
        pageButton({x + third + 8, y + 380, third, 36}, "Theme", "theme");
        Rect tags{x + 2 * third + 16, y + 380, third, 36};
        toggle(tags, "Block tags", "show_block_tags");
        hints.push_back({tags, "Show and share blocks mined below multiplayer names."});
    } else if (settingsTab == "Sound") {
        slider({x, y, width, 42}, "Master volume", "master_volume", 0, 1, "%", 100);
        button({x, y + 58, half, 36}, "Mute", [this] {
            ctx.settings["master_volume"] = 0.0;
            settingsChanged();
        });
        button({right, y + 58, half, 36}, "Reset volume", [this] {
            ctx.settings["master_volume"] = defaultSettings()["master_volume"];
            settingsChanged();
        });
    } else {
        slider({x, y, width, 38}, "Mouse sensitivity", "mouse_sensitivity", .1, 3, "%", 100);
        label(x, y + 64, listening.empty() ? "Select a binding to change it" : "Press a key or Esc to cancel");
        const char* keys[] = {"inventory_key", "pickaxe_key"};
        const char* names[] = {"Inventory", "Pickaxe"};
        for (int i = 0; i < 2; ++i) {
            std::string key = keys[i];
            std::string caption = std::string(names[i]) + ": " +
                                  (listening == key ? "Press a key…" : SDL_GetKeyName(ctx.settings[key].asInt()));
            button({x + i * (half + 12), y + 96, half, 36}, caption, [this, key] { listening = key; });
        }
        const char* rows[] = {"W A S D     Move   /   Space     Jump", "Left Ctrl     Sprint   /   T or /     Chat",
                              "1–9 or mouse wheel     Hotbar", "Right Shift or F8     Edit HUD",
                              "Esc     Back or pause"};
        for (int i = 0; i < 5; ++i)
            label(x, y + 168 + i * 36, rows[i], 15);
    }
}

void UI::Impl::tool() {
    const Rect box = panel("Pickaxe", 490, 530);
    const float x = box.x + 24, width = box.w - 48;
    const auto& pick = game.state["inventory_slots"][0];
    const int level = game.state["pick_level"].asInt();
    const double xp = game.state["pick_xp"].asDouble(), needed = game.pickXpNeeded(level);
    const float bar = width - 90;
    chrome::well(draw, {x, box.y + 64, 72, 72}, dim(background, .63f), outline);
    draw.item({x + 6, box.y + 70, 60, 60}, pick, game.state.get("parts_prestige", 0).asInt(), glint);
    const auto title = itemTitle(game, pick, foreground);
    if (loreWidth(title, 17) <= bar)
        loreLine(x + 90, box.y + 65, title, 17);
    else
        label(x + 90, box.y + 65, fitWorldText(game.itemName(pick), bar, 17), 17);
    const auto progress = compact(xp) + " / " + compact(needed) + " XP";
    draw.text(x + 90, box.y + 95, "Level " + std::to_string(level), brass, 14);
    label(x + width - draw.textWidth(progress, 14), box.y + 95, progress, 14);
    draw.rect({x + 90, box.y + 121, bar, 10}, chrome::ink);
    const float filled = (bar - 4) * float(std::clamp(xp / needed, 0., 1.));
    if (filled >= 1)
        draw.rect({x + 92, box.y + 123, filled, 6}, brass);

    const float half = (width - 10) / 2;
    const float right = x + half + 10;
    pageButton({x, box.y + 154, half, 38}, "Enchants", "enchants");
    pageButton({right, box.y + 154, half, 38}, "Crystals", "crystals");
    pageButton({x, box.y + 200, half, 38}, "Parts", "parts");
    pageButton({right, box.y + 200, half, 38}, "More", "more");
    int ready = 0;
    for (int i = 0; i < static_cast<int>(game.data.ranks.size()); ++i)
        ready += game.rankRewardPending(i) > 0;
    pageButton({x, box.y + 246, half, 38}, "Prestige shop", "prestige_shop");
    pageButton({right, box.y + 246, half, 38},
               ready ? "Rewards · " + std::to_string(ready) + " ready" : "Prestige rewards", "rank_rewards");
    inventory(box);
}

void UI::Impl::prestigeShop() {
    const auto choose = [&](Rect rect, const std::string& kind, const std::string& name) {
        button(rect, pendingPerk == kind ? "Confirm " + name : "Choose " + name,
               [this, kind] {
                   if (pendingPerk != kind) {
                       pendingPerk = kind;
                       return;
                   }
                   apply(game.buyPermanent(kind, true));
                   pendingPerk.clear();
                   action("save");
               }, game.permanentBalance(true) > 0);
    };
    if (page == "skill_tree") {
        const Rect box = panel("Rebirth skill tree", 670, 422);
        label(box.x + 22, box.y + 62, "Each choice adds 25% and unlocks the next skill in its branch.", 14);
        const char* tracks[] = {"money", "token", "xp"};
        const char* names[] = {"Money", "Tokens", "XP"};
        const char* skills[][3] = {{"60s money rush", "4 guaranteed hits", "5 guaranteed hits"},
                                   {"60s token rush", "25s double ore", "30s double ore"},
                                   {"60s XP rush", "16s to find gold", "20s to find gold"}};
        for (int i = 0; i < 3; ++i) {
            const float x = box.x + 24 + i * 210;
            choose({x, box.y + 254, 188, 35}, tracks[i], names[i]);
            const auto level = progressCount(game.state["rebirth_perks"][tracks[i]]);
            draw.text(x, box.y + 100, names[i], brass, 16);
            for (int j = 0; j < 3; ++j) {
                const float y = box.y + 133 + 45 * j;
                if (j)
                    draw.rect({x + 5, y - 29, 2, 32}, j <= level ? brass : outline);
                draw.rect({x, y, 12, 12}, j < level ? brass : outline);
                label(x + 20, y - 1, skills[i][j], 14);
            }
        }
        label(box.x + 22, box.y + 304, "Choices left: " + compact(game.permanentBalance(true)) + " · Confirm to spend permanently.", 14);
        label(box.x + 22, box.y + 347, "Synergies: Jackhammer also triggers Explosive when both are on.", 14);
        label(box.x + 22, box.y + 373, "Token Greed + Experienced counts direct ore twice toward Rush.", 14);
        return;
    }
    const Rect box = panel("Prestige Shop", 640, 414);
    pageButton({box.x + 442, box.y + 344, 172, 32}, "Skill tree", "skill_tree");
    const float x = box.x + 22;
    const auto points = game.permanentBalance(false);
    const auto perks = game.permanentBalance(true);
    label(x, box.y + 64, "Prestige points", 14);
    draw.text(x + 130, box.y + 63, compact(points), brass, 16);
    label(x + 308, box.y + 64, "Rebirth choices", 14);
    draw.text(x + 451, box.y + 63, compact(perks), brass, 16);
    draw.rect({x, box.y + 97, box.w - 44, 1}, outline);
    draw.text(x, box.y + 111, "Mining bonus", brass, 14);
    draw.text(x + 208, box.y + 111, "Upgrade", brass, 14);
    draw.text(x + 416, box.y + 111, "Rebirth · +25%", brass, 14);
    float y = box.y + 144;
    for (const std::string kind : {"money", "token", "xp"}) {
        const std::string name = kind == "money" ? "Money" : kind == "token" ? "Tokens" : "XP";
        const int level = game.state["prestige_shop"][kind].asInt();
        const auto choices = progressCount(game.state["rebirth_perks"][kind]);
        const bool maxed = level >= Game::PrestigeShopCap;
        label(x, y, name + "  +" + compact(Game::shopPercent(level) + choices * 25) + "%");
        label(x, y + 23, "Lv " + std::to_string(level) +
                         " · " + compact(choices) + (choices == 1 ? " perk" : " perks"), 13);
        button({x + 204, y, 180, 40}, maxed ? "Max" : "Buy · " + std::to_string(level + 1) + " PP",
               [this, kind] {
                   apply(game.buyPermanent(kind, false));
                   action("save");
               }, !maxed && points > level);
        choose({x + 410, y, 184, 40}, kind, name);
        y += 65;
    }
    draw.rect({x, box.y + 336, box.w - 44, 1}, outline);
    label(x, box.y + 352, "1 PP per prestige · 1 choice per rebirth", 14);
    draw.text(x, box.y + 378, pendingPerk.empty() ? "Shop bonuses taper after level 25."
                                                 : "Confirm to spend permanently.",
              pendingPerk.empty() ? foreground : brass, 14);
}

void UI::Impl::rankRewards() {
    const Rect box = panel("Prestige Rewards", 510, 462);
    const float x = box.x + 24;
    const auto total = progressCount(game.state["total_prestige"]);
    const int current = game.state["prestige_level"].asInt();
    draw.text(x, box.y + 59, "Lifetime: " + blockCount(total) + " · Rebirth target: P" +
              std::to_string(game.rebirthTarget()), brass, 14);
    float y = box.y + 84;
    for (int i = 0; i < static_cast<int>(game.data.ranks.size()); ++i) {
        const auto& rank = game.data.ranks[i];
        if (!rank.isMember("reward"))
            continue;
        const auto pending = game.rankRewardPending(i);
        const auto cycle = game.data.balance["prestiges_per_rebirth"].asInt();
        const int goal = rank["reward_prestige"].asInt();
        const auto preview = game.rankRewardPreview(i);
        const auto round = preview["round"].asInt64();
        std::string milestone = goal == cycle ? "Rebirth " + std::to_string(round + 1)
                                              : "R" + std::to_string(round) + " · P" + std::to_string(goal);
        if (pending > 1)
            milestone += " · " + compact(pending) + " ready";
        draw.item({x, y + 12, 48, 48}, preview["item"], 0, glint);
        const int target = goal == cycle ? game.rebirthTarget() + 1 : goal;
        draw.text(x + 66, y + 5, milestone, pending ? brass : foreground, 15);
        label(x + 66, y + 27, preview["label"].asString(), 14);
        const float progress = pending ? 1.f : std::clamp(float(current) / target, 0.f, 1.f);
        draw.rect({x + 66, y + 53, 264, 5}, chrome::ink);
        if (progress > 0)
            draw.rect({x + 66, y + 53, 264 * progress, 5}, brass);
        button({box.x + box.w - 132, y + 18, 108, 36}, pending ? "Claim" : std::to_string(target - current) + " left",
               [this, i] { apply(game.claimRankReward(i)); }, pending > 0);
        y += 72;
    }
}

void UI::Impl::enchants() {
    Rect box = panel("Enchant Pickaxe", 690, 540);
    const char* categories[] = {"tokens", "sapphires", "rubies"};
    const float tabWidth = (box.w - 56) / 3;
    for (int i = 0; i < 3; ++i) {
        const std::string key = categories[i];
        const auto& currency = game.data.systems["currencies"][key];
        Rect tab{box.x + 20 + i * (tabWidth + 8), box.y + 58, tabWidth, 33};
        button(tab, currency["category"].asString(), [this, key] {
            enchantCategory = key;
            scroll = 0;
        });
        if (key == enchantCategory)
            chrome::selectedTab(draw, tab, currencyColor(game.data, key));
    }
    currencyLabel(box.x + 22, box.y + 106,
                  game.currencyName(enchantCategory) + ": " +
                      compact(game.state.get(enchantCategory, 0).asDouble()));
    Rect list{box.x + 20, box.y + 141, box.w - 40, box.h - 174};
    beginScroll(list);
    int columns = std::clamp(int((list.w + 8) / 196), 1, 3);
    float cardWidth = (list.w - (columns - 1) * 8 - 8) / columns;
    int index = 0;
    for (const auto& entry : game.data.enchants["order"]) {
        std::string key = entry.asString();
        if (game.enchantCurrency(key) != enchantCategory)
            continue;
        const Json& def = game.data.enchants["defs"][key];
        int level = game.state["enchants"].get(key, 0).asInt();
        int maximum = game.enchantCap(key);
        bool maxed = maximum >= 0 && level >= maximum;
        int required = def.get("required_pickaxe_level", 1).asInt();
        double cost = game.enchantCost(key, 1);
        bool locked = required > game.state["pick_level"].asInt();
        bool affordable = game.state.get(enchantCategory, 0).asDouble() >= cost;
        const int tier = game.enchantPrestige(key);
        bool enabled = level > 0 || tier > 0 || (!locked && !maxed && affordable);
        Rect card{list.x + (index % columns) * (cardWidth + 8), list.y - scroll + (index / columns) * 64,
                  cardWidth, 56};
        button(
            card, "",
            [this, key] {
                selectedEnchant = key;
                setAmount(1);
                setPage("enchant_detail", true);
            },
            enabled);
        enchantBook(draw, {card.x + 8, card.y + 12, 32, 32}, glint);
        const auto name = def.get("label", key).asString();
        draw.text(card.x + 47, card.y + 7, tier ? name + " P" + std::to_string(tier) : name,
                  enabled ? foreground : dim(foreground, .6f), 14);
        draw.text(card.x + 47, card.y + 30,
                  level > 0 && !game.activeEnchantLevel(key) ? "Off · Level " + std::to_string(level)
                  : locked ? "Pickaxe level " + std::to_string(required)
                         : std::to_string(level) + " / " + (maximum < 0 ? "No cap" : std::to_string(maximum)),
                  enabled ? foreground : dim(foreground, .6f), 13);
        if (visible(card))
            hints.push_back({card, locked  ? "Requires level " + std::to_string(required)
                                   : maxed ? def.get("label", key).asString() + ": " + std::to_string(level) +
                                                 " / " + std::to_string(maximum)
                                           : (affordable ? "Next level: " : "Can't afford: ") +
                                                 compact(cost) + " " + game.currencyName(enchantCategory)});
        ++index;
    }
    endScroll(list.y - scroll + ((index + columns - 1) / columns) * 64);
}

int UI::Impl::remainingEnchant() const {
    const int maximum = game.enchantCap(selectedEnchant);
    const int batch = game.data.enchants["max_buy_amount"].asInt();
    return maximum < 0 ? batch : std::clamp(maximum - game.enchantLevel(selectedEnchant), 0, batch);
}

void UI::Impl::setAmount(int value) {
    if (field == "enchant_amount") {
        field.clear();
        SDL_StopTextInput();
    }
    buyAmount = std::clamp(value, 1, std::max(1, remainingEnchant()));
    inputs["enchant_amount"] = std::to_string(buyAmount);
}

void UI::Impl::maximumAmount() {
    int low = 0, high = remainingEnchant();
    double balance = game.state.get(game.enchantCurrency(selectedEnchant), 0).asDouble();
    while (low < high) {
        int mid = low + (high - low + 1) / 2;
        if (game.enchantCost(selectedEnchant, mid) <= balance)
            low = mid;
        else
            high = mid - 1;
    }
    setAmount(low);
}

void UI::Impl::enchantDetail() {
    const Json& def = game.data.enchants["defs"][selectedEnchant];
    const std::string wallet = game.enchantCurrency(selectedEnchant);
    int level = game.state["enchants"].get(selectedEnchant, 0).asInt();
    int cap = game.enchantCap(selectedEnchant);
    const bool prestige = cap > 0 && def.get("prestige", true).asBool();
    const int tier = game.enchantPrestige(selectedEnchant);
    const bool maxed = cap > 0 && level >= cap;
    const bool finished = maxed && (!prestige || tier >= Game::MaxEnchantPrestige);
    int required = def.get("required_pickaxe_level", 1).asInt();
    bool locked = game.state["pick_level"].asInt() < required;
    const auto& effect = game.data.enchants["effects"][selectedEnchant];
    const bool salary = selectedEnchant == "salary";
    const float infoY = locked ? 158 : 134;
    const float controls = infoY + (salary || effect.isMember("cooldown") ? 26 : 0);
    const float height = controls + (prestige ? 218 : 188);
    Rect box = maxed ? panel("Enchant Pickaxe", 420, finished ? (prestige ? 176 : 150) : 258)
                     : panel("Enchant Pickaxe", 470, height);
    float x = box.x + 24, width = box.w - 48;
    label(x, box.y + 62,
          def.get("label", selectedEnchant).asString() + " · Level " + std::to_string(level) + " / " +
              (cap < 0 ? "No cap" : std::to_string(cap)),
          18);
    if (finished && prestige)
        label(x, box.y + 135, "Prestige V · +50% enchant power", 15);
    if (level > 0) {
        const bool active = game.activeEnchantLevel(selectedEnchant) > 0;
        button({maxed ? x : x + width - 160, box.y + 88, maxed ? width : 160, 35}, active ? "Turn off" : "Turn on", [this, active] {
            if (game.submit) {
                game.submit("enchant", intentArgs({selectedEnchant, active}));
                return;
            }
            auto& disabled = game.state["disabled_enchants"];
            if (active)
                disabled[selectedEnchant] = true;
            else
                disabled.removeMember(selectedEnchant);
        });
    }
    if (finished)
        return;
    if (prestige) {
        label(x, box.y + (maxed ? 137 : controls + 181), "Enchant prestige " + std::to_string(tier) + " / " +
              std::to_string(Game::MaxEnchantPrestige) + " · +" + std::to_string(tier * 10) + "% enchant power", 16);
        if (maxed) {
            label(x, box.y + 163, "Reset to 0 · +10% power · cap " + std::to_string(game.enchantCap(selectedEnchant, tier + 1)), 14);
            button({x, box.y + 196, width, 38}, "Prestige enchant", [this] {
                confirmAction = "enchant_prestige";
                confirmArgs = Json();
                setPage("confirm", true);
            }, !locked);
            return;
        }
    }
    currencyLabel(x, box.y + 94,
                  game.currencyName(wallet) + ": " + compact(game.state.get(wallet, 0).asDouble()));
    if (locked)
        label(x, box.y + 132, "Requires pickaxe level " + std::to_string(required), 14);
    if (salary) {
        const int shown = std::clamp(level, 1, cap);
        std::ostringstream odds;
        odds << (level ? "Proc: " : "Level 1: ") << std::fixed << std::setprecision(1)
             << std::min(1., shown * effect["chance_per_level"].asDouble()) * 100 << "% for "
             << compact(shown * effect["money_per_level"].asDouble() * (1 + .1 * tier)) << " money";
        label(x, box.y + infoY, odds.str(), 13);
    } else if (effect.isMember("cooldown")) {
        const double chance = std::min(game.enchantChanceCap(selectedEnchant, level, effect["chance_cap"].asDouble()),
                                       std::max(1, level) * effect["chance_per_level"].asDouble());
        const std::string odds = (level == 0 ? "Level 1: 1 in " : "Proc: 1 in ") +
                                 blockCount(std::ceil(1 / std::max(chance, 1e-15)));
        label(x, box.y + infoY, odds + " blocks · Cooldown " + clockText(effect["cooldown"].asDouble()), 13);
    }
    const auto& text = inputs["enchant_amount"];
    const bool digits = !text.empty() && text.size() <= 6 &&
                        std::all_of(text.begin(), text.end(), [](unsigned char c) { return std::isdigit(c); });
    const int requested = digits ? std::stoi(text) : 0;
    const bool valid = requested > 0 && requested <= remainingEnchant();
    buyAmount = valid ? requested : 1;
    auto& price = prices[selectedEnchant];
    if (price.level != level || price.count != buyAmount)
        price = {level, buyAmount, game.enchantCost(selectedEnchant, buyAmount)};
    label(x, box.y + controls + 9, "Levels to buy", 16);
    input({x + 132, box.y + controls, width - 304, 35}, "enchant_amount");
    const bool canBuy = !locked && remainingEnchant() > 0 &&
                        game.state[wallet].asDouble() >= game.enchantCost(selectedEnchant, 1);
    button({x + width - 160, box.y + controls, 160, 35}, "Max affordable", [this] { maximumAmount(); }, canBuy);
    const int changes[] = {-100, -10, -1, 1, 10, 100};
    float buttonWidth = (width - 5 * 7) / 6;
    for (int i = 0; i < 6; ++i) {
        int amount = changes[i];
        button({x + i * (buttonWidth + 7), box.y + controls + 45, buttonWidth, 36},
               (amount > 0 ? "+" : "") + std::to_string(amount),
               [this, amount] { setAmount(buyAmount + amount); });
    }
    const std::string cost = valid ? "Cost: " + compact(price.cost) + " " + game.currencyName(wallet)
                             : "Enter 1 to " + blockCount(remainingEnchant()) + " levels";
    currencyLabel(box.x + (box.w - draw.textWidth(cost, 16)) / 2, box.y + controls + 94, cost);
    const auto caption = locked ? "Locked by pick level" : !valid ? "Buy" :
                         "Buy " + std::to_string(buyAmount) + (buyAmount == 1 ? " level" : " levels");
    button({x + width / 2 - 110, box.y + controls + 124, 220, 40}, caption,
           [this, quoted = text, count = buyAmount] {
               if (inputs["enchant_amount"] != quoted)
                   return;
               const auto result = game.buyEnchant(selectedEnchant, count);
               apply(result);
               if (result.ok)
                   setAmount(1);
           }, valid && canBuy && game.state[wallet].asDouble() >= price.cost);
}

void UI::Impl::equipment() {
    Rect box = panel(page == "parts" ? "Pickaxe Parts" : "Crystals", 690, page == "parts" ? 500 : 540);
    float center = box.x + box.w * 0.5f;
    if (page == "parts") {
        const char* keys[] = {"head", "binding", "rod"};
        const char* labels[] = {"Head", "Binding", "Rod"};
        for (int i = 0; i < 3; ++i) {
            label(center - 110, box.y + 72 + i * 54, labels[i]);
            slot({center + 20, box.y + 60 + i * 54, 46, 46}, "parts", i,
                 game.state["equipped_parts"][keys[i]]);
        }
        label(box.x + 24, box.y + 226,
              "Parts Prestige: P" + std::to_string(game.state.get("parts_prestige", 0).asInt() + 1));
        button({box.x + box.w - 210, box.y + 214, 185, 34}, "Prestige Parts",
               [this] { apply(game.prestigeParts()); });
    } else {
        int count = game.crystalSlots();
        const int columns = 9;
        const float start = center - std::min(count, columns) * 48 * 0.5f;
        label(box.x + 24, box.y + 62, "Equipped (drag in/out)", 15);
        for (int i = 0; i < count; ++i) {
            float x = start + (i % columns) * 48, y = box.y + 96 + (i / columns) * 48;
            slot({x, y, 44, 44}, "crystals", i, game.state["equipped_crystals"][i]);
        }
        if (count < int(game.data.crystals["slot_levels"].size()))
            label(box.x + 24, box.y + 200,
                  "Slot " + std::to_string(count + 1) + " unlocks at Level " +
                      std::to_string(game.data.crystals["slot_levels"][count].asInt()),
                  15);
        pageButton({center - 190, box.y + 250, 180, 28}, "Combine Crystals", "combinecrystals");
        button({center + 10, box.y + 250, 180, 28}, "Unequip All", [this, count] {
            for (int i = count - 1; i >= 0; --i)
                if (game.state["equipped_crystals"][i].isObject()) {
                    auto result = game.transfer("crystals", i, "inventory");
                    if (!result.ok) {
                        apply(result);
                        break;
                    }
                }
        });
    }
    inventory(box);
}

void UI::Impl::robots() {
    Rect box = panel("Robots", 690, 610);
    currencyLabel(box.x + 22, box.y + 60,
                  "Rubies: " + compact(game.state["rubies"].asDouble()) +
                      "   Sapphires: " + compact(game.state["sapphires"].asDouble()),
                  14);
    Rect list{box.x + 22, box.y + 95, box.w - 44, box.h - 333};
    beginScroll(list);
    const auto& items = game.state["inventory_slots"];
    bool hasFuel = false;
    for (int i = 1; i < int(items.size()); ++i) {
        if (items[i].get("id", "") == "robot_fuel") {
            hasFuel = true;
            break;
        }
    }
    const auto& config = game.data.systems["robots"];
    const char* names[] = {"SellBoost Robot", "EXPBoost Robot", "TokenBoost Robot"};
    for (int i = 0; i < 3; ++i) {
        const Json& robot = game.state["robot_slots"][i];
        const float y = list.y - scroll + i * 83;
        slot({list.x, y + 8, 46, 46}, "robots", i, robot);
        draw.text(list.x + 58, y, names[i], robot.isObject() ? itemColor(robot) : foreground, 15);
        if (!robot.isObject()) {
            label(list.x + 58, y + 25, "Drag a robot here to equip it.", 13);
            continue;
        }
        label(list.x + 58, y + 23,
              "Level " + std::to_string(robot["level"].asInt()) + "  +" +
                  number((game.robotMultiplier(robot) - 1) * 100, 1) + "%",
              13);
        label(list.x + 58, y + 44,
              "Fuel: " + blockCount(robot["fuel"].asDouble()) + "  (" +
                  std::to_string(game.robotFuelCost(robot)) + "/block)",
              13);
        const float right = list.x + list.w - 234;
        Json args;
        args["index"] = i;
        const bool full = config.get("fuel_capacity", 1000000000).asInt() - robot["fuel"].asInt() <
                          config.get("fuel_per_item", 250).asInt();
        button({right, y + 3, 222, 29}, full ? "Fuel Full" : hasFuel ? "Load Fuel" : "No Fuel",
               [this, args] { apply(game.itemAction("robot_refuel", args)); }, hasFuel && !full);
        float x = right;
        for (int levels : {1, 10, 0}) {
            const Rect cell{x, y + 38, 70, 29};
            x += 76;
            const auto quote = game.robotUpgradeQuote(i, levels);
            const bool available = !quote.isMember("error");
            const bool affordable = available && game.state["rubies"].asDouble() >= quote["rubies"].asDouble() &&
                                    game.state["sapphires"].asDouble() >= quote["sapphires"].asDouble();
            const auto title = levels ? "+" + std::to_string(levels) : "Max";
            button(cell, title, [this, quote] { apply(game.itemAction("robot_upgrade", quote)); }, affordable);
            if (available) {
                hints.push_back({cell, "+" + quote["levels"].asString() + " · " +
                                       compact(quote["rubies"].asDouble()) + " Rubies · " +
                                       compact(quote["sapphires"].asDouble()) + " Sapphires"});
            } else {
                hints.push_back({cell, quote["error"].asString()});
            }
        }
    }
    endScroll(list.y - scroll + 3 * 83);
    inventory(box);
}

void UI::Impl::pets() {
    Rect box = panel("Pets & Hatchery", 690, 590);
    const float x = box.x + 22, y = box.y + 61;
    label(x, y, "Active Pet", 15);
    slot({x, y + 27, 52, 52}, "pet", 0, game.state["pet_data"]["active_pet"]);
    label(x + 82, y, "Food", 15);
    slot({x + 82, y + 27, 52, 52}, "pet_food", 0, Json());
    const Json& pet = game.state["pet_data"]["active_pet"];
    if (pet.isObject()) {
        draw.text(x + 150, y + 29, game.itemName(pet), itemColor(pet), 16);
        label(x + 150, y + 54,
              "Level " + std::to_string(pet.get("level", 1).asInt()) + "/75   EXP " +
                  std::to_string(pet.get("exp", 0).asInt()) + "/100",
              14);
        const auto& mutation = game.petMutation(pet);
        if (mutation.isObject())
            draw.text(x + 150, y + 76, mutation["label"].asString(), hexColor(mutation["color"].asString()),
                      13);
    } else
        label(x + 150, y + 41, "Drag a pet here to equip.", 14);
    button({box.x + box.w - 160, y + 25, 135, 36}, "Merge Pets", [this] {
        confirmAction = "merge_pets";
        confirmArgs = Json();
        setPage("confirm");
    });
    pageButton({box.x + box.w - 160, y + 70, 135, 29}, "Make Pet Food", "pet_food");
    label(x, y + 93, "Hatchery", 15);
    const Json& eggs = game.state["pet_data"]["hatchery"];
    const float start = box.x + (box.w - 6 * 70) * 0.5f;
    for (int i = 0; i < 6; ++i) {
        Json egg = eggs[i];
        if (egg.isObject())
            egg["id"] = egg.get("ready", false).asBool() ? "pet" : "pet_egg";
        slot({start + i * 70, y + 119, 50, 50}, "hatchery", i, egg);
        if (!egg.isObject())
            label(start + i * 70, y + 173, "Add egg", 12);
        else if (egg.get("ready", false).asBool())
            label(start + i * 70, y + 173, "Ready", 12);
    }
    const bool sitting = game.state["pet_data"].get("companion_sitting", false).asBool();
    label(x, box.y + 293, "Companion", 14);
    for (int i = 0; i < 2; ++i) {
        const bool sit = i == 0;
        Rect control{x + 96 + i * 84, box.y + 285, 76, 32};
        button(control, sit ? "Sit" : "Follow", [this, sit] {
            if (game.submit)
                game.submit("setting", intentArgs({"companion_sitting", sit}));
            else
                game.state["pet_data"]["companion_sitting"] = sit;
            action("save");
        }, pet.isObject() && pet.get("id", "") == "pet" && sitting != sit);
        if (pet.isObject() && sitting == sit)
            chrome::selectedTab(draw, control, brass);
    }
    pageButton({box.x + box.w - 180, box.y + 285, 154, 32}, "Expeditions", "expeditions");
    inventory(box);
}


void UI::Impl::storage() {
    std::string container = page;
    Json rows;
    std::string title = "Inventory";
    int count = 0;
    if (page == "vault") {
        title = "Player Vault";
        rows = game.vaultSlots(vaultIndex);
        container = "vault:" + std::to_string(vaultIndex);
        count = VaultPageSize;
    }
    if (page.rfind("pouch:", 0) == 0) {
        int index = -1;
        const auto end = page.data() + page.size();
        const auto parsed = std::from_chars(page.data() + 6, end, index);
        if (parsed.ec != std::errc{} || parsed.ptr != end || index <= 0 ||
            index >= int(game.state["inventory_slots"].size()) ||
            game.state["inventory_slots"][index].get("id", "") != "pouch") {
            setPage("inventory");
            return;
        }
        const Json& pouch = game.state["inventory_slots"][index];
        title = game.itemName(pouch);
        rows = pouch["items"];
        count = std::clamp(pouch.get("slots", 18).asInt(), 0, 54);
    }
    const float size = 43;
    const float storageHeight = ((count + 8) / 9) * size;
    const float controls = page == "vault" ? 82 : 0;
    Rect box = panel(title, count ? 9 * size + 48 : 490, count ? storageHeight + 299 + controls : 400);
    if (page == "vault") {
        const float x = box.x + 24, y = box.y + 57, width = box.w - 48;
        input({x, y, width - 94, 32}, "vault_name");
        button({x + width - 86, y, 86, 32}, "Rename", [this] {
            Json args;
            args["page"] = vaultIndex;
            args["name"] = inputs["vault_name"];
            apply(game.itemAction("vault_rename", args));
        });
        button(
            {x, y + 40, 32, 32}, "<", [this] { setPage("vault:" + std::to_string(vaultIndex - 1)); },
            vaultIndex > 0);
        label(x + 40, y + 47, std::to_string(vaultIndex + 1) + " / " + std::to_string(game.vaultPages()), 15);
        button(
            {x + 109, y + 40, 32, 32}, ">", [this] { setPage("vault:" + std::to_string(vaultIndex + 1)); },
            vaultIndex + 1 < game.vaultPages());
        const bool canBuy = game.vaultPages() < MaxVaultPages;
        button(
            {x + 155, y + 40, width - 155, 32},
            canBuy ? "Buy page · " + compact(game.nextVaultCost()) : "All pages unlocked",
            [this] {
                confirmAction = "vault_buy";
                confirmArgs = Json();
                confirmArgs["page"] = game.vaultPages();
                confirmArgs["cost"] = game.nextVaultCost();
                setPage("confirm");
            },
            canBuy);
    }
    if (count) {
        const float start = box.x + (box.w - 9 * size) * 0.5f;
        Rect top{start, box.y + 57 + controls, 9 * size, box.h - 299 - controls};
        beginScroll(top);
        for (int i = 0; i < count; ++i)
            slot({start + (i % 9) * size, top.y - scroll + (i / 9) * size, size - 2, size - 2}, container, i,
                 rows[i]);
        endScroll(top.y - scroll + storageHeight);
    } else {
        const float x = box.x + 24, y = box.y + 57;
        const float width = (box.w - 168) / 2, right = x + 120 + width;
        chrome::well(draw, {x, y, 96, 106}, dim(background, .63f), outline);
        draw.previewPlayer({x, y, 96, 106}, ctx.player, mouseX, mouseY);
        pageButton({x + 110, y, width, 32}, "Pickaxe", "pick");
        pageButton({right, y, width, 32}, "Pets", "pets");
        pageButton({x + 110, y + 37, 2 * width + 10, 32}, "Vault", "vault");
        pageButton({x + 110, y + 74, width, 32}, "Statistics", "statistics");
        pageButton({right, y + 74, width, 32}, "More", "more");
    }
    inventory(box);
}

void UI::Impl::more() {
    Rect box = panel("Mine menu", 600, 570);
    const float x = box.x + 24, width = (box.w - 60) * .5f, column = (box.w - 36) / 3;
    int ready = 0;
    for (const auto& row : game.milestones())
        ready += row.ready();
    pageButton({x, box.y + 54, width, 42},
               ready ? "Milestones · " + std::to_string(ready) + " ready" : "Milestones", "milestones");
    draw.image({x + 9, box.y + 61, 28, 28}, "ui/milestone.png");
    pageButton({x + width + 12, box.y + 54, width, 42}, "Daily rewards", "rewards");
    const float dayX = x + width + 24, dayY = box.y + 63;
    chrome::cut(draw, {dayX, dayY, 22, 21}, foreground);
    draw.rect({dayX, dayY + 1, 22, 5}, hexColor("#d45255"));
    for (float dx : {4.f, 15.f})
        draw.rect({dayX + dx, dayY - 2, 3, 5}, chrome::ink);
    for (int day = 0; day < 6; ++day)
        draw.rect({dayX + 3 + day % 3 * 6, dayY + 9 + day / 3 * 5, 4, 3},
                  day == 4 ? hexColor("#d45255") : chrome::ink);

    static constexpr std::pair<const char*, const char*> headings[] = {
        {"Quarry", "textures/prisontest_ore.png"},
        {"Equipment", "textures/prisontest_pickaxe.png"},
        {"World", "ui/world.png"},
    };
    const std::pair<const char*, const char*> entries[][6] = {
        {{"Mines", "mines"}, {"Mine upgrades", "mine_upgrades"}, {"Quarry styles", "quarry"},
         {"Contracts", "contracts"}, {"Challenge shaft", "shaft"}, {"Bosses", "bosses"}},
        {{"Pickaxe", "pick"}, {"Boosts", "boosts"}, {"Combine multipliers", "combinemulti"},
         {"Autominer", "automine"}, {"Robots", "robots"}, {"Pets", "pets"}},
        {{"Statistics", "statistics"}, {"Point shop", "pointshop"}, {"Expeditions", "expeditions"},
         {"Player vault", "vault"}, {"Filter", "filter"}, {"Bin", "bin"}}};
    const float step = (box.h - 286) / 6;
    for (int i = 0; i < 3; ++i) {
        const float left = x + i * column;
        const auto& [title, icon] = headings[i];
        chrome::well(draw, {left, box.y + 106, column - 12, 45 + 6 * step},
                     dim(background, .68f), outline);
        draw.image({left + 5, box.y + 112, 24, 24}, icon);
        if (draw.retro())
            draw.text(left + 34, box.y + 116, title, brass, 17);
        else
            lettering::heading(draw, left + 34, box.y + 116, title, brass, column - 48);
        draw.rect({left, box.y + 140, column - 12, 1}, outline);
        float y = box.y + 145;
        for (const auto& entry : entries[i]) {
            Rect link{left, y, column - 12, step};
            const bool hover = link.contains(mouseX, mouseY);
            const bool pressed = hover && leftDown;
            chrome::plate(draw, {left + 4, y + 1, link.w - 8, step - 3}, dim(background, 1.22f),
                          dim(outline, .76f), hover, pressed);
            draw.text(left + 13, y + (step - 19) / 2 + (pressed ? 3 : 0), entry.first,
                      hover ? brass : foreground, 15);
            region(link, [this, destination = entry.second] { setPage(destination, true); });
            y += step;
        }
    }
    if (progressCount(game.state["total_prestige"])) {
        pageButton({box.x + 24, box.y + box.h - 124, width, 38}, "Prestige rewards", "rank_rewards");
        pageButton({box.x + 36 + width, box.y + box.h - 124, width, 38}, "Skill tree", "skill_tree");
    } else {
        button({box.x + 24, box.y + box.h - 124, width, 38}, "Rank Up",
               [this] { action("progression", "rankup"); });
        button({box.x + 36 + width, box.y + box.h - 124, width, 38}, "Rank Up Max",
               [this] { action("progression", "rankupmax"); });
    }
    button({box.x + 24, box.y + box.h - 76, width, 38}, game.nextPrestigeLevel() ? "Prestige" : "Rebirth",
           [this] { action("progression", "prestige"); });
    const bool dev = game.state.get("devmode", false).asBool();
    const float right = x + width + 12, small = (width - (dev ? 16 : 8)) / (dev ? 3 : 2);
    pageButton({right, box.y + box.h - 76, small, 38}, "Settings", "settings");
    pageButton({right + small + 8, box.y + box.h - 76, small, 38}, "Help", "help");
    if (dev)
        pageButton({right + 2 * (small + 8), box.y + box.h - 76, small, 38}, "Devmode", "test");
}

void UI::Impl::milestones() {
    Rect box = panel("Milestones", 730, 570);
    const float x = box.x + 22, top = box.y + 108;
    const auto rows = game.milestones();
    int claimed = 0, points = 0;
    for (const auto& row : rows) {
        claimed += row.claimed;
        if (row.ready())
            points += row.points;
    }
    draw.image({x, box.y + 53, 36, 36}, "ui/milestone.png");
    label(x + 48, box.y + 62, std::to_string(claimed) + " claimed in this world", 15);
    button({box.x + box.w - 230, box.y + 52, 208, 38},
           points ? "Claim all · +" + std::to_string(points) + (points == 1 ? " point" : " points")
                  : "Nothing to claim",
           [this] { apply(game.claimMilestones()); }, points > 0);

    float y = top;
    auto trackTab = [&](const std::string& name) {
        const bool ready = std::any_of(rows.begin(), rows.end(), [&](const Milestone& row) {
            return row.title == name && row.ready();
        });
        Rect tab{x, y, 152, 32};
        button(tab, name + (ready ? "  +" : ""), [this, name] {
            milestoneTrack = name;
            scroll = 0;
        });
        if (milestoneTrack == name)
            chrome::selectedTab(draw, tab, brass);
        y += 38;
    };
    for (const auto& track : game.data.systems["achievements"])
        trackTab(track["title"].asString());
    trackTab("Auto bonuses");
    Rect list{x + 174, top + 35, box.w - 218, box.h - 169};
    if (milestoneTrack == "Auto bonuses") {
        label(list.x, top + 6, "Automatic mining bonuses", 17);
        beginScroll(list);
        y = list.y - scroll;
        const auto& bonuses = game.data.systems["reward_milestones"];
        const double blocks = game.state.get("blocks_mined", 0).asDouble();
        unsigned next = 0;
        while (next < bonuses.size() && bonuses[next]["blocks"].asDouble() <= blocks)
            ++next;
        auto showBonus = [&](unsigned index) {
            const auto& bonus = bonuses[index];
            const double money = bonus.get("money", 0).asDouble();
            currencyLabel(list.x, y, (index < next ? "✓ " : "  ") + compact(bonus["blocks"].asDouble()) +
                          " blocks:  " + compact(bonus["tokens"].asDouble()) + " tokens" +
                          (money > 0 ? " / " + compact(money) + " money" : ""), 15);
            y += 34;
        };
        for (unsigned i = next; i < bonuses.size() && i < next + 5; ++i)
            showBonus(i);
        for (unsigned i = next; i > 0; --i)
            showBonus(i - 1);
        endScroll(y);
        return;
    }
    beginScroll(list);
    y = list.y - scroll;
    for (const auto& row : rows) {
        if (row.title != milestoneTrack)
            continue;
        label(list.x, y + 6, row.target < 1000000000 ? blockCount(row.target) : compact(row.target), 16);
        label(list.x + 145, y + 6, "+" + std::to_string(row.points) +
              (row.points == 1 ? " point" : " points"), 15);
        const std::string status = row.claimed ? "Claimed" : row.ready() ? "Ready" :
                                   (row.target < 1000000000 ? blockCount(row.target - row.progress) : compact(row.target - row.progress)) + " left";
        label(list.x + list.w - draw.textWidth(status, 14) - 12, y + 7, status, 14);
        Rect bar{list.x, y + 32, list.w - 12, 4};
        draw.rect(bar, dim(outline, .45f));
        bar.w *= std::min(1., row.progress / row.target);
        draw.rect(bar, row.ready() ? Color{1, .77f, .26f, 1} : foreground);
        y += 49;
    }
    endScroll(y);
    for (const auto& row : rows)
        if (row.title == milestoneTrack) {
            label(list.x, top + 6, row.objective + " · " + blockCount(row.progress), 17);
            break;
        }
}

void UI::Impl::mines() {
    Rect box = panel("Mines", 690, 570);
    const float x = box.x + 24, width = box.w - 48;
    Rect list{x, box.y + 62, width, box.h - 142};
    beginScroll(list);
    float y = list.y - scroll;
    for (const auto& region : game.data.systems["regions"]) {
        const auto id = region["id"].asString();
        const bool unlocked = game.state["rebirth"].asDouble() >= region["rebirth"].asInt();
        const bool current = game.state["progression"]["mine"] == id;
        label(x, y, region["label"].asString() + " · Rebirth " + region["rebirth"].asString(), 17);
        paragraph(x, y + 26, width - 142, region["description"].asString(), 14);
        button(
            {x + width - 126, y + 22, 118, 34},
            current    ? "Current"
            : unlocked ? "Enter"
                       : "Locked",
            [this, id] {
                confirmAction = "mine_select";
                confirmArgs = Json();
                confirmArgs["id"] = id;
                setPage("confirm");
            },
            unlocked && !current);
        y += 99;
    }
    endScroll(y);
    pageButton({x, box.y + box.h - 60, 180, 34}, "Mine Upgrades", "mine_upgrades");
    pageButton({x + 190, box.y + box.h - 60, 180, 34}, "Challenge Shaft", "shaft");
    pageButton({x + 380, box.y + box.h - 60, 180, 34}, "Quarry Styles", "quarry");
}

void UI::Impl::quarry() {
    Rect box = panel("Quarry Styles", 690, 490);
    const float x = box.x + 24, width = box.w - 48;
    const auto prestige = game.state["total_prestige"].asInt64();
    const auto rebirths = game.state["rebirth"].asInt64();
    const auto style = sanitizeQuarryStyle(game.state["quarry_style"], prestige, rebirths);
    label(x, box.y + 62, "Total prestige " + blockCount(prestige) + "    Rebirth " + blockCount(rebirths), 14);
    const float categoryWidth = 138;
    const auto& categories = quarryCategories();
    for (unsigned i = 0; i < categories.size(); ++i) {
        const auto& category = categories[i];
        Rect tab{x, box.y + 103 + i * 40, categoryWidth, 32};
        button(tab, category.label, [this, id = category.id] {
            quarryCategory = id;
            scroll = 0;
        });
        if (quarryCategory == category.id)
            chrome::selectedTab(draw, tab, brass);
    }
    Rect list{x + categoryWidth + 20, box.y + 103, width - categoryWidth - 20, box.h - 124};
    beginScroll(list);
    float y = list.y - scroll;
    for (const auto& choice : quarryChoices(quarryCategory)) {
        const bool current = style[quarryCategory] == choice.id;
        const bool unlocked = choice.unlocked(prestige, rebirths);
        label(list.x, y + 3, choice.label, 16);
        const auto requirement = choice.rebirth ? "Rebirth " + blockCount(choice.rebirth)
                               : choice.prestige ? "P" + blockCount(choice.prestige)
                                                 : "Starter";
        label(list.x, y + 29, requirement, 12);
        button({list.x + list.w - 90, y + 3, 82, 34},
               current ? "Selected" : unlocked ? "Use" : "Locked",
               [this, category = quarryCategory, choice] {
                   const auto total = game.state["total_prestige"].asInt64();
                   const auto count = game.state["rebirth"].asInt64();
                   if (!choice.unlocked(total, count))
                       return;
                   auto next = sanitizeQuarryStyle(game.state["quarry_style"], total, count);
                   next[category] = choice.id;
                   game.state["quarry_style"] = next;
                   action("quarry_style");
                   action("save");
               }, unlocked && !current);
        y += 70;
    }
    endScroll(y);
}

void UI::Impl::mineUpgrades() {
    Rect box = panel("Mine Upgrades", 690, 510);
    const float x = box.x + 24, width = box.w - 48;
    label(x, box.y + 61, "Permanent upgrades. Changes apply on the next refill.", 14);
    Rect list{x, box.y + 94, width, box.h - 120};
    beginScroll(list);
    float y = list.y - scroll;
    for (const auto& upgrade : game.data.systems["mine_upgrades"]) {
        const auto quote = game.mineUpgradeQuote(upgrade["id"].asString());
        const bool maximum = quote["level"] == quote["max"];
        label(x, y,
              upgrade["label"].asString() + " · " + quote["level"].asString() + "/" + quote["max"].asString(),
              17);
        label(x, y + 26, upgrade["description"].asString(), 14);
        if (!maximum)
            label(x, y + 53,
                  compact(quote["money"].asDouble()) + " money · " + quote["points"].asString() +
                      " points · Rebirth " + quote["rebirth"].asString(),
                  13);
        button(
            {x + width - 120, y + 13, 112, 34}, maximum ? "Complete" : "Upgrade",
            [this, quote] {
                confirmAction = "mine_upgrade";
                confirmArgs = quote;
                setPage("confirm");
            },
            !maximum);
        y += 108;
    }
    endScroll(y);
}

void UI::Impl::bosses() {
    Rect box = panel("Bosses", 690, 490);
    const float x = box.x + 24, width = box.w - 48;
    const auto& boss = game.state["boss"];
    const auto& cfg = game.data.balance["bosses"];
    const bool active = boss.get("active", false).asBool();
    const int pending = boss.get("crystal_reward", 0).asInt();
    label(x, box.y + 63, "Defeated: " + blockCount(boss.get("defeated", 0).asInt()), 15);
    if (active) {
        label(x, box.y + 100,
              boss["label"].asString() + " · " + boss["points"].asString() + " points · T" +
                  boss["crystal_tier"].asString() + " crystal",
              18);
        label(x, box.y + 132,
              boss["health"].asString() + " blocks left · " + clockText(std::ceil(boss["remaining"].asDouble())),
              15);
        paragraph(x, box.y + 163, width, "Each block you break with your pickaxe deals 1 damage.", 14);
    } else if (pending > 0) {
        label(x, box.y + 100, "T" + std::to_string(pending) + " crystal waiting", 18);
        paragraph(x, box.y + 135, width,
                  "Free an inventory slot, then collect your crystal. Points have already been awarded.", 14);
    } else {
        paragraph(x, box.y + 100, width,
                  "Mine by hand with a level " + blockCount(cfg["required_pickaxe_level"].asInt()) +
                      "+ pickaxe to awaken a boss above the mine.", 15);
        label(x, box.y + 159,
              boss.get("cooldown", 0).asDouble() > 0
                  ? "Next encounter possible in " + clockText(std::ceil(boss["cooldown"].asDouble()))
                  : "Defeat it within " + clockText(cfg["duration"].asDouble()) + " to earn its rewards.",
              14);
    }
    Rect list{x, box.y + 205, width, 178};
    beginScroll(list);
    float y = list.y - scroll;
    for (const auto& variant : cfg["variants"]) {
        label(x, y, variant["label"].asString(), 16);
        label(x, y + 25,
              "P" + variant["prestige"].asString() + "+ · Base: " + variant["points"].asString() +
                  " points · T" + variant["crystal_tier"].asString() + " crystal",
              13);
        y += 58;
    }
    endScroll(y);
    const Rect control{x, box.y + box.h - 63, width, 37};
    if (active) {
        button(control, "View Boss", [this] {
            action("mine_entry", "boss");
            setPage("");
        });
    } else if (pending > 0) {
        button(control, "Collect Crystal", [this] { apply(game.claimBossReward()); });
    } else if (game.state.get("devmode", false).asBool()) {
        button(control, "Summon Boss", [this] { command("/test boss"); },
               !game.inShaft() && !ctx.resetting && !game.state["autominer_active"].asBool());
    }
}

void UI::Impl::shaft() {
    Rect box = panel("Challenge Shaft", 670, 445);
    const float x = box.x + 24, width = box.w - 48;
    const auto& saved = game.state["shaft"];
    const bool active = game.inShaft();
    const Json floor =
        active ? saved["floor"] : game.shaftFloor(saved["best_depth"].asInt64() + 1);
    Json condition;
    for (const auto& row : game.data.systems["shaft"]["conditions"])
        if (row["id"] == floor["condition"])
            condition = row;
    label(x, box.y + 63,
          "Best depth: " + saved["best_depth"].asString() +
              " · Floors cleared: " + saved["floors_cleared"].asString(),
          15);
    label(x, box.y + 103, "Floor " + floor["depth"].asString() + " · " + floor["region_label"].asString(),
          18);
    label(x, box.y + 137, condition["label"].asString(), 16);
    paragraph(x, box.y + 165, width, condition["description"].asString(), 14);
    label(x, box.y + 208,
          (active ? saved["progress"].asString() : "0") + "/" + floor["goal"].asString() +
              " blocks · Toughness: " + std::to_string(int(std::round(floor["dig_scale"].asDouble() * 100))) +
              "%",
          14);
    label(x, box.y + 237, "Reward: " + floor["points"].asString() + " points", 14);
    paragraph(x, box.y + 275, width,
              active ? "Clear blocks to finish this floor. Automining is unavailable. Rewards are "
                       "claimed once when cleared."
                     : "Unlocks after your first prestige. Your mine is saved while away. Each visit "
                       "starts after your best cleared floor.",
              14);
    const float bottom = box.y + box.h - 63;
    button(
        {x, bottom, width / 2 - 6, 37}, active ? "Descend" : "Enter Shaft",
        [this, active] { action("shaft", active ? "next" : "start"); },
        !ctx.resetting && (!active || game.shaftComplete()));
    if (active)
        button(
            {x + width / 2 + 6, bottom, width / 2 - 6, 37}, "Return to Mine",
            [this] {
                if (game.shaftComplete())
                    action("shaft", "leave");
                else {
                    confirmAction = "shaft_leave";
                    setPage("confirm");
                }
            },
            !ctx.resetting);
}

void UI::Impl::contracts() {
    const Json active = game.state["progression"]["contract"];
    Rect box = panel("Contracts", 660, active.isObject() ? 330 : 485);
    const float x = box.x + 24, width = box.w - 48;
    auto rewardText = [](const Json& row) {
        return row["points"].asString() + " points";
    };
    if (active.isObject()) {
        label(x, box.y + 65, active["label"].asString(), 18);
        paragraph(x, box.y + 98, width, game.contractText(active), 16);
        label(x, box.y + 155,
              compact(active["progress"].asDouble()) + " / " + compact(active["goal"].asDouble()) +
                  " · No expiry",
              15);
        label(x, box.y + 187, rewardText(active), 15);
        Json args;
        args["serial"] = active["serial"];
        button(
            {x, box.y + box.h - 66, width / 2 - 6, 38}, "Claim Rewards",
            [this, args] { apply(game.itemAction("contract_claim", args)); },
            active["progress"].asInt() >= active["goal"].asInt());
        button({x + width / 2 + 6, box.y + box.h - 66, width / 2 - 6, 38}, "Cancel Contract", [this, args] {
            confirmAction = "contract_cancel";
            confirmArgs = args;
            setPage("confirm");
        });
        return;
    }
    label(x, box.y + 64, "Choose one contract. No expiry.", 15);
    Rect list{x, box.y + 100, width, box.h - 124};
    beginScroll(list);
    float y = list.y - scroll;
    for (const auto& quote : game.contractChoices()) {
        label(x, y, quote["label"].asString(), 17);
        paragraph(x, y + 25, width - 120, game.contractText(quote), 14);
        label(x, y + 65, rewardText(quote), 14);
        button({x + width - 108, y + 12, 100, 34}, "Accept",
               [this, quote] { apply(game.itemAction("contract_accept", quote)); });
        y += 110;
    }
    endScroll(y);
}

void UI::Impl::expeditions() {
    Rect box = panel("Pet Expeditions", 690, 570);
    const float x = box.x + 24, width = box.w - 48;
    label(x, box.y + 64, "Trips advance as you mine. Recall pets any time.", 14);
    Rect list{x, box.y + 99, width, box.h - 125};
    beginScroll(list);
    float y = list.y - scroll;
    const auto& trips = game.state["progression"]["expeditions"];
    const int maximum = game.data.systems["expeditions"].get("slots", 3).asInt();
    auto placeName = [this](const Json& trip) {
        for (const auto& region : game.data.systems["regions"])
            if (region["id"] == trip["region"])
                return region["label"].asString();
        return std::string("Quarry");
    };
    auto rewardText = [this](const Json& trip) {
        std::string reward = trip["points"].asString() + " points";
        for (const auto& loot : trip["loot"])
            reward += " + " + loot.get("count", 1).asString() + " " + game.itemName(loot);
        return reward;
    };
    label(x, y, "Active trips · " + std::to_string(trips.size()) + "/" + std::to_string(maximum), 16);
    y += 32;
    if (trips.empty()) {
        label(x, y, "No pets away.", 14);
        y += 34;
    }
    for (const auto& trip : trips) {
        draw.item({x, y + 6, 42, 42}, trip["pet"], game.state["parts_prestige"].asInt(), glint);
        itemName(x + 58, y, trip["pet"], 15);
        label(x + 58, y + 23,
              placeName(trip) + " · " + compact(trip["progress"].asDouble()) + " / " +
                  compact(trip["goal"].asDouble()) + " blocks",
              13);
        label(x + 58, y + 49, rewardText(trip), 13);
        const bool ready = trip["progress"].asInt64() >= trip["goal"].asInt64();
        Json args;
        args["serial"] = trip["serial"];
        button({x + width - 100, y + 4, 92, 34}, ready ? "Collect" : "Recall", [this, args, ready] {
            if (ready)
                apply(game.itemAction("expedition_claim", args));
            else {
                confirmAction = "expedition_recall";
                confirmArgs = args;
                setPage("confirm");
            }
        });
        y += 90;
    }
    label(x, y + 8, "Spare pets in your inventory", 16);
    y += 42;
    bool found = false;
    for (int i = 1; i < int(game.state["inventory_slots"].size()); ++i) {
        const Json quote = game.expeditionQuote(i);
        if (quote.isNull())
            continue;
        found = true;
        draw.item({x, y + 6, 42, 42}, quote["pet"], game.state["parts_prestige"].asInt(), glint);
        itemName(x + 58, y, quote["pet"], 15);
        label(x + 58, y + 23, placeName(quote) + " · " + compact(quote["goal"].asDouble()) + " blocks", 13);
        label(x + 58, y + 47, rewardText(quote), 13);
        button(
            {x + width - 100, y + 4, 92, 34}, "Send",
            [this, quote] { apply(game.itemAction("expedition_start", quote)); },
            trips.size() < unsigned(maximum));
        y += 86;
    }
    if (!found) {
        label(x, y, "Move a spare pet into your inventory to send it.", 14);
        y += 28;
    }
    endScroll(y);
}

void UI::Impl::confirm() {
    const bool petBatch = page == "confirm" && confirmAction == "pet_food" &&
                          confirmArgs.isMember("pets") && confirmArgs["pets"].isArray();
    const bool binBatch = page == "confirm" && confirmAction == "bin_items" &&
                          confirmArgs.isMember("items") && confirmArgs["items"].isArray();
    const bool combine = page == "confirm" && confirmAction == "combinecrystals";
    const bool dust = page == "confirm" && confirmAction == "crystal_dust";
    const bool craft = page == "confirm" && confirmAction == "crystal_craft";
    const auto total = confirmArgs.get("count", 0).asInt64();
    const bool bulk = (dust && !confirmArgs["item"].get("identified", false).asBool() && total > 0) ||
                      (craft && total >= 8);
    Rect box = panel("Confirm", combine ? 690 : 530, combine ? 460 : petBatch || binBatch ? 440 : 330);
    std::string text;
    if (page == "prestige" || page == "confirm_prestige")
        text = std::string(game.nextPrestigeLevel() ? "Prestige" : "Rebirth") + " for " +
               compact(game.prestigeCost()) + " money? You keep the remaining balance.";
    else if (page == "rebirth" || page == "confirm_rebirth")
        text = "Rebirth for " + compact(game.prestigeCost()) + " money? You keep your gear and leftover money.";
    else if (confirmAction == "enchant_prestige")
        text = "Reset " + game.data.enchants["defs"][selectedEnchant]["label"].asString() +
               " to level 0? Each tier adds 10% power to this enchant once you buy levels again.";
    else if (confirmAction == "merge_pets")
        text = "Merge five Mythical pets from your inventory into one OVERPOWERED pet?";
    else if (confirmAction == "vault_buy")
        text = "Buy another " + std::to_string(VaultPageSize) + "-slot vault page for " +
               compact(confirmArgs["cost"].asDouble()) + " money?";
    else if (confirmAction == "mine_select")
        text = "Enter this mine? Your current mine will be refilled.";
    else if (confirmAction == "mine_upgrade")
        text = "Buy this permanent upgrade for " + compact(confirmArgs["money"].asDouble()) + " money and " +
               confirmArgs["points"].asString() + " points?";
    else if (confirmAction == "shaft_leave")
        text = "Leave this floor? Unfinished floor progress is lost. Your mine and earned items are kept.";
    else if (confirmAction == "contract_cancel")
        text = "Cancel this contract? Its progress and unclaimed rewards will be lost.";
    else if (confirmAction == "expedition_recall")
        text = "Recall this pet? The pet returns safely, but this trip earns no rewards.";
    else if (confirmAction == "crystal_dust")
        text = "Convert this crystal into dust?";
    else if (confirmAction == "crystal_craft")
        text = "Use four dust of this tier to craft one crystal of the next tier?";
    else if (combine)
        text = "Combine " + std::to_string(total) + " selected items to reach T" +
               confirmArgs["outputs"][0]["tier"].asString() +
               "? Used crystals lose their current boosts. Unused crystals and dust stay in your inventory.";
    else if (petBatch) {
        std::int64_t food = 0;
        for (const auto& row : confirmArgs["pets"])
            food += game.petFoodValue(row["item"]);
        const auto count = confirmArgs["pets"].size();
        text = "Convert " + std::to_string(count) + (count == 1 ? " pet into " : " pets into ") +
               std::to_string(food) + " pet food? This cannot be undone.";
    } else if (binBatch) {
        std::int64_t count = 0;
        for (const auto& row : confirmArgs["items"])
            count += row["item"].get("count", 1).asInt();
        text = "Trash " + std::to_string(count) + (count == 1 ? " item" : " items") +
               " and any pouch contents? Eligible items give tokens. This cannot be undone.";
    } else if (confirmAction == "pet_food")
        text = "Convert this pet into food?";
    else if (confirmAction == "combinemulti")
        text = "Combine four matching sell multipliers into one with double the strength and triple the "
               "duration?";
    else
        text = "Confirm this action?";
    paragraph(box.x + 28, box.y + 85, box.w - 56, text, 17);
    if (combine) {
        label(box.x + 28, box.y + 160, "Result", 15);
        const auto& outputs = confirmArgs["outputs"];
        beginScroll({box.x + 28, box.y + 185, box.w - 56, box.h - 300});
        for (unsigned i = 0; i < outputs.size(); ++i) {
            const float x = box.x + 28 + (i % 9) * 54;
            const float y = box.y + 185 + (i / 9) * 54 - scroll;
            slot({x, y, 40, 40}, "preview", int(i), outputs[i]);
            label(x, y + 40, "T" + outputs[i]["tier"].asString(), 12);
        }
        endScroll(box.y + 185 + ((outputs.size() + 8) / 9) * 54 - scroll);
    } else if (petBatch || binBatch) {
        const auto& selected = confirmArgs[petBatch ? "pets" : "items"];
        const float x = box.x + (box.w - 9 * 40) / 2;
        for (unsigned i = 0; i < selected.size(); ++i)
            slot({x + (i % 9) * 40, box.y + 160 + (i / 9) * 40, 38, 38}, "preview", int(i),
                 selected[i]["item"]);
    } else if (bulk) {
        const int tier = confirmArgs["item"].get("tier", 1).asInt();
        std::string details = (dust ? "Dust All: " : "Craft All: ") + std::to_string(total) +
                              " matching " + (dust ? "unidentified crystals" : "dust") + " make " +
                              std::to_string(total / 4) + " T" + std::to_string(tier + 1) + " crystals.";
        if (total % 4 > 0)
            details += " " + std::to_string(total % 4) + " T" + std::to_string(tier) + " dust " +
                       (dust ? "returned." : "left over.");
        paragraph(box.x + 28, box.y + 142, box.w - 56, details, 15);
    }
    auto convert = [this, petBatch, binBatch, combine](bool all) {
        if (page == "confirm" && confirmAction == "enchant_prestige") {
            apply(game.prestigeEnchant(selectedEnchant));
            setAmount(1);
            back();
            return;
        }
        if (page == "confirm" && confirmAction == "shaft_leave") {
            action("shaft", "leave");
            return;
        }
        if (page == "prestige" || page == "confirm_prestige" || page == "rebirth" ||
            page == "confirm_rebirth") {
            action("progression",
                   page == "rebirth" || page == "confirm_rebirth" ? "rebirth_confirm" : "prestige_confirm");
            setPage("");
            return;
        }
        Json args = confirmArgs;
        if (all)
            args["all"] = true;
        Result result = game.itemAction(confirmAction, args);
        if (result.ok) {
            if (petBatch) {
                petFoodSelection.clear();
                setPage("pet_food");
            } else if (binBatch) {
                binSelection.clear();
                setPage("bin");
            } else if (combine) {
                crystalSelection.clear();
                setPage("combinecrystals");
                action("save");
            } else
                setPage(confirmAction == "pet_food" ? "pets" : "inventory");
        }
        apply(result);
    };
    const float width = (box.w - 56 - (bulk ? 28 : 14)) / (bulk ? 3 : 2);
    const float y = box.y + box.h - 85;
    button({box.x + 28, y, width, 38},
           dust ? "Dust" : craft ? "Craft" : binBatch ? "Trash Selected" : combine ? "Combine" : "Confirm",
           [convert] { convert(false); });
    if (bulk)
        button({box.x + 42 + width, y, width, 38}, dust ? "Dust All" : "Craft All",
               [convert] { convert(true); });
    button({box.x + box.w - 28 - width, y, width, 38}, "Cancel", [this, petBatch, binBatch, combine] {
        std::string destination = "inventory";
        if (page == "confirm") {
            if (confirmAction == "enchant_prestige") {
                back();
                return;
            }
            if (confirmAction == "vault_buy")
                destination = "vault";
            else if (confirmAction == "mine_select")
                destination = "mines";
            else if (confirmAction == "mine_upgrade")
                destination = "mine_upgrades";
            else if (confirmAction == "contract_cancel")
                destination = "contracts";
            else if (confirmAction == "expedition_recall")
                destination = "expeditions";
            else if (confirmAction == "shaft_leave")
                destination = "shaft";
            else if (confirmAction == "pet_food")
                destination = petBatch ? "pet_food" : "pets";
            else if (binBatch)
                destination = "bin";
            else if (combine)
                destination = "combinecrystals";
        }
        setPage(destination);
    });
}

void UI::Impl::itemSelection() {
    const bool bin = page == "bin";
    const bool combine = page == "combinecrystals";
    auto& selection = bin ? binSelection : combine ? crystalSelection : petFoodSelection;
    Rect box = panel(bin ? "Bin" : combine ? "Combine Crystals" : "Make Pet Food", 690, 445);
    const auto& items = game.state["inventory_slots"];
    std::int64_t total = 0;
    Json selected(::Json::arrayValue);
    for (auto it = selection.begin(); it != selection.end();) {
        if (it->first >= int(items.size()) || items[it->first] != it->second)
            it = selection.erase(it);
        else {
            total += bin || combine ? it->second.get("count", 1).asInt() : game.petFoodValue(it->second);
            Json row;
            row["index"] = it->first;
            row["item"] = it->second;
            selected.append(row);
            ++it;
        }
    }
    paragraph(box.x + 26, box.y + 69, box.w - 52,
              bin ? "Select items to trash. Salvageable items give tokens. Your pickaxe stays."
                  : combine ? "Select crystals and dust to combine as far as possible."
                    : "Select pets to turn into food. Nothing is consumed until you confirm.");
    Json quote;
    if (combine) {
        quote = game.crystalCombineQuote(selected);
        if (quote.isMember("error"))
            paragraph(box.x + 26, box.y + 112, box.w - 52, quote["error"].asString(), 15);
        else
            label(box.x + 26, box.y + 112, std::to_string(total) + " selected · result up to T" +
                  quote["outputs"][0]["tier"].asString() + " · unused items kept");
    } else
        label(box.x + 26, box.y + 112,
              bin ? std::to_string(total) + (total == 1 ? " item selected" : " items selected")
                  : std::to_string(selection.size()) + " selected · " + std::to_string(total) + " pet food");
    const float actionsY = box.y + 150;
    button({box.x + 26, actionsY, 110, 34}, "Select All", [this, bin, combine] {
        auto& selection = bin ? binSelection : combine ? crystalSelection : petFoodSelection;
        const auto& items = game.state["inventory_slots"];
        for (int i = 1; i < int(items.size()); ++i)
            if (items[i].isObject() &&
                (bin ? items[i]["id"] != "pickaxe"
                     : combine ? items[i]["id"] == "crystal" || items[i]["id"] == "crystal_dust"
                               : items[i]["id"] == "pet"))
                selection[i] = items[i];
    });
    button({box.x + 146, actionsY, 80, 34}, "Clear",
           [this, bin, combine] { (bin ? binSelection : combine ? crystalSelection : petFoodSelection).clear(); },
           !selection.empty());
    button(
        {box.x + box.w - 166, actionsY, 140, 34},
        bin ? "Trash Selected" : combine ? "Combine Selected" : "Convert Selected",
        [this, bin, combine, selected, quote] {
            const char* key = bin ? "items" : "pets";
            confirmAction = bin ? "bin_items" : combine ? "combinecrystals" : "pet_food";
            confirmArgs = quote;
            if (!combine)
                confirmArgs[key] = selected;
            setPage("confirm");
        },
        !selection.empty() && !quote.isMember("error"));
    inventory(box);
}

void UI::Impl::combineMultipliers() {
    const auto recipes = game.multiplierRecipes();
    const float height = std::clamp(364.f + std::max(1.f, float(recipes.size())) * 54, 420.f, 620.f);
    Rect box = panel("Combine Multipliers", 690, height);
    float x = box.x + 22, width = box.w - 44;
    const float top = paragraph(x, box.y + 62, width,
                                "Four matching sell multipliers make one with twice the strength and "
                                "three times the duration. Limit: 25x.") +
                      12;
    Rect list{x, top, width, box.y + box.h - 242 - top};
    beginScroll(list);
    float y = list.y - scroll;
    if (recipes.empty()) {
        label(x, y, "No sell multipliers in your inventory.", 15);
        y += 28;
    }
    for (const auto& recipe : recipes) {
        const double amount = recipe["amount"].asDouble(), duration = recipe["duration"].asDouble();
        const int count = recipe["count"].asInt();
        label(x, y + 2, number(amount, 2) + "x · " + clockText(duration), 15);
        label(x, y + 24, std::to_string(count) + " items", 13);
        button(
            {x + width * .46f, y + 3, width * .54f - 8, 36},
            "Combine → " + number(std::min(25.0, amount * 2), 2) + "x · " + clockText(duration * 3),
            [this, recipe] { apply(game.itemAction("combinemulti", recipe)); }, count >= 4 && amount < 25);
        y += 54;
    }
    endScroll(y);
    inventory(box);
}

void UI::Impl::saveFilterRule(const std::string& pattern) {
    Json args;
    args["pattern"] = pattern;
    args["action"] = filterActions[filterAction];
    apply(game.itemAction("filter_rule", args));
}

void UI::Impl::filter() {
    Rect box = panel("Filter", 690, 550);
    Json settings = game.state["cleaner_settings"];
    float x = box.x + 22, y = box.y + 60, width = box.w - 44;
    const float half = (width - 12) / 2;
    button({x, y, half, 34}, settings.get("enabled", false).asBool() ? "Filter: On" : "Filter: Off",
           [this, settings]() mutable {
               settings["enabled"] = !settings.get("enabled", false).asBool();
               apply(game.itemAction("filter", settings));
           });
    const int vault = settings.get("vault", 1).asInt();
    std::string vaultName = "Vault: " + std::to_string(vault) + " · " + game.vaultName(vault - 1);
    while (draw.textWidth(vaultName, 14) > half - 18 && !vaultName.empty())
        eraseLast(vaultName);
    button({x + half + 12, y, half, 34}, vaultName, [this, settings, vault]() mutable {
        settings["vault"] = vault % game.vaultPages() + 1;
        apply(game.itemAction("filter", settings));
    });
    label(x, y + 48, "Listed drops use their action. Unlisted drops stay in inventory.", 13);
    label(x, y + 70, "Void deletes drops without a payout. Exact rules override families.", 13);
    const auto& held = game.state["inventory_slots"][game.state.get("selected_hotbar_index", 0).asInt()];
    const auto heldPattern = game.filterPattern(held, filterFamily);
    draw.item({x, y + 102, 32, 32}, held);
    std::string heldName = held.isObject() ? game.itemName(held) : "Nothing held";
    while (draw.textWidth(heldName, 14) > width - 335 && !heldName.empty())
        eraseLast(heldName);
    label(x + 40, y + 110, heldName, 14);
    button({x + width - 282, y + 100, 154, 34}, filterFamily ? "Item Family" : "Exact Item",
           [this] { filterFamily = !filterFamily; });
    button(
        {x + width - 116, y + 100, 116, 34}, "Add Held",
        [this, heldPattern] {
            inputs["filter_pattern"] = heldPattern;
            saveFilterRule(heldPattern);
        },
        !heldPattern.empty());
    input({x, y + 146, width - 260, 35}, "filter_pattern", "Item id or module:*");
    button({x + width - 248, y + 146, 125, 35}, filterActions[filterAction],
           [this] { filterAction = (filterAction + 1) % filterActions.size(); });
    button({x + width - 112, y + 146, 112, 35}, "Save Rule",
           [this] { saveFilterRule(inputs["filter_pattern"]); });
    Rect list{x, y + 197, width, box.h - 277};
    beginScroll(list);
    float rowY = list.y - scroll;
    for (unsigned i = 0; i < settings["rules"].size(); ++i) {
        const auto& rule = settings["rules"][i];
        const auto pattern = rule["pattern"].asString();
        std::string caption = pattern;
        while (draw.textWidth(caption, 14) > width - 220 && !caption.empty())
            eraseLast(caption);
        button({x, rowY, width - 198, 32}, caption, [this, pattern, rule] {
            inputs["filter_pattern"] = pattern;
            const auto found =
                std::find(filterActions.begin(), filterActions.end(), rule["action"].asString());
            filterAction = int(std::distance(filterActions.begin(), found));
        });
        button(
            {x + width - 186, rowY, 92, 32}, rule["action"].asString(),
            [this, i, settings]() mutable {
                auto& action = settings["rules"][i]["action"];
                const auto found =
                    std::find(filterActions.begin(), filterActions.end(), action.asString());
                action =
                    filterActions[(std::distance(filterActions.begin(), found) + 1) % filterActions.size()];
                apply(game.itemAction("filter", settings));
            });
        button({x + width - 82, rowY, 78, 32}, "Remove", [this, i, settings]() mutable {
            Json removed;
            settings["rules"].removeIndex(i, &removed);
            apply(game.itemAction("filter", settings));
        });
        rowY += 43;
    }
    if (settings["rules"].empty())
        label(x + 4, rowY + 6, "No rules. Add a held item or enter its id.", 14);
    endScroll(rowY);
}

void UI::Impl::pointshop() {
    Rect box = panel("Point Shop", 690, 560);
    const double points = game.state.get("points", 0).asDouble();
    label(box.x + 22, box.y + 58, "Points: " + compact(points));
    Rect list{box.x + 22, box.y + 94, box.w - 44, box.h - 125};
    beginScroll(list);
    float y = list.y - scroll;
    for (const auto& product : game.pointShopProducts()) {
        draw.item({list.x + 4, y, 34, 34}, product["item"]);
        label(list.x + 50, y + 9, product["name"].asString());
        const std::string key = product["key"].asString();
        const int price = product["price"].asInt();
        button({list.x + list.w - 148, y, 130, 35}, std::to_string(price) + (price == 1 ? " point" : " points"),
               [this, key] {
                   Json args;
                   args["key"] = key;
                   apply(game.itemAction("buy_point", args));
               }, points >= price);
        y += 47;
    }
    endScroll(y);
}

void UI::Impl::automine() {
    Rect box = panel("Autominer", 560, 380);
    float x = box.x + 26, y = box.y + 75, width = box.w - 52;
    label(x, y, "Runtime: " + clockText(game.autominerRuntime()));
    label(x, y + 265, "Stored time: " + clockText(game.state.get("autominer_time", 0).asDouble()), 14);
    int speed = game.state.get("autominer_bps", 3).asInt();
    int unlocked = game.state.get("autominer_unlocked_bps", 3).asInt();
    label(x, y + 38, "Speed: " + std::to_string(speed) + " blocks / second");
    label(x, y + 65, "Time cost: " + std::to_string(game.autominerTickCost()) + "s / second", 14);
    button(
        {x, y + 99, 42, 34}, "−",
        [this, speed] {
            Json args;
            args["value"] = speed - 1;
            apply(game.itemAction("autominer_bps", args));
        },
        speed > 1);
    button(
        {x + 52, y + 99, 42, 34}, "+",
        [this, speed] {
            Json args;
            args["value"] = speed + 1;
            apply(game.itemAction("autominer_bps", args));
        },
        speed < unlocked);
    const Json& cfg = game.data.systems["autominer"];
    const double cost = cfg["upgrade_costs"][std::to_string(unlocked + 1)].asDouble();
    const bool maxed = unlocked >= cfg.get("max_bps", 10).asInt();
    const std::string upgrade = maxed ? "10 BPS unlocked" :
        "Upgrade to " + std::to_string(unlocked + 1) + " BPS: " + compact(cost);
    button(
        {x + 112, y + 99, width - 112, 34}, upgrade,
        [this] { apply(game.itemAction("autominer_upgrade")); }, !maxed && cost > 0);
    bool active = game.state.get("autominer_active", false).asBool();
    button({x, y + 153, width, 38}, active ? "Stop Autominer" : "Start Autominer",
           [this, active] { apply(game.itemAction(active ? "autominer_stop" : "autominer_start")); });
    paragraph(x, y + 210, width, "Hold your pickaxe. Manual mining is disabled while automining.", 14);
}

void UI::Impl::rename() {
    Rect box = panel("Rename", 620, 350);
    paragraph(box.x + 26, box.y + 69, box.w - 52,
              "Paste a Minecraft gradient, or use &#rrggbb and &l for bold. Up to 40 characters. "
              "Confirming spends one Rename Token.",
              15);
    input({box.x + 26, box.y + 143, box.w - 52, 38}, "rename");
    button({box.x + 26, box.y + 212, (box.w - 64) / 2, 38}, "Preview", [this] {
        Json args;
        args["text"] = inputs["rename"];
        apply(game.itemAction("rename_preview", args));
    });
    button({box.x + 38 + (box.w - 64) / 2, box.y + 212, (box.w - 64) / 2, 38}, "Confirm", [this] {
        Json args;
        args["text"] = inputs["rename"];
        auto result = game.itemAction("rename", args);
        if (result.ok)
            setPage("");
        apply(result);
    });
}

void UI::Impl::searchHelp() {
    inputs["help_search"] = inputs["help_search"].substr(0, 128);
    helpQuery = inputs["help_search"];
    std::transform(helpQuery.begin(), helpQuery.end(), helpQuery.begin(),
                   [](unsigned char c) { return char(std::tolower(c)); });
    game.state["_help_search"] = inputs["help_search"];
    scroll = helpListScroll = 0;
}

void UI::Impl::help() {
    Rect box = panel("Help", 730, 570);
    float x = box.x + 22, width = box.w - 44;
    const char* tabs[] = {"commands", "guide"};
    const char* labels[] = {"Commands", "Guide"};
    for (int i = 0; i < 2; ++i) {
        const std::string tab = tabs[i];
        Rect tabBox{x + i * 126, box.y + 58, 118, 31};
        button(tabBox, labels[i], [this, tab] {
            helpTab = tab;
            helpPage.clear();
            scroll = helpListScroll = 0;
        });
        if (helpTab == tab)
            chrome::selectedTab(draw, tabBox, brass);
    }
    input({x, box.y + 101, width - 76, 32}, "help_search",
          helpTab == "commands" ? "Search commands" : "Search guide");
    button({x + width - 68, box.y + 101, 68, 32}, "Clear", [this] {
        inputs["help_search"].clear();
        searchHelp();
        field = "help_search";
        SDL_StartTextInput();
    });
    struct HelpPage {
        std::string id, title, section;
        Json body;
    };
    std::vector<HelpPage> pages;
    auto matches = [this](std::string text) {
        std::transform(text.begin(), text.end(), text.begin(),
                       [](unsigned char c) { return char(std::tolower(c)); });
        std::istringstream query(helpQuery);
        std::string word;
        while (query >> word)
            if (text.find(word) == std::string::npos)
                return false;
        return true;
    };
    if (helpTab == "guide") {
        for (const auto& section : game.data.help["sections"])
            for (const auto& entry : section["pages"])
                if (matches(section["title"].asString() + " " + jsonText(entry)))
                    pages.push_back({"wiki:" + entry["id"].asString(), entry["title"].asString(),
                                     section["title"].asString(), entry["body"]});
    } else {
        if (ctx.online) {
            const auto& info = game.data.help["multiplayer"];
            const bool staff = ctx.profile["role"] == "Developer" || ctx.profile["role"] == "Moderator";
            HelpPage online{"multiplayer", "Multiplayer", "Commands", Json(::Json::arrayValue)};
            auto add = [&](const std::string& usage, const std::string& description) {
                if (!matches(usage + " " + description + " multiplayer"))
                    return;
                Json row;
                row["usage"] = usage;
                row["description"] = description;
                online.body.append(row);
            };
            add("/spawn", info["spawn"].asString());
            add("/mine", info["mine_visits"].asString());
            add("/leaderboard, /lb", info["leaderboard"].asString());
            add("/cosmetics", info["cosmetics"].asString());
            add("/seen <player>", "Show when a player was last online.");
            add("Connecting", info["connect"].asString());
            add("Block tags", info["block_tags"].asString());
            add("Chat", info["sharing"].asString());
            if (staff) {
                add("/fly", info["fly"].asString());
                add("/mute, /ban, /banip <player> [time] [reason]", "Use 3m or 3 minutes. Omit time for permanent.");
                add("/unmute, /unban, /unbanip <player>", "Remove a restriction.");
                add("/warn <player> [reason]", "Send a warning.");
            }
            if (!online.body.empty())
                pages.push_back(online);
        }
        for (const auto& entry : game.data.help["commands"]) {
            const bool dev = entry.get("devmode", false).asBool();
            if ((dev && !game.state.get("devmode", false).asBool()) || !matches(jsonText(entry)))
                continue;
            const std::string category = dev ? "Devmode" : entry.get("category", "General").asString();
            auto found = std::find_if(pages.begin(), pages.end(),
                                      [&](const HelpPage& item) { return item.id == category; });
            if (found == pages.end()) {
                pages.push_back({category, category, "Commands", Json(::Json::arrayValue)});
                found = pages.end() - 1;
            }
            found->body.append(entry);
        }
    }
    int selected = 0;
    for (unsigned i = 0; i < pages.size(); ++i)
        if (pages[i].id == helpPage)
            selected = int(i);
    if (!pages.empty())
        helpPage = pages[selected].id;
    helpListBox = {x, box.y + 145, std::min(218.f, width * .34f), box.h - 167};
    chrome::well(draw, helpListBox, dim(background, .65f), outline);
    const float articleScroll = scroll;
    scroll = helpListScroll;
    beginScroll({helpListBox.x + 2, helpListBox.y + 2, helpListBox.w - 4, helpListBox.h - 4});
    float y = clipping.y - scroll;
    std::string section;
    for (unsigned i = 0; i < pages.size(); ++i) {
        if (helpTab == "guide" && pages[i].section != section) {
            section = pages[i].section;
            label(clipping.x + 7, y + 6, section, 12);
            y += 28;
        }
        Rect row{clipping.x, y, clipping.w - 5, 29};
        if (int(i) == selected || row.contains(mouseX, mouseY))
            draw.rect(row, dim(background, int(i) == selected ? 1.7f : 1.3f));
        if (int(i) == selected)
            draw.rect({row.x, y + 2, 3, 25}, brass);
        draw.text(row.x + 7, y + 5, pages[i].title, int(i) == selected ? brass : foreground, 15);
        const auto id = pages[i].id;
        region(row, [this, id] {
            helpPage = id;
            scroll = 0;
        });
        y += 29;
    }
    endScroll(y);
    helpListScroll = scroll;
    helpListMaximum = scrollMaximum;
    scroll = articleScroll;
    const float articleX = helpListBox.x + helpListBox.w + 14;
    Rect article{articleX, helpListBox.y, x + width - articleX, helpListBox.h};
    beginScroll(article);
    y = article.y - scroll;
    if (pages.empty()) {
        label(article.x, y, "No matches", 18);
        y = paragraph(article.x, y + 32, article.w - 8,
                      helpTab == "commands" ? "Try a command, alias or category. For topics, open Guide."
                                            : "Try an item name or open Commands.");
    } else {
        const auto& entry = pages[selected];
        label(article.x, y, entry.section, 14);
        y = paragraph(article.x, y + 25, article.w - 8, entry.title, 18) + 10;
        for (const auto& line : entry.body) {
            if (helpTab == "guide") {
                y = paragraph(article.x, y, article.w - 8, line.asString(), 15) + 12;
                continue;
            }
            y = paragraph(article.x, y, article.w - 8,
                          line.get("usage", "/" + line["command"].asString()).asString(), 15) +
                5;
            y = paragraph(article.x, y, article.w - 8, line["description"].asString(), 14) + 5;
            std::string aliases;
            for (const auto& alias : line["aliases"])
                aliases += (aliases.empty() ? "Aliases: /" : ", /") + alias.asString();
            if (!aliases.empty())
                y = paragraph(article.x, y, article.w - 8, aliases, 12) + 5;
            y += 15;
        }
    }
    endScroll(y);
}

void UI::Impl::information() {
    if (page == "rewards") {
        const auto daily = game.dailyReward();
        const bool available = daily["available"].asBool();
        const Rect box = panel("Daily Rewards", 470, 280);
        const float x = box.x + 24, y = box.y + 60;
        label(x, y, "Day " + daily["streak"].asString() + "  ·  " +
              number(daily["streak_multiplier"].asDouble(), 1) + "x streak", 16);
        currencyLabel(x, y + 36, compact(daily["money"].asDouble()) + " money   " +
                                 compact(daily["tokens"].asDouble()) + " tokens", 16);
        label(x, y + 64, "1 T" + daily["crystal_tier"].asString() + " crystal   " +
                          daily["points"].asString() + " points", 16);
        button({x, y + 105, box.w - 48, 38}, available ? "Claim Daily Reward" : "Claimed",
               [this] { apply(game.claimDailyReward()); }, available);
        label(x, y + 161, std::string(available ? "Resets in " : "Next claim in ") +
              clockText(daily["wait_seconds"].asDouble()), 14);
        return;
    }
    Rect box = panel(page == "boosts" ? "Boosts" : "Help", 730, 570);
    Rect list{box.x + 22, box.y + 61, box.w - 44, box.h - 89};
    beginScroll(list);
    float y = list.y - scroll;
    if (page == "boosts") {
        const int rush = game.state.get("_rush_kind", 0).asInt();
        const double remaining = game.state.get("_rush_remaining", 0).asDouble();
        if (remaining > 0)
            label(list.x, y, std::string(RushLabels[rush]) + " · " + clockText(std::ceil(remaining)));
        else
            label(list.x, y, "Next: " + std::string(RushLabels[rush % 3 + 1]) + " in " +
                  std::to_string(RushBlocks - game.state.get("_rush_blocks", 0).asInt()) + " pickaxe blocks");
        y += 38;
        const char* keys[] = {"money", "token", "xp"};
        const char* names[] = {"Money", "Tokens", "EXP"};
        for (int i = 0; i < 3; ++i) {
            currencyLabel(list.x, y, std::string(names[i]) + ": " + number(game.boost(keys[i]), 2) + "x", 18);
            y += 33;
            if (game.state.get("_rampage_remaining", 0).asDouble() > 0) {
                label(list.x + 15, y, "Rampage: +" + number(game.rampageBonus(), 2) + "x mining · " +
                                         clockText(std::ceil(game.state["_rampage_remaining"].asDouble())) +
                                         " until -5%", 14);
                y += 28;
            }
            const auto& robot = game.state["robot_slots"][i == 1 ? 2 : i == 2 ? 1 : 0];
            if (robot.isObject()) {
                const bool powered = robot.get("fuel", 0).asInt() >= game.robotFuelCost(robot);
                label(list.x + 15, y,
                      "Robot: " + (powered ? number(game.robotMultiplier(robot), 3) + "x" : "Out of fuel"),
                      14);
                y += 28;
            }
            for (const auto& boost : game.state["boosts"][keys[i]]) {
                if (!boost.isObject())
                    continue;
                label(list.x + 15, y,
                      number(boost.get("amount", 1).asDouble(), 2) + "x    " +
                          clockText(boost.get("remaining", 0).asDouble()));
                y += 28;
            }
            y += 18;
        }
        for (const auto& value : game.data.systems["endgame"]) {
            const auto id = value.asString();
            const double remaining = game.state["endgame"][id].get("remaining", 0).asDouble();
            if (remaining <= 0 || game.endgameMultiplier(id) <= 1)
                continue;
            label(list.x, y, game.data.enchants["defs"][id]["label"].asString() + ": " + clockText(remaining),
                  15);
            y += 28;
        }
        const auto& mutation = game.petMutation(game.state["pet_data"]["active_pet"]);
        if (mutation.isObject())
            y = paragraph(list.x, y, list.w,
                          mutation["label"].asString() + ": " + mutation["description"].asString(), 14) +
                16;
        button({list.x, y, 230, 36}, "Return Sell Multiplier",
               [this] { apply(game.itemAction("endmulti")); });
        y += 48;

    }
    endScroll(y);
}

} // namespace prison
