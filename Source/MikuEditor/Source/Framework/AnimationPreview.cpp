#include "AnimationPreview.h"
#include "EditorTheme.h"
#include "ImGuiRenderer.h"
#include "ViewportTexture.h"
#include "SkeletonOverlay.h"
#include "Engine/Core/RenderSystem.h"
#include "Engine/Scene/World.h"
#include "Rendering/Renderer/SceneView.h"
#include <cmath>

namespace MIKU
{
    AnimationPreview::AnimationPreview(World& world, RenderSystem& system, ImGuiRenderer& ui)
        : world(world), system(system), ui(ui)
    {
        scene.AddPrimitive(&proxy);
    }

    AnimationPreview::~AnimationPreview()
    {
        if (display) { system.GetRenderGraphResourcePool()->ReleaseTexture(display); }
    }

    void AnimationPreview::Draw(SceneEntity entity, ImVec2 size, AnimationPreviewMode mode, const std::string& selectedBone)
    {
        if (size.x < 1.f || size.y < 1.f) { return; }
        ImGui::InvisibleButton("##CharacterPreview", size, ImGuiButtonFlags_MouseButtonRight | ImGuiButtonFlags_MouseButtonMiddle);
        if (!ImGui::IsItemVisible()) { return; }
        const ImVec2 topLeft = ImGui::GetItemRectMin();
        const ImVec2 bottomRight = ImGui::GetItemRectMax();
        const MeshComponent* mesh = world.GetEntityRegistry().GetMesh(entity);
        const MeshAssetInfo* info = mesh ? world.FindMeshAsset(mesh->asset) : nullptr;
        if (!info) { return; }
        const ImVec2 scale = GetWindowFramebufferScale();
        const uint32 width = static_cast<uint32>((std::max)(1L, std::lround(size.x * scale.x)));
        const uint32 height = static_cast<uint32>((std::max)(1L, std::lround(size.y * scale.y)));
        const bool resize = !display || display->GetDesc().width != width || display->GetDesc().height != height;
        if (resize && (!display || !ImGui::IsMouseDown(ImGuiMouseButton_Left)) &&
            !EnsureViewportTexture(*system.GetRenderGraphResourcePool(), display, width, height, "AnimationPreview"))
        {
            ImGui::GetWindowDrawList()->AddText(topLeft, ImGui::GetColorU32(ImGuiCol_TextDisabled), "Preview texture unavailable");
            return;
        }
        const bool hovered = ImGui::IsItemHovered();
        const bool reframe = hovered && (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) || ImGui::IsKeyPressed(ImGuiKey_F, false));
        if (framed != entity || meshKey != mesh->asset || reframe || (resize && !ImGui::IsMouseDown(ImGuiMouseButton_Left)))
        {
            if (!camera.FrameBounds(info->boundsMin, info->boundsMax, width, height)) { return; }
            framed = entity;
            meshKey = mesh->asset;
        }
        if (hovered) { ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelY); }
        camera.NavigateViewport(hovered || ImGui::IsItemActive(), size.y);
        const ImTextureRef image = ui.GetSceneTexture(display->GetHandle());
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
            if (display) { system.GetRenderGraphResourcePool()->ReleaseTexture(display); display = nullptr; }
            framed = NullSceneEntity;
            return true;
        }
        if (requestedMode == AnimationPreviewMode::BonesOnly) { proxy.meshBatches.clear(); }
        else { world.BuildMeshPreviewProxy(entity, proxy); }
        const RenderBackendTextureDesc& output = display->GetDesc();
        SceneViewDescription view;
        view.scene = &scene;
        view.cameraPosition = camera.position;
        view.cameraForwardVector = camera.forward;
        view.cameraUpVector = camera.up;
        view.verticalFOV = camera.verticalFOV;
        view.nearClippingPlane = camera.nearClippingPlane;
        view.farClippingPlane = camera.farClippingPlane;
        view.aspectRatio = static_cast<float>(output.width) / output.height;
        view.displayWidth = output.width;
        view.displayHeight = output.height;
        view.displayTexture = display;
        view.environment = SceneViewEnvironment::Studio;
        const SceneView cameraView(view);
        if (overlay)
        {
            overlay->PushClipRect(clipMin, clipMax);
            DrawSkeletonOverlay(*overlay, world.GetSkeletonPose(entity), cameraView.GetWorldToClipMatrix(),
                                imageOrigin, imageSize, highlightedBone);
            overlay->PopClipRect();
            overlay = nullptr;
        }
        return system.RenderSceneView(cameraView);
    }
}
