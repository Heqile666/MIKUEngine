#include "EditorViewport.h"
#include "Rendering/Renderer/Renderer.h"
#include "Rendering/Renderer/Resources/RenderResources.h"
#include "Engine/Components/PostProcessSettings.h"
#include "Engine/World/World.h"
#include <algorithm>
#include <type_traits>

namespace MIKU
{
    namespace
    {
        template<class Resource>
        std::pair<uint32, uint64> BindingVersion(const ShaderResourceBinding<Resource>& binding)
        {
            return {binding.byteOffset, binding.owner ? binding.owner->id : 0};
        }
    }

    EditorViewport::RenderedView::RenderedView(const SceneView& view, RenderBackendTextureHandle output)
        : scene(view.GetScene()), revision(scene->GetRevision()), target(output), width(view.displayWidth), height(view.displayHeight),
          mode(view.GetViewMode()), environment(view.environment), position(view.GetCameraPosition()),
          viewMatrix(view.GetViewMatrix()), projection(view.GetUnjitteredProjectionMatrix()), postProcess(view.GetPostProcessSettings())
    {
        const auto& bindings = view.GetPostProcessBindings();
        shader = bindings.shader ? bindings.shader->id : 0;
        words = bindings.words;
        for (const auto& binding : bindings.textures) { textures.push_back(BindingVersion(binding)); }
        for (const auto& binding : bindings.buffers) { buffers.push_back(BindingVersion(binding)); }
    }

    bool EditorViewport::RenderedView::Matches(const SceneView& view, RenderBackendTextureHandle output) const
    {
        if (scene != view.GetScene() || revision != view.GetScene()->GetRevision() || target != output ||
            width != view.displayWidth || height != view.displayHeight || mode != view.GetViewMode() ||
            environment != view.environment || position != view.GetCameraPosition() || viewMatrix != view.GetViewMatrix() ||
            projection != view.GetUnjitteredProjectionMatrix()) { return false; }

        // Volume blending happens per view and can change without a render scene revision.
        bool sameValues = true;
        PostProcessSettings::VisitFields([&](const char*, auto field, auto) {
            if constexpr (std::is_invocable_v<decltype(field), const PostProcessValues&>)
            { sameValues = sameValues && postProcess.*field == view.GetPostProcessSettings().*field; }
        });
        const auto& bindings = view.GetPostProcessBindings();
        const auto sameVersion = [](const auto& saved, const auto& current) { return saved == BindingVersion(current); };
        return sameValues && shader == (bindings.shader ? bindings.shader->id : 0) && words == bindings.words &&
               std::equal(textures.begin(), textures.end(), bindings.textures.begin(), bindings.textures.end(), sameVersion) &&
               std::equal(buffers.begin(), buffers.end(), bindings.buffers.begin(), bindings.buffers.end(), sameVersion);
    }

    std::optional<SceneView> EditorViewport::Draw(Renderer& renderer, const World& world, const RenderTarget& target,
                                                  const SceneCameraPose* sceneCamera, SceneViewMode mode, SceneViewEnvironment environment,
                                                  bool useHistory, uint64* drawCalls, bool realtime, bool cameraCut)
    {
        SceneViewDescription desc{};
        desc.cameraPosition = sceneCamera ? sceneCamera->position : camera.position;
        desc.cameraForwardVector = sceneCamera ? sceneCamera->forward : camera.forward;
        desc.cameraUpVector = sceneCamera ? sceneCamera->up : camera.up;
        desc.verticalFOV = sceneCamera ? glm::radians(sceneCamera->verticalFovDegrees) : camera.verticalFOV;
        desc.nearClippingPlane = sceneCamera ? sceneCamera->nearClip : camera.nearClippingPlane;
        desc.farClippingPlane = sceneCamera ? sceneCamera->farClip : camera.farClippingPlane;
        desc.infiniteFarPlane = sceneCamera ? sceneCamera->infiniteFarPlane : camera.infiniteFarPlane;
        desc.projectionOffset = sceneCamera ? sceneCamera->projectionOffset : camera.projectionOffset;
        desc.orthographicHeight = sceneCamera ? 0.f : camera.OrthographicHeight();
        desc.cameraCut = cameraCut;
        desc.viewMode = mode;
        desc.environment = environment;
        desc.SetRenderTarget(target);
        desc.aspectRatio = float(desc.displayWidth) / desc.displayHeight;
        if (!useHistory) { desc.viewState = nullptr; }
        auto family = world.BuildViewFamily({desc});
        const bool cacheable = !realtime && !useHistory;
        if (cacheable && renderedView && renderer.IsFrameOpen() && family.IsValid() &&
            renderedView->Matches(family.GetViews().front(), target.GetHandle()))
        {
            if (drawCalls) { *drawCalls = 0; }
            return family.GetViews().front();
        }
        renderedView.reset();
        if (!renderer.RenderViewFamily(family, drawCalls)) { return std::nullopt; }
        if (cacheable) { renderedView.emplace(family.GetViews().front(), target.GetHandle()); }
        return family.GetViews().front();
    }
}
