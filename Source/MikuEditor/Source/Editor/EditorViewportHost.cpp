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
#include "Framework/UI/EditorIcons.h"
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
    bool MikuEditor::Impl::GetSelectionScreenBounds(float& left, float& top, float& right, float& bottom) const
    {
        if (!world || !scenePanels) { return false; }
        ImVec2 low{FLT_MAX, FLT_MAX}, high{-FLT_MAX, -FLT_MAX};
        const auto& registry = world->GetEntityRegistry();
        for (SceneEntity entity : scenePanels->GetSelectedHierarchy(registry))
        {
            if (!registry.IsVisible(entity)) { continue; }
            ImVec2 a, b;
            if (!viewportTools.Bounds(*world, entity, a, b)) { continue; }
            low = {std::min(low.x, a.x), std::min(low.y, a.y)};
            high = {std::max(high.x, b.x), std::max(high.y, b.y)};
        }
        if (low.x > high.x) { return false; }
        left = low.x;
        top = low.y;
        right = high.x;
        bottom = high.y;
        return true;
    }

    bool MikuEditor::Impl::EnsureDisplaySize(uint32 width, uint32 height)
    {
        return renderer->ResizeSceneTarget(displayTexture, width, height, "EditorDisplay") ||
               Log::Error("Cannot allocate the viewport texture");
    }

    bool MikuEditor::Impl::DrawCameraPreview(SceneEntity entity, const SceneCameraPose& pose,
                                             ImVec2 min, ImVec2 max, ImVec2 scale)
    {
        const float font = ImGui::GetFontSize();
        const float bar = ImGui::GetFrameHeight();
        const ImVec2 image{min.x, min.y + bar};
        const auto width = static_cast<uint32>(std::lround((max.x - image.x) * scale.x));
        const auto height = static_cast<uint32>(std::lround((max.y - image.y) * scale.y));
        if ((!cameraPreviewTexture.IsValid() || !ImGui::IsMouseDown(ImGuiMouseButton_Left)) &&
            !renderer->ResizeSceneTarget(cameraPreviewTexture, width, height, "SelectedCameraPreview")) { return false; }

        // Use the main view's synchronized scene, but never its input, selection, streaming viewpoint or temporal state.
        if (!cameraPreview.Draw(*renderer, *world, cameraPreviewTexture, &pose, SceneViewMode::Lit,
                                SceneViewEnvironment::None, true, nullptr, true, previousPreviewCamera != entity))
        { return false; }
        const auto texture = presentation->GetImages()->GetSceneImage(cameraPreviewTexture);
        if (texture.GetTexID() == ImTextureID_Invalid) { return Log::Error("Cannot sample the selected camera preview"); }
        const auto* label = world->GetEntityRegistry().TryGet<NameComponent>(entity);
        const char* name = label && !label->name.empty() ? label->name.c_str() : "Camera";
        auto& draw = *ImGui::GetWindowDrawList();
        const float radius = ImGui::GetStyle().FrameRounding;
        draw.AddRectFilled({min.x - 2, min.y - 1}, {max.x + 2, max.y + 3}, IM_COL32(0, 0, 0, 100), radius);
        draw.AddRectFilled(min, {max.x, image.y}, ImGui::GetColorU32(ImGuiCol_TitleBgActive), radius, ImDrawFlags_RoundCornersTop);
        draw.AddImageRounded(texture, image, max, {0, 0}, {1, 1}, IM_COL32_WHITE, radius, ImDrawFlags_RoundCornersBottom);
        draw.AddRect(min, max, ImGui::GetColorU32(ImGuiCol_Border), radius);
        EditorIcons::Draw(draw, EditorIcons::Icon::Camera, {min.x + font, min.y + bar * .5f}, font,
                          ImGui::GetColorU32(ImGuiCol_PlotLines));
        const float right = max.x - font * .5f;
        ImGui::RenderTextEllipsis(&draw, {min.x + font * 1.85f, min.y + (bar - font) * .5f}, {right, image.y},
                                  right, name, nullptr, nullptr);
        return true;
    }

    bool MikuEditor::Impl::DrawViewport()
    {
        lastViewportDrawCalls = 0;
        bool success = true;
        ViewportTools::BeginFrame();
        viewportEditing = false;
        bool hasImage = false;
        SceneEntity previewed = NullSceneEntity;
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
                const float font = ImGui::GetFontSize();
                const auto selected = scenePanels->GetSelectedEntity();
                SceneCameraPose previewPose{};
                const bool preview = !viewportTools.gameView && selected != scenePanels->GetViewportCamera() &&
                    size.x >= font * 22.f && size.y >= font * 11.f &&
                    world->GetEntityRegistry().TryGetCameraPose(selected, previewPose);
                // Match the main viewport's aspect ratio, including while dragging a dock splitter.
                const float fraction = std::clamp(font * 9.f / size.x, .25f, .35f);
                const float inset = std::round(font * .75f);
                const ImVec2 previewMax{imageMax.x - inset, imageMax.y - inset};
                const ImVec2 previewMin{previewMax.x - std::round(size.x * fraction),
                                        previewMax.y - std::round(size.y * fraction) - ImGui::GetFrameHeight()};
                const bool overPreview = preview && ImGui::IsMouseHoveringRect(previewMin, previewMax);
                const bool hovered = ImGui::IsItemHovered() && !overPreview;
                viewportImageMin = imageMin;
                viewportImageSize = size;
                std::string droppedModel, droppedSurface;
                if (!overPreview)
                {
                    droppedModel = AcceptMeshDrop();
                    droppedSurface = AcceptAssetDrop(MaterialAssetPayloadType);
                    if (droppedSurface.empty()) { droppedSurface = AcceptShaderDrop(); }
                }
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
                    if (!droppedSurface.empty() && viewportTools.ApplyShaderDrop(*document, *world, ImGui::GetMousePos(), droppedSurface, sceneFileStatus))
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
                        const float axisInset = font * 2.4f;
                        DrawViewportAxes({imageMax.x - axisInset, imageMin.y + axisInset}, rotation);
                    }
                    if (preview && selected == scenePanels->GetSelectedEntity())
                    {
                        success = DrawCameraPreview(selected, previewPose, previewMin, previewMax, scale);
                        previewed = selected;
                    }
                }
            }
        }
        previousPreviewCamera = previewed;
        if (previewed == NullSceneEntity) { cameraPreviewTexture.Reset(); }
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
        std::vector<PrimitiveId> selectedPrimitives;
        std::optional<PrimitiveSectionSelection> selectedSection;
        if (studio && !viewportTools.gameView && scenePanels)
        {
            selectedSection = scenePanels->GetOutlineSection(registry);
            if (!selectedSection)
            {
                for (SceneEntity entity : scenePanels->GetOutlineMeshes(*world))
                {
                    selectedPrimitives.push_back(entt::to_integral(entity));
                }
            }
        }
        const auto view = viewport.Draw(*renderer, *world, displayTexture,
                                        useSceneCamera ? &camera : nullptr, mode, environment, useHistory,
                                        studio ? &lastViewportDrawCalls : nullptr, !studio || viewportTools.realtime, cameraCut,
                                        selectedPrimitives, selectedSection);
        if (!view) { return false; }
        if (videoCapture && !capturedFrames)
        {
            // A 4K file alone does not establish the input resolution of temporal AA.
            MIKU_CORE_INFO("Video capture: scene RT {}x{}, display {}x{}",
                           view->renderWidth, view->renderHeight, view->displayWidth, view->displayHeight);
        }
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
        if (target == FrameTarget::Selection)
        {
            if (!scenePanels) { return; }
            const auto& selection = scenePanels->GetSelection();
            if (std::none_of(selection.begin(), selection.end(), [this](SceneEntity entity) {
                return world->GetEntityRegistry().IsVisible(entity);
            })) { return; }
        }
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
        const auto selected = target == FrameTarget::Selection && scenePanels ?
            scenePanels->GetSelectedHierarchy(registry) : std::vector<SceneEntity>{};
        glm::vec3 minimum((std::numeric_limits<float>::max)()), maximum(-minimum);
        bool found = false;
        for (const auto entity : target == FrameTarget::Selection ? selected : registry.GetEntities())
        {
            if (!registry.IsVisible(entity)) { continue; }
            const MeshComponent* mesh = registry.GetMesh(entity);
            if (target == FrameTarget::Scene && mesh && (mesh->isSky || mesh->shadowOnly || !mesh->includeInSceneBounds)) { continue; }
            glm::vec3 low, high;
            if (!world->GetEntityMeshBounds(entity, low, high)) { continue; }
            const glm::mat4 matrix = registry.GetWorldTransform(entity);
            for (int corner = 0; corner < 8; ++corner)
            {
                const glm::vec4 local(corner & 1 ? high.x : low.x, corner & 2 ? high.y : low.y, corner & 4 ? high.z : low.z, 1);
                const glm::vec3 position(matrix * local);
                minimum = (glm::min)(minimum, position);
                maximum = (glm::max)(maximum, position);
            }
            found = true;
        }
        // An empty root or distant light pivot must not enlarge a visible model's frame.
        if (!found)
        {
            for (const auto entity : selected)
            {
                if (!registry.IsVisible(entity)) { continue; }
                const glm::vec3 position(registry.GetWorldTransform(entity)[3]);
                minimum = glm::min(minimum, position);
                maximum = glm::max(maximum, position);
                found = true;
            }
        }
        if (found && glm::length(maximum - minimum) < 0.001f) { minimum -= 0.05f; maximum += 0.05f; }
        boundsMin = found ? minimum : glm::vec3(-0.5f);
        boundsMax = found ? maximum : glm::vec3(0.5f);
    }
}
