#include "mikupch.h"
#include "AnimationClip.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "Foundation/IO/TextFile.h"
#include "Foundation/Log/Log.h"
#include <nlohmann/json.hpp>
#include <cmath>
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

        bool ReadRate(const Json& value, std::uint32_t& result)
        {
            if (!value.is_number_unsigned()) { return false; }
            const std::uint64_t rate = value.get<std::uint64_t>();
            if (rate > (std::numeric_limits<std::uint32_t>::max)()) { return false; }
            result = static_cast<std::uint32_t>(rate);
            return true;
        }

        bool ReadMetadata(const Json& data, AnimationClip& clip)
        {
            if (!ReadRate(Field(data, "sampleRate"), clip.sampleRate)) { return false; }
            if (data.contains("sourceFrameRate") && !ReadRate(data["sourceFrameRate"], clip.sourceFrameRate)) { return false; }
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
            return path.is_absolute() || IsValidMeshAssetKey(name);
        }

        bool ReadKeyframe(const Json& data, BoneKeyframe& key)
        {
            const Json& t = Field(data, "translation");
            const Json& r = Field(data, "rotation");
            glm::vec3& p = key.pose.translation;
            glm::quat& q = key.pose.rotation;
            return ReadNumber(Field(data, "time"), key.time) && t.is_array() && t.size() == 3 &&
                ReadNumber(t[0], p.x) && ReadNumber(t[1], p.y) && ReadNumber(t[2], p.z) &&
                r.is_array() && r.size() == 4 && ReadNumber(r[0], q.x) && ReadNumber(r[1], q.y) &&
                ReadNumber(r[2], q.z) && ReadNumber(r[3], q.w);
        }
    }

    bool AnimationClip::Validate(std::string* error) const
    {
        if (error) { error->clear(); }
        if (sampleRate == 0) { return Log::Error("Animation sampleRate must be positive", error); }
        if (!skeletonAsset.empty() && (!IsValidMeshAssetKey(skeletonAsset) ||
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
                // ozz stores translations in binary16 and rotations as normalized quaternions.
                constexpr float largestHalf = 65504.f;
                if (!glm::all(glm::lessThanEqual(glm::abs(key.pose.translation), glm::vec3(largestHalf))))
                { return Log::Error("Animation translation exceeds the finite playback range: " + track.bone, error); }
                const float lengthSquared = glm::dot(key.pose.rotation, key.pose.rotation);
                if (!std::isfinite(lengthSquared) || std::abs(lengthSquared - 1.f) > .002f)
                { return Log::Error("Animation rotation must be a unit quaternion: " + track.bone, error); }
                previousRatio = ratio;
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
        if (!version.is_number_integer() || (version != 1 && version != 2) ||
            !ReadNumber(Field(data, "duration"), pending.duration) || !tracksJson.is_array())
        { return Log::Error("Expected a version 1 or 2 animation with duration and tracks in " + file.u8string(), error); }
        if (version == 2 && !ReadMetadata(data, pending))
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
            if (!name || !keys.is_array()) { return Log::Error("Expected a named bone track in " + file.u8string(), error); }
            BoneTrack track;
            track.bone = *name;
            track.keys.reserve(keys.size());
            for (const Json& dataKey : keys)
            {
                BoneKeyframe key;
                if (!ReadKeyframe(dataKey, key)) { return Log::Error("Invalid key for " + *name + " in " + file.u8string(), error); }
                track.keys.push_back(key);
            }
            pending.tracks.push_back(std::move(track));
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
            }
            data["tracks"].push_back({{"bone", track.bone}, {"keys", std::move(keys)}});
        }
        try { return WriteTextFileAtomically(file, data.dump(2) + "\n", error); }
        catch (const Json::exception& ex) { return Log::Error("Cannot encode " + file.u8string() + ": " + ex.what(), error); }
    }
}
