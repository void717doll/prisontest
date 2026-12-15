#pragma once
#include "common.hpp"
#include <array>

namespace prison {
struct BossPart {
    Vec3 low, high;
};
constexpr float BossScale = 1.5f;
const std::array<BossPart, 7>& bossParts();
} // namespace prison
