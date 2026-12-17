#include "MikuEditorPrivate.h"
#include "Framework/UI/AssetDragDrop.h"
#include "Rendering/Renderer/Renderer.h"
#include "Engine/World/World.h"
#include "Foundation/Log/Log.h"
#include "Foundation/Mathematics/MathUtility.h"
#include "Framework/Presentation/EditorPresentation.h"
#include "Rendering/Renderer/View/SceneView.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Editor/Scene/ScenePanels.h"
#include "Framework/UI/EditorImages.h"
#include "Framework/UI/EditorTheme.h"
#include "Editor/Workspace/EditorWorkspace.h"
#include <imgui_internal.h>
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <limits>

namespace MIKU
{
    bool MikuEditor::Impl::EnsureDisplaySize(uint32 width, uint32 height)
    {
        return renderer->ResizeSceneTarget(displayTexture, width, height, "EditorDisplay") ||
               Log::Error("Cannot allocate the viewport texture");
    }

    bool MikuEditor::Impl::DrawViewport()
    {
        lastViewportDrawCalls = 0;
        bool success = true;
        ViewportTools::BeginFrame();
        viewportEditing = false;
        bool hasImage = false;
        const bool immersive = viewportTools.immersive;
        ImGuiWindowFlags flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        if (immersive)
        {
            // Keep the dock tab alive. Exiting immersive mode must restore the original layout.
            ImGui::Begin("Viewport", nullptr, flags);
            ImGui::End();
            const ImGuiViewport* main = ImGui::GetMainViewport();
            ImGui::SetNextWindowViewport(main->ID);
            ImGui::SetNextWindowPos(main->Pos);
            ImGui::SetNextWindowSize(main->Size);
            flags |= ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoMove;
        }
        if (restoreViewportFocus) { ImGui::SetNextWindowFocus(); restoreViewportFocus = false; }
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        const bool visible = ImGui::Begin(immersive ? "Viewport###ImmersiveViewport" : "Viewport", nullptr, flags);
        ImGui::PopStyleVar();
        if (visible)
        {
            const glm::vec3 focus = (boundsMin + boundsMax) * 0.5f;
            const ImGuiIO& io = ImGui::GetIO();
            const auto blocked = [&]() {
                return io.AppFocusLost || io.WantTextInput || ImGui::GetInputTextState(ImGui::GetActiveID()) ||
                       ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel) ||
                       ImGui::GetDragDropPayload() != nullptr;
            };
            const bool keyboard = !blocked() && !ImGui::IsAnyItemActive() &&
                (ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows) || ImGui::IsWindowHovered());
            if (keyboard)
            {
                viewportTools.HandleShortcuts(viewport.camera, *scenePanels, world->GetEntityRegistry(), focus);
                if (immersive && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) { viewportTools.immersive = false; }
            }
            viewportTools.DrawToolbar(viewport.camera, *scenePanels, world->GetEntityRegistry(), focus, showGroundGrid,
                                      session.shortcuts.Get(EditorShortcut::GameView));
            const ImVec2 available = ImGui::GetContentRegionAvail();
            const ImVec2 scale = GetWindowFramebufferScale();
            if (available.x >= 1.0f && available.y >= 1.0f)
            {
                const uint32 width = Math::Max(1u, static_cast<uint32>(std::lround(available.x * scale.x)));
                const uint32 height = Math::Max(1u, static_cast<uint32>(std::lround(available.y * scale.y)));
                // Scale the existing image during a splitter drag; allocate the final render size when the pointer is released.
                if ((!displayTexture.IsValid() || !ImGui::IsMouseDown(ImGuiMouseButton_Left)) && !EnsureDisplaySize(width, height))
                {
                    ImGui::End();
                    return false;
                }
                const float fit = Math::Min(available.x * scale.x / displayTexture.GetWidth(),
                                            available.y * scale.y / displayTexture.GetHeight());
                const ImVec2 size{displayTexture.GetWidth() * fit / scale.x, displayTexture.GetHeight() * fit / scale.y};
                const ImVec2 start = ImGui::GetCursorScreenPos();
                ImGui::SetCursorScreenPos({start.x + (available.x - size.x) * 0.5f, start.y + (available.y - size.y) * 0.5f});
                const ImTextureRef sceneImage = presentation->GetImages()->GetSceneImage(displayTexture);
                if (sceneImage.GetTexID() == ImTextureID_Invalid)
                {
                    ImGui::End();
                    return Log::Error("Cannot sample the viewport texture");
                }
                ImGui::Image(sceneImage, size);
                const ImVec2 imageMin = ImGui::GetItemRectMin(), imageMax = ImGui::GetItemRectMax();
                const bool hovered = ImGui::IsItemHovered();
                viewportImageMin = imageMin;
                viewportImageSize = size;
                const std::string droppedModel = AcceptMeshDrop();
                const std::string droppedShader = AcceptShaderDrop();
                const float font = ImGui::GetFontSize();
                hasImage = true;
                const bool perspective = world->GetEntityRegistry().IsValid(scenePanels->GetViewportCamera()) ||
                                         viewport.camera.projection == ViewportProjection::Perspective;
                const auto pointer = viewportTools.RoutePointer(hovered, blocked(), perspective);
                glm::mat3 rotation{1};
                success = RenderView(pointer.camera, size.y, true, &rotation);
                if (success)
                {
                    if (viewportTools.Interact(*world, *scenePanels, pointer.tools)) { NotifySceneEdited(); }
                    if (pointer.camera && (ImGui::IsMouseDragging(ImGuiMouseButton_Right) ||
                                       ImGui::IsMouseDragging(ImGuiMouseButton_Middle) ||
                                       ImGui::IsMouseDragging(ImGuiMouseButton_Left)))
                    {
                        ImGui::SetMouseCursor(ImGuiMouseCursor_None);
                        // Recenter only at the edge. Teleport also clears the synthetic mouse delta.
                        if ((io.BackendFlags & ImGuiBackendFlags_HasSetMousePos) && ImGui::IsMousePosValid() &&
                            (io.MousePos.x <= imageMin.x + 1 || io.MousePos.x >= imageMax.x - 1 ||
                             io.MousePos.y <= imageMin.y + 1 || io.MousePos.y >= imageMax.y - 1))
                        { ImGui::TeleportMousePos({imageMin.x + size.x * .5f, imageMin.y + size.y * .5f}); }
                    }
                    viewportEditing = viewportTools.IsEditing();
                    if (!droppedShader.empty() && viewportTools.ApplyShaderDrop(*document, *world, ImGui::GetMousePos(), droppedShader, sceneFileStatus))
                    {
                        NotifySceneEdited();
                    }
                    if (!droppedModel.empty() && IsValidAssetKey(droppedModel))
                    {
                        const glm::vec3 at = viewportTools.Placement(*world, ImGui::GetMousePos(),focus);
                        const SceneEntity added = document->AddModel(std::filesystem::u8path(droppedModel),at);
                        if (added!=NullSceneEntity) { scenePanels->SelectEntity(added); NotifySceneEdited(); }
                        sceneFileStatus = added==NullSceneEntity ? document->GetLastError() : "Placed "+droppedModel;
                    }
                    if (!viewportTools.gameView && size.x > font * 8 && size.y > font * 5)
                    {
                        const float inset = font * 2.4f;
                        DrawViewportAxes({imageMax.x - inset, imageMin.y + inset}, rotation);
                    }
                }
            }
        }
        if (!hasImage || immersive != viewportTools.immersive)
        {
            restoreViewportFocus = immersive != viewportTools.immersive;
            viewportTools.CancelInteraction();
            viewport.camera.NavigateViewport(false, 0.f);
        }
        ImGui::End();
        return success;
    }

    bool MikuEditor::Impl::RenderView(bool acceptCameraInput, float viewportHeight, bool studio, glm::mat3* rotation)
    {
        const uint32 width = displayTexture.GetWidth();
        const uint32 height = displayTexture.GetHeight();
        const bool reframed = cameraFramePending;
        if (!ApplyPendingCameraFrame(width, height)) { return false; }
        SceneCameraPose camera{};
        const EntityRegistry& registry = world->GetEntityRegistry();
        const SceneEntity selectedCamera = scenePanels ? scenePanels->GetViewportCamera() : registry.GetActiveCamera();
        bool useSceneCamera = registry.TryGetCameraPose(selectedCamera,camera);
        // Compare before navigation adopts the active camera. The first drag is
        // continuous even when control passes to the free viewport camera.
        const SceneEntity startingCamera = useSceneCamera ? selectedCamera : NullSceneEntity;
        const bool cameraCut = reframed || !hadViewportHistory || startingCamera != previousViewportCamera;
        const glm::vec3 focus = (boundsMin+boundsMax)*0.5f;
        glm::vec2 cursorOffset{};
        if (acceptCameraInput)
        {
            const ImVec2 mouse = ImGui::GetMousePos();
            cursorOffset = {mouse.x - viewportImageMin.x - viewportImageSize.x * .5f,
                            mouse.y - viewportImageMin.y - viewportImageSize.y * .5f};
        }
        if (presentation->HasUi() && viewport.camera.NavigateViewport(acceptCameraInput, viewportHeight,
                useSceneCamera ? &camera : nullptr, focus, cursorOffset) &&
            useSceneCamera && scenePanels)
        {
            scenePanels->SetViewportCamera(NullSceneEntity);
            useSceneCamera = false;
        }
        // Evaluate the final camera position before synchronizing proxies for this view, including captures.
        const glm::vec3 viewpoint = useSceneCamera ? camera.position : viewport.camera.position;
        if (scenePanels) { scenePanels->UpdateLevelStreamingPreview(*world, viewpoint); }
        world->SyncScene();
        const SceneViewEnvironment environment = !studio ? SceneViewEnvironment::None :
            showGroundGrid && !viewportTools.gameView ? SceneViewEnvironment::StudioWithGrid : SceneViewEnvironment::Studio;
        const SceneViewMode mode = studio ? viewportTools.viewMode : SceneViewMode::Lit;
        const bool useHistory = (studio && viewportTools.realtime) || !presentation->HasUi();
        const auto view = viewport.Draw(*renderer, *world, displayTexture,
                                        useSceneCamera ? &camera : nullptr, mode, environment, useHistory,
                                        studio ? &lastViewportDrawCalls : nullptr, !studio || viewportTools.realtime, cameraCut);
        if (!view) { return false; }
        previousViewportCamera = useSceneCamera ? selectedCamera : NullSceneEntity;
        hadViewportHistory = useHistory;
        if (rotation)
        {
            *rotation = view->GetWorldToViewRotation();
            viewportTools.SetView(view->GetViewMatrix(), view->GetForwardDepthProjectionMatrix(), viewportImageMin, viewportImageSize);
        }
        return true;
    }

    bool MikuEditor::Impl::ApplyPendingCameraFrame(uint32 width, uint32 height)
    {
        if (!cameraFramePending) { return true; }
        if (!viewport.camera.FrameBounds(boundsMin, boundsMax, width, height)) { return false; }
        cameraFramePending = false;
        return true;
    }

    void MikuEditor::Impl::FrameCamera(FrameTarget target)
    {
        if (target == FrameTarget::Selection && !world->GetEntityRegistry().IsValid(scenePanels->GetSelectedEntity())) { return; }
        UpdateFrameBounds(target);
        if (scenePanels)
        {
            SceneCameraPose pose;
            if (world->GetEntityRegistry().TryGetCameraPose(scenePanels->GetViewportCamera(), pose))
            { viewport.camera.Adopt(pose, (boundsMin + boundsMax) * .5f); }
            scenePanels->SetViewportCamera(NullSceneEntity);
        }
    }

    void MikuEditor::Impl::UpdateFrameBounds(FrameTarget target)
    {
        const EntityRegistry& registry = world->GetEntityRegistry();
        cameraFramePending = true;
        const std::vector<SceneEntity>* selection = scenePanels ? &scenePanels->GetSelection() : nullptr;
        glm::vec3 minimum((std::numeric_limits<float>::max)()), maximum(-minimum);
        bool found = false;
        for (const SceneEntity entity : registry.GetEntities())
        {
            if (!registry.IsLevelVisible(registry.GetLevelId(entity))) { continue; }
            if (target == FrameTarget::Selection)
            {
                SceneEntity parent = entity;
                while (selection && parent != NullSceneEntity && std::find(selection->begin(), selection->end(), parent) == selection->end())
                {
                    parent = registry.GetParent(parent);
                }
                if (!selection || parent == NullSceneEntity) { continue; }
            }
            if (target == FrameTarget::Scene && !registry.TryGet<VisibilityComponent>(entity)->visible) { continue; }
            const MeshComponent* mesh = registry.GetMesh(entity);
            if (target == FrameTarget::Scene && mesh && (mesh->isSky || mesh->shadowOnly || !mesh->includeInSceneBounds)) { continue; }
            glm::vec3 low, high;
            const glm::mat4 matrix = registry.GetWorldTransform(entity);
            if (!world->GetEntityMeshBounds(entity, low, high))
            {
                if (target == FrameTarget::Selection)
                { minimum=glm::min(minimum,glm::vec3(matrix[3])); maximum=glm::max(maximum,glm::vec3(matrix[3])); found=true; }
                continue;
            }
            for (int corner = 0; corner < 8; ++corner)
            {
                const glm::vec4 local(corner & 1 ? high.x : low.x, corner & 2 ? high.y : low.y, corner & 4 ? high.z : low.z, 1);
                const glm::vec3 position(matrix * local);
                minimum = (glm::min)(minimum, position);
                maximum = (glm::max)(maximum, position);
            }
            found = true;
        }
        if (found && glm::length(maximum - minimum) < 0.001f) { minimum -= 0.05f; maximum += 0.05f; }
        boundsMin = found ? minimum : glm::vec3(-0.5f);
        boundsMax = found ? maximum : glm::vec3(0.5f);
    }
}
