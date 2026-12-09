#include "base/Timer.h"

namespace GE
{
    void Timer::reset()
    {
        previousFrameTime_ = Clock::now();
        dt_ = {};
        totalTime_ = {};
    }

    void Timer::tick()
    {
        const auto currentFrameTime = Clock::now();
        dt_ = currentFrameTime - previousFrameTime_;
        totalTime_ += dt_;
        previousFrameTime_ = currentFrameTime;
    }
}
