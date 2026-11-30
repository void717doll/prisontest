#pragma once
#include "common.hpp"
#include <array>

namespace prison {
struct BossPart {
    Vec3 low, high;
};
struct BossHit {
    int part = -1;
    float distance = 0;
};
std::array<BossPart, 6> bossParts(const Json& boss);
int bossWeakPart(const Json& boss);
std::string bossWeakName(const Json& boss);
BossHit raycastBoss(const Json& boss, Vec3 eye, Vec3 direction, float reach);
} // namespace prison
