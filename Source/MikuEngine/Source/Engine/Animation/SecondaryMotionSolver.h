#pragma once
#include "SecondaryMotion.h"
#include "TissueVolume.h"

namespace MIKU
{
    struct BonePose;
    struct MeshSkinning;
    class TrainCloth;

    // One instance per pose source. Rig indices and chain topology are fixed until reset.
    class SecondaryMotionSolver
    {
    public:
        // Globals include animation and IK, never the previous simulation output. A zero step seeds
        // the anchor histories. The caller supplies an identity offset for every joint.
        void Step(const MotionRig& rig, const MeshSkinning& skin, const std::vector<glm::mat4>& globals,
                  const glm::mat4& entityToWorld, float dt, std::vector<BonePose>& offsets, SecondaryMotionDebug* debug,
                  unsigned chainLimit = ~0u, MotionSolver method = MotionSolver::Legacy,
                  const TrainCloth* feedback = nullptr);
        const std::vector<MotionCollider>& GarmentColliders() const { return garmentColliders; }
        void ApplyTissue(SkeletalMeshPose& pose, const std::vector<glm::mat4>& clean, float fade,
                         std::vector<std::uint32_t>& changed) const;

    private:
        struct Particle
        {
            bool seeded = false;
            glm::vec3 anchor{0.f}, travel{0.f};
            glm::vec3 offset{0.f}, previousOffset{0.f};
        };

        struct Spring
        {
            unsigned samples = 0;
            glm::vec3 anchor{0.f}, travel{0.f}, acceleration{0.f}, lateral{0.f};
            glm::vec3 offset{0.f}, velocity{0.f};
            glm::vec3 innerOffset{0.f}, innerVelocity{0.f};
        };

        std::vector<Particle> particles;
        std::vector<Spring> springs;
        std::vector<TissueVolume> volumes;
        std::vector<MotionCollider> garmentColliders;
        std::vector<SecondaryMotionDebug::Segment> capsules;
    };
}
