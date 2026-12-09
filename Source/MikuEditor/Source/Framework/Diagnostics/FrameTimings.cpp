#include "FrameTimings.h"
#include "Foundation/Log/Log.h"

namespace MIKU
{
    void FrameTimings::Begin() { if (enabled) { previous = Clock::now(); ++frames; } }

    void FrameTimings::Mark(const char* name)
    {
        if (!enabled) { return; }
        const Clock::time_point now = Clock::now();
        if (frames > 8) { milliseconds[name] += std::chrono::duration<double, std::milli>(now - previous).count(); }
        previous = now;
    }

    void FrameTimings::End()
    {
        if (!enabled || frames <= 8) { return; }
        ++samples;
        if (samples % 120 == 0) { Report(); }
    }

    void FrameTimings::Report() const
    {
        if (!enabled || !samples) { return; }
        double total = 0;
        for (const std::map<std::string, double>::value_type& entry : milliseconds)
        {
            total += entry.second;
            MIKU_CORE_INFO("CPU profile: {} {:.3f} ms/frame ({} samples)", entry.first, entry.second / samples, samples);
        }
        MIKU_CORE_INFO("CPU profile: total {:.3f} ms/frame", total / samples);
    }
}
