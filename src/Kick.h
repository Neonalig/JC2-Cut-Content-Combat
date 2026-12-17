#pragma once

#include "Grenade.h"

namespace combat {
enum class KickProgress { Pending, Contact, MissingAnimation, Interrupted };

struct KickWindow {
    std::uint32_t requested{};
    std::uint32_t entered{};
    bool seen{};
    bool finished{};

    KickProgress Observe(bool playing, std::uint32_t now)
    {
        if (finished)
            return KickProgress::Pending;
        if (!playing && (seen || now - requested >= 700))
        {
            finished = true;
            return seen ? KickProgress::Interrupted : KickProgress::MissingAnimation;
        }
        if (playing && !seen)
        {
            entered = now;
            seen = true;
        }
        if (playing && now - entered >= 250)
        {
            finished = true;
            return KickProgress::Contact;
        }
        return KickProgress::Pending;
    }
};

struct RunUp {
    const void* actor{};
    Velocity position{};
    std::uint32_t at{};

    bool Closing(const void* who, Velocity current, Velocity offset, std::uint32_t now)
    {
        const auto elapsed = now - at;
        if (actor == who && elapsed < 75)
            return false;
        const float dx = current.x - position.x, dz = current.z - position.z;
        const bool tracked = actor == who && elapsed <= 300;
        *this = {who, current, now};
        if (!tracked)
            return false;
        const float range = std::hypot(offset.x, offset.z);
        const float seconds = elapsed * 0.001f;
        const float closing = (dx * offset.x + dz * offset.z) / (range * seconds);
        return range >= 1.6f && range < 2.9f && closing >= 2.5f && closing < 10.0f &&
            std::hypot(dx, dz) < seconds * 11.0f && range - closing * 0.25f <= 1.55f;
    }
};

inline bool CanReach(Velocity offset, Velocity forward)
{
    const float rangeSquared = offset.x * offset.x + offset.z * offset.z;
    const float headingSquared = forward.x * forward.x + forward.z * forward.z;
    const float dot = offset.x * forward.x + offset.z * forward.z;
    return rangeSquared > 0.30f && rangeSquared < 2.56f && std::abs(offset.y) < 0.65f &&
        headingSquared > 0.5f && headingSquared < 1.5f && dot > 0 &&
        dot * dot >= 0.42f * rangeSquared * headingSquared;
}
}
