#pragma once
#include "common.hpp"
#include <SDL.h>
#include <memory>
namespace prison {
class Mine;
void drawTitan(const Json& state, Vec3 origin);
void drawYardLife(const Mine& mine, Vec3 eye, float seconds);
class PetCompanion;
struct Image {
    int width = 0, height = 0;
    std::vector<unsigned char> pixels;
};
void seasonTile(Image& image, int tile, const std::string& season);
void drawSeason(const Mine& mine, Vec3 eye, float seconds);
Image loadImage(const std::filesystem::path& path);
struct Rect {
    float x, y, w, h;
    bool contains(float px, float py) const {
        return px >= x && px < x + w && py >= y && py < y + h;
    }
};
struct RenderStats {
    std::size_t terrainVertices = 0, terrainDraws = 0, terrainUploads = 0, culledChunks = 0, uiDraws = 0;
    std::size_t heldUploads = 0;
};
enum class ViewMode { First, Rear, Front };
struct WalkCycle {
    float phase = 0, amount = 0;
    float advance(Vec3 displacement, float dt);
};
struct PlayerRenderState {
    Vec3 feet;
    float yaw = 0, pitch = 0, headTurn = 0, stride = 0, swing = 0, idle = 0;
    const Json* skin = nullptr;
    const Json* wings = nullptr;
    const Json* cape = nullptr;
    bool lockedCapePreview = false;
    std::string effect, effectColor;
    float capeLift = 0, capeSway = 0;
    float crouch = 0;
    float eyeHeight() const { return 1.62f - .1f * crouch; }
    bool left = false;
    Color jacket{.94f, .39f, .09f, 1};
    Color glint{.71f, .42f, 1, 1};
    Json item;
    int tier = 0;
};
struct PlayerCamera {
    Vec3 eye;
    float yaw, pitch;
    bool body;
};
PlayerCamera playerCamera(const Mine& mine, Vec3 eye, float yaw, float pitch, ViewMode view);
class Renderer {
  public:
    Renderer(SDL_Window* window, const Data& data);
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    void setRetro(bool enabled);
    bool retro() const;
    void begin(float guiScale, Color sky = {.055f, .065f, .085f, 1});
    void beginUI();
    void flush();
    void present();
    float width() const;
    float height() const;
    float scale() const;
    void rect(Rect box, Color color);
    void border(Rect box, Color color, float thickness = 1);
    void text(float x, float y, const std::string& value, Color color = {1, 1, 1, 1}, int size = 16,
              TextStyle style = {});
    float textWidth(const std::string& value, int size = 16, TextStyle style = {});
    void image(Rect box, const std::string& path, Color tint = {1, 1, 1, 1});
    void item(Rect box, const Json& value, int partsPrestige = 0, Color glint = {.71f, .42f, 1, 1});
    void setHudScale(Rect origin = {}, float factor = 1);
    Rect hudBounds(Rect box) const;
    void clip(Rect box);
    void unclip();
    void world(const Mine& mine, Vec3 eye, float yaw, float pitch, float fov);
    void playerName(const std::string& name, Vec3 feet, float yaw, float pitch, float distance,
                    bool sneaking, const std::string& role, const std::string& blocks);
    void playerEffect(const std::string& id, Vec3 feet, float yaw, float pitch, float dt,
                      const std::string& uuid = "", const std::string& tint = "");
    void selection(Cell cell, float progress, bool golden = false);
    void boss(const Json& state, Vec3 origin);
    void companion(const PetCompanion& companion, const Json& pet, float yaw, float pitch);
    void billboard(Vec3 position, float size, const std::string& path, float yaw, float pitch);
    bool project(Vec3 point, Vec3 eye, float yaw, float pitch, float fov, float& x, float& y) const;
    void mineHologram(const Mine& mine, Vec3 eye, float yaw, float pitch, float fov, int rank,
                      const Json& shaft = Json());
    void player(const PlayerRenderState& state);
    void previewPlayer(Rect box, PlayerRenderState state, float mouseX, float mouseY, bool rear = false);
    void held(const Json& item, int partsPrestige, const Json& settings, float swing,
              float lower = 0, float bob = 0, const Json* skin = nullptr);
    void screenshot(const std::filesystem::path& path);
    const RenderStats& stats() const;

  private:
    struct Impl;
    std::unique_ptr<Impl> p;
};
} // namespace prison
