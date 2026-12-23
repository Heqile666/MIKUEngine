#pragma once
#include "Framework/Viewport/EditorCamera.h"
#include "Rendering/Renderer/Resources/RenderTarget.h"
#include "Rendering/Renderer/View/SceneView.h"
#include <optional>
#include <utility>
#include <vector>

namespace MIKU
{
    class Renderer;
    class World;
    struct SceneCameraPose;

    // Describes one editor view. Scene synchronization is the frame coordinator's responsibility.
    class EditorViewport
    {
    public:
        EditorCamera camera;
        std::optional<SceneView> Draw(Renderer& renderer, const World& world, const RenderTarget& target,
                                      const SceneCameraPose* sceneCamera, SceneViewMode mode, SceneViewEnvironment environment,
                                      bool useHistory, uint64* drawCalls, bool realtime, bool cameraCut = false,
                                      const std::vector<PrimitiveId>& selectedPrimitives = {},
                                      std::optional<PrimitiveSectionSelection> selectedSection = {});
    private:
        // Keep publication IDs only. The editor can outlive the graphics device.
        struct RenderedMaterial
        {
            explicit RenderedMaterial(const PostProcessMaterialPass& pass);
            bool Matches(const PostProcessMaterialPass& pass) const;

            PostProcessStage stage;
            float weight;
            uint64 shader;
            std::vector<uint32> words;
            std::vector<std::pair<uint32, uint64>> textures, buffers;
        };

        struct RenderedView
        {
            RenderedView(const SceneView& view, RenderBackendTextureHandle output);
            bool Matches(const SceneView& view, RenderBackendTextureHandle output) const;

            const Scene* scene;
            uint64 revision;
            RenderBackendTextureHandle target;
            uint32 width, height;
            SceneViewMode mode;
            SceneViewEnvironment environment;
            std::vector<PrimitiveId> selectedPrimitives;
            std::optional<PrimitiveSectionSelection> selectedSection;
            glm::vec3 position;
            glm::mat4 viewMatrix, projection;
            PostProcessValues postProcess;
            std::vector<RenderedMaterial> materials;
        };
        std::optional<RenderedView> renderedView;
    };
}
