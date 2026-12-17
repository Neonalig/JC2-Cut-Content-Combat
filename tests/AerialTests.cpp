#include "Aerial.h"

#include <limits>

int main()
{
    const combat::MuzzleFrame level{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 130, 0, 1}};
    const auto aligned = combat::PlanFighterPass(level, {0, 130, -150});
    if (!aligned.active || !aligned.fire || aligned.turn || aligned.roll || aligned.pitch)
        return 1;

    const auto right = combat::PlanFighterPass(level, {80, 170, -120});
    const auto left = combat::PlanFighterPass(level, {-80, 90, -120});
    if (!right.active || right.fire || right.turn <= 0 || right.roll <= 0 || right.pitch <= 0 ||
        !left.active || left.fire || left.turn >= 0 || left.roll >= 0 || left.pitch >= 0)
        return 2;

    const auto breakaway = combat::PlanFighterPass(level, {0, 130, -55});
    if (!breakaway.active || breakaway.fire || breakaway.pitch <= 0 ||
        combat::PlanFighterPass(level, {0, 130, -15}).active)
        return 3;

    const auto pursuit = combat::PlanFighterPass(level, {0, 130, -210});
    if (!pursuit.active || pursuit.fire || combat::PlanFighterPass(level, {0, 130, -420}).active ||
        combat::PlanFighterPass(level, {0, std::numeric_limits<float>::quiet_NaN(), -90}).active)
        return 4;
    const auto lead = combat::LeadAircraft({0,130,-150}, {50,0,0}, 150);
    if (std::abs(lead.x - 15) > 0.01f || !combat::PlanFighterPass(level, {0,130,-700}, true).active ||
        combat::PlanFighterPass(level, {0,130,-700}, true).fire ||
        combat::LeadAircraft({0,130,-50}, {50,0,0}, 50).x)
        return 5;
}
