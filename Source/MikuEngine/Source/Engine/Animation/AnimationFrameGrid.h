#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace MIKU
{
    // Frame zero and the exact clip endpoint are both selectable, including a partial last frame.
    struct AnimationFrameGrid
    {
        float duration;
        std::uint32_t rate;

        int LastFrame() const
        {
            const double count = static_cast<double>(duration) * rate;
            if (!(count > 0.0) || count > (std::numeric_limits<int>::max)()) { return -1; }
            const double nearest = std::round(count);
            if (nearest >= 1 && static_cast<float>(nearest / rate) == duration) { return static_cast<int>(nearest); }
            return static_cast<int>(std::ceil(count));
        }

        float Time(int frame) const
        {
            if (frame <= 0) { return 0.f; }
            if (frame >= LastFrame()) { return duration; }
            return static_cast<float>(static_cast<double>(frame) / rate);
        }

        int Nearest(float seconds) const
        {
            const int last = LastFrame();
            if (last <= 0 || !(seconds > 0.f)) { return 0; }
            if (seconds >= duration) { return last; }
            const int lower = (std::min)(static_cast<int>(static_cast<double>(seconds) * rate), last - 1);
            return seconds - Time(lower) < Time(lower + 1) - seconds ? lower : lower + 1;
        }
    };
}
