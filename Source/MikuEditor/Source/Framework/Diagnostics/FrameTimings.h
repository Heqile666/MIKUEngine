#pragma once
#include <chrono>
#include <cstddef>
#include <map>
#include <string>

namespace MIKU
{
    class FrameTimings
    {
    public:
        bool enabled = false;
        void Begin();
        void Mark(const char* name);
        void End();
        void Report() const;
    private:
        using Clock = std::chrono::steady_clock;
        Clock::time_point previous;
        std::map<std::string, double> milliseconds;
        std::size_t frames = 0, samples = 0;
    };
}
