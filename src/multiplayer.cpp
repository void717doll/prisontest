#include "prison/multiplayer.hpp"
#include <curl/curl.h>
#include <sstream>

namespace prison {
namespace {
size_t receive(char* bytes, size_t size, size_t count, void* ptr) {
    auto& text = *static_cast<std::string*>(ptr);
    if (size * count > 1024 * 1024 - text.size())
        return 0;
    text.append(bytes, size * count);
    return size * count;
}

Json fetch(const std::string& path, const Json& body, const std::string& token) {
    std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> curl(curl_easy_init(), curl_easy_cleanup);
    if (!curl)
        throw std::runtime_error("network unavailable");
    auto* handle = curl.get();
    const bool local = !std::getenv("PRISON_OFFICIAL");
    const std::string url = (local ? "http://api.prisontest.localhost:8787/v1/" :
                                      "https://api.prisontest.com/v1/") + path;
    curl_easy_setopt(handle, CURLOPT_URL, url.c_str());
    auto* hosts = curl_slist_append(nullptr, "api.prisontest.localhost:8787:127.0.0.1");
    if (local) {
        curl_easy_setopt(handle, CURLOPT_RESOLVE, hosts);
        curl_easy_setopt(handle, CURLOPT_NOPROXY, "*");
    }
    auto* headers = curl_slist_append(nullptr, "Content-Type: application/json");
    if (!token.empty())
        headers = curl_slist_append(headers, ("Authorization: Bearer " + token).c_str());
    curl_easy_setopt(handle, CURLOPT_HTTPHEADER, headers);
    const auto data = ::Json::writeString(::Json::StreamWriterBuilder(), body);
    if (!body.isNull())
        curl_easy_setopt(handle, CURLOPT_POSTFIELDS, data.c_str());
    if (path == "me/equipped")
        curl_easy_setopt(handle, CURLOPT_CUSTOMREQUEST, "PUT");
    std::string text;
    curl_easy_setopt(handle, CURLOPT_TIMEOUT_MS, 5000L);
    curl_easy_setopt(handle, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, receive);
    curl_easy_setopt(handle, CURLOPT_WRITEDATA, &text);
    auto status = curl_easy_perform(handle);
    curl_slist_free_all(headers);
    curl_slist_free_all(hosts);
    if (status != CURLE_OK)
        throw std::runtime_error("server unavailable");
    std::istringstream stream(text);
    Json result;
    stream >> result;
    if (!result.isObject())
        throw std::runtime_error("invalid server response");
    if (result.isMember("error") && result["error"].isString())
        throw std::runtime_error(result["error"].asString());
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
    const auto& cape = assets[equipment["cape"].asString()];
    player.cape = cape["slot"] == "cape" ? &cape : nullptr;
    player.effect = assets[equipment["effect"].asString()]["animation"].asString();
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
    request = std::async(std::launch::async, [action] {
        if (fetch("hello", {}, {})["protocol"] != 1)
            throw std::runtime_error("incompatible server");
        Json credentials;
        credentials["name"] = action.value;
        credentials["password"] = action.newName;
        auto session = fetch(action.kind, credentials, {})["token"].asString();
        if (session.size() != 64 || session.find_first_not_of("abcdef0123456789") != std::string::npos)
            throw std::runtime_error("invalid session");
        auto assets = fetch("assets", {}, session);
        validate(assets);
        auto state = fetch("ready", Json(::Json::objectValue), session);
        state["assets"] = std::move(assets);
        state["token"] = session;
        return state;
    });
}

void Multiplayer::send(std::string path, Json body) {
    request = std::async(std::launch::async, fetch, path, body, token);
}

void Multiplayer::queue(const UiAction& action) {
    if (pending.size() < 8)
        pending.push_back(action);
}

void Multiplayer::leave(UiContext& ctx) {
    leaving = true;
    ctx.online = ctx.connecting = false;
    ctx.player = {};
    ctx.messages.clear();
    ctx.profile = ctx.assets = Json();
    pending.clear();
    if (!request.valid() && !token.empty()) {
        send("logout", Json(::Json::objectValue));
        token.clear();
    }
}

bool Multiplayer::update(UiContext& ctx, UI& ui, Game& game, Mine& mine, Vec3& position, float& yaw,
                         const Hit& hit, bool mining) {
    bool moved = false;
    if (request.valid()) {
        if (request.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            return false;
        try {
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
                game.newWorld(false);
                game.state["tutorial"]["status"] = "skipped";
                ctx.messages.clear();
                ctx.online = ctx.playing = true;
                ctx.connecting = false;
                ui.open("");
            }
            ctx.profile = std::move(state);
            const auto& profile = ctx.profile;
            if (profile["teleport"].asBool()) {
                const bool hub = !profile["mine"].asBool();
                ctx.worldName = hub ? "Spawn" : profile["name"].asString() + "'s mine";
                Json options;
                options["hub"] = hub;
                mine.setQuarryStyle(Json());
                mine.configure(options);
                mine.reset(0, 0, hub ? 144 : std::stoul(profile["uuid"].asString().substr(0, 8), nullptr, 16) + 1ULL);
                while (mine.resetting())
                    mine.step();
                for (const auto& cell : profile["cells"])
                    mine.dig({cell[0].asInt(),cell[1].asInt(),cell[2].asInt()});
                position = mine.spawn();
                yaw = 0;
                moved = true;
                ctx.say(hub ? "Welcome to spawn! /mine to visit your mine." : "Your mine · /spawn to return.");
            } else if (profile["dug"].isArray()) {
                const auto& cell = profile["dug"];
                mine.dig({cell[0].asInt(),cell[1].asInt(),cell[2].asInt()});
            }
            ctx.say(profile["notice"].asString());
            for (const auto& message : profile["messages"]) {
                auto line = chatTag(ctx.assets[message["tag"].asString()]);
                line.push_back({" " + message["name"].asString() + ": ",hexColor("#b4d9ff")});
                line.push_back({message["text"].asString(),hexColor("#ffffff")});
                ctx.say(std::move(line));
            }
        } catch (const std::exception& error) {
            if (!leaving && (ctx.online || ui.menu() == "multiplayer")) {
                ctx.playing = false;
                ui.open("multiplayer");
                ctx.worldError = error.what();
            }
            leave(ctx);
            return false;
        }
    }
    if (!ctx.online || (next && Sint32(SDL_GetTicks() - next) < 0))
        return moved;
    next = SDL_GetTicks() + 100;
    Json body;
    if (!pending.empty()) {
        auto action = pending.front();
        pending.pop_front();
        if (action.kind == "equip") {
            body["slot"] = action.value;
            body["id"] = action.newName;
            send("me/equipped", body);
            return moved;
        }
        body["text"] = action.value;
    }
    for (float v : {position.x,position.y,position.z,yaw})
        body["pose"].append(v);
    if (mining && !moved && hit.mineable && ctx.profile["mine"].asBool())
        for (int v : {hit.cell.x,hit.cell.y,hit.cell.z})
            body["dig"].append(v);
    send("play", body);
    return moved;
}

void Multiplayer::draw(const UiContext& ctx, Renderer& renderer, PlayerRenderState& actor,
                       bool body, float yaw, float pitch, float dt) {
    dress(ctx.assets, ctx.profile["equipped"], actor);
    if (body)
        renderer.player(actor);
    renderer.playerEffect(body ? actor.effect : "", actor.feet, yaw, pitch, dt);
    for (const auto& other : ctx.profile["players"]) {
        PlayerRenderState peer;
        dress(ctx.assets, other["equipped"], peer);
        const auto& pose = other["pose"];
        peer.feet = {pose[0].asFloat(), pose[1].asFloat(), pose[2].asFloat()};
        peer.yaw = pose[3].asFloat();
        renderer.player(peer);
        renderer.playerEffect(peer.effect, peer.feet, yaw, pitch, dt, other["uuid"].asString());
    }
}
}
