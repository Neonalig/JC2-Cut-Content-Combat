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

    combat::MuzzleFrame frame{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {8, 2, -5, 1}};
    if (!frame.Near({7.0f, 2.0f, -5.0f}) || frame.Near({12.0f, 2.0f, -5.0f}) ||
        frame.Near({7.0f, std::numeric_limits<float>::quiet_NaN(), -5.0f}))
        return 10;
    frame.forward[2] = 0;
    if (frame.Near({7.0f, 2.0f, -5.0f}))
        return 11;

    combat::SuppressedThrow suppressed{&owner, 3};
    if (suppressed.Pending(&owner, 3, 2) || !suppressed.Pending(&owner, 3, 3) ||
        !suppressed.Pending(&owner, 3, 4) || suppressed.Pending(&owner, 3, 0) ||
        suppressed.Pending(&other, 3, 3) || suppressed.Pending(&owner, 4, 3))
        return 12;
    if (combat::NeutralAction(0xA2BCDEF0u) != 0xA0BCD000u)
        return 13;

    combat::OffhandInput offhand;
    if (!offhand.Pressed(&owner, 3, 2, 0, 0) || offhand.Pressed(&owner, 3, 2, 0, 0) ||
        offhand.Pressed(&owner, 3, 3, 0, 0) || offhand.Pressed(&owner, 3, 4, 0, 0) ||
        !offhand.Pressed(&owner, 3, 2, 0, 0))
        return 14;
    if (offhand.Pressed(&owner, 4, 2, 2, 0) || offhand.Pressed(&owner, 4, 2, 0, 0) ||
        offhand.Pressed(&owner, 5, 2, 0, 3) || !offhand.Pressed(&other, 5, 2, 0, 0))
        return 15;

    if (combat::ReadOffhand(-1) != combat::Offhand::Disabled || combat::ReadOffhand(1) != combat::Offhand::Alone ||
        combat::ReadOffhand(2) != combat::Offhand::DualWield || combat::ReadOffhand(7) != combat::Offhand::LeftHandFire)
        return 16;
    if (!combat::DualWield(4) || combat::DualWield(1) || combat::DualWield(3))
        return 17;
    if (!combat::OpenLeftHand(4, true, false, 0) || combat::OpenLeftHand(1, true, false, 0) ||
        combat::OpenLeftHand(4, false, false, 0) || combat::OpenLeftHand(4, true, true, 0) ||
        combat::OpenLeftHand(4, true, false, 2))
        return 18;
}
