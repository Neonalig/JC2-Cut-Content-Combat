#pragma once

#include <array>
#include <cstdint>

namespace combat {
constexpr std::uint32_t mountExitSite = 0x82B49D;
constexpr std::array<std::uint8_t, 6> mountExitLoad{0x8B, 0x85, 0x4C, 0xFF, 0xFF, 0xFF};

inline bool CanDetachMountedGun(unsigned exitMode, unsigned exitStage, bool detachFlag, bool modifier)
{
    return exitMode == 2 && exitStage == 4 && !detachFlag && modifier;
}
}
