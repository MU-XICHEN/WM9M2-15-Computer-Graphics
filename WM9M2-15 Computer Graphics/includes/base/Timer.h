#pragma once

#include <chrono>

namespace Alder
{
    class Timer
    {
    public:
        void reset();
        void tick();
        float dt() const { return std::chrono::duration<float>(dt_).count(); }
        double totalTime() const { return std::chrono::duration<double>(totalTime_).count(); }

    private:
        using Clock = std::chrono::steady_clock;
        Clock::time_point previousFrameTime_ = Clock::now();
        Clock::duration dt_ = {};
        Clock::duration totalTime_ = {};
    };
}
