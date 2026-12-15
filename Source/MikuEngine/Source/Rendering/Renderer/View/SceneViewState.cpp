#include "mikupch.h"
#include "SceneViewState.h"
#include "SceneView.h"
#include "Rendering/Renderer/Scene/Scene.h"
#include "Rendering/RenderGraph/RenderGraphResourcePool.h"

namespace MIKU
{
    static float RadicalInverse(std::uint32_t sample, std::uint32_t base)
    {
        float value = 0;
        float scale = 1.0f / base;
        while (sample)
        {
            value += (sample % base) * scale;
            sample /= base;
            scale /= base;
        }
        return value;
    }

    SceneViewState::~SceneViewState() { Reset(); }

    void SceneViewState::Reset()
    {
        if (grading) { pool.ReleaseTexture(grading); }
        grading = nullptr;
        gradingUsed = false;
        if (depthOfField.color) { pool.ReleaseTexture(depthOfField.color); }
        if (depthOfField.circleOfConfusion) { pool.ReleaseTexture(depthOfField.circleOfConfusion); }
        if (temporalAA.color) { pool.ReleaseTexture(temporalAA.color); }
        depthOfField = {};
        temporalAA = {};
        depthOfFieldPending = false;
        temporalAAPending = false;
        frameIndex = 0;
        scene = nullptr;
    }

    glm::vec2 SceneViewState::BeginView(const SceneView& view)
    {
        const PostProcessValues& settings = view.GetPostProcessSettings();
        const bool nextTemporalAA = settings.antiAliasing && settings.temporalAA.has_value();
        const bool nextDepthOfField = settings.farDepthOfField && settings.farDepthOfField->maxBlurRadius > 0;
        // Without motion vectors, a changed camera starts fresh instead of reusing unrelated pixels.
        bool matchingView = scene == view.GetScene() && sceneGeneration == scene->GetGeneration() &&
            highPrecisionColor == view.GetScene()->GetEnvironment().HighPrecisionColor() &&
            viewMode == view.GetViewMode() && environment == view.environment &&
            temporalAAEnabled == nextTemporalAA && depthOfFieldEnabled == nextDepthOfField;
        for (int column = 0; column < 4; ++column)
        {
            matchingView &= worldToClip[column] == view.GetUnjitteredWorldToClipMatrix()[column];
        }
        if (nextTemporalAA)
        {
            const TemporalAASettings& next = *settings.temporalAA;
            matchingView &= temporalSettings.historyWeight == next.historyWeight && temporalSettings.varianceGamma == next.varianceGamma &&
                temporalSettings.depthThreshold == next.depthThreshold && temporalSettings.sampleCount == next.sampleCount;
            temporalSettings = next;
        }
        if (!matchingView) { Reset(); }
        worldToClip = view.GetUnjitteredWorldToClipMatrix();
        scene = view.GetScene();
        sceneGeneration = scene->GetGeneration();
        highPrecisionColor = view.GetScene()->GetEnvironment().HighPrecisionColor();
        viewMode = view.GetViewMode();
        environment = view.environment;
        depthOfFieldEnabled = nextDepthOfField;
        temporalAAEnabled = nextTemporalAA;
        if (!nextTemporalAA || temporalSettings.sampleCount < 2 || temporalSettings.sampleCount > 32) { return glm::vec2(0); }
        const std::uint32_t sample = frameIndex % temporalSettings.sampleCount + 1;
        return {RadicalInverse(sample, 2) - 0.5f, RadicalInverse(sample, 3) - 0.5f};
    }

    DepthOfFieldHistory& SceneViewState::PrepareDepthOfField(const SceneView&, const PostProcessValues& settings)
    {
        const FarDepthOfFieldSettings& nextFocus = *settings.farDepthOfField;
        const bool matchingFocus = focus.startDistance == nextFocus.startDistance && focus.endDistance == nextFocus.endDistance &&
            focus.maxBlurRadius == nextFocus.maxBlurRadius && focus.temporalWeight == nextFocus.temporalWeight &&
            focus.stabilizePackedHistory == nextFocus.stabilizePackedHistory;
        depthOfField.valid &= matchingFocus;
        temporalAA.valid &= matchingFocus;
        focus = nextFocus;
        depthOfFieldPending = true;
        return depthOfField;
    }

    TemporalAAHistory& SceneViewState::PrepareTemporalAA()
    {
        temporalAAPending = true;
        return temporalAA;
    }

    RenderGraphPersistentTexture*& SceneViewState::PrepareColorGrading(std::uint64_t shaderVersion)
    {
        if (grading && gradingVersion != shaderVersion)
        {
            pool.ReleaseTexture(grading);
            grading = nullptr;
        }
        gradingUsed = true;
        gradingVersion = shaderVersion;
        return grading;
    }

    void SceneViewState::CommitFrame(bool submitted)
    {
        if (!submitted) { Reset(); return; }
        if (!gradingUsed && grading) { pool.ReleaseTexture(grading); grading = nullptr; }
        gradingUsed = false;
        if (depthOfFieldPending) { depthOfField.valid = depthOfField.color && depthOfField.circleOfConfusion; }
        else
        {
            if (depthOfField.color) { pool.ReleaseTexture(depthOfField.color); }
            if (depthOfField.circleOfConfusion) { pool.ReleaseTexture(depthOfField.circleOfConfusion); }
            depthOfField = {};
        }
        if (temporalAAPending) { temporalAA.valid = temporalAA.color != nullptr; ++frameIndex; }
        else
        {
            if (temporalAA.color) { pool.ReleaseTexture(temporalAA.color); }
            temporalAA = {};
            frameIndex = 0;
        }
        depthOfFieldPending = false;
        temporalAAPending = false;
    }
}
