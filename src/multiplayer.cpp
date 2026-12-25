#include "mine_session.hpp"
#include "prison/multiplayer.hpp"
#include <atomic>
#include <cctype>
#include <curl/curl.h>
#include <sstream>

namespace prison {
namespace {
size_t receive(char* bytes, size_t size, size_t count, void* ptr) {
    auto& text = *static_cast<std::string*>(ptr);
    if (size * count > 64 * 1024 * 1024 - text.size())
        return 0;
    text.append(bytes, size * count);
    return size * count;
}

Json fetch(const std::string& server, const std::string& path, const Json& body, const std::string& token) {
    std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> curl(curl_easy_init(), curl_easy_cleanup);
    if (!curl)
        throw std::runtime_error("network unavailable");
    auto* handle = curl.get();
    const std::string url = server + "/v1/" + path;
    curl_easy_setopt(handle, CURLOPT_URL, url.c_str());
    if (server.rfind("http://", 0) == 0)
        curl_easy_setopt(handle, CURLOPT_NOPROXY, "*");
    auto* headers = curl_slist_append(nullptr, "Content-Type: application/json");
    if (!token.empty())
        headers = curl_slist_append(headers, ("Authorization: Bearer " + token).c_str());
    if (!token.empty() && !body.isNull()) {
        static std::atomic<std::uint64_t> sequence{0};
        headers = curl_slist_append(headers, ("X-Prison-Sequence: " + std::to_string(++sequence)).c_str());
    }
    curl_easy_setopt(handle, CURLOPT_HTTPHEADER, headers);
    ::Json::StreamWriterBuilder writer;
    writer["indentation"] = "";
    const auto data = ::Json::writeString(writer, body);
    if (!body.isNull())
        curl_easy_setopt(handle, CURLOPT_POSTFIELDS, data.c_str());
    if (path == "me/equipped" || (path == "world" && !body.isNull()))
        curl_easy_setopt(handle, CURLOPT_CUSTOMREQUEST, "PUT");
    std::string text;
    curl_easy_setopt(handle, CURLOPT_TIMEOUT_MS, 5000L);
    curl_easy_setopt(handle, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, receive);
    curl_easy_setopt(handle, CURLOPT_WRITEDATA, &text);
    auto transfer = curl_easy_perform(handle);
    curl_slist_free_all(headers);
    if (transfer != CURLE_OK)
        throw std::runtime_error("server unavailable");
    std::istringstream stream(text);
    Json result;
    stream >> result;
    if (!result.isObject())
        throw std::runtime_error("invalid server response");
    long status = 0;
    curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &status);
    if (status != 200 && result.isMember("error") && result["error"].isString())
        throw std::runtime_error(result["error"].asString());
    if (status != 200)
        throw std::runtime_error("server request failed");
    return result;
}

void validate(const Json& assets) {
    if (!assets.isMember("miner") || assets["miner"]["slot"] != "tag")
        throw std::runtime_error("invalid catalog");
    for (const auto& item : assets) {
        if (!item["label"].isString())
            throw std::runtime_error("invalid label");
        if (item["slot"] == "tag" && (!item["colors"].isArray() || !item["colors"][0].isString() ||
                                      (item["colors"].size() > 1 && !item["colors"][1].isString())))
            throw std::runtime_error("invalid tag");
        auto parts = [&](const Json& boxes) {
            if (!boxes.isArray() || boxes.empty() || boxes.size() > 96)
                throw std::runtime_error("invalid model");
            for (const auto& box : boxes) {
                if (!box.isArray() || box.size() != 7 || !box[6].isString() || box[6].asString().size() != 7)
                    throw std::runtime_error("invalid model box");
                for (int i = 0; i < 6; ++i)
                    if (!box[i].isNumeric() || std::abs(box[i].asDouble()) > (i < 3 ? 32 : 16) ||
                        (i >= 3 && box[i].asDouble() <= 0))
                        throw std::runtime_error("invalid model dimensions");
            }
        };
        if (item["slot"] == "skin") {
            if (!item["jacket"].isString() || item["jacket"].asString().size() != 7)
                throw std::runtime_error("invalid jacket");
            parts(item["head"]);
            parts(item["body"]);
        }
        if (item["slot"] == "wings")
            parts(item["wing"]);
        if (item["slot"] == "effect" && (!item["animation"].isString() ||
            (item.isMember("color") && !item["color"].isString())))
            throw std::runtime_error("invalid effect");
        if (item["slot"] != "cape")
            continue;
        if (!item["palette"].isArray() || item["palette"].size() != 5 ||
            !item["pixels"].isArray() || item["pixels"].size() != 16)
            throw std::runtime_error("invalid cape");
        for (const auto& color : item["palette"])
            if (!color.isUInt() || color.asUInt() > 0xffffff)
                throw std::runtime_error("invalid palette");
        for (const auto& row : item["pixels"])
            if (!row.isString() || row.asString().size() != 10 || row.asString().find_first_not_of("01234") != std::string::npos)
                throw std::runtime_error("invalid pixels");
    }
}

void dress(const Json& assets, const Json& equipment, PlayerRenderState& player) {
    auto model = [&](const char* slot) -> const Json* {
        const auto& item = assets[equipment[slot].asString()];
        return item["slot"] == slot ? &item : nullptr;
    };
    player.skin = model("skin");
    player.wings = model("wings");
    player.cape = model("cape");
    const auto* effect = model("effect");
    player.effect = effect ? (*effect)["animation"].asString() : "";
    player.effectColor = effect ? (*effect)["color"].asString() : "";
}

Json visibleItem(const Json& item) {
    Json visible;
    for (const auto key : {"id", "tier", "tier_id", "slot", "boost_type", "pet_color", "enchanted", "identified"})
        if (item.isObject() && item.isMember(key))
            visible[key] = item[key];
    return visible;
}

std::string encodeLore(const LoreLine& line) {
    constexpr char hex[] = "0123456789abcdef";
    std::string result;
    for (const auto& span : line) {
        if (span.text.empty())
            continue;
        result += "&#";
        for (float channel : {span.color.r, span.color.g, span.color.b}) {
            const int byte = int(std::round(std::clamp(channel, 0.f, 1.f) * 255));
            result += hex[byte / 16];
            result += hex[byte % 16];
        }
        if (span.style.bold)
            result += "&l";
        if (span.style.italic)
            result += "&o";
        if (span.style.underline)
            result += "&n";
        if (span.style.strikethrough)
            result += "&m";
        result += span.text;
    }
    return result;
}

Json chatItem(const Game& game, const Json& item, bool tiers) {
    if (!item.isObject() || !item["id"].isString())
        return {};
    Json shared = visibleItem(item);
    shared["count"] = item.get("count", 1);
    const auto lines = itemLoreLines(game, item, {1, 1, 1, 1}, tiers);
    if (lines.empty() || lines.front().empty())
        return {};
    for (const auto& line : lines)
        shared["lore"].append(encodeLore(line));
    auto name = plainName(shared["lore"][0].asString());
    if (item["id"] == "pickaxe") {
        shared["prestige"] = game.state.get("parts_prestige", 0);
        shared["enchanted"] = !game.state["enchants"].empty();
        if (shared["prestige"].asInt() == 0)
            name += " (P1)";
    } else if (item["id"] == "minebomb")
        name = "Minebomb";
    shared["name"] = name;
    return shared;
}

Json chatShare(const Game& game, std::string text, bool tiers) {
    Json share(::Json::objectValue);
    for (auto& c : text)
        c = char(std::tolower(static_cast<unsigned char>(c)));
    const auto& slots = game.state["inventory_slots"];
    if (text.find("[item]") != std::string::npos)
        share["item"] = chatItem(game, slots[game.state.get("selected_hotbar_index", 0).asInt()], tiers);
    if (text.find("[inventory]") != std::string::npos || text.find("[inv]") != std::string::npos ||
        text.find("[brag]") != std::string::npos)
        for (const auto& item : slots)
            share["inventory"].append(chatItem(game, item, tiers));
    return share;
}
}

void Multiplayer::login(UiContext& ctx, const UiAction& action) {
    if (request.valid() || !token.empty()) {
        ctx.connecting = false;
        ctx.worldError = "finishing previous connection";
        return;
    }
    ctx.connecting = true;
    ctx.worldError.clear();
    leaving = false;
    serverUrl = ctx.serverUrl;
    Json preferences;
    preferences["showBlockTags"] = ctx.settings.get("show_block_tags", true);
    request = std::async(std::launch::async, [action, server = serverUrl, preferences] {
        if (fetch(server, "hello", {}, {})["protocol"] != 2)
            throw std::runtime_error("incompatible server");
        Json credentials;
        credentials["name"] = action.value;
        credentials["password"] = action.newName;
        auto session = fetch(server, action.kind, credentials, {})["token"].asString();
        if (session.size() != 64 || session.find_first_not_of("abcdef0123456789") != std::string::npos)
            throw std::runtime_error("invalid session");
        auto assets = fetch(server, "assets", {}, session);
        validate(assets);
        auto state = fetch(server, "ready", preferences, session);
        state["world"] = fetch(server, "world", {}, session);
        state["assets"] = std::move(assets);
        state["token"] = session;
        return state;
    });
}

void Multiplayer::send(std::string path, Json body) {
    request = std::async(std::launch::async, fetch, serverUrl, path, body, token);
}

void Multiplayer::save(Json snapshot, bool async) {
    if (upload.valid()) {
        if (async && upload.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            return;
        // a final synchronous save supersedes any failed background upload.
        if (async)
            upload.get();
        else
            upload.wait();
        upload = {};
    }
    if (async)
        upload = std::async(std::launch::async, fetch, serverUrl, "world", std::move(snapshot), token);
    else
        fetch(serverUrl, "world", snapshot, token);
}

void Multiplayer::reportDig(Cell cell) {
    mined = Json();
    for (int value : {cell.x, cell.y, cell.z})
        mined.append(value);
}

void Multiplayer::queue(const UiAction& action) {
    if (pending.size() < 8)
        pending.push_back(action);
}

void Multiplayer::leave(UiContext& ctx, Mine* mine) {
    leaving = true;
    travelling = false;
    std::vector<Json> batches;
    if (mine) {
        if (!epoch.empty() && ctx.profile["mine"].asBool()) {
            Json body;
            body["shared"] = true;
            body["native"] = true;
            body["epoch"] = epoch;
            if (roomGeneration == mine->generation()) {
                while (mine->pendingRemovals()) {
                    body["removed"] = mine->takeRemovals();
                    batches.push_back(body);
                }
            } else if (!ctx.profile["visit"].isObject() && !mine->resetting()) {
                body["refill"] = true;
                body["layout"] = mine->sharedLayout();
                batches.push_back(std::move(body));
            }
        }
        mine->shareChanges(false);
    }
    epoch.clear();
    roomGeneration = 0;
    ctx.online = ctx.connecting = false;
    ctx.player = {};
    ctx.messages.clear();
    ctx.profile = ctx.assets = Json();
    pending.clear();
    poses.clear();
    standings.clear();
    nextBoard = category = 0;
    backgroundBoard = false;
    mined = Json();
    if (!token.empty()) {
        if (request.valid())
            request.wait();
        request = std::async(std::launch::async, [batches = std::move(batches), session = token, server = serverUrl] {
            for (const auto& batch : batches) {
                try {
                    fetch(server, "play", batch, session);
                } catch (const std::exception&) {
                    break;
                }
            }
            return fetch(server, "logout", Json(::Json::objectValue), session);
        });
        token.clear();
    }
}

static void loadSharedMine(Mine& mine, Game& game, const Json& room, bool visiting) {
    const auto seed = std::stoull(room["seed"].asString());
    const auto& home = game.state["mine_state"];
    if (!visiting && home["seed"].isUInt64() && home["seed"].asUInt64() == seed) {
        startMine(mine, game, true);
        return;
    }
    // reproduce the original ore distribution before applying later rank changes.
    const auto rank = room.get("generationRank", room["rank"]).asInt();
    const auto prestige = room.get("generationPrestige", room["prestige"]).asInt64();
    mine.takePocketDrops(std::numeric_limits<int>::max());
    mine.configure(room["options"]);
    if (visiting)
        mine.setQuarryStyle(Json());
    if (room["cells"].isObject()) {
        Json snapshot = room["cells"];
        snapshot["seed"] = static_cast<::Json::UInt64>(seed);
        if (!mine.loadSnapshot(snapshot, snapshot["rank_index"].asInt(), snapshot["total_prestige"].asInt64()))
            throw std::runtime_error("cannot restore shared mine");
    } else
        mine.reset(rank, prestige, seed);
    finishReset(mine);
    if (!visiting) {
        configureMine(mine, game);
        mine.setProgress(game.state["rank_index"].asInt(), game.state["total_prestige"].asInt64());
        game.state.removeMember("native_player");
    }
}

bool Multiplayer::update(UiContext& ctx, UI& ui, Game& game, Mine& mine, Vec3& position, float& yaw) {
    bool moved = false;
    if (game.inShaft() || !ctx.online) {
        epoch.clear();
        mine.shareChanges(false);
    }
    if (request.valid()) {
        if (request.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            return false;
        try {
            travelling = false;
            auto state = request.get();
            const bool joining = state.isMember("token");
            if (joining)
                token = state["token"].asString();
            state.removeMember("token");
            if (leaving || (joining && ui.menu() != "multiplayer")) {
                leave(ctx);
                return false;
            }
            if (joining) {
                state.removeMember("assets", &ctx.assets);
                Json world;
                state.removeMember("world", &world);
                if (world.empty()) {
                    game.newWorld(false);
                    game.state["tutorial"]["status"] = "skipped";
                } else {
                    world["devmode"] = false;
                    game.loadSnapshot(world);
                }
                ctx.messages.clear();
                ctx.online = ctx.playing = true;
                ctx.connecting = false;
            }
            if (!joining && state["teleport"].asBool() && ctx.profile["mine"].asBool() && beforeTravel)
                beforeTravel();
            Json room;
            state.removeMember("room", &room);
            ctx.profile = std::move(state);
            const auto& players = ctx.profile["players"];
            for (auto it = poses.begin(); it != poses.end();) {
                if (std::none_of(players.begin(), players.end(), [&](const Json& p) { return p["uuid"] == it->first; }))
                    it = poses.erase(it);
                else
                    ++it;
            }
            const auto& profile = ctx.profile;
            const bool travel = profile["teleport"].asBool();
            const bool full = room["seed"].isString() && !game.inShaft();
            const bool refresh = full && mine.seed() != std::stoull(room["seed"].asString());
            if (travel || refresh) {
                epoch.clear();
                mine.shareChanges(false);
                nextBoard = 0;
                const bool hub = !profile["mine"].asBool();
                const auto& visit = profile["visit"];
                const auto& owner = visit.isObject() ? visit : profile;
                ctx.worldName = hub ? "Spawn" : owner["name"].asString() + "'s mine";
                if (hub) {
                    Json options;
                    options["hub"] = true;
                    mine.setQuarryStyle(Json());
                    mine.configure(options);
                    mine.reset(0, 0, 144);
                } else if (full) {
                    loadSharedMine(mine, game, room, visit.isObject());
                } else if (visit.isObject()) {
                    resetVisitorMine(mine, visit);
                } else {
                    startMine(mine, game, true);
                    finishReset(mine);
                    if (game.state["mine_state"].empty()) {
                        for (const auto& cell : profile["cells"])
                            mine.dig({cell[0].asInt(), cell[1].asInt(), cell[2].asInt()});
                    }
                }
                finishReset(mine);
                ui.open("");
                position = mine.spawn();
                yaw = 0;
                moved = true;
                if (travel)
                    ctx.say(hub ? "Welcome to spawn! /mine to visit your mine." : ctx.worldName + " · /spawn to return.");
            }
            if (full) {
                epoch = room["epoch"].asString();
                roomGeneration = mine.generation();
                mine.shareChanges(true);
            }
            if (!epoch.empty() && room["epoch"] == epoch && roomGeneration == mine.generation()) {
                if (profile["visit"].isObject())
                    mine.setProgress(room["rank"].asInt(), room["prestige"].asInt64());
                mine.applyRemovals(room["removed"]);
                if (full)
                    finishReset(mine);
            }
            if (profile["leaderboard"].isObject()) {
                standings = profile["leaderboard"];
                if (!backgroundBoard)
                    ui.open("leaderboard");
            }
            backgroundBoard = false;
            ctx.say(profile["notice"].asString());
            for (const auto& message : profile["messages"])
                ctx.say(multiplayerChat(message, ctx.assets), &message);
        } catch (const std::exception& error) {
            if (!leaving && (ctx.online || ui.menu() == "multiplayer")) {
                std::string message = error.what();
                if (ctx.online && ctx.profile["mine"].asBool() && message.rfind("banned: ", 0) == 0 && beforeTravel) {
                    try {
                        beforeTravel();
                    } catch (const std::exception&) {
                        message += " (save failed)";
                    }
                }
                ctx.playing = false;
                ui.open("multiplayer");
                ctx.worldError = message;
            }
            leave(ctx);
            return false;
        }
    }
    if (!ctx.online || (next && Sint32(SDL_GetTicks() - next) < 0))
        return moved;
    next = SDL_GetTicks() + 100;
    Json body;
    const bool shared = !epoch.empty() && ctx.profile["mine"].asBool() && !game.inShaft();
    const bool refill = shared && !ctx.profile["visit"].isObject() && roomGeneration != mine.generation();
    if (!pending.empty() && !refill && mine.pendingRemovals() <= 8192) {
        auto action = pending.front();
        pending.pop_front();
        if (action.kind == "equip") {
            body["slot"] = action.value;
            body["id"] = action.newName;
            send("me/equipped", body);
            return moved;
        }
        body["text"] = action.value;
        travelling = action.value == "/spawn" || action.value.rfind("/mine", 0) == 0;
        if (!action.value.empty() && action.value.front() != '/')
            body["chatShare"] = chatShare(game, action.value, ctx.settings.get("show_crystal_tiers", false).asBool());
    }
    if (body.empty() && !ctx.profile["mine"].asBool() && (!nextBoard || Sint32(SDL_GetTicks() - nextBoard) >= 0)) {
        body["standings"] = true;
        backgroundBoard = true;
        nextBoard = SDL_GetTicks() + 30000;
    }
    for (float v : {position.x,position.y,position.z,yaw})
        body["pose"].append(v);
    if (!moved && !mined.empty() && !game.inShaft() && ctx.profile["mine"].asBool())
        body["dig"] = std::move(mined);
    mined = Json();
    const auto& actor = ctx.player;
    auto& look = body["look"];
    look["pitch"] = actor.pitch;
    look["capeLift"] = actor.capeLift;
    look["capeSway"] = actor.capeSway;
    look["stride"] = actor.stride;
    look["swing"] = actor.swing;
    look["left"] = actor.left;
    look["tier"] = actor.tier;
    look["item"] = visibleItem(actor.item);
    body["native"] = true;
    body["shared"] = true;
    body["shaft"] = game.inShaft();
    body["epoch"] = epoch;
    if (shared) {
        if (!ctx.profile["visit"].isObject()) {
            body["rank"] = game.state["rank_index"];
            body["prestige"] = game.state["total_prestige"];
        }
        if (refill && !mine.resetting()) {
            body["refill"] = true;
            body["layout"] = mine.sharedLayout();
        } else if (mine.pendingRemovals())
            body["removed"] = mine.takeRemovals();
    }
    body["showBlockTags"] = ctx.settings.get("show_block_tags", true);
    body["sneaking"] = ctx.player.crouch > .5f;
    send("play", body);
    return moved;
}

namespace {
struct Station {
    Vec3 center;
    const char* icon;
    const char* heading;
    const char* detail;
    const char* prompt;
    const char* action;
};

constexpr Station stations[] = {
    {{-11, 3.6f, 14}, "pickaxe", "Your mine", "Mine stone for money and ores for tokens.", "Punch to enter", "/mine"},
    {{-19, 3.6f, -5}, "crystal", "How to play", "Rank up from A to Z, then prestige.", "Punch for help", "help"},
    {{0, 3.6f, -8}, "multiplier", "Leaderboard", "", "Punch to switch · /lb for all", ""},
    {{19, 3.6f, -5}, "enchant_book", "Enchants", "Spend tokens on your pickaxe.", "Punch for upgrades", "enchants"},
    {{11, 3.6f, 14}, "rename_token", "Credits", "Pramsing · void717doll · themightyglider", "Punch for credits", "credits"},
};

bool clearSight(const Mine& mine, Vec3 eye, Vec3 delta, float distance) {
    return distance > .05f && !mine.raycast(eye, delta * (1.f / distance), distance - .05f).hit;
}
}

void Multiplayer::punchHub(UI& ui, const Mine& mine, Vec3 eye, float yaw, float pitch) {
    const Vec3 aim{-std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
    for (const auto& station : stations) {
        const auto delta = station.center - eye;
        const float distance = std::hypot(delta.x, delta.y, delta.z);
        const float depth = delta.x * aim.x + delta.y * aim.y + delta.z * aim.z;
        if (depth <= 0 || distance > 6 || distance * distance - depth * depth > 1.6f ||
            !clearSight(mine, eye, delta, distance))
            continue;
        const std::string action = station.action;
        if (action.empty())
            category = (category + 1) % std::size(leaderboardCategories);
        else if (action == "/mine")
            queue({"say", action});
        else
            ui.open(action);
        return;
    }
}

void Multiplayer::drawHub(Renderer& renderer, const Mine& mine, const PlayerCamera& camera, float fov) const {
    for (const auto& station : stations) {
        const auto delta = station.center - camera.eye;
        const float distance = std::hypot(delta.x, delta.y, delta.z);
        float x, y;
        if (distance > 30 || !renderer.project(station.center, camera.eye, camera.yaw, camera.pitch, fov, x, y) ||
            !clearSight(mine, camera.eye, delta, distance))
            continue;
        const bool nearby = distance < 10;
        const bool board = !*station.action;
        const float size = nearby ? 36 : 24;
        Json icon;
        icon["id"] = station.icon;
        icon["enchanted"] = true;
        renderer.item({x - size / 2, y - size - 15, size, size}, icon);
        auto line = [&](const std::string& text, Color color, int font) {
            const float left = x - renderer.textWidth(text, font) / 2;
            renderer.text(left + 2, y + 2, text, {0, 0, 0, 1}, font);
            renderer.text(left, y, text, color, font);
            y += font + 6;
        };
        y -= 8;
        line(station.heading, hexColor("#f7c261"), nearby ? 19 : 15);
        if (!nearby)
            continue;
        if (board) {
            const auto& metric = leaderboardCategories[category];
            line(metric.title, hexColor("#86edaf"), 16);
            const auto& rows = standings[metric.id];
            if (rows.empty())
                line("No scores yet", {}, 14);
            for (unsigned i = 0; i < std::min(3u, rows.size()); ++i) {
                const auto& row = rows[i];
                const double value = row["value"].asDouble();
                const auto amount = metric.format == StatisticFormat::Time ? formatPlaytime(value)
                                  : metric.format == StatisticFormat::Currency ? compact(value) : groupedCount(value);
                line(std::to_string(i + 1) + ". " + row["name"].asString() + "   " + amount, {}, 15);
            }
        } else
            line(station.detail, {}, 14);
        line(station.prompt, hexColor("#85daff"), 14);
    }
}

void Multiplayer::draw(const UiContext& ctx, Renderer& renderer, PlayerRenderState& actor,
                       bool body, float yaw, float pitch, float dt) {
    const auto blockTag = [&](const Json& profile) {
        if (!ctx.settings.get("show_block_tags", true).asBool() || !profile["tagBlocks"].isNumeric())
            return std::string{};
        return groupedCount(profile["tagBlocks"].asDouble());
    };
    dress(ctx.assets, ctx.profile["equipped"], actor);
    if (body) {
        renderer.player(actor);
        renderer.playerName(ctx.profile["name"].asString(), actor.feet, yaw, pitch, 0,
                            actor.crouch > .5f, ctx.profile["role"].asString(), blockTag(ctx.profile));
    }
    renderer.playerEffect(body ? actor.effect : "", actor.feet, yaw, pitch, dt, "", actor.effectColor);
    for (const auto& other : ctx.profile["players"]) {
        PlayerRenderState peer;
        dress(ctx.assets, other["equipped"], peer);
        const auto& pose = other["pose"];
        const auto& look = other["look"];
        const Vec3 target{pose[0].asFloat(), pose[1].asFloat(), pose[2].asFloat()};
        const float facing = pose[3].asFloat();
        auto& last = poses.try_emplace(other["uuid"].asString(), RemotePose{target, 0, 0, facing}).first->second;
        const float blend = 1.f - std::exp(-18.f * dt);
        const auto offset = target - last.feet;
        last.feet = std::hypot(offset.x, offset.y, offset.z) > 4 ? target : last.feet + offset * blend;
        last.yaw += std::remainder(facing - last.yaw, 6.283185f) * blend;
        last.pitch += (look["pitch"].asFloat() - last.pitch) * blend;
        last.stride += (look["stride"].asFloat() - last.stride) * blend;
        last.swing += (look["swing"].asFloat() - last.swing) * blend;
        last.capeLift += (look["capeLift"].asFloat() - last.capeLift) * blend;
        last.capeSway += (look["capeSway"].asFloat() - last.capeSway) * blend;
        peer.capeLift = last.capeLift;
        peer.capeSway = last.capeSway;
        peer.feet = last.feet;
        peer.yaw = last.yaw;
        peer.pitch = last.pitch;
        peer.stride = last.stride;
        peer.swing = last.swing;
        peer.idle = actor.idle;
        peer.left = look["left"].asBool();
        peer.item = look["item"];
        peer.tier = look["tier"].asInt();
        peer.crouch = other.get("sneaking", false).asBool() ? 1.f : 0.f;
        renderer.player(peer);
        const auto delta = peer.feet - actor.feet;
        renderer.playerName(other["name"].asString(), peer.feet, yaw, pitch,
                            std::hypot(delta.x, delta.y, delta.z), peer.crouch > .5f,
                            other["role"].asString(), blockTag(other));
        renderer.playerEffect(peer.effect, peer.feet, yaw, pitch, dt, other["uuid"].asString(), peer.effectColor);
    }
}
}
