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
    unsigned int palette[5];
    char pixels[16][11];
    const char* secret = nullptr;
    const char* title = nullptr;
    int month = 0;
    const char* season = nullptr;
};
inline constexpr Cape capes[] = {
    {"Shaft", 1000, {0x172130, 0x364457, 0x835332, 0xe5a33c, 0xffe49b},
     {"3233333323", "2400000042", "1000110001", "0003443000",
      "0033333300", "0320220230", "0200320020", "0000230000",
      "0100320010", "1400230041", "1100320011", "0110220110",
      "1022222201", "3300330033", "3003300330", "1111111111"}},
    {"Ember", 10000, {0x300f21, 0x761928, 0xc33419, 0xff7c1e, 0xffe780},
     {"1100000011", "0200100020", "0000200000", "0010320001",
      "0020330010", "1032332020", "0233322031", "0233432232",
      "1233443332", "2134443432", "3224344323", "3322332233",
      "4343223434", "3434334343", "2322332232", "1100110011"}},
    {"Frost", 50000, {0x102644, 0x20547a, 0x318db1, 0x74dcf4, 0xe6ffff},
     {"3443333443", "2321321232", "0200100020", "0000330000",
      "0303443030", "0030330300", "0203443020", "3444444443",
      "0203443020", "0030330300", "0303443030", "0000330000",
      "0020000200", "0232002320", "2343223432", "4333443334"}},
    {"Jade", 100000, {0x092533, 0x145145, 0x149a67, 0x50eb9e, 0xf8db83},
     {"4144114414", "1400440041", "1000220001", "0002332000",
      "0023443200", "0234332320", "1243322211", "1233222211",
      "0123222100", "1012221011", "1401110041", "0140000410",
      "2014444102", "3201441023", "1320110231", "0141001410"}},
    {"Bolt", 500000, {0x21173d, 0x412869, 0x8051ac, 0xffb928, 0xfff5a3},
     {"1210000121", "2122111222", "1222244321", "0111443010",
      "0004430000", "0044300010", "0244444430", "2444444300",
      "0000243000", "0002430000", "0024300001", "1243010012",
      "2430112122", "4301222211", "3022211122", "0111000011"}},
    {"Tide", 1000000, {0x102449, 0x194779, 0x167db1, 0x41ced8, 0xd0fff5},
     {"1100000011", "0000400000", "0040000010", "0000034400",
      "0000443340", "0004332034", "0043320000", "0433210000",
      "4332210034", "3322110343", "2210344332", "1144333221",
      "4333322110", "3222110044", "1100044433", "4444333222"}},
    {"Lunar", 5000000, {0x171530, 0x352652, 0x71519b, 0xc6a3f6, 0xfff4d1},
     {"2100000012", "1000300001", "0040400000", "0004430030",
      "0044300343", "0343000030", "0442000000", "0442000400",
      "0343200000", "0234320030", "0023444430", "0102233200",
      "1310000011", "2121101122", "1212212211", "0111121100"}},
    {"Skull", 10000000, {0x210f20, 0x50182e, 0xb9363d, 0xd6ad89, 0xfff0cd},
     {"2110000112", "0200110020", "0023443200", "0034444300",
      "0344444430", "0343344330", "0300330030", "0300330030",
      "0034004300", "0003333000", "1203033021", "2310000132",
      "0322112230", "0022332200", "3322002233", "2300000032"}},
    {"Solar", 50000000, {0x421739, 0x8e2b28, 0xe35c1e, 0xffad24, 0xfff6ad},
     {"0010330100", "0100220010", "0020110200", "0200330020",
      "0013443100", "0234444320", "3334444333", "0234444320",
      "0013443100", "0200330020", "0020110200", "1100220011",
      "2210330122", "3322222233", "4433333344", "2222222222"}},
    {"Crown", 100000000, {0x170f27, 0x482044, 0xb72154, 0xe79926, 0xfff094},
     {"4343333434", "3101221013", "1000110001", "0000440000",
      "0400330040", "0303443030", "0434333430", "0343223430",
      "0333223330", "0044444400", "0032332300", "1103333011",
      "3210000123", "4321111234", "3433223343", "1134444311"}},
    {"Eclipse", 0, {0x100f24, 0x393261, 0xaa548a, 0xff8b46, 0xffecaf},
     {"2100000012", "1210000121", "0110000110", "0000330000",
      "0034444300", "0341001430", "0410000140", "3400000043",
      "0310000130", "0032112300", "0002332000", "0100110010",
      "0010000100", "1001221001", "2100330012", "3211441123"}, "secret_eclipse", "Sun Chaser"},
    {"Prism", 0, {0x101429, 0x264d70, 0x26caba, 0xaf76fc, 0xe8ffff},
     {"2200110033", "0120000310", "0012003100", "0001441000",
      "0014224100", "0142113410", "1421001341", "4210000134",
      "1341001241", "0134112400", "0013442100", "0001441000",
      "0002113000", "0020110300", "0201441030", "2012332103"}, "secret_prism", "Twin Spark"},
    {"Aurum", 0, {0x241416, 0x633122, 0xb5661d, 0xf2b231, 0xfff4ac},
     {"3321111233", "2140000412", "1200330021", "0103443010",
      "0034334300", "0343113430", "2431001342", "0343113430",
      "0034334300", "0103443010", "1200330021", "2100110012",
      "3301221033", "0342332430", "1233443321", "2112332112"}, "secret_aurum", "Gold Seeker"},
    {"Midnight", 0, {0x101630, 0x293163, 0xa964d3, 0xf59f40, 0xfff2ae},
     {"3311111133", "1410000201", "0000330000", "0200440020",
      "0020330200", "0002442000", "0343443430", "0002332000",
      "0020330200", "0400110040", "0000310000", "0040100200",
      "1100000011", "3011001103", "1344334431", "1113333111"}, nullptr, nullptr, 1, "January"},
    {"Heartbeat", 0, {0x2d1132, 0x651749, 0xcd2954, 0xff6681, 0xffdfca},
     {"3433333343", "1100000011", "0400110040", "0011001100",
      "0133113310", "1343333331", "1433222231", "1322222221",
      "0122222210", "0012222100", "0001221000", "0400110040",
      "0100000010", "3210440123", "1332332331", "1111111111"}, nullptr, nullptr, 2, "February"},
    {"Bloom", 0, {0x102e37, 0x267466, 0x88d589, 0xff96be, 0xffedc0},
     {"2121221212", "1000000001", "0000330000", "0403443040",
      "0033443300", "0344334430", "0344334430", "0033443300",
      "0000330000", "0220100000", "0122100220", "0011102210",
      "0000111100", "1010100101", "2122122122", "1111111111"}, nullptr, nullptr, 4, "April"},
    {"Lantern", 0, {0x170e26, 0x48204a, 0xb94215, 0xff8422, 0xffed6a},
     {"2111221112", "1040000401", "0000012000", "0100220010",
      "0022332200", "0233333320", "2300330032", "2340330432",
      "2333223332", "2303333032", "0230440320", "0023333200",
      "0102222010", "0000000000", "1242112421", "2111221112"}, nullptr, nullptr, 10, "October"},
    {"Evergreen", 0, {0x511529, 0xa42532, 0x11614c, 0x45b583, 0xffecb4},
     {"4141414141", "1000440001", "0004444000", "0400330040",
      "0003333000", "0024323200", "0002332000", "0033234300",
      "0324322230", "0023333200", "0322232430", "3243322232",
      "0000110000", "0411441140", "4444444444", "1144114411"}, nullptr, nullptr, 12, "December"},
};
inline bool capeUnlocked(const Json& state, const Cape& cape) {
    if (cape.month)
        return state["seasonal_capes"].isObject() && state["seasonal_capes"][cape.name] == true;
    return cape.secret ? state[cape.secret] == true : state.get("blocks_mined", 0).asDouble() >= cape.blocks;
}
inline int equippedCape(const Json& state) {
    const auto& id = state["cape"];
    if (!id.isInt() || id.asInt() < 0 || id.asInt() >= int(std::size(capes)))
        return -1;
    return capeUnlocked(state, capes[id.asInt()]) ? id.asInt() : -1;
}
struct PlayerRenderState {
    Vec3 feet;
    float yaw = 0, pitch = 0, headTurn = 0, stride = 0, swing = 0, idle = 0;
    int cape = -1;
    bool lockedCapePreview = false;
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
    void playerEffect(const std::string& id, Vec3 feet, float yaw, float pitch, float dt);
    void selection(Cell cell, float progress, bool golden = false);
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
