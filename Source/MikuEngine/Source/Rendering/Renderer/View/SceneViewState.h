#pragma once
#include "Rendering/Renderer/View/ViewPostProcess.h"
#include "SceneView.h"
#include <glm/glm.hpp>
#include <map>
#include <optional>
#include <vector>

namespace MIKU
{
    class RenderGraphResourcePool;
    class RenderGraphPersistentTexture;
    class RenderGraphPersistentBuffer;
    class Scene;
    class SceneView;

    // Private history for one render target. No editor or native graphics objects belong here.
    struct DepthOfFieldHistory
    {
        RenderGraphPersistentTexture* color = nullptr;
        RenderGraphPersistentTexture* circleOfConfusion = nullptr;
        bool valid = false;
    };

    struct MeshMotionHistory
    {
        // One transform per instance. Only deformed sections need a GPU position stream.
        std::map<std::uint64_t, std::vector<glm::mat4>> transforms;
        struct Section
        {
            std::uint32_t offset;
            std::uint64_t pose;
            bool operator==(const Section& rhs) const { return offset == rhs.offset && pose == rhs.pose; }
        };
        std::map<std::pair<std::uint64_t, std::uint32_t>, Section> sections;
        RenderGraphPersistentBuffer* positions = nullptr;
    };

    struct TemporalAAHistory
    {
        RenderGraphPersistentTexture* confidence = nullptr;
        RenderGraphPersistentTexture* guide = nullptr;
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
        // Ray jitter advances independently of the projection sample count.
        std::uint32_t GetFrameIndex() const { return frameIndex; }
        // Zero-based index shared by the projection and every raster coverage test.
        std::uint32_t GetSampleIndex() const
        {
            return temporalAAEnabled && temporalSettings.sampleCount >= 2 && temporalSettings.sampleCount <= 64
                ? frameIndex % temporalSettings.sampleCount : 0;
        }
        DepthOfFieldHistory& PrepareDepthOfField(const SceneView& view, const PostProcessValues& settings);
        TemporalAAHistory& PrepareTemporalAA();
        const std::optional<glm::mat4>& GetClipToPreviousClip() const { return clipToPreviousClip; }
        MeshMotionHistory& GetMeshMotion() { return motion; }
        // Only a parameter-independent color grading entry may opt into this cache.
        RenderGraphPersistentTexture*& PrepareColorGrading(std::uint64_t shaderVersion);
        void CommitFrame(bool submitted);

    private:
        void Reset();
        RenderGraphResourcePool& pool;
        DepthOfFieldHistory depthOfField;
        TemporalAAHistory temporalAA;
        MeshMotionHistory motion;
        RenderGraphPersistentTexture* grading = nullptr;
        std::uint64_t gradingVersion = 0;
        bool gradingUsed = false;
        const Scene* scene = nullptr;
        std::uint64_t sceneGeneration = 0;
        glm::mat4 worldToClip{1.0f};
        glm::mat4 projection{1.0f};
        std::optional<glm::mat4> clipToPreviousClip;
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
