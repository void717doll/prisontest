#pragma once
#include "prison/game.hpp"
#include "prison/quarry.hpp"
#include "prison/world.hpp"

namespace prison {
inline void finishReset(Mine& mine) {
    while (mine.resetting() || mine.pendingChunks())
        mine.step(2048, 4);
}
inline void resetVisitorMine(Mine& mine, const Json& visit) {
    mine.takePocketDrops(std::numeric_limits<int>::max());
    mine.configure(visit["options"]);
    mine.setQuarryStyle(Json());
    mine.reset(visit["rank"].asInt(), visit["prestige"].asInt64());
}
inline void configureMine(Mine& mine, Game& game) {
    game.state["quarry_style"] = sanitizeQuarryStyle(
        game.state["quarry_style"], game.state["total_prestige"].asInt64(), game.state["rebirth"].asInt64());
    mine.configure(game.mineOptions());
    mine.setQuarryStyle(game.state["quarry_style"]);
}
inline void startMine(Mine& mine, Game& game, bool strict = false) {
    mine.takePocketDrops(std::numeric_limits<int>::max());
    configureMine(mine, game);
    const int rank = game.state["rank_index"].asInt();
    const auto prestige = game.state["total_prestige"].asInt64();
    if (mine.loadSnapshot(game.state["mine_state"], rank, prestige)) {
        // restore collisions and visible chunks before placing the player in a saved tunnel.
        finishReset(mine);
    } else if (strict && !game.state["mine_state"].empty())
        throw std::runtime_error("cannot restore private mine");
    else
        mine.reset(rank, prestige);
}
}
