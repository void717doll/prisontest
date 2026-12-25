#pragma once
#include "ui.hpp"
#include "world.hpp"
#include <future>

namespace prison {
class Multiplayer {
    std::future<Json> request;
    std::string token;
    Uint32 next = 0;
    std::deque<UiAction> pending;
    bool leaving = false;
    void send(std::string path, Json body);
  public:
    void login(UiContext& ctx, const UiAction& action);
    void leave(UiContext& ctx);
    void queue(const UiAction& action);
    bool update(UiContext& ctx, UI& ui, Game& game, Mine& mine, Vec3& position, float& yaw,
                const Hit& hit, bool mining);
    void draw(const UiContext& ctx, Renderer& renderer, PlayerRenderState& actor,
              bool body, float yaw, float pitch, float dt);
};
}
