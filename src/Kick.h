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
