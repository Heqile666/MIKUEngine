#pragma once
#include "Editor/AnimationPreviewMode.h"
#include "EditorCamera.h"
#include "Engine/Scene/EntityRegistry.h"
#include "Rendering/Renderer/RenderScene.h"
#include <imgui.h>

namespace MIKU
{
    class World;
    class RenderSystem;
    class ImGuiRenderer;

    class AnimationPreview
    {
    public:
        AnimationPreview(World& world, RenderSystem& system, ImGuiRenderer& ui);
        ~AnimationPreview();
        AnimationPreview(const AnimationPreview&) = delete;
        AnimationPreview& operator=(const AnimationPreview&) = delete;
        void Draw(SceneEntity entity, ImVec2 size, AnimationPreviewMode mode, const std::string& selectedBone);
        // Render after the panel has processed its controls, before ImGui samples this frame's image.
        bool Render();
        RenderGraphPersistentTexture* GetDisplayTexture() const { return display; }
    private:
        World& world;
        RenderSystem& system;
        ImGuiRenderer& ui;
        PrimitiveSceneProxy proxy;
        RenderScene scene;
        EditorCamera camera;
        RenderGraphPersistentTexture* display = nullptr;
        SceneEntity requested = NullSceneEntity, framed = NullSceneEntity;
        AnimationPreviewMode requestedMode = AnimationPreviewMode::Character;
        std::string meshKey;
        ImDrawList* overlay = nullptr;
        ImVec2 imageOrigin{}, imageSize{}, clipMin{}, clipMax{};
        std::string highlightedBone;
    };
}
