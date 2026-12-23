#pragma once
#include "InspectorProperties.h"
#include "DetailsTypes.h"
#include <optional>

namespace MIKU::Inspector
{
    std::vector<SceneEntity> MeshEntities(const EntityRegistry& registry, const std::vector<SceneEntity>& selection);
    const MeshAssetInfo* FindModelInfo(const std::vector<PanelMeshOption>& models, const MeshComponent& mesh);
    std::string SectionName(const MeshAssetInfo& info, size_t section);
    struct MeshGroupHeading
    {
        const char* table;
        const char* id;
        const char* label;
        const char* hint;
        bool defaultOpen = false;
        const char* valueLabel = nullptr;
    };
    bool BeginMeshGroup(const MeshGroupHeading& heading, std::optional<size_t> count, bool filtered);
    void EndMeshGroup();
    void DrawMeshInputs(InspectorGroup<MeshComponent>& group, const MeshAssetInfo* info, const InspectorAssets& assets);
    inline constexpr char SectionPhysicsSearchTerms[] =
        "Secondary motion Physics Preset Simulation Quality Debug overlay Hair Chest Thigh Skirt Dress train Cloth "
        "Hair physics Hair solver Realtime XPBD Baked rods PMX rigid bodies Hybrid guides "
        "Sheet strength Shear damping Flow shelter Flow lift Drive Auto Animation Blend Replace Hair status "
        "Gravity scale Drag Twist inertia Twist stiffness Self collision Surface collision Surface gap "
        "Strand coupling Shape memory Contact friction Inertia smoothing "
        "Solver Legacy XPBD VBD Tissue Volume error Contacts Tetrahedra Garment drive Realtime Baked Cache GPU Fabric Satin Chiffon Denim "
        "Enabled Mode Weight Frequency Damping Inertia Swing limit Radius Limits Motion airflow Fold support "
        "Body response Cloth response Natural Soft Light Vertical offset "
        "Physics paint Paint weights Motion weight Simulation mask Max distance Stiffness Chain dynamics Fitted tissue Soft body Attachment "
        "Fabric properties Density Warp Weft Shear Bending Buckling Thickness Friction Follow Gravity Travel Floor "
        "Collision Settings Collision Target Collision Thickness Continuous Collision Self Collision Collision Iterations "
        "Penetration Recovery Recovery Distance Collision Debug Reset collision "
        "Physics weight Mobility Pin width Free at Custom Inherited Link outline Reset tuning Reset motion";
    void SetSectionAnimationOnly(InspectorGroup<SkeletalMeshComponent>& group, const MeshAssetInfo& info,
                                 const InspectorAssets& assets, uint32 section, bool animationOnly);
    void DrawSectionPhysics(InspectorGroup<SkeletalMeshComponent>& group, const MeshAssetInfo& info,
                            const InspectorAssets& assets, uint32 section, const SectionMotionHistory& history);
    void DrawAnimationMeshSections(InspectorGroup<SkeletalMeshComponent>& group, const MeshAssetInfo& info,
                                   const InspectorAssets& assets, const SectionMotionHistory& history);
    // Returns true when the instance summary was used to open the instance editor.
    bool DrawMeshDetails(InspectorGroup<MeshComponent>& group, const std::vector<PanelMeshOption>& models,
                         MeshAssignment& pendingModel, std::string& selectedBone, const InspectorAssets& assets,
                         ShaderAssignment& pendingShader, ShaderParameterEdit& pendingParameter);
    void DrawMeshInstances(InspectorGroup<MeshComponent>& group, const std::vector<PanelMeshOption>& models,
                           const InspectorAssets& assets);
    bool MatchesMeshSections(const MeshComponent& mesh, const std::vector<PanelMeshOption>& models,
                            const InspectorAssets& assets, const std::string& filter);
    void DrawMeshSections(InspectorGroup<MeshComponent>& group, const MeshAssetInfo& info,
                         const InspectorAssets& assets, ShaderAssignment& pendingShader,
                         ShaderParameterEdit& pendingParameter);
}
