#include "mikupch.h"
#include "AudioLibrary.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "Engine/Components/AudioSourceComponent.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <nlohmann/json.hpp>
#include <unordered_set>

namespace MIKU
{
    namespace fs = std::filesystem;

    namespace
    {
        bool HasExtension(const std::string& key, const char* extension)
        {
            const auto dot = key.rfind('.');
            return dot != std::string::npos && dot > key.find_last_of('/') + 1 &&
                   AssetFileExtensions::Equals(std::string_view(key).substr(dot), extension);
        }

        // Resolve links inside Content at the moment the file is opened.
        fs::path AudioFile(const fs::path& root, const std::string& key)
        {
            if (root.empty() || key.empty() || !IsValidAssetKey(key)) { return {}; }
            std::error_code ec;
            const auto canonical = fs::canonical(root, ec);
            return ec ? fs::path{} : ResolveAssetFile(canonical, fs::u8path(key));
        }

        // WAV fields are little-endian and may be unaligned.
        std::uint16_t U16(const std::uint8_t* p)
        {
            return std::uint16_t(p[0]) | (std::uint16_t(p[1]) << 8);
        }
        std::uint32_t U32(const std::uint8_t* p)
        {
            return U16(p) | (std::uint32_t(U16(p + 2)) << 16);
        }
    }

    bool AudioSourceComponent::IsValid() const
    {
        if (!(volume >= 0.f && volume <= 1.f) || !IsValidAssetKey(library) || clip.find('\0') != clip.npos)
        { return false; }
        if (library.empty() || HasExtension(library, AssetFileExtensions::Wave)) { return clip.empty(); }
        return HasExtension(library, AssetFileExtensions::AudioLibrary);
    }

    const AudioClip* AudioLibrary::Find(const std::string& id) const
    {
        if (id.empty()) { return clips.empty() ? nullptr : &clips.front(); }
        const auto found = std::find_if(clips.begin(), clips.end(), [&](const auto& clip) { return clip.id == id; });
        return found != clips.end() ? &*found : nullptr;
    }

    bool AudioLibrary::Load(const fs::path& contentRoot, const std::string& key, std::string* error)
    {
        if (error) { error->clear(); }
        const auto path = AudioFile(contentRoot, key);
        if (path.empty()) { return Log::Error("Cannot find audio asset inside Content: " + key, error); }
        if (HasExtension(key, AssetFileExtensions::Wave))
        {
            clips = {AudioClip{"", path.stem().u8string(), "", key}};
            return true;
        }
        if (!HasExtension(key, AssetFileExtensions::AudioLibrary))
        { return Log::Error("Expected a .voices library or .wav clip: " + key, error); }
        std::ifstream file(path, std::ios::binary);
        if (!file) { return Log::Error("Cannot read audio library: " + key, error); }
        const auto data = nlohmann::json::parse(file, nullptr, false);
        if (!data.contains("clips") || !data["clips"].is_array() || data["clips"].empty())
        { return Log::Error("Expected a nonempty clips array in " + key, error); }
        std::vector<AudioClip> pending;
        std::unordered_set<std::string> ids;
        for (const auto& item : data["clips"])
        {
            if (!item.contains("id") || !item["id"].is_string() ||
                !item.contains("file") || !item["file"].is_string() ||
                (item.contains("name") && !item["name"].is_string()) ||
                (item.contains("locale") && !item["locale"].is_string()))
            { return Log::Error("Invalid audio clip record in " + key, error); }
            auto& clip = pending.emplace_back();
            clip.id = item["id"].get<std::string>();
            clip.name = item.value("name", clip.id);
            clip.locale = item.value("locale", std::string{});
            clip.file = item["file"].get<std::string>();
            if (clip.id.empty() || clip.id.find('\0') != clip.id.npos || !ids.insert(clip.id).second ||
                !IsValidAssetKey(clip.file) || !HasExtension(clip.file, AssetFileExtensions::Wave))
            { return Log::Error("Invalid or duplicate clip in " + key + ": " + clip.id, error); }
        }
        clips = std::move(pending);
        return true;
    }

    bool AudioWave::Load(const fs::path& contentRoot, const std::string& key, std::string* error)
    {
        if (error) { error->clear(); }
        const auto path = AudioFile(contentRoot, key);
        if (path.empty() || !HasExtension(key, AssetFileExtensions::Wave))
        { return Log::Error("Expected a WAV file inside Content: " + key, error); }
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        const std::streamoff size = file.tellg();
        file.seekg(0);
        auto invalid = [&] { return Log::Error("Malformed WAV file: " + key, error); };
        std::uint8_t header[16];
        auto read = [&](std::streamsize bytes) { return bool(file.read(reinterpret_cast<char*>(header), bytes)); };
        if (size < 12 || !read(12) || std::memcmp(header, "RIFF", 4) || std::memcmp(header + 8, "WAVE", 4))
        { return invalid(); }
        const auto end = std::streamoff(U32(header + 4)) + 8;
        if (end > size) { return invalid(); }

        AudioWave pending;
        std::streamoff data = 0;
        std::uint32_t length = 0;
        for (std::streamoff offset = 12; offset < end;)
        {
            file.seekg(offset);
            if (end - offset < 8 || !read(8)) { return invalid(); }
            const auto bytes = U32(header + 4);
            offset += 8;
            if (bytes > end - offset) { return invalid(); }
            if (!std::memcmp(header, "fmt ", 4))
            {
                if (pending.channels || bytes < 16 || !read(16)) { return invalid(); }
                pending.channels = U16(header + 2);
                pending.sampleRate = U32(header + 4);
                if (U16(header) != 1 || U16(header + 14) != 16 ||
                    (pending.channels != 1 && pending.channels != 2) ||
                    pending.sampleRate < 1000 || pending.sampleRate > 200000)
                { return Log::Error("Expected a mono or stereo 16-bit PCM WAV: " + key, error); }
                if (U16(header + 12) != pending.channels * 2 || U32(header + 8) != pending.sampleRate * pending.channels * 2)
                { return invalid(); }
            }
            else if (!std::memcmp(header, "data", 4))
            {
                if (data || !bytes) { return invalid(); }
                data = offset;
                length = bytes;
            }
            offset += std::streamoff(bytes) + (bytes & 1u);
            if (offset > end) { return invalid(); }
        }
        if (!data || !pending.channels || length % (pending.channels * 2)) { return invalid(); }
        // Voices are submitted as a single resident buffer, not as streaming music.
        if (length > 64u * 1024 * 1024) { return Log::Error("Voice clip exceeds 64 MiB: " + key, error); }
        pending.samples.resize(length / sizeof(std::int16_t));
        file.seekg(data);
        if (!file.read(reinterpret_cast<char*>(pending.samples.data()), length)) { return invalid(); }
        *this = std::move(pending);
        return true;
    }
}
