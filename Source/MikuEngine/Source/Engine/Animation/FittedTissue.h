#pragma once
#include "SecondaryMotion.h"
#include <memory>

namespace MIKU
{
    struct SkeletalMeshPose;
    struct SkeletalMeshComponent;
    struct SectionPhysicsProfile;
    // Animation supplies the moving reference. The solve and surface embedding
    // never write joints, so a painted patch needs no extra bones or keyframes.
    class FittedTissue
    {
      public:
        void Bind(const MeshAsset&, const SecondaryMotionSettings&, std::uint32_t outline, MotionRig& rig,
                  SecondaryMotionDebug&, const SectionPhysicsProfile* profile = nullptr,
                  std::uint32_t section = UINT32_MAX);
        void Step(const std::vector<glm::mat4>& globals, const glm::mat4& world, float dt, const MotionRig&,
                  SecondaryMotionDebug*);
        void Apply(SkeletalMeshPose&, float fade, std::vector<std::uint32_t>& dirty,
                   const SkeletalMeshComponent&, std::uint32_t section) const;
        void ResolveLinks(SkeletalMeshPose&, float fade, std::vector<std::uint32_t>& dirty,
                          const SkeletalMeshComponent&, std::uint32_t section) const;
        bool Active() const { return !!state; }

      private:
        struct State;
        std::shared_ptr<State> state;
    };
} // namespace MIKU
