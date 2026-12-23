#pragma once
#include "Rendering/Renderer/Scene/Scene.h"
#include "ViewPostProcess.h"
#include <glm/glm.hpp>
#include <optional>
#include <vector>

namespace MIKU
{
    class RenderTarget;
    class SceneViewState;
    class RenderGraphPersistentTexture;
    enum class SceneViewMode { Lit, Unlit, Wireframe };
    enum class SceneViewEnvironment { None, Studio, StudioWithGrid };
    struct PrimitiveSectionSelection
    {
        PrimitiveId primitive;
        uint32 sectionIndex; // Source mesh section, not the compacted batch index.
        bool operator==(const PrimitiveSectionSelection& other) const
        { return primitive == other.primitive && sectionIndex == other.sectionIndex; }
        bool operator!=(const PrimitiveSectionSelection& other) const { return !(*this == other); }
    };

    struct SceneViewDescription
    {
        void SetRenderTarget(const RenderTarget& target);
        glm::vec3 cameraPosition{0.0f};
        glm::vec3 cameraForwardVector{0.0f, 0.0f, -1.0f};
        glm::vec3 cameraUpVector{0.0f, 1.0f, 0.0f};
        float orthographicHeight = 0.0f;
        SceneViewMode viewMode = SceneViewMode::Lit;
        float verticalFOV = glm::radians(35.0f);
        float aspectRatio = 1.0f;
        float nearClippingPlane = 0.01f;
        float farClippingPlane = 100.0f;
        bool infiniteFarPlane = false; // Perspective only. Orthographic projections keep a finite range.
        glm::vec2 projectionOffset{0.0f};
        uint32 displayWidth = 0;
        uint32 displayHeight = 0;
        RenderGraphPersistentTexture* displayTexture = nullptr;
        SceneViewState* viewState = nullptr;
        SceneViewEnvironment environment = SceneViewEnvironment::None;
        float worldTimeSeconds = 0.f;
        std::vector<PrimitiveId> selectedPrimitives;
        bool cameraCut = false; // Discontinuous change even if the lens and target are unchanged.
        std::optional<PrimitiveSectionSelection> selectedSection; // Takes precedence over whole-primitive selection.
    };

    struct PostProcessMaterialPass
    {
        ShaderBindings bindings;
        PostProcessStage stage = PostProcessStage::AfterTonemapping;
        float weight = 1.f;
    };

    // Frozen by the view producer. The renderer never reads volume components or resolves project keys.
    struct FinalPostProcessSettings : PostProcessValues
    {
        std::vector<PostProcessMaterialPass> materials;
        bool UsesHdr() const { return PostProcessValues::UsesHdr() || !materials.empty(); }
    };

    class SceneView
    {
    public:
        SceneView(const Scene& inScene, const SceneViewDescription& description, FinalPostProcessSettings settings = {});
        bool IsValid() const { return valid; }
        SceneViewMode GetViewMode() const { return viewMode; }
        const glm::mat4& GetViewMatrix() const { return viewMatrix; }
        const glm::mat4& GetProjectionMatrix() const { return projectionMatrix; }
        const glm::mat4& GetUnjitteredProjectionMatrix() const { return unjitteredProjection; }
        const glm::mat4& GetUnjitteredWorldToClipMatrix() const { return unjitteredWorldToClip; }
        glm::mat4 GetForwardDepthProjectionMatrix() const;
        const Scene* GetScene() const { return scene; }
        const glm::mat4& GetWorldToClipMatrix() const { return worldToClipMatrix; }
        const glm::mat3& GetWorldToViewRotation() const { return worldToViewRotation; }
        const glm::vec3& GetCameraPosition() const { return cameraPosition; }
        const FinalPostProcessSettings& GetPostProcessSettings() const { return postProcess; }
        const PostProcessMaterialPass* GetReplacingTonemapper() const
        { return tonemapper ? &postProcess.materials[*tonemapper] : nullptr; }
        bool UsesHdr() const { return scene->GetEnvironment().UsesHdr() || postProcess.UsesHdr(); }
        SceneViewState* GetViewState() const { return viewState; }

        const Scene* scene;
        uint32 displayWidth;
        uint32 displayHeight;
        // The scene, depth and screen-space effects share the input grid.
        // The temporal resolve and subsequent display passes use the output grid.
        uint32 renderWidth = 0;
        uint32 renderHeight = 0;
        glm::vec2 sampleOffset{0};
        RenderGraphPersistentTexture* displayTexture;
        SceneViewEnvironment environment;
        float worldTimeSeconds;
        bool cameraCut;
        std::vector<PrimitiveId> selectedPrimitives;
        std::optional<PrimitiveSectionSelection> selectedSection;
    private:
        friend class Renderer;
        void BeginRender();
        FinalPostProcessSettings postProcess;
        std::optional<size_t> tonemapper;
        SceneViewMode viewMode = SceneViewMode::Lit;
        glm::mat4 viewMatrix{1.0f};
        glm::mat4 projectionMatrix{1.0f};
        glm::mat4 unjitteredProjection{1.0f};
        glm::mat4 unjitteredWorldToClip{1.0f};
        bool valid = false;
        glm::mat4 worldToClipMatrix{1.0f};
        glm::mat3 worldToViewRotation{1.0f};
        glm::vec3 cameraPosition{0.0f};
        SceneViewState* viewState = nullptr;
    };

    // Views share one scene revision. Each view renders a full target with independent history.
    class SceneViewFamily
    {
    public:
        explicit SceneViewFamily(const Scene& scene);
        void AddView(const SceneViewDescription& options, FinalPostProcessSettings settings = {})
        { views.emplace_back(scene, options, std::move(settings)); }
        const std::vector<SceneView>& GetViews() const { return views; }
        bool IsValid() const;

    private:
        friend class Renderer;
        const Scene& scene;
        uint64 sceneRevision;
        std::vector<SceneView> views;
    };
}
