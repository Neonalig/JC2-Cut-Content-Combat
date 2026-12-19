#pragma once

#include <cmath>
#include <cstdint>
#include <utility>

namespace combat {
constexpr bool SingleHand(unsigned mode) { return mode == 1 || mode == 2; }
constexpr bool DualWield(unsigned mode) { return mode == 4; }

/// Fire Left in Fine Aim, from the OffhandLaunch setting.
enum class Offhand { Disabled, Alone, DualWield, LeftHandFire };

constexpr Offhand ReadOffhand(int value)
{
    return value <= 0 ? Offhand::Disabled : value >= 3 ? Offhand::LeftHandFire : static_cast<Offhand>(value);
}

/// Whether stock dual wield input should fire the left gun in Fine Aim.
/// <remarks>Weapon class 2 is the scoped class whose Fire Right enters Fine Aim.</remarks>
constexpr bool OpenLeftHand(unsigned mode, bool fineAim, bool signature, unsigned rightClass)
{
    return DualWield(mode) && fineAim && !signature && rightClass != 2;
}

struct OffhandInput {
    const void* owner{};
    unsigned generation{};
    bool pressed{};

    bool Pressed(const void* input, unsigned currentGeneration, unsigned offhand, unsigned primary, unsigned grenade)
    {
        if (owner != input || generation != currentGeneration)
            *this = {input, currentGeneration, false};
        if (offhand != 2)
        {
            pressed = offhand == 3;
            return false;
        }
        const bool first = !std::exchange(pressed, true);
        return first && primary != 2 && primary != 3 && grenade != 2 && grenade != 3;
    }
};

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

struct alignas(16) MuzzleFrame {
    float right[4], up[4], forward[4], position[4];

    bool Near(Velocity character, float maximumDistance = 3.0f) const
    {
        const auto validAxis = [](const float (&axis)[4]) {
            const float length = axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2];
            return length > 0.5f && length < 1.5f && std::abs(axis[3]) < 0.01f;
        };
        const float x = position[0] - character.x;
        const float y = position[1] - character.y;
        const float z = position[2] - character.z;
        return x * x + y * y + z * z < maximumDistance * maximumDistance && std::abs(position[3] - 1.0f) < 0.01f &&
            validAxis(right) && validAxis(up) && validAxis(forward);
    }
};

struct SuppressedThrow {
    const void* input{};
    unsigned generation{};

    bool Pending(const void* current, unsigned activeGeneration, unsigned phase) const
    {
        return input && input == current && generation == activeGeneration && (phase == 3 || phase == 4);
    }
};

constexpr std::uint32_t NeutralAction(std::uint32_t action)
{
    return action & ~0x07000FFFu;
}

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
