#include "mikupch.h"
#include "AnimationClip.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "Foundation/IO/TextFile.h"
#include "Foundation/Log/Log.h"
#include <cgltf/cgltf.h>
#include <nlohmann/json.hpp>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <limits>
#include <set>

namespace MIKU
{
    namespace
    {
        using Json = nlohmann::json;

        const Json& Field(const Json& object, const char* name)
        {
            static const Json missing;
            const Json::const_iterator item = object.find(name);
            return item == object.end() ? missing : *item;
        }

        bool ReadNumber(const Json& value, float& number)
        {
            if (!value.is_number()) { return false; }
            number = value.get<float>();
            return std::isfinite(number);
        }

        bool ReadUInt32(const Json& value, std::uint32_t& result)
        {
            if (!value.is_number_unsigned()) { return false; }
            const std::uint64_t number = value.get<std::uint64_t>();
            if (number > (std::numeric_limits<std::uint32_t>::max)()) { return false; }
            result = static_cast<std::uint32_t>(number);
            return true;
        }

        bool ReadMetadata(const Json& data, AnimationClip& clip)
        {
            if (!ReadUInt32(Field(data, "sampleRate"), clip.sampleRate)) { return false; }
            if (data.contains("sourceFrameRate") && !ReadUInt32(data["sourceFrameRate"], clip.sourceFrameRate)) { return false; }
            if (data.contains("skeleton"))
            {
                const std::string* key = data["skeleton"].get_ptr<const std::string*>();
                if (!key) { return false; }
                clip.skeletonAsset = *key;
            }
            if (data.contains("importSource"))
            {
                const Json& source = data["importSource"];
                const std::string* motion = Field(source, "motion").get_ptr<const std::string*>();
                const std::string* model = Field(source, "model").get_ptr<const std::string*>();
                const std::string* mesh = Field(source, "targetMesh").get_ptr<const std::string*>();
                if (!motion || !model || !mesh) { return false; }
                clip.importSource = AnimationImportSource{*motion, *model, *mesh};
            }
            return true;
        }

        bool ValidSourcePath(const std::string& name)
        {
            if (name.empty() || name.find('\0') != std::string::npos) { return false; }
            const std::filesystem::path path = std::filesystem::u8path(name);
            return path.is_absolute() || IsValidAssetKey(name);
        }

        bool ReadKeyframe(const Json& data, BoneKeyframe& key)
        {
            const Json& t = Field(data, "translation");
            const Json& r = Field(data, "rotation");
            glm::vec3& p = key.pose.translation;
            glm::quat& q = key.pose.rotation;
            if (data.contains("scale"))
            {
                const Json& s = data["scale"];
                glm::vec3& scale = key.pose.scale;
                if (!s.is_array() || s.size() != 3 || !ReadNumber(s[0], scale.x) ||
                    !ReadNumber(s[1], scale.y) || !ReadNumber(s[2], scale.z)) { return false; }
            }
            return ReadNumber(Field(data, "time"), key.time) && t.is_array() && t.size() == 3 &&
                ReadNumber(t[0], p.x) && ReadNumber(t[1], p.y) && ReadNumber(t[2], p.z) &&
                r.is_array() && r.size() == 4 && ReadNumber(r[0], q.x) && ReadNumber(r[1], q.y) &&
                ReadNumber(r[2], q.z) && ReadNumber(r[3], q.w);
        }

        // v3 stores each track in base64. Every little-endian record starts
        // with a uint16 frame, then optional float3 T, snorm16x4 R, float3 S.
        // Expand it once so editing, validation, caching and playback share v2's path.
        bool ReadPackedTrack(const Json& item, std::uint32_t frames, float duration, BoneTrack& track)
        {
            constexpr std::uint32_t translation = 1, rotation = 2, scale = 4;
            std::uint32_t channels;
            const auto* encoded = Field(item, "samples").get_ptr<const std::string*>();
            if (!ReadUInt32(Field(item, "channels"), channels) || channels == 0 || channels > 7 ||
                !encoded || encoded->empty() || encoded->size() % 4 != 0) { return false; }
            const std::size_t stride = 2 + (channels & translation ? 12 : 0) +
                (channels & rotation ? 8 : 0) + (channels & scale ? 12 : 0);
            const std::size_t padding = (encoded->back() == '=') + ((*encoded)[encoded->size() - 2] == '=');
            const std::size_t size = encoded->size() / 4 * 3 - padding;
            if (size % stride || size / stride > frames) { return false; }
            cgltf_options options{};
            void* raw = nullptr;
            if (cgltf_load_buffer_base64(&options, size, encoded->data(), &raw) != cgltf_result_success)
            { return false; }
            const std::unique_ptr<void, decltype(&std::free)> storage(raw, &std::free);
            const auto* cursor = static_cast<const std::uint8_t*>(raw);
            const auto read = [&](auto& field)
            {
                std::memcpy(&field, cursor, sizeof(field));
                cursor += sizeof(field);
            };
            track.keys.reserve(size / stride);
            for (std::size_t offset = 0; offset < size; offset += stride)
            {
                std::uint16_t frame;
                read(frame);
                if (frame >= frames) { return false; }
                BoneKeyframe& key = track.keys.emplace_back();
                key.time = frames == 1 ? 0.f : duration * (float(frame) / float(frames - 1));
                float vector[3];
                if (channels & translation)
                {
                    read(vector);
                    key.pose.translation = glm::vec3(vector[0], vector[1], vector[2]);
                }
                if (channels & rotation)
                {
                    std::int16_t q[4];
                    read(q);
                    const glm::quat value = glm::quat(float(q[3]), float(q[0]), float(q[1]), float(q[2])) / 32767.f;
                    if (std::abs(glm::dot(value, value) - 1.f) > .0001f) { return false; }
                    key.pose.rotation = glm::normalize(value);
                }
                if (channels & scale)
                {
                    read(vector);
                    key.pose.scale = glm::vec3(vector[0], vector[1], vector[2]);
                }
            }
            return true;
        }
    }

    bool AnimationClip::TrySetDuration(float seconds, std::string* error)
    {
        // Duration also affects normalized key precision. Apply the same checks as playback and save.
        const float previous = duration;
        duration = seconds;
        if (Validate(error)) { return true; }
        duration = previous;
        return false;
    }

    bool AnimationClip::Validate(std::string* error) const
    {
        if (error) { error->clear(); }
        if (sampleRate == 0) { return Log::Error("Animation sampleRate must be positive", error); }
        if (!skeletonAsset.empty() && (!IsValidAssetKey(skeletonAsset) ||
            !AssetFileExtensions::Equals(std::filesystem::u8path(skeletonAsset).extension().u8string(), AssetFileExtensions::Skeleton)))
        { return Log::Error("Expected a Content-relative .skeleton path: " + skeletonAsset, error); }
        if (importSource && (!ValidSourcePath(importSource->motion) || !ValidSourcePath(importSource->model) ||
                             !ValidSourcePath(importSource->targetMesh) || sourceFrameRate == 0))
        { return Log::Error("Animation importSource requires a motion, model, targetMesh and positive sourceFrameRate", error); }
        if (!std::isnormal(duration) || duration <= 0.f || !std::isnormal(1.f / duration))
        { return Log::Error("Animation duration must be positive and representable in seconds", error); }
        std::set<std::string_view> names;
        for (const BoneTrack& track : tracks)
        {
            if (track.bone.empty() || track.bone.find('\0') != std::string::npos || !names.insert(track.bone).second)
            { return Log::Error("Animation tracks require distinct non-empty bone names", error); }
            if (track.keys.empty()) { return Log::Error("Animation track has no keys: " + track.bone, error); }
            const float inverseDuration = 1.f / duration;
            float previousRatio = -1.f;
            for (const BoneKeyframe& key : track.keys)
            {
                if (!std::isfinite(key.time) || key.time < 0.f || key.time > duration)
                { return Log::Error("Key time is outside the clip duration: " + track.bone, error); }
                // Runtime interpolation uses normalized times and inserts keys at both endpoints.
                const float ratio = key.time * inverseDuration;
                const bool overlapsEndpoint = (key.time > 0.f && !std::isnormal(ratio)) ||
                    (key.time < duration && ratio >= duration * inverseDuration);
                if (overlapsEndpoint || ratio <= previousRatio || !std::isnormal(ratio - previousRatio))
                { return Log::Error("Key times must be distinct and increase at playback precision: " + track.bone, error); }
                // ozz stores translations and scales in binary16 and rotations as normalized quaternions.
                constexpr float largestHalf = 65504.f;
                if (!glm::all(glm::lessThanEqual(glm::abs(key.pose.translation), glm::vec3(largestHalf))))
                { return Log::Error("Animation translation exceeds the finite playback range: " + track.bone, error); }
                if (!glm::all(glm::lessThanEqual(glm::abs(key.pose.scale), glm::vec3(largestHalf))))
                { return Log::Error("Animation scale exceeds the finite playback range: " + track.bone, error); }
                const float lengthSquared = glm::dot(key.pose.rotation, key.pose.rotation);
                if (!std::isfinite(lengthSquared) || std::abs(lengthSquared - 1.f) > .002f)
                { return Log::Error("Animation rotation must be a unit quaternion: " + track.bone, error); }
                previousRatio = ratio;
            }
        }
        names.clear();
        for (const MorphTrack& track : morphTracks)
        {
            if (track.target.empty() || track.target.find('\0') != std::string::npos ||
                !names.insert(track.target).second || track.keys.empty())
            { return Log::Error("Expected distinct named morph tracks with keys", error); }
            float previous = -1.f;
            for (const MorphKeyframe& key : track.keys)
            {
                if (!std::isfinite(key.time) || key.time < 0.f || key.time > duration)
                { return Log::Error("Morph key time is outside the clip duration: " + track.target, error); }
                if (key.time <= previous || !std::isfinite(key.weight))
                { return Log::Error("Invalid morph key or time order: " + track.target, error); }
                previous = key.time;
            }
        }
        return true;
    }

    bool AnimationClip::Load(const std::filesystem::path& file, std::string* error)
    {
        std::ifstream input(file, std::ios::binary);
        if (!input) { return Log::Error("Cannot open animation " + file.u8string(), error); }
        const Json data = Json::parse(input, nullptr, false);
        AnimationClip pending;
        const Json& tracksJson = Field(data, "tracks");
        const Json& version = Field(data, "version");
        if (!version.is_number_integer() || (version != 1 && version != 2 && version != 3) ||
            !ReadNumber(Field(data, "duration"), pending.duration) || !tracksJson.is_array())
        { return Log::Error("Expected a version 1, 2 or 3 animation with duration and tracks in " + file.u8string(), error); }
        std::uint32_t frames = 0;
        if (version == 3 && (!ReadUInt32(Field(data, "frameCount"), frames) || frames == 0 || frames > 65535))
        { return Log::Error("Invalid animation frame count in " + file.u8string(), error); }
        if (version != 1 && !ReadMetadata(data, pending))
        { return Log::Error("Invalid animation metadata in " + file.u8string(), error); }
        if (data.contains("constraintsBaked"))
        {
            const Json& baked = data["constraintsBaked"];
            if (!baked.is_boolean()) { return Log::Error("Expected a boolean constraintsBaked in " + file.u8string(), error); }
            pending.constraintsBaked = baked.get<bool>();
        }
        for (const Json& item : tracksJson)
        {
            const std::string* name = Field(item, "bone").get_ptr<const std::string*>();
            const Json& keys = Field(item, "keys");
            if (!name || (!frames && !keys.is_array())) { return Log::Error("Expected a named bone track in " + file.u8string(), error); }
            BoneTrack& track = pending.tracks.emplace_back();
            track.bone = *name;
            if (frames)
            {
                if (!ReadPackedTrack(item, frames, pending.duration, track))
                { return Log::Error("Invalid packed samples for " + *name + " in " + file.u8string(), error); }
                continue;
            }
            track.keys.reserve(keys.size());
            for (const Json& dataKey : keys)
            {
                BoneKeyframe key;
                if (!ReadKeyframe(dataKey, key)) { return Log::Error("Invalid key for " + *name + " in " + file.u8string(), error); }
                track.keys.push_back(key);
            }
        }
        if (data.contains("morphTracks"))
        {
            const Json& morphs = data["morphTracks"];
            if (!morphs.is_array()) { return Log::Error("Expected an array of morph tracks in " + file.u8string(), error); }
            for (const Json& item : morphs)
            {
                const auto* name = Field(item, "target").get_ptr<const std::string*>();
                const Json& keys = Field(item, "keys");
                if (!name || !keys.is_array()) { return Log::Error("Invalid morph track in " + file.u8string(), error); }
                MorphTrack& track = pending.morphTracks.emplace_back();
                track.target = *name;
                track.keys.reserve(keys.size());
                for (const Json& entry : keys)
                {
                    MorphKeyframe& key = track.keys.emplace_back();
                    if (!ReadNumber(Field(entry, "time"), key.time) || !ReadNumber(Field(entry, "weight"), key.weight))
                    { return Log::Error("Invalid morph key for " + *name + " in " + file.u8string(), error); }
                }
            }
        }
        if (!pending.Validate(error)) { return false; }
        *this = std::move(pending);
        return true;
    }

    bool AnimationClip::Save(const std::filesystem::path& file, std::string* error) const
    {
        if (!Validate(error)) { return false; }
        Json data = {{"version", 2}, {"duration", duration}, {"sampleRate", sampleRate}, {"tracks", Json::array()}};
        if (!skeletonAsset.empty()) { data["skeleton"] = skeletonAsset; }
        if (sourceFrameRate) { data["sourceFrameRate"] = sourceFrameRate; }
        if (importSource)
        {
            data["importSource"] = {{"motion", importSource->motion}, {"model", importSource->model},
                                    {"targetMesh", importSource->targetMesh}};
        }
        if (constraintsBaked) { data["constraintsBaked"] = true; }
        for (const BoneTrack& track : tracks)
        {
            Json keys = Json::array();
            for (const BoneKeyframe& key : track.keys)
            {
                const glm::vec3& p = key.pose.translation;
                const glm::quat& q = key.pose.rotation;
                keys.push_back({{"time", key.time}, {"translation", {p.x, p.y, p.z}}, {"rotation", {q.x, q.y, q.z, q.w}}});
                const glm::vec3& s = key.pose.scale;
                if (s != glm::vec3(1.f)) { keys.back()["scale"] = {s.x, s.y, s.z}; }
            }
            data["tracks"].push_back({{"bone", track.bone}, {"keys", std::move(keys)}});
        }
        for (const MorphTrack& track : morphTracks)
        {
            Json keys = Json::array();
            for (const MorphKeyframe& key : track.keys)
            { keys.push_back({{"time", key.time}, {"weight", key.weight}}); }
            data["morphTracks"].push_back({{"target", track.target}, {"keys", std::move(keys)}});
        }
        try { return WriteTextFileAtomically(file, data.dump(2) + "\n", error); }
        catch (const Json::exception& ex) { return Log::Error("Cannot encode " + file.u8string() + ": " + ex.what(), error); }
    }
}
