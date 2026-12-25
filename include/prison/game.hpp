#pragma once
#include "common.hpp"
#include <ctime>
#include <deque>
#include <random>
namespace prison {
constexpr int RushBlocks = 250;
constexpr int RushSeconds = 45;
constexpr const char* RushLabels[] = {"", "2x mining money", "3x mining tokens", "2x mining EXP"};
constexpr int VaultPageSize = 54;
constexpr int MaxVaultPages = 25;
struct PlayerCosmetic {
    const char* id;
    const char* label;
    const char* description;
    int price;
    bool prestige;
    const char* tagColor = nullptr;
    const char* endColor = nullptr;
    const char* slot() const { return tagColor ? "chat_tag" : "player_effect"; }
};
inline constexpr PlayerCosmetic playerCosmetics[] = {
    {"stars", "Stars", "Gold stars orbit your shoulders", 50, false},
    {"fire", "Fire", "Embers rise around your boots", 100, false},
    {"snow", "Snow", "Ice flakes drift around your head", 150, false},
    {"blood", "Blood trail", "Crimson drops follow your steps", 5, true},
    {"rainbow", "Rainbow trail", "Six colours follow your path", 10, true},
    {"void", "Void", "Twin spirals of violet sparks", 15, true},
    {"miner", "Miner", "", 0, false, "#9fe1b9"},
    {"rookie", "Rookie", "", 5, false, "#a6cff5"},
    {"lucky", "Lucky", "", 15, false, "#ffd564"},
    {"chill", "Chill", "", 25, false, "#70e8f4"},
    {"love", "love", "", 50, false, "#ff659f", "#ffd5e7"},
    {"ez", "EZ", "", 80, false, "#62f3ff", "#c383ff"},
    {"op", "OP", "", 120, false, "#ffdb5b", "#ff604d"},
    {"tryhard", "Tryhard", "", 180, false, "#ff4747", "#ffcf55"},
    {"phantom", "Phantom", "", 4, true, "#9f82ff", "#79ffea"},
    {"inferno", "Inferno", "", 8, true, "#ff4141", "#ffed81"},
    {"aurora", "Aurora", "", 12, true, "#50ffc8", "#be79ff"},
    {"eternal", "Eternal", "", 20, true, "#ffa1dd", "#5dcaff"},
};
struct TimedMultiplier {
    double amount = 1, remaining = 0, duration = 0;
};
enum class StatisticFormat { Count, Time, Currency };
struct Milestone {
    std::string key, title, objective;
    double progress;
    ::Json::Int64 target;
    int points;
    bool claimed;
    bool ready() const { return !claimed && progress >= target; }
};
struct StatisticDefinition {
    const char* id;
    const char* label;
    const char* category;
    StatisticFormat format = StatisticFormat::Count;
};
const std::vector<StatisticDefinition>& statisticDefinitions();
const std::vector<std::string>& procEnchantIds();
class Game {
  public:
    explicit Game(const Data& source);
    const Data& data;
    Json state;
    std::mt19937_64 random{std::random_device{}()};
    void newWorld(bool devmode = false);
    void loadSnapshot(const Json& snapshot);
    Json snapshot() const;
    void addStatistic(const std::string& id, double amount = 1);
    double statistic(const std::string& id) const;
    void recordEnchantProc(const std::string& id);
    double enchantProcCount(const std::string& id) const;
    static constexpr int PrestigeShopCap = 134164078; // largest level payable with MaxProgress points
    static double shopPercent(int level);
    ::Json::Int64 permanentBalance(bool perk) const;
    Result toggleCosmetic(const std::string& id);
    Result buyPermanent(const std::string& kind, bool perk);
    double blocksPerMinute() const;
    void recordMiningIncome(double money, double tokens, int blocks = 0);
    void recordEnchantPayout(const std::string& id, const std::string& wallet, double amount);
    Json captureRewardContext() const;
    double procChance(const std::string& id) const;
    bool skill(const char* track, int tier) const;
    std::string collectGoldenBlock();
    int rushDuration(int kind) const;
    double rampageBonus() const;
    void loadBoss();
    bool spawnBoss(bool development = false);
    bool tickBoss(double seconds);
    Result claimBossReward();
    MiningReward mineBlock(const std::string& blockId, bool allowProcs = true, bool manual = true,
                           const std::string& source = "manual", const Json& context = Json(),
                           MiningReward* pending = nullptr);
    void payMiningReward(MiningReward& reward, int blocks);
    void finishProc(int virtualBlocks, int compressedBlocks, const Json& context = Json());
    void awardBomb(int removed, int samples, int side, const Json& context, const Json& sample);
    void tick(double seconds, bool pauseRampage = false);
    int tickAutominer(double seconds, const Json& sample);
    int autominerTickCost() const;
    Result autoProgression(bool rewardsPending = false);
    Result rankUp(bool maximum = false);
    ::Json::Int64 rankRewardEarned(int index) const;
    ::Json::Int64 rankRewardPending(int index) const;
    Json rankRewardPreview(int index) const;
    bool rankRewardUnlocked(int index) const;
    bool rankRewardClaimed(int index) const;
    Result claimRankReward(int index);
    Result prestige(bool confirmed = false);
    Result rebirth(bool confirmed = false);
    Result buyEnchant(const std::string& id, int count = 1);
    void loadTutorial();
    int tutorialStep() const;
    void tutorialEvent(const std::string& event);
    Result tutorialAction(const std::string& action);
    static constexpr int MaxEnchantPrestige = 5;
    int enchantPrestige(const std::string& id) const;
    Result prestigeEnchant(const std::string& id);
    Result prestigeParts();
    double boost(const std::string& kind) const;
    TimedMultiplier activeMultiplier(const std::string& kind) const;
    double pickXpNeeded(int level) const;
    int crystalSlots() const;
    const Json& petMutation(const Json& pet) const;
    double mutationBonus(const std::string& kind) const;
    void rollPetMutation(Json& pet);
    double rankCost(int index) const;
    double prestigeCost() const;
    int rebirthTarget() const;
    int nextPrestigeLevel() const;
    double enchantCost(const std::string& id, int count = 1) const;
    int activeEnchantLevel(const std::string& id) const;
    int enchantLevel(const std::string& id) const;
    std::string enchantCurrency(const std::string& id) const;
    std::string currencyName(const std::string& id) const;
    void premiumDrops(const Json& context);
    void awardJackpot();
    Json makeRobot(const std::string& kind = "");
    double robotMultiplier(const Json& robot) const;
    int robotFuelCost(const Json& robot) const;
    Json consumeRobotFuel(int blocks);
    Json robotUpgradeQuote(int index, int levels) const;
    void loadEndgame();
    void tickEndgame(double seconds);
    void rollEndgame(std::vector<Proc>& procs);
    double endgameMultiplier(const std::string& id) const;
    void recordIncome(const MiningReward& reward);
    void addPetExperience(int amount);
    bool giveItem(Json item, bool automatic = false);
    void returnStoredItems();
    Result transfer(const std::string& from, int index, const std::string& to, int target = -1);
    Result useItem(int index);
    Result activateHeld(int index, bool primary);
    Result itemAction(const std::string& action, const Json& args = Json());
    int petFoodValue(const Json& pet) const;
    Json crystalConversionQuote(int index) const;
    Json crystalCombineQuote(const Json& selected) const;
    Json multiplierRecipes() const;
    void autoCombine();
    const Json& pointShopProducts() const;
    std::string filterPattern(const Json& item, bool family = false) const;
    Json filterProfile(const Json& settings) const;
    void awardPocketDrops(int count);
    Json mineOptions() const;
    Json mineUpgradeQuote(const std::string& id) const;
    const Json& specialization(const std::string& id) const;
    Json specializationModifiers() const;
    void loadShaft();
    bool inShaft() const;
    bool shaftComplete() const;
    const Json& shaftCondition() const;
    Json shaftFloor(::Json::Int64 depth) const;
    Result shaftAction(const std::string& action, const Json& args = Json());
    bool recordShaftMining(int blocks);
    Result progressionAction(const std::string& action, const Json& args);
    void loadProgression();
    void recordMining(int blocks, int ores, const Json& context);
    Json contractChoices() const;
    std::string contractText(const Json& contract) const;
    void recordProgress(const std::string& kind, int count, const Json& context);
    Json expeditionQuote(int inventoryIndex) const;
    std::vector<Milestone> milestones() const;
    Result claimMilestones();
    int activityPoints(int base) const;
    Json dailyReward(std::time_t now = std::time(nullptr)) const;
    Result claimDailyReward(std::time_t now = std::time(nullptr));
    int vaultPages() const;
    Json vaultSlots(int page) const;
    std::string vaultName(int page) const;
    double nextVaultCost() const;
    Result command(const std::string& text);
    Result giveTestItem(const Json& fields);
    Result customizeTestPick(const Json& fields);
    void tickItems(double seconds, int blocks = 0, int hatcheryLevel = -1);
    std::string itemName(const Json& item) const;
    std::vector<std::string> itemLore(const Json& item) const;

  private:
    std::string mineBossBlock();
    void advanceRampage();
    void loadDailyRewards();
    Result developmentCommand(const std::string& name, const std::vector<std::string>& args);
    Result configureFilter(const std::string& action, const Json& args);
    double autominerElapsed_ = 0;
    struct Income {
        double second = 0, money = 0, tokens = 0, blocks = 0;
    };
    std::deque<double> directHits_;
    std::deque<Income> recentIncome_;
    std::deque<Income> miningIncome_;
    void resetRecords();
    void loadRecords(const Json& snapshot);
    void saveRecords(Json& snapshot) const;
    void completePrestigeRecord();
    bool endgameReady(const std::string& id) const;
    bool activateEndgame(const std::string& id, std::vector<Proc>& procs);
};
} // namespace prison
