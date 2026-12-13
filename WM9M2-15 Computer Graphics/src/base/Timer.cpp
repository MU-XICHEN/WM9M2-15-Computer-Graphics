#include "base/Timer.h"

namespace Alder
{
    void Timer::tick()
    {
        const auto currentFrameTime = Clock::now();
        dt_ = currentFrameTime - previousFrameTime_;
        totalTime_ += dt_;
        previousFrameTime_ = currentFrameTime;
    }
}
