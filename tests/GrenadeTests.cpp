#include "Grenade.h"

#include <limits>

int main()
{
    if (combat::SingleHand(0) || !combat::SingleHand(1) || !combat::SingleHand(2) ||
        combat::SingleHand(3) || combat::SingleHand(4) || combat::SingleHand(5))
        return 1;

    int owner{}, gun{}, other{};
    combat::LaunchRequest request{&owner, &gun, 100};
    if (!request.Consume(&owner, &gun, 4100) || request.Consume(&owner, &gun, 4100))
        return 2;
    request = {&owner, &gun, 100};
    if (request.Consume(&owner, &other, 101) || request.Consume(&owner, &gun, 102))
        return 3;
    request = {&owner, &gun, 100};
    if (request.Consume(&owner, &gun, 4101))
        return 4;
    request = {&owner, &gun, 100};
    if (request.Consume(&other, &gun, 101))
        return 5;
    request = {&owner, &gun, 0xFFFFFFFFu};
    if (!request.Consume(&owner, &gun, 1))
        return 6;

    combat::Velocity normal{8.0f, 4.0f, -6.0f};
    if (!combat::Accelerate(normal) || normal.x != 14.0f || normal.y != 4.0f || normal.z != -10.5f)
        return 7;
    combat::Velocity fast{50.0f, -2.0f, 0.0f};
    if (!combat::Accelerate(fast) || std::abs(fast.x - 60.0f) > 0.001f || fast.y != -2.0f)
        return 8;
    combat::Velocity invalid{0.0f, std::numeric_limits<float>::quiet_NaN(), 0.0f};
    combat::Velocity vertical{0.0f, 5.0f, 0.0f};
    if (combat::Accelerate(invalid) || combat::Accelerate(vertical))
        return 9;
}
