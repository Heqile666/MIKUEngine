#pragma once
#include "Rendering/RenderBackend/RenderBackendTypes.h"
#include <glm/glm.hpp>

namespace MIKU
{
    class RenderScene;
    class SceneRenderTarget;
    class SceneViewState;
    class RenderGraphPersistentTexture;
    enum class SceneViewMode { Lit, Unlit, Wireframe };
    enum class SceneViewEnvironment { None, Studio, StudioWithGrid };
    struct SceneViewDescription
    {
        void SetRenderTarget(const SceneRenderTarget& target);
        RenderScene* scene = nullptr;
        glm::vec3 cameraPosition{0.0f};
        glm::vec3 cameraForwardVector{0.0f, 0.0f, -1.0f};
        glm::vec3 cameraUpVector{0.0f, 1.0f, 0.0f};
        float orthographicHeight = 0.0f;
        SceneViewMode viewMode = SceneViewMode::Lit;
        float verticalFOV = glm::radians(35.0f);
        float aspectRatio = 1.0f;
        float nearClippingPlane = 0.01f;
        float farClippingPlane = 100.0f;
        glm::vec2 projectionOffset{0.0f};
        uint32 displayWidth = 0;
        uint32 displayHeight = 0;
        RenderGraphPersistentTexture* displayTexture = nullptr;
        SceneViewState* viewState = nullptr;
        SceneViewEnvironment environment = SceneViewEnvironment::None;
    };

    class SceneView
    {
    public:
        // Scene depth increases towards the camera, including in orthographic views.
        static constexpr float FarDepth = 0.0f;
        static constexpr RenderBackendCompareOp DepthTest = RenderBackendCompareOp::Greater;
        static constexpr RenderBackendCompareOp DepthTestOrEqual = RenderBackendCompareOp::GreaterOrEqual;
        explicit SceneView(const SceneViewDescription& description);
        bool IsValid() const { return valid; }
        SceneViewMode GetViewMode() const { return viewMode; }
        const glm::mat4& GetViewMatrix() const { return viewMatrix; }
        const glm::mat4& GetProjectionMatrix() const { return projectionMatrix; }
        const glm::mat4& GetUnjitteredProjectionMatrix() const { return unjitteredProjection; }
        const glm::mat4& GetUnjitteredWorldToClipMatrix() const { return unjitteredWorldToClip; }
        glm::mat4 GetForwardDepthProjectionMatrix() const;
        RenderScene* GetRenderScene() const { return scene; }
        const glm::mat4& GetWorldToClipMatrix() const { return worldToClipMatrix; }
        const glm::mat3& GetWorldToViewRotation() const { return worldToViewRotation; }
        const glm::vec3& GetCameraPosition() const { return cameraPosition; }
        SceneViewState* GetViewState() const { return viewState; }

        RenderScene* scene;
        uint32 displayWidth;
        uint32 displayHeight;
        RenderGraphPersistentTexture* displayTexture;
        SceneViewEnvironment environment;
    private:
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
}
