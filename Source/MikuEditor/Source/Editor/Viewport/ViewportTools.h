#pragma once
#include "Framework/Viewport/EditorCamera.h"
#include "Engine/World/EntityRegistry.h"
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
    void DrawViewportAxes(ImVec2 center, const glm::mat3& worldToViewRotation);
    void DrawViewportCameraItems(const EntityRegistry& registry, ScenePanels& panels);
    enum class TransformTool
    {
        Select,
        Move,
        Rotate,
        Scale
    };

    class ViewportTools
    {
    public:
        static void BeginFrame();
        void SetView(const glm::mat4& worldToView, const glm::mat4& viewToClip, ImVec2 min, ImVec2 size);
        void CancelInteraction();
        void ResetForScene();
        struct PointerInput { bool camera, tools; };
        PointerInput RoutePointer(bool hovered, bool blocked, bool perspective);
        bool WantsNavigation(bool perspective) const;
        void HandleShortcuts(EditorCamera& camera, ScenePanels& panels, const EntityRegistry& registry, glm::vec3 focus);
        void DrawToolbar(EditorCamera& camera, ScenePanels& panels, const EntityRegistry& registry, glm::vec3 focus,
                         bool& grid, ImGuiKeyChord gameViewShortcut);
        bool Interact(World& world, ScenePanels& panels, bool hovered);
        bool Ray(ImVec2 point, glm::vec3& origin, glm::vec3& direction, float& distance) const;
        bool Bounds(const World& world, SceneEntity entity, ImVec2& low, ImVec2& high, ImDrawList* draw = nullptr) const;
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
        bool realtime = true;
        bool immersive = false;

    private:
        bool mouseCaptured = false;
        void CancelEditing();
        void SetProjection(ViewportProjection mode, EditorCamera& camera, ScenePanels& panels,
                           const EntityRegistry& registry, glm::vec3 focus);
        void StoreBookmark(size_t index, const EditorCamera& camera, const ScenePanels& panels,
                           const EntityRegistry& registry, glm::vec3 focus);
        void RecallBookmark(size_t index, EditorCamera& camera, ScenePanels& panels) const;
        void DrawTransformItems();
        void DrawSnapItems();
        void DrawCameraItems(EditorCamera& camera, ScenePanels& panels, const EntityRegistry& registry, glm::vec3 focus);
        void DrawShadingItems();
        void DrawShowItems(bool& grid, ImGuiKeyChord gameViewShortcut);
        bool Project(glm::vec3 point, ImVec2& screen) const;
        void DrawLightAim(const EntityRegistry& registry, SceneEntity entity, ImDrawList& draw) const;
        void DrawMotionOverlay(const SecondaryMotionDebug& info, ImDrawList& draw, bool showMask) const;
        bool HitMesh(const World& world, ImVec2 point, WorldRayHit& hit) const;
        bool Gizmo(World& world, const std::vector<SceneEntity>& selection, bool hovered);
        bool CanDragPivot() const;
        bool SnapVertex(const World& world, const std::vector<SceneEntity>& excluded, glm::vec3& point) const;
        void UpdateSelection(const World& world, ScenePanels& panels, SceneEntity hoveredIcon, bool hovered);
        struct Target
        {
            SceneEntity entity;
            glm::mat4 initialWorld;
            glm::mat4 inverseParent;
            TransformComponent initialLocal;
            glm::quat parentRotation;
        };
        std::vector<Target> targets;
        std::vector<SceneEntity> pivotSelection;
        glm::vec3 pivotOffset{}, initialPivotOffset{};
        ImVec2 pivotScreen{};
        bool pivotVisible = false, movingPivot = false;
        std::array<std::optional<EditorCamera>, 10> bookmarks;
        glm::mat4 view{1}, projection{1}, clip{1}, inverseClip{1};
        glm::mat4 gizmoStart{1}, gizmoMatrix{1};
        ImVec2 imageMin{}, imageSize{}, press{};
        TransformTool tool = TransformTool::Move;
        enum class SelectionMode { None, Replace, Add, Toggle, Subtract };
        SelectionMode selectionMode = SelectionMode::None;
        bool allowMarquee = false;
        bool local = false, snap = false, dragging = false, orthographic = false;
        float moveStep = 0.1f, rotateStep = 15.0f, scaleStep = 0.1f;
    };
} // namespace MIKU
