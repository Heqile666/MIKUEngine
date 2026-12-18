#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace MIKU
{
    struct AudioClip
    {
        std::string id, name, locale, file;
    };

    struct AudioLibrary
    {
        std::vector<AudioClip> clips;
        const AudioClip* Find(const std::string& id) const;
        bool Load(const std::filesystem::path& contentRoot, const std::string& key, std::string* error = nullptr);
    };

    // Interleaved signed PCM. Loading a library does not decode the clips.
    struct AudioWave
    {
        std::uint32_t sampleRate = 0;
        std::uint16_t channels = 0;
        std::vector<std::int16_t> samples;
        std::size_t Frames() const { return channels ? samples.size() / channels : 0; }
        bool Load(const std::filesystem::path& contentRoot, const std::string& key, std::string* error = nullptr);
    };

    struct AudioPlayback
    {
        bool playing = false;
        bool paused = false;
        float seconds = 0.f;
        float duration = 0.f;
    };
}
