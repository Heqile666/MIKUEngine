#pragma once
#include "SecondaryMotion.h"
#include "SkirtMotion.h"
#include "TrainCloth.h"
#include "ClothProperties.h"
#include "GarmentMesh.h"
#include "MeshSkinning.h"

namespace MIKU
{
    struct MeshAsset;
    struct HairSurface;
    class HairObstacles;
    class CompiledAnimation;
    struct SectionPhysicsProfile
    {
        enum Group : unsigned { Hair = 1, Chest = 2, Thigh = 4, Skirt = 8 };
        std::vector<unsigned> groups;
        std::vector<ClothSectionInfo> sections;
        // Material-local triangle ranges [first, end) in a separately
        // authored fitted panel. The renderer can keep batching the draws.
        struct PanelPart
        {
            std::uint32_t surface, outline, triangleCount;
            std::vector<std::pair<std::uint32_t, std::uint32_t>> ranges;
            bool strap = false;
        };
        std::vector<PanelPart> fittedPanel; // Cloth first, then attached trim.
        ClothProperties defaults, material;
        bool skirtBound = false, trainBound = false;
        std::string error;
        void Load(const MeshAssetInfo& info, const nlohmann::json& preset, const SecondaryMotionSettings& settings);
    };

    struct SecondaryMotionBinding
    {
        MotionRig rig;
        struct Attachment
        {
            std::vector<MotionTouch> touches;
            bool visible = false;
            std::size_t firstTouch = 0, firstHair = 0;
            glm::mat4 relative{1.f};
        };
        std::map<std::string, Attachment> attachments;
        std::vector<MeshSkinning::SectionRange> hairMask;
        std::vector<MeshSkinning::SectionRange> hairWeights;
        SkirtRig skirt;
        TrainCloth train;
        SectionPhysicsProfile profile;
        std::vector<unsigned> jointGroups;
        const SectionPhysicsProfile& InspectSections(const MeshAsset& mesh);
        std::shared_ptr<const GarmentBinding> garment;
        std::string garmentError;
        std::vector<bool> nearOnly;
        unsigned mediumChains = 0;
        std::vector<std::uint32_t> replaced;
        std::vector<std::uint32_t> garmentReplaced;
        std::vector<std::uint32_t> hairReplaced;
        std::shared_ptr<const HairSurface> hairSurface;
        std::shared_ptr<HairObstacles> hairObjects;
        void ResolveHair(SkeletalMeshPose& pose,const SkeletalMeshComponent& component,std::uint32_t owner,
                         float fade,std::vector<std::uint32_t>& dirty) const;
        bool HasHairFollower(const MeshAsset& asset) const;
        void ResolveHairFollower(SkeletalMeshPose& pose,float fade,std::vector<std::uint32_t>& dirty) const;
        void SyncHairLayers(SkeletalMeshPose& pose,const SkeletalMeshComponent& component,std::uint32_t owner,
                            std::vector<std::uint32_t>& dirty) const;
        // Resolve names, authored tracks and per-clip overrides once per binding.
        void Load(const MeshAsset& mesh, const SecondaryMotionSettings& settings, const std::string& clipKey,
                  const CompiledAnimation* clip, SecondaryMotionDebug& debug, std::uint32_t section = UINT32_MAX);
    };
}
