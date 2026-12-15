#pragma once
#include "world.hpp"

namespace prison {
struct RailPose {
    Vec3 center;
    float yaw;
    Vec3 lateral() const { return {std::sin(yaw), 0, std::cos(yaw)}; }
};

class MineTrack {
public:
    explicit MineTrack(const Mine& mine);
    RailPose at(float distance) const;
    float length() const;

private:
    Vec3 start;
    float width, depth;
};

struct Minecart {
    bool riding = false;
    float travel = 0, speed = 0, lapDistance = 0, lapTime = 0, bestTime = 0;
    int laps = 0;
    bool nearby(const MineTrack& track, Vec3 feet) const;
    void board();
    float advance(const MineTrack& track, float dt, bool boost, bool brake);
    Vec3 dismount(const Mine& mine, const MineTrack& track);
};

void drawMinecart(Vec3 center, float yaw, float travel);
void drawYardLife(const Mine& mine, float seconds);
} // namespace prison
