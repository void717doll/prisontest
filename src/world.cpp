#include "prison/world.hpp"
#include "prison/quarry.hpp"
#include "world_internal.hpp"
#include <array>
#include <atomic>
#include <chrono>
#include <iterator>
#include <set>
#include <stdexcept>
#include <string_view>

namespace prison {
using namespace world_detail;
namespace {
constexpr int ChunkSize = 5;
constexpr std::uint32_t Missing = std::numeric_limits<std::uint32_t>::max();
constexpr const char* Codes = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
constexpr Cell Neighbours[] = {{0, 0, 1}, {0, 0, -1}, {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}};
constexpr float Lights[] = {.80f, .80f, .65f, .65f, 1.0f, .50f};
constexpr float Faces[6][4][3] = {
    {{-.5f, -.5f, .5f}, {.5f, -.5f, .5f}, {.5f, .5f, .5f}, {-.5f, .5f, .5f}},
    {{.5f, -.5f, -.5f}, {-.5f, -.5f, -.5f}, {-.5f, .5f, -.5f}, {.5f, .5f, -.5f}},
    {{.5f, -.5f, .5f}, {.5f, -.5f, -.5f}, {.5f, .5f, -.5f}, {.5f, .5f, .5f}},
    {{-.5f, -.5f, -.5f}, {-.5f, -.5f, .5f}, {-.5f, .5f, .5f}, {-.5f, .5f, -.5f}},
    {{-.5f, .5f, .5f}, {.5f, .5f, .5f}, {.5f, .5f, -.5f}, {-.5f, .5f, -.5f}},
    {{-.5f, -.5f, -.5f}, {.5f, -.5f, -.5f}, {.5f, -.5f, .5f}, {-.5f, -.5f, .5f}}};
std::uint64_t nextMeshRevision() {
    // revisions must stay unique when the renderer switches between mine instances.
    static std::atomic<std::uint64_t> revision{1};
    return revision.fetch_add(1, std::memory_order_relaxed);
}
struct TileRegion {
    float u = 0, v = 0, width = 1, height = 1;
    bool swapAxes = false;
};

void face(std::vector<Vertex>& vertices, Vec3 centre, int side, int tile, Vec3 size = {1, 1, 1},
          TileRegion region = {}) {
    constexpr int triangles[] = {0, 1, 2, 0, 2, 3};
    constexpr float uv[4][2] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}};
    // Half a texel inset avoids neighbouring tiles bleeding at the edge.
    const float inset = .5f / TerrainTileSize;
    for (int i : triangles) {
        const auto& p = Faces[side][i];
        float s = region.u + uv[i][0] * region.width;
        float t = region.v + uv[i][1] * region.height;
        if (region.swapAxes)
            std::swap(s, t);
        const float u = (tile % TerrainAtlasColumns + inset + s * (1 - 2 * inset)) / TerrainAtlasColumns;
        const float v = (tile / TerrainAtlasColumns + inset + t * (1 - 2 * inset)) / TerrainAtlasRows;
        const float light = tile == TerrainLampTile ? 1.f : Lights[side];
        vertices.push_back({centre.x + p[0] * size.x, centre.y + p[1] * size.y,
                            centre.z + p[2] * size.z, u, v, light, light, light});
    }
}
void boxMesh(std::vector<Vertex>& vertices, Vec3 low, Vec3 high, int tile) {
    const Vec3 extent = high - low;
    // Timber beams show end grain only across their long axis. Square posts stand upright.
    int grain = 1;
    if (tile == TerrainTimberTile) {
        if (extent.x > std::max(extent.z, extent.y))
            grain = 0;
        else if (extent.z > std::max(extent.x, extent.y))
            grain = 2;
    }
    // The overhang on a square metal cap belongs to the same panel as its centre.
    const bool cap = tile == TerrainMetalTile && std::abs(extent.x - extent.z) < .001f &&
                     extent.x >= 1 && extent.x < 1.5f && extent.y < 1;
    // Center narrow strips, but continue the pattern at the last partial repeat of a larger surface.
    auto offset = [](float length, float span, bool reversed) {
        return length < 1 ? (1 - span) * .5f : reversed ? 1 - span : 0.f;
    };
    // only the surfaces need vertices, including partial blocks at the entry platform.
    for (int side = 0; side < 6; ++side) {
        if (tile == TerrainBannerTile || cap) {
            TileRegion region;
            if (cap && side < 4) {
                region.height = extent.y;
                region.v = (1 - extent.y) * .5f;
            }
            face(vertices, (low + high) * .5f, side, tile, extent, region);
            continue;
        }
        const int a = side < 2 ? 0 : side < 4 ? 2 : 0;
        const int b = side < 4 ? 1 : 2;
        int faceTile = tile;
        if (tile == TerrainTimberTile && grain != a && grain != b)
            faceTile = TerrainTimberEndTile;
        else if (tile == TerrainTreeTile && side >= 4)
            faceTile = TerrainTreeEndTile;
        else if (tile == TerrainGrassTile && side != 4)
            faceTile = side == 5 ? TerrainDirtTile : TerrainGrassSideTile;
        for (int v = 0; v < std::ceil(axis(extent, b)); ++v)
            for (int u = 0; u < std::ceil(axis(extent, a)); ++u) {
                Vec3 size = extent, centre = (low + high) * .5f;
                setAxis(size, a, std::min(1.f, axis(extent, a) - u));
                setAxis(size, b, std::min(1.f, axis(extent, b) - v));
                setAxis(centre, a, axis(low, a) + u + axis(size, a) * .5f);
                setAxis(centre, b, axis(low, b) + v + axis(size, b) * .5f);
                const float w = axis(size, a), h = axis(size, b);
                face(vertices, centre, side, faceTile, size,
                     {offset(axis(extent, a), w, side == 1 || side == 2),
                      offset(axis(extent, b), h, side != 4), w, h, tile == TerrainTimberTile && grain == a});
            }
    }
}
bool integer(const Json& v, double low, double high) {
    if (!v.isNumeric())
        return false;
    const double n = v.asDouble();
    return std::isfinite(n) && std::floor(n) == n && n >= low && n <= high;
}
} // namespace

MineBounds mineBounds(const Data& data, std::int64_t totalPrestige) {
    const auto& cfg = data.mine;
    const double progress =
        double(std::clamp<std::int64_t>(totalPrestige, 0, MineSizePrestigeCap)) / MineSizePrestigeCap;
    const int arena = cfg.get("arena_half", 50).asInt();
    const int floor = cfg.get("arena_y_min", -100).asInt();
    const int edge = std::max(0, arena - 13);
    auto interpolate = [progress](int from, int to) {
        return int(std::floor(from + (to - from) * progress + .5));
    };
    const auto& low = cfg["mine_min"];
    const auto& high = cfg["mine_max"];
    MineBounds bounds{
        {interpolate(low.get("x", -12).asInt(), -edge),
         interpolate(low.get("y", -8).asInt(), std::max(floor, low.get("y", -8).asInt() - 24)) + 1,
         interpolate(low.get("z", -12).asInt(), -edge)},
        {interpolate(high.get("x", 12).asInt(), edge), high.get("y", -1).asInt(),
         interpolate(high.get("z", 12).asInt(), edge)}};
    if (totalPrestige >= MineSizePrestigeCap) {
        const int width = std::min(100, arena * 2 + 1);
        bounds.minimum.x = int(std::floor((bounds.minimum.x + bounds.maximum.x) / 2.0)) - width / 2;
        bounds.minimum.z = int(std::floor((bounds.minimum.z + bounds.maximum.z) / 2.0)) - width / 2;
        bounds.maximum.x = bounds.minimum.x + width - 1;
        bounds.maximum.z = bounds.minimum.z + width - 1;
        // the reference's 50-block depth includes the unmineable floor.
        bounds.minimum.y = std::max(floor, bounds.maximum.y - 49) + 1;
    }
    return bounds;
}

Mine::Mine(const Data& data) : data_(data) {
    quarryStyle_ = sanitizeQuarryStyle(Json(), 0);
    resetDelay_ = std::clamp(data.mine.get("regen_delay", 10).asDouble(), 0.0, 30.0);
    resetRatio_ = std::clamp(data.balance.get("mine_auto_reset_ratio", .3).asDouble(), 0.0, 1.0);
    resize(mineBounds(data, 0));
    buildShell();
}

bool Mine::resize(const MineBounds& bounds) {
    if (!cells_.empty() && bounds.minimum.x == minimum_.x && bounds.minimum.y == minimum_.y &&
        bounds.minimum.z == minimum_.z && bounds.maximum.x == maximum_.x && bounds.maximum.y == maximum_.y &&
        bounds.maximum.z == maximum_.z)
        return false;
    minimum_ = bounds.minimum;
    maximum_ = bounds.maximum;
    width_ = maximum_.x - minimum_.x + 1;
    height_ = maximum_.y - minimum_.y + 1;
    depth_ = maximum_.z - minimum_.z + 1;
    if (width_ < 2 || width_ > 100 || height_ < 2 || height_ > 50 || depth_ < 2 || depth_ > 100)
        throw std::runtime_error("Invalid mine dimensions");
    const auto& cfg = data_.mine;
    spawn_ = {float(std::floor((minimum_.x + maximum_.x) / 2.0)), cfg["spawn"].get("y", 2).asFloat(),
              maximum_.z + cfg["spawn"].get("z", 18).asFloat() - cfg["mine_max"].get("z", 12).asFloat()};
    const auto count = static_cast<std::size_t>(width_) * height_ * depth_;
    cells_.resize(count);
    pocketCells_.resize(count);
    livePositions_.resize(count, Missing);
    live_.reserve(count);
    chunkX_ = (width_ + ChunkSize - 1) / ChunkSize;
    chunkY_ = (height_ + ChunkSize - 1) / ChunkSize;
    chunkZ_ = (depth_ + ChunkSize - 1) / ChunkSize;
    chunks_.resize(static_cast<std::size_t>(chunkX_) * chunkY_ * chunkZ_);
    dirtyFlags_.resize(chunks_.size(), false);
    return true;
}
bool Mine::inside(Cell c) const {
    return c.x >= minimum_.x && c.x <= maximum_.x && c.y >= minimum_.y && c.y <= maximum_.y &&
           c.z >= minimum_.z && c.z <= maximum_.z;
}
std::size_t Mine::index(Cell c) const {
    return static_cast<std::size_t>(c.x - minimum_.x) + (c.z - minimum_.z) * width_ +
           (c.y - minimum_.y) * width_ * depth_;
}
Cell Mine::position(std::size_t i) const {
    return {minimum_.x + static_cast<int>(i % width_), minimum_.y + static_cast<int>(i / (width_ * depth_)),
            minimum_.z + static_cast<int>((i / width_) % depth_)};
}
std::uint8_t Mine::code(Cell c) const {
    return inside(c) ? cells_[index(c)] : 0;
}
int Mine::blockCode(int cellCode) const {
    if (cellCode == TerrainRankStone + 1)
        return smooth_;
    if (cellCode == TerrainRankOre + 1)
        return ore_;
    return cellCode;
}
std::string Mine::blockId(Cell c) const {
    const int n = blockCode(code(c));
    return n > 0 && n <= static_cast<int>(data_.mine["blocks"].size())
               ? data_.mine["blocks"][n - 1]["id"].asString()
               : "";
}
const Json& Mine::definition(Cell c) const {
    static const Json empty;
    const int n = blockCode(code(c));
    return n > 0 && n <= static_cast<int>(data_.mine["blocks"].size()) ? data_.mine["blocks"][n - 1] : empty;
}
Json Mine::rewardSample() const {
    Json sample;
    sample["smooth"] = data_.mine["blocks"][smooth_ - 1]["id"];
    sample["ore"] = data_.mine["blocks"][ore_ - 1]["id"];
    sample["ore_ratio"] = oreRatio_;
    return sample;
}
void Mine::configure(const Json& input) {
    nextOptions_ = Json(::Json::objectValue);
    nextOptions_["region"] = "quarry";
    if (input.isObject() && input["hub"] == true)
        nextOptions_["hub"] = true;
    if (input.isObject() && integer(input["size_prestige"], 0, MineSizePrestigeCap))
        nextOptions_["size_prestige"] = input["size_prestige"];
    if (input.isObject())
        for (const auto& row : data_.systems["regions"])
            if (input["region"] == row["id"])
                nextOptions_["region"] = row["id"];
    for (const auto& row : data_.systems["mine_upgrades"]) {
        const auto id = row["id"].asString();
        const Json value = input.isObject() && input["upgrades"].isObject() ? input["upgrades"][id] : Json();
        nextOptions_["upgrades"][id] = integer(value, 0, row["levels"].size()) ? value.asInt() : 0;
    }
    if (input.isObject() && input["shaft"].isObject() && integer(input["shaft"]["depth"], 1, MaxProgress))
        for (const auto& condition : data_.systems["shaft"]["conditions"])
            if (condition["id"] == input["shaft"]["condition"]) {
                nextOptions_["shaft"]["depth"] = input["shaft"]["depth"];
                nextOptions_["shaft"]["condition"] = condition["id"];
            }
}
void Mine::setQuarryStyle(const Json& style) {
    constexpr auto unlimited = std::numeric_limits<std::int64_t>::max();
    const auto next = sanitizeQuarryStyle(style, unlimited, unlimited);
    if (quarryStyle_ == next)
        return;
    quarryStyle_ = next;
    buildShell();
}
int Mine::upgradeLevel(const std::string& id) const {
    return options_["upgrades"].get(id, 0).asInt();
}
void Mine::reset(int rank, std::int64_t prestige, std::uint64_t seed) {
    rank = std::clamp(rank, 0, 25);
    prestige = std::max<std::int64_t>(0, prestige);
    if (building_ && !restoring_ && rank == rank_ && prestige == prestige_ && seed == 0 &&
        options_ == nextOptions_)
        return;
    if (nextOptions_.isNull())
        configure(Json());
    const auto sizePrestige =
        nextOptions_["shaft"].isObject()
            ? 0
            : nextOptions_.get("size_prestige", Json(::Json::Int64(prestige))).asInt64();
    beginReset(rank, prestige, seed, mineBounds(data_, sizePrestige));
}

void Mine::beginReset(int rank, std::int64_t prestige, std::uint64_t seed, const MineBounds& bounds) {
    const bool resized = resize(bounds);
    const bool layoutChanged = resized || options_.get("hub", false) != nextOptions_.get("hub", false) ||
                               options_["shaft"].isObject() != nextOptions_["shaft"].isObject();
    options_ = nextOptions_;
    rank_ = rank;
    prestige_ = prestige;
    seed_ =
        seed ? seed
             : hash(static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count()));
    ++generation_;
    removed_.clear();
    building_ = true;
    restoring_ = false;
    restore_ = Json();
    restorePalette_.clear();
    cursor_ = total_ = virtualMined_ = 0;
    resetRemaining_ = -1;
    blasts_.clear();
    bossBoxes_.clear();
    live_.clear();
    std::fill(cells_.begin(), cells_.end(), 0);
    std::fill(livePositions_.begin(), livePositions_.end(), Missing);
    dirty_.clear();
    std::fill(dirtyFlags_.begin(), dirtyFlags_.end(), false);
    // keep the previous surface visible during an ordinary refill.
    if (layoutChanged || seed)
        for (auto& chunk : chunks_)
            chunk.vertices.clear();
    updateMaterials();
    if (layoutChanged)
        buildShell();
    generateDiscoveries();
}

void Mine::setProgress(int rank, std::int64_t prestige) {
    // saves validate the lifetime count even when the excavation stays in place.
    prestige_ = prestige;
    setRank(rank);
}

void Mine::setRank(int rank) {
    rank = std::clamp(rank, 0, 25);
    if (rank == rank_)
        return;
    rank_ = rank;
    updateMaterials();
}

void Mine::updateMaterials() {
    Json region;
    for (const auto& row : data_.systems["regions"])
        if (row["id"] == options_["region"])
            region = row;
    layout_ = region.get("layout", "scattered").asString();
    // Each tier has a stone/ore pair, ordered A through Z in mine.json.
    const auto& defs = data_.mine["blocks"];
    smooth_ = rank_ * 2 + 1;
    oreRatio_ = static_cast<float>(
        (rank_ == 25 ? 24.0 : std::min(24.0, 6.0 + rank_ * .16 + prestige_ * .16)) / 100.0);
    ore_ = 2 * std::min(25, rank_ + region.get("ore_offset", 0).asInt()) + 2;
    oreRatio_ = std::clamp(
        oreRatio_ + region.get("ore_bonus", 0).asFloat() + upgradeLevel("ore_density") * .02f, 0.f, .50f);
    if (options_["shaft"].isObject())
        for (const auto& condition : data_.systems["shaft"]["conditions"])
            if (condition["id"] == options_["shaft"]["condition"])
                oreRatio_ = std::clamp(oreRatio_ + condition["ore_bonus"].asFloat(), 0.f, .65f);
    const auto& themes = data_.systems["discoveries"]["themes"];
    themeName_ = themes.isArray() && rank_ < int(themes.size()) ? themes[rank_].asString() : "Stone";
    const auto tile = defs[smooth_ - 1].get("tile", "").asString();
    const auto colorAt = tile.find('#');
    Color tint = colorAt == std::string::npos ? Color{} : hexColor(tile.substr(colorAt, 7));
    sky_ = {.025f + tint.r * .035f, .03f + tint.g * .035f, .045f + tint.b * .035f, 1};
    if (options_["region"] != "quarry") {
        themeName_ = region.get("label", "Mine").asString() + " · " + themeName_;
        tint = hexColor(region.get("color", "#808080").asString());
        sky_ = {.025f + tint.r * .035f, .03f + tint.g * .035f, .045f + tint.b * .035f, 1};
    }
    if (options_["shaft"].isObject())
        themeName_ = "Shaft " + options_["shaft"]["depth"].asString() + " · " + themeName_;
    else
        sky_ = {.10f + tint.r * .06f, .13f + tint.g * .06f, .18f + tint.b * .06f, 1};
}

void Mine::generateDiscoveries() {
    std::fill(pocketCells_.begin(), pocketCells_.end(), 0);
    if (options_["shaft"].isObject())
        return;
    const auto& config = data_.systems["discoveries"];
    if (width_ < 9 || depth_ < 9 || height_ < 6)
        return;
    if (random(seed_ + 811) >= std::clamp(config.get("pocket_chance", 0).asDouble(), 0.0, 1.0))
        return;
    Cell centre{minimum_.x + 2 + int(hash(seed_ + 812) % (width_ - 4)),
                minimum_.y + 1 + int(hash(seed_ + 813) % (height_ - 3)),
                minimum_.z + 2 + int(hash(seed_ + 814) % (depth_ - 4))};
    const int count = std::clamp(config.get("pocket_blocks", 5).asInt() + upgradeLevel("pocket_size"), 1, 7);
    pocketCells_[index(centre)] = 1;
    for (int i = 0; i < count - 1; ++i)
        pocketCells_[index(
            {centre.x + Neighbours[i].x, centre.y + Neighbours[i].y, centre.z + Neighbours[i].z})] = 1;

}

int Mine::takePocketDrops(int limit) {
    const int count = std::min(pendingPocketDrops_, std::max(0, limit));
    pendingPocketDrops_ -= count;
    if (restoring_)
        restore_["pending_pocket_drops"] = pendingPocketDrops_;
    return count;
}

bool Mine::step(std::size_t cellBudget, std::size_t chunkBudget) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(3);
    std::size_t done = 0;
    if (building_ && cursor_ < cells_.size()) {
        // Keep the source snapshot string alive instead of copying it per cell.
        const char* begin = nullptr;
        const char* end = nullptr;
        if (restoring_)
            restore_["cells"].getString(&begin, &end);
        while (cursor_ < cells_.size() && done < cellBudget) {
            const auto i = cursor_++;
            const Cell c = position(i);
            std::uint8_t tile = 0;
            if (restoring_) {
                const auto n = std::string_view(Codes).find(begin[i]);
                if (n > 0)
                    tile = restorePalette_[n - 1];
            } else if (pocketCells_[i])
                tile = TerrainRankOre + 1;
            else {
                float chance = oreRatio_;
                if (layout_ == "seams") {
                    const float rich = std::min(1.f, oreRatio_ * 3);
                    chance = (c.x - minimum_.x + (c.z - minimum_.z) / 3) % 5 == 0
                                 ? rich
                                 : (oreRatio_ - rich * .2f) / .8f;
                } else if (layout_ == "bands")
                    chance *= (c.y - minimum_.y) % 3 == 0 ? 2.f : .5f;
                tile = random(seed_ ^ hash(i)) < chance ? TerrainRankOre + 1 : TerrainRankStone + 1;
            }
            cells_[i] = tile;
            if (tile) {
                livePositions_[i] = static_cast<std::uint32_t>(live_.size());
                live_.push_back(static_cast<std::uint32_t>(i));
            }
            ++done;
            if ((done & 63) == 0 && std::chrono::steady_clock::now() >= deadline)
                break;
        }
        if (cursor_ == cells_.size()) {
            total_ = live_.size();
            if (restoring_) {
                total_ = restore_["total_blocks"].asUInt64();
                virtualMined_ = restore_.get("virtual_mined", 0).asUInt64();
                resetRemaining_ = restore_.get("reset_remaining", -1).asDouble();
            }
            markAllDirty();
        }
    }
    if (!building_ || cursor_ == cells_.size()) {
        std::size_t built = 0;
        while (!dirty_.empty() && built < chunkBudget && std::chrono::steady_clock::now() < deadline) {
            auto chunk = dirty_.front();
            dirty_.pop_front();
            dirtyFlags_[chunk] = false;
            buildChunk(chunk);
            ++built;
        }
    }
    if (building_ && cursor_ == cells_.size() && dirty_.empty()) {
        building_ = restoring_ = false;
        restore_ = Json();
        restorePalette_.clear();
        scheduleReset();
        return true;
    }
    return false;
}
void Mine::markDirty(Cell c) {
    if (!inside(c))
        return;
    const auto n = static_cast<std::size_t>((c.x - minimum_.x) / ChunkSize) +
                   ((c.z - minimum_.z) / ChunkSize) * chunkX_ +
                   ((c.y - minimum_.y) / ChunkSize) * chunkX_ * chunkZ_;
    if (!dirtyFlags_[n]) {
        dirtyFlags_[n] = true;
        dirty_.push_back(n);
    }
}
void Mine::markAllDirty() {
    // the walls and floor enclose a fresh fill. only saved tunnels expose lower chunks.
    const auto first = restoring_ ? 0 : chunks_.size() - chunkX_ * chunkZ_;
    for (std::size_t i = 0; i < first; ++i)
        chunks_[i].vertices.clear();
    for (std::size_t i = first; i < chunks_.size(); ++i)
        if (!dirtyFlags_[i]) {
            dirtyFlags_[i] = true;
            dirty_.push_back(i);
        }
}
void Mine::buildChunk(std::size_t n) {
    auto& mesh = chunks_[n];
    mesh.vertices.clear();
    const Cell low = {minimum_.x + static_cast<int>(n % chunkX_) * ChunkSize,
                      minimum_.y + static_cast<int>(n / (chunkX_ * chunkZ_)) * ChunkSize,
                      minimum_.z + static_cast<int>((n / chunkX_) % chunkZ_) * ChunkSize};
    const Cell high = {std::min(maximum_.x, low.x + ChunkSize - 1),
                       std::min(maximum_.y, low.y + ChunkSize - 1),
                       std::min(maximum_.z, low.z + ChunkSize - 1)};
    mesh.minimum = {low.x - .5f, low.y - .5f, low.z - .5f};
    mesh.maximum = {high.x + .5f, high.y + .5f, high.z + .5f};
    for (int y = low.y; y <= high.y; ++y)
        for (int z = low.z; z <= high.z; ++z)
            for (int x = low.x; x <= high.x; ++x) {
                const Cell c{x, y, z};
                const int tile = code(c);
                if (!tile)
                    continue;
                for (int side = 0; side < 6; ++side) {
                    const auto d = Neighbours[side];
                    const Cell other{x + d.x, y + d.y, z + d.z};
                    if (!solid(other)) {
                        int atlasTile = pocketCells_[index(c)] ? TerrainPocketTile : tile - 1;
                        face(mesh.vertices,
                             {static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)}, side,
                             atlasTile);
                    }
                }
            }
    mesh.revision = nextMeshRevision();
}
void Mine::buildShell() {
    shellMesh_.vertices.clear();
    pumpkins_.clear();
    buildScenery();
    for (const auto& box : shell_)
        boxMesh(shellMesh_.vertices, box.low, box.high, box.tile);
    if (options_.get("hub", false).asBool() && buildings_.isNull())
        buildings_ = buildings();
    // shallow pools and falling water are visual surfaces, never collision walls.
    shell_.erase(std::remove_if(shell_.begin(), shell_.end(),
                                [](const auto& box) { return box.tile == TerrainWaterTile; }), shell_.end());
    for (const auto& plant : plants_) {
        const Vec3 centre = plant.position + Vec3{0, plant.height * .5f, 0};
        const auto start = shellMesh_.vertices.size();
        face(shellMesh_.vertices, centre, 0, plant.tile, {plant.height, plant.height, 0});
        face(shellMesh_.vertices, centre, 1, plant.tile, {plant.height, plant.height, 0});
        face(shellMesh_.vertices, centre, 2, plant.tile, {0, plant.height, plant.height});
        face(shellMesh_.vertices, centre, 3, plant.tile, {0, plant.height, plant.height});
        for (auto i = start; i < shellMesh_.vertices.size(); ++i) {
            auto& vertex = shellMesh_.vertices[i];
            const float x = vertex.x - centre.x, z = vertex.z - centre.z;
            vertex.x = centre.x + (x - z) * .70710678f;
            vertex.z = centre.z + (x + z) * .70710678f;
        }
    }
    shellMesh_.revision = nextMeshRevision();
}
std::string Mine::dig(Cell c) {
    if (building_ || !inside(c))
        return "";
    const auto i = index(c);
    const auto id = blockId(c);
    if (id.empty())
        return "";
    if (pocketCells_[i])
        pendingPocketDrops_ = std::min(1000000000, pendingPocketDrops_ + 1);
    if (sharing_)
        removed_.push_back(static_cast<std::uint32_t>(i));
    removeCell(c, i);
    return id;
}

void Mine::shareChanges(bool enabled) {
    sharing_ = enabled;
    if (!enabled)
        removed_.clear();
}

Json Mine::sharedLayout() const {
    Json layout;
    layout["rank"] = rank_;
    layout["prestige"] = static_cast<::Json::Int64>(prestige_);
    layout["seed"] = std::to_string(seed_);
    layout["options"] = options_;
    return layout;
}

Json Mine::takeRemovals() {
    Json result(::Json::arrayValue);
    while (!removed_.empty() && result.size() < 8192) {
        result.append(removed_.front());
        removed_.pop_front();
    }
    return result;
}

void Mine::applyRemovals(const Json& indices) {
    if (building_ || !indices.isArray())
        return;
    for (const auto& value : indices) {
        if (!value.isUInt())
            continue;
        const auto i = value.asUInt();
        if (i < cells_.size() && cells_[i])
            removeCell(position(i), i);
    }
}

// remote breaks update geometry without awarding drops or sending another break.
void Mine::removeCell(Cell c, std::size_t i) {
    pocketCells_[i] = 0;
    cells_[i] = 0;
    const auto p = livePositions_[i], last = live_.back();
    live_[p] = last;
    livePositions_[last] = p;
    live_.pop_back();
    livePositions_[i] = Missing;
    markDirty(c);
    for (auto d : Neighbours)
        markDirty({c.x + d.x, c.y + d.y, c.z + d.z});
    scheduleReset();
}
bool Mine::nextTarget(Cell& cell) const {
    if (building_ || live_.empty())
        return false;
    cell = position(live_.back());
    return true;
}
double Mine::minedRatio() const {
    return total_ ? std::clamp(1.0 - (static_cast<double>(live_.size()) - virtualMined_) / total_, 0.0, 1.0)
                  : 0;
}
void Mine::scheduleReset() {
    if (resetRemaining_ < 0 && resetDelay_ > 0 &&
        ((resetRatio_ > 0 && minedRatio() >= resetRatio_) || live_.empty()))
        resetRemaining_ = resetDelay_;
}
void Mine::tick(double seconds) {
    if (options_["shaft"].isObject() && minedRatio() < .7)
        return;
    if (!building_ && resetRemaining_ >= 0 && std::isfinite(seconds) && seconds >= 0) {
        resetRemaining_ = std::max(0.0, resetRemaining_ - seconds);
        if (resetRemaining_ <= 0)
            reset(rank_, prestige_);
    }
}
std::size_t Mine::enchantTargetCount(const std::string& id, int level, Cell origin,
                                     std::string* materials) const {
    if (materials)
        materials->clear();
    if (building_)
        return 0;
    if (id == "veinminer")
        return virtualMined_ >= live_.size() ? 0 : live_.size() - virtualMined_;
    std::size_t count = 0;
    auto capture = [&](Cell cell) {
        const int block = blockCode(code(cell));
        if (!block)
            return;
        ++count;
        // one printable byte per block preserves the active tier across rank changes and saves.
        if (materials)
            materials->push_back(static_cast<char>('0' + block - 1));
    };
    if (id == "jackhammer") {
        for (int z = minimum_.z; z <= maximum_.z; ++z)
            for (int x = minimum_.x; x <= maximum_.x; ++x)
                capture({x, origin.y, z});
        return count;
    }
    const int radius = level >= 2500 ? 2 : 1;
    for (int y = -radius; y <= radius; ++y)
        for (int z = -radius; z <= radius; ++z)
            for (int x = -radius; x <= radius; ++x) {
                if (x == 0 && y == 0 && z == 0)
                    continue;
                if (level < 250 && (y != 0 || std::abs(x) + std::abs(z) > 1))
                    continue;
                capture({origin.x + x, origin.y + y, origin.z + z});
            }
    return count;
}
void Mine::applyVirtualMining(std::size_t count, std::uint64_t generation) {
    if (options_["shaft"].isObject())
        return;
    if (generation == generation_) {
        const auto limit = building_ ? cells_.size() : total_;
        virtualMined_ += std::min(count, limit - std::min(limit, virtualMined_));
        if (!building_)
            scheduleReset();
    }
}
bool Mine::queueBlast(Cell centre, int radius) {
    if (building_ || radius < 1 || radius > 20 || blasts_.size() >= 4)
        return false;
    if (centre.x < minimum_.x - 20 || centre.x > maximum_.x + 20 || centre.y < minimum_.y - 20 ||
        centre.y > maximum_.y + 20 || centre.z < minimum_.z - 20 || centre.z > maximum_.z + 20)
        return false;
    const Cell low{std::max(minimum_.x, centre.x - radius), std::max(minimum_.y, centre.y - radius),
                   std::max(minimum_.z, centre.z - radius)};
    const Cell high{std::min(maximum_.x, centre.x + radius), std::min(maximum_.y, centre.y + radius),
                    std::min(maximum_.z, centre.z + radius)};
    if (low.x > high.x || low.y > high.y || low.z > high.z)
        return false;
    blasts_.push_back({centre, low, high, low, radius, generation_});
    return true;
}
std::vector<MinedCell> Mine::advanceBlasts(std::size_t budget) {
    std::vector<MinedCell> removed;
    if (building_)
        return removed;
    budget = std::min<std::size_t>(budget, 512);
    removed.reserve(budget);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::microseconds(1500);
    while (!blasts_.empty() && budget-- && std::chrono::steady_clock::now() < deadline) {
        auto& job = blasts_.front();
        if (job.generation != generation_) {
            blasts_.pop_front();
            continue;
        }
        const auto c = job.cursor;
        const int x = c.x - job.centre.x, y = c.y - job.centre.y, z = c.z - job.centre.z;
        if (x * x + y * y + z * z <= job.radius * job.radius) {
            auto block = dig(c);
            if (!block.empty())
                removed.push_back({c, std::move(block)});
        }
        if (++job.cursor.x > job.high.x) {
            job.cursor.x = job.low.x;
            if (++job.cursor.z > job.high.z) {
                job.cursor.z = job.low.z;
                ++job.cursor.y;
            }
        }
        if (job.cursor.y > job.high.y)
            blasts_.pop_front();
    }
    return removed;
}
void Mine::encodeCells(Json& out) const {
    // Imported blocks can share a material with the new rank. Encode each ID only once.
    std::array<char, 256> encoded{};
    encoded[0] = '0';
    Json palette(::Json::arrayValue);
    auto encode = [&](int tile) {
        const int id = blockCode(tile);
        if (!encoded[id]) {
            palette.append(data_.mine["blocks"][id - 1]["id"]);
            encoded[id] = Codes[palette.size()];
        }
        return encoded[id];
    };
    std::string cells;
    if (restoring_) {
        cells = restore_["cells"].asString();
        for (auto& c : cells)
            if (c != '0')
                c = encode(restorePalette_[std::string_view(Codes).find(c) - 1]);
    } else {
        cells.resize(cells_.size());
        std::transform(cells_.begin(), cells_.end(), cells.begin(), encode);
    }
    if (palette.empty())
        palette.append(data_.mine["blocks"][smooth_ - 1]["id"]);
    out["palette"] = std::move(palette);
    out["cells"] = std::move(cells);
}

Json Mine::snapshot() const {
    if (building_) {
        if (restoring_) {
            if (restore_["rank_index"].asInt() == rank_)
                return restore_;
            Json pending = restore_;
            pending["rank_index"] = rank_;
            encodeCells(pending);
            return pending;
        }
        Json pending;
        pending["version"] = 1;
        pending["refill"] = true;
        pending["seed"] = static_cast<::Json::UInt64>(seed_);
        pending["options"] = options_;
        pending["pending_pocket_drops"] = pendingPocketDrops_;
        return pending;
    }
    Json out;
    out["version"] = 1;
    out["size"].append(width_);
    out["size"].append(height_);
    out["size"].append(depth_);
    out["minimum"].append(minimum_.x);
    out["minimum"].append(minimum_.y);
    out["minimum"].append(minimum_.z);
    out["rank_index"] = rank_;
    out["total_prestige"] = static_cast<::Json::Int64>(prestige_);
    encodeCells(out);
    out["total_blocks"] = static_cast<::Json::UInt64>(total_);
    out["virtual_mined"] = static_cast<::Json::UInt64>(virtualMined_);
    out["reset_remaining"] = resetRemaining_;
    out["seed"] = static_cast<::Json::UInt64>(seed_);
    out["options"] = options_;
    out["pocket_cells"] = Json(::Json::arrayValue);
    for (std::size_t i = 0; i < pocketCells_.size(); ++i)
        if (pocketCells_[i])
            out["pocket_cells"].append(static_cast<::Json::UInt64>(i));
    out["pending_pocket_drops"] = pendingPocketDrops_;
    return out;
}
bool Mine::loadSnapshot(const Json& source, int rank, std::int64_t prestige) {
    if (!source.isObject() || !integer(source["version"], 1, 1))
        return false;
    int pending = 0;
    if (source.isMember("pending_pocket_drops")) {
        if (!integer(source["pending_pocket_drops"], 0, 1000000000))
            return false;
        pending = source["pending_pocket_drops"].asInt();
    } else if (source.isMember("pending_relics")) {
        // retain undelivered ore rewards from saves made before collectible skins were removed.
        if (!source["pending_relics"].isObject() || source["pending_relics"].size() > 3)
            return false;
        for (const auto& amount : source["pending_relics"]) {
            if (!integer(amount, 0, 1000000000))
                return false;
            pending = std::min(1000000000, pending + amount.asInt());
        }
    }
    if (source["refill"].isBool() && source["refill"].asBool()) {
        const Json desired = nextOptions_;
        configure(source["options"]);
        reset(rank, prestige, source["seed"].isUInt64() ? source["seed"].asUInt64() : 0);
        nextOptions_ = desired.isNull() ? options_ : desired;
        pendingPocketDrops_ = pending;
        return true;
    }
    const auto& size = source["size"];
    if (!size.isArray() || size.size() != 3 || !integer(size[0], 2, 100) || !integer(size[1], 2, 50) ||
        !integer(size[2], 2, 100))
        return false;
    const auto& minimum = source["minimum"];
    if (!minimum.isNull() && (!minimum.isArray() || minimum.size() != 3))
        return false;
    MineBounds bounds{};
    bool matched = false;
    for (int p = 0; p <= MineSizePrestigeCap; ++p) {
        const auto candidate = mineBounds(data_, p);
        if (size[0].asInt() != candidate.maximum.x - candidate.minimum.x + 1 ||
            size[1].asInt() != candidate.maximum.y - candidate.minimum.y + 1 ||
            size[2].asInt() != candidate.maximum.z - candidate.minimum.z + 1)
            continue;
        if (!minimum.isNull() && (!integer(minimum[0], candidate.minimum.x, candidate.minimum.x) ||
                                  !integer(minimum[1], candidate.minimum.y, candidate.minimum.y) ||
                                  !integer(minimum[2], candidate.minimum.z, candidate.minimum.z)))
            continue;
        bounds = candidate;
        matched = true;
        break;
    }
    if (!matched)
        return false;
    const auto cellCount = std::size_t(size[0].asInt()) * size[1].asInt() * size[2].asInt();
    if (!integer(source["rank_index"], 0, 25) || source["rank_index"].asInt() != rank ||
        !integer(source["total_prestige"], 0, 9e15) || source["total_prestige"].asInt64() != prestige)
        return false;
    const auto& palette = source["palette"];
    if (!palette.isArray() || palette.empty() || palette.size() > 61 || !source["cells"].isString())
        return false;
    std::vector<std::uint8_t> mapped;
    std::set<std::string> seen;
    for (const auto& id : palette) {
        if (!id.isString() || id.asString().size() > 64 || !seen.insert(id.asString()).second)
            return false;
        unsigned found = 0;
        for (unsigned i = 0; i < data_.mine["blocks"].size() && i < 61; ++i)
            if (data_.mine["blocks"][i]["id"] == id) {
                found = i + 1;
                break;
            }
        if (found == 0)
            return false;
        mapped.push_back(static_cast<std::uint8_t>(found));
    }
    const auto cells = source["cells"].asString();
    if (cells.size() != cellCount)
        return false;
    std::size_t remaining = 0;
    for (char c : cells) {
        const auto n = std::string_view(Codes).find(c);
        if (n == std::string_view::npos || n > palette.size())
            return false;
        if (n)
            ++remaining;
    }
    if (!integer(source["total_blocks"], std::max<std::size_t>(1, remaining), cellCount) ||
        !integer(source.get("virtual_mined", 0), 0, source["total_blocks"].asDouble()))
        return false;
    const auto countdown = source.get("reset_remaining", -1);
    if (!countdown.isNumeric() || !std::isfinite(countdown.asDouble()) || countdown.asDouble() < -1 ||
        countdown.asDouble() > 30)
        return false;
    std::vector<std::uint8_t> pockets(cellCount);
    Json savedPockets(::Json::arrayValue);
    const auto& oldPockets = source.isMember("pocket_cells") ? source["pocket_cells"] : source["relic_cells"];
    if (!oldPockets.isNull()) {
        if (!oldPockets.isArray() || oldPockets.size() > 7)
            return false;
        for (const auto& row : oldPockets) {
            const auto& value = row.isObject() ? row["index"] : row;
            if (!integer(value, 0, cellCount - 1))
                return false;
            const auto at = value.asUInt64();
            if (pockets[at] || cells[at] == '0')
                return false;
            pockets[at] = 1;
            savedPockets.append(value);
        }
    }
    const auto seed = source["seed"].isUInt64() ? source["seed"].asUInt64() : 1;
    const Json desired = nextOptions_;
    configure(source["options"]);
    beginReset(rank, prestige, seed ? seed : 1, bounds);
    nextOptions_ = desired.isNull() ? options_ : desired;
    restoring_ = true;
    restore_ = source;
    restore_.removeMember("cave");
    restore_.removeMember("crate");
    restore_.removeMember("relic_cells");
    restore_.removeMember("pending_relics");
    restore_["pocket_cells"] = std::move(savedPockets);
    restore_["pending_pocket_drops"] = pending;
    // Keep explicitly placed, off-tier blocks from imported saves intact.
    for (auto& code : mapped) {
        if (code == smooth_)
            code = TerrainRankStone + 1;
        else if (code == ore_)
            code = TerrainRankOre + 1;
    }
    restorePalette_ = std::move(mapped);
    pocketCells_ = std::move(pockets);
    pendingPocketDrops_ = pending;
    return true;
}
} // namespace prison
