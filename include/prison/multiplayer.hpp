#pragma once
#include "ui.hpp"
#include "world.hpp"
#include <future>
#include <map>

namespace prison {
class Multiplayer {
    std::future<Json> request;
    std::string token;
    std::future<Json> upload;
    Json mined;
    std::string epoch;
    std::uint64_t roomGeneration = 0;
    struct RemotePose {
        Vec3 feet;
        float stride = 0, pitch = 0, yaw = 0, swing = 0;
        float capeLift = 0, capeSway = 0;
    };
    std::map<std::string, RemotePose> poses;
    Uint32 next = 0, nextBoard = 0;
    Json standings;
    unsigned category = 0;
    bool backgroundBoard = false, openPick = false;
    std::deque<UiAction> pending;
    bool leaving = false, travelling = false;
    void send(std::string path, Json body);
  public:
    std::function<void()> beforeTravel;
    void save(Json snapshot, bool async);
    void reportDig(Cell cell);
    void login(UiContext& ctx, const UiAction& action);
    void leave(UiContext& ctx, Mine* mine = nullptr);
    bool changingMine() const { return travelling; }
    void queue(const UiAction& action);
    bool update(UiContext& ctx, UI& ui, Game& game, Mine& mine, Vec3& position, float& yaw);
    void drawHub(Renderer& renderer, const Mine& mine, const PlayerCamera& camera, float fov) const;
    void punchHub(UI& ui, const Mine& mine, Vec3 eye, float yaw, float pitch);
    void draw(const UiContext& ctx, Renderer& renderer, PlayerRenderState& actor,
              bool body, float yaw, float pitch, float dt);
};
}
