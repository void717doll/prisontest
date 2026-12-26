#include "prison/multiplayer.hpp"
#include "prison/companion.hpp"
#include "prison/quarry.hpp"
#include "prison/ui.hpp"
#include "prison/world.hpp"
#include <SDL.h>
#include <SDL_opengl.h>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <memory>
#include <set>
#include <stdexcept>

using namespace prison;
using Value = prison::Json;

namespace {
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}

struct Sdl {
    Sdl() {
        SDL_SetMainReady();
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0)
            throw std::runtime_error(SDL_GetError());
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    }
    ~Sdl() {
        SDL_Quit();
    }
};

struct WindowDeleter {
    void operator()(SDL_Window* window) const {
        SDL_DestroyWindow(window);
    }
};

std::unique_ptr<SDL_Window, WindowDeleter> window() {
    auto value = std::unique_ptr<SDL_Window, WindowDeleter>(
        SDL_CreateWindow("prisoncpp ui regression", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 1280,
                         800, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN));
    if (!value)
        throw std::runtime_error(SDL_GetError());
    return value;
}

struct Point {
    float x, y;
};

Rect panel(float width, float height) {
    return {(1280 - width) / 2, (800 - height) / 2, width, height};
}

Point inventorySlot(int index, float height) {
    Rect box = panel(690, height);
    int row = index < 9 ? 3 : (index - 9) / 9;
    int column = index % 9;
    float x = box.x + (box.w - 43 * 9) / 2 + column * 43;
    float y = box.y + box.h - 4 * 43 - 32 + row * 43 + (row == 3 ? 5 : 0);
    return {x + 20, y + 20};
}

Value item(const char* id) {
    Value result;
    result["id"] = id;
    result["count"] = 1;
    return result;
}

struct Fixture {
    Game game;
    std::unique_ptr<SDL_Window, WindowDeleter> window_;
    Renderer renderer;
    UiContext context;
    UI ui;
    std::filesystem::path screenshots;

    Fixture(const Data& data, std::filesystem::path pictures)
        : game(data), window_(window()), renderer(window_.get(), data), ui(game, renderer, context),
          screenshots(std::move(pictures)) {
        SDL_GL_SetSwapInterval(0);
        context.settings = defaultSettings();
        context.playing = true;
        context.buildHash = "ui-test";
        context.worlds = Value(::Json::arrayValue);
        fresh();
        if (!screenshots.empty())
            std::filesystem::create_directories(screenshots);
    }

    void fresh() {
        game.newWorld(true);
        game.random.seed(12);
        for (unsigned i = 1; i < game.state["inventory_slots"].size(); ++i)
            game.state["inventory_slots"][i] = Value();
        context.actions.clear();
        context.messages.clear();
        context.playing = true;
        ui.open("");
        paint();
    }

    void paint(const std::string& image = "") {
        renderer.begin(1);
        renderer.beginUI();
        ui.draw();
        if (!image.empty() && !screenshots.empty())
            renderer.screenshot(screenshots / (image + ".png"));
        renderer.present();
    }

    void open(const std::string& page) {
        ui.open(page);
        paint();
    }

    std::vector<unsigned char> pixels() {
        renderer.begin(1);
        renderer.beginUI();
        ui.draw();
        return readPixels();
    }

    std::vector<unsigned char> readPixels() {
        std::vector<unsigned char> image(1280 * 800 * 4);
        renderer.flush();
        glReadBuffer(GL_BACK);
        glReadPixels(0, 0, 1280, 800, GL_RGBA, GL_UNSIGNED_BYTE, image.data());
        return image;
    }

    void wheel(int steps) {
        SDL_Event event{};
        event.type = SDL_MOUSEWHEEL;
        event.wheel.y = steps;
        ui.event(event);
    }

    void motion(Point point) {
        SDL_Event event{};
        event.type = SDL_MOUSEMOTION;
        event.motion.x = int(std::lround(point.x));
        event.motion.y = int(std::lround(point.y));
        ui.event(event);
    }

    void mouse(Point point, bool down, Uint8 button = SDL_BUTTON_LEFT) {
        SDL_Event event{};
        event.type = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
        event.button.button = button;
        event.button.x = int(std::lround(point.x));
        event.button.y = int(std::lround(point.y));
        ui.event(event);
    }

    void click(Point point, Uint8 button = SDL_BUTTON_LEFT) {
        motion(point);
        mouse(point, true, button);
        mouse(point, false, button);
        paint();
    }

    void drag(Point from, Point to) {
        motion(from);
        mouse(from, true);
        motion(to);
        paint();
        mouse(to, false);
        paint();
    }

    void key(SDL_Keycode key, Uint16 modifiers = KMOD_NONE) {
        SDL_Event event{};
        event.type = SDL_KEYDOWN;
        event.key.keysym.sym = key;
        event.key.keysym.mod = modifiers;
        ui.event(event);
        paint();
    }

    void text(const char* value) {
        SDL_Event event{};
        event.type = SDL_TEXTINPUT;
        std::strncpy(event.text.text, value, sizeof(event.text.text) - 1);
        ui.event(event);
        paint();
    }

    bool action(const std::string& kind, const std::string& value = "") const {
        for (const auto& row : context.actions)
            if (row.kind == kind && (value.empty() || row.value == value))
                return true;
        return false;
    }
};

void rankRewards(Fixture& f) {
    f.fresh();
    f.open("pick");
    const auto pick = panel(490, 530);
    f.click({pick.x + 390, pick.y + 265});
    check(f.ui.menu() == "rank_rewards", "pickaxe opens rank rewards");
    const auto box = panel(510, 462);
    const Point claim{box.x + box.w - 78, box.y + 120};
    f.click(claim);
    check(!f.game.rankRewardClaimed(5), "prestige rewards start locked");
    f.game.state["total_prestige"] = 10;
    f.game.state["prestige_level"] = 10;
    f.paint();
    f.click(claim);
    check(f.game.rankRewardClaimed(5), "p10 item can be claimed");
    f.paint("rank-rewards");
    f.game.state["total_prestige"] = 101;
    f.game.state["rebirth"] = 1;
    f.open("pick");
    f.click({pick.x + 90, pick.y + 265});
    check(f.ui.menu() == "prestige_shop", "pickaxe opens prestige shop");
    f.click({630, 348});
    check(f.game.permanentBalance(false) == 100, "shop spends prestige points");
    f.click({820, 348});
    check(f.game.permanentBalance(true) == 1, "perks require confirmation");
    f.paint("permanent-upgrades");
    f.click({820, 348});
    check(f.game.permanentBalance(true) == 0, "confirm spends one perk");
    f.click({840, 553});
    check(f.ui.menu() == "skill_tree", "shop opens skill tree");
    f.paint("skill-tree");
    f.open("prestige_shop");
    f.click({840, 583});
    check(f.ui.menu() == "prestige_shop", "no local effects shop");
    f.game.state["devmode"] = false;
    f.game.recordMiningIncome(3500, 400, 18);
    f.game.recordEnchantPayout("greed", "money", 750);
    f.open("statistics");
    f.click({350, 529});
    f.paint("mining-history");
    f.click({350, 563});
    f.paint("enchant-income");
}

void enchants(Fixture& f) {
    f.fresh();
    f.game.state["tokens"] = 1000000000.0;
    f.open("enchants");
    check(f.ui.capturesInput(), "enchant menu must own input");
    Rect grid = panel(690, 540);
    const auto cards = f.pixels();
    f.renderer.begin(1);
    f.renderer.beginUI();
    const Rect book{grid.x + 28, grid.y + 153, 32, 32};
    f.renderer.item(book, item("enchant_book"), 0, hexColor(f.context.settings["glint"].asString()));
    const auto inventoryBook = f.readPixels();
    for (int y = 11; y < 18; ++y)
        for (int x = 11; x < 20; ++x) {
            const int offset = ((799 - int(book.y) - y) * 1280 + int(book.x) + x) * 4;
            check(std::equal(cards.begin() + offset, cards.begin() + offset + 3, inventoryBook.begin() + offset),
                  "enchant menu and inventory books must share their cover and glint");
        }
    f.click({grid.x + 60, grid.y + 168});
    check(f.ui.menu() == "enchant_detail", "enchant card opens its detail");
    Rect detail = panel(470, 322);
    const float x = detail.x + 24, width = detail.w - 48;
    const float buttonWidth = (width - 5 * 7) / 6;
    f.click({x + 4 * (buttonWidth + 7) + buttonWidth / 2, detail.y + 197});
    double before = f.game.state["tokens"].asDouble();
    double expected = f.game.enchantCost("efficiency", 11);
    f.click({640, detail.y + 278});
    check(f.game.state["enchants"]["efficiency"].asInt() == 11, "plus-ten then buy purchases eleven levels");
    check(f.game.state["tokens"].asDouble() == before - expected, "purchase charges the displayed amount");

    f.click({640, detail.y + 278});
    check(f.game.enchantLevel("efficiency") == 12, "purchase resets the amount to one");
    f.click({x + width - 65, detail.y + 152});
    f.click({detail.x + detail.w - 50, detail.y + 26});
    check(f.ui.menu() == "enchants", "back returns to the enchant list");
    f.click({grid.x + 280, grid.y + 168});
    f.click({640, detail.y + 278});
    check(f.game.enchantLevel("speed") == 1, "switching enchants drops the previous maximum");
    f.game.state["enchants"]["speed"] = 10;
    f.paint();
    f.click({640, detail.y + 278});
    check(f.ui.menu() == "enchant_detail" && f.game.enchantLevel("speed") == 10,
          "maxed speed has no prestige action");
    f.key(SDLK_ESCAPE);
    f.click({grid.x + 60, grid.y + 168});
    f.click({640, detail.y + 152});
    f.key(SDLK_a, KMOD_CTRL);
    f.text("0");
    f.paint();
    f.click({640, detail.y + 278});
    check(f.game.enchantLevel("efficiency") == 12, "zero cannot trigger a max purchase");
    f.click({640, detail.y + 152});
    f.key(SDLK_a, KMOD_CTRL);
    f.text("3");
    f.paint();
    f.click({640, detail.y + 278});
    check(f.game.enchantLevel("efficiency") == 15, "typed amount buys exactly the displayed count");
    f.game.state["tokens"] = f.game.enchantCost("efficiency", 7);
    f.paint();
    f.click({x + width - 65, detail.y + 152});
    f.paint("enchant-detail");
    f.click({640, detail.y + 278});
    check(f.game.enchantLevel("efficiency") == 22, "max selects only affordable levels");
    check(f.game.state["tokens"].asDouble() == 0, "max purchase cannot overdraw tokens");

    f.open("enchants");
    f.click({grid.x + 60, grid.y + 168});
    check(f.ui.menu() == "enchant_detail", "owned enchants open even without upgrade funds");
    f.click({x + width - 80, detail.y + 105});
    check(f.game.activeEnchantLevel("efficiency") == 0 && f.game.enchantLevel("efficiency") == 22,
          "turning off an enchant keeps its levels");
    f.click({x + width - 80, detail.y + 105});
    check(f.game.activeEnchantLevel("efficiency") == 22, "turning on restores the effect");
    f.game.state["enchants"]["efficiency"] = 100;
    f.paint();
    f.click({640, detail.y + 278});
    check(f.ui.menu() == "enchant_detail" && f.game.enchantLevel("efficiency") == 100,
          "maxed efficiency has no prestige action");
    const Point maxToggle{640, panel(420, 150).y + 105};
    f.click(maxToggle);
    check(f.game.activeEnchantLevel("efficiency") == 0, "compact maxed enchant can turn off");
    f.click(maxToggle);
    check(f.game.activeEnchantLevel("efficiency") == 100, "compact maxed enchant can turn back on");
    const Point greedCard{grid.x + 60, grid.y + 168 + 2 * 64};
    const int cap = f.game.data.enchants["defs"]["greed"]["max"].asInt();
    for (int level : {cap, cap + 1}) {
        f.game.state["enchants"]["greed"] = level;
        f.open("enchants");
        const auto capped = f.game.snapshot();
        f.click(greedCard);
        check(f.ui.menu() == "enchant_detail", "maxed enchants still have a toggle");
        f.click({640, panel(420, 258).y + 215});
        check(f.ui.menu() == "confirm" && f.game.snapshot() == capped, "prestige requires confirmation");
        f.click({760, panel(530, 330).y + 264});
        check(f.ui.menu() == "enchant_detail" && f.game.snapshot() == capped, "cancel keeps levels");
        f.open("enchants");
    }
    f.game.state["enchant_prestige"]["greed"] = Game::MaxEnchantPrestige;
    f.game.state["enchants"]["greed"] = f.game.enchantCap("greed");
    f.click(greedCard);
    f.click(maxToggle);
    check(f.game.activeEnchantLevel("greed") == 0, "final prestige shows the compact toggle");
    f.click(maxToggle);
    f.open("enchants");
    f.game.state["enchant_prestige"]["greed"] = 0;
    f.game.state["enchants"]["greed"] = cap - 1;
    f.game.state["tokens"] = f.game.enchantCost("greed", 1);
    f.paint();
    f.click(greedCard);
    check(f.ui.menu() == "enchant_detail", "enchant cards stay available until the last level");
    f.click({640, panel(470, 352).y + 278});
    check(f.game.state["enchants"]["greed"].asInt() == cap && f.game.state["tokens"].asDouble() == 0,
          "last remaining level can be purchased");
    f.click({640, panel(420, 258).y + 215});
    f.click({520, panel(530, 330).y + 264});
    check(f.ui.menu() == "enchant_detail" && f.game.enchantPrestige("greed") == 1 &&
              f.game.enchantLevel("greed") == 0, "confirmed prestige resets the selected enchant");
    f.open("enchants");
    f.game.state["tokens"] = 1000000000.0;
    f.paint();
    const float tabWidth = (grid.w - 56) / 3;
    f.click({grid.x + 20 + 2 * (tabWidth + 8) + tabWidth / 2, grid.y + 74});
    f.game.state["rubies"] = f.game.enchantCost("veinminer");
    f.paint();
    auto beforeLocked = f.game.snapshot();
    f.click({grid.x + 60, grid.y + 168});
    check(f.ui.menu() == "enchants" && f.game.snapshot() == beforeLocked,
          "level-locked enchants ignore clicks");
    f.paint("enchant-grid");
    f.game.state["pick_level"] = 5000;
    f.paint();
    f.click({grid.x + 60, grid.y + 168});
    check(f.ui.menu() == "enchant_detail", "meeting the level requirement enables the card");
}

void checkPartHead(const Data& data) {
    const auto head = loadImage(data.root / "textures/prisontest_pick_part_head.png");
    check(head.width == 16 && head.height == 16, "pickaxe head uses the item pixel grid");
    auto visible = [&](int x, int y) { return head.pixels[4 * (y * head.width + x) + 3] != 0; };
    for (int y = 0; y < head.height; ++y)
        for (int x = 0; x < head.width / 2; ++x)
            check(visible(x, y) == visible(head.width - 1 - x, y), "pickaxe head tips must be mirrored");
    check(visible(7, 4) && visible(0, 10) && !visible(7, 10), "head arches upward over the binding");
}

void inventory(Fixture& f) {
    f.fresh();
    std::vector<ActionSound> cues;
    f.context.playSound = [&](ActionSound cue) { cues.push_back(cue); };
    Value crystal = item("crystal");
    crystal["tier"] = 1;
    f.game.state["inventory_slots"][1] = crystal;
    f.game.state["pick_level"] = 25;
    f.open("inventory");
    f.click(inventorySlot(1, 400), SDL_BUTTON_RIGHT);
    const Value identified = f.game.state["inventory_slots"][1];
    check(identified.get("identified", false).asBool(), "right-click identifies crystal immediately");
    check(identified.get("count", 0).asInt() == 1, "identifying preserves stack count");

    f.game.state["cleaner_settings"]["enabled"] = true;
    f.game.state["cleaner_settings"]["rules"][0]["pattern"] = "prisontest:*";
    f.game.state["cleaner_settings"]["rules"][0]["action"] = "void";
    f.open("crystals");
    Rect crystals = panel(690, 540);
    Point equipped{640 - 24 + 22, crystals.y + 96 + 22};
    f.drag(inventorySlot(1, 540), equipped);
    check(f.game.state["inventory_slots"][1].isNull(), "drag removes original inventory item immediately");
    check(f.game.state["equipped_crystals"][0] == identified, "drag preserves equipped metadata");
    f.click(equipped, SDL_BUTTON_RIGHT);
    check(f.game.state["equipped_crystals"][0].isNull(), "right-click removes equipment immediately");
    check(f.game.state["inventory_slots"][1] == identified, "manual return bypasses automatic filter");
    f.paint("crystals");
    check(cues == std::vector<ActionSound>{ActionSound::Identify, ActionSound::Equip},
          "identify and apply each play once, removal stays silent");
    f.context.playSound = [](ActionSound) {};

    Value part = item("pick_part");
    part["identified"] = true;
    part["tier"] = 1;
    part["slot"] = "head";
    part["boost_type"] = "sell";
    part["boost"] = .034;
    part["uid"] = "ui-test-head";
    f.game.state["inventory_slots"][2] = part;
    f.open("parts");
    f.click(inventorySlot(2, 500), SDL_BUTTON_RIGHT);
    check(f.game.state["equipped_parts"]["head"] == part, "part right-click equips correct slot and tier");
    check(f.game.state["inventory_slots"][2].isNull(), "equipped part removed from original slot");
    checkPartHead(f.game.data);
    for (const auto* slot : {"binding", "rod"}) {
        part["slot"] = slot;
        part["uid"] = std::string("ui-test-") + slot;
        f.game.state["inventory_slots"][2] = part;
        f.click(inventorySlot(2, 500), SDL_BUTTON_RIGHT);
        check(f.game.state["equipped_parts"][slot] == part, "each part equips in its own slot");
    }
    f.paint("parts");

    Value pet = item("pet");
    pet["uid"] = "ui-test-pet";
    pet["tier_id"] = "common";
    pet["mood"] = "Happy";
    pet["pet_type"] = "Sheep";
    pet["level"] = 1;
    pet["exp"] = 0;
    pet["boost_type"] = "exp";
    pet["base_boost_pct"] = 5;
    f.game.state["pet_data"]["active_pet"] = pet;
    f.open("pets");
    Rect pets = panel(690, 590);
    f.click({pets.x + 48, pets.y + 114}, SDL_BUTTON_RIGHT);
    check(f.game.state["pet_data"]["active_pet"].isNull(), "pet right-click clears equipped slot");
    check(f.game.state["inventory_slots"][2] == pet, "pet returns without disappearing under filter");
    f.paint("pets");

    f.open("inventory");
    f.motion({490, 757});
    f.paint("inventory-over-hotbar");
    f.key(SDLK_ESCAPE);
    check(f.ui.menu().empty() && !f.ui.capturesInput(), "escape closes equipment menu to gameplay");
}

void binAndDaily(Fixture& f) {
    f.fresh();
    f.game.state["inventory_slots"][1] = item("pet");
    f.game.state["inventory_slots"][2] = item("robot_fuel");
    f.open("bin");
    const auto before = f.game.snapshot();
    const auto box = panel(690, 445), confirm = panel(530, 440);
    f.click({box.x + 76, box.y + 167});
    f.paint("bin-selected");
    f.click({box.x + box.w - 96, box.y + 167});
    check(f.ui.menu() == "confirm" && f.game.snapshot() == before,
          "select all previews mixed bin items without consuming them");
    f.paint("bin-confirm");
    f.click({confirm.x + confirm.w - 100, confirm.y + confirm.h - 66});
    check(f.ui.menu() == "bin" && f.game.snapshot() == before, "cancel preserves the selected items");
    f.click({box.x + box.w - 96, box.y + 167});
    f.click({confirm.x + 100, confirm.y + confirm.h - 66});
    check(f.ui.menu() == "bin" && f.game.state["inventory_slots"][1].isNull() &&
              f.game.state["inventory_slots"][2].isNull() &&
              f.game.state["inventory_slots"][0]["id"] == "pickaxe",
          "confirmed bin removes selected items and keeps the pickaxe");
    f.paint("bin-items");
    f.open("rewards");
    f.paint("daily-reward");
    const auto rewards = panel(470, 280);
    f.click({rewards.x + 90, rewards.y + 190});
    check(f.game.statistic("daily_rewards_claimed") == 1 && f.action("save"),
          "daily claim button awards the reward and requests an immediate save");
    f.click({rewards.x + 90, rewards.y + 190});
    check(f.game.statistic("daily_rewards_claimed") == 1, "claimed daily button cannot pay twice");
}

void navigation(Fixture& f) {
    f.fresh();
    f.open("pick");
    f.game.state["pick_xp"] = 90;
    f.game.state["total_prestige"] = 25;
    f.paint("pickaxe-menu");
    const auto pick = panel(490, 530);
    const auto more = panel(600, 570);
    auto back = [&](Rect box, const std::string& expected) {
        f.click({box.x + box.w - 50, box.y + 26});
        check(f.ui.menu() == expected, "back should follow the menu path");
    };
    f.click({pick.x + 120, pick.y + 171});
    check(f.ui.menu() == "enchants", "pickaxe opens enchants");
    back(panel(690, 540), "pick");
    f.click({pick.x + 360, pick.y + 171});
    check(f.ui.menu() == "crystals", "pickaxe opens crystals");
    back(panel(690, 540), "pick");
    f.click({pick.x + 120, pick.y + 217});
    check(f.ui.menu() == "parts", "pickaxe opens parts");
    f.paint("parts-back");
    back(panel(690, 500), "pick");
    f.click({pick.x + 360, pick.y + 217});
    check(f.ui.menu() == "more", "pickaxe opens more");
    f.click({more.x + 465, more.y + 214});
    check(f.ui.menu() == "pointshop", "more opens point shop");
    const auto shop = panel(690, 560);
    f.click({shop.x + 540, shop.y + 68});
    check(f.ui.menu() == "pointshop", "no local cosmetic purchases");
    const Point buy{shop.x + shop.w - 105, shop.y + 111};
    const int price = f.game.pointShopProducts()[0]["price"].asInt();
    f.game.state["points"] = price - 1;
    f.paint("point-shop-back");
    auto messages = f.context.messages.size();
    f.click(buy);
    check(f.context.messages.size() == messages && f.game.state["points"].asInt() == price - 1,
          "unaffordable Point Shop items ignore clicks");
    f.game.state["points"] = price;
    f.paint();
    f.click(buy);
    check(f.game.state["points"].asDouble() == 0, "exact balance enables a purchase");
    messages = f.context.messages.size();
    f.click(buy);
    check(f.context.messages.size() == messages, "spending points disables the item again");
    back(panel(690, 560), "more");
    f.click({more.x + 345, more.y + more.h - 57});
    check(f.ui.menu() == "settings", "more opens settings");
    f.click({880, panel(690, 555).y + 80});
    check(f.ui.menu() == "settings", "switching tabs stays inside settings");
    back(panel(690, 555), "more");
    back(more, "pick");
    back(pick, "");
    f.open("inventory");
    const auto inventory = panel(490, 400);
    f.click({inventory.x + 380, inventory.y + 147});
    back(more, "inventory");
    f.key(SDLK_ESCAPE);
    check(!f.ui.capturesInput(), "root inventory closes to gameplay");
}

void milestones(Fixture& f) {
    f.fresh();
    f.game.state["blocks_mined"] = 61250;
    f.game.state["total_prestige"] = 1;
    f.open("more");
    f.paint("mine-menu");
    const auto menu = panel(600, 570);
    f.click({menu.x + 120, menu.y + 72});
    check(f.ui.menu() == "milestones", "open milestone track from mine menu");
    f.paint("milestones");
    const auto box = panel(730, 570);
    const auto mining = f.pixels();
    f.click({box.x + 80, box.y + 428});
    check(f.pixels() != mining && f.game.statistic("points_earned") == 0,
          "automatic bonuses have their own view without claiming milestones");
    f.paint("automatic-bonuses");
    f.click({box.x + 80, box.y + 160});
    f.paint("prestige-milestones");
    f.click({box.x + box.w - 140, box.y + 70});
    check(f.action("save") && f.game.statistic("points_earned") == 14,
          "claim all tracks and save");
    f.click({box.x + box.w - 140, box.y + 70});
    check(f.game.statistic("points_earned") == 14, "claim button cannot pay twice");
    f.key(SDLK_ESCAPE);
    check(f.ui.menu() == "more", "escape returns to mine menu");
    f.click({menu.x + 455, menu.y + 166});
    check(f.ui.menu() == "statistics", "statistics stays accessible");
    f.click({box.x + box.w - 160, box.y + 25});
    check(f.ui.menu() == "milestones", "statistics links to milestones");
    f.click({box.x + box.w - 50, box.y + 25});
    check(f.ui.menu() == "statistics", "back returns to statistics");
    f.key(SDLK_ESCAPE);
    check(f.ui.menu() == "more", "statistics keeps its original return page");
}

void combineCrystals(Fixture& f) {
    f.fresh();
    auto crystals = item("crystal");
    crystals["tier"] = 1;
    crystals["count"] = 16;
    auto dust = item("crystal_dust");
    dust["tier"] = 3;
    dust["count"] = 3;
    f.game.state["inventory_slots"][1] = crystals;
    f.game.state["inventory_slots"][2] = item("pick_part");
    f.game.state["inventory_slots"][3] = dust;
    f.game.state["equipped_crystals"][0] = crystals;
    const auto before = f.game.snapshot();
    f.ui.apply(f.game.command("/combinecrystals"));
    f.motion({15, 400});
    f.paint("combine-crystals-empty");
    const auto idle = f.pixels();
    f.motion(inventorySlot(2, 445));
    check(idle == f.pixels(), "ineligible parts do not light up as combine targets");
    f.motion(inventorySlot(1, 445));
    check(idle != f.pixels(), "eligible crystals respond to hover");
    check(f.ui.menu() == "combinecrystals", "combine command opens its selection screen");
    const auto box = panel(690, 445), confirm = panel(690, 460);
    const Point selectAll{box.x + 76, box.y + 167};
    const Point review{box.x + box.w - 96, box.y + 167};
    const Point accept{confirm.x + 100, confirm.y + confirm.h - 66};
    const Point cancel{confirm.x + confirm.w - 100, confirm.y + confirm.h - 66};
    std::vector<ActionSound> cues;
    f.context.playSound = [&](ActionSound cue) { cues.push_back(cue); };
    f.click(review);
    check(cues.empty(), "disabled buttons stay silent");
    check(f.ui.menu() == "combinecrystals", "combine stays disabled without a valid selection");
    f.click(inventorySlot(1, 445));
    f.click(inventorySlot(3, 445), SDL_BUTTON_RIGHT);
    f.click(inventorySlot(0, 445));
    f.click(inventorySlot(2, 445));
    f.motion({15, 400});
    f.paint("combine-crystals-selected");
    f.click(review);
    check(f.ui.menu() == "confirm" && f.game.snapshot() == before,
          "either mouse button selects crystals or dust while pickaxes and parts are ignored");
    f.motion({15, 400});
    f.paint("combine-crystals-confirm");
    f.click({confirm.x + 48, confirm.y + 205}, SDL_BUTTON_RIGHT);
    check(f.game.snapshot() == before, "result previews cannot be used or moved into inventory");
    SDL_SetWindowSize(f.window_.get(), 640, 480);
    f.paint("combine-crystals-small-confirm");
    f.click({526, 398});
    check(f.ui.menu() == "combinecrystals" && f.game.snapshot() == before,
          "confirmation remains usable at the minimum window size");
    f.motion({5, 5});
    f.paint("combine-crystals-small");
    f.click({530, 185});
    check(f.ui.menu() == "confirm", "selection remains usable at the minimum window size");
    SDL_SetWindowSize(f.window_.get(), 1280, 800);
    f.paint();
    cues.clear();
    f.click(cancel);
    check(cues == std::vector<ActionSound>{ActionSound::Button}, "cancel only plays a click");
    check(f.ui.menu() == "combinecrystals" && f.game.snapshot() == before,
          "cancel returns to the selection without consuming anything");
    f.click(review);
    check(f.ui.menu() == "confirm", "cancel preserves the selection for review");
    f.game.state["inventory_slots"][1]["count"] = 15;
    const auto changed = f.game.snapshot();
    f.click(accept);
    check(f.ui.menu() == "confirm" && f.game.snapshot() == changed,
          "confirmation rejects a stack that changed after the preview");
    f.click(cancel);
    f.game.state["inventory_slots"][1] = crystals;
    f.click(selectAll);
    f.click({box.x + 185, box.y + 167});
    f.click(review);
    check(f.ui.menu() == "combinecrystals" && f.game.snapshot() == before,
          "clear selection disables combining without altering items");
    f.click(selectAll);
    f.click(review);
    cues.clear();
    f.click(accept);
    check(cues == std::vector<ActionSound>{ActionSound::Button, ActionSound::Craft},
          "combining plays one click and one craft sound");
    f.context.playSound = [](ActionSound) {};
    check(f.ui.menu() == "combinecrystals" && f.game.state["inventory_slots"][1]["tier"] == 4 &&
              f.game.state["inventory_slots"][1]["count"] == 1 &&
              f.game.state["inventory_slots"][3].isNull() &&
              f.game.state["inventory_slots"][2] == before["inventory_slots"][2] &&
              f.game.state["equipped_crystals"] == before["equipped_crystals"] && f.action("save"),
          "confirmed selection combines to the highest tier and requests a save");
    f.click(selectAll);
    f.key(SDLK_ESCAPE);
    check(f.ui.menu().empty() && f.game.state["inventory_slots"][1]["tier"] == 4,
          "closing the selection leaves unconsumed crystals in inventory");
    f.open("crystals");
    const auto equipped = panel(690, 540);
    f.click({640 - 100, equipped.y + 264});
    check(f.ui.menu() == "combinecrystals", "equipped crystals screen links to the combiner");

    f.fresh();
    f.game.state["inventory_slots"][1] = item("pet");
    f.open("pet_food");
    f.click(selectAll);
    f.click(review);
    check(f.ui.menu() == "confirm", "shared selection still previews pet food conversion");
    const auto petConfirm = panel(530, 440);
    f.click({petConfirm.x + 100, petConfirm.y + petConfirm.h - 66});
    check(f.ui.menu() == "pet_food" && f.game.state["inventory_slots"][1]["id"] == "pet_food",
          "shared selection still confirms and returns to pet food");
}

void filtersAndCurrencies(Fixture& f) {
    f.fresh();
    f.game.state["rubies"] = 13000000000.;
    f.open("robots");
    f.paint("robot-balances");
    auto robot = item("robot");
    robot["level"] = 1;
    robot["boost_type"] = "money";
    robot["fuel"] = 50;
    f.game.state["robot_slots"][0] = robot;
    f.paint();
    f.click({760, 242});
    check(f.ui.menu() == "robots" && f.game.state["robot_slots"][0]["level"].asInt() == 2,
          "robot upgrade applies immediately");
    f.click({836, 242});
    check(f.game.state["robot_slots"][0]["level"].asInt() == 12, "robot ten-level purchase");
    f.game.state["rubies"] = 1e15;
    f.game.state["sapphires"] = 1e15;
    f.paint();
    f.click({912, 242});
    check(f.game.state["robot_slots"][0]["level"].asInt() == 4000, "max buys beyond 100 up to cap");
    f.fresh();

    Value crystal = item("crystal");
    crystal["tier"] = 2;
    f.game.state["inventory_slots"][1] = crystal;
    f.game.state["selected_hotbar_index"] = 1;
    f.open("filter");
    const auto box = panel(690, 550);
    const float x = box.x + 22, y = box.y + 60, width = box.w - 44;
    f.click({x + width - 58, y + 117});
    check(f.game.state["cleaner_settings"]["rules"][0]["action"] == "void",
          "add held defaults to void without changing the held stack");
    check(f.game.state["inventory_slots"][1] == crystal, "adding a void rule does not destroy inventory");
    f.paint("filter-off");
    f.click({x + 90, y + 17});
    check(f.game.state["cleaner_settings"]["enabled"].asBool(), "filter has one on switch");
    check(f.game.giveItem(crystal, true) && f.game.state["inventory_slots"][1] == crystal,
          "on switch enables the listed void action");
    f.paint("filter-void");
    f.click({x + 90, y + 17});
    check(!f.game.state["cleaner_settings"]["enabled"].asBool() && f.game.giveItem(crystal, true) &&
              f.game.state["inventory_slots"][1]["count"] == 2,
          "off switch keeps matching drops");
}

void storage(Fixture& f) {
    const char* sizes[] = {"small", "medium", "large", "vault"};
    const int counts[] = {18, 27, 54, prison::VaultPageSize};
    for (int i = 0; i < 4; ++i) {
        f.fresh();
        bool vault = i == 3;
        if (!vault)
            check(f.game.command(std::string("/givepouch ") + sizes[i]).ok, "create pouch fixture");
        Value crystal = item("crystal");
        crystal["tier"] = 4;
        crystal["identified"] = true;
        crystal["boost_type"] = "token";
        crystal["boost"] = .12;
        crystal["uid"] = "stored-crystal";
        f.game.state["inventory_slots"][10] = crystal;
        f.game.state["cleaner_settings"]["enabled"] = true;
        f.game.state["cleaner_settings"]["rules"][0]["pattern"] = "prisontest:crystal";
        f.game.state["cleaner_settings"]["rules"][0]["action"] = "void";
        f.open(vault ? "vault" : "pouch:1");
        float controls = vault ? 82 : 0;
        float height = ((counts[i] + 8) / 9) * 43 + 299 + controls;
        Rect box = panel(435, height);
        Point lastSlot{box.x + 24 + 8 * 43 + 20, box.y + 57 + controls + (counts[i] / 9 - 1) * 43 + 20};
        f.drag(inventorySlot(10, height), lastSlot);
        Value stored = vault ? f.game.state["vault_slots"] : f.game.state["inventory_slots"][1]["items"];
        check(stored[counts[i] - 1] == crystal, "last storage slot accepts drag and preserves metadata");
        check(f.game.state["inventory_slots"][10].isNull(), "storage drag removes the inventory copy");
        f.motion({15, 400});
        f.paint(std::string("storage-") + sizes[i]);
        f.drag(lastSlot, inventorySlot(10, height));
        stored = vault ? f.game.state["vault_slots"] : f.game.state["inventory_slots"][1]["items"];
        check(stored[counts[i] - 1].isNull(), "storage withdrawal clears its old slot");
        check(f.game.state["inventory_slots"][10] == crystal, "manual storage return bypasses filter");
        f.key(SDLK_ESCAPE);
        check(f.ui.menu().empty(), "escape closes storage directly to gameplay");
    }
}

void focusLoss(Fixture& f) {
    f.fresh();
    SDL_Event event{};
    event.type = SDL_WINDOWEVENT;
    event.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    f.ui.event(event);
    check(f.ui.paused() && f.ui.menu() == "pause", "switching windows pauses gameplay");
    event.window.event = SDL_WINDOWEVENT_FOCUS_GAINED;
    f.ui.event(event);
    check(f.ui.paused(), "refocusing waits for the player to resume");
    f.key(SDLK_ESCAPE);
    check(!f.ui.capturesInput(), "escape resumes after focus loss");

    event.window.event = SDL_WINDOWEVENT_MINIMIZED;
    f.ui.event(event);
    check(f.ui.paused(), "minimizing pauses gameplay");
    check(!f.ui.allowsMovement(), "solo pause blocks movement");
    f.context.online = true;
    check(!f.ui.paused() && f.ui.allowsMovement() && f.ui.capturesInput(), "online pause keeps movement only");
    f.open("chat");
    check(!f.ui.allowsMovement(), "typing cannot move the player");
    f.context.online = false;
    WalkCycle walk;
    float low = 0, high = 0;
    for (int frame = 0; frame < 120; ++frame) {
        float stride = walk.advance({.1f, 0, 0}, 1.f / 60);
        low = std::min(low, stride);
        high = std::max(high, stride);
    }
    check(low < -.9f && high > .9f, "walking alternates legs with travel");
    check(walk.advance({10, 0, 0}, .1f) == 0, "teleports reset walking");
    f.open("inventory");
    event.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    f.ui.event(event);
    check(f.ui.menu() == "inventory", "focus loss preserves open menus");
    f.context.playing = false;
    f.open("title");
    f.ui.event(event);
    check(f.ui.menu() == "title", "focus loss outside a world leaves the title open");
}

void settings(Fixture& f) {
    f.fresh();
    f.key(SDLK_ESCAPE);
    check(f.ui.paused(), "escape pauses the rampage timer");
    const auto pause = panel(370, 400);
    f.click({640, pause.y + 132});
    check(f.ui.paused() && f.ui.menu() == "settings", "settings from pause keeps the timer frozen");
    f.key(SDLK_ESCAPE);
    f.key(SDLK_ESCAPE);
    check(!f.ui.paused(), "returning to play resumes rampage");
    f.open("settings");
    Rect box = panel(690, 555);
    const float x = box.x + 22, y = box.y + 62, half = (box.w - 56) / 2;
    const float toggle = box.x + box.w - 70;
    f.paint("settings-gameplay");
    f.click({toggle, y + 330});
    check(f.game.state["message_settings"]["visual_enchants"] == true && f.action("save"),
          "block removal saves with this world");
    f.click({toggle, y + 330});
    check(f.game.state["message_settings"]["visual_enchants"] == false, "block removal turns off");
    f.click({toggle, y + 124});
    check(f.game.state["settings"]["auto_rankup"] == true &&
              f.game.state["settings"]["auto_prestige"] == false && f.action("save"),
          "auto rank up saves independently");
    f.click({toggle, y + 228});
    check(f.game.state["settings"]["auto_prestige"] == true && f.action("save"),
          "auto prestige saves per world");
    f.paint("auto-progression");
    f.click({toggle, y + 124});
    f.click({toggle, y + 228});
    check(f.game.state["settings"]["auto_rankup"] == false &&
              f.game.state["settings"]["auto_prestige"] == false, "both switches turn off");
    f.click({x + 195, y + 16});
    f.context.actions.clear();
    f.game.state["inventory_slots"][1] = item("crystal");
    f.game.state["inventory_slots"][1]["count"] = 4;
    f.click({toggle, y + 124});
    check(f.action("save") && f.game.state["settings"]["auto_combine_multipliers"] == true &&
              f.game.state["inventory_slots"][1]["count"] == 4, "multiplier switch is independent");
    f.context.actions.clear();
    f.click({toggle, y + 228});
    check(f.action("save") && f.game.state["settings"]["auto_combine_crystals"] == true &&
              f.game.state["inventory_slots"][1]["tier"] == 2, "crystal switch combines existing items");
    f.paint("settings-auto-combine");
    f.click({toggle, y + 124});
    f.click({toggle, y + 228});
    check(f.game.state["settings"]["auto_combine_multipliers"] == false &&
              f.game.state["settings"]["auto_combine_crystals"] == false, "auto combine switches turn off");
    f.click({x + 580, y + 16});
    f.paint("settings-controls");
    f.click({x + 80, y + 175});
    f.key(SDLK_ESCAPE);
    check(f.ui.menu() == "settings", "cancel key binding without leaving controls");
    f.click({x + 450, y + 16});
    f.click({x + 80, y + 140});
    check(f.context.settings["master_volume"].asDouble() == 0 && f.action("settings"), "mute saves");
    f.click({x + 500, y + 140});
    check(f.context.settings["master_volume"] == defaultSettings()["master_volume"], "restore volume");
    f.paint("settings-sound");
    f.click({x + 325, y + 16});
    f.paint("settings-display");
    f.click({x + 570, y + 416});
    check(f.game.state["quarry_style"]["season"] == "christmas" && f.action("quarry_style") &&
              f.action("save"), "display applies and saves Christmas decorations");
    f.paint("seasonal-display");
    f.click({x + 420, y + 416});
    check(f.game.state["quarry_style"]["season"] == "halloween", "display selects Halloween");
    f.click({x + 260, y + 416});
    check(f.game.state["quarry_style"]["season"] == "off", "display clears the seasonal overlay");
    check(f.context.settings["vsync"].asBool(), "vsync is enabled by default");
    f.click({x + 500, y + 154});
    check(!f.context.settings["vsync"].asBool() && f.action("settings"), "display exposes vsync");
    check(!f.context.settings["show_crystal_tiers"].asBool(), "crystal tier labels default to off");
    f.click({x + 500, y + 328});
    check(f.context.settings["show_crystal_tiers"].asBool() && f.action("settings"),
          "crystal tier toggle requests persistence");
    const auto settingsFile = std::filesystem::temp_directory_path() /
                              ("prisontest-ui-settings-" + std::to_string(SDL_GetPerformanceCounter()) + ".json");
    saveSettings(settingsFile, f.context.settings);
    f.context.settings = loadSettings(settingsFile);
    std::filesystem::remove(settingsFile);
    check(f.context.settings["show_crystal_tiers"].asBool(), "crystal tier setting survives a reload");
    f.click({x + 500, y + 328});
    check(!f.context.settings["show_crystal_tiers"].asBool(), "crystal tier toggle can be turned off");
    f.click({x + half / 2, y + 460});
    check(f.ui.menu() == "itemviewer", "settings item viewer button opens dedicated page");
    Rect viewer = panel(690, 270);
    viewer.y = 16;
    f.click({viewer.x + 22 + (viewer.w - 44) * .8f, viewer.y + 62 + 69});
    check(f.context.settings["held_item_scale"].asDouble() > 1.5, "held item scale slider updates setting");
    check(f.action("settings"), "slider change requests persistence");
    f.click({viewer.x + viewer.w - 49, viewer.y + 26});
    check(f.ui.menu() == "settings", "item viewer back returns to settings");
    f.key(SDLK_ESCAPE);
    check(!f.ui.capturesInput(), "settings escape closes directly to gameplay");

    f.key(SDLK_RSHIFT);
    check(f.ui.menu() == "hud" && f.ui.capturesInput(), "right shift opens hud editor and gates gameplay");
    f.paint("hud-editor");
    f.drag({522, 710}, {394, 680});
    const auto chatScale = f.context.settings["hud"]["chat"]["scale"].asDouble();
    check(chatScale > .73 && chatScale < .77, "corner drag shrinks chat proportionally");
    f.drag({1170, 710}, {1121, 710});
    check(f.context.settings["hud"]["inventory"]["scale"].asDouble() > 1.4,
          "dragging the left edge enlarges inventory");
    check(f.context.settings["hud"]["chat"]["scale"].asDouble() == chatScale,
          "resizing inventory preserves chat size");
    f.drag({640, 40}, {410, 230});
    const Value moved = f.context.settings["hud"]["bossbar"];
    check(moved["y"].asDouble() > .2 && f.action("settings"), "boss preview can be dragged without a fight");
    saveSettings(settingsFile, f.context.settings);
    f.context.settings = loadSettings(settingsFile);
    std::filesystem::remove(settingsFile);
    check(f.context.settings["hud"]["chat"]["scale"].asDouble() == chatScale, "hud scale survives reload");
    check(f.context.settings["hud"]["bossbar"] == moved, "boss bar position survives a reload");
    const Value hudBefore = f.context.settings["hud"];
    f.drag({640, 400}, {690, 440});
    check(f.context.settings["hud"] == hudBefore, "crosshair cannot be moved");
    f.drag({600, 760}, {560, 705});
    check(f.context.settings["hud"]["hotbar"].isObject(), "hotbar can be dragged");
    f.key(SDLK_RSHIFT);
    check(f.ui.menu().empty(), "right shift closes hud editor");
    f.context.resetting = true;
    f.paint("refilling");
    f.context.resetting = false;
    f.key(SDLK_F8);
    check(f.ui.menu() == "hud", "documented F8 shortcut opens hud editor");
    f.click({1114, 22});
    check(f.context.settings["hud"]["bossbar"].isNull(), "reset restores default boss position");
    f.key(SDLK_F8);
    check(f.ui.menu().empty(), "F8 also closes hud editor");

    f.open("theme");
    const Value original = f.context.settings["background"];
    f.click({x + 190, y + 18});
    f.key(SDLK_a, KMOD_CTRL);
    f.text("\\000000");
    f.click({640, y + 243});
    check(f.context.settings["background"] == original, "invalid pasted color leaves theme unchanged");
    check(!f.context.messages.empty(), "invalid color provides feedback without crashing");
    f.click({x + 190, y + 18});
    f.key(SDLK_a, KMOD_CTRL);
    f.text("#102030");
    f.click({640, y + 243});
    check(f.context.settings["background"] == "#102030", "valid pasted theme color applies");
    f.paint("theme");
    check(!f.renderer.retro(), "current theme is the default");
    const auto width = f.renderer.textWidth("Prison Tool", 15);
    f.click({640, y + 295});
    saveSettings(settingsFile, f.context.settings);
    f.context.settings = loadSettings(settingsFile);
    std::filesystem::remove(settingsFile);
    f.paint("retro-theme");
    check(f.renderer.retro() && f.renderer.textWidth("Prison Tool", 15) != width,
          "retro switches to the original font");
    f.open("title");
    f.paint("retro-title");
    f.open("theme");
    f.click({640, y + 295});
    f.paint();
    check(!f.renderer.retro() && f.renderer.textWidth("Prison Tool", 15) == width,
          "switching back restores the current font");
}

void chatAndWorlds(Fixture& f) {
    f.fresh();
    f.key(SDLK_SLASH);
    check(f.ui.menu() == "chat" && f.ui.capturesInput(), "slash opens chat and gates movement");
    f.text("/");
    f.text("pets");
    f.key(SDLK_RETURN);
    check(f.action("command", "/pets"), "chat opener cannot duplicate slash in submitted command");
    check(f.ui.menu().empty(), "submitting chat restores gameplay input");
    f.ui.apply({false, "test error", ""});
    check(f.context.messages.back().customColor && f.context.messages.back().color.r == 1 &&
              std::abs(f.context.messages.back().color.g - .6f) < .001f &&
              std::abs(f.context.messages.back().color.b - .5f) < .001f,
          "command errors preserve source salmon color");
    f.ui.apply({true, "test success", ""});
    check(f.context.messages.back().customColor &&
              std::abs(f.context.messages.back().color.r - .55f) < .001f &&
              f.context.messages.back().color.g == 1,
          "command success preserves source green color");
    f.game.state["rebirth"] = 2;
    f.key(SDLK_t);
    f.text("hello");
    f.key(SDLK_RETURN);
    check(f.context.messages.back().text == "You: hello", "singleplayer chat prefix");
    f.paint("player-chat");
    f.context.say("ordinary message");
    check(!f.context.messages.back().customColor, "ordinary chat follows theme foreground");
    f.ui.apply(f.game.command("/clear"));
    check(f.context.messages.empty(), "clear command empties chat without opening a menu");

    f.context.playing = false;
    f.open("title");
    f.paint("title");
    check(f.ui.capturesInput(), "title owns input");
    f.click({640, 355});
    check(f.ui.menu() == "worlds", "singleplayer title button opens world list");
    Rect worlds = panel(610, 480);
    f.click({worlds.x + 130, worlds.y + worlds.h - 44});
    check(f.ui.menu() == "create", "world list create button opens world form");
    f.click({640, worlds.y + 192});
    check(f.context.settings["new_devmode"].asBool(), "new world form devmode checkbox is interactive");
    f.click({640, worlds.y + worlds.h - 48});
    check(f.action("new", "Your Mine"), "create form queues named world creation");
    f.paint("create-world");

    f.open("worlds");
    f.click({worlds.x + worlds.w - 130, worlds.y + worlds.h - 44});
    check(f.ui.menu() == "import", "world list exposes import form");
    Rect importer = panel(610, 320);
    f.click({640, importer.y + 110});
    f.text("/tmp/world with spaces.json");
    f.key(SDLK_RETURN);
    check(f.action("import", "/tmp/world with spaces.json"), "import preserves the complete file path");
    f.paint("import-world");

    f.context.actions.clear();
    for (const char* id : {"world-1793511885101234", "world-2"}) {
        Value world;
        world["id"] = id;
        world["name"] = "North Quarry";
        world["playtime_seconds"] = f.context.worlds.empty() ? 4280 : 712;
        f.context.worlds.append(world);
    }
    f.open("worlds");
    f.paint("worlds");
    const auto visibleWorlds = f.pixels();
    f.context.worlds[0]["id"] = "different-file";
    check(f.pixels() == visibleWorlds, "internal save IDs stay out of the world list");
    const float right = worlds.x + worlds.w - 34, row = worlds.y + 156;
    f.click({right - 190, row});
    check(f.action("load", "world-2"), "Play selects by ID when names match");
    f.context.actions.clear();
    f.click({right - 116, row});
    check(f.ui.menu() == "rename_world", "rename opens the selected save");
    const auto dialog = panel(520, 270);
    const Point confirm{dialog.x + 374, dialog.y + 226};
    f.click({640, dialog.y + 146});
    f.key(SDLK_a, KMOD_CTRL);
    f.text("   ");
    f.paint();
    f.click(confirm);
    check(f.context.actions.empty(), "empty name is rejected");
    f.click({640, dialog.y + 146});
    f.text("East Quarry");
    f.paint("rename-world");
    f.click(confirm);
    check(f.action("rename_world", "world-2") && f.context.actions.back().newName == "East Quarry",
          "rename queues the selected ID and trimmed name");
    f.context.actions.clear();
    f.open("worlds");
    f.click({right - 35, row});
    check(f.ui.menu() == "delete_world" && f.context.actions.empty(), "delete requires confirmation");
    f.paint("delete-world");
    f.key(SDLK_ESCAPE);
    check(f.ui.menu() == "worlds" && f.context.actions.empty(), "escape cancels deletion");
    f.click({right - 35, row});
    f.click(confirm);
    check(f.action("delete_world", "world-2"), "confirmation targets only the selected save");
    f.context.worlds.clear();
}

void helpMenu(Fixture& f) {
    f.fresh();
    f.ui.apply(f.game.command("/help crystals"));
    f.paint("help-search");
    check(f.ui.menu() == "help" && f.context.messages.empty(), "help opens without chat spam");
    Rect box = panel(730, 570);
    f.click({box.x + 80, box.y + 73});
    auto commands = f.pixels();
    f.click({box.x + 205, box.y + 73});
    check(f.pixels() != commands, "guide articles have their own tab separate from commands");
    f.paint("help-article");
    f.click({box.x + box.w - 50, box.y + 117});
    f.motion({15, 400});
    f.paint("help-topics");
    f.click({box.x + 80, box.y + 73});
    auto category = f.pixels();
    f.click({box.x + 120, box.y + 192});
    check(f.pixels() != category, "selecting ranks and prestige changes the command list");
    f.click({box.x + 220, box.y + 117});
    f.key(SDLK_a, KMOD_CTRL);
    f.text("unmatched_help_text");
    check(f.game.state["_help_search"] == "unmatched_help_text", "help search updates as the user types");
    f.paint("help-empty");
    f.click({box.x + box.w - 50, box.y + 117});
    check(f.game.state["_help_search"] == "", "clear removes the help search");
    f.text("/endmulti");
    f.paint("help-commands");
    check(f.game.state["_help_search"] == "/endmulti", "clear leaves the help search focused");
    f.click({box.x + box.w - 50, box.y + 117});
    f.click({box.x + 205, box.y + 73});
    f.motion({box.x + 130, box.y + 200});
    auto before = f.pixels();
    f.wheel(-4);
    check(f.pixels() != before, "help results scroll independently from the article");
    f.paint("help-guide-scrolled");
    f.key(SDLK_ESCAPE);
    check(f.ui.menu().empty(), "help escape returns directly to gameplay");
}

void feedbackAndMultipliers(Fixture& f) {
    f.fresh();
    f.open("automine");
    Rect autominer = panel(560, 380);
    f.click({640, autominer.y + 247});
    check(f.ui.menu() == "automine" && f.context.messages.back().text == "You need Automine Time.",
          "failed menu actions report to chat and keep the menu open");
    f.paint("autominer-error-chat");
    f.context.messages.clear();
    auto before = f.pixels();
    for (bool success : {false, true}) {
        f.ui.apply({success, "feedback belongs in chat"});
        check(f.context.messages.size() == 1, "menu feedback is delivered once");
        f.context.messages.clear();
        check(f.pixels() == before, "success and failure cannot leave an inline status message");
    }
    f.game.state["autominer_time"] = 3600;
    f.paint();
    f.click({640, autominer.y + 247});
    check(f.ui.menu().empty() && f.action("mine_entry"), "autominer start closes to the mine entrance");
    f.open("automine");
    f.click({640, autominer.y + 247});
    check(f.ui.menu().empty() && !f.game.state["autominer_active"].asBool(), "autominer stop closes to game");

    f.fresh();
    for (const char* key : {"money", "tokens", "blocks_mined"}) {
        before = f.pixels();
        f.game.state[key] = f.game.state[key].asDouble() + 625;
        check(f.pixels() != before, "scoreboard reflects each credited total without advancing time");
    }
    f.fresh();
    check(f.game.command("/givemultiplier 2 1h 4").ok, "create combinable sell multiplier stack");
    f.open("combinemulti");
    f.paint("combine-multipliers");
    Rect box = panel(690, 420);
    f.click({box.x + 490, box.y + 137});
    check(f.ui.menu() == "combinemulti" && f.game.state["inventory_slots"][1]["amount"].asDouble() == 4 &&
              f.game.state["inventory_slots"][1]["duration"].asDouble() == 10800,
          "recipe button combines and refreshes in place");
    auto combined = f.game.state["inventory_slots"];
    f.paint();
    f.click({box.x + 490, box.y + 137});
    check(f.game.state["inventory_slots"] == combined, "incomplete recipe button cannot consume items");
    f.ui.apply(f.game.useItem(1));
    f.open("");
    f.paint("multiplier-countdown");
    f.game.state["parts_prestige"] = 5;
    f.game.state["autominer_time"] = 3600;
    f.paint("multiplier-with-equipment");
    f.game.state["autominer_active"] = true;
    f.paint("autominer-countdown");
    f.game.state["autominer_active"] = false;
    before = f.pixels();
    f.game.state["autominer_bps"] = 10;
    check(f.pixels() != before, "paused autominer scoreboard updates when its selected speed changes");
    f.paint("autominer-paused-ten-bps");
    f.game.state["autominer_active"] = true;
    f.paint("autominer-ten-bps");
    Value egg = item("pet_egg");
    egg["ready"] = true;
    f.game.state["pet_data"]["hatchery"].append(egg);
    egg["ready"] = false;
    f.game.state["pet_data"]["hatchery"].append(egg);
    f.paint("scoreboard-extras");
    f.key(SDLK_F8);
    f.paint("hud-active-timers");
    f.drag({640, 24}, {420, 220});
    check(f.context.settings["hud"]["bossbar"]["y"].asDouble() > .2, "active timers drag directly");
    f.key(SDLK_F8);
    f.context.settings["hud"].removeMember("bossbar");

    f.context.playing = false;
    f.open("import");
    f.context.messages.clear();
    f.ui.apply({false, "Unable to import this world."});
    f.paint("title-error-chat");
    check(f.context.messages.size() == 1, "title errors also use chat");
}

void progression(Fixture& f) {
    f.fresh();
    f.game.state["money"] = 1e25;
    f.open("more");
    Rect more = panel(600, 570);
    f.click({more.x + 140, more.y + more.h - 105});
    check(f.action("progression", "rankup"), "rank button queues progression behind earned rewards");
    check(f.game.state["rank_index"].asInt() == 0, "ui cannot spend money before pending rewards settle");
    f.game.state["rank_index"] = 25;
    f.game.state["rank_name"] = "Z";
    f.ui.apply(f.game.prestige(false));
    f.paint();
    check(f.ui.menu() == "confirm_prestige", "prestige quote opens its confirmation");
    Rect confirm = panel(530, 330);
    f.click({confirm.x + 140, confirm.y + confirm.h - 66});
    check(f.action("progression", "prestige_confirm"), "prestige confirmation queues ordered transaction");
    check(f.game.state["prestige_level"].asInt() == 0,
          "confirmation waits for coordinator before changing progression");
    check(!f.ui.capturesInput(), "prestige confirmation returns directly to gameplay");
    f.game.state["prestige_level"] = 1;
    f.game.state["total_prestige"] = 1;
    f.game.state["money"] = f.game.prestigeCost();
    f.paint("next-prestige");
}

void devtools(Fixture& f) {
    f.fresh();
    f.open("test");
    Rect box = panel(730, 590);
    float x = box.x + 24, width = box.w - 48, half = (width - 16) / 2;
    float itemY = box.y + 107;
    auto edit = [&](Point point, const char* text) {
        f.click(point);
        f.key(SDLK_a, KMOD_CTRL);
        f.text(text);
    };
    edit({x + 100, itemY + 173}, "3");
    edit({x + half + 116, itemY + 173}, "4");
    f.click({x + 100, itemY + 230});
    f.click({x + width - 15, itemY + 230});
    f.click({x + 100, itemY + 287});
    edit({x + half + 116, itemY + 287}, "12");
    const Point give{640, box.y + box.h - 54};
    f.motion(give);
    f.mouse(give, true);
    for (int i = 0; i < 5; ++i) {
        f.paint();
        f.mouse(give, true);
    }
    f.mouse(give, false);
    f.paint("dev-items");
    int total = 0;
    for (const auto& item : f.game.state["inventory_slots"]) {
        if (item.get("id", "") != "crystal")
            continue;
        total += item.get("count", 1).asInt();
        check(item.get("tier", 0).asInt() == 4, "dev item form applies selected tier");
        check(item.get("identified", false).asBool(), "dev item form applies identified option");
        check(item.get("boost_type", "") == "token", "dev item form applies selected boost type");
        check(std::abs(item.get("boost", 0).asDouble() - .12) < 1e-8,
              "dev item form applies explicit percentage");
    }
    check(total == 3, "give item runs once while mouse is held despite duplicate down events");
    check(!f.game.state["_stress"].get("active", false).asBool(), "item grant cannot start a stress job");

    float tabWidth = (width - 32) / 5;
    f.click({x + tabWidth + 8 + tabWidth / 2, box.y + 75});
    float pickY = box.y + 111;
    edit({x + 100, pickY + 35}, "Test Tool");
    edit({x + 100, pickY + 94}, "100");
    edit({x + half + 116, pickY + 94}, "4");
    f.click({640, pickY + 137});
    check(f.game.state["pick_custom_name"] == "Test Tool" && f.game.state["pick_level"].asInt() == 100 &&
              f.game.state["parts_prestige"].asInt() == 3,
          "pickaxe form applies independent name level and prestige");
    const auto beforeEnchant = f.game.state["enchants"];
    f.paint();
    check(f.game.state["enchants"] == beforeEnchant, "opening the editor cannot grant max enchants");
    f.click({640, pickY + 255});
    check(f.game.state["enchants"]["efficiency"] == f.game.data.enchants["defs"]["efficiency"]["max"],
          "enchant editor defaults to the selected enchant maximum");
    edit({x + half + 116, pickY + 213}, "17");
    f.click({640, pickY + 255});
    check(f.game.state["enchants"].get("efficiency", 0).asInt() == 17,
          "enchant editor applies selected level");
    f.paint("dev-pickaxe");

    f.click({x + 2 * (tabWidth + 8) + tabWidth / 2, box.y + 75});
    f.context.actions.clear();
    Point rank{x + half / 2, box.y + 236};
    f.mouse(rank, true);
    f.mouse(rank, true);
    f.mouse(rank, false);
    f.paint("dev-progression");
    check(f.context.actions.size() == 1 && f.action("progression", "rankup"),
          "ordinary dev rankup queues one progression action");
    check(!f.game.state["_stress"].get("active", false).asBool(), "ordinary rankup never starts stress");
    f.context.actions.clear();
    f.click({x + half / 2, box.y + 286});
    check(f.context.actions.size() == 1 && f.action("progression", "prestige"),
          "ordinary prestige queues one confirmation request");
    f.context.actions.clear();
    f.click({x + half + 16 + half / 2, box.y + 286});
    check(f.context.actions.size() == 1 && f.action("command", "/resetmine"),
          "resetmine is a single ordinary reset");

    f.click({x + 4 * (tabWidth + 8) + tabWidth / 2, box.y + 75});
    for (int i = 0; i < 3; ++i)
        f.click({x + width - 15, box.y + 150});
    f.context.actions.clear();
    f.click({x + half / 2, box.y + 394});
    check(f.context.actions.size() == 1 && f.action("command", "/test stress prestige"),
          "only explicit stress start queues repeated progression");
    f.ui.apply(f.game.command("/test stress prestige"));
    f.open("test");
    f.game.state["_stress"]["iterations"] = 15;
    f.paint("dev-stress");
    f.context.actions.clear();
    f.click({x + half + 16 + half / 2, box.y + 394});
    check(f.context.actions.size() == 1 && f.action("command", "/test stress stop"),
          "stress page stop button queues explicit cancellation");
    f.ui.apply(f.game.command("/test stress stop"));
    check(!f.game.state["_stress"].get("active", true).asBool(), "stop command ends running stress job");
}

void tutorial(Fixture& f) {
    f.fresh();
    f.game.newWorld();
    f.open("");
    check(f.ui.menu() == "tutorial" && f.ui.capturesInput(), "new world opens the welcome menu");
    f.paint("tutorial-welcome");
    const auto box = panel(590, 360);
    f.click({box.x + box.w - 145, box.y + box.h - 42});
    check(!f.ui.capturesInput() && f.game.state["tutorial"]["status"] == "skipped" && f.action("save"),
          "skip closes onboarding and requests a save");
    f.ui.apply(f.game.command("/tutorial"));
    f.paint();
    f.click({box.x + 145, box.y + box.h - 42});
    check(!f.ui.capturesInput() && f.game.state["tutorial"]["status"] == "active",
          "restart begins the tutorial without blocking mining");
    f.paint("tutorial-mining");
    for (int i = 0; i < 10; ++i)
        f.game.mineBlock("tier_a_smooth", false);
    f.key(SDLK_e);
    check(f.game.tutorialStep() == 3, "inventory key completes the inventory lesson");
    f.ui.apply(f.game.command("/tutorial skip"));
    f.game.newWorld();
    f.open("");
    f.key(SDLK_ESCAPE);
    check(!f.ui.capturesInput() && f.game.state["tutorial"]["status"] == "skipped",
          "escape dismisses the initial onboarding without reopening it");
    f.fresh();
}

void miningHover(Fixture& f) {
    f.fresh();
    f.context.settings = defaultSettings();
    f.motion({15, 400});
    auto baseline = f.pixels();
    f.motion({456, 760});
    auto hover = f.pixels();
    check(baseline == hover,
          "hovering gameplay hotbar cannot highlight slots or display item lore while mining");
    f.paint("mining-hover");
    f.context.resetRemaining = 5.01;
    check(f.pixels() == baseline, "refill warning stays hidden before the last five seconds");
    f.context.resetRemaining = 5;
    const auto countdown = f.pixels();
    check(countdown != baseline, "refill warning appears at five seconds");
    f.context.resetRemaining = 4.1;
    check(f.pixels() == countdown, "refill countdown rounds fractional seconds up");
    f.context.resetRemaining = .1;
    const auto lastSecond = f.pixels();
    check(lastSecond != countdown && lastSecond != baseline, "refill countdown updates through the last second");
    f.context.resetting = true;
    const auto refilling = f.pixels();
    f.context.resetRemaining = -1;
    check(refilling != lastSecond && f.pixels() == refilling, "refilling replaces the countdown");
    f.context.resetting = false;
}

void itemTooltips(Fixture& f) {
    f.fresh();
    check(f.game.command("/test max").ok, "tooltip fixture gets max pickaxe");
    f.open("inventory");
    f.motion({5, 5});
    const auto noTooltip = f.pixels();
    f.motion(inventorySlot(0, 400));
    f.paint("max-pick-tooltip");
    const auto unscrolled = f.pixels();
    check(!std::equal(noTooltip.begin(), noTooltip.begin() + 108 * 1280 * 4, unscrolled.begin()),
          "item lore may overlap the held name and hotbar");
    f.context.settings["show_crystal_tiers"] = true;
    check(f.pixels() != unscrolled, "crystal tier setting changes the displayed pickaxe tooltip");
    f.paint("pickaxe-crystal-tiers");
    f.context.settings["show_crystal_tiers"] = false;
    check(f.pixels() == unscrolled, "turning crystal tiers off restores the arrow tooltip");
    f.wheel(-3);
    const auto down = f.pixels();
    check(std::equal(noTooltip.end() - 108 * 1280 * 4, noTooltip.end(), down.end() - 108 * 1280 * 4),
          "scrolling down moves the tooltip frame away from the top");
    check(down != unscrolled, "the tooltip can move down over the hotbar");
    f.wheel(3);
    check(f.pixels() == unscrolled, "scrolling back restores the tooltip frame");
    f.wheel(3);
    check(f.pixels() != unscrolled, "wheel must move hovered tooltip even when it fits the screen");
    f.paint("scrolled-pick-tooltip");
    f.wheel(-3);
    check(f.pixels() == unscrolled, "opposite wheel motion restores tooltip position");
    f.wheel(1000);
    const auto atTop = f.pixels();
    f.wheel(1000);
    check(f.pixels() == atTop, "tooltip scrolling stops before every row disappears");
    f.motion({15, 400});
    f.pixels();
    f.motion(inventorySlot(0, 400));
    check(f.pixels() == unscrolled, "leaving and returning resets tooltip scroll");
    check(f.game.command("/enchantcolor #20ccff #ffcc40").ok, "tooltip fixture sets enchant colors");
    f.paint("custom-pick-tooltip");
    Value crystal = item("crystal");
    crystal["tier"] = 4;
    crystal["identified"] = true;
    crystal["boost_type"] = "token";
    crystal["boost"] = .25;
    crystal["uid"] = "tooltip-crystal";
    f.game.state["inventory_slots"][1] = crystal;
    f.paint();
    f.motion(inventorySlot(1, 400));
    f.paint("crystal-tooltip");
    Value pet = item("pet");
    pet["tier_id"] = "legendary";
    pet["mood"] = "Happy";
    pet["pet_type"] = "Fox";
    pet["pet_color"] = "#ffeea3";
    pet["level"] = 5;
    pet["exp"] = 42;
    pet["boost_type"] = "sell";
    pet["base_boost_pct"] = 75;
    pet["uid"] = "tooltip-pet";
    f.game.state["inventory_slots"][2] = pet;
    f.paint();
    f.motion(inventorySlot(2, 400));
    f.paint("pet-tooltip");

    f.fresh();
    check(f.game.command("/giveegg 1 rare").ok && f.game.useItem(1).ok, "start a rare egg hatching");
    f.open("pets");
    f.motion({15, 400});
    const auto hatchery = f.pixels();
    auto& egg = f.game.state["pet_data"]["hatchery"][0];
    egg["progress"] = egg["required"].asDouble() / 2;
    check(f.pixels() == hatchery, "hatching percentages stay out of the slot captions");
    const Rect pets = panel(690, 590);
    f.motion({pets.x + (pets.w - 6 * 70) * .5f + 25, pets.y + 205});
    const auto hatching = f.pixels();
    f.paint("hatchery-progress-tooltip");
    egg["progress"] = 0;
    check(f.pixels() != hatching, "hatching progress updates in the egg tooltip");
    f.paint("hatchery-new-egg-tooltip");

    const Value templateEgg = egg;
    auto& eggs = f.game.state["pet_data"]["hatchery"];
    eggs.resize(6);
    for (auto& row : eggs)
        row = templateEgg;
    f.ui.open("");
    for (int ready : {0, 2, 6}) {
        for (unsigned i = 0; i < eggs.size(); ++i)
            eggs[i]["ready"] = i < unsigned(ready);
        f.paint("hatchery-ready-" + std::to_string(ready));
    }
}

void rampageHud(Fixture& f) {
    f.fresh();
    f.context.settings["hud"] = Value(::Json::objectValue);
    auto top = [&] {
        const auto image = f.pixels();
        return std::vector<unsigned char>(image.end() - 1280 * 50 * 4, image.end());
    };
    const auto idle = top();
    f.game.mineBlock("tier_a_smooth", false);
    check(top() == idle, "rampage below the display threshold stays hidden");
    f.game.state["_rampage_blocks"] = 2500;
    check(top() == idle, "rampage at exactly point one stays hidden");
    f.game.state["_rampage_blocks"] = 5000;
    check(top() != idle, "rampage above point one appears");
    f.game.state["_rampage_blocks"] = 814000;
    const auto full = top();
    check(full != idle, "active rampage appears above the mine");
    f.paint("rampage-full");
    f.game.tick(15);
    check(top() != full, "rampage bar shrinks as idle time passes");
    f.paint("rampage-half");
    f.game.tick(15);
    check(top() != full && top() != idle, "decay updates the streak without removing an active bar");
    f.game.state["_rampage_blocks"] = 5000;
    f.game.tick(30);
    check(top() == idle, "decay hides the bar when the bonus falls to point one");

    f.game.mineBlock("tier_a_smooth", false);
    f.game.state["_rampage_blocks"] = 814000;
    Value multiplier;
    multiplier["amount"] = 2;
    multiplier["remaining"] = 600;
    multiplier["duration"] = 600;
    f.game.state["boosts"]["money"].append(multiplier);
    f.paint("rampage-stacked");
    f.open("boosts");
    f.paint("rampage-boosts");
    f.ui.open("");
    if (!f.screenshots.empty()) {
        Mine mine(f.game.data);
        mine.reset(0, 0, 72);
        while (mine.resetting() || mine.pendingChunks())
            mine.step();
        f.renderer.begin(1);
        f.renderer.world(mine, mine.spawn() + Vec3{0, 1.62f, 0}, mine.spawnYaw(), -.25f, 72);
        f.renderer.beginUI();
        f.ui.draw();
        f.renderer.screenshot(f.screenshots / "rampage-mine.png");
    }
}

void bossViews(Fixture& f) {
    f.fresh();
    f.context.settings = defaultSettings();
    auto top = [&] {
        const auto image = f.pixels();
        return std::vector<unsigned char>(image.end() - 1280 * 50 * 4, image.end());
    };
    const auto idle = top();
    Mine mine(f.game.data);
    mine.reset(0, 0, 72);
    while (mine.resetting() || mine.pendingChunks())
        mine.step();
    check(f.game.spawnBoss(true), "spawn visible boss fixture");
    const auto full = top();
    check(full != idle, "active boss has a health bar above the mine");
    f.paint("boss-health");
    f.key(SDLK_F8);
    f.drag({640, 40}, {420, 232});
    f.key(SDLK_F8);
    check(top() == idle, "moving the active boss bar clears its original position");
    f.paint("boss-moved");
    f.context.settings["hud"].removeMember("bossbar");
    f.game.state["boss"]["health"] = 60;
    check(top() != full, "boss health bar and remaining blocks update during the fight");
    f.paint("boss-half-health");
    f.game.state["boss"]["health"] = 20;
    f.paint("boss-final-phase");
    f.game.state["boss"]["health"] = 60;

    f.ui.apply(f.game.command("/boss"));
    f.paint("boss-menu");
    check(f.ui.menu() == "bosses", "boss command opens encounter details");
    const Rect box = panel(690, 490);
    const Point control{640, box.y + box.h - 45};
    f.click(control);
    check(!f.ui.capturesInput() && f.action("mine_entry", "boss"), "go to boss requests a clear combat view");

    const Vec3 eye = mine.bossOrigin() + Vec3{1.4f, 2.1f, 8};
    const Vec3 direction = mine.bossOrigin() + Vec3{0, 2.4f, 0} - eye;
    const float yaw = std::atan2(-direction.x, -direction.z);
    const float pitch = std::atan2(direction.y, std::hypot(direction.x, direction.z));
    f.renderer.begin(1);
    f.renderer.world(mine, eye, yaw, pitch, 72);
    const auto scenery = f.readPixels();
    f.renderer.boss(f.game.state["boss"], mine.bossOrigin());
    check(f.readPixels() != scenery, "boss model is visible in the mine");
    if (!f.screenshots.empty()) {
        for (auto variant : f.game.data.balance["bosses"]["variants"]) {
            f.renderer.begin(1);
            f.renderer.world(mine, eye, yaw, pitch, 72);
            variant["active"] = true;
            f.renderer.boss(variant, mine.bossOrigin());
            f.renderer.screenshot(f.screenshots / ("boss-" + variant["id"].asString() + ".png"));
        }
        f.renderer.begin(1);
        f.renderer.world(mine, mine.spawn() + Vec3{0, 1.62f, 0}, 0, .1f, 72);
        f.renderer.boss(f.game.state["boss"], mine.bossOrigin());
    }
    f.renderer.beginUI();
    f.ui.draw();
    if (!f.screenshots.empty())
        f.renderer.screenshot(f.screenshots / "boss-mine.png");
    const auto active = f.game.state["boss"];
    check(f.game.tickBoss(180), "boss fixture expires");
    check(top() == idle, "expired boss removes its health bar");
    f.open("bosses");
    f.context.actions.clear();
    f.click(control);
    check(f.action("command", "/test boss"), "devmode summon goes through the command handler");
    f.ui.apply(f.game.command("/test boss"));
    check(f.action("boss_spawn") && !f.ui.capturesInput(), "devmode command queues a world boss spawn");

    f.game.state["boss"] = active;
    f.game.state["boss"]["active"] = false;
    f.game.state["boss"]["health"] = 0;
    f.game.state["boss"]["crystal_reward"] = 1;
    for (unsigned i = 1; i < f.game.state["inventory_slots"].size(); ++i)
        f.game.state["inventory_slots"][i] = item("pickaxe");
    f.open("bosses");
    f.paint("boss-pending-crystal");
    f.click(control);
    check(f.game.state["boss"]["crystal_reward"] == 1 && f.ui.menu() == "bosses",
          "full inventory keeps boss crystal available to claim");
    f.game.state["inventory_slots"][1] = Value();
    f.click(control);
    check(f.game.state["boss"]["crystal_reward"] == 0 &&
              f.game.state["inventory_slots"][1]["id"] == "crystal",
          "boss reward button collects the pending crystal after a slot is freed");
    f.game.state["devmode"] = false;
    f.paint();
    f.context.actions.clear();
    f.click(control);
    check(f.context.actions.empty(), "normal worlds cannot summon a boss from its menu");
    f.fresh();
}

void savedHud(Fixture& f) {
    f.fresh();
    const auto pack = f.pixels();
    f.game.state["inventory_slots"][10] = item("crystal");
    check(pack != f.pixels(), "backpack counter updates when a non-hotbar slot fills");
    f.paint("inventory-count");
    for (int i = 1; i < 36; ++i)
        f.game.state["inventory_slots"][i] = item("crystal");
    const auto full = f.pixels();
    f.game.state["inventory_slots"][10] = Value();
    check(full != f.pixels(), "the pack still warns when every slot is full");
    f.fresh();
    f.context.settings["hud"]["hotbar"]["x"] = "invalid";
    f.context.settings["hud"]["hotbar"]["y"] = Value(::Json::objectValue);
    f.context.settings["hud"]["scoreboard"]["x"] = 1e30;
    const auto baseHud = f.pixels();
    f.game.state["pick_level"] = 100;
    const auto leveled = f.pixels();
    check(baseHud != leveled, "held pickaxe shows its level");
    f.game.state["pick_xp"] = 1e30;
    check(leveled != f.pixels(), "held pickaxe shows XP progress");
    f.paint("saved-hud");
    check(!f.ui.capturesInput(), "invalid saved hud positions cannot block gameplay");
}

void discoveryViews(Fixture& f) {
    f.fresh();

    Data data = f.game.data;
    data.systems["discoveries"]["pocket_chance"] = 1;
    Mine mine(data);
    mine.reset(6, 0, 72);
    while (mine.resetting() || mine.pendingChunks())
        mine.step();
    const auto saved = mine.snapshot();
    auto cellAt = [&](int at) {
        return Cell{mine.minimum().x + at % mine.width(),
                    mine.minimum().y + at / (mine.width() * mine.depth()),
                    mine.minimum().z + at / mine.width() % mine.depth()};
    };
    std::vector<Cell> rare;
    for (const auto& row : saved["pocket_cells"])
        rare.push_back(cellAt(row.asInt()));
    const auto first = rare.front();
    for (int y = first.y; y <= mine.maximum().y; ++y)
        for (int x = first.x - 4; x <= first.x + 4; ++x)
            for (int z = first.z - 4; z <= first.z + 4; ++z) {
                bool pocket = false;
                for (const auto& cell : rare)
                    pocket |= cell.x == x && cell.y == y && cell.z == z;
                if (!pocket)
                    mine.dig({x, y, z});
            }
    while (mine.pendingChunks())
        mine.step();
    f.renderer.begin(1, mine.skyColor());
    f.renderer.world(mine, {float(first.x + 3), float(first.y + 5), float(first.z + 5)}, .54f, -.65f, 72);
    if (!f.screenshots.empty())
        f.renderer.screenshot(f.screenshots / "rare-ore-pocket.png");
    mine.reset(16, 0, 72);
    while (mine.resetting() || mine.pendingChunks())
        mine.step();
    f.renderer.begin(1, mine.skyColor());
    f.renderer.world(mine, mine.spawn() + Vec3{0, 1.62f, 0}, 0, -.25f, 72);
    if (!f.screenshots.empty())
        f.renderer.screenshot(f.screenshots / "rank-theme.png");
    f.open("mines");
    f.paint("rebirth-mines");
    f.open("more");
    f.paint("more-menu");
    f.fresh();
}

void quarryArt(Fixture& f) {
    f.open("quarry");
    f.paint("quarry-unlocks");
    f.open("");
    Mine mine(f.game.data);
    mine.reset(0, 0, 72);
    while (mine.resetting() || mine.pendingChunks())
        mine.step();
    if (!f.screenshots.empty()) {
        auto yard = [&](Vec3 eye, float yaw, float pitch, const std::string& name) {
            f.renderer.begin(1, mine.skyColor());
            f.renderer.world(mine, eye, yaw, pitch, 72);
            drawYardLife(mine, eye, 0);
            f.renderer.screenshot(f.screenshots / (name + ".png"));
        };
        yard({10.5f, 6.4f, 21.8f}, 0, -.56f, "cart-station");
        yard({0, 6.5f, 24}, 0, -.28f, "mine-yard");
        yard({-4, 3.6f, 17}, 2.23f, -.12f, "mine-depot");
        yard({17.65f, 6.62f, 6.5f}, -.43f, -1.5707963f, "lamp-cap");
        yard({18.8f, 5.5f, 11}, -.39f, -.15f, "mine-garden");
        Mine wide(f.game.data);
        wide.reset(0, MineSizePrestigeCap, 72);
        while (wide.resetting() || wide.pendingChunks())
            wide.step();
        const auto eye = wide.spawn() + Vec3{16, 5, 6};
        f.renderer.begin(1, wide.skyColor());
        f.renderer.world(wide, eye, -1.12f, -.4f, 72);
        drawYardLife(wide, eye, 0);
        f.renderer.screenshot(f.screenshots / "expanded-platform.png");
    }
    const auto saved = mine.snapshot();
    auto fingerprint = [](const std::vector<unsigned char>& pixels) {
        std::uint64_t hash = 14695981039346656037ull;
        for (unsigned char byte : pixels) {
            hash ^= byte;
            hash *= 1099511628211ull;
        }
        return hash;
    };
    f.renderer.begin(1);
    const auto empty = fingerprint(f.readPixels());
    auto render = [&](const Value& style, const std::string& image) {
        mine.setQuarryStyle(style);
        f.renderer.begin(1);
        f.renderer.world(mine, {25, 28, 35}, .62f, -.57f, 72);
        const auto pixels = fingerprint(f.readPixels());
        check(pixels != empty, "quarry theme must render visible scenery");
        check(mine.snapshot() == saved, "quarry art changes must preserve the mined blocks and rewards");
        if (!image.empty() && !f.screenshots.empty())
            f.renderer.screenshot(f.screenshots / (image + ".png"));
        return pixels;
    };
    const auto classic = sanitizeQuarryStyle(Value(), 0);
    auto view = [&](const Value& style, const std::string& name) {
        mine.setQuarryStyle(style);
        const auto eye = mine.spawn() + Vec3{0, 1.62f, 0};
        f.renderer.begin(1, mine.skyColor());
        f.renderer.world(mine, eye, 0, .22f, 72);
        drawYardLife(mine, eye, 0);
        if (!name.empty() && !f.screenshots.empty())
            f.renderer.screenshot(f.screenshots / (name + ".png"));
        return fingerprint(f.readPixels());
    };
    const auto plain = view(classic, "classic-yard");
    auto seasonal = classic;
    seasonal["theme"] = "sakura";
    for (const auto* id : {"christmas", "halloween"}) {
        seasonal["season"] = id;
        view(seasonal, id);
        f.renderer.begin(1, mine.skyColor());
        const Vec3 eye{10, 4, 15};
        f.renderer.world(mine, eye, -.53f, -.1f, 72);
        drawYardLife(mine, eye, 0);
        if (!f.screenshots.empty())
            f.renderer.screenshot(f.screenshots / (std::string(id) + "-yard.png"));
        const auto gateEye = mine.spawn() + Vec3{0, 1.62f, 4.5f};
        f.renderer.begin(1, mine.skyColor());
        f.renderer.world(mine, gateEye, 0, 0, 72);
        drawYardLife(mine, gateEye, 0);
        if (!f.screenshots.empty())
            f.renderer.screenshot(f.screenshots / (std::string(id) + "-gate.png"));
        if (seasonal["season"] == "halloween") {
            check(!mine.pumpkins().empty() && mine.pumpkins().size() <= 4, "sparse Halloween pumpkins");
            for (const auto p : mine.pumpkins())
                check(p.x < mine.minimum().x - 6.5f || p.x > mine.maximum().x + 6.5f ||
                          p.z < mine.minimum().z - 6.5f || p.z > mine.spawn().z + 5.5f,
                      "pumpkins belong outside the perimeter wall");
        } else {
            check(mine.pumpkins().empty(), "no pumpkins at Christmas");
        }
        if (!f.screenshots.empty() && !mine.pumpkins().empty()) {
            const auto p = mine.pumpkins().front();
            const float yaw = std::atan2(-p.x, -p.z);
            const auto detail = p + Vec3{.96f * std::sin(yaw), 1.2f, .96f * std::cos(yaw)};
            f.renderer.begin(1, mine.skyColor());
            f.renderer.world(mine, detail, yaw, -.72f, 72);
            drawYardLife(mine, detail, 0);
            f.renderer.screenshot(f.screenshots / "pumpkins.png");
        }
        check(mine.snapshot() == saved, "seasonal scenery must preserve mined blocks");
    }
    check(view(classic, "") == plain, "removing the overlay restores the quarry");
    auto leafHues = [&]() {
        std::vector<std::pair<long, long>> hues;
        for (const auto& v : mine.shellMesh().vertices) {
            const int tile = int(v.v * TerrainAtlasRows) * TerrainAtlasColumns + int(v.u * TerrainAtlasColumns);
            if (tile != TerrainLeavesTile)
                continue;
            // Channel ratios cancel the brightness differences between faces.
            const float brightness = std::max(.001f, v.r + v.g + v.b);
            hues.emplace_back(std::lround(100 * v.r / brightness), std::lround(100 * v.b / brightness));
        }
        return hues;
    };
    const auto originalHues = leafHues();
    check(std::set(originalHues.begin(), originalHues.end()).size() > 1,
          "leaves vary in hue independently of face lighting");
    std::set<std::uint64_t> themes;
    const std::string themeCategory = "theme";
    for (const auto& choice : quarryChoices(themeCategory)) {
        auto style = classic;
        for (const auto& category : quarryCategories())
            style[category.id] = choice.id;
        check(themes.insert(render(style, "quarry-" + choice.id)).second,
              "each quarry theme needs distinct scenery");
    }
    for (const auto& category : quarryCategories()) {
        std::set<std::uint64_t> variants;
        for (const auto& choice : quarryChoices(category.id)) {
            auto style = classic;
            style[category.id] = choice.id;
            const auto image = choice.id == "emerald" ? "quarry-mixed-" + category.id : "";
            if (!variants.insert(render(style, image)).second)
                throw std::runtime_error("quarry art is unchanged for " + category.id + ": " + choice.id);
        }
    }

    Cell cell;
    while (mine.nextTarget(cell))
        mine.dig(cell);
    while (mine.pendingChunks())
        mine.step();
    auto lining = [&]() {
        std::vector<std::uint64_t> images;
        for (float pitch : {0.f, -1.48f}) {
            f.renderer.begin(1);
            f.renderer.world(mine, {0, -4, -9}, 0, pitch, 72);
            images.push_back(fingerprint(f.readPixels()));
        }
        return images;
    };
    mine.setQuarryStyle(classic);
    check(leafHues() == originalHues, "rebuilding the classic quarry preserves each leaf tint");
    const auto bedrock = lining();
    for (const auto& choice : quarryChoices(themeCategory)) {
        auto style = classic;
        for (const auto& category : quarryCategories())
            style[category.id] = choice.id;
        mine.setQuarryStyle(style);
        check(lining() == bedrock, "bedrock walls and floor must look the same in every quarry theme");
    }
}

void playerViews(Fixture& f) {
    Mine mine(f.game.data);
    mine.reset(0, 0, 123);
    while (mine.resetting())
        mine.step();
    {
        PetCompanion companion;
        auto pet = item("pet");
        pet["pet_type"] = "Llama";
        pet["mood"] = "Serene";
        pet["pet_color"] = "#d2aca1";
        companion.tick(mine, pet, {0, 0, 0}, 0, .016);
        check(companion.visible(), "companion fits above the mine");
        auto view = [&](float angle, const char* file) {
            const float yaw = companion.facing() + angle;
            const Vec3 camera = companion.position() + Vec3{2 * std::sin(yaw), 0, 2 * std::cos(yaw)};
            f.renderer.begin(1);
            f.renderer.world(mine, camera, yaw, 0, 90);
            f.renderer.companion(companion, pet, yaw, 0);
            if (!f.screenshots.empty())
                f.renderer.screenshot(f.screenshots / file);
            const auto pixels = f.readPixels();
            int bright = 0;
            for (int y = 325; y < 475; ++y)
                for (int x = 565; x < 715; ++x)
                    if (pixels[(y * 1280 + x) * 4 + 2] > 180)
                        ++bright;
            return bright;
        };
        const int front = view(0, "pet-front.png");
        const int back = view(3.14159265f, "pet-back.png");
        check(front > back, "only the front of the companion has eye highlights");
        view(1.5707963f, "pet-side.png");
    }
    const Vec3 eye{0, 1.62f, 0};
    const auto rear = playerCamera(mine, eye, 0, 0, ViewMode::Rear);
    const auto front = playerCamera(mine, eye, 0, 0, ViewMode::Front);
    check(rear.body && front.body && rear.eye.z == 4 && front.eye.z == -4 &&
              !playerCamera(mine, eye, 0, 0, ViewMode::First).body, "camera directions");
    const auto wall = playerCamera(mine, eye, 0, 1.4f, ViewMode::Rear);
    check(wall.eye.y > -.5f && wall.eye.y < eye.y, "camera stops above mine surface");
    PlayerRenderState actor;
    actor.yaw = front.yaw;
    actor.item = item("pickaxe");
    f.renderer.begin(1);
    f.renderer.world(mine, rear.eye, 0, -.15f, 72);
    auto empty = f.readPixels();
    actor.feet.x = -.8f;
    f.renderer.player(actor);
    auto one = f.readPixels();
    actor.crouch = 1;
    check(actor.eyeHeight() < eye.y, "crouch lowers the camera");
    actor.feet.x = .8f;
    actor.left = true;
    actor.stride = .65f;
    actor.swing = .4f;
    actor.jacket = {.2f, .6f, .8f, 1};
    f.renderer.player(actor);
    check(one != empty && one != f.readPixels(), "two independently posed players render together");
    if (!f.screenshots.empty())
        f.renderer.screenshot(f.screenshots / "miners.png");
    for (const auto& effect : {"stars", "blood", "rainbow", "void", "snow", "fire"}) {
        f.renderer.begin(1);
        f.renderer.world(mine, rear.eye, 0, -.15f, 72);
        f.renderer.player(actor);
        const auto before = f.readPixels();
        f.renderer.playerEffect(effect, {}, 0, -.15f, .05f);
        check(before != f.readPixels(), "equipped particles render in the mine");
    }
    if (!f.screenshots.empty()) {
        const auto above = playerCamera(mine, eye, 0, .9f, ViewMode::Front);
        actor = {};
        actor.pitch = .9f;
        actor.item = item("pickaxe");
        f.renderer.begin(1);
        f.renderer.world(mine, above.eye, above.yaw, above.pitch, 72);
        f.renderer.player(actor);
        f.renderer.screenshot(f.screenshots / "pickaxe-front.png");
    }
    f.renderer.begin(1);
    f.renderer.held(Value(), 0, defaultSettings(), 0);
    if (!f.screenshots.empty())
        f.renderer.screenshot(f.screenshots / "glove.png");
    f.fresh();
    f.open("inventory");
    f.context.player.item = item("pickaxe");
    f.motion({640, 280});
    f.paint("miner-inventory");
    f.click({778, 309});
    check(f.ui.menu() == "vault", "inventory has no local cape menu");
    f.context.player = {};
    f.renderer.begin(1);
    f.renderer.held(item("crystal"), 0, defaultSettings(), 0);
    const auto equipped = f.readPixels();
    f.renderer.begin(1);
    f.renderer.held(item("crystal"), 0, defaultSettings(), 0, .75f);
    check(equipped != f.readPixels(), "equip animation lowers the held item");
}

void sharedChat(Fixture& f) {
    f.fresh();
    auto& ctx = f.context;
    ctx.online = true;
    Value message;
    message["name"] = "Alex";
    message["text"] = "[item] [brag] take a look";
    message["stats"]["firstseen"] = 1700000000;
    message["stats"]["playtime"] = 3334 * 3600;
    for (const auto key : {"money", "tokens", "rubies", "sapphires", "blocks"})
        message["stats"][key] = 12345;
    auto& bomb = message["item"];
    bomb = item("minebomb");
    bomb["name"] = "Minebomb";
    bomb["count"] = 2;
    bomb["lore"].append("&#f7c261Minebomb");
    bomb["lore"].append("Breaks blocks nearby.");
    message["inventory"].resize(36);
    message["inventory"][9] = bomb;
    ctx.say(multiplayerChat(message, ctx.assets), &message);
    message["inventory"][9] = Value();
    f.motion({600, 420});
    f.open("chat");
    auto link = [&](ChatLink kind) {
        float x = 19;
        for (const auto& span : ctx.messages.back().spans) {
            const float width = f.renderer.textWidth(span.text, 13, span.style);
            if (span.link == kind)
                return Point{x + width / 2, 602};
            x += width;
        }
        throw std::runtime_error("missing chat link");
    };
    auto pixels = [&] {
        auto image = f.pixels();
        // exclude the blinking chat input cursor from comparisons.
        image.erase(image.begin(), image.begin() + 1280 * 60 * 4);
        return image;
    };
    const auto normal = pixels();
    f.motion(link(ChatLink::Player));
    check(pixels() != normal, "hovering a player shows account stats");
    f.paint("chat-player");
    f.motion(link(ChatLink::Item));
    const auto tooltip = pixels();
    check(tooltip != normal, "hovering a linked item shows its lore");
    f.paint("chat-item");
    f.wheel(1);
    check(pixels() != tooltip, "linked item tooltips scroll");
    f.click(link(ChatLink::Inventory));
    check(f.ui.menu() == "shared_inventory", "brag opens a shared inventory");
    const auto inventory = f.game.state["inventory_slots"];
    const auto slot = inventorySlot(9, 296);
    const auto grid = f.pixels();
    f.motion(slot);
    check(f.pixels() != grid, "shared slots retain the original item and its tooltip");
    f.paint("chat-inventory");
    f.click(slot, SDL_BUTTON_RIGHT);
    f.drag(slot, inventorySlot(10, 296));
    check(f.ui.menu() == "shared_inventory" && inventory == f.game.state["inventory_slots"] && ctx.actions.empty(),
          "shared items cannot be used or moved");
    ctx.online = false;
    f.fresh();
}

void multiplayerChecks(Fixture& f) {
    sharedChat(f);
    auto& ctx = f.context;
    ctx.playing = false;
    f.open("title");
    f.click({640, 402});
    check(f.ui.menu() == "multiplayer", "multiplayer opens account screen");
    f.paint("login");
    ctx.actions.clear();
    f.click({800, 298});
    f.key(SDLK_a, KMOD_CTRL);
    f.text("65536");
    f.click({510, 455});
    check(ctx.actions.empty() && !ctx.connecting && ctx.worldError.find("65535") != std::string::npos,
          "out of range port prevents login");
    f.click({800, 298});
    f.key(SDLK_a, KMOD_CTRL);
    f.text("18787");
    f.click({500, 298});
    f.key(SDLK_a, KMOD_CTRL);
    f.text("https://example.org");
    f.click({510, 455});
    check(ctx.actions.empty() && !ctx.connecting && ctx.worldError.find("hostname") != std::string::npos,
          "address field rejects URLs");
    f.click({500, 298});
    f.key(SDLK_a, KMOD_CTRL);
    f.text("localhost");
    f.click({500, 348});
    f.text("TestMiner");
    f.click({500, 400});
    f.text("temporary-test-only");
    f.click({760, 455});
    check(ctx.actions.empty() && !ctx.connecting, "registration waits for password confirmation");
    f.click({500, 423});
    f.text("different-password");
    f.click({760, 485});
    check(ctx.actions.empty() && !ctx.connecting && ctx.worldError == "Passwords do not match.",
          "mismatched passwords never reach the server");
    f.text("temporary-test-only");
    f.click({760, 485});
    check(ctx.actions.size() == 1 && f.action("register", "TestMiner") &&
              ctx.actions.back().newName == "temporary-test-only",
          "matching passwords submit one registration");
    check(ctx.serverUrl == "http://127.0.0.1:18787", "registration keeps the chosen address and port");
    if (!std::getenv("PRISON_LOCAL_TEST") || std::getenv("PRISON_OFFICIAL"))
        return;
    Multiplayer network;
    Mine mine(f.game.data);
    Vec3 position;
    float yaw = 0;
    network.login(ctx, ctx.actions.back());
    ctx.actions.clear();
    auto travel = [&](Multiplayer& connection) {
        for (int i = 0; i < 600; ++i) {
            if (connection.update(ctx, f.ui, f.game, mine, position, yaw))
                return;
            if (!ctx.worldError.empty())
                throw std::runtime_error(ctx.worldError);
            SDL_Delay(10);
        }
        throw std::runtime_error("multiplayer timeout");
    };
    travel(network);
    check(ctx.online && !ctx.profile["mine"].asBool() && mine.solidAt({0,1,10}), "join shared plaza");
    while (mine.pendingChunks())
        mine.step();
    f.renderer.begin(1, mine.skyColor());
    f.renderer.world(mine, position + Vec3{0,1.62f,0}, 0, 0, 72);
    network.draw(ctx, f.renderer, ctx.player, false, 0, 0, .016f);
    f.renderer.beginUI();
    network.drawHub(f.renderer, mine, {position + Vec3{0,1.62f,0}, 0, 0, false}, 72);
    f.ui.draw();
    if (!f.screenshots.empty())
        f.renderer.screenshot(f.screenshots / "hub.png");
    auto boardView = [&] {
        const PlayerCamera camera{{0,3.2f,-3}, 0, 0, false};
        f.renderer.begin(1, mine.skyColor());
        f.renderer.world(mine, camera.eye, 0, 0, 72);
        f.renderer.beginUI();
        network.drawHub(f.renderer, mine, camera, 72);
        if (!f.screenshots.empty())
            f.renderer.screenshot(f.screenshots / "spawn-board.png");
        return f.readPixels();
    };
    const auto original = boardView();
    network.punchHub(f.ui, mine, {0,3.2f,-3}, 0, 0);
    check(boardView() != original, "punching the spawn board changes category");
    network.punchHub(f.ui, mine, {-19,3.2f,-1}, 0, 0);
    check(f.ui.menu() == "help", "punch the guide station for help");
    f.paint("spawn-help");
    f.text("crystals");
    check(f.game.state["_help_search"] == "crystals", "spawn opens searchable command help");
    f.open("");
    f.key(ctx.settings["inventory_key"].asInt());
    check(f.ui.menu() == "inventory", "spawn uses the regular inventory");
    f.open("");
    network.punchHub(f.ui, mine, {19, 3.2f, -1}, 0, 0);
    check(f.ui.menu() == "enchants" && !network.changingMine(), "spawn enchants open in place");
    f.paint("spawn-enchants");
    f.open("cosmetics");
    f.paint("account-cosmetics");
    f.click({560, 204});
    f.paint("account-skins");
    f.click({750, 204});
    f.paint("account-wings");
    f.click({700, 204});
    f.paint("account-tags");
    f.click({510, 298});
    check(f.action("equip", "tag") && ctx.actions.back().newName.empty(), "remove the starter tag");
    ctx.actions.clear();
    f.click({475, 245});
    f.paint("account-effects");
    f.open("");
    network.queue({"say", "look [item] [inv] here"});
    network.queue({"say","/mine"});
    travel(network);
    check(ctx.profile["mine"].asBool() && !mine.solidAt({0,1,10}), "private mine");
    check(std::any_of(ctx.messages.begin(), ctx.messages.end(), [](const ChatLine& line) {
        return line.share && line.text.find("[Prison Tool (P1)] [TestMiner's Inventory] here") != std::string::npos &&
               (*line.share)["inventory"].size() == 36 && !(*line.share)["item"]["lore"].empty();
    }), "chat shares a native pickaxe and inventory through the api");
    f.key(ctx.settings["inventory_key"].asInt());
    check(f.ui.menu() == "inventory", "private mine opens the regular inventory");
    f.key(SDLK_ESCAPE);
    f.key(ctx.settings["pickaxe_key"].asInt());
    check(f.ui.menu() == "pick", "private mine opens pickaxe upgrades");
    f.key(SDLK_ESCAPE);
    f.key(SDLK_SLASH);
    f.text("pets");
    f.key(SDLK_RETURN);
    check(f.action("command", "/pets"), "private mine routes gameplay commands to the game");
    ctx.actions.clear();
    auto mineOne = [&](Multiplayer& connection, float side) {
        const double before = f.game.state["blocks_mined"].asDouble();
        for (int i = 0; i < 600; ++i) {
            const bool walking = position.z > mine.maximum().z + .5f;
            connection.input(walking ? 1.f : 0.f, walking ? side : 0.f, false, !walking, -1.55f);
            connection.update(ctx, f.ui, f.game, mine, position, yaw);
            if (f.game.state["blocks_mined"].asDouble() > before) {
                connection.input(0, 0, false, false, 0);
                for (int x = mine.minimum().x; x <= mine.maximum().x; ++x)
                    for (int z = mine.minimum().z; z <= mine.maximum().z; ++z) {
                        Cell cell{x, mine.maximum().y, z};
                        if (mine.blockId(cell).empty()) return cell;
                    }
            }
            SDL_Delay(10);
        }
        throw std::runtime_error("server did not confirm a mined block");
    };
    const auto money = f.game.state["money"].asDouble();
    const auto tokens = f.game.state["tokens"].asDouble();
    const auto blocks = f.game.state["blocks_mined"].asDouble();
    const Cell target = mineOne(network, 0);
    check(f.game.state["_rampage_blocks"].asDouble() == 1 && f.game.state["_rush_blocks"].asInt() == 1 &&
              f.game.state["_blocks_per_minute"].asDouble() == 1 &&
              (f.game.state["money"].asDouble() > money || f.game.state["tokens"].asDouble() > tokens),
          "server streams direct mining rewards and streaks");
    network.queue({"say","/spawn"});
    travel(network);
    check(!ctx.profile["mine"].asBool(), "return to spawn");
    network.queue({"say", "/lb"});
    for (int i = 0; i < 500 && f.ui.menu() != "leaderboard"; ++i) {
        network.update(ctx, f.ui, f.game, mine, position, yaw);
        SDL_Delay(10);
    }
    check(f.ui.menu() == "leaderboard" && ctx.profile["leaderboard"]["blocks_mined"][0]["name"] == "TestMiner",
          "leaderboard ranks saved multiplayer blocks");
    f.paint("leaderboard");
    f.key(SDLK_ESCAPE);
    network.queue({"say", "/mine"});
    travel(network);
    check(mine.blockId(target).empty() && f.game.state["blocks_mined"].asDouble() == blocks + 1,
          "mine travel preserves the excavation and rewards");
    network.leave(ctx);
    check(!ctx.online && ctx.assets.isNull(), "clear account assets on disconnect");
    ctx.playing = false;
    f.game.newWorld(false);
    f.open("multiplayer");
    Multiplayer reconnect;
    reconnect.login(ctx, {"login", "TestMiner", "temporary-test-only"});
    for (int i = 0; i < 600 && !ctx.online; ++i) {
        reconnect.update(ctx, f.ui, f.game, mine, position, yaw);
        if (!ctx.worldError.empty())
            throw std::runtime_error(ctx.worldError);
        SDL_Delay(10);
    }
    check(ctx.online && f.game.state["blocks_mined"].asDouble() == blocks + 1,
          "login restores mining progress from server");
    reconnect.leave(ctx);
    f.open("multiplayer");
    Multiplayer owner;
    owner.login(ctx, {"register", "TestOwner", "temporary-test-only"});
    travel(owner);
    owner.queue({"say", "/mine add TestMiner"});
    owner.queue({"say", "/mine"});
    travel(owner);
    const int ownerWidth = mine.width();
    const auto ownerBlocks = f.game.state["blocks_mined"].asDouble();
    owner.leave(ctx);
    f.open("multiplayer");
    Multiplayer visitor;
    visitor.login(ctx, {"login", "TestMiner", "temporary-test-only"});
    travel(visitor);
    const auto home = f.game.state["mine_state"];
    visitor.queue({"say", "/mine go TestOwner"});
    travel(visitor);
    const Cell sharedTarget = mineOne(visitor, .35f);
    check(mine.width() == ownerWidth && f.game.state["total_prestige"].asInt64() == 0 &&
              f.game.state["blocks_mined"].asDouble() == blocks + 2,
          "visitor mines the owner's layout and earns personal credit");
    visitor.queue({"say", "/mine"});
    travel(visitor);
    check(f.game.state["mine_state"] == home && mine.blockId(target).empty() && mine.width() == ownerWidth,
          "returning home restores personal size and excavation");
    visitor.leave(ctx, &mine);
    f.open("multiplayer");
    Multiplayer returningOwner;
    returningOwner.login(ctx, {"login", "TestOwner", "temporary-test-only"});
    travel(returningOwner);
    returningOwner.queue({"say", "/mine"});
    travel(returningOwner);
    check(mine.width() == ownerWidth && mine.blockId(sharedTarget).empty() && !mine.blockId(target).empty() &&
              f.game.state["blocks_mined"].asDouble() == ownerBlocks,
          "owner sees visitor excavation without inheriting visitor credit or home excavation");
    returningOwner.leave(ctx, &mine);
}

void rendererChecks(Fixture& f) {
    Mine mine(f.game.data);
    mine.reset(0, 0, 1234);
    while (mine.resetting() || mine.pendingChunks())
        mine.step();
    // At 90 degrees, a block 1.25 units below this camera spans exactly 320 pixels.
    const Cell target{0, mine.maximum().y, 0};
    {
        check(mine.solid(target), "test block exists");
        auto fracture = [&](float progress) {
            f.renderer.begin(1);
            f.renderer.world(mine, {0, target.y + 1.75f, 0}, 0, -1.5707963f, 90);
            f.renderer.selection(target, progress);
            return f.readPixels();
        };
        const auto clean = fracture(0);
        const auto cracked = fracture(1);
        check(clean != cracked, "cracks appear on the selected face");
        for (int y = 0; y < 800; ++y)
            for (int x = 0; x < 1280; ++x) {
                const int p = (y * 1280 + x) * 4;
                if (x < 480 || x >= 800 || y < 240 || y >= 560)
                    check(clean[p] == cracked[p], "cracks stay inside the selected block");
            }
    }
    for (int y = mine.minimum().y; y <= mine.maximum().y; ++y)
        for (int z = mine.minimum().z; z <= mine.maximum().z; ++z)
            for (int x = mine.minimum().x; x <= mine.maximum().x; ++x)
                if ((x + y + z) % 4 == 0)
                    mine.dig({x, y, z});
    while (mine.pendingChunks())
        mine.step();
    auto compareTerrain = [&](const Mine& source, Vec3 eye, float yaw, float pitch, float fov) {
        f.renderer.begin(1);
        f.renderer.world(source, eye, yaw, pitch, fov);
        auto culled = f.readPixels();
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        // draw every face with the same camera as an independent visibility reference.
        glEnable(GL_ALPHA_TEST);
        glAlphaFunc(GL_GREATER, .5f);
        glBegin(GL_TRIANGLES);
        auto draw = [](const ChunkMesh& mesh) {
            for (const auto& vertex : mesh.vertices) {
                glColor3f(vertex.r, vertex.g, vertex.b);
                glTexCoord2f(vertex.u, vertex.v);
                glVertex3f(vertex.x, vertex.y, vertex.z);
            }
        };
        draw(source.shellMesh());
        for (const auto& chunk : source.chunks())
            draw(chunk);
        glEnd();
        glDisable(GL_ALPHA_TEST);
        check(culled == f.readPixels(), "terrain culling removed a visible face");
    };
    compareTerrain(mine, {0, 3, 18}, 0, -.3f, 72);
    compareTerrain(mine, {0, 3, 18}, 3.14159265f, 0, 72);
    check(f.renderer.stats().culledChunks > 0 && f.renderer.stats().terrainDraws == 1,
          "looking away must only submit the surrounding shell");
    compareTerrain(mine, {0, -3, 0}, 0, -.3f, 72);
    compareTerrain(mine, {12, -.5f, 12}, -1.57f, -.6f, 50);
    compareTerrain(mine, {-12, 1, 0}, 1.57f, -.4f, 120);
    compareTerrain(mine, {0, 25, 0}, 0, -1.48f, 72);
    compareTerrain(mine, {0, -3, 0}, 1.2f, .8f, 72);
    compareTerrain(mine, {0, 1, -13}, 3.14159265f, -.1f, 72);
    mine.dig({0, mine.maximum().y, 0});
    while (mine.pendingChunks())
        mine.step();
    compareTerrain(mine, {0, 3, 18}, 0, -.3f, 72);
    check(f.renderer.stats().terrainUploads > 0, "visible mining edits must update their gpu mesh");
    compareTerrain(mine, {0, 3, 18}, 0, -.3f, 72);
    check(f.renderer.stats().terrainUploads == 0, "unchanged terrain must reuse its gpu buffers");
    const auto rankA = f.readPixels();
    mine.setRank(1);
    compareTerrain(mine, {0, 3, 18}, 0, -.3f, 72);
    check(f.renderer.stats().terrainUploads == 0 && f.readPixels() != rankA,
          "rank change recolours existing buffers without mesh uploads");
    mine.setRank(0);
    compareTerrain(mine, {0, 3, 18}, 0, -.3f, 72);
    check(f.renderer.stats().terrainUploads == 0 && f.readPixels() == rankA,
          "restoring the original rank reproduces its textures");
    mine.reset(1, 0, 4321);
    while (mine.resetting() || mine.pendingChunks())
        mine.step();
    compareTerrain(mine, {0, 3, 18}, 0, -.3f, 72);
    Mine other(f.game.data);
    other.reset(16, 0, 72);
    while (other.resetting() || other.pendingChunks())
        other.step();
    compareTerrain(other, {0, 3, 18}, 0, -.3f, 72);
    check(f.renderer.stats().terrainUploads > 0, "a different mine must replace cached terrain");
    Mine replacement(f.game.data);
    replacement.reset(6, 0, 4321);
    while (replacement.resetting() || replacement.pendingChunks())
        replacement.step();
    compareTerrain(replacement, {0, 3, 18}, 0, -.3f, 72);
    compareTerrain(mine, {0, 3, 18}, 0, -.3f, 72);

    auto settings = defaultSettings();
    auto pickaxe = item("pickaxe");
    auto toolIcon = [&](int tier, bool enchanted) {
        f.renderer.begin(1);
        f.renderer.beginUI();
        auto tool = pickaxe;
        tool["enchanted"] = enchanted;
        f.renderer.item({0, 0, 160, 160}, tool, tier);
        return f.readPixels();
    };
    if (!f.screenshots.empty()) {
        f.renderer.begin(1);
        f.renderer.beginUI();
        f.renderer.item({40, 40, 128, 128}, item("liquid_xp"));
        f.renderer.item({200, 40, 128, 128}, item("rename_token"));
        f.renderer.screenshot(f.screenshots / "xp-and-tag.png");
    }
    const auto plainTool = toolIcon(0, false);
    const auto enchantedTool = toolIcon(7, true);
    const int handle = ((799 - 115) * 1280 + 45) * 4;
    check(plainTool != enchantedTool && plainTool[handle] > 60 && plainTool[handle] < plainTool[handle + 1] &&
              plainTool[handle + 1] < plainTool[handle + 2] &&
              std::equal(plainTool.begin() + handle, plainTool.begin() + handle + 3,
                         enchantedTool.begin() + handle),
          "the steel handle keeps its cool gray shades while prestige and glint recolor the head");
    auto held = [&](const Value& value) {
        f.renderer.begin(1);
        f.renderer.held(value, 3, settings, 0);
        return f.readPixels();
    };
    auto first = held(pickaxe);
    if (!f.screenshots.empty())
        f.renderer.screenshot(f.screenshots / "held-pickaxe.png");
    check(f.renderer.stats().heldUploads == 1, "held geometry must upload on first use");
    check(first == held(pickaxe) && f.renderer.stats().heldUploads == 0,
          "cached held geometry must preserve the image without another upload");
    settings["tool_angle"] = 30;
    check(first != held(pickaxe) && f.renderer.stats().heldUploads == 0,
          "changing hand view must rotate the cached model");
    if (!f.screenshots.empty())
        f.renderer.screenshot(f.screenshots / "cached-pickaxe.png");
    auto enchantedPick = pickaxe;
    enchantedPick["enchanted"] = true;
    settings["tool_angle"] = 90;
    f.renderer.begin(1);
    f.renderer.held(enchantedPick, 7, settings, 0);
    const auto recolored = f.readPixels();
    const int shaft = ((799 - 737) * 1280 + 975) * 4;
    check(first != recolored && first[shaft] > 60 && first[shaft] < first[shaft + 2] &&
              std::equal(first.begin() + shaft, first.begin() + shaft + 3, recolored.begin() + shaft),
          "held steel handle must ignore prestige and glint");
    auto crystal = item("crystal");
    crystal["tier"] = 4;
    held(crystal);
    check(f.renderer.stats().heldUploads == 1, "switching held items must replace cached geometry");

    auto pet = item("pet");
    pet["pet_type"] = "sheep";
    pet["tier_id"] = "common";
    f.renderer.begin(1);
    f.renderer.beginUI();
    float petX = 0;
    for (const auto* dye : {"#ed635a", "#459aff", "#71ea5b", "#a875ee", "#ffeea3", "#ffffff"}) {
        auto dyed = pet;
        dyed["pet_color"] = dye;
        f.renderer.item({petX, 0, 200, 200}, dyed);
        f.renderer.item({petX + 80, 210, 40, 40}, dyed);
        petX += 200;
    }
    const auto palette = f.readPixels();
    if (!f.screenshots.empty())
        f.renderer.screenshot(f.screenshots / "pet-colors.png");
    constexpr int nextPet = 200 * 4;
    const auto fur = ((799 - 50) * 1280 + 100) * 4;
    check(palette[fur] > palette[fur + 2] && palette[fur + nextPet] < palette[fur + nextPet + 2],
          "fur must follow the chosen red and blue pet colors");
    const auto eye = ((799 - 94) * 1280 + 35) * 4;
    check(palette[eye] > 150 && std::equal(palette.begin() + eye, palette.begin() + eye + 3,
                                           palette.begin() + eye + nextPet),
          "eye highlights must stay bright across pet colors");
    for (const auto& value : {pickaxe, pet, Value()})
        for (float angle : {30.f, 90.f})
            for (float swing : {0.f, .35f}) {
                settings["tool_angle"] = angle;
                settings["left_handed"] = false;
                f.renderer.begin(1);
                f.renderer.held(value, 3, settings, swing);
                const auto right = f.readPixels();
                settings["left_handed"] = true;
                f.renderer.begin(1);
                f.renderer.held(value, 3, settings, swing);
                const auto left = f.readPixels();
                std::size_t differences = 0;
                // mirrored interpolation can round a color channel one value differently.
                for (int y = 0; y < 800; ++y)
                    for (int x = 0; x < 1280; ++x)
                        for (int channel = 0; channel < 3; ++channel)
                            if (std::abs(int(left[(y * 1280 + x) * 4 + channel]) -
                                         int(right[(y * 1280 + 1279 - x) * 4 + channel])) > 1)
                                ++differences;
                check(differences < 80, "left hand must mirror the full right-hand image and swing");
            }
    settings["tool_angle"] = 90;
    held(pickaxe);
    if (!f.screenshots.empty())
        f.renderer.screenshot(f.screenshots / "left-hand-pickaxe.png");
    settings["left_handed"] = false;
    const auto plainHeld = held(pickaxe);
    f.renderer.begin(1);
    const auto clear = f.readPixels();
    f.renderer.beginUI();
    f.renderer.mineHologram(mine, {-3.8f, 4.9f, 18}, 0, 0, 72, 1);
    const auto label = f.readPixels();
    f.renderer.held(pickaxe, 3, settings, 0);
    const auto overLabel = f.readPixels();
    int overlap = 0;
    for (std::size_t i = 0; i < plainHeld.size(); i += 4)
        if (std::memcmp(plainHeld.data() + i, clear.data() + i, 3) != 0 &&
            std::memcmp(label.data() + i, clear.data() + i, 3) != 0) {
            ++overlap;
            check(std::memcmp(plainHeld.data() + i, overLabel.data() + i, 3) == 0,
                  "held item must cover previously drawn world labels");
        }
    check(overlap > 10, "hologram overlap fixture must intersect held geometry");
    if (!f.screenshots.empty())
        f.renderer.screenshot(f.screenshots / "held-over-label.png");

    auto fonts = [&](bool flushEach) {
        f.renderer.begin(1);
        f.renderer.beginUI();
        for (int size = 9; size <= 24; ++size) {
            f.renderer.text(10, (size - 9) * 30, "glyph cache: 123 café", {1, .7f, .3f, 1}, size);
            if (flushEach)
                f.renderer.flush();
        }
        return f.readPixels();
    };
    check(fonts(false) == fonts(true),
          "font cache eviction must flush pending text before deleting an atlas");

    f.fresh();
    f.context.settings = defaultSettings();
    f.open("itemviewer");
    for (bool left : {false, true}) {
        f.context.settings["left_handed"] = left;
        f.renderer.begin(1);
        f.renderer.world(mine, {0, 3, 18}, 0, -.3f, 72);
        const auto empty = f.readPixels();
        f.renderer.held(pickaxe, 3, f.context.settings, 0);
        const auto heldImage = f.readPixels();
        f.renderer.beginUI();
        f.ui.draw();
        const auto viewer = f.readPixels();
        int heldPixels = 0, visiblePixels = 0;
        for (int y = 80; y < 500; ++y)
            for (int x = 0; x < 1280; ++x) {
                const int i = (y * 1280 + x) * 4;
                if (std::memcmp(empty.data() + i, heldImage.data() + i, 3) != 0) {
                    ++heldPixels;
                    visiblePixels += std::memcmp(viewer.data() + i, heldImage.data() + i, 3) == 0;
                }
            }
        check(heldPixels > 100 && visiblePixels > heldPixels * .9,
              "item viewer keeps the actual held pickaxe visible in either hand");
        if (!f.screenshots.empty())
            f.renderer.screenshot(f.screenshots / (left ? "viewer-left.png" : "viewer-right.png"));
    }

    auto clippedText = [&](bool flushEach) {
        f.renderer.begin(1);
        f.renderer.beginUI();
        for (int i = 0; i < 100; ++i) {
            if (i % 3)
                f.renderer.clip({20, 30, 270, 160});
            else
                f.renderer.unclip();
            float y = 20.f + (i % 12) * 16;
            f.renderer.rect({10, y, 360, 18}, {.1f, .2f, .4f, .4f});
            f.renderer.text(10, y, "clipped text: 0123456789 abcdefghijklmnopqrstuvwxyz", {1, .8f, .5f, 1},
                            13);
            if (flushEach)
                f.renderer.flush();
        }
        f.renderer.unclip();
        return f.readPixels();
    };
    check(clippedText(false) == clippedText(true),
          "overflowing a ui batch must preserve clipping and translucent draw order");
}
} // namespace

int main(int argc, char** argv) {
    try {
        Data data;
        data.load(argc > 1 ? argv[1] : PRISON_RESOURCE_DIR);
        Sdl sdl;
        Fixture fixture(data, argc > 2 ? argv[2] : "");
        if (std::getenv("PRISON_LOCAL_TEST")) {
            multiplayerChecks(fixture);
            std::cout << "multiplayer checks passed\n";
            return 0;
        }
        playerViews(fixture);
        rankRewards(fixture);
        enchants(fixture);
        inventory(fixture);
        binAndDaily(fixture);
        navigation(fixture);
        milestones(fixture);
        combineCrystals(fixture);
        filtersAndCurrencies(fixture);
        storage(fixture);
        focusLoss(fixture);
        settings(fixture);
        tutorial(fixture);
        chatAndWorlds(fixture);
        helpMenu(fixture);
        feedbackAndMultipliers(fixture);
        progression(fixture);
        devtools(fixture);
        itemTooltips(fixture);
        miningHover(fixture);
        rampageHud(fixture);
        bossViews(fixture);
        savedHud(fixture);
        rendererChecks(fixture);
        quarryArt(fixture);
        discoveryViews(fixture);
        multiplayerChecks(fixture);
        std::cout << "ui regression checks passed\n";
    } catch (const std::exception& error) {
        std::cerr << "ui regression failure: " << error.what() << '\n';
        return 1;
    }
}
