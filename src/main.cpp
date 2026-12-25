#include "mine_session.hpp"
#include "prison/multiplayer.hpp"
#include "prison/bombs.hpp"
#include "prison/bosses.hpp"
#include "prison/companion.hpp"
#include "prison/game.hpp"
#include "prison/help.hpp"
#include "prison/quarry.hpp"
#include "prison/rewards.hpp"
#include "prison/save.hpp"
#include "prison/settings.hpp"
#include "prison/sound.hpp"
#include "prison/ui.hpp"
#include "prison/world.hpp"
#include <SDL.h>
#include <chrono>
#include <cstdlib>
#include <deque>
#include <future>
#include <iostream>
#include <limits>
#include <numeric>
#include <thread>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
namespace prison {
namespace {
using Clock = std::chrono::steady_clock;
void traceStartup(const char* phase) {
    if (std::getenv("PRISON_TRACE_STARTUP"))
        std::cerr << "startup: " << phase << '\n';
}
struct Options {
    std::filesystem::path assets, saveDir = SaveStore::defaultDirectory(), screenshot, import;
    std::vector<std::string> commands;
    std::string load, stress, menu;
    bool headless = false, newWorld = false, dev = false, noVsync = false;
    int frames = 0, iterations = 1000, width = 1280, height = 800;
};
std::filesystem::path discoverResources(const char* exe) {
    auto base = std::filesystem::absolute(exe).parent_path();
#ifdef __APPLE__
    // use dyld so command-line resource lookup does not initialize cocoa.
    std::uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::vector<char> executablePath(size);
    if (_NSGetExecutablePath(executablePath.data(), &size) != 0)
        throw std::runtime_error("Cannot locate executable");
    base = std::filesystem::canonical(executablePath.data()).parent_path();
#else
    if (char* executableDirectory = SDL_GetBasePath()) {
        base = executableDirectory;
        SDL_free(executableDirectory);
    }
#endif
    std::vector<std::filesystem::path> paths = {base, base / "../Resources", base / "../share/prisoncpp"};
    for (const auto& p : paths)
        if (std::filesystem::is_regular_file(p / "resources.txt"))
            return std::filesystem::weakly_canonical(p);
    throw std::runtime_error("Cannot locate resources.txt; reinstall the client or use --assets PATH");
}
Options parse(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto value = [&]() {
            if (++i >= argc)
                throw std::runtime_error("Missing value for " + a);
            return std::string(argv[i]);
        };
        if (a == "--assets")
            o.assets = value();
        else if (a == "--save-dir")
            o.saveDir = value();
        else if (a == "--load")
            o.load = value();
        else if (a == "--import")
            o.import = value();
        else if (a == "--command")
            o.commands.push_back(value());
        else if (a == "--headless")
            o.headless = true;
        else if (a == "--new")
            o.newWorld = true;
        else if (a == "--dev")
            o.dev = true;
        else if (a == "--no-vsync")
            o.noVsync = true;
        else if (a == "--frames")
            o.frames = std::clamp(std::stoi(value()), 1, 100000);
        else if (a == "--iterations")
            o.iterations = std::clamp(std::stoi(value()), 1, 1000000);
        else if (a == "--stress")
            o.stress = value();
        else if (a == "--screenshot")
            o.screenshot = value();
        else if (a == "--menu")
            o.menu = value();
        else if (a == "--width")
            o.width = std::clamp(std::stoi(value()), 640, 3840);
        else if (a == "--height")
            o.height = std::clamp(std::stoi(value()), 480, 2160);
        else if (a == "--help") {
            std::cout << "prisontest [--assets PATH] [--save-dir PATH] [--new --dev] [--load ID]\n  --import "
                         "FILE  --command TEXT  --headless  --stress mine|resetmine|rankup|prestige\n  "
                         "--iterations N  --frames N  --screenshot FILE  --menu PAGE  --no-vsync\n";
            std::exit(0);
        } else
            throw std::runtime_error("Unknown option: " + a);
    }
    if (o.assets.empty()) {
        traceStartup("locating client resources");
        o.assets = discoverResources(argv[0]);
    }
    o.saveDir = std::filesystem::absolute(o.saveDir);
    return o;
}
struct SdlLifetime {
    SdlLifetime() {
        SDL_SetMainReady();
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER) != 0)
            throw std::runtime_error(SDL_GetError());
    }
    ~SdlLifetime() {
        SDL_Quit();
    }
};
struct WindowDeleter {
    void operator()(SDL_Window* p) const {
        SDL_DestroyWindow(p);
    }
};
Json capture(Game& game, Mine& mine, Vec3 position, float yaw, float pitch) {
    game.state["mine_state"] = mine.snapshot();
    Json p;
    p["x"] = position.x;
    p["y"] = position.y;
    p["z"] = position.z;
    p["yaw"] = yaw;
    p["pitch"] = pitch;
    game.state["native_player"] = p;
    return game.snapshot();
}
Json stress(Game& game, Mine& mine, const std::string& type, int iterations) {
    std::vector<double> times;
    times.reserve(iterations);
    finishReset(mine);
    auto begin = Clock::now();
    for (int i = 0; i < iterations; ++i) {
        auto frame = Clock::now();
        if (type == "resetmine") {
            mine.reset(i % 26, game.state["total_prestige"].asInt64(), 1234 + i);
            finishReset(mine);
        } else if (type == "rankup") {
            mine.setRank(0);
            game.state["rank_index"] = 0;
            game.state["rank_name"] = "A";
            game.state["money"] = 9e33;
            auto result = game.rankUp(true);
            if (!result.ok)
                throw std::runtime_error(result.message);
            mine.setProgress(game.state["rank_index"].asInt(), game.state["total_prestige"].asInt64());
        } else if (type == "prestige") {
            game.state["rank_index"] = 25;
            game.state["rank_name"] = "Z";
            game.state["prestige_level"] = 0;
            game.state["money"] = 9e33;
            auto result = game.prestige(true);
            if (!result.ok)
                throw std::runtime_error(result.message);
            if (result.resetMine) {
                mine.reset(25, game.state["total_prestige"].asInt64());
                finishReset(mine);
            } else
                mine.setProgress(25, game.state["total_prestige"].asInt64());
        } else if (type == "mine") {
            Cell cell;
            if (!mine.nextTarget(cell)) {
                mine.reset(game.state["rank_index"].asInt(), game.state["total_prestige"].asInt64());
                finishReset(mine);
                mine.nextTarget(cell);
            }
            auto block = mine.dig(cell);
            if (!block.empty())
                game.mineBlock(block, false, false);
            mine.step(2048, 2);
        } else {
            throw std::runtime_error("Unknown stress type");
        }
        times.push_back(std::chrono::duration<double, std::milli>(Clock::now() - frame).count());
    }
    std::sort(times.begin(), times.end());
    Json result;
    result["type"] = type;
    result["iterations"] = iterations;
    result["elapsed_ms"] = std::chrono::duration<double, std::milli>(Clock::now() - begin).count();
    result["p50_ms"] = times[times.size() / 2];
    result["p95_ms"] = times[std::min(times.size() - 1, times.size() * 95 / 100)];
    result["max_ms"] = times.back();
    return result;
}
int run(const Options& options) {
    Data data;
    traceStartup("loading game data");
    data.load(options.assets);
    traceStartup("creating game");
    Game game(data);
    traceStartup("creating mine");
    Mine mine(data);
    Bombs bombs;
    PetCompanion companion;
    RewardQueue procJobs;
    traceStartup("opening save directory");
    SaveStore saves(options.saveDir);
    UiContext ctx;
    auto setWorldName = [&](const Json& slot) {
        ctx.worldName = slot.isObject() && slot["name"].isString()
                            ? SaveStore::worldName(slot["name"].asString()) : "";
        if (ctx.worldName.empty())
            ctx.worldName = "Unnamed world";
    };
    std::string loadId = options.load;
    if (!options.import.empty()) {
        auto imported = saves.importFile(options.import);
        loadId = imported["slot"]["id"].asString();
        std::cout << "Imported world: " << loadId << '\n';
        if (options.headless)
            return 0;
    }
    if (!loadId.empty()) {
        auto envelope = saves.load(loadId);
        game.loadSnapshot(envelope["state"]);
        setWorldName(envelope["slot"]);
    } else
        game.newWorld(options.dev);
    startMine(mine, game);
    if (!procJobs.restore(game.state["native_reward_jobs"], mine))
        throw std::runtime_error("Invalid pending mining rewards in save.");
    if (options.headless) {
        traceStartup("finishing mine reset");
        finishReset(mine);
        traceStartup("restoring mining rewards");
        while (!procJobs.empty())
            procJobs.step(game, mine);
        traceStartup("running headless commands");
        for (const auto& cmd : options.commands) {
            auto result = game.command(cmd);
            std::cout << (result.ok ? "OK " : "ERROR ") << result.message << '\n';
            if (!result.ok)
                return 2;
            if (result.resetMine) {
                configureMine(mine, game);
                mine.reset(game.state["rank_index"].asInt(), game.state["total_prestige"].asInt64());
                finishReset(mine);
            } else
                mine.setProgress(game.state["rank_index"].asInt(), game.state["total_prestige"].asInt64());
        }
        if (!options.stress.empty())
            std::cout << jsonText(stress(game, mine, options.stress, options.iterations)) << '\n';
        std::cout << "state blocks=" << game.state["blocks_mined"] << " rank=" << game.state["rank_name"]
                  << " pick=" << game.state["pick_level"] << '\n';
        return 0;
    }
    SdlLifetime sdl;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    std::unique_ptr<SDL_Window, WindowDeleter> window(
        SDL_CreateWindow("prisontest", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, options.width,
                         options.height, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE));
    if (!window)
        throw std::runtime_error(SDL_GetError());
    SDL_SetWindowMinimumSize(window.get(), 640, 480);
    auto icon = loadImage(data.root / "ui/prisontest_icon.png");
    SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormatFrom(icon.pixels.data(), icon.width, icon.height, 32,
                                                              icon.width * 4, SDL_PIXELFORMAT_RGBA32);
    if (surface) {
        SDL_SetWindowIcon(window.get(), surface);
        SDL_FreeSurface(surface);
    }
    Renderer renderer(window.get(), data);
    if (options.noVsync)
        SDL_GL_SetSwapInterval(0);
    SoundManager audio(data.root);
    ctx.playSound = [&](ActionSound cue) {
        audio.play(cue, ctx.settings.get("master_volume", 1).asFloat());
    };
    const char* helpEndpoint = std::getenv("PRISON_HELP_URL");
    HelpUpdates help(data, options.saveDir.parent_path() / "help-cache.json",
                     helpEndpoint ? helpEndpoint : "", options.assets / "certs/ca-bundle.crt");
    const auto settingsPath = options.saveDir.parent_path() / "settings.json";
    ctx.settings = loadSettings(settingsPath);
    if (ctx.settings.get("fullscreen", false).asBool())
        SDL_SetWindowFullscreen(window.get(), SDL_WINDOW_FULLSCREEN_DESKTOP);
    if (options.noVsync)
        ctx.settings["vsync"] = false;
    SDL_GL_SetSwapInterval(ctx.settings.get("vsync", true).asBool() ? 1 : 0);
    ctx.buildHash = PRISON_BUILD_HASH;
    auto refreshWorlds = [&] {
        ctx.worlds = Json(::Json::arrayValue);
        for (const auto& slot : saves.list())
            ctx.worlds.append(slot);
    };
    refreshWorlds();
    ctx.playing = options.newWorld || !loadId.empty();
    ctx.worldId = loadId;
    UI ui(game, renderer, ctx);
    Multiplayer multiplayer;
    auto awayFromHome = [&] {
        return ctx.online && (!ctx.profile["mine"].asBool() || ctx.profile["visit"].isObject());
    };
    auto inHub = [&] { return ctx.online && !ctx.profile["mine"].asBool(); };
    if (ctx.playing || options.menu == "multiplayer")
        ui.open(options.menu);
    else
        ui.open("title");
    float yardTime = 0, lower = 0;
    WalkCycle walk;
    ViewMode view = ViewMode::First;
    Json shownItem;
    int shownTier = 0, shownSlot = -1;
    Vec3 position = mine.spawn();
    Vec3 velocity{};
    float yaw = 0, pitch = -.25f, vertical = 0;
    bool grounded = false, focused = true, running = true;
    float damage = 0, swing = 0, digSoundDelay = 0;
    Cell target{}, golden{};
    std::uint64_t goldenGeneration = 0;
    bool held = false;
    double saveTime = 0, autoProgressDelay = 0;
    std::uint64_t generation = mine.generation();
    std::future<Json> saving;
    auto restorePlayer = [&]() {
        companion.clear();
        mine.setBoss(game.state["boss"]);
        position = mine.spawn();
        velocity = {};
        vertical = 0;
        yaw = 0;
        pitch = -.25f;
        const auto& p = game.state["native_player"];
        if (p.isObject() && p["x"].isNumeric() && p["y"].isNumeric() && p["z"].isNumeric()) {
            Vec3 saved{p["x"].asFloat(), p["y"].asFloat(), p["z"].asFloat()};
            const auto confined = mine.confinePlayer(saved);
            if (saved.x == confined.x && saved.y == confined.y && saved.z == confined.z &&
                saved.y < mine.maximum().y + 50) {
                position = saved;
                yaw = p["yaw"].isNumeric() && std::isfinite(p["yaw"].asDouble())
                          ? std::clamp(p["yaw"].asFloat(), -100.f, 100.f)
                          : 0;
                pitch = p["pitch"].isNumeric() && std::isfinite(p["pitch"].asDouble())
                            ? std::clamp(p["pitch"].asFloat(), -1.48f, 1.48f)
                            : -.25f;
            }
        }
        if (!mine.spaceFree(position, .3f, 1.8f))
            position = mine.spawn();
    };
    restorePlayer();
    auto save = [&](bool async) {
        if (!ctx.playing)
            return;
        if (ctx.online) {
            saveTime = 0;
            return;
        }
        if (saving.valid()) {
            auto saved = saving.get();
            ctx.worldId = saved["slot"]["id"].asString();
        }
        game.state["native_reward_jobs"] = procJobs.snapshot(mine);
        Json snapshot = capture(game, mine, position, yaw, pitch);
        if (ctx.worldId.empty()) {
            const auto stamp = std::chrono::duration_cast<std::chrono::microseconds>(
                                   std::chrono::system_clock::now().time_since_epoch())
                                   .count();
            ctx.worldId = "world-" + std::to_string(stamp);
            while (std::filesystem::exists(saves.directory() / (ctx.worldId + ".json")))
                ctx.worldId += "-1";
        }
        std::string id = ctx.worldId, name = ctx.worldName;
        if (async)
            saving = std::async(std::launch::async,
                                [&saves, id, name, snapshot]() { return saves.save(id, name, snapshot); });
        else
            ctx.worldId = saves.save(id, name, snapshot)["slot"]["id"].asString();
        saveTime = 0;
    };
    auto reset = [&]() {
        if (awayFromHome()) {
            ctx.say("Return to /mine to reset your mine.");
            return;
        }
        companion.clear();
        game.state["boss"]["active"] = false;
        game.state["boss"]["remaining"] = 0;
        configureMine(mine, game);
        mine.reset(game.state["rank_index"].asInt(), game.state["total_prestige"].asInt64());
        position = mine.spawn();
        yaw = mine.spawnYaw();
        pitch = -.25f;
        damage = 0;
        held = false;
        velocity = {};
        vertical = 0;
    };
    auto apply = [&](const Result& r) {
        ui.apply(r);
        if (ctx.online) return;
        if (awayFromHome()) {
            if (r.resetMine) {
                game.state.removeMember("mine_state");
                game.state.removeMember("native_player");
                game.state.removeMember("native_reward_jobs");
            } else if (r.ok && game.state["mine_state"].isMember("rank_index")) {
                auto& home = game.state["mine_state"];
                home["rank_index"] = game.state["rank_index"];
                home["total_prestige"] = game.state["total_prestige"];
            }
            return;
        }
        if (r.resetMine)
            reset();
        else if (r.ok) {
            configureMine(mine, game);
            mine.setProgress(game.state["rank_index"].asInt(), game.state["total_prestige"].asInt64());
        }
    };
    for (const auto& command : options.commands)
        apply(game.command(command));
    if (ctx.playing && !options.stress.empty())
        apply(game.command("/test stress " + options.stress));
    auto summonBoss = [&](bool development) {
        if (!game.spawnBoss(development))
            return false;
        mine.setBoss(game.state["boss"]);
        if (!mine.spaceFree(position, .3f, 1.8f)) {
            position = mine.spawn();
            velocity = {};
            vertical = 0;
        }
        return true;
    };
    auto reward = [&](const std::string& block, Cell origin, bool manual) {
        // pause new procs when the queue is full, but keep direct mining responsive.
        auto result = game.mineBlock(block, manual && procJobs.size() < 61, manual);
        if (result.ok)
            game.recordShaftMining(1);
        for (const auto& proc : result.procs)
            procJobs.enqueue(game, mine, proc, origin, result.context);
        if (!result.bossMessage.empty()) {
            ctx.say(result.bossMessage);
            mine.setBoss(game.state["boss"]);
        }
        if (result.ok && manual && mine.resetRemaining() < 0 && summonBoss(false))
            ctx.say(game.state["boss"]["label"].asString() +
                    " awakened. Each block you break with your pickaxe deals 1 damage.");
    };
    Clock::time_point last = Clock::now();
    std::vector<double> frameTimes;
    if (options.frames)
        frameTimes.reserve(options.frames);
    int frame = 0;
    bool lastCapture = false;
    while (running) {
        help.tick();
        auto now = Clock::now();
        const double elapsed = std::max(0.0, std::chrono::duration<double>(now - last).count());
        const double dt = std::min(elapsed, .1);
        last = now;
        bool capture = ctx.playing && !ui.capturesInput() && focused;
        if (capture != lastCapture) {
            SDL_SetRelativeMouseMode(capture ? SDL_TRUE : SDL_FALSE);
            held = false;
            lastCapture = capture;
        }
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_DROPFILE) {
                if (!ctx.playing && event.drop.file &&
                    (ui.menu() == "title" || ui.menu() == "worlds" || ui.menu() == "import")) {
                    ctx.actions.push_back({"import", event.drop.file});
                    ui.open("import");
                }
                SDL_free(event.drop.file);
                continue;
            }
            if (event.type == SDL_QUIT) {
                running = false;
                continue;
            }
            if (event.type == SDL_WINDOWEVENT) {
                if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
                    focused = false;
                else if (event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED)
                    focused = true;
                ui.event(event);
                continue;
            }
            if (!focused)
                continue;
            bool gameInput = ctx.playing && !ui.capturesInput() && !mine.resetting();
            if (gameInput && event.type == SDL_KEYDOWN && !event.key.repeat && event.key.keysym.sym == SDLK_F5) {
                view = view == ViewMode::First ? ViewMode::Rear :
                       view == ViewMode::Rear ? ViewMode::Front : ViewMode::First;
                continue;
            }
            if (gameInput && event.type == SDL_MOUSEMOTION) {
                const float sensitivity = .0025f * ctx.settings["mouse_sensitivity"].asFloat();
                yaw -= event.motion.xrel * sensitivity;
                pitch = std::clamp(pitch - event.motion.yrel * sensitivity, -1.48f, 1.48f);
            }
            if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT)
                held = false;
            if (gameInput && inHub() && event.type == SDL_MOUSEBUTTONDOWN &&
                event.button.button == SDL_BUTTON_LEFT) {
                held = true;
                swing = .01f;
                multiplayer.punchHub(ui, mine, position + Vec3{0, ctx.player.eyeHeight(), 0}, yaw, pitch);
                continue;
            }
            if (gameInput && event.type == SDL_MOUSEBUTTONDOWN) {
                if (event.button.button == SDL_BUTTON_LEFT) {
                    held = true;
                    int index = game.state.get("selected_hotbar_index", 0).asInt();
                    auto id = game.state["inventory_slots"][index].get("id", "").asString();
                    if (id != "pickaxe" && id != "minebomb")
                        apply(game.activateHeld(index, true));
                }
                int selected = game.state.get("selected_hotbar_index", 0).asInt();
                bool bombClick = event.button.button == SDL_BUTTON_LEFT &&
                                 game.state["inventory_slots"][selected].get("id", "") == "minebomb";
                if (event.button.button == SDL_BUTTON_RIGHT || bombClick) {
                    const Vec3 eye = position + Vec3{0, ctx.player.eyeHeight(), 0},
                               dir{-std::sin(yaw) * std::cos(pitch), std::sin(pitch),
                                   -std::cos(yaw) * std::cos(pitch)};
                    int index = selected;
                    auto item = game.state["inventory_slots"][index];
                    if (item.get("id", "") == "minebomb") {
                        if (inHub())
                            continue;
                        if (ctx.online) {
                            game.submit("bomb", {});
                            continue;
                        }
                        auto result = bombs.launch(mine, game, eye, dir, item.get("tier", 1).asInt());
                        if (result.ok) {
                            int count = item.get("count", 1).asInt() - 1;
                            if (count <= 0)
                                game.state["inventory_slots"][index] = Json();
                            else
                                game.state["inventory_slots"][index]["count"] = count;
                        } else
                            ui.apply(result);
                    } else
                        apply(game.activateHeld(index, false));
                }
            }
            if (gameInput && event.type == SDL_MOUSEWHEEL) {
                int slot = game.state.get("selected_hotbar_index", 0).asInt();
                game.state["selected_hotbar_index"] = (slot - event.wheel.y % 9 + 9) % 9;
            }
            if (gameInput && event.type == SDL_KEYDOWN && event.key.keysym.sym >= SDLK_1 &&
                event.key.keysym.sym <= SDLK_9)
                game.state["selected_hotbar_index"] = int(event.key.keysym.sym - SDLK_1);
            ui.event(event);
        }
        if (ui.capturesInput() || !focused) {
            held = false;
            damage = 0;
            if (!ctx.online) {
                velocity = {};
                vertical = 0;
            }
        }
        auto actions = std::move(ctx.actions);
        ctx.actions.clear();
        for (const auto& action : actions) {
            try {
                if (action.kind == "login" || action.kind == "register") {
                    multiplayer.login(ctx, action);
                } else if (action.kind == "equip" || action.kind == "say") {
                    if (game.inShaft() && action.value.rfind("/mine go ", 0) == 0)
                        ctx.say("Leave the shaft before visiting another mine.");
                    else
                        multiplayer.queue(action);
                } else if (action.kind == "quit") {
                    save(false);
                    ctx.actions.clear();
                    running = false;
                    break;
                } else if (action.kind == "new") {
                    save(false);
                    ctx.actions.clear();
                    procJobs.clear();
                    bombs.clear();
                    game.newWorld(ctx.settings.get("new_devmode", false).asBool());
                    mine.takePocketDrops(std::numeric_limits<int>::max());
                    ctx.worldId = "";
                    ctx.worldName = action.value;
                    ctx.playing = true;
                    reset();
                    ui.open("");
                    break;
                } else if (action.kind == "load") {
                    save(false);
                    auto envelope = saves.load(action.value);
                    game.loadSnapshot(envelope["state"]);
                    ctx.actions.clear();
                    ctx.worldId = action.value;
                    setWorldName(envelope["slot"]);
                    ctx.playing = true;
                    startMine(mine, game);
                    restorePlayer();
                    generation = mine.generation();
                    procJobs.clear();
                    bombs.clear();
                    if (!procJobs.restore(game.state["native_reward_jobs"], mine))
                        ui.apply({false, "Invalid pending mining rewards in save."});
                    ui.open("");
                    break;
                } else if (!ctx.playing && (action.kind == "rename_world" || action.kind == "delete_world")) {
                    if (action.kind == "rename_world")
                        saves.renameWorld(action.value, action.newName);
                    else
                        saves.deleteWorld(action.value);
                    refreshWorlds();
                    ui.open("worlds");
                    break;
                } else if (action.kind == "import" && !ctx.playing) {
                    std::string path = action.value;
                    if (path.size() >= 2 && ((path.front() == '"' && path.back() == '"') ||
                                             (path.front() == '\'' && path.back() == '\'')))
                        path = path.substr(1, path.size() - 2);
                    auto imported = saves.importFile(std::filesystem::u8path(path));
                    refreshWorlds();
                    ui.open("worlds");
                    ui.apply({true, "Imported " + imported["slot"]["name"].asString() + "."});
                    ctx.actions.clear();
                    break;
                } else if (action.kind == "title") {
                    save(false);
                    ctx.actions.clear();
                    if (ctx.online) {
                        multiplayer.leave(ctx, &mine);
                    }
                    ctx.playing = false;
                    refreshWorlds();
                    ui.open("title");
                    break;
                } else if (action.kind == "save")
                    save(false);
                else if ((action.kind == "mine_options" || action.kind == "quarry_style") && ctx.playing && !awayFromHome())
                    configureMine(mine, game);
                else if (action.kind == "shaft" && ctx.online)
                    game.submit("shaft", intentArgs({action.value}));
                else if (action.kind == "shaft" && awayFromHome())
                    ctx.say("Return to /mine before entering a shaft.");
                else if (action.kind == "shaft" && ctx.playing) {
                    if (!procJobs.empty() || mine.pendingRemovals() || multiplayer.changingMine()) {
                        const bool queued =
                            std::any_of(ctx.actions.begin(), ctx.actions.end(),
                                        [](const UiAction& item) { return item.kind == "shaft"; });
                        if (!queued)
                            ctx.actions.push_back(action);
                        ui.open("shaft");
                        continue;
                    }
                    if (mine.resetting()) {
                        ui.apply({false, "Wait for the mine to finish loading."});
                        continue;
                    }
                    Json args;
                    if (action.value == "start") {
                        args["mine"] = mine.snapshot();
                        args["player"]["x"] = position.x;
                        args["player"]["y"] = position.y;
                        args["player"]["z"] = position.z;
                        args["player"]["yaw"] = yaw;
                        args["player"]["pitch"] = pitch;
                    }
                    auto result = game.shaftAction(action.value, args);
                    if (result.ok) {
                        bombs.clear();
                        if (action.value == "leave") {
                            startMine(mine, game);
                            restorePlayer();
                            damage = 0;
                            held = false;
                        } else
                            reset();
                        generation = mine.generation();
                        result.resetMine = false;
                        ui.open("");
                    }
                    ui.apply(result);
                } else if (action.kind == "boss_spawn" && ctx.playing) {
                    if (mine.resetting() && game.state.get("devmode", false).asBool() &&
                        !game.inShaft() && !game.state["autominer_active"].asBool() &&
                        !game.state["boss"].get("active", false).asBool() &&
                        game.state["boss"].get("crystal_reward", 0).asInt() == 0) {
                        if (std::none_of(ctx.actions.begin(), ctx.actions.end(),
                                         [](const UiAction& item) { return item.kind == "boss_spawn"; }))
                            ctx.actions.push_back(action);
                        continue;
                    }
                    if (!mine.resetting() && summonBoss(true)) {
                        ui.open("");
                        ctx.actions.push_back({"mine_entry", "boss"});
                        ctx.say(game.state["boss"]["label"].asString() + " summoned above the mine.");
                    } else
                        ui.apply({false, "Boss unavailable. Leave the shaft, stop automining or finish "
                                         "the current fight and collect its reward."});
                } else if (action.kind == "reset" && ctx.online) {
                    game.command("/resetmine");
                } else if (action.kind == "reset" && ctx.playing) {
                    if (game.inShaft())
                        ui.apply({false, "Use /shaft to descend or return to your mine."});
                    else
                        reset();
                } else if (action.kind == "mine_entry" && ctx.playing) {
                    position = mine.spawn();
                    yaw = mine.spawnYaw();
                    pitch = -.25f;
                    if (action.value == "boss" && game.state["boss"].get("active", false).asBool()) {
                        const Vec3 centre = mine.bossOrigin() + Vec3{0, 1.625f * BossScale, 0};
                        const Vec3 direction = centre - (position + Vec3{0, ctx.player.eyeHeight(), 0});
                        yaw = std::atan2(-direction.x, -direction.z);
                        pitch = std::atan2(direction.y, std::hypot(direction.x, direction.z));
                    }
                    vertical = damage = 0;
                    velocity = {};
                    held = false;
                } else if (action.kind == "command" || action.kind == "progression") {
                    if (!ctx.playing)
                        continue;
                    std::string verb = action.value.substr(0, action.value.find(' '));
                    if (!verb.empty() && verb[0] == '/')
                        verb.erase(0, 1);
                    std::transform(verb.begin(), verb.end(), verb.begin(),
                                   [](unsigned char c) { return char(std::tolower(c)); });
                    bool progression = action.kind == "progression" || verb == "rankup" ||
                                       verb == "rankupmax" || verb == "prestige" || verb == "prestigemax" ||
                                       verb == "rebirth";
                    if (progression && !procJobs.empty()) {
                        bool queued =
                            std::any_of(ctx.actions.begin(), ctx.actions.end(), [](const UiAction& a) {
                                return a.kind == "command" || a.kind == "progression";
                            });
                        if (!queued)
                            ctx.actions.push_back(action);
                        ui.open("pick");
                    } else if (action.kind == "command")
                        apply(game.command(action.value));
                    else if (action.value == "rankup")
                        apply(game.rankUp());
                    else if (action.value == "rankupmax")
                        apply(game.rankUp(true));
                    else if (action.value == "prestige")
                        apply(game.prestige());
                    else if (action.value == "prestige_confirm")
                        apply(game.prestige(true));
                    else if (action.value == "rebirth_confirm")
                        apply(game.rebirth(true));
                } else if (action.kind == "stress" && game.state.get("devmode", false).asBool()) {
                    if (game.inShaft()) {
                        ui.apply({false, "Leave the shaft before starting a stress test."});
                        continue;
                    }
                    game.state["_stress"]["type"] = action.value;
                    game.state["_stress"]["active"] = true;
                    game.state["_stress"]["iterations"] = 0;
                } else if (action.kind == "fullscreen") {
                    if (SDL_SetWindowFullscreen(
                            window.get(), action.value == "on" ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0) != 0)
                        ui.apply({false, SDL_GetError()});
                } else if (action.kind == "settings") {
                    SDL_GL_SetSwapInterval(ctx.settings.get("vsync", true).asBool() ? 1 : 0);
                    saveSettings(settingsPath, ctx.settings);
                }
            } catch (const std::exception& e) {
                if (!ctx.playing)
                    ctx.worldError = e.what();
                else
                    ui.apply({false, e.what()});
            }
        }
        if (!running)
            break;
        const bool digging = ctx.online && held && damage > 0 && !game.state["autominer_active"].asBool();
        const auto minedBefore = digging ? game.state["blocks_mined"].asInt64() : 0;
        if (multiplayer.update(ctx, ui, game, mine, position, yaw)) {
            procJobs.clear();
            bombs.clear();
            velocity = {};
            vertical = 0;
            pitch = 0;
            saveTime = 0;
            damage = 0;
            shownSlot = -1;
            companion.clear();
            if (!ctx.online && !awayFromHome()) {
                restorePlayer();
                if (!procJobs.restore(game.state["native_reward_jobs"], mine)) {
                    multiplayer.leave(ctx, &mine);
                    ctx.playing = false;
                    ui.open("multiplayer");
                    ctx.worldError = "Cannot restore pending mining rewards.";
                }
            }
            held = false;
            generation = mine.generation();
        }
        if (digging && ctx.online && held && game.state["blocks_mined"].asInt64() > minedBefore)
            audio.play(MiningSound::Break, ctx.settings.get("master_volume", 1).asFloat(), renderer.retro());
        const bool minimized = !options.frames && (SDL_GetWindowFlags(window.get()) & SDL_WINDOW_MINIMIZED);
        if (minimized) {
            SDL_Delay(50);
            if (!ctx.online || !ctx.playing)
                continue;
        }
        if (ctx.playing) {
            const bool shaftWasComplete = game.shaftComplete();
            if (!multiplayer.changingMine())
                procJobs.step(game, mine);
            if (!ctx.online && !awayFromHome() && !multiplayer.changingMine())
                mine.tick(dt);
            if (generation != mine.generation()) {
                generation = mine.generation();
                position = mine.spawn();
                yaw = 0;
                pitch = -.25f;
                vertical = 0;
                velocity = {};
                held = false;
            }
            mine.step();
            if (!game.inShaft() && game.state.get("devmode", false).asBool() &&
                game.state["_stress"].get("active", false).asBool() && !mine.resetting()) {
                const auto type = game.state["_stress"].get("type", "").asString();
                if (type == "mine") {
                    for (int i = 0; i < 8; ++i) {
                        Cell cell;
                        if (!mine.nextTarget(cell)) {
                            reset();
                            break;
                        }
                        auto block = mine.dig(cell);
                        if (!block.empty())
                            reward(block, cell, false);
                    }
                } else if (type == "resetmine") {
                    reset();
                } else if (type == "rankup") {
                    game.state["rank_index"] = 0;
                    game.state["rank_name"] = "A";
                    game.state["money"] = 9e33;
                    apply(game.rankUp(true));
                } else if (type == "prestige") {
                    game.state["rank_index"] = 25;
                    game.state["rank_name"] = "Z";
                    game.state["prestige_level"] = 0;
                    game.state["money"] = 9e33;
                    apply(game.prestige(true));
                }
                int count = game.state["_stress"].get("iterations", 0).asInt() + 1;
                game.state["_stress"]["iterations"] = count;
                if (count >= 1000) {
                    game.state["_stress"]["active"] = false;
                    ctx.say("Stress test finished: " + type + ", 1000 iterations.");
                }
            }
            autoProgressDelay -= elapsed;
            if (!ctx.online && !inHub() && autoProgressDelay <= 0 && !ui.capturesInput() && !mine.resetting() &&
                !game.state["_stress"].get("active", false).asBool()) {
                autoProgressDelay = .5;
                const auto result = game.autoProgression(!procJobs.empty() || !bombs.empty());
                if (result.ok)
                    apply(result);
            }
            ctx.resetting = mine.resetting();
            if (!ctx.online)
                ctx.resetRemaining = game.inShaft() && mine.minedRatio() < .7 ? -1 : mine.resetRemaining();
            ctx.mineSize = {mine.width(), mine.height(), mine.depth()};
            bool input = !ui.capturesInput() && focused && !mine.resetting();
            if (!ctx.online && !inHub() && game.tickBoss(elapsed))
                ctx.say("The boss returned to stone.");
            if (!inHub())
                mine.setBoss(game.state["boss"]);
            const Uint8* keys = SDL_GetKeyboardState(nullptr);
            const bool movement = focused && !minimized && !mine.resetting() && ui.allowsMovement();
            const bool flying = ctx.online && ctx.profile["flying"].asBool();
            const bool down = movement && keys[SDL_SCANCODE_LSHIFT];
            const bool jump = movement && keys[SDL_SCANCODE_SPACE];
            const bool sneak = down && !flying;
            const Vec3 previousPosition = position;
            const float targetCrouch = sneak ? 1.f : 0.f;
            const float crouchStep = float(dt) * 8;
            ctx.player.crouch += std::clamp(targetCrouch - ctx.player.crouch, -crouchStep, crouchStep);
            if (ctx.online && mine.resetting())
                multiplayer.input(0, 0, false, false, pitch);
            if (movement || (ctx.online && !mine.resetting())) {
                const float forward = movement ? keys[SDL_SCANCODE_W] - keys[SDL_SCANCODE_S] : 0;
                const float side = movement ? keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A] : 0;
                if (ctx.online)
                    multiplayer.input(forward, side, jump, input && held, pitch, down);
                float norm = std::max(1.f, std::sqrt(forward * forward + side * side));
                int index = game.state.get("selected_hotbar_index", 0).asInt();
                bool pick = game.state["inventory_slots"][index].get("id", "") == "pickaxe";
                int speedLevel =
                    pick && game.state["message_settings"].get("speed_effect_enabled", true) != false
                        ? std::clamp(game.activeEnchantLevel("speed"), 0, 5)
                        : 0;
                int jumpLevel =
                    pick && game.state["message_settings"].get("jump_effect_enabled", true) != false
                        ? std::clamp(game.activeEnchantLevel("jump"), 0, 5)
                        : 0;
                float speed = 6.f * (1 + .12f * speedLevel);
                if (!inHub() && game.inShaft())
                    speed *= game.shaftCondition().get("speed_scale", 1).asFloat();
                if (sneak)
                    speed *= .3f;
                Vec3 move{(-std::sin(yaw) * forward + std::cos(yaw) * side) * speed / norm, 0,
                          (-std::cos(yaw) * forward - std::sin(yaw) * side) * speed / norm};
                float acceleration = (grounded || flying ? 18.f : 5.f) * float(dt);
                velocity.x += std::clamp(move.x - velocity.x, -acceleration, acceleration);
                velocity.z += std::clamp(move.z - velocity.z, -acceleration, acceleration);
                if (flying)
                    vertical = 6.f * (int(jump) - int(down));
                else if (jump && grounded)
                    vertical = 6.f * (1 + .12f * jumpLevel);
                else
                    vertical = std::max(-30.f, vertical - float(dt) * 18);
                velocity.y = vertical;
                auto motion = mine.movePlayer(position, velocity * float(dt), .30f, 1.80f, sneak && grounded);
                position = motion.position;
                grounded = motion.grounded;
                if (grounded)
                    vertical = 0;
                if (position.y < mine.minimum().y - 8) {
                    position = mine.spawn();
                    vertical = 0;
                    velocity = {};
                }
            }
            const double played = game.statistic("playtime_seconds");
            if (!ctx.online) game.tick(elapsed, ui.paused());
            if (ctx.online && game.state.get("_golden_time", 0).asDouble() > 0) {
                const auto& cell = game.state["_golden_cell"];
                if (cell.isArray() && cell.size() == 3) {
                    golden = {cell[0].asInt(), cell[1].asInt(), cell[2].asInt()};
                    goldenGeneration = mine.generation();
                }
            }
            if (game.state.get("_golden_time", 0).asDouble() > 0 &&
                (goldenGeneration != mine.generation() || mine.resetting() || mine.blockId(golden).empty()))
                game.state["_golden_time"] = 0;
            if (std::floor(played) != std::floor(game.statistic("playtime_seconds"))) {
                if (!ui.capturesInput())
                    game.autoCombine();
                int unlocked = 0, ready = 0;
                std::string title;
                for (const auto& row : game.milestones()) {
                    unlocked += row.ready() || row.claimed;
                    if (row.ready()) {
                        ++ready;
                        title = row.title;
                    }
                }
                if (ready && unlocked > game.state.get("_milestones_announced", 0).asInt())
                    ctx.say((ready == 1 ? title + " milestone ready" : std::to_string(ready) + " milestones ready") +
                            " · /milestones claim");
                game.state["_milestones_announced"] = unlocked;
            }
            if (!ctx.online && !inHub())
                mine.applyVirtualMining(game.tickAutominer(elapsed, mine.rewardSample()), mine.generation());
            if (!mine.resetting() && !multiplayer.changingMine()) {
                bombs.tick(mine, game, dt);
            }
            Vec3 eye = position + Vec3{0, ctx.player.eyeHeight(), 0},
                 dir{-std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
            auto hit = mine.raycast(eye, dir, 8);
            if (!hit.hit || target.x != hit.cell.x || target.y != hit.cell.y || target.z != hit.cell.z) {
                damage = 0;
                target = hit.cell;
            }
            int index = game.state.get("selected_hotbar_index", 0).asInt();
            bool pick = game.state["inventory_slots"][index].get("id", "") == "pickaxe";
            if (!inHub() && !multiplayer.changingMine() && held && input && hit.mineable && pick &&
                !game.state["autominer_active"].asBool() && !game.shaftComplete()) {
                digSoundDelay -= float(dt);
                if (digSoundDelay <= 0) {
                    audio.play(MiningSound::Dig, ctx.settings.get("master_volume", 1).asFloat(), renderer.retro());
                    digSoundDelay = .25f;
                }
                int efficiency = game.activeEnchantLevel("efficiency");
                double power = 1 + std::clamp(game.activeEnchantLevel("haste"), 0, 5) * .35 +
                               std::clamp(game.activeEnchantLevel("speed"), 0, 5) * .20;
                if (efficiency > 0)
                    power += double(efficiency) * efficiency + 1;
                double duration = power <= 1 ? .48 : std::max(.005, .28 / power);
                if (game.inShaft())
                    duration = std::max(.08, duration) * game.state["shaft"]["floor"]["dig_scale"].asDouble();
                damage += dt / duration;

                if (ctx.online) {
                    damage = std::min(damage, .95f);
                    if (swing <= 0) swing = .01f;
                } else if (damage >= 1) {
                    auto block = mine.dig(hit.cell);
                    if (!block.empty()) {
                        reward(block, hit.cell, true);
                        const auto event = goldenHit(game, mine, hit.cell, golden);
                        if (!event.empty()) {
                            goldenGeneration = mine.generation();
                            ctx.say(event);
                        }
                        audio.play(MiningSound::Break, ctx.settings.get("master_volume", 1).asFloat(), renderer.retro());
                    }
                    damage = 0;
                }
            } else {
                damage = 0;
                digSoundDelay = 0;
            }
            if (!ctx.online) game.awardPocketDrops(mine.takePocketDrops());
            if (!shaftWasComplete && game.shaftComplete())
                ctx.say("Shaft floor cleared. Rewards received; /shaft to descend or return.");
            saveTime += dt;
            if (saveTime >= (ctx.online ? 15 : 120) && !saving.valid() && !mine.resetting()) {
                try {
                    save(true);
                } catch (const std::exception& e) {
                    saveTime = 0;
                    ui.apply({false, std::string("Save failed: ") + e.what()});
                }
            }
            if (saving.valid() && saving.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
                try {
                    ctx.worldId = saving.get()["slot"]["id"].asString();
                } catch (const std::exception& e) {
                    ui.apply({false, std::string("Save failed: ") + e.what()});
                }
            }
            if (game.state.isMember("mining_summary")) {
                for (auto& line : miningSummaryText(game.data, game.state["mining_summary"]))
                    ctx.say(std::move(line));
                game.state.removeMember("mining_summary");
            }
            float gui = std::clamp(ctx.settings.get("gui_scale", 1).asFloat(), .75f, 1.5f);
            const auto& activePet = game.state["pet_data"]["active_pet"];
            if (ctx.settings.get("show_pet_companion", true).asBool())
                companion.tick(mine, activePet, position, yaw, dt,
                               game.state["pet_data"].get("companion_sitting", false).asBool());
            else
                companion.clear();
            int ww, wh;
            SDL_GetWindowSize(window.get(), &ww, &wh);
            gui = std::min(gui, std::min(ww / 760.f, wh / 600.f));
            auto& actor = ctx.player;
            auto& heldItem = actor.item;
            heldItem = game.state["inventory_slots"][index];
            int tier = game.state.get("parts_prestige", 0).asInt();
            if (heldItem.get("id", "") == "pickaxe") {
                heldItem["enchanted"] = !game.state["enchants"].empty();
                for (const auto& part : game.state["equipped_parts"])
                    if (part.isObject())
                        tier = std::max(tier, part.get("tier", 1).asInt() - 1);
            }
            if (input && held)
                swing = std::fmod(swing + float(dt) * 4, 1.f);
            else if (swing > 0) {
                swing += float(dt) * 4;
                if (swing >= 1)
                    swing = 0;
            }
            const float step = std::min(float(dt), .1f);
            actor.feet = position;
            const float sideways = velocity.x * std::cos(yaw) - velocity.z * std::sin(yaw);
            actor.headTurn += (std::clamp(sideways * .065f, -.5f, .5f) - actor.headTurn) * step * 8;
            actor.yaw = yaw - actor.headTurn;
            actor.pitch = pitch;
            actor.stride = walk.advance(position - previousPosition, flying ? 0.f : step);
            const float forwardSpeed = -velocity.x * std::sin(yaw) - velocity.z * std::cos(yaw);
            const float lift = std::clamp(forwardSpeed * 6 - velocity.y * 2, 0.f, 65.f);
            actor.capeLift += (lift - actor.capeLift) * step * 7;
            actor.capeSway += (std::clamp(sideways * 3, -24.f, 24.f) - actor.capeSway) * step * 7;
            actor.swing = swing;
            actor.idle = std::fmod(actor.idle + step, 100.f);
            actor.tier = tier;
            actor.left = ctx.settings["left_handed"].asBool();
            actor.glint = hexColor(ctx.settings.get("glint", "#b56cff").asString());
            const bool changed = shownSlot != index || shownItem.get("id", "") != heldItem.get("id", "");
            lower = std::clamp(lower + (changed ? 1 : -1) * step * 8, 0.f, 1.f);
            if (!changed || shownSlot < 0 || lower >= 1 || ui.menu() == "itemviewer") {
                if (shownSlot < 0 || ui.menu() == "itemviewer")
                    lower = 0;
                shownSlot = index;
                shownItem = heldItem;
                shownTier = tier;
            }
            if (minimized)
                continue;
            const auto camera = playerCamera(mine, eye, yaw, pitch, view);
            renderer.begin(gui, mine.skyColor());
            renderer.world(mine, camera.eye, camera.yaw, camera.pitch,
                           std::clamp(ctx.settings.get("fov", 72).asFloat(), 50.f, 120.f));
            if (ctx.online)
                multiplayer.draw(ctx, renderer, actor, camera.body, camera.yaw, camera.pitch, step);
            else if (camera.body)
                renderer.player(actor);
            if (inHub() || !game.inShaft()) {
                if (input)
                    yardTime += dt;
                drawYardLife(mine, camera.eye, yardTime);
            }
            if (game.state.get("_golden_time", 0).asDouble() > 0 && goldenGeneration == mine.generation())
                renderer.selection(golden, 0, true);
            if (!inHub() && input && hit.mineable && mine.solid(hit.cell))
                renderer.selection(hit.cell, damage);
            if (!inHub())
                renderer.boss(game.state["boss"], mine.bossOrigin());
            for (const auto& bomb : bombs.projectiles())
                renderer.billboard(bomb.position, .45f, "textures/minebomb.png", camera.yaw, camera.pitch);
            renderer.companion(companion, activePet, camera.yaw, camera.pitch);
            renderer.beginUI();
            if (inHub())
                multiplayer.drawHub(renderer, mine, camera, ctx.settings.get("fov", 72).asFloat());
            else
                renderer.mineHologram(mine, camera.eye, camera.yaw, camera.pitch, ctx.settings.get("fov", 72).asFloat(),
                                  game.state["rank_index"].asInt(), game.state["shaft"]);
            if (!camera.body || ui.menu() == "itemviewer")
                renderer.held(shownItem, shownTier, ctx.settings, swing, lower, actor.stride, actor.skin);
        } else {
            view = ViewMode::First;
            shownSlot = -1;
            walk = {};
            swing = ctx.player.headTurn = ctx.player.crouch = 0;
            renderer.begin(ctx.settings.get("gui_scale", 1).asFloat());
        }
        ctx.fps = dt > 0 ? ctx.fps * .9 + (1 / dt) * .1 : ctx.fps;
        renderer.beginUI();
        ui.draw();
        ++frame;
        bool end = options.frames && frame >= options.frames;
        if (end && !options.screenshot.empty())
            renderer.screenshot(options.screenshot);
        renderer.present();
        if (options.frames)
            frameTimes.push_back(std::chrono::duration<double, std::milli>(Clock::now() - now).count());
        if (end)
            running = false;
    }
    try {
        save(false);
    } catch (const std::exception& e) {
        std::cerr << "Save failed: " << e.what() << '\n';
        return 3;
    }
    if (ctx.online)
        multiplayer.leave(ctx, &mine);
    SDL_SetRelativeMouseMode(SDL_FALSE);
    if (!frameTimes.empty()) {
        std::sort(frameTimes.begin(), frameTimes.end());
        std::cout << "frames=" << frame << " p50_ms=" << frameTimes[frameTimes.size() / 2]
                  << " p95_ms=" << frameTimes[frameTimes.size() * 95 / 100] << " max_ms=" << frameTimes.back()
                  << " vertices=" << renderer.stats().terrainVertices
                  << " world_draws=" << renderer.stats().terrainDraws
                  << " ui_draws=" << renderer.stats().uiDraws << '\n';
    }
    return 0;
}
} // namespace
} // namespace prison
int main(int argc, char** argv) {
    try {
        prison::traceStartup("parsing arguments");
        const int status = prison::run(prison::parse(argc, argv));
        prison::traceStartup("exiting");
        return status;
    } catch (const std::exception& e) {
        std::cerr << "prisontest: " << e.what() << '\n';
        return 1;
    }
}
