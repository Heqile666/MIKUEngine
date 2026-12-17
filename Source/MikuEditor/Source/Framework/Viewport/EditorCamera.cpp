#include "Foundation/Mathematics/MathUtility.h"
#include "EditorCamera.h"
#include "Engine/World/EntityRegistry.h"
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

    namespace
    {
        enum class Gesture { None, Walk, Fly, Orbit, Pan, WorldPan, Zoom };

        Gesture CameraGesture(bool perspective)
        {
            const ImGuiIO& io = ImGui::GetIO();
            if (io.WantTextInput || io.KeyCtrl || io.KeySuper) { return Gesture::None; }
            const bool left = ImGui::IsMouseDown(ImGuiMouseButton_Left);
            const bool right = ImGui::IsMouseDown(ImGuiMouseButton_Right);
            if (left && right) { return perspective ? Gesture::WorldPan : Gesture::Zoom; }
            if (ImGui::IsMouseDown(ImGuiMouseButton_Middle)) { return Gesture::Pan; }
            if (right) { return io.KeyAlt ? Gesture::Zoom : perspective ? Gesture::Fly : Gesture::Pan; }
            if (left && perspective)
            {
                if (io.KeyAlt) { return Gesture::Orbit; }
                if (!io.KeyShift && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) { return Gesture::Walk; }
            }
            return Gesture::None;
        }

        float Axis(ImGuiKey positive, ImGuiKey negative)
        {
            return float(ImGui::IsKeyDown(positive)) - float(ImGui::IsKeyDown(negative));
        }

        float FlyAxis(ImGuiKey positive, ImGuiKey negative, ImGuiKey padPositive, ImGuiKey padNegative,
                      ImGuiKey otherPositive, ImGuiKey otherNegative)
        {
            return float(ImGui::IsKeyDown(positive) || ImGui::IsKeyDown(padPositive) || ImGui::IsKeyDown(otherPositive)) -
                   float(ImGui::IsKeyDown(negative) || ImGui::IsKeyDown(padNegative) || ImGui::IsKeyDown(otherNegative));
        }

        constexpr glm::vec3 WorldUp(0, 1, 0);
    }

    bool EditorCamera::FrameBounds(const glm::vec3& minimum, const glm::vec3& maximum, uint32_t width, uint32_t height)
    {
        if (!width || !height || glm::any(glm::lessThan(maximum, minimum)))
        {
            return Log::Error("Cannot frame invalid bounds or a zero-sized view");
        }
        const glm::vec3 extent = (maximum - minimum) * .5f;
        const glm::vec3 right = glm::normalize(glm::cross(forward, up));
        const glm::vec3 screenUp = glm::normalize(glm::cross(right, forward));
        const float halfWidth = glm::dot(extent, glm::abs(right));
        const float halfHeight = glm::dot(extent, glm::abs(screenUp));
        const float halfDepth = glm::dot(extent, glm::abs(glm::normalize(forward)));
        const float radius = std::max({.05f, halfHeight, halfWidth * float(height) / float(width)}) * 1.15f;
        const float distance = std::max(nearClippingPlane * 2.f, radius / std::tan(verticalFOV * .5f)) + halfDepth;
        if (!std::isfinite(distance)) { return Log::Error("Cannot frame invalid bounds"); }
        pivot = (minimum + maximum) * .5f;
        orbitDistance = distance;
        orthoHeight = radius * 2.f;
        forward = glm::normalize(forward);
        position = pivot - forward * orbitDistance;
        farClippingPlane = distance + halfDepth + 100.f;
        infiniteFarPlane = false;
        projectionOffset = glm::vec2(0.f);
        return true;
    }

    void EditorCamera::ResetNavigation()
    {
        const float flySpeed = speed;
        const float mouseSensitivity = sensitivity;
        *this = EditorCamera{};
        speed = flySpeed;
        sensitivity = mouseSensitivity;
    }

    void EditorCamera::Adopt(const SceneCameraPose& pose, glm::vec3 focus)
    {
        projection = ViewportProjection::Perspective;
        position = pose.position;
        forward = glm::normalize(pose.forward);
        up = pose.up;
        savedFOV = 0.f;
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
        if (projection == mode) { return; }
        if (projection == ViewportProjection::Perspective)
        {
            perspectiveForward = forward;
            perspectiveUp = up;
            orthoHeight = 2.f * orbitDistance * std::tan(verticalFOV * .5f);
        }
        projection = mode;
        up = WorldUp;
        switch (mode)
        {
        case ViewportProjection::Perspective: forward = perspectiveForward; up = perspectiveUp; break;
        case ViewportProjection::Front: forward = {0, 0, -1}; break;
        case ViewportProjection::Back: forward = {0, 0, 1}; break;
        case ViewportProjection::Right: forward = {-1, 0, 0}; break;
        case ViewportProjection::Left: forward = {1, 0, 0}; break;
        case ViewportProjection::Top: forward = {0, -1, 0}; up = {0, 0, -1}; break;
        case ViewportProjection::Bottom: forward = {0, 1, 0}; up = {0, 0, 1}; break;
        }
        position = pivot - forward * orbitDistance;
    }

    float EditorCamera::OrthographicHeight() const
    {
        return projection == ViewportProjection::Perspective ? 0.f : orthoHeight;
    }

    bool EditorCamera::WantsNavigation(bool perspective)
    {
        return CameraGesture(perspective) != Gesture::None;
    }

    bool EditorCamera::NavigateViewport(bool acceptInput, float viewportHeight, const SceneCameraPose* sceneCamera,
                                        glm::vec3 focus, glm::vec2 cursorOffset)
    {
        const bool perspective = sceneCamera || projection == ViewportProjection::Perspective;
        const Gesture gesture = acceptInput && viewportHeight > 0.f ? CameraGesture(perspective) : Gesture::None;
        const bool flying = gesture == Gesture::Fly;
        if (!flying && savedFOV > 0.f)
        {
            verticalFOV = savedFOV;
            savedFOV = 0.f;
        }
        if (!acceptInput || viewportHeight <= 0.f) { return false; }
        const ImGuiIO& io = ImGui::GetIO();
        const float wheel = io.WantTextInput || io.KeyCtrl || io.KeySuper ? 0.f : io.MouseWheel;
        const glm::vec2 mouse(io.MouseDelta.x, io.MouseDelta.y);
        const bool dragging = gesture != Gesture::None && mouse != glm::vec2(0.f) &&
                              (ImGui::IsMouseDragging(ImGuiMouseButton_Right) ||
                               ImGui::IsMouseDragging(ImGuiMouseButton_Middle) ||
                               ImGui::IsMouseDragging(ImGuiMouseButton_Left));
        glm::vec3 keys(0.f);
        float lift = 0.f, zoom = 0.f;
        if (flying)
        {
            if (wheel != 0.f) { speed = std::clamp(speed * std::pow(1.25f, wheel), MinFlySpeed, MaxFlySpeed); }
            keys.x = FlyAxis(ImGuiKey_D, ImGuiKey_A, ImGuiKey_Keypad6, ImGuiKey_Keypad4, ImGuiKey_RightArrow, ImGuiKey_LeftArrow);
            keys.y = FlyAxis(ImGuiKey_E, ImGuiKey_Q, ImGuiKey_Keypad9, ImGuiKey_Keypad7, ImGuiKey_PageUp, ImGuiKey_PageDown);
            keys.z = FlyAxis(ImGuiKey_W, ImGuiKey_S, ImGuiKey_Keypad8, ImGuiKey_Keypad2, ImGuiKey_UpArrow, ImGuiKey_DownArrow);
            lift = Axis(ImGuiKey_R, ImGuiKey_F);
            zoom = Axis(ImGuiKey_Z, ImGuiKey_C) + Axis(ImGuiKey_Keypad1, ImGuiKey_Keypad3);
        }
        if (!dragging && (flying || wheel == 0.f) && keys == glm::vec3(0.f) && lift == 0.f && zoom == 0.f) { return false; }
        if (sceneCamera) { Adopt(*sceneCamera, focus); }
        if (zoom != 0.f)
        {
            if (savedFOV == 0.f) { savedFOV = verticalFOV; }
            verticalFOV = glm::clamp(verticalFOV + glm::radians(60.f) * io.DeltaTime * zoom,
                                      glm::radians(5.f), glm::radians(150.f));
        }
        if (dragging && (flying || gesture == Gesture::Walk || gesture == Gesture::Orbit))
        {
            const float yaw = std::atan2(forward.x, -forward.z) + glm::radians(mouse.x * sensitivity);
            const float dy = gesture == Gesture::Walk ? 0.f : glm::radians(mouse.y * sensitivity);
            const float pitch = glm::clamp(std::asin(glm::clamp(forward.y, -1.f, 1.f)) - dy,
                                           glm::radians(-89.f), glm::radians(89.f));
            forward = {std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
            up = WorldUp;
            // Free look rotates the camera in place. Only Alt + LMB orbits the focus point.
            if (gesture == Gesture::Orbit) { position = pivot - forward * orbitDistance; }
        }
        const glm::vec3 right = glm::normalize(glm::cross(forward, up));
        const glm::vec3 screenUp = glm::cross(right, forward);
        const glm::vec3 travel = keys.x * right + keys.y * WorldUp + keys.z * forward + lift * screenUp;
        position += travel * (speed * io.DeltaTime * (io.KeyShift ? 4.f : 1.f));
        const float step = (perspective ? 2.f * orbitDistance * std::tan(verticalFOV * .5f) : orthoHeight) / viewportHeight;
        if (dragging)
        {
            if (gesture == Gesture::Walk) { position -= glm::cross(WorldUp, right) * (mouse.y * step); }
            if (gesture == Gesture::WorldPan) { position += (right * mouse.x - WorldUp * mouse.y) * step; }
            if (gesture == Gesture::Pan)
            {
                const float sign = perspective ? 1.f : -1.f;
                position += (right * mouse.x - screenUp * mouse.y) * (sign * step);
            }
        }
        const float dragZoom = dragging && gesture == Gesture::Zoom ? (mouse.x - mouse.y) * .04f : 0.f;
        const float dolly = dragZoom + (flying ? 0.f : wheel);
        if (dolly != 0.f)
        {
            if (!perspective)
            {
                const float newHeight = glm::clamp(orthoHeight * std::pow(.85f, dolly), .001f, 1.e6f);
                if (wheel != 0.f)
                {
                    position += (right * cursorOffset.x - screenUp * cursorOffset.y) * ((orthoHeight - newHeight) / viewportHeight);
                }
                orthoHeight = newHeight;
            }
            else if (io.KeyAlt)
            {
                const float distance = glm::clamp(orbitDistance * std::pow(.85f, dolly), nearClippingPlane * 2.f, 1.e6f);
                position += forward * (orbitDistance - distance);
                orbitDistance = distance;
            }
            else { position += forward * (speed * .5f * dolly); }
        }
        pivot = position + forward * orbitDistance;
        farClippingPlane = Math::Max(farClippingPlane, orbitDistance + 100.f);
        return true;
    }
} // namespace MIKU
