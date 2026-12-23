#pragma once
#include <glm/glm.hpp>
#include <cstdint>
#include <memory>
#include <vector>

namespace MIKU
{
    struct MeshAsset;
    struct SectionPhysicsProfile;
    struct SkeletalMeshComponent;
    struct SkeletalMeshPose;

    // Chains are attached to rendered links, not to the clip's joint indices.
    // A follower mesh and its parent can therefore simulate independently.
    class ChainDynamics
    {
    public:
        ChainDynamics();
        ~ChainDynamics();
        ChainDynamics(ChainDynamics&&) noexcept;
        ChainDynamics& operator=(ChainDynamics&&) noexcept;

        // Bind-pose pins (0 mobile, 1 attached, -1 outside a chain).
        // Ordered links with one representative corner per welded point.
        using Path = std::vector<std::vector<std::uint32_t>>;
        static bool Layout(const MeshAsset& mesh, std::uint32_t surface, std::vector<float>& pins,
                           std::vector<Path>* paths = nullptr);
        static bool Enabled(const SkeletalMeshComponent& owner);
        bool Configure(const MeshAsset& mesh, const SkeletalMeshComponent& owner,
                       const SectionPhysicsProfile* profile);
        bool Active() const { return bool(state); }
        // dt < 0 resets after a discontinuity. dt == 0 reuses a paused pose.
        void Apply(SkeletalMeshPose& pose, const glm::mat4& model, float dt,
                   std::vector<std::uint32_t>& dirty);

    private:
        struct State;
        std::unique_ptr<State> state;
    };
}
