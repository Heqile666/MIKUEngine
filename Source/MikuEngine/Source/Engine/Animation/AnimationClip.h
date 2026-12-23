#pragma once
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include <glm/gtc/quaternion.hpp>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace MIKU
{
    inline constexpr const char* AnimationClipExtension = AssetFileExtensions::Animation;

    // Local offsets from the target joint's reference pose, in engine units.
    struct BonePose
    {
        glm::vec3 translation{0.f};
        glm::quat rotation{1.f, 0.f, 0.f, 0.f};
        glm::vec3 scale{1.f};
    };

    struct BoneKeyframe
    {
        float time = 0.f;
        BonePose pose;
    };

    struct BoneTrack
    {
        std::string bone;
        std::vector<BoneKeyframe> keys;
    };

    struct MorphKeyframe
    {
        float time = 0.f;
        float weight = 0.f;
    };

    struct MorphTrack
    {
        std::string target;
        std::vector<MorphKeyframe> keys;
    };

    struct AnimationImportSource
    {
        // Project-relative paths travel with the project. External sources retain their absolute paths.
        std::string motion, model, targetMesh;
    };

    struct AnimationClip
    {
        float duration = 1.f;
        std::vector<BoneTrack> tracks;
        bool constraintsBaked = false;
        std::string skeletonAsset;
        std::uint32_t sourceFrameRate = 0;
        std::uint32_t sampleRate = 30;
        std::optional<AnimationImportSource> importSource;
        std::vector<MorphTrack> morphTracks;

        bool TrySetDuration(float seconds, std::string* error = nullptr);
        bool Validate(std::string* error = nullptr) const;
        bool Load(const std::filesystem::path& file, std::string* error = nullptr);
        bool Save(const std::filesystem::path& file, std::string* error = nullptr) const;
    };

    // Used by the editor to insert a key on an editable (uncompressed) track.
    BonePose SampleBoneTrack(const BoneTrack& track, float seconds);

    class CompiledAnimation
    {
    public:
        static std::shared_ptr<const CompiledAnimation> Build(const AnimationClip& clip,
            const std::vector<std::string>& boneNames, std::string* error = nullptr);
        static std::shared_ptr<const CompiledAnimation> BuildCached(const AnimationClip& clip,
            const std::vector<std::string>& boneNames, const std::filesystem::path& cacheDirectory, std::string* error = nullptr);
        float Duration() const;
        const std::string& PoseKey() const;
        bool HasBakedConstraints() const;
        // Different parts sharing a skeleton may have different facial targets.
        std::vector<float> SampleMorphs(const std::vector<std::string>& targets, float seconds) const;
        // Mesh joint indices in source track order, also used by the sampler.
        const std::vector<std::size_t>& TargetBoneIndices() const;

    private:
        struct Data;
        explicit CompiledAnimation(std::shared_ptr<const Data> data);
        std::shared_ptr<const Data> data;
        friend class AnimationSampler;
    };

    // One sampler per playing instance. The immutable compiled tracks may be shared.
    class AnimationSampler
    {
    public:
        AnimationSampler();
        ~AnimationSampler();
        AnimationSampler(AnimationSampler&&) noexcept;
        AnimationSampler& operator=(AnimationSampler&&) noexcept;
        bool Sample(const CompiledAnimation& animation, float seconds, std::vector<BonePose>& output);

    private:
        struct State;
        std::unique_ptr<State> state;
    };
}
