#include "mikupch.h"
#include "AnimationDerivedData.h"
#include "AnimationClip.h"
#include "Foundation/Hash/Sha256.h"
#include "Foundation/IO/TextFile.h"
#include <ozz/base/io/archive.h>
#include <ozz/base/io/stream.h>
#include <cmath>
#include <fstream>
#include <limits>

namespace MIKU::AnimationDerivedData
{
    namespace
    {
        using Animation = ozz::animation::Animation;
        constexpr std::string_view BuilderVersion = "miku-animation-2/ozz-0.16.0/iframes-off";
        constexpr std::size_t DigestSize = 64;
        // Larger clips still play from memory. The disk cache limits allocations when reading a damaged file.
        constexpr std::size_t MaximumArchiveBytes = 256u * 1024 * 1024;

        void AppendCount(std::string& bytes, std::uint64_t count)
        {
            bytes.append(reinterpret_cast<const char*>(&count), sizeof(count));
        }

        void AppendName(std::string& bytes, const std::string& name)
        {
            AppendCount(bytes, name.size());
            bytes.append(name);
        }

        // ozz 0.16 allocates all spans from counts in its archive before reading them.
        // Check the complete v7 byte budget before giving a cache entry to the upstream loader.
        bool FitsArchive(ozz::io::MemoryStream& stream, const AnimationClip& source)
        {
            using ArchiveVersion = ozz::io::internal::Version<const Animation>;
            using ArchiveTag = ozz::io::internal::Tag<const Animation>;
            static_assert(ArchiveVersion::kValue == 7, "Review the animation cache layout for the new ozz archive");
            constexpr std::size_t headerSize = 1 + ArchiveTag::kTagLength + sizeof(std::uint32_t) * 14;
            if (stream.Size() < headerSize) { return false; }
            ozz::io::IArchive archive(&stream);
            if (archive.endian_swap() || !archive.TestTag<Animation>()) { return false; }
            stream.Seek(ArchiveTag::kTagLength, ozz::io::Stream::kCurrent);
            std::uint32_t version, tracks, nameBytes, times;
            float duration;
            archive >> version;
            archive >> duration;
            archive >> tracks;
            archive >> nameBytes;
            archive >> times;
            if (version != ArchiveVersion::kValue || duration != source.duration || tracks != source.tracks.size() ||
                nameBytes != 0 || times < 2 || times > UINT16_MAX) { return false; }
            std::uint64_t required = headerSize + std::uint64_t(times) * sizeof(float);
            const std::uint32_t paddedTracks = ((tracks + 3) / 4) * 4;
            for (int channel = 0; channel < 3; ++channel)
            {
                std::uint32_t keys;
                archive >> keys;
                if (keys < paddedTracks * 2) { return false; }
                // Float3 and quaternion keys use 6 bytes, plus a previous-key offset and timepoint index.
                required += std::uint64_t(keys) * (6 + sizeof(std::uint16_t) + (times > UINT8_MAX ? 2 : 1)) + sizeof(float);
            }
            for (int count = 0; count < 6; ++count)
            {
                std::uint32_t iframeData;
                archive >> iframeData;
                if (iframeData != 0) { return false; }
            }
            return required == stream.Size() && stream.Seek(0, ozz::io::Stream::kSet) == 0;
        }

        // Each key links to its predecessor on one joint. ozz's sampler walks these links without bounds checks.
        bool ValidKeyChains(Animation::KeyframesCtrlConst channel, std::size_t jointCount, ozz::span<const float> times)
        {
            const auto timeIndex = [&](std::size_t key) -> std::uint16_t {
                if (times.size() <= UINT8_MAX) { return channel.ratios[key]; }
                return ozz::reinterpret_span<const std::uint16_t>(channel.ratios)[key];
            };
            if (channel.iframe_interval != 1.f) { return false; }
            std::vector<bool> hasSuccessor(channel.previouses.size(), false);
            std::size_t endKeys = 0;
            std::uint16_t lastStart = 0;
            for (std::size_t i = 0; i < channel.previouses.size(); ++i)
            {
                const std::uint16_t time = timeIndex(i);
                const std::uint16_t offset = channel.previouses[i];
                if (i < jointCount)
                {
                    if (offset != 0 || time != 0) { return false; }
                    continue;
                }
                if (time >= times.size() || offset == 0 || offset > i) { return false; }
                if (i < 2 * jointCount && offset != jointCount) { return false; }
                const std::size_t previous = i - offset;
                const std::uint16_t start = timeIndex(previous);
                if (hasSuccessor[previous] || start < lastStart || times[start] >= times[time]) { return false; }
                hasSuccessor[previous] = true;
                lastStart = start;
                if (time == times.size() - 1) { ++endKeys; }
            }
            return endKeys == jointCount;
        }

        bool ValidSamplingData(const Animation& animation)
        {
            const ozz::span<const float> times = animation.timepoints();
            if (times.front() != 0.f || std::abs(times.back() - 1.f) > std::numeric_limits<float>::epsilon()) { return false; }
            for (std::size_t i = 1; i < times.size(); ++i)
            {
                // Two distinct source times on different joints can round to the same normalized time.
                if (!std::isfinite(times[i]) || times[i] < times[i - 1]) { return false; }
            }
            const std::size_t paddedJoints = static_cast<std::size_t>(animation.num_soa_tracks()) * 4;
            return ValidKeyChains(animation.translations_ctrl(), paddedJoints, times) &&
                   ValidKeyChains(animation.rotations_ctrl(), paddedJoints, times) &&
                   ValidKeyChains(animation.scales_ctrl(), paddedJoints, times);
        }
    }

    std::string Key(const AnimationClip& clip, const std::vector<std::string>& jointNames)
    {
        // Hash scalar components explicitly, avoiding GLM padding and compiler-dependent struct layouts.
        std::string input;
        input.append(reinterpret_cast<const char*>(&clip.duration), sizeof(clip.duration));
        input.push_back(clip.constraintsBaked ? 1 : 0);
        AppendCount(input, jointNames.size());
        for (const std::string& joint : jointNames) { AppendName(input, joint); }
        AppendCount(input, clip.tracks.size());
        for (const BoneTrack& track : clip.tracks)
        {
            AppendName(input, track.bone);
            AppendCount(input, track.keys.size());
            for (const BoneKeyframe& key : track.keys)
            {
                const glm::vec3& position = key.pose.translation;
                const glm::quat& rotation = key.pose.rotation;
                const glm::vec3& scale = key.pose.scale;
                const float components[]{key.time, position.x, position.y, position.z, rotation.x, rotation.y, rotation.z, rotation.w,
                                         scale.x, scale.y, scale.z};
                input.append(reinterpret_cast<const char*>(components), sizeof(components));
            }
        }
        return Sha256({BuilderVersion, input});
    }

    ozz::unique_ptr<Animation> Read(const std::filesystem::path& file, const std::string& key, const AnimationClip& source)
    {
        std::ifstream input(file, std::ios::binary | std::ios::ate);
        if (!input) { return {}; }
        const std::streamoff fileSize = input.tellg();
        if (fileSize <= static_cast<std::streamoff>(DigestSize) || fileSize > MaximumArchiveBytes + DigestSize) { return {}; }
        input.seekg(0);
        std::string digest(DigestSize, '\0');
        std::string bytes(static_cast<std::size_t>(fileSize) - DigestSize, '\0');
        if (!input.read(digest.data(), digest.size()) || !input.read(bytes.data(), bytes.size()) ||
            Sha256({key, bytes}) != digest) { return {}; }
        ozz::io::MemoryStream stream;
        if (stream.Write(bytes.data(), bytes.size()) != bytes.size() ||
            stream.Seek(0, ozz::io::Stream::kSet) != 0 || !FitsArchive(stream, source)) { return {}; }
        ozz::io::IArchive archive(&stream);
        ozz::unique_ptr<Animation> animation = ozz::make_unique<Animation>();
        archive >> *animation;
        if (!ValidSamplingData(*animation)) { return {}; }
        return animation;
    }

    void Write(const std::filesystem::path& file, const std::string& key, const Animation& compiled)
    {
        if (compiled.size() > MaximumArchiveBytes) { return; }
        std::error_code ec;
        std::filesystem::create_directories(file.parent_path(), ec);
        if (ec)
        {
            MIKU_CORE_WARN("Cannot create animation cache in {}: {}", file.parent_path().u8string(), ec.message());
            return;
        }
        ozz::io::MemoryStream stream;
        ozz::io::OArchive archive(&stream);
        archive << compiled;
        if (stream.Size() > MaximumArchiveBytes || stream.Seek(0, ozz::io::Stream::kSet) != 0) { return; }
        std::string bytes(DigestSize + stream.Size(), '\0');
        if (stream.Read(bytes.data() + DigestSize, stream.Size()) != stream.Size()) { return; }
        const std::string digest = Sha256({key, std::string_view(bytes).substr(DigestSize)});
        if (digest.size() != DigestSize) { return; }
        bytes.replace(0, DigestSize, digest);
        WriteTextFileAtomically(file, bytes);
    }
}
