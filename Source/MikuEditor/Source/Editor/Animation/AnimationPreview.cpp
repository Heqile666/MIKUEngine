#include "AnimationPreview.h"
#include "Framework/UI/EditorTheme.h"
#include "Framework/UI/EditorImages.h"
#include "Framework/Viewport/SkeletonOverlay.h"
#include "Rendering/Renderer/Renderer.h"
#include "Engine/World/World.h"
#include "Rendering/Renderer/View/SceneView.h"
#include <cmath>

namespace MIKU
{
    AnimationPreview::AnimationPreview(World& world, Renderer& renderer, EditorImages& images)
        : world(world), renderer(renderer), images(images)
    {}

    void AnimationPreview::Draw(SceneEntity entity, ImVec2 size, AnimationPreviewMode mode, const std::string& selectedBone)
    {
        if (size.x < 1.f || size.y < 1.f) { return; }
        ImGui::InvisibleButton("##CharacterPreview", size, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight |
                               ImGuiButtonFlags_MouseButtonMiddle);
        if (!ImGui::IsItemVisible()) { return; }
        const ImVec2 topLeft = ImGui::GetItemRectMin();
        const ImVec2 bottomRight = ImGui::GetItemRectMax();
        const MeshComponent* mesh = world.GetEntityRegistry().GetMesh(entity);
        const MeshAssetInfo* info = mesh ? world.GetAssetManager().FindMeshAsset(mesh->asset) : nullptr;
        if (!info) { return; }
        const ImVec2 scale = GetWindowFramebufferScale();
        const uint32 width = static_cast<uint32>((std::max)(1L, std::lround(size.x * scale.x)));
        const uint32 height = static_cast<uint32>((std::max)(1L, std::lround(size.y * scale.y)));
        const bool resize = display.GetWidth() != width || display.GetHeight() != height;
        if (resize && (!display.IsValid() || !ImGui::IsMouseDown(ImGuiMouseButton_Left)) &&
            !renderer.ResizeSceneTarget(display, width, height, "AnimationPreview"))
        {
            ImGui::GetWindowDrawList()->AddText(topLeft, ImGui::GetColorU32(ImGuiCol_TextDisabled), "Preview texture unavailable");
            return;
        }
        const bool hovered = ImGui::IsItemHovered();
        const bool reframe = hovered && !ImGui::GetIO().WantTextInput &&
            (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) ||
             (!ImGui::IsAnyMouseDown() && ImGui::IsKeyChordPressed(ImGuiKey_F)));
        if (framed != entity || meshKey != mesh->asset || reframe || (resize && !ImGui::IsMouseDown(ImGuiMouseButton_Left)))
        {
            if (!camera.FrameBounds(info->boundsMin, info->boundsMax, width, height)) { return; }
            framed = entity;
            meshKey = mesh->asset;
        }
        if (hovered) { ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelY); }
        camera.NavigateViewport(ImGui::IsAnyMouseDown() ? ImGui::IsItemActive() : hovered, size.y);
        const ImTextureRef image = images.GetSceneImage(display);
        if (image.GetTexID() == ImTextureID_Invalid) { return; }
        ImGui::GetWindowDrawList()->AddImage(image, topLeft, bottomRight);
        if (mode != AnimationPreviewMode::Character)
        {
            overlay = ImGui::GetWindowDrawList();
            imageOrigin = topLeft;
            imageSize = size;
            clipMin = overlay->GetClipRectMin();
            clipMax = overlay->GetClipRectMax();
            highlightedBone = selectedBone;
        }
        ImGui::SetItemTooltip("Right-drag to orbit, middle-drag to pan, scroll to zoom. Double-click to frame the character.");
        requested = entity;
        requestedMode = mode;
    }

    bool AnimationPreview::Render()
    {
        const SceneEntity entity = std::exchange(requested, NullSceneEntity);
        if (entity == NullSceneEntity)
        {
            display.Reset();
            framed = NullSceneEntity;
            return true;
        }
        SceneViewDescription view;
        view.cameraPosition = camera.position;
        view.cameraForwardVector = camera.forward;
        view.cameraUpVector = camera.up;
        view.verticalFOV = camera.verticalFOV;
        view.nearClippingPlane = camera.nearClippingPlane;
        view.farClippingPlane = camera.farClippingPlane;
        view.infiniteFarPlane = camera.infiniteFarPlane;
        view.projectionOffset = camera.projectionOffset;
        view.aspectRatio = static_cast<float>(display.GetWidth()) / display.GetHeight();
        view.SetRenderTarget(display);
        view.environment = SceneViewEnvironment::Studio;
        const auto mesh = requestedMode == AnimationPreviewMode::BonesOnly ? NullSceneEntity : entity;
        auto family = scene.BuildView(world, mesh, view);
        const SceneView& cameraView = family.GetViews().front();
        if (overlay)
        {
            overlay->PushClipRect(clipMin, clipMax);
            DrawSkeletonOverlay(*overlay, world.GetSkeletonPose(entity), cameraView.GetWorldToClipMatrix(),
                                imageOrigin, imageSize, highlightedBone);
            overlay->PopClipRect();
            overlay = nullptr;
        }
        return renderer.RenderViewFamily(family);
    }
}
