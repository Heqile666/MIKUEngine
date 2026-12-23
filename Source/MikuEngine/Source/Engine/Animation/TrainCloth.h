#pragma once
#include "SecondaryMotion.h"
#include <memory>
#include <nlohmann/json.hpp>

namespace MIKU
{
    struct MeshAsset;
    struct SkeletalMeshPose;

    // A sparse triangular proxy for an already skinned train. Its state belongs to one
    // pose source. Only Apply writes vertices, after the regular skinning pass.
    class TrainCloth
    {
    public:
        TrainCloth();
        ~TrainCloth();
        TrainCloth(TrainCloth&&) noexcept;
        TrainCloth& operator=(TrainCloth&&) noexcept;
        bool Active() const { return bool(data); }
        std::uint32_t NodeCount() const;
        bool InfluencedBy(std::uint32_t joint) const;
        void Bind(const MeshAsset& mesh, const nlohmann::json& preset, const MotionTuning& tuning,
                  MotionSolver solver = MotionSolver::Legacy);
        // Mean reaction of the cloth on a capsule's first joint, in model metres.
        glm::vec3 ContactReaction(std::uint32_t joint) const;
        void Step(const std::vector<glm::mat4>& globals, const glm::mat4& entityToWorld, float dt,
                  const std::vector<MotionCollider>& colliders, SecondaryMotionDebug* debug);
        void Apply(SkeletalMeshPose& pose, std::vector<std::uint32_t>& changedBlocks, float fade) const;

    private:
        struct Data;
        std::unique_ptr<Data> data;
    };
}
