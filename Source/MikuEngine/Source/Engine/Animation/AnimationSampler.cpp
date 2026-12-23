#include "mikupch.h"
#include "AnimationClip.h"
#include "AnimationDerivedData.h"
#include <ozz/animation/offline/animation_builder.h>
#include <ozz/animation/offline/raw_animation.h>
#include <ozz/animation/offline/raw_animation_utils.h>
#include <ozz/animation/runtime/animation.h>
#include <ozz/animation/runtime/sampling_job.h>
#include <ozz/animation/runtime/skeleton.h>
#include <ozz/base/maths/soa_transform.h>
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace MIKU
{
    namespace
    {
        ozz::math::Quaternion ToOzz(const glm::quat& rotation)
        {
            const glm::quat q = glm::normalize(rotation);
            return {q.x, q.y, q.z, q.w};
        }
    }

    BonePose SampleBoneTrack(const BoneTrack& track, float seconds)
    {
        if (track.keys.empty() || !std::isfinite(seconds)) { return {}; }
        const std::vector<BoneKeyframe>::const_iterator next = std::lower_bound(track.keys.begin(), track.keys.end(),
            seconds, [](const BoneKeyframe& key, float t) { return key.time < t; });
        if (next == track.keys.end()) { return track.keys.back().pose; }
        if (next == track.keys.begin() || next->time == seconds) { return next->pose; }
        const BoneKeyframe& first = *std::prev(next);
        const float ratio = (seconds - first.time) / (next->time - first.time);
        const ozz::math::Quaternion q = ozz::animation::offline::LerpRotation(ToOzz(first.pose.rotation), ToOzz(next->pose.rotation), ratio);
        return {glm::mix(first.pose.translation, next->pose.translation, ratio), glm::quat(q.w, q.x, q.y, q.z),
                glm::mix(first.pose.scale, next->pose.scale, ratio)};
    }

    struct CompiledAnimation::Data
    {
        std::string poseKey;
        float duration = 0.f;
        bool constraintsBaked = false;
        std::size_t boneCount = 0;
        std::vector<std::size_t> targetBones;
        std::unordered_map<std::string, std::vector<MorphKeyframe>> morphs;
        ozz::unique_ptr<ozz::animation::Animation> animation;
    };

    CompiledAnimation::CompiledAnimation(std::shared_ptr<const Data> compiled) : data(std::move(compiled)) {}

    float CompiledAnimation::Duration() const { return data->duration; }
    const std::string& CompiledAnimation::PoseKey() const { return data->poseKey; }
    bool CompiledAnimation::HasBakedConstraints() const { return data->constraintsBaked; }
    std::vector<float> CompiledAnimation::SampleMorphs(const std::vector<std::string>& targets, float seconds) const
    {
        if (data->morphs.empty() || !std::isfinite(seconds)) { return {}; }
        std::vector<float> weights(targets.size());
        for (std::size_t i = 0; i < targets.size(); ++i)
        {
            const auto track = data->morphs.find(targets[i]);
            if (track == data->morphs.end()) { continue; }
            const auto& keys = track->second;
            const auto next = std::lower_bound(keys.begin(), keys.end(), seconds,
                [](const MorphKeyframe& key, float time) { return key.time < time; });
            if (next == keys.end()) { weights[i] = keys.back().weight; }
            else if (next == keys.begin() || next->time == seconds) { weights[i] = next->weight; }
            else
            {
                const auto& first = *std::prev(next);
                weights[i] = glm::mix(first.weight, next->weight, (seconds - first.time) / (next->time - first.time));
            }
        }
        return weights;
    }
    const std::vector<std::size_t>& CompiledAnimation::TargetBoneIndices() const { return data->targetBones; }

    std::shared_ptr<const CompiledAnimation> CompiledAnimation::Build(const AnimationClip& clip,
        const std::vector<std::string>& boneNames, std::string* error)
    {
        return BuildCached(clip, boneNames, {}, error);
    }

    std::shared_ptr<const CompiledAnimation> CompiledAnimation::BuildCached(const AnimationClip& clip,
        const std::vector<std::string>& boneNames, const std::filesystem::path& cacheDirectory, std::string* error)
    {
        if (!clip.Validate(error)) { return {}; }
        if (boneNames.empty() || clip.tracks.size() > ozz::animation::Skeleton::kMaxJoints)
        {
            Log::Error("Animation requires a target skeleton and at most " +
                       std::to_string(ozz::animation::Skeleton::kMaxJoints) + " animated bones", error);
            return {};
        }
        std::unordered_map<std::string_view, std::size_t> indices;
        for (std::size_t i = 0; i < boneNames.size(); ++i)
        {
            if (boneNames[i].empty() || !indices.emplace(boneNames[i], i).second)
            {
                Log::Error("Target skeleton contains an empty or duplicate bone name", error);
                return {};
            }
        }
        const std::shared_ptr<Data> compiled = std::make_shared<Data>();
        compiled->duration = clip.duration;
        compiled->constraintsBaked = clip.constraintsBaked;
        compiled->boneCount = boneNames.size();
        // The ozz archive only caches joint data. Bind the live curves even on a cache hit.
        for (const MorphTrack& track : clip.morphTracks) { compiled->morphs.emplace(track.target, track.keys); }
        for (const BoneTrack& track : clip.tracks)
        {
            const std::unordered_map<std::string_view, std::size_t>::const_iterator joint = indices.find(track.bone);
            if (joint == indices.end())
            {
                Log::Error("Animation bone is missing from the target skeleton: " + track.bone, error);
                return {};
            }
            compiled->targetBones.push_back(joint->second);
        }
        std::filesystem::path cacheFile;
        compiled->poseKey = AnimationDerivedData::Key(clip, boneNames);
        const auto& key = compiled->poseKey;
        if (!cacheDirectory.empty() && !clip.tracks.empty())
        {
            if (!key.empty())
            {
                cacheFile = cacheDirectory / (key + ".ozzcache");
                compiled->animation = AnimationDerivedData::Read(cacheFile, key, clip);
                if (compiled->animation) { return std::shared_ptr<const CompiledAnimation>(new CompiledAnimation(compiled)); }
            }
        }
        ozz::animation::offline::RawAnimation raw;
        raw.duration = clip.duration;
        for (const BoneTrack& track : clip.tracks)
        {
            ozz::animation::offline::RawAnimation::JointTrack& target = raw.tracks.emplace_back();
            target.translations.reserve(track.keys.size());
            target.rotations.reserve(track.keys.size());
            const bool hasScale = std::any_of(track.keys.begin(), track.keys.end(),
                [](const BoneKeyframe& key) { return key.pose.scale != glm::vec3(1.f); });
            if (hasScale) { target.scales.reserve(track.keys.size()); }
            for (const BoneKeyframe& key : track.keys)
            {
                const glm::vec3& p = key.pose.translation;
                target.translations.push_back({key.time, {p.x, p.y, p.z}});
                target.rotations.push_back({key.time, ToOzz(key.pose.rotation)});
                if (hasScale)
                {
                    const glm::vec3& s = key.pose.scale;
                    target.scales.push_back({key.time, {s.x, s.y, s.z}});
                }
            }
        }
        if (!raw.tracks.empty())
        {
            const ozz::animation::offline::AnimationBuilder builder;
            compiled->animation = builder(raw);
            if (!compiled->animation)
            {
                Log::Error("ozz could not compile the animation tracks (maximum 65535 distinct key times)", error);
                return {};
            }
            if (!cacheFile.empty()) { AnimationDerivedData::Write(cacheFile, key, *compiled->animation); }
        }
        return std::shared_ptr<const CompiledAnimation>(new CompiledAnimation(compiled));
    }

    struct AnimationSampler::State
    {
        ozz::animation::SamplingJob::Context context;
        std::vector<ozz::math::SoaTransform> sampled;
        // Retain the cached clip until the context has been invalidated, including on live asset replacement.
        std::shared_ptr<const CompiledAnimation::Data> bound;
    };

    AnimationSampler::AnimationSampler() = default;
    AnimationSampler::~AnimationSampler() = default;
    AnimationSampler::AnimationSampler(AnimationSampler&&) noexcept = default;
    AnimationSampler& AnimationSampler::operator=(AnimationSampler&&) noexcept = default;

    bool AnimationSampler::Sample(const CompiledAnimation& clip, float seconds, std::vector<BonePose>& output)
    {
        if (!std::isfinite(seconds)) { return Log::Error("Animation sample time must be finite"); }
        if (!state) { state = std::make_unique<State>(); }
        const CompiledAnimation::Data& data = *clip.data;
        if (state->bound != clip.data)
        {
            state->context.Invalidate();
            state->bound = clip.data;
            const int trackCount = static_cast<int>(data.targetBones.size());
            if (state->context.max_tracks() < trackCount) { state->context.Resize(trackCount); }
            state->sampled.resize((trackCount + 3) / 4);
        }
        if (!data.animation) { output.assign(data.boneCount, BonePose{}); return true; }
        ozz::animation::SamplingJob job;
        job.animation = data.animation.get();
        job.context = &state->context;
        job.ratio = std::clamp(seconds, 0.f, data.duration) / data.duration;
        job.output = ozz::make_span(state->sampled);
        if (!job.Run()) { return Log::Error("Failed to sample the skeletal animation"); }

        output.assign(data.boneCount, BonePose{});
        for (std::size_t group = 0; group < state->sampled.size(); ++group)
        {
            const ozz::math::SoaTransform& soa = state->sampled[group];
            ozz::math::SimdFloat4 positions[4], rotations[4], scales[4];
            ozz::math::Transpose3x4(&soa.translation.x, positions);
            ozz::math::Transpose4x4(&soa.rotation.x, rotations);
            ozz::math::Transpose3x4(&soa.scale.x, scales);
            const std::size_t lanes = std::min(std::size_t(4), data.targetBones.size() - group * 4);
            for (std::size_t lane = 0; lane < lanes; ++lane)
            {
                BonePose& pose = output[data.targetBones[group * 4 + lane]];
                ozz::math::Store3PtrU(positions[lane], &pose.translation.x);
                ozz::math::Store3PtrU(scales[lane], &pose.scale.x);
                float q[4];
                ozz::math::StorePtrU(rotations[lane], q);
                pose.rotation = glm::normalize(glm::quat(q[3], q[0], q[1], q[2]));
            }
        }
        return true;
    }
}
