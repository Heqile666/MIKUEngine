#pragma once
#include "GarmentData.h"
#include "SecondaryMotion.h"
#include <memory>
#include <nlohmann/json.hpp>

namespace MIKU
{
    struct MeshAsset;
    struct MeshAssetInfo;
    struct SkeletalMeshPose;
    struct SkeletalMeshComponent;

    enum class ClothRole { Skirt, Train, Ornament, Collider };
    struct ClothSectionInfo
    {
        ClothRole role;
        std::uint32_t surface, outline; // Mesh section indices, UINT32_MAX when there is no outline.
        ClothSectionTuning defaults;
    };

    // Paint is authored on the original section, never on the solver's remesh.
    // Positions and the procedural pin weight are in section-local corner order.
    struct ClothPaintLayout
    {
        std::uint64_t topology = 0;
        std::vector<glm::vec3> positions;
        std::vector<float> pin; // -1 excludes rigid pieces and unbound corners
        float maxDistance = 0.f, thickness = 0.f;
        float mobility = 1.f;
    };

    // Resolve the same pairs as Bind without loading vertex data or building a simulation mesh.
    bool DescribeClothSections(const MeshAssetInfo& info, const nlohmann::json& preset,
                               std::vector<ClothSectionInfo>& sections, std::string& error);

    // An immutable garment/skin correspondence. The worker baking a clip
    // owns its copy even when the editor reloads the source mesh or scene.
    class GarmentBinding
    {
    public:
        static bool BuildPaintLayout(const MeshAsset& mesh, const SecondaryMotionSettings& settings,
                                     std::uint32_t surface, ClothPaintLayout& layout, std::string& error);
        bool Bind(const MeshAsset& mesh, const nlohmann::json& preset, bool skirt, bool train,
                  std::string& error, bool replaceAll = false, const SecondaryMotionSettings* settings = nullptr);
        const GarmentMesh& Mesh() const;
        const std::vector<std::uint32_t>& ReplacementJoints() const;
        std::uint64_t Signature() const;
        void Sample(const std::vector<glm::mat4>& globals, GarmentFrame& frame) const;
        void ResolveContacts(SkeletalMeshPose& pose, const SkeletalMeshComponent& component,
                             std::uint32_t owner, float fade, std::vector<std::uint32_t>& dirty,
                             const std::vector<MotionTouch>& touches = {}) const;
        void InspectContacts(SkeletalMeshPose& pose, const SkeletalMeshComponent& component,
                             std::uint32_t owner) const;
        void Apply(SkeletalMeshPose& pose, const std::vector<glm::vec3>& offsets,
                   std::vector<std::uint32_t>& changedBlocks, float fade,
                   float skirtWeight = 1.f, float trainWeight = 1.f) const;

    private:
        struct Data;
        std::shared_ptr<const Data> data;
    };
}
