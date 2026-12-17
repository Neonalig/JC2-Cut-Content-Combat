#include "Detach.h"

int main()
{
    using combat::CanDetachMountedGun;
    if (!CanDetachMountedGun(2, 4, false, true))
        return 1;
    if (CanDetachMountedGun(2, 4, false, false) || CanDetachMountedGun(2, 4, true, true))
        return 2;
    if (CanDetachMountedGun(0, 4, false, true) || CanDetachMountedGun(1, 4, false, true) ||
        CanDetachMountedGun(3, 4, false, true) || CanDetachMountedGun(2, 9, false, true) ||
        CanDetachMountedGun(2, 12, false, true))
        return 3;
}
