#include "Kick.h"

#include <limits>

int main()
{
    using combat::KickProgress;
    combat::KickWindow strike{100};
    if (strike.Observe(false, 120) != KickProgress::Pending ||
        strike.Observe(true, 150) != KickProgress::Pending ||
        strike.Observe(true, 399) != KickProgress::Pending ||
        strike.Observe(true, 400) != KickProgress::Contact ||
        strike.Observe(true, 420) != KickProgress::Pending)
        return 1;
    combat::KickWindow missed{100};
    if (missed.Observe(false, 799) != KickProgress::Pending ||
        missed.Observe(false, 800) != KickProgress::MissingAnimation)
        return 2;
    combat::KickWindow interrupted{100};
    if (interrupted.Observe(true, 200) != KickProgress::Pending ||
        interrupted.Observe(false, 210) != KickProgress::Interrupted ||
        interrupted.Observe(true, 1000) != KickProgress::Pending)
        return 3;
    combat::KickWindow wrap{0xFFFFFFF0u};
    if (wrap.Observe(true, 5) != KickProgress::Pending ||
        wrap.Observe(true, 255) != KickProgress::Contact)
        return 4;

    const combat::Velocity forward{1, 0, 0};
    if (!combat::CanReach({1, 0, 0}, forward) ||
        combat::CanReach({-1, 0, 0}, forward) ||
        combat::CanReach({0, 0, 1}, forward) ||
        combat::CanReach({1, 0.8f, 0}, forward) ||
        combat::CanReach({1.7f, 0, 0}, forward) ||
        combat::CanReach({0, 0, 0}, forward) ||
        combat::CanReach({std::numeric_limits<float>::quiet_NaN(), 0, 0}, forward))
        return 5;
    combat::RunUp run;
    if (run.Closing(&run, {0,0,0}, {3,0,0}, 100) ||
        !run.Closing(&run, {0.5f,0,0}, {2.5f,0,0}, 200) ||
        run.Closing(&run, {0,0,0}, {2.5f,0,0}, 300) ||
        run.Closing(&run, {2,0,0}, {2.5f,0,0}, 400) ||
        run.Closing(&run, {3,0,0}, {2.5f,0,0}, 900))
        return 6;
}
