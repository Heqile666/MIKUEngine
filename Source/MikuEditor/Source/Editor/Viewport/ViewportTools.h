#pragma once
#include "Framework/Viewport/EditorCamera.h"
#include "Engine/Scene/EntityRegistry.h"
#include "Rendering/Renderer/View/SceneView.h"
#include <imgui.h>
#include <array>
#include <optional>

namespace MIKU
{
    class World;
    struct WorldRayHit;
    class EditorSceneDocument;
    class ScenePanels;
    void DrawViewportCameraItems(const EntityRegistry& registry, ScenePanels& panels);
    enum class TransformTool
    {
        Move,
        Rotate,
        Scale
    };

    class ViewportTools
    {
    public:
        static void BeginFrame();
        void SetView(const glm::mat4& worldToView, const glm::mat4& viewToClip, ImVec2 min, ImVec2 size);
        void DrawToolbar(EditorCamera& camera, ScenePanels& panels, const EntityRegistry& registry, glm::vec3 focus,
                         bool& grid, ImGuiKeyChord gameViewShortcut);
        bool Interact(World& world, ScenePanels& panels, bool hovered);
        bool Ray(ImVec2 point, glm::vec3& origin, glm::vec3& direction, float& distance) const;
        SceneEntity PickMesh(const World& world, ImVec2 point) const;
        bool ApplyShaderDrop(EditorSceneDocument& document, const World& world, ImVec2 point, const std::string& asset,
                             std::string& status) const;
        glm::vec3 Placement(const World& world, ImVec2 point, glm::vec3 focus) const;
        bool IsEditing() const
        {
            return dragging;
        }
        SceneViewMode viewMode = SceneViewMode::Lit;
        bool gameView = false;

    private:
        void DrawTransformItems();
        void DrawSnapItems();
        void DrawCameraItems(EditorCamera& camera, ScenePanels& panels, const EntityRegistry& registry, glm::vec3 focus);
        void DrawShadingItems();
        void DrawShowItems(bool& grid, ImGuiKeyChord gameViewShortcut);
        bool Project(glm::vec3 point, ImVec2& screen) const;
        void DrawLightAim(const EntityRegistry& registry, SceneEntity entity, ImDrawList& draw) const;
        bool HitMesh(const World& world, ImVec2 point, WorldRayHit& hit) const;
        bool Bounds(const World& world, SceneEntity entity, ImVec2& low, ImVec2& high, ImDrawList* draw = nullptr) const;
        bool Gizmo(World& world, const std::vector<SceneEntity>& selection, bool hovered);
        struct Target
        {
            SceneEntity entity;
            glm::mat4 initialWorld;
            glm::mat4 inverseParent;
            TransformComponent initialLocal;
            glm::quat parentRotation;
        };
        std::vector<Target> targets;
        std::array<std::optional<EditorCamera>, 4> bookmarks;
        glm::mat4 view{1}, projection{1}, clip{1}, inverseClip{1};
        glm::mat4 gizmoStart{1}, gizmoMatrix{1};
        ImVec2 imageMin{}, imageSize{}, press{};
        TransformTool tool = TransformTool::Move;
        bool local = false, snap = false, dragging = false, selecting = false, orthographic = false;
        float moveStep = 0.1f, rotateStep = 15.0f, scaleStep = 0.1f;
    };
} // namespace MIKU
