#pragma once
#include "Rendering/Renderer/View/ViewPostProcess.h"
#include "SceneView.h"
#include <glm/glm.hpp>

namespace MIKU
{
    class RenderGraphResourcePool;
    class RenderGraphPersistentTexture;
    class Scene;
    class SceneView;

    // Private history for one render target. No editor or native graphics objects belong here.
    struct DepthOfFieldHistory
    {
        RenderGraphPersistentTexture* color = nullptr;
        RenderGraphPersistentTexture* circleOfConfusion = nullptr;
        bool valid = false;
    };

    struct TemporalAAHistory
    {
        RenderGraphPersistentTexture* color = nullptr;
        bool valid = false;
    };

    class SceneViewState
    {
    public:
        explicit SceneViewState(RenderGraphResourcePool& pool) : pool(pool) {}
        ~SceneViewState();
        SceneViewState(const SceneViewState&) = delete;
        SceneViewState& operator=(const SceneViewState&) = delete;

        glm::vec2 BeginView(const SceneView& view);
        DepthOfFieldHistory& PrepareDepthOfField(const SceneView& view, const PostProcessValues& settings);
        TemporalAAHistory& PrepareTemporalAA();
        // Only a parameter-independent color grading entry may opt into this cache.
        RenderGraphPersistentTexture*& PrepareColorGrading(std::uint64_t shaderVersion);
        void CommitFrame(bool submitted);

    private:
        void Reset();
        RenderGraphResourcePool& pool;
        DepthOfFieldHistory depthOfField;
        TemporalAAHistory temporalAA;
        RenderGraphPersistentTexture* grading = nullptr;
        std::uint64_t gradingVersion = 0;
        bool gradingUsed = false;
        const Scene* scene = nullptr;
        std::uint64_t sceneGeneration = 0;
        glm::mat4 worldToClip{1.0f};
        FarDepthOfFieldSettings focus;
        bool highPrecisionColor = true;
        bool depthOfFieldPending = false;
        bool temporalAAPending = false;
        bool depthOfFieldEnabled = false;
        bool temporalAAEnabled = false;
        TemporalAASettings temporalSettings;
        std::uint32_t frameIndex = 0;
        SceneViewMode viewMode = SceneViewMode::Lit;
        SceneViewEnvironment environment = SceneViewEnvironment::None;
    };
}
