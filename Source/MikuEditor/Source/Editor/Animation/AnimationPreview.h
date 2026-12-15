#pragma once
#include "AnimationPreviewMode.h"
#include "Framework/Viewport/EditorCamera.h"
#include "Engine/Scene/PreviewScene.h"
#include "Rendering/Renderer/Resources/RenderTarget.h"
#include <imgui.h>

namespace MIKU
{
    class World;
    class Renderer;
    class EditorImages;

    class AnimationPreview
    {
    public:
        AnimationPreview(World& world, Renderer& renderer, EditorImages& images);
        AnimationPreview(const AnimationPreview&) = delete;
        AnimationPreview& operator=(const AnimationPreview&) = delete;
        void Draw(SceneEntity entity, ImVec2 size, AnimationPreviewMode mode, const std::string& selectedBone);
        // Render after the panel has processed its controls, before ImGui samples this frame's image.
        bool Render();
        const RenderTarget* GetDisplayTexture() const { return display.IsValid() ? &display : nullptr; }
    private:
        World& world;
        Renderer& renderer;
        EditorImages& images;
        PreviewScene scene;
        EditorCamera camera;
        RenderTarget display;
        SceneEntity requested = NullSceneEntity, framed = NullSceneEntity;
        AnimationPreviewMode requestedMode = AnimationPreviewMode::Character;
        std::string meshKey;
        ImDrawList* overlay = nullptr;
        ImVec2 imageOrigin{}, imageSize{}, clipMin{}, clipMax{};
        std::string highlightedBone;
    };
}
