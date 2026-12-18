#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "ViewportTools.h"
#include "Framework/Viewport/EditorCamera.h"
#include "Framework/UI/AssetDragDrop.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Editor/Scene/ScenePanels.h"
#include "Editor/Scene/ScenePanelWidgets.h"
#include "Framework/UI/EditorIcons.h"
#include "Engine/World/World.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "ImGuizmo.h"
#include <imgui_internal.h>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <cmath>
#include <limits>

namespace MIKU
{
    void DrawViewportAxes(ImVec2 center, const glm::mat3& rotation)
    {
        const float font = ImGui::GetFontSize(), arm = font * 1.28f, radius = font * 0.47f;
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

    void ViewportTools::BeginFrame()
    {
        ImGuizmo::BeginFrame();
    }

    void ViewportTools::CancelInteraction()
    {
        mouseCaptured = false;
        CancelEditing();
    }

    void ViewportTools::CancelEditing()
    {
        if (dragging) { ImGuizmo::Enable(false); }
        dragging = false;
        movingPivot = false;
        selectionMode = SelectionMode::None;
        targets.clear();
    }

    void ViewportTools::ResetForScene()
    {
        CancelInteraction();
        pivotSelection.clear();
        pivotOffset = {};
        pivotVisible = false;
        bookmarks = {};
    }

    bool ViewportTools::CanDragPivot() const
    {
        const ImGuiIO& io = ImGui::GetIO();
        if (gameView || !pivotVisible || tool == TransformTool::Select || io.KeyAlt || io.KeyCtrl ||
            !ImGui::IsMouseClicked(ImGuiMouseButton_Middle)) { return false; }
        const float dx = io.MousePos.x - pivotScreen.x, dy = io.MousePos.y - pivotScreen.y;
        const float radius = ImGui::GetFontSize() * .6f;
        return dx * dx + dy * dy <= radius * radius;
    }

    ViewportTools::PointerInput ViewportTools::RoutePointer(bool hovered, bool blocked, bool perspective)
    {
        const ImGuiIO& io = ImGui::GetIO();
        if (blocked || io.AppFocusLost || io.WantTextInput || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            CancelInteraction();
            return {};
        }
        const bool down = io.MouseDown[ImGuiMouseButton_Left] || io.MouseDown[ImGuiMouseButton_Right] ||
                          io.MouseDown[ImGuiMouseButton_Middle];
        if (!down)
        {
            mouseCaptured = false;
            return {hovered, hovered};
        }
        // Claim a drag on the first press only, even if another button joins it later.
        if (io.MouseDownDuration[ImGuiMouseButton_Left] <= 0.f &&
            io.MouseDownDuration[ImGuiMouseButton_Right] <= 0.f &&
            io.MouseDownDuration[ImGuiMouseButton_Middle] <= 0.f)
        {
            mouseCaptured = hovered;
            if (mouseCaptured) { ImGui::SetWindowFocus(); }
        }
        if (!mouseCaptured) { return {}; }
        const bool navigating = WantsNavigation(perspective);
        return {navigating, hovered && !navigating};
    }

    bool ViewportTools::WantsNavigation(bool perspective) const
    {
        if (dragging || movingPivot || CanDragPivot()) { return false; }
        if (selectionMode == SelectionMode::Subtract ||
            (allowMarquee && selectionMode != SelectionMode::None && !ImGui::IsMouseDown(ImGuiMouseButton_Right)))
        {
            return false;
        }
        return EditorCamera::WantsNavigation(perspective);
    }

    void ViewportTools::SetView(const glm::mat4& worldToView, const glm::mat4& viewToClip, ImVec2 min, ImVec2 size)
    {
        view = worldToView;
        projection = viewToClip;
        clip = projection * view;
        inverseClip = glm::inverse(clip);
        orthographic = projection[3][3] == 1.0f;
        imageMin = min;
        imageSize = size;
    }

    bool ViewportTools::Ray(ImVec2 p, glm::vec3& origin, glm::vec3& direction, float& distance) const
    {
        if (imageSize.x <= 0 || imageSize.y <= 0)
        {
            return false;
        }
        const float x = 2.0f * (p.x - imageMin.x) / imageSize.x - 1.0f;
        const float y = 1.0f - 2.0f * (p.y - imageMin.y) / imageSize.y;
        if (std::abs(x) > 1.0f || std::abs(y) > 1.0f)
        {
            return false;
        }
        const glm::vec4 a = inverseClip * glm::vec4(x, y, 0, 1), b = inverseClip * glm::vec4(x, y, 1, 1);
        // With an infinite far plane, unprojecting depth 1 gives a direction (w = 0).
        const bool infiniteFar = !orthographic && projection[2][2] == projection[2][3];
        if (std::abs(a.w) < 1e-8f || (!infiniteFar && std::abs(b.w) < 1e-8f))
        {
            return false;
        }
        origin = glm::vec3(a) / a.w;
        const glm::vec3 delta = infiniteFar ? glm::vec3(b) : glm::vec3(b) / b.w - origin;
        const float length = glm::length(delta);
        if (!(length > 0.0f) || !std::isfinite(length))
        {
            return false;
        }
        direction = delta / length;
        distance = infiniteFar ? (std::numeric_limits<float>::max)() : length;
        return true;
    }

    bool ViewportTools::HitMesh(const World& world, ImVec2 point, WorldRayHit& hit) const
    {
        glm::vec3 origin, direction;
        float distance;
        return Ray(point, origin, direction, distance) && world.RaycastMeshes(origin, direction, distance, hit);
    }

    SceneEntity ViewportTools::PickMesh(const World& world, ImVec2 point) const
    {
        WorldRayHit hit;
        return HitMesh(world, point, hit) ? hit.entity : NullSceneEntity;
    }

    bool ViewportTools::ApplyShaderDrop(EditorSceneDocument& document, const World& world, ImVec2 point,
                                        const std::string& asset, std::string& status) const
    {
        WorldRayHit hit;
        if (!HitMesh(world, point, hit))
        {
            status = "Drop a material or shader on a visible mesh.";
            return false;
        }
        bool changed = false;
        const auto file = std::filesystem::u8path(asset);
        const bool assigned = IsValidMaterialAssetKey(asset)
            ? document.AssignSlotMaterial(file, {hit.entity}, hit.slotName, &changed)
            : document.AssignSlotShader(file, {hit.entity}, hit.slotName, &changed);
        if (!assigned)
        {
            status = document.GetLastError();
            return false;
        }
        status = (changed ? "Assigned " : "Already assigned ") + asset + " to " +
                 world.GetEntityRegistry().TryGet<NameComponent>(hit.entity)->name + " / " + hit.slotName;
        return changed;
    }

    glm::vec3 ViewportTools::Placement(const World& world, ImVec2 point, glm::vec3 focus) const
    {
        glm::vec3 origin, direction;
        float rayLength;
        if (!Ray(point, origin, direction, rayLength))
        {
            return focus;
        }
        WorldRayHit hit;
        if (world.RaycastMeshes(origin, direction, rayLength, hit))
        {
            return hit.position;
        }
        const float ground = std::abs(direction.y) > 1e-5f ? -origin.y / direction.y : -1.0f;
        const float distance =
            ground >= 0 && ground <= rayLength ? ground : glm::clamp(glm::dot(focus - origin, direction), 0.0f, rayLength);
        return origin + direction * distance;
    }

    bool ViewportTools::Project(glm::vec3 point, ImVec2& screen) const
    {
        return ProjectViewportPoint(clip, point, imageMin, imageSize, screen);
    }

    void ViewportTools::DrawLightAim(const EntityRegistry& registry, SceneEntity entity, ImDrawList& draw) const
    {
        glm::quat orientation;
        if (!registry.IsVisible(entity) || !registry.TryGetLightAimRotation(entity, orientation)) { return; }
        const glm::vec3 position(registry.GetWorldTransform(entity)[3]);
        ImVec2 origin, tip;
        if (!Project(position, origin)) { return; }
        const float projectionScale = std::abs(projection[1][1]) * imageSize.y;
        if (projectionScale < 1e-5f) { return; }
        const float clipW = (clip * glm::vec4(position, 1)).w;
        const float length = 2.f * clipW * ImGui::GetFontSize() * 4.5f / projectionScale;
        if (!Project(position + orientation * glm::vec3(0, 0, length), tip)) { return; }
        constexpr ImU32 color = IM_COL32(255, 205, 105, 255);
        const glm::vec2 delta(tip.x - origin.x, tip.y - origin.y);
        const float pixels = glm::length(delta);
        if (pixels < 2.f) { draw.AddCircle(origin, 3.f, color, 12, 1.8f); return; }
        const glm::vec2 along = delta / pixels;
        const float head = std::min(pixels * 0.65f, ImGui::GetFontSize() * 0.55f);
        const glm::vec2 base = glm::vec2(tip.x, tip.y) - head * along;
        const glm::vec2 side = glm::vec2(-along.y, along.x) * (head * 0.5f);
        draw.AddLine(origin, {base.x, base.y}, color, 2.f);
        draw.AddTriangleFilled(tip, {base.x + side.x, base.y + side.y}, {base.x - side.x, base.y - side.y}, color);
    }

    bool ViewportTools::Bounds(const World& world, SceneEntity entity, ImVec2& low, ImVec2& high, ImDrawList* draw) const
    {
        const EntityRegistry& registry = world.GetEntityRegistry();
        if (!registry.IsValid(entity))
        {
            return false;
        }
        const glm::mat4 model = registry.GetWorldTransform(entity);
        glm::vec3 minimum, maximum;
        constexpr ImU32 outline = IM_COL32(255, 194, 89, 230);
        const auto* volume = registry.TryGet<PostProcessVolumeComponent>(entity);
        if (volume && !volume->unbound)
        {
            maximum = volume->halfExtent;
            minimum = -maximum;
        }
        else if (!world.GetEntityMeshBounds(entity, minimum, maximum))
        {
            ImVec2 at;
            if (!Project(glm::vec3(model[3]), at))
            {
                return false;
            }
            low = {at.x - 5, at.y - 5};
            high = {at.x + 5, at.y + 5};
            if (draw)
            {
                draw->AddCircle(at, 6, outline, 12, 1.6f);
            }
            return true;
        }
        low = {FLT_MAX, FLT_MAX};
        high = {-FLT_MAX, -FLT_MAX};
        glm::vec4 corners[8];
        for (int i = 0; i < 8; ++i)
        {
            corners[i] =
                clip * model *
                glm::vec4(i & 1 ? maximum.x : minimum.x, i & 2 ? maximum.y : minimum.y, i & 4 ? maximum.z : minimum.z, 1);
        }
        for (int i = 0; i < 8; ++i)
        {
            for (int bit : {1, 2, 4})
            {
                if (i & bit)
                {
                    continue;
                }
                glm::vec4 a = corners[i], b = corners[i | bit];
                if (a.z < 0 && b.z < 0)
                {
                    continue;
                }
                if (a.z < 0)
                {
                    a = glm::mix(a, b, -a.z / (b.z - a.z));
                }
                if (b.z < 0)
                {
                    b = glm::mix(b, a, -b.z / (a.z - b.z));
                }
                if (a.w <= 0 || b.w <= 0 || (a.z > a.w && b.z > b.w))
                {
                    continue;
                }
                const auto screen = [&](glm::vec4 c)
                {
                    return ImVec2(imageMin.x + (0.5f + 0.5f * c.x / c.w) * imageSize.x,
                                  imageMin.y + (0.5f - 0.5f * c.y / c.w) * imageSize.y);
                };
                const ImVec2 p = screen(a), q = screen(b);
                low = {std::min({low.x, p.x, q.x}), std::min({low.y, p.y, q.y})};
                high = {std::max({high.x, p.x, q.x}), std::max({high.y, p.y, q.y})};
                if (draw)
                {
                    draw->AddLine(p, q, outline, 1.3f);
                }
            }
        }
        return low.x <= high.x;
    }

    bool ViewportTools::SnapVertex(const World& world, const std::vector<SceneEntity>& excluded, glm::vec3& point) const
    {
        if (!ImGui::IsKeyDown(ImGuiKey_V)) { return false; }
        glm::vec3 origin, direction;
        float distance;
        return Ray(ImGui::GetMousePos(), origin, direction, distance) &&
               world.FindNearestVertex(origin, direction, distance, excluded, point);
    }

    bool ViewportTools::Gizmo(World& world, const std::vector<SceneEntity>& selection, bool hovered)
    {
        EntityRegistry& registry = world.GetEntityRegistry();
        if (selection != pivotSelection)
        {
            if (dragging) { ImGuizmo::Enable(false); }
            dragging = movingPivot = false;
            pivotSelection = selection;
            pivotOffset = {};
        }
        pivotVisible = false;
        if (selection.empty() || tool == TransformTool::Select) { return false; }
        if (!dragging)
        {
            targets.clear();
            glm::vec3 pivot(0);
            for (SceneEntity entity : selection)
            {
                const TransformComponent* t = registry.TryGet<TransformComponent>(entity);
                if (!t || !registry.IsVisible(entity))
                {
                    continue;
                }
                bool nested = false;
                for (SceneEntity p = registry.GetParent(entity); p != NullSceneEntity; p = registry.GetParent(p))
                {
                    if (std::find(selection.begin(), selection.end(), p) != selection.end())
                    {
                        nested = true;
                        break;
                    }
                }
                if (nested)
                {
                    continue;
                }
                const SceneEntity parent = registry.GetParent(entity);
                const glm::mat4 matrix = registry.GetWorldTransform(entity);
                const glm::mat4 parentMatrix = parent == NullSceneEntity ? glm::mat4(1) : registry.GetWorldTransform(parent);
                if (std::abs(glm::determinant(parentMatrix)) < 1e-10f)
                {
                    continue;
                }
                targets.push_back({entity, matrix, glm::inverse(parentMatrix), *t,
                                   parent == NullSceneEntity ? glm::quat(1, 0, 0, 0) : registry.GetWorldRotation(parent)});
                glm::vec3 low, high;
                pivot += world.GetEntityMeshBounds(entity, low, high)
                             ? glm::vec3(matrix * glm::vec4((low + high) * 0.5f, 1))
                             : glm::vec3(matrix[3]);
            }
            if (targets.empty())
            {
                return false;
            }
            pivot /= float(targets.size());
            pivotVisible = Project(pivot + pivotOffset, pivotScreen);
            if (!ImGui::IsMouseDown(ImGuiMouseButton_Middle)) { movingPivot = false; }
            else if (hovered && CanDragPivot()) { movingPivot = true; }
            if (movingPivot)
            {
                glm::vec3 vertex;
                if (SnapVertex(world, {}, vertex)) { pivotOffset = vertex - pivot; }
                else if (pivotVisible && ImGui::IsMouseDragging(ImGuiMouseButton_Middle))
                {
                    // Keep pivot motion on its current screen plane, including in orthographic views.
                    const ImVec2 delta = ImGui::GetIO().MouseDelta;
                    glm::vec4 projected = clip * glm::vec4(pivot + pivotOffset, 1.f);
                    projected.x += 2.f * delta.x / imageSize.x * projected.w;
                    projected.y -= 2.f * delta.y / imageSize.y * projected.w;
                    const glm::vec4 point = inverseClip * projected;
                    if (std::abs(point.w) > 1.e-8f) { pivotOffset = glm::vec3(point) / point.w - pivot; }
                }
            }
            initialPivotOffset = pivotOffset;
            gizmoStart = glm::translate(glm::mat4(1), pivot + pivotOffset);
            if (local)
            {
                const SceneEntity active = targets.back().entity;
                glm::quat orientation;
                if (!registry.TryGetLightAimRotation(active, orientation)) { orientation = registry.GetWorldRotation(active); }
                gizmoStart *= glm::mat4_cast(orientation);
            }
            gizmoMatrix = gizmoStart;
        }
        ImGuizmo::SetDrawlist(ImGui::GetWindowDrawList());
        ImGuizmo::SetRect(imageMin.x, imageMin.y, imageSize.x, imageSize.y);
        ImGuizmo::SetOrthographic(orthographic);
        ImGuizmo::Enable((hovered && !movingPivot) || dragging);
        const ImGuizmo::OPERATION op = tool == TransformTool::Move     ? ImGuizmo::TRANSLATE
                                       : tool == TransformTool::Rotate ? ImGuizmo::ROTATE
                                                                       : ImGuizmo::SCALE;
        const glm::vec3 steps(tool == TransformTool::Move     ? moveStep
                              : tool == TransformTool::Rotate ? rotateStep
                                                              : scaleStep);
        // Keep each handle on the positive axis, even when perspective makes its negative half look longer.
        ImGuizmo::AllowAxisFlip(false);
        const bool changed = ImGuizmo::Manipulate(glm::value_ptr(view), glm::value_ptr(projection), op,
                                                  local ? ImGuizmo::LOCAL : ImGuizmo::WORLD, glm::value_ptr(gizmoMatrix),
                                                  nullptr, snap ? glm::value_ptr(steps) : nullptr);
        dragging = ImGuizmo::IsUsing();
        if (!changed)
        {
            return false;
        }
        glm::vec3 vertex;
        if (tool == TransformTool::Move && SnapVertex(world, selection, vertex))
        {
            gizmoMatrix[3] = glm::vec4(vertex, 1.f);
        }
        const glm::mat4 delta = gizmoMatrix * glm::inverse(gizmoStart);
        pivotOffset = glm::mat3(delta) * initialPivotOffset;
        bool edited = false;
        for (const Target& target : targets)
        {
            TransformComponent* transform = registry.TryGet<TransformComponent>(target.entity);
            if (!transform)
            {
                continue;
            }
            TransformComponent next = target.initialLocal;
            next.position = glm::vec3(target.inverseParent * delta * target.initialWorld[3]);
            if (tool == TransformTool::Rotate)
            {
                const glm::quat rotation = glm::normalize(glm::quat_cast(glm::mat3(delta)));
                const glm::quat initial = glm::quat(glm::radians(target.initialLocal.rotationDegrees));
                next.rotationDegrees = glm::degrees(
                    glm::eulerAngles(glm::inverse(target.parentRotation) * rotation * target.parentRotation * initial));
            }
            else if (tool == TransformTool::Scale)
            {
                for (int axis = 0; axis < 3; ++axis)
                {
                    const glm::vec3 basis(target.initialWorld[axis]);
                    const float length = glm::length(basis);
                    if (length > 1e-7f)
                    {
                        next.scale[axis] *= glm::length(glm::mat3(delta) * basis) / length;
                    }
                }
            }
            if (next.position != transform->position || next.rotationDegrees != transform->rotationDegrees ||
                next.scale != transform->scale)
            {
                *transform = next;
                edited = true;
            }
        }
        return edited;
    }

    bool ViewportTools::Interact(World& world, ScenePanels& panels, bool hovered)
    {
        if (gameView)
        {
            CancelEditing();
            pivotVisible = false;
            return false;
        }
        ImDrawList* draw = ImGui::GetWindowDrawList();
        draw->PushClipRect(imageMin, {imageMin.x + imageSize.x, imageMin.y + imageSize.y}, true);
        const EntityRegistry& entities = world.GetEntityRegistry();
        SceneEntity hoveredIcon = NullSceneEntity;
        float iconDepth = std::numeric_limits<float>::max();
        const ImVec2 mouse = ImGui::GetMousePos();
        const float iconSize = ImGui::GetFontSize();
        for (SceneEntity entity : entities.GetEntities())
        {
            if (entities.GetMesh(entity) || !entities.IsVisible(entity))
            {
                continue;
            }
            const glm::vec3 position(entities.GetWorldTransform(entity)[3]);
            ImVec2 at;
            if (!Project(position, at))
            {
                continue;
            }
            const auto icon = ScenePanelWidgets::GetEntityType(entities, entity).icon;
            EditorIcons::Draw(*draw, icon, at, iconSize, IM_COL32(178, 201, 223, 215));
            const float depth = -(view * glm::vec4(position, 1)).z;
            if (depth < iconDepth && std::abs(at.x - mouse.x) <= iconSize * 0.55f &&
                std::abs(at.y - mouse.y) <= iconSize * 0.55f)
            {
                hoveredIcon = entity;
                iconDepth = depth;
            }
        }
        for (SceneEntity entity : panels.GetSelection())
        {
            if (!entities.IsVisible(entity)) { continue; }
            const auto* volume = entities.TryGet<PostProcessVolumeComponent>(entity);
            if (!entities.GetMesh(entity) || (volume && !volume->unbound))
            {
                ImVec2 low, high;
                Bounds(world, entity, low, high, draw);
            }
            DrawLightAim(entities, entity, *draw);
        }
        const ImGuiPayload* payload = ImGui::GetDragDropPayload();
        if (payload && (payload->IsDataType(ShaderAssetPayloadType) || payload->IsDataType(MaterialAssetPayloadType)) &&
            ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem))
        {
            WorldRayHit hit;
            if (HitMesh(world, mouse, hit))
            {
                ImVec2 low, high;
                Bounds(world, hit.entity, low, high, draw);
                ImGui::SetTooltip("%s / %s", entities.TryGet<NameComponent>(hit.entity)->name.c_str(), hit.slotName.c_str());
            }
        }
        const ImGuiIO& io = ImGui::GetIO();
        const bool gizmoInput = hovered && !io.KeyAlt && !io.KeyCtrl && !io.KeyShift &&
                                !ImGui::IsMouseDown(ImGuiMouseButton_Right) && selectionMode == SelectionMode::None;
        const bool changed = Gizmo(world, panels.GetSelection(), gizmoInput);
        UpdateSelection(world, panels, hoveredIcon, hovered);
        draw->PopClipRect();
        return changed;
    }

    void ViewportTools::UpdateSelection(const World& world, ScenePanels& panels, SceneEntity hoveredIcon, bool hovered)
    {
        const ImGuiIO& io = ImGui::GetIO();
        if (dragging || movingPivot || io.WantTextInput || ImGui::IsMouseDown(ImGuiMouseButton_Middle))
        {
            selectionMode = SelectionMode::None;
            return;
        }
        const bool left = ImGui::IsMouseDown(ImGuiMouseButton_Left);
        const bool right = ImGui::IsMouseDown(ImGuiMouseButton_Right);
        if (left && right)
        {
            selectionMode = SelectionMode::None;
            return;
        }
        if (hovered && selectionMode == SelectionMode::None)
        {
            const bool box = orthographic || (io.KeyCtrl && io.KeyAlt);
            if (box && io.KeyCtrl && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
            {
                selectionMode = SelectionMode::Subtract;
            }
            else if ((!io.KeyAlt || io.KeyCtrl) && ImGui::IsMouseClicked(ImGuiMouseButton_Left) &&
                     (io.KeyShift || io.KeyCtrl || !pivotVisible || !ImGuizmo::IsOver()))
            {
                selectionMode = io.KeyShift ? SelectionMode::Add :
                                io.KeyCtrl && !io.KeyAlt ? SelectionMode::Toggle : SelectionMode::Replace;
            }
            press = io.MousePos;
            allowMarquee = box || io.KeyShift;
        }
        if (selectionMode == SelectionMode::None) { return; }

        const ImGuiMouseButton button = selectionMode == SelectionMode::Subtract ? ImGuiMouseButton_Right : ImGuiMouseButton_Left;
        const bool marquee = ImGui::IsMouseDragPastThreshold(button);
        if ((marquee && !allowMarquee) || (!ImGui::IsMouseDown(button) && !ImGui::IsMouseReleased(button)))
        {
            // A plain perspective left drag belongs to the camera, including when the pointer returns to the press point.
            selectionMode = SelectionMode::None;
            return;
        }
        const ImVec2 end = io.MousePos;
        const ImVec2 lo{std::min(press.x, end.x), std::min(press.y, end.y)},
                     hi{std::max(press.x, end.x), std::max(press.y, end.y)};
        if (marquee)
        {
            ImDrawList* draw = ImGui::GetWindowDrawList();
            draw->AddRectFilled(lo, hi, IM_COL32(115, 181, 247, 36));
            draw->AddRect(lo, hi, IM_COL32(115, 181, 247, 225));
        }
        if (!ImGui::IsMouseReleased(button)) { return; }
        const SelectionMode mode = selectionMode;
        selectionMode = SelectionMode::None;
        std::vector<SceneEntity> hits;
        if (marquee)
        {
            const EntityRegistry& registry = world.GetEntityRegistry();
            for (SceneEntity entity : registry.GetEntities())
            {
                ImVec2 low, high;
                if (registry.IsVisible(entity) && Bounds(world, entity, low, high) &&
                    lo.x <= high.x && hi.x >= low.x && lo.y <= high.y && hi.y >= low.y)
                {
                    hits.push_back(entity);
                }
            }
        }
        else if (!hovered) { return; }
        else if (hoveredIcon != NullSceneEntity) { hits.push_back(hoveredIcon); }
        else
        {
            const SceneEntity entity = PickMesh(world, end);
            if (entity != NullSceneEntity) { hits.push_back(entity); }
        }
        if (!marquee && !hits.empty() && mode != SelectionMode::Subtract)
        {
            panels.SelectFromViewport(hits.front(), mode == SelectionMode::Add, mode == SelectionMode::Toggle);
            return;
        }
        if (mode == SelectionMode::Replace) { panels.SetSelection(hits); }
        else
        {
            const auto& selection = panels.GetSelection();
            for (SceneEntity entity : hits)
            {
                if (mode == SelectionMode::Add) { panels.AddToSelection(entity); }
                else if (mode == SelectionMode::Toggle || std::find(selection.begin(), selection.end(), entity) != selection.end())
                {
                    panels.ToggleSelection(entity);
                }
            }
        }
    }
} // namespace MIKU
