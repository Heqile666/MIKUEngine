#include "mikupch.h"
#include "SceneView.h"
#include "Rendering/Renderer/Resources/RenderTarget.h"
#include "Rendering/Renderer/Resources/RenderResources.h"
#include "SceneViewState.h"
#include "Rendering/Renderer/Scene/Scene.h"
#include "Rendering/RenderGraph/RenderGraphResourcePool.h"
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

namespace MIKU
{
    void SceneViewDescription::SetRenderTarget(const RenderTarget& target)
    {
        displayTexture = target.texture;
        displayWidth = target.GetWidth();
        displayHeight = target.GetHeight();
        viewState = target.viewState.get();
    }

    SceneView::SceneView(const Scene& inScene, const SceneViewDescription& desc, FinalPostProcessSettings settings)
        : scene(&inScene), displayWidth(desc.displayWidth), displayHeight(desc.displayHeight),
          displayTexture(desc.displayTexture), environment(desc.environment), worldTimeSeconds(desc.worldTimeSeconds),
          cameraCut(desc.cameraCut), selectedPrimitives(desc.selectedPrimitives), selectedSection(desc.selectedSection),
          postProcess(std::move(settings)), viewMode(desc.viewMode), viewState(desc.viewState)
    {
        if (!scene || !displayTexture || !displayWidth || !displayHeight ||
            displayTexture->GetDesc().width != displayWidth || displayTexture->GetDesc().height != displayHeight)
        { MIKU_CORE_ERROR("SceneView requires a scene and a matching display texture"); return; }
        auto& materials = postProcess.materials;
        materials.erase(std::remove_if(materials.begin(), materials.end(), [](const auto& pass) {
            return pass.weight == 0.f;
        }), materials.end());
        for (size_t i = 0; i < materials.size(); ++i)
        {
            const auto& pass = materials[i];
            const auto& shader = pass.bindings.shader;
            if (!shader || shader->target != ShaderTarget::PostProcess || !(pass.weight > 0.f && pass.weight <= 1.f) ||
                pass.stage < PostProcessStage::BeforeBloom || pass.stage > PostProcessStage::AfterTonemapping)
            { MIKU_CORE_ERROR("Invalid post-process material pass"); return; }
            // Only one HDR-to-display transform can own the view-wide fog, wrap and bloom passes.
            // The last active replacement wins, following volume priority and authored list order.
            if (pass.stage == PostProcessStage::ReplacingTonemapper) { tonemapper = i; }
            else if (shader->layout.RequiresReplacingTonemapper())
            { MIKU_CORE_ERROR("Screen fog, light wrap and convolution bloom require ReplacingTonemapper"); return; }
        }
        if (!(desc.verticalFOV > 0.0f && desc.verticalFOV < glm::radians(180.0f)) ||
            !(desc.aspectRatio > 0.0f) || !std::isfinite(desc.aspectRatio) ||
            !(desc.nearClippingPlane > 0.0f && desc.farClippingPlane > desc.nearClippingPlane) ||
            !std::isfinite(desc.farClippingPlane) || !std::isfinite(desc.projectionOffset.x) || !std::isfinite(desc.projectionOffset.y))
        { MIKU_CORE_ERROR("Invalid camera projection"); return; }
        for (int i = 0; i < 3; ++i)
        {
            if (!std::isfinite(desc.cameraPosition[i]) || !std::isfinite(desc.cameraForwardVector[i]) ||
                !std::isfinite(desc.cameraUpVector[i]))
            { MIKU_CORE_ERROR("Invalid camera vectors"); return; }
        }
        const glm::vec3 right = glm::cross(desc.cameraForwardVector, desc.cameraUpVector);
        if (glm::dot(right, right) < 1.0e-8f)
        { MIKU_CORE_ERROR("Camera forward and up must be independent"); return; }
        cameraPosition = desc.cameraPosition;
        viewMatrix = glm::lookAtRH(desc.cameraPosition, desc.cameraPosition + desc.cameraForwardVector, desc.cameraUpVector);
        worldToViewRotation = glm::mat3(viewMatrix);
        if (desc.orthographicHeight > 0.0f)
        {
            const float halfHeight = desc.orthographicHeight * 0.5f, halfWidth = halfHeight * desc.aspectRatio;
            projectionMatrix = glm::orthoRH_ZO(-halfWidth, halfWidth, -halfHeight, halfHeight, desc.farClippingPlane, desc.nearClippingPlane);
        }
        else
        {
            // Build reversed Z directly to retain floating-point precision away from the near plane.
            projectionMatrix = glm::perspectiveRH_ZO(desc.verticalFOV, desc.aspectRatio, desc.farClippingPlane, desc.nearClippingPlane);
            if (desc.infiniteFarPlane)
            {
                // In the far -> infinity limit, clip.z is constant and device Z = near / view distance.
                projectionMatrix[2][2] = 0.f;
                projectionMatrix[3][2] = desc.nearClippingPlane;
            }
        }
        for (int column = 0; column < 4; ++column)
        {
            projectionMatrix[column][0] += desc.projectionOffset.x * projectionMatrix[column][3];
            projectionMatrix[column][1] += desc.projectionOffset.y * projectionMatrix[column][3];
        }
        unjitteredProjection = projectionMatrix;
        unjitteredWorldToClip = projectionMatrix * viewMatrix;
        worldToClipMatrix = unjitteredWorldToClip;
        renderWidth = displayWidth;
        renderHeight = displayHeight;
        if (viewState && postProcess.antiAliasing && postProcess.temporalAA && UsesHdr())
        {
            const float scale = postProcess.temporalAA->renderScale;
            if (!(scale >= 0.25f && scale <= 1.0f)) { MIKU_CORE_ERROR("Invalid temporal render scale"); return; }
            renderWidth = (std::max)(1u, uint32(std::round(displayWidth * scale)));
            renderHeight = (std::max)(1u, uint32(std::round(displayHeight * scale)));
        }
        valid = true;
    }

    void SceneView::BeginRender()
    {
        projectionMatrix = unjitteredProjection;
        if (viewState)
        {
            const glm::vec2 jitter = viewState->BeginView(*this);
            // Pixel Y points down. Use the same signed raster offset when resolving history.
            sampleOffset = jitter;
            const glm::vec2 clipOffset = glm::vec2(2.0f, -2.0f) * sampleOffset / glm::vec2(renderWidth, renderHeight);
            for (int column = 0; column < 4; ++column)
            {
                projectionMatrix[column][0] += clipOffset.x * projectionMatrix[column][3];
                projectionMatrix[column][1] += clipOffset.y * projectionMatrix[column][3];
            }
        }
        worldToClipMatrix = projectionMatrix * viewMatrix;
    }

    glm::mat4 SceneView::GetForwardDepthProjectionMatrix() const
    {
        // Editor picking, frustum overlays and ImGuizmo expect near at 0, far at 1.
        glm::mat4 result = unjitteredProjection;
        for (int column = 0; column < 4; ++column)
        {
            result[column][2] = unjitteredProjection[column][3] - unjitteredProjection[column][2];
        }
        return result;
    }

    SceneViewFamily::SceneViewFamily(const Scene& scene)
        : scene(scene), sceneRevision(scene.GetRevision()) {}

    bool SceneViewFamily::IsValid() const
    {
        if (sceneRevision != scene.GetRevision() || views.empty()) { return false; }
        for (auto view = views.begin(); view != views.end(); ++view)
        {
            if (!view->IsValid()) { return false; }
            for (auto previous = views.begin(); previous != view; ++previous)
            {
                if (view->displayTexture == previous->displayTexture ||
                    (view->GetViewState() && view->GetViewState() == previous->GetViewState())) { return false; }
            }
        }
        return true;
    }
}
