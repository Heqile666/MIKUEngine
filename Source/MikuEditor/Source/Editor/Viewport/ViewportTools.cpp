#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "ViewportTools.h"
#include "Framework/Viewport/EditorCamera.h"
#include "Framework/UI/AssetDragDrop.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Editor/Scene/ScenePanels.h"
#include "Framework/UI/EditorIcons.h"
#include "Engine/Scene/World.h"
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
    void ViewportTools::BeginFrame()
    {
        ImGuizmo::BeginFrame();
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
        if (std::abs(a.w) < 1e-8f || std::abs(b.w) < 1e-8f)
        {
            return false;
        }
        origin = glm::vec3(a) / a.w;
        const glm::vec3 delta = glm::vec3(b) / b.w - origin;
        distance = glm::length(delta);
        if (!(distance > 0.0f) || !std::isfinite(distance))
        {
            return false;
        }
        direction = delta / distance;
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
            status = "Drop the shader on a visible mesh.";
            return false;
        }
        bool changed = false;
        if (!document.AssignSlotShader(std::filesystem::u8path(asset), {hit.entity}, hit.slotName, &changed))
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
        if (!registry.TryGetLightAimRotation(entity, orientation) || !registry.TryGet<VisibilityComponent>(entity)->visible) { return; }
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

    bool ViewportTools::Gizmo(World& world, const std::vector<SceneEntity>& selection, bool hovered)
    {
        EntityRegistry& registry = world.GetEntityRegistry();
        if (selection.empty())
        {
            dragging = false;
            targets.clear();
            return false;
        }
        if (!dragging)
        {
            targets.clear();
            glm::vec3 pivot(0);
            for (SceneEntity entity : selection)
            {
                const TransformComponent* t = registry.TryGet<TransformComponent>(entity);
                if (!t)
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
            gizmoStart = glm::translate(glm::mat4(1), pivot);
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
        ImGuizmo::Enable(hovered || dragging);
        const ImGuizmo::OPERATION op = tool == TransformTool::Move     ? ImGuizmo::TRANSLATE
                                       : tool == TransformTool::Rotate ? ImGuizmo::ROTATE
                                                                       : ImGuizmo::SCALE;
        const glm::vec3 steps(tool == TransformTool::Move     ? moveStep
                              : tool == TransformTool::Rotate ? rotateStep
                                                              : scaleStep);
        const bool changed = ImGuizmo::Manipulate(glm::value_ptr(view), glm::value_ptr(projection), op,
                                                  local ? ImGuizmo::LOCAL : ImGuizmo::WORLD, glm::value_ptr(gizmoMatrix),
                                                  nullptr, snap ? glm::value_ptr(steps) : nullptr);
        dragging = ImGuizmo::IsUsing();
        if (!changed)
        {
            return false;
        }
        const glm::mat4 delta = gizmoMatrix * glm::inverse(gizmoStart);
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
            selecting = false;
            return false;
        }
        if (hovered && !dragging && !ImGui::GetIO().WantTextInput && !ImGui::IsMouseDown(ImGuiMouseButton_Right))
        {
            if (ImGui::IsKeyPressed(ImGuiKey_W, false))
            {
                tool = TransformTool::Move;
            }
            if (ImGui::IsKeyPressed(ImGuiKey_E, false))
            {
                tool = TransformTool::Rotate;
            }
            if (ImGui::IsKeyPressed(ImGuiKey_R, false))
            {
                tool = TransformTool::Scale;
            }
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
            if (entities.GetMesh(entity) || !entities.TryGet<VisibilityComponent>(entity)->visible)
            {
                continue;
            }
            const glm::vec3 position(entities.GetWorldTransform(entity)[3]);
            ImVec2 at;
            if (!Project(position, at))
            {
                continue;
            }
            EditorIcons::Icon icon = EditorIcons::Icon::Transform;
            if (entities.TryGet<CameraComponent>(entity))
            {
                icon = EditorIcons::Icon::Camera;
            }
            else if (entities.TryGet<DirectionalLightComponent>(entity) || entities.TryGet<PointLightComponent>(entity) ||
                     entities.TryGet<SpotLightComponent>(entity))
            {
                icon = EditorIcons::Icon::Light;
            }
            else if (entities.TryGet<PostProcessVolumeComponent>(entity))
            {
                icon = EditorIcons::Icon::Cube;
            }
            else if (entities.TryGet<FolderComponent>(entity))
            {
                icon = EditorIcons::Icon::Folder;
            }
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
            ImVec2 low, high;
            Bounds(world, entity, low, high, draw);
            DrawLightAim(entities, entity, *draw);
        }
        const ImGuiPayload* payload = ImGui::GetDragDropPayload();
        if (payload && payload->IsDataType(ShaderAssetPayloadType) &&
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
        const bool changed = Gizmo(world, panels.GetSelection(), hovered && !selecting);
        const ImGuiIO& io = ImGui::GetIO();
        if (hovered && !dragging && (panels.GetSelection().empty() || !ImGuizmo::IsOver()) &&
            ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        {
            press = io.MousePos;
            selecting = true;
        }
        if (selecting)
        {
            const ImVec2 end = io.MousePos;
            const ImVec2 lo{std::min(press.x, end.x), std::min(press.y, end.y)},
                hi{std::max(press.x, end.x), std::max(press.y, end.y)};
            const bool marquee = hi.x - lo.x + hi.y - lo.y > 5.0f;
            if (marquee)
            {
                draw->AddRectFilled(lo, hi, IM_COL32(115, 181, 247, 36));
                draw->AddRect(lo, hi, IM_COL32(115, 181, 247, 225));
            }
            if (ImGui::IsMouseReleased(ImGuiMouseButton_Left))
            {
                selecting = false;
                std::vector<SceneEntity> hits;
                if (marquee)
                {
                    const EntityRegistry& registry = world.GetEntityRegistry();
                    for (SceneEntity entity : registry.GetEntities())
                    {
                        ImVec2 low, high;
                        if (registry.TryGet<VisibilityComponent>(entity)->visible && Bounds(world, entity, low, high) &&
                            lo.x <= high.x && hi.x >= low.x && lo.y <= high.y && hi.y >= low.y)
                        {
                            hits.push_back(entity);
                        }
                    }
                }
                else if (hoveredIcon != NullSceneEntity)
                {
                    hits.push_back(hoveredIcon);
                }
                else
                {
                    const SceneEntity entity = PickMesh(world, end);
                    if (entity != NullSceneEntity)
                    {
                        hits.push_back(entity);
                    }
                }
                if (io.KeyCtrl)
                {
                    for (SceneEntity entity : hits)
                    {
                        panels.ToggleSelection(entity);
                    }
                }
                else if (io.KeyShift)
                {
                    for (SceneEntity entity : hits)
                    {
                        panels.AddToSelection(entity);
                    }
                }
                else
                {
                    panels.SetSelection(hits);
                }
            }
        }
        draw->PopClipRect();
        return changed;
    }
} // namespace MIKU
