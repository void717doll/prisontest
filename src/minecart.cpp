#include "prison/minecart.hpp"

namespace prison {
namespace {
constexpr float Radius = 2.25f, QuarterTurn = 1.570796327f;
constexpr float Bend = Radius * QuarterTurn;
}

MineTrack::MineTrack(const Mine& mine) {
    const float left = mine.minimum().x - 3.9f, right = mine.maximum().x + 3.9f;
    const float front = mine.maximum().z + 6.05f, back = mine.minimum().z - 3.9f;
    start = {left + Radius, 1.64f, front};
    width = right - left - 2 * Radius;
    depth = front - back - 2 * Radius;
}

float MineTrack::length() const {
    return 2 * (width + depth) + 4 * Bend;
}

RailPose MineTrack::at(float distance) const {
    // The cart starts on the front straight, a few steps right of spawn.
    float remaining = std::fmod(distance + width * .5f + std::min(5.f, width * .3f), length());
    if (remaining < 0)
        remaining += length();
    Vec3 point = start;
    for (int side = 0; side < 4; ++side) {
        const float yaw = side * QuarterTurn;
        const Vec3 forward{std::cos(yaw), 0, -std::sin(yaw)};
        const float straight = side % 2 ? depth : width;
        if (remaining <= straight)
            return {point + forward * remaining, yaw};
        point = point + forward * straight;
        remaining -= straight;
        const Vec3 pivot = point - RailPose{point, yaw}.lateral() * Radius;
        const float angle = yaw + std::min(remaining, Bend) / Radius;
        point = pivot + RailPose{point, angle}.lateral() * Radius;
        if (remaining <= Bend)
            return {point, angle};
        remaining -= Bend;
    }
    return {start, 0};
}

bool Minecart::nearby(const MineTrack& track, Vec3 feet) const {
    const Vec3 d = feet - track.at(travel).center;
    return std::abs(d.y) < 1.8f && d.x * d.x + d.z * d.z < 9.f;
}

void Minecart::board() {
    riding = true;
    lapTime = lapDistance = speed = 0;
    laps = 0;
}

float Minecart::advance(const MineTrack& track, float dt, bool boost, bool brake) {
    if (!riding || dt <= 0)
        return 0;
    // Ease off before a bend so the camera never whips round at full boost.
    const float heading = track.at(travel).yaw;
    const float turn = std::abs(std::remainder(track.at(travel + 4.5f).yaw - heading, 4 * QuarterTurn));
    const float target = brake ? 0.f : turn > .01f ? 4.5f : boost ? 12.f : 5.f;
    const float step = dt * (speed > target ? 18.f : 6.f);
    const float before = speed;
    speed += std::clamp(target - speed, -step, step);
    const float moved = (before + speed) * .5f * dt;
    travel = std::fmod(travel + moved, track.length());
    lapDistance += moved;
    lapTime += dt;
    if (lapDistance < track.length())
        return 0;
    lapDistance -= track.length();
    const float extra = dt * lapDistance / moved;
    const float time = lapTime - extra;
    lapTime = extra;
    ++laps;
    if (!bestTime || time < bestTime)
        bestTime = time;
    return time;
}

Vec3 Minecart::dismount(const Mine& mine, const MineTrack& track) {
    riding = false;
    speed = 0;
    const auto pose = track.at(travel);
    for (float offset : {-1.25f, 1.25f}) {
        const Vec3 feet = pose.center + pose.lateral() * offset;
        if (mine.spaceFree(feet, .3f, 1.8f))
            return feet;
    }
    return mine.spawn();
}
} // namespace prison
