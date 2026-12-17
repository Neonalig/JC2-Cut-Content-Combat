#pragma once

namespace combat {
inline bool CanDetachMountedGun(unsigned exitMode, unsigned exitStage, bool detachFlag, bool modifier)
{
    return exitMode == 2 && exitStage == 4 && !detachFlag && modifier;
}
}
