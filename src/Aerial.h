#pragma once

#include "Grenade.h"

#include <algorithm>

namespace combat {
struct FighterPass {
    float turn{}, roll{}, pitch{};
    bool active{}, fire{};
};

inline FighterPass PlanFighterPass(const MuzzleFrame& aircraft, Velocity target)
{
    const Velocity delta{target.x - aircraft.position[0], target.y - aircraft.position[1],
        target.z - aircraft.position[2]};
    const float distance = std::sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
    if (!(distance >= 20.0f && distance < 420.0f))
        return {};
    const float side = (delta.x * aircraft.right[0] + delta.z * aircraft.right[2]) / distance;
    const float ahead = -(delta.x * aircraft.forward[0] + delta.z * aircraft.forward[2]) / distance;
    if (distance < 75.0f)
        return {0.0f, std::clamp(aircraft.right[1] * 1.4f, -0.65f, 0.65f),
            std::clamp(0.25f + aircraft.forward[1], -0.4f, 0.45f), true, false};

    const float heading = std::atan2(side, ahead);
    const float desiredBank = std::clamp(heading * 0.75f, -0.55f, 0.55f);
    const float elevation = std::clamp(delta.y / distance, -0.16f, 0.22f);
    const float roll = std::clamp((desiredBank + aircraft.right[1]) * 1.6f, -0.75f, 0.75f);
    const float pitch = std::clamp((elevation + aircraft.forward[1]) * 1.8f, -0.55f, 0.55f);
    const float alignment = ahead - delta.y * aircraft.forward[1] / distance;
    return {std::clamp(heading * 0.25f, -0.45f, 0.45f), roll, pitch, true, distance <= 185.0f && alignment > 0.989f};
}
}
