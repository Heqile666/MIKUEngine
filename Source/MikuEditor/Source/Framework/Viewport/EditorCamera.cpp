#include "Foundation/Mathematics/MathUtility.h"
#include "EditorCamera.h"
#include "Engine/Scene/EntityRegistry.h"
#include <glm/gtc/quaternion.hpp>
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include "Foundation/Log/Log.h"

namespace MIKU
{
    bool ProjectViewportPoint(const glm::mat4& transform, glm::vec3 point, ImVec2 origin, ImVec2 size, ImVec2& screen)
    {
        const glm::vec4 clip = transform * glm::vec4(point, 1.f);
        if (clip.w <= 0.f || clip.z < 0.f || clip.z > clip.w) { return false; }
        screen = {origin.x + (.5f + .5f * clip.x / clip.w) * size.x,
                  origin.y + (.5f - .5f * clip.y / clip.w) * size.y};
        return true;
    }

    bool EditorCamera::FrameBounds(const glm::vec3& minimum, const glm::vec3& maximum, uint32_t width, uint32_t height)
    {
        if (!width || !height)
        {
            return Log::Error("Cannot frame a zero-sized view");
        }
        const glm::vec3 center = (minimum + maximum) * 0.5f;
        const glm::vec3 extent = (maximum - minimum) * 0.5f;
        const float distance =
            Math::Max(extent.y, extent.x / (float(width) / height)) / std::tan(verticalFOV * 0.5f) * 1.15f + extent.z;
        if (!std::isfinite(distance) || distance <= 0.0f)
        {
            return Log::Error("Cannot frame invalid bounds");
        }
        position = center + glm::vec3(0, extent.y * 0.05f, distance);
        forward = center - position;
        up = {0, 1, 0};
        pivot = center;
        orbitDistance = glm::length(forward);
        farClippingPlane = distance + 100.0f;
        infiniteFarPlane = false;
        projectionOffset = glm::vec2(0.0f);
        return true;
    }

    void EditorCamera::ResetNavigation()
    {
        projection = ViewportProjection::Perspective;
    }

    void EditorCamera::Adopt(const SceneCameraPose& pose, glm::vec3 focus)
    {
        projection = ViewportProjection::Perspective;
        position = pose.position;
        forward = glm::normalize(pose.forward);
        up = pose.up;
        verticalFOV = glm::radians(pose.verticalFovDegrees);
        nearClippingPlane = pose.nearClip;
        farClippingPlane = pose.farClip;
        infiniteFarPlane = pose.infiniteFarPlane;
        projectionOffset = pose.projectionOffset;
        orbitDistance = Math::Max(glm::length(focus - position), 0.05f);
        pivot = position + forward * orbitDistance;
    }

    void EditorCamera::SetProjection(ViewportProjection mode)
    {
        projection = mode;
        if (mode == ViewportProjection::Perspective)
        {
            return;
        }
        forward = mode == ViewportProjection::Top     ? glm::vec3(0, -1, 0)
                  : mode == ViewportProjection::Right ? glm::vec3(-1, 0, 0)
                                                      : glm::vec3(0, 0, -1);
        up = mode == ViewportProjection::Top ? glm::vec3(0, 0, -1) : glm::vec3(0, 1, 0);
        position = pivot - forward * orbitDistance;
    }

    float EditorCamera::OrthographicHeight() const
    {
        return projection == ViewportProjection::Perspective ? 0.0f : 2.0f * orbitDistance * std::tan(verticalFOV * 0.5f);
    }

    bool EditorCamera::NavigateViewport(bool acceptInput, float viewportHeight, const SceneCameraPose* sceneCamera, glm::vec3 focus)
    {
        if (!acceptInput || viewportHeight <= 0.0f)
        {
            return false;
        }
        const ImGuiIO& io = ImGui::GetIO();
        const bool flying = ImGui::IsMouseDown(ImGuiMouseButton_Right) && (sceneCamera || projection == ViewportProjection::Perspective);
        const bool mouseMoved = io.MouseDelta.x != 0.f || io.MouseDelta.y != 0.f;
        const bool looking = flying && mouseMoved && ImGui::IsMouseDragging(ImGuiMouseButton_Right);
        const bool panning = mouseMoved && ImGui::IsMouseDragging(ImGuiMouseButton_Middle);
        const bool dollying = !flying && io.MouseWheel != 0.f;
        const glm::vec3 keys = flying ? glm::vec3(
            float(ImGui::IsKeyDown(ImGuiKey_D)) - float(ImGui::IsKeyDown(ImGuiKey_A)),
            float(ImGui::IsKeyDown(ImGuiKey_E)) - float(ImGui::IsKeyDown(ImGuiKey_Q)),
            float(ImGui::IsKeyDown(ImGuiKey_W)) - float(ImGui::IsKeyDown(ImGuiKey_S))) : glm::vec3(0.f);
        if (flying && io.MouseWheel != 0.f)
        {
            constexpr float flySpeedPerNotch = 1.25f;
            speed = std::clamp(speed * std::pow(flySpeedPerNotch, io.MouseWheel), MinFlySpeed, MaxFlySpeed);
        }
        if (!looking && !panning && !dollying && keys == glm::vec3(0.f)) { return false; }
        if (sceneCamera) { Adopt(*sceneCamera, focus); }
        forward = glm::normalize(forward);
        if (looking)
        {
            const float yaw = std::atan2(forward.x, -forward.z) + glm::radians(io.MouseDelta.x * 0.3f);
            const float pitch = glm::clamp(std::asin(glm::clamp(forward.y, -1.0f, 1.0f)) - glm::radians(io.MouseDelta.y * 0.3f),
                                          glm::radians(-89.0f), glm::radians(89.0f));
            forward = {std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
            up = {0, 1, 0};
        }
        const glm::vec3 right = glm::normalize(glm::cross(forward, up));
        glm::vec3 movement = (keys.x * right + keys.y * up + keys.z * forward) * speed * io.DeltaTime * (io.KeyShift ? 4.0f : 1.0f);
        if (dollying) { orbitDistance = glm::clamp(orbitDistance * std::pow(0.85f, io.MouseWheel), 0.001f, 1.0e6f); }
        if (panning)
        {
            const float step = 2.0f * orbitDistance * std::tan(verticalFOV * 0.5f) / viewportHeight;
            movement += (-right * io.MouseDelta.x + glm::cross(right, forward) * io.MouseDelta.y) * step;
        }
        pivot += movement;
        position = pivot - forward * orbitDistance;
        farClippingPlane = Math::Max(farClippingPlane, orbitDistance + 100.0f);
        return true;
    }
} // namespace MIKU
