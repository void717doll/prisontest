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
struct Cape {
    const char* name;
    int blocks;
    Color fabric, thread;
    unsigned char emblem[8];
};
inline constexpr Cape capes[] = {
    {"Shaft", 1000, {.18f,.22f,.29f}, {1,.68f,.16f}, {0x3c,0x7e,0xdb,0x18,0x18,0x18,0x18,0x18}},
    {"Ember", 10000, {.42f,.08f,.06f}, {1,.54f,.1f}, {0x10,0x18,0x5a,0x7e,0xff,0xe7,0x66,0x3c}},
    {"Frost", 50000, {.08f,.29f,.49f}, {.68f,.96f,1}, {0x18,0x5a,0x3c,0xff,0xff,0x3c,0x5a,0x18}},
    {"Jade", 100000, {.03f,.29f,.24f}, {.43f,1,.63f}, {0x18,0x24,0x5a,0xbd,0xbd,0x5a,0x24,0x18}},
    {"Bolt", 500000, {.19f,.13f,.38f}, {1,.91f,.22f}, {0x0e,0x1c,0x38,0x7e,0x0c,0x18,0x30,0x60}},
    {"Tide", 1000000, {.05f,.18f,.37f}, {.1f,.81f,.94f}, {0x0e,0x1f,0x38,0x70,0xe3,0xff,0x00,0xff}},
    {"Lunar", 5000000, {.16f,.09f,.31f}, {.87f,.74f,1}, {0x3c,0x70,0xe2,0xc7,0xc2,0xe0,0x73,0x3e}},
    {"Skull", 10000000, {.24f,.06f,.13f}, {1,.85f,.7f}, {0x3c,0x7e,0xff,0x99,0x99,0x7e,0x3c,0x24}},
    {"Solar", 50000000, {.49f,.19f,.03f}, {1,.88f,.42f}, {0x18,0x81,0x3c,0xbd,0xbd,0x3c,0x81,0x18}},
    {"Crown", 100000000, {.1f,.07f,.15f}, {1,.74f,.18f}, {0x18,0x99,0xdb,0xff,0x7e,0x7e,0x00,0x7e}},
};
inline int equippedCape(const Json& state) {
    const auto& id = state["cape"];
    if (!id.isInt() || id.asInt() < 0 || id.asInt() >= int(std::size(capes)))
        return -1;
    return state.get("blocks_mined", 0).asDouble() >= capes[id.asInt()].blocks ? id.asInt() : -1;
}
struct PlayerRenderState {
    Vec3 feet;
    float yaw = 0, pitch = 0, headTurn = 0, stride = 0, swing = 0, idle = 0;
    int cape = -1;
    float capeLift = 0, capeSway = 0;
    bool airborne = false, left = false;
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
    void clip(Rect box);
    void unclip();
    void world(const Mine& mine, Vec3 eye, float yaw, float pitch, float fov);
    void selection(Cell cell, float progress);
    void boss(const Json& state, Vec3 origin);
    void companion(const PetCompanion& companion, const Json& pet, float yaw, float pitch);
    void billboard(Vec3 position, float size, const std::string& path, float yaw, float pitch);
    void mineHologram(const Mine& mine, Vec3 eye, float yaw, float pitch, float fov, int rank,
                      const Json& shaft = Json());
    void player(const PlayerRenderState& state);
    void previewPlayer(Rect box, PlayerRenderState state, float mouseX, float mouseY, bool rear = false);
    void held(const Json& item, int partsPrestige, const Json& settings, float swing,
              float lower = 0, float bob = 0);
    void screenshot(const std::filesystem::path& path);
    const RenderStats& stats() const;

  private:
    struct Impl;
    std::unique_ptr<Impl> p;
};
} // namespace prison
