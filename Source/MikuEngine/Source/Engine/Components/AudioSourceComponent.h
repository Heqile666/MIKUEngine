#pragma once

#include <string>

namespace MIKU
{
    // Authored state only. The world owns active voices and the decoded samples.
    struct AudioSourceComponent
    {
        std::string library; // Content-relative .voices library, or a single .wav.
        std::string clip;    // Stable library ID. Empty selects the first clip.
        float volume = 1.f;
        bool loop = false;
        bool autoplay = false;

        bool IsValid() const;
        bool operator==(const AudioSourceComponent& other) const
        {
            return library == other.library && clip == other.clip && volume == other.volume &&
                   loop == other.loop && autoplay == other.autoplay;
        }
    };
}
