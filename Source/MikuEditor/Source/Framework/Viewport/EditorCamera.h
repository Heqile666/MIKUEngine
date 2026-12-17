#pragma once
#include <glm/glm.hpp>
#include <cstdint>
struct ImVec2;

namespace MIKU
{
    struct SceneCameraPose;
    enum class ViewportProjection { Perspective, Front, Top, Right, Back, Bottom, Left };
    bool ProjectViewportPoint(const glm::mat4& transform, glm::vec3 point, ImVec2 origin, ImVec2 size, ImVec2& screen);

    class EditorCamera
    {
    public:
        bool FrameBounds(const glm::vec3& minimum, const glm::vec3& maximum, uint32_t width, uint32_t height);
        void ResetNavigation();
        static bool WantsNavigation(bool perspective);
        // Returns true when navigation changes the view and should release a scene camera.
        bool NavigateViewport(bool acceptInput, float viewportHeight, const SceneCameraPose* sceneCamera = nullptr,
                              glm::vec3 focus = {}, glm::vec2 cursorOffset = {});
        void Adopt(const SceneCameraPose& pose, glm::vec3 focus);
        void SetProjection(ViewportProjection mode);
        float OrthographicHeight() const;
        ViewportProjection projection = ViewportProjection::Perspective;
        static constexpr float MinFlySpeed = .01f;
        static constexpr float MaxFlySpeed = 1000.f;
        float speed = 1.0f;
        float sensitivity = .3f;
        glm::vec3 position{0.0f};
        glm::vec3 forward{0.0f, 0.0f, -1.0f};
        glm::vec3 up{0.0f, 1.0f, 0.0f};
        float verticalFOV = glm::radians(35.0f);
        float nearClippingPlane = 0.01f;
        float farClippingPlane = 100.0f;
        bool infiniteFarPlane = false;
        glm::vec2 projectionOffset{0.0f};
    private:
        glm::vec3 pivot{0, 0, -1};
        float orbitDistance = 1.0f;
        float orthoHeight = 0.f;
        glm::vec3 perspectiveForward{0, 0, -1}, perspectiveUp{0, 1, 0};
        float savedFOV = 0.f;
    };
}
