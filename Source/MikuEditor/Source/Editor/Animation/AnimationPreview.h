#pragma once
#include "AnimationPreviewMode.h"
#include "Framework/Viewport/EditorCamera.h"
#include "Engine/Scene/EntityRegistry.h"
#include "Rendering/Renderer/RenderScene.h"
#include "Rendering/Renderer/SceneRenderTarget.h"
#include <imgui.h>

namespace MIKU
{
    class World;
    class RenderSystem;
    class EditorImages;

    class AnimationPreview
    {
    public:
        AnimationPreview(World& world, RenderSystem& system, EditorImages& images);
        AnimationPreview(const AnimationPreview&) = delete;
        AnimationPreview& operator=(const AnimationPreview&) = delete;
        void Draw(SceneEntity entity, ImVec2 size, AnimationPreviewMode mode, const std::string& selectedBone);
        // Render after the panel has processed its controls, before ImGui samples this frame's image.
        bool Render();
        const SceneRenderTarget* GetDisplayTexture() const { return display.IsValid() ? &display : nullptr; }
    private:
        World& world;
        RenderSystem& system;
        EditorImages& images;
        PrimitiveSceneProxy proxy;
        RenderScene scene;
        EditorCamera camera;
        SceneRenderTarget display;
        SceneEntity requested = NullSceneEntity, framed = NullSceneEntity;
        AnimationPreviewMode requestedMode = AnimationPreviewMode::Character;
        std::string meshKey;
        ImDrawList* overlay = nullptr;
        ImVec2 imageOrigin{}, imageSize{}, clipMin{}, clipMax{};
        std::string highlightedBone;
    };
}
