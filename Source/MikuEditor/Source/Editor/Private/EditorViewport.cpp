#include "MikuEditorPrivate.h"
#include "Framework/UI/AssetDragDrop.h"
#include "Rendering/Renderer.h"
#include "Engine/Scene/World.h"
#include "Foundation/Log/Log.h"
#include "Foundation/Mathematics/MathUtility.h"
#include "Framework/Presentation/EditorPresentation.h"
#include "Rendering/Renderer/View/SceneView.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Editor/Scene/ScenePanels.h"
#include "Framework/UI/EditorImages.h"
#include "Framework/UI/EditorTheme.h"
#include "Editor/Workspace/EditorWorkspace.h"
#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <limits>

namespace MIKU
{
    std::optional<SceneView> EditorViewport::Draw(Renderer& renderer, const World& world, const RenderTarget& target,
                                                  const SceneCameraPose* sceneCamera, SceneViewMode mode, SceneViewEnvironment environment,
                                                  bool useHistory, uint64* drawCalls) const
    {
        SceneViewDescription desc{};
        desc.cameraPosition = sceneCamera ? sceneCamera->position : camera.position;
        desc.cameraForwardVector = sceneCamera ? sceneCamera->forward : camera.forward;
        desc.cameraUpVector = sceneCamera ? sceneCamera->up : camera.up;
        desc.verticalFOV = sceneCamera ? glm::radians(sceneCamera->verticalFovDegrees) : camera.verticalFOV;
        desc.nearClippingPlane = sceneCamera ? sceneCamera->nearClip : camera.nearClippingPlane;
        desc.farClippingPlane = sceneCamera ? sceneCamera->farClip : camera.farClippingPlane;
        desc.infiniteFarPlane = sceneCamera ? sceneCamera->infiniteFarPlane : camera.infiniteFarPlane;
        desc.projectionOffset = sceneCamera ? sceneCamera->projectionOffset : camera.projectionOffset;
        desc.orthographicHeight = sceneCamera ? 0.f : camera.OrthographicHeight();
        desc.viewMode = mode;
        desc.environment = environment;
        desc.SetRenderTarget(target);
        desc.aspectRatio = float(desc.displayWidth) / desc.displayHeight;
        if (!useHistory) { desc.viewState = nullptr; }
        auto family = world.BuildViewFamily({desc});
        if (!renderer.RenderViewFamily(family, drawCalls)) { return std::nullopt; }
        return family.GetViews().front();
    }

    bool MikuEditor::Impl::EnsureDisplaySize(uint32 width, uint32 height)
    {
        return renderer->ResizeSceneTarget(displayTexture, width, height, "EditorDisplay") ||
               Log::Error("Cannot allocate the viewport texture");
    }

    static void DrawViewportAxes(ImVec2 corner, const glm::mat3& rotation)
    {
        const float font = ImGui::GetFontSize(), arm = font * 1.28f, radius = font * 0.47f;
        const ImVec2 center{corner.x - arm - radius - font * 0.65f, corner.y + arm + radius + font * 0.65f};
        ImDrawList& canvas = *ImGui::GetWindowDrawList();
        canvas.AddCircleFilled(center, arm + radius + 3, IM_COL32(29, 35, 42, 150));
        struct Axis { ImVec2 end; float depth; int index; bool positive; };
        std::array<Axis, 6> axes;
        constexpr ImU32 colors[]{IM_COL32(225, 126, 132, 255), IM_COL32(140, 193, 135, 255), IM_COL32(125, 166, 223, 255)};
        constexpr const char* labels[]{"X", "Y", "Z"};
        for (int i = 0; i < 6; ++i)
        {
            const glm::vec3 direction = (i < 3 ? 1.0f : -1.0f) * rotation[i % 3];
            axes[i] = {{center.x + arm * direction.x, center.y - arm * direction.y}, direction.z, i % 3, i < 3};
        }
        std::sort(axes.begin(), axes.end(), [](const Axis& a, const Axis& b) { return a.depth < b.depth; });
        for (const Axis& axis : axes)
        {
            const ImU32 col = colors[axis.index];
            if (axis.positive)
            {
                canvas.AddLine(center, axis.end, col, font * 0.11f);
                canvas.AddCircleFilled(axis.end, radius, col);
                const float size = font * 0.67f;
                const ImVec2 labelSize = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0, labels[axis.index]);
                canvas.AddText(ImGui::GetFont(), size, {axis.end.x - labelSize.x * 0.5f, axis.end.y - labelSize.y * 0.5f},
                               IM_COL32(26, 33, 40, 255), labels[axis.index]);
            }
            else { canvas.AddCircle(axis.end, radius * 0.43f, (col & 0x00FFFFFFu) | (130u << IM_COL32_A_SHIFT)); }
        }
    }

    bool MikuEditor::Impl::DrawViewport()
    {
        lastViewportDrawCalls = 0;
        bool success = true;
        ViewportTools::BeginFrame();
        viewportEditing = false;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        const bool visible = ImGui::Begin("Viewport", nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::PopStyleVar();
        if (visible)
        {
            const glm::vec3 focus = (boundsMin + boundsMax) * 0.5f;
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
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Right) || ImGui::IsMouseClicked(ImGuiMouseButton_Middle)) { draggingViewport = hovered; }
                const bool dragging = ImGui::IsMouseDown(ImGuiMouseButton_Right) || ImGui::IsMouseDown(ImGuiMouseButton_Middle);
                if (hovered && !ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_F,false))
                { FrameCamera(scenePanels->GetSelection().empty() ? FrameTarget::Scene : FrameTarget::Selection); }
                glm::mat3 rotation{1};
                success = RenderView(hovered && (!dragging || draggingViewport),size.y,true,&rotation);
                if (success)
                {
                    if (viewportTools.Interact(*world,*scenePanels,hovered && !dragging && !ImGui::GetDragDropPayload())) { NotifySceneEdited(); }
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
                    if (!viewportTools.gameView && size.x > font * 8 && size.y > font * 5) { DrawViewportAxes({imageMax.x,imageMin.y},rotation); }
                }
            }
        }
        ImGui::End();
        return success;
    }

    bool MikuEditor::Impl::RenderView(bool acceptCameraInput, float viewportHeight, bool studio, glm::mat3* rotation)
    {
        const uint32 width = displayTexture.GetWidth();
        const uint32 height = displayTexture.GetHeight();
        if (cameraFramePending)
        {
            const ViewportProjection mode = viewport.camera.projection;
            if (!viewport.camera.FrameBounds(boundsMin,boundsMax,width,height)) { return false; }
            viewport.camera.SetProjection(mode);
            cameraFramePending = false;
        }
        SceneCameraPose camera{};
        const EntityRegistry& registry = world->GetEntityRegistry();
        const SceneEntity selectedCamera = scenePanels ? scenePanels->GetViewportCamera() : registry.GetActiveCamera();
        bool useSceneCamera = registry.TryGetCameraPose(selectedCamera,camera);
        const glm::vec3 focus = (boundsMin+boundsMax)*0.5f;
        if (presentation->HasUi() && viewport.camera.NavigateViewport(acceptCameraInput, viewportHeight, useSceneCamera ? &camera : nullptr, focus) &&
            useSceneCamera && scenePanels)
        {
            scenePanels->SetViewportCamera(NullSceneEntity);
            useSceneCamera = false;
        }
        const SceneViewEnvironment environment = !studio ? SceneViewEnvironment::None :
            showGroundGrid && !viewportTools.gameView ? SceneViewEnvironment::StudioWithGrid : SceneViewEnvironment::Studio;
        const SceneViewMode mode = studio ? viewportTools.viewMode : SceneViewMode::Lit;
        const bool useHistory = studio || !presentation->HasUi();
        const auto view = viewport.Draw(*renderer, *world, displayTexture,
                                        useSceneCamera ? &camera : nullptr, mode, environment, useHistory,
                                        studio ? &lastViewportDrawCalls : nullptr);
        if (!view) { return false; }
        if (rotation)
        {
            *rotation = view->GetWorldToViewRotation();
            viewportTools.SetView(view->GetViewMatrix(), view->GetForwardDepthProjectionMatrix(), viewportImageMin, viewportImageSize);
        }
        return true;
    }

    void MikuEditor::Impl::FrameCamera(FrameTarget target)
    {
        if (target == FrameTarget::Selection && !world->GetEntityRegistry().IsValid(scenePanels->GetSelectedEntity())) { return; }
        UpdateFrameBounds(target);
        if (scenePanels) { scenePanels->SetViewportCamera(NullSceneEntity); }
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
