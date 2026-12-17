#pragma once

#include <cmath>
#include <cstdint>
#include <utility>

namespace combat {
constexpr bool SingleHand(unsigned mode) { return mode == 1 || mode == 2; }

struct LaunchRequest {
    const void* owner{};
    const void* weapon{};
    std::uint32_t start{};

    bool Consume(const void* currentOwner, const void* drawnWeapon, std::uint32_t now)
    {
        const auto request = std::exchange(*this, LaunchRequest{});
        return request.owner && request.weapon && currentOwner == request.owner &&
            drawnWeapon == request.weapon && now - request.start <= 4000;
    }
};

struct Velocity {
    float x, y, z;
};

inline bool Accelerate(Velocity& velocity)
{
    const float horizontal = std::hypot(velocity.x, velocity.z);
    if (!std::isfinite(velocity.y) || !std::isfinite(horizontal) || horizontal < 0.01f || horizontal >= 60.0f)
        return false;
    const float scale = std::fmin(1.75f, 60.0f / horizontal);
    velocity.x *= scale;
    velocity.z *= scale;
    return true;
}
}
