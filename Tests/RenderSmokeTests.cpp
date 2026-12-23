#include "Miku.h"
#include "Engine/AssetManagement/ShaderAssetCompiler.h"
#include "Rendering/Renderer/Resources/RenderResources.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Engine/Serialization/MapFile.h"
#include <cstdlib>
#include "Framework/Platform/WindowSystem.h"
#include "Framework/Viewport/EditorCamera.h"
#include "Rendering/RenderBackend/Interop/D3D12GraphicsInterop.h"
#include "Rendering/RenderBackend/RenderBackendCommandList.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include "Rendering/Renderer/Resources/RenderTarget.h"
#include "Rendering/Renderer/View/SceneViewState.h"
#include "Foundation/Memory/Memory.h"
#include <GLFW/glfw3.h>
#include <d3d12.h>
#include <d3d12sdklayers.h>
#include <wrl/client.h>
#include <stb_image.h>
#include <stb_image_write.h>
#include <chrono>
#include <cmath>
#include <cstring>
#include <functional>
#include <fstream>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>

using namespace MIKU;

void CheckRayTracing(RenderBackend& backend, MemoryArena& arena, const std::filesystem::path& root);

static void Check(bool value, const char* message)
{
    if (!value)
    {
        MIKU_CORE_ERROR("Render smoke test failed: {}", message);
        std::exit(EXIT_FAILURE);
    }
}

#include "MeshSectionMaterialPreviewCases.h"

static void WaitFor(Window& window, const std::function<bool()>& ready)
{
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    do
    {
        window.ProcessEvents();
        if (ready()) { return; }
        glfwWaitEventsTimeout(0.01);
    } while (std::chrono::steady_clock::now() < deadline);
    Check(false, "Window event timeout");
}

static std::vector<uint8> Capture(RenderBackend* backend, RenderBackendTextureHandle texture, uint32 width, uint32 height,
                                  const std::filesystem::path& path)
{
    Check(!std::filesystem::exists(path), "Capture would overwrite evidence");
    void* pixels = nullptr;
    backend->GetTextureReadbackData(texture, &pixels, RenderBackendResourceState::Present);
    Check(pixels && stbi_write_png(path.string().c_str(), int(width), int(height), 4, pixels, int(width * 4)), "Capture failed");
    uint8* bytes = static_cast<uint8*>(pixels);
    return {bytes, bytes + size_t(width) * height * 4};
}

static void CheckImage(const std::vector<uint8>& pixels, uint32 width, uint32 height)
{
    Check(pixels.size() == std::size_t(width) * height * 4 && !pixels.empty(), "Invalid captured image size");
    size_t foreground = 0;
    uint32 minX = width, minY = height, maxX = 0, maxY = 0;
    for (uint32 y = 0; y < height; ++y)
    {
        for (uint32 x = 0; x < width; ++x)
        {
            const uint8* pixel = pixels.data() + (size_t(y) * width + x) * 4;
            Check(pixel[3] == 255, "Unexpected output alpha");
            if (std::memcmp(pixel, pixels.data(), 3) == 0) { continue; }
            ++foreground;
            minX = (std::min)(minX, x); maxX = (std::max)(maxX, x);
            minY = (std::min)(minY, y); maxY = (std::max)(maxY, y);
        }
    }
    Check(foreground && maxX > minX && maxY > minY, "Rendered geometry has no visible area");
    MIKU_CORE_INFO("{}x{}: foreground={} bounds=({}, {})-({}, {})", width, height, foreground, minX, minY, maxX, maxY);
}

struct EngineShutdown
{
    ~EngineShutdown() { ShutdownEngine(); }
};

static void CheckSelectionEdges(MikuEngine& engine, Renderer& renderer)
{
    // Both bars extend past the camera frustum. Each display edge must show exactly
    // two real silhouette crossings, with no orange seam across the selected interior.
    World world("Selection edges", renderer.GetResources());
    SceneAsset cross{};
    const auto bar = [&](float x, float y) {
        cross.vertices.insert(cross.vertices.end(), {
            {{-x, -y, 0}, {0, 0, 1}, {}}, {{x, -y, 0}, {0, 0, 1}, {}}, {{x, y, 0}, {0, 0, 1}, {}},
            {{-x, -y, 0}, {0, 0, 1}, {}}, {{x, y, 0}, {0, 0, 1}, {}}, {{-x, y, 0}, {0, 0, 1}, {}}
        });
    };
    bar(.25f, 2.f);
    bar(2.f, .25f);
    cross.sections = {{0, 6, 0, "Vertical bar"}, {6, 6, 0, "Horizontal bar"}};
    cross.slots = {{"Bars", {}}};
    const std::string model = "SelectionEdges.gltf";
    Check(world.GetAssetManager().RegisterMeshAsset(model, cross), "Cannot create selection test mesh");
    auto& registry = world.GetEntityRegistry();
    const auto entity = registry.CreateEntity("Selected cross");
    registry.Add<StaticMeshComponent>(entity).SetModel(model);

    constexpr uint32 size = 144;
    RenderTarget target;
    FinalPostProcessSettings settings;
    settings.antiAliasing = true;
    auto& taa = settings.temporalAA.emplace();
    taa.renderScale = 4.f / 9.f;
    taa.sampleCount = 41;
    for (uint32 frame = 0; frame < taa.sampleCount; ++frame)
    {
        Check(engine.BeginFrame() && renderer.ResizeSceneTarget(target, size, size, "SelectionEdges"),
              "Cannot prepare selection edge target");
        SceneViewDescription desc{};
        desc.cameraPosition = {0, 0, 3};
        desc.orthographicHeight = 2.f;
        desc.selectedPrimitives = {entt::to_integral(entity)};
        desc.SetRenderTarget(target);
        SceneViewFamily family(world.SyncScene());
        family.AddView(desc, settings);
        Check(renderer.RenderViewFamily(family) && family.GetViews().front().renderWidth == 64 &&
              desc.viewState->GetFrameIndex() == frame + 1, "Selection test did not advance temporal upscaling");
        void* data = nullptr;
        renderer.GetRenderBackend()->GetTextureReadbackData(target.GetHandle(), &data, RenderBackendResourceState::ShaderResource);
        Check(data != nullptr, "Cannot read selection outline");
        const auto orange = [&](uint32 x, uint32 y) {
            const uint8* pixel = static_cast<const uint8*>(data) + (y * size + x) * 4;
            return pixel[0] >= 252 && std::abs(pixel[1] - 164) <= 3 && std::abs(pixel[2] - 48) <= 3;
        };
        for (uint32 edge : {0u, size - 1})
        {
            constexpr uint32 first = size * 3 / 8, end = size * 5 / 8;
            for (uint32 i = first; i < end; ++i)
            {
                Check(!orange(i, edge) && !orange(edge, i), "Selection outline flashed across a clipped viewport edge");
            }
            Check(orange(first - 1, edge) && orange(end, edge) && orange(edge, first - 1) && orange(edge, end),
                  "The selection silhouette did not reach the viewport edge");
        }
        Check(engine.EndFrame(), "Cannot fence selection edge frame");
    }
    MIKU_CORE_INFO("Verified selection outline at all four viewport edges over {} temporal samples", taa.sampleCount);

    // Both batches use one material slot. Outlining one source section must not
    // outline the other batch or remove it from the ordinary scene rendering.
    for (const uint32 section : {1u, 2u})
    {
        Check(engine.BeginFrame() && renderer.ResizeSceneTarget(target, size, size, "SelectionEdges"),
              "Cannot prepare section selection target");
        SceneViewDescription desc{};
        desc.cameraPosition = {0, 0, 3};
        desc.orthographicHeight = 2.f;
        desc.viewMode = SceneViewMode::Unlit;
        desc.selectedSection = PrimitiveSectionSelection{entt::to_integral(entity), section};
        if (section == 2) { desc.selectedPrimitives = {entt::to_integral(entity)}; } // A missing section must not fall back.
        desc.SetRenderTarget(target);
        SceneViewFamily family(world.SyncScene());
        family.AddView(desc);
        Check(renderer.RenderViewFamily(family), "Cannot render a section-only selection");
        void* data = nullptr;
        renderer.GetRenderBackend()->GetTextureReadbackData(target.GetHandle(), &data, RenderBackendResourceState::ShaderResource);
        Check(data != nullptr, "Cannot read section selection");
        const auto pixel = [&](uint32 x, uint32 y) { return static_cast<const uint8*>(data) + (y * size + x) * 4; };
        const auto orange = [&](uint32 x, uint32 y) {
            const auto* p = pixel(x, y);
            return p[0] >= 252 && std::abs(p[1] - 164) <= 3 && std::abs(p[2] - 48) <= 3;
        };
        for (const uint32 edge : {0u, size - 1})
        {
            for (uint32 i = 0; i < size; ++i)
            {
                Check(!orange(i, edge), "The unselected vertical batch leaked into the outline");
                if (section == 2) { Check(!orange(edge, i), "A missing batch fell back to the whole mesh"); }
            }
            if (section == 1)
            {
                Check(orange(edge, size * 3 / 8 - 1) && orange(edge, size * 5 / 8),
                      "The chosen horizontal batch did not produce both section edges");
            }
        }
        Check(std::memcmp(pixel(size / 2, size * 3 / 4), pixel(size / 8, size * 3 / 4), 3) != 0,
              "Section selection removed the unselected batch from the scene");
        Check(engine.EndFrame(), "Cannot fence section selection frame");
    }
}

static void CheckBatchPreview(PrimitiveSceneProxy source, const RenderTarget& target)
{
    PreviewScene preview;
    glm::vec3 center;
    float radius;
    const MeshBatch& batch = source.meshBatches[1];
    Check(!preview.SetMeshBatch(source, source.meshBatches.size(), center, radius) &&
          preview.SetMeshBatch(source, 1, center, radius) && glm::length(center - batch.localCenter) < 1.e-5f &&
          std::abs(radius - glm::length(batch.localExtent)) < 1.e-5f, "Batch preview ignored the section bounds");

    source.visible = false;
    source.localToWorld = glm::translate(glm::mat4(1.f), glm::vec3(100, 0, 0));
    source.meshTint = {.5f, .25f, 1, 1};
    const glm::vec3 offset(2, 0, 0);
    source.instances = {glm::mat4(1.f), glm::translate(glm::mat4(1.f), 2.f * offset)};
    Check(preview.SetMeshBatch(source, 1, center, radius) && glm::length(center - batch.localCenter - offset) < 1.e-5f &&
          std::abs(radius - glm::length(batch.localExtent + offset)) < 1.e-5f, "Preview did not frame all instances in component space");
    SceneViewDescription desc;
    desc.SetRenderTarget(target);
    const SceneViewFamily family = preview.BuildView(desc);
    const auto& proxies = family.GetViews().front().GetScene()->GetPrimitives();
    Check(family.IsValid() && proxies.size() == 1 && proxies.front()->meshBatches.size() == 1 &&
          proxies.front()->instances == source.instances && proxies.front()->localToWorld == glm::mat4(1.f) &&
          proxies.front()->meshTint == source.meshTint, "Preview did not isolate a single visible batch");
    const MeshBatch& isolated = proxies.front()->meshBatches.front();
    Check(isolated.geometry == batch.geometry && isolated.surface == batch.surface && isolated.firstVertex == batch.firstVertex &&
          isolated.sectionIndex == batch.sectionIndex, "Preview changed the selected geometry or material");

    source.cameraFacing = source.preserveParticleOrder = true;
    source.castsShadow = false;
    auto& emitter = source.gpuEmitter.emplace();
    emitter.cycles = .25;
    emitter.motion.particlesPerSource = 4;
    emitter.motion.velocity = {0, 2, 0};
    emitter.motion.lifetime = 2.f;
    Check(preview.SetMeshBatch(source, 1, center, radius) && center == glm::vec3(2, 2, 0) &&
          radius > glm::length(center), "Preview ignored emitter travel or sprite size");
    const auto particles = preview.BuildView(desc);
    const auto& sprite = *particles.GetViews().front().GetScene()->GetPrimitives().front();
    Check(sprite.cameraFacing && sprite.preserveParticleOrder && sprite.gpuEmitter &&
          sprite.gpuEmitter->cycles == emitter.cycles && sprite.DrawInstanceCapacity() == 8,
          "Preview lost GPU particle expansion, ordering or animation phase");
}

static void CheckSceneUpdates(RenderResources& resources, const SceneAsset& geometry, const std::string& assetKey,
                              const RenderTarget& target)
{
    World world("World-to-scene lifecycle", resources);
    world.GetAssetManager().RegisterMeshAsset(assetKey, geometry);
    EntityRegistry& registry = world.GetEntityRegistry();
    const SceneEntity model = registry.CreateEntity("Geometry");
    StaticMeshComponent& mesh = registry.Add<StaticMeshComponent>(model);
    mesh = {StaticMeshComponent::AllSections, assetKey};
    DirectionalLightComponent& light = registry.Add<DirectionalLightComponent>(registry.CreateEntity("Light"));
    light.intensity = 0.5f;
    const SceneEntity lamp = registry.CreateEntity("Lamp");
    registry.Add<PointLightComponent>(lamp).range = 3;
    registry.Add<SpotLightComponent>(lamp).angleDegrees = 30;
    registry.TryGet<TransformComponent>(lamp)->position = {1, 2, 3};
    const Scene& view = world.SyncScene();
    Check(view.GetLights().size() == 3 && view.GetLights()[1].type == RenderLightType::Point &&
          view.GetLights()[1].position == glm::vec3(1, 2, 3) && view.GetLights()[1].range == 3 &&
          view.GetLights()[2].type == RenderLightType::Spot, "Scene did not publish directional, point and spot lights");
    Check(view.GetPrimitives().size() == 1 && view.GetPrimitives().front()->meshBatches.size() == 2 &&
          view.GetLights().front().intensity == 0.5f, "World did not publish one primitive with its visible sections");
    const PrimitiveSceneProxy* proxy = view.GetPrimitives().front();
    Check(world.FindPrimitiveSceneProxy(model) == proxy && !world.FindPrimitiveSceneProxy(lamp), "Incorrect entity proxy lookup");
    CheckBatchPreview(*proxy, target);
    const MeshBatch* stableSection = proxy->meshBatches.data();
    TransformComponent& transform = *registry.TryGet<TransformComponent>(model);
    transform.position = {4, 2, -5};
    transform.rotationDegrees.z = 45.0f;
    world.SyncScene();
    Check(view.GetPrimitives().front() == proxy && proxy->meshBatches.data() == stableSection &&
          proxy->localToWorld == transform.GetRelativeTransform(), "A transform edit rebuilt the proxy or its geometry");
    const SceneEntity parent = registry.CreateEntity("Parent");
    Check(registry.SetParent(model, parent), "Cannot attach the mesh entity");
    registry.TryGet<TransformComponent>(parent)->position = {1, 2, 3};
    world.SyncScene();
    Check(proxy->localToWorld == registry.GetWorldTransform(model) && proxy->meshBatches.data() == stableSection,
          "Parent motion did not update the child's transform in place");
    const auto attachedOrigin = proxy->localToWorld[3];
    Check(registry.DestroyEntity(parent), "Failed to destroy parent");
    world.SyncScene();
    Check(proxy->localToWorld == transform.GetRelativeTransform() && proxy->localToWorld[3] == attachedOrigin,
          "Deleting the parent moved the child proxy");
    const uint64 stableRevision = view.GetRevision();
    const uint64 stableBuilds = view.GetPrimitiveBuildCount();
    world.SyncScene();
    Check(stableRevision == view.GetRevision() && stableBuilds == 1, "Unchanged inputs or a transform rebuilt mesh batches");
    mesh.sectionIndex = 1;
    Check(!world.FindPrimitiveSceneProxy(model), "Section edit exposed stale batches before scene sync");
    world.SyncScene();
    Check(view.GetPrimitives().front() == proxy && proxy->meshBatches.size() == 1 && proxy->meshBatches.front().firstVertex == 3,
          "Changing sections failed to update the existing entity proxy");
    registry.TryGet<VisibilityComponent>(model)->visible = false;
    world.SyncScene();
    Check(view.GetPrimitives().empty() && world.FindPrimitiveSceneProxy(model) == proxy,
          "Hidden entity should remain inspectable but absent from the render list");
    mesh.sectionIndex = 0;
    world.SyncScene();
    Check(view.GetPrimitives().empty() && proxy->meshBatches.size() == 1 && proxy->meshBatches.front().firstVertex == 0,
          "Rebinding a hidden entity left it visible or ignored its new mesh section");
    registry.TryGet<VisibilityComponent>(model)->visible = true;
    world.SyncScene();
    Check(view.GetPrimitives().size() == 1 && view.GetPrimitives().front() == proxy, "Visibility discarded the entity proxy");
    mesh.asset = "Unregistered.glb";
    world.SyncScene();
    Check(view.GetPrimitives().empty(), "Missing mesh asset left an old primitive in the rendering view");
    mesh.asset = assetKey;
    world.SyncScene();
    registry.Remove<StaticMeshComponent>(model);
    world.SyncScene();
    Check(view.GetPrimitives().empty(), "Removing a component left a primitive in the rendering view");
    registry.Add<StaticMeshComponent>(model) = {0, assetKey};
    world.SyncScene();
    registry.DestroyEntity(model);
    world.SyncScene();
    Check(view.GetPrimitives().empty(), "Deleting an entity left a dangling primitive");
    world.ReplacePersistentLevel(EntityRegistry{});
    Check(world.SyncScene().GetLights().empty(), "Replacing the world left its old directional light active");
}

static void CheckNativeTextureViews(RenderBackend& backend, const D3D12GraphicsInterop& graphics)
{
    RenderBackendTextureDesc desc = RenderBackendTextureDesc::CreateTexture2D(4, 4, 1, RenderBackendTextureFormat::R8G8B8A8Unorm);
    desc.flags = RenderBackendTextureCreateFlags::ShaderResource;
    const RenderBackendTextureHandle sampled = backend.CreateTexture(&desc, nullptr, "Sampled texture");
    Check(sampled, "Cannot create sampled texture");
    const int32 index = backend.GetTextureSRVBindlessResourceDescriptorIndex(sampled);
    const UINT stride = graphics.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    const UINT64 heapStart = graphics.resourceHeap->GetGPUDescriptorHandleForHeapStart().ptr;
    Check(index >= 0 && GetD3D12TextureSRV(backend, sampled).ptr == heapStart + UINT64(index) * stride,
          "Native SRV and RHI bindless index refer to different descriptors");
    Check(backend.GetStencilSRVBindlessResourceDescriptorIndex(sampled) < 0, "A color texture exposed a stencil plane");
    backend.DestroyTexture(sampled);
    auto packed = RenderBackendTextureDesc::CreateTexture2D(4, 4, 1, RenderBackendTextureFormat::D32FloatS8Uint,
        RenderBackendTextureClearValue::CreateDepthValue(0.f));
    packed.flags = RenderBackendTextureCreateFlags::ShaderResource | RenderBackendTextureCreateFlags::DepthStencil;
    const auto combined = backend.CreateTexture(&packed, nullptr, "Packed depth and stencil");
    Check(combined, "Cannot allocate a packed depth stencil");
    const int32 zIndex = backend.GetTextureSRVBindlessResourceDescriptorIndex(combined);
    const int32 stencilIndex = backend.GetStencilSRVBindlessResourceDescriptorIndex(combined);
    Check(zIndex >= 0 && stencilIndex >= 0 && zIndex != stencilIndex, "Packed depth and stencil did not expose distinct planes");
    backend.DestroyTexture(combined);

    desc.flags = RenderBackendTextureCreateFlags::RenderTarget;
    desc.initialState = RenderBackendResourceState::RenderTarget;
    const RenderBackendTextureHandle renderOnly = backend.CreateTexture(&desc, nullptr, "Render target without SRV");
    Check(renderOnly, "Cannot create render-only texture");
    Check(backend.GetTextureSRVBindlessResourceDescriptorIndex(renderOnly) < 0 && !GetD3D12TextureSRV(backend, renderOnly).ptr,
          "Render-only texture exposed an SRV");
    Check(backend.GetTextureSRVBindlessResourceDescriptorIndex({}) < 0 && !GetD3D12TextureSRV(backend, {}).ptr,
          "Empty texture handle exposed an SRV");
    backend.DestroyTexture(renderOnly);
}

static void CheckFrameUploads(MikuEngine& engine, Renderer& renderer, uint32 frameCount)
{
    RenderBackend* backend = renderer.GetRenderBackend();
    RenderGraphResourcePool* pool = renderer.GetRenderGraphResourcePool();
    // Wrap the frame ring twice. Each submitted copy must see the value written for its own frame.
    const uint32 samples = 2 * frameCount + 1;
    const RenderBackendBufferDescription desc = RenderBackendBufferDescription::CreateReadback(samples * sizeof(uint32));
    RenderGraphPersistentBuffer* readback = pool->AllocateBuffer(desc, "FrameUploadReadback");
    for (uint32 sample = 0; sample < samples; ++sample)
    {
        Check(engine.BeginFrame(), "Cannot open an upload frame");
        const uint32 value = sample + 1;
        RenderGraph upload(&renderer.GetFrameArena(), pool, nullptr);
        const RenderGraphBufferHandle target = upload.ImportExternalBuffer(readback, "FrameUploadReadback");
        upload.UploadBufferDeferred(target, &value, sizeof(value), RenderGraphSourceDataLifetimeHint::ValidUntilExecution,
                                    sample * sizeof(value));
        RenderBackendCommandList commands(&renderer.GetFrameArena());
        Check(upload.Execute(commands), "Could not record graph upload at requested offset");
        RenderBackendCommandList* list = &commands;
        Check(backend->SubmitCommandLists(&list, 1, {}), "Upload submission failed");
        Check(engine.EndFrame(), "Cannot fence the upload frame");
    }
    const uint64 finished = backend->SignalFrameCompletion();
    Check(finished && backend->WaitForFrameCompletion(finished), "Upload fence failed");
    Check(backend->IsFrameComplete(finished), "Frame fence wait returned before the copies completed");
    void* mapped = nullptr;
    backend->MapBuffer(readback->GetHandle(), &mapped);
    Check(mapped != nullptr, "Cannot map completed upload buffer");
    std::vector<uint32> values(samples);
    std::memcpy(values.data(), mapped, values.size() * sizeof(uint32));
    backend->UnmapBuffer(readback->GetHandle());
    pool->ReleaseBuffer(readback);
    for (uint32 sample = 0; sample < samples; ++sample)
    {
        Check(values[sample] == sample + 1, "A staging upload was overwritten while its frame was in flight");
    }
}

static void MeasurePoseEdits(MikuEngine& engine, World& world, const SceneAsset& asset, const std::string& probe)
{
    if (!asset.skeleton) { Check(probe.empty(), "Selected model has no skeleton"); return; }
    const std::vector<MeshBone>& bones = asset.skeleton->bones;
    std::vector<size_t> affected(bones.size(), 0);
    for (const SkinInfluences& vertex : asset.skinWeights)
    {
        for (int i = 0; i < 4; ++i)
        {
            if (vertex.weights[i] > 0) { ++affected[vertex.joints[i]]; }
        }
    }
    std::vector<size_t> hierarchy = affected;
    for (size_t i = 0; i < bones.size(); ++i)
    {
        for (int parent = bones[i].parent; parent >= 0; parent = bones[parent].parent) { hierarchy[parent] += affected[i]; }
    }
    const size_t broad = std::max_element(hierarchy.begin(), hierarchy.end()) - hierarchy.begin();
    size_t local = broad;
    for (size_t i = 0; i < bones.size(); ++i)
    {
        if (hierarchy[i] && hierarchy[i] < hierarchy[local]) { local = i; }
    }
    EntityRegistry& registry = world.GetEntityRegistry();
    for (SceneEntity entity : registry.GetEntities())
    {
        SkeletalMeshComponent* mesh = registry.TryGet<SkeletalMeshComponent>(entity);
        if (!mesh) { continue; }
        std::vector<std::pair<const char*, size_t>> probes = {{"local", local}, {"broad", broad}};
        if (!probe.empty())
        {
            const std::vector<MeshBone>::const_iterator match = std::find_if(bones.begin(), bones.end(),
                [&](const MeshBone& bone) { return bone.name == probe; });
            Check(match != bones.end(), "Pose probe bone name is absent from the source skeleton");
            probes.emplace_back("selected", match - bones.begin());
        }
        for (const std::pair<const char*, size_t>& test : probes)
        {
            const size_t joint = test.second;
            std::vector<double> samples;
            for (int frame = 0; frame < 28; ++frame)
            {
                Check(engine.BeginFrame(), "Cannot start skeletal pose benchmark frame");
                mesh->boneRotations[bones[joint].name] = {float(frame + 1), 0, 0};
                const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
                glm::vec3 low, high;
                Check(world.GetEntityMeshBounds(entity, low, high) && !world.SyncScene().GetPrimitives().empty(),
                      "Pose drag lost posed bounds or the render proxy");
                const std::chrono::duration<double, std::milli> elapsed = std::chrono::steady_clock::now() - start;
                if (frame >= 4) { samples.push_back(elapsed.count()); }
                Check(engine.EndFrame(), "Cannot finish skeletal pose benchmark frame");
            }
            std::sort(samples.begin(), samples.end());
            MIKU_CORE_INFO("Pose drag [{}] bone={} vertices={} median={:.3f}ms p95={:.3f}ms (bounds + update + submit, 24 samples)",
                           test.first, bones[joint].name, asset.vertices.size(), samples[12], samples[22]);
            mesh->boneRotations.clear();
            world.SyncScene();
        }
        break;
    }
}

static void CheckTextureParameterOverrides(World& world, MeshComponent& mesh, const std::filesystem::path& root,
                                       const std::vector<uint8>& baseline,
                                       const std::function<std::vector<uint8>(const char*)>& capture)
{
    MeshSlotOverrides& fabric = mesh.slotOverrides["Fabric"];
    fabric.visible = false;
    const std::vector<uint8> withoutFabric = capture("model-texture-isolate-slot.png");
    fabric.visible = true;
    Check(withoutFabric != baseline && world.GetAssetManager().RegisterShaderTexture(root, "Jade.png"), "Model texture fixture is missing");

    for (const std::string channel : {"BaseColorMap", "ToonRamp", "SphereMap"})
    {
        const std::string prefix = "model-texture-" + channel;
        fabric.shaderParameters[channel] = {ShaderParameterType::Texture2D, {}, "Jade.png"};
        const std::vector<uint8> changed = capture((prefix + "-changed.png").c_str());
        Check(changed != baseline, "A model texture override did not reach the GPU");
        for (size_t pixel = 0; pixel < baseline.size(); pixel += 4)
        {
            if (std::memcmp(baseline.data() + pixel, withoutFabric.data() + pixel, 4) == 0)
            { Check(std::memcmp(baseline.data() + pixel, changed.data() + pixel, 4) == 0, "Texture edit leaked outside its slot"); }
        }
        fabric.shaderParameters[channel] = {ShaderParameterType::Texture2D, {}, ShaderDefaultWhiteTexture};
        const std::vector<uint8> cleared = capture((prefix + "-cleared.png").c_str());
        Check(cleared != changed, "Clearing a texture left the override bound");
        Check((cleared == baseline) == (channel == "BaseColorMap"),
              "Clear should produce white base color or disable an imported ramp/sphere");
        fabric.shaderParameters.erase(channel);
        Check(capture((prefix + "-restored.png").c_str()) == baseline, "Reset did not restore the imported slot pixels");
    }
    const uint8 transparent[] = {255, 255, 255, 0};
    Check(stbi_write_png((root / "Transparent.png").string().c_str(), 1, 1, 4, transparent, 4) &&
          world.GetAssetManager().RegisterShaderTexture(root, "Transparent.png"), "Cannot register transparent texture");
    fabric.shaderParameters["BaseColorMap"] = {ShaderParameterType::Texture2D, {}, "Transparent.png"};
    Check(capture("model-texture-alpha-cutout.png") == withoutFabric, "Replacing base alpha did not mask both slot sections");
}

static void CheckPostProcessChain(World& world, const std::filesystem::path& root,
                                  const std::function<std::vector<uint8>(const char*)>& capture)
{
    std::ofstream(root / "Chain.hlsl") << R"hlsl(
        // @domain PostProcess
        float TestScale = 1;
        float TestOffset = 0;
        float TestBloom = 0;
        float4 PSMain(VertexOutput input) : SV_Target
        {
            Texture2D<float4> scene = ResourceDescriptorHeap[scenePass.sceneColorTextureIndex];
            if (TestBloom > 0.5)
            {
                if (scenePass.sceneBloomTextureIndex == 0xffffffffu) return 0;
                Texture2D<float4> bloom = ResourceDescriptorHeap[scenePass.sceneBloomTextureIndex];
                if (bloom.Load(int3(0, 0, 0)).r < 0.5) return 0;
            }
            return float4(scene.Load(int3(input.position.xy, 0)).rgb * TestScale + TestOffset, 1);
        }
    )hlsl";
    struct Effect { const char* name; const char* stage; float scale, offset, testBloom; };
    const Effect effects[] = {
        {"Seed.mat", "BeforeBloom", 0.f, 2.f, 0.f},
        {"Reduce.mat", "BeforeTonemapping", .125f, 0.f, 0.f},
        {"Probe.mat", "BeforeTonemapping", .125f, 0.f, 1.f},
        {"White.mat", "ReplacingTonemapper", 0.f, 1.f, 0.f},
        {"Display.mat", "ReplacingTonemapper", .5f, 0.f, 0.f},
        {"Offset.mat", "AfterTonemapping", 1.f, .25f, 0.f},
        {"Gain.mat", "AfterTonemapping", 2.f, 0.f, 0.f}
    };
    auto& assets = world.GetAssetManager();
    for (const auto& effect : effects)
    {
        std::ofstream(root / effect.name) << R"({"version":1,"domain":"PostProcess","shader":"Chain.hlsl","stage":")"
            << effect.stage << R"(","parameters":{"TestScale":)" << effect.scale << R"(,"TestOffset":)" << effect.offset
            << R"(,"TestBloom":)" << effect.testBloom << "}}";
        std::string error;
        const bool loaded = assets.RegisterMaterial(root, effect.name, &error, false, nullptr, MaterialDomain::PostProcess);
        Check(loaded, error.c_str());
    }
    auto& registry = world.GetEntityRegistry();
    const auto entity = registry.CreateEntity("Material chain");
    auto& volume = registry.Add<PostProcessVolumeComponent>(entity);
    volume.unbound = true;
    auto& entries = volume.settings.postProcessMaterials;
    const auto checkColor = [&](const char* name, int expected) {
        const auto pixels = capture(name);
        Check(pixels.size() >= 4, "Missing material-chain pixels");
        for (const size_t offset : {size_t(0), pixels.size() / 8 * 4, pixels.size() - 4})
        {
            for (size_t channel = 0; channel < 3; ++channel)
            { Check(std::abs(int(pixels[offset + channel]) - expected) <= 1, name); }
            Check(pixels[offset + 3] == 255, "Post-process material chain lost alpha");
        }
    };
    // The list is intentionally out of stage order. HDR 2 * 1/8 = .25 before the default gamma conversion.
    entries = {{"Reduce.mat"}, {"Seed.mat"}};
    checkColor("chain-hdr.png", 136);
    entries = {{"White.mat"}, {"Display.mat"}, {"Reduce.mat"}, {"Seed.mat"}};
    checkColor("chain-replacement.png", 32); // Last replacement maps .25 to .125.
    entries[1].blendWeight = .5f;
    checkColor("chain-replacement-half.png", 84); // Crossfade the two display colors (136 and 32).
    volume.settings.bloomIntensity = 1.f;
    entries = {{"Offset.mat", .5f}, {"Display.mat"}, {"Probe.mat"}, {"Gain.mat"}, {"Seed.mat"},
               {"Gain.mat", 1.f, false}, {"Gain.mat", 0.f}};
    checkColor("chain-offset-gain.png", 128); // (.125 + .25 * .5) * 2
    std::swap(entries[0], entries[3]);
    checkColor("chain-gain-offset.png", 96); // .125 * 2 + .25 * .5
    Check(registry.DestroyEntity(entity), "Cannot remove the material chain");
    world.SyncScene();
    for (const auto& effect : effects) { world.DiscardUnusedMaterial(effect.name); }
    Check(!assets.HasShaderAsset("Chain.hlsl"), "Releasing the chain retained its shared shader");
}

static void CheckColorGrading(World& world, const std::filesystem::path& root,
                              const std::function<std::vector<uint8>(const char*)>& capture)
{
    const std::string asset = "ColorGrading.hlsl";
    std::ofstream(root / asset) << R"hlsl(
        // @domain PostProcess
        // @localExposure true
        // @alignLightWrapMask pixelOffsets
        float Red = 0.25;
        float Coverage = 0.5;
        float WrapValue = 0.375;
        float FogValue = 0.25;
        float4 ScreenFogPSMain(VertexOutput input) : SV_Target
        {
            return float4(FogValue.xxx, 0);
        }
        float4 LightWrapSetupPSMain(VertexOutput input) : SV_Target
        {
            Texture2D<float4> scene = ResourceDescriptorHeap[scenePass.sceneColorTextureIndex];
            bool fogged = GetViewUniforms().hasScreenFog && abs(scene.Load(int3(0, 0, 0)).x - FogValue) < 0.002;
            float4 viewport = GetViewUniforms().rasterViewport;
            bool fullView = all(viewport.xy == 0) && all(viewport.zw == GetViewUniforms().viewportSize.xy);
            Texture2D<float4> mask = ResourceDescriptorHeap[scenePass.surfaceMaskTextureIndex];
            uint w, h;
            mask.GetDimensions(w, h);
            uint2 size = uint2(viewport.zw);
            bool offsets = true;
            if (any(uint2(w, h) != size))
            {
                offsets = all(mask.Load(int3(1, 0, 0)).ba == float2(1, 0))
                       && all(mask.Load(int3(0, 1, 0)).ba == float2(0, 1))
                       && all(mask.Load(int3(w - 1, h - 1, 0)).ba == float2((size - 1u) & 1u));
            }
            return fogged && fullView && offsets ? WrapValue.xxxx : 0;
        }
        float4 LightWrapCompositePSMain(VertexOutput input) : SV_Target
        {
            Texture2D<float4> filtered = ResourceDescriptorHeap[scenePass.lightWrapTextureIndex];
            uint width, height;
            filtered.GetDimensions(width, height);
            uint2 expected = (uint2(GetViewUniforms().viewportSize.xy) + 1u) / 2u;
            Texture2D<float2> mask = ResourceDescriptorHeap[scenePass.surfaceMaskTextureIndex];
            uint maskWidth, maskHeight;
            mask.GetDimensions(maskWidth, maskHeight);
            bool complete = all(uint2(width, height) == expected) && all(uint2(maskWidth, maskHeight) == expected * 2u);
            return complete && abs(filtered.Load(int3(0, 0, 0)).x - 0.375) < 0.002 ? 1 : 0;
        }
        float2 LocalExposurePSMain(VertexOutput input) : SV_Target
        {
            Texture2D<float4> color = ResourceDescriptorHeap[scenePass.sceneColorTextureIndex];
            uint width, height;
            color.GetDimensions(width, height);
            uint2 expected = (uint2(GetViewUniforms().viewportSize.xy) + 31u) / 32u;
            // ExposureReducePS is used both before and after a grid dispatch.
            // A stale pipeline cache leaves the second reduction black.
            float3 sum = 0;
            for (uint y = 0; y < height; ++y)
                for (uint x = 0; x < width; ++x)
                    sum += color.Load(int3(x, y, 0)).rgb;
            return float2(all(sum > 0) ? 0.25 : 0, all(uint2(width, height) == expected) ? Coverage : 0);
        }
        float4 ColorGradingPSMain(VertexOutput input) : SV_Target
        {
            return float4(Red, input.position.x / 1024, input.position.y / 32, 1);
        }
        float4 PSMain(VertexOutput input) : SV_Target
        {
            Texture2D<float4> grade = ResourceDescriptorHeap[scenePass.colorGradingTextureIndex];
            Texture2D<float2> filtered = ResourceDescriptorHeap[scenePass.logLuminanceTextureIndex];
            float2 test = filtered.Load(int3(0, 0, 0));
            return abs(test.x - 0.25) < 0.002 && abs(test.y - 0.5) < 0.002 ? grade.Load(int3(1023, 31, 0)) : 0;
        }
    )hlsl";
    std::string error;
    auto& assets = world.GetAssetManager();
    const std::string material = "ColorGrading.mat";
    const auto writeGrade = [&](const char* stage, float red) {
        std::ofstream(root / material) << R"({"version":1,"domain":"PostProcess","shader":"ColorGrading.hlsl","stage":")"
            << stage << R"(","parameters":{"Red":)" << red << "}}";
    };
    const auto loadGrade = [&](bool reload) {
        return assets.RegisterMaterial(root, material, &error, reload, nullptr, MaterialDomain::PostProcess);
    };
    Check(!assets.RegisterShaderAsset(root, asset, &error), "Post process shader entered a mesh slot");
    std::ofstream(root / material) << R"({"version":1,"domain":"PostProcess","shader":"Toon.hlsl"})";
    Check(!loadGrade(false) && !assets.FindMaterial(material), "Surface shader entered a post-process material");
    writeGrade("UnknownStage", .25f);
    Check(!loadGrade(false) && !assets.FindMaterial(material), "Accepted an unknown post-process stage");
    writeGrade("BeforeBloom", .25f);
    Check(!loadGrade(false) && !assets.FindMaterial(material) && !assets.HasShaderAsset(asset),
          "View-wide fog and light wrap entered an ordinary material stage or retained their failed shader");
    writeGrade("ReplacingTonemapper", .25f);
    Check(!assets.RegisterMaterial(root, material), "Post-process material entered a mesh slot");
    const bool loaded = loadGrade(false);
    Check(loaded, error.c_str());
    Check(!assets.RegisterMaterial(root, material) && !assets.RegisterShaderAsset(root, asset),
          "Cached post-process material or shader entered a mesh slot");
    auto& registry = world.GetEntityRegistry();
    const SceneEntity gradingVolume = registry.CreateEntity("Grade");
    auto& volume = registry.Add<PostProcessVolumeComponent>(gradingVolume);
    volume.unbound = true;
    auto& settings = volume.settings;
    settings.postProcessMaterials = {{material}};
    const auto first = capture("grading-first.png");
    writeGrade("AfterTonemapping", .75f);
    Check(!loadGrade(true) && capture("grading-rejected.png") == first, "Failed reload replaced a post-process material");
    writeGrade("ReplacingTonemapper", .75f);
    const bool reloaded = loadGrade(true);
    Check(reloaded, error.c_str());
    const auto second = capture("grading-second.png");
    Check(first.size() >= 4 && first.size() == second.size() && first[0] == 64 && second[0] == 191 &&
          first[1] == 255 && first[2] == 251 && second[3] == 255,
          "Post processing did not sample the current frame's 32-cube grading strip");
    volume.enabled = false;
    Check(capture("grading-disabled.png") != second, "Disabling the volume retained the grading pass");
    // Freeze a new resource version into a view, then delete its volume before submission.
    volume.enabled = true;
    const bool shaderReloaded = assets.RegisterShaderAsset(root, asset, &error, true, nullptr, ShaderTarget::PostProcess);
    Check(shaderReloaded, error.c_str());
    world.SyncScene();
    auto& engine = *MikuEngine::GetInstance();
    auto& renderer = *engine.GetSubsystem<Renderer>();
    RenderTarget target;
    Check(engine.BeginFrame() && renderer.ResizeSceneTarget(target, 128, 128, "FrozenGrade"), "Cannot prepare frozen view");
    std::weak_ptr<const ShaderResource> submitted;
    {
        SceneViewDescription desc;
        desc.SetRenderTarget(target);
        auto family = world.BuildViewFamily({desc});
        Check(family.IsValid(), "Cannot build grading view");
        const auto* tonemapper = family.GetViews().front().GetReplacingTonemapper();
        Check(tonemapper && tonemapper->bindings.shader, "Frozen view lost its post-process material");
        submitted = tonemapper->bindings.shader;
        world.DiscardUnusedMaterial(material);
        Check(assets.FindMaterial(material) && assets.HasShaderAsset(asset), "Discarded a live volume material");
        Check(registry.DestroyEntity(gradingVolume), "Cannot remove grading volume");
        world.SyncScene();
        world.DiscardUnusedMaterial(material);
        const auto next = world.BuildViewFamily({desc});
        Check(!assets.FindMaterial(material) && !assets.HasShaderAsset(asset) && world.ResolvePostProcess({}).postProcessMaterials.empty() &&
              next.IsValid() && next.GetViews().front().GetPostProcessSettings().materials.empty(),
              "Deleting the volume retained the grading pass on a new view");
        Check(family.IsValid() && renderer.RenderViewFamily(family), "Editing a volume invalidated a frozen view");
    }
    Check(!submitted.expired(), "The view released the submitted shader before frame completion");
    void* pixels = nullptr;
    renderer.GetRenderBackend()->GetTextureReadbackData(target.GetHandle(), &pixels, RenderBackendResourceState::ShaderResource);
    Check(pixels && static_cast<const uint8*>(pixels)[0] == second[0], "A submitted view read the deleted volume");
    Check(engine.EndFrame(), "Cannot fence the frozen grading view");
    std::cout << "Verified immutable view settings and in-flight shader retention.\n";
}

static void CheckShaderCacheRecovery(const std::filesystem::path& output)
{
    namespace fs = std::filesystem;
    const auto root = output / "CacheTest" / "Content";
    Check(fs::create_directories(root), "Shader cache test requires a fresh directory");
    const auto source = root / "MultiEntry.hlsl";
    std::ofstream(source) << R"hlsl(
        float Amount = 0.5;
        float Cutoff = 0.2;
        float4 PSMain(VertexOutput input) : SV_Target { return SurfaceOutput(Amount.xxx, 1); }
        void ShadowDepthPSMain(VertexOutput input) { clip(input.uv.x - Cutoff); }
    )hlsl";
    std::string error;
    const auto asset = ShaderAsset::Load(source, &error);
    Check(asset.has_value(), error.c_str());
    ShaderParameterUsage color, shadow;
    const auto before = GetShaderCompilationCount();
    ShaderAssetCompiler compiler(*asset, root, {});
    const auto primary = compiler.CompilePixel(asset->entry, color, &error);
    const auto depth = compiler.CompilePixel("ShadowDepthPSMain", shadow, &error);
    Check(!primary.empty() && !depth.empty(), error.c_str());
    const auto cache = root.parent_path() / "Saved" / "ShaderCache";
    Check(primary.parent_path() == cache && depth.parent_path() == cache && primary != depth,
          "Unexpected cache paths for independent entries");
    Check(GetShaderCompilationCount() == before + 2 && color.mask != shadow.mask && !color.mask.empty(),
          "Color and shadow entries must reflect their own parameters");
    const auto checkCache = [&](uint64 expected) {
        ShaderAssetCompiler next(*asset, root, {});
        ShaderParameterUsage usage;
        Check(next.CompilePixel(asset->entry, usage, &error) == primary && usage.mask == color.mask,
              "Failed to read or restore color shader");
        Check(next.CompilePixel("ShadowDepthPSMain", usage, &error) == depth && usage.mask == shadow.mask,
              "Failed to read or restore shadow shader");
        Check(GetShaderCompilationCount() == before + expected, "Unexpected shader cache misses");
    };
    checkCache(2);
    const auto originalSize = fs::file_size(primary);
    fs::resize_file(primary, 40);
    checkCache(3);
    Check(fs::file_size(primary) == originalSize, "Truncated DXIL was not restored");
    auto bindings = depth;
    std::ofstream(bindings.replace_extension(".bindings"), std::ios::binary) << std::string(shadow.mask.size(), 'X');
    checkCache(4);
    checkCache(4);
}

static void CheckGBufferShader(MikuEngine& engine, Renderer& renderer, const std::filesystem::path& output)
{
    const auto root = std::filesystem::absolute(output / "GBuffer" / "Content");
    std::filesystem::create_directories(root);
    World world("G-buffer", renderer.GetResources());
    auto& assets = world.GetAssetManager();
    const std::string key = "GBufferEntry.hlsl";
    const auto source = root / key;
    const char* forward = R"hlsl(
        float4 PSMain(VertexOutput v) : SV_Target
        {
            if (draw.isSky) { return float4(0, 0, 1, 1); }
            return float4(scenePass.cartoonPass == CartoonBasePass ? 0.25 : 1, 0, 0, 1);
        }
    )hlsl";
    const char* deferred = R"hlsl(
        #include "GBuffer.hlsli"
        float GBufferOnly = 0.25;
        float UseProbe = 0;
        float3 ProbeScale = float3(1, 1, 1);
        float Gate = 1; // @primitiveData
        float GetMaterialCoverage(VertexOutput v) { return Gate - 0.5; }
        GBufferOutput GBufferPSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace)
        {
            return EncodeGBuffer(Input, FrontFace ? Input.normal : -Input.normal, float3(0, GBufferOnly, 0),
                                 0, 1, Input.tangent.xyz, 0, 1, UseProbe > 0 ? GBufferPearl : GBufferDefaultLit, 0);
        }
    )hlsl";
    std::ofstream(source) << deferred << forward;
    std::string error;
    const bool loaded = assets.RegisterShaderAsset(root, key, &error);
    Check(loaded, error.c_str());
    const auto find = [&] { return assets.FindShader(key, ShaderTarget::Surface); };
    auto program = find();
    const auto* field = program ? program->layout.Find("GBufferOnly") : nullptr;
    Check(field && field->usedByEntry && program->layout.hasGBufferEntry && program->gBuffer &&
          program->gBuffer->GetUsage().Uses(field->byteOffset) && !program->primary->GetUsage().Uses(field->byteOffset),
          "G-buffer parameter usage was lost or leaked into the forward pass");
    const auto* probe = program->layout.Find("ProbeScale");
    Check(probe && probe->usedByEntry && !program->primary->GetUsage().Uses(probe->byteOffset) &&
          !program->gBuffer->GetUsage().Uses(probe->byteOffset), "A lighting-only parameter was filtered out");
    const auto compiles = GetShaderCompilationCount();
    const std::weak_ptr<const CompiledShader> cached = program->gBuffer;
    Check(assets.RegisterShaderAsset(root, key, &error, true) && GetShaderCompilationCount() == compiles &&
          find()->gBuffer == program->gBuffer, "Reload did not reuse the G-buffer program");
    program = find();
    std::ofstream(source) << forward << "float4 GBufferPSMain(VertexOutput v) : SV_Target { return 0; }\n";
    Check(!assets.RegisterShaderAsset(root, key, &error, true) && error.find("GBufferPSMain") != std::string::npos &&
          find() == program, "An incomplete G-buffer replaced the working shader");
    std::ofstream(source) << forward;
    Check(assets.RegisterShaderAsset(root, key, &error, true) && !find()->gBuffer && !find()->layout.hasGBufferEntry &&
          !cached.expired(), "Reload did not isolate the forward-only version from the old program");
    program.reset();
    Check(cached.expired(), "The shader cache kept a released G-buffer entry alive");

    // Reuse one triangle for all passes. The forward foreground opts out of the depth prepass.
    const std::string layer = "CartoonEntry.hlsl";
    std::ofstream(root / layer) << "// @gbuffer Layer\n" << deferred << forward;
    SceneAsset asset{};
    asset.contentRoot = root;
    asset.vertices = {{{-1, -1, 0}, {0, 0, 1}, {}}, {{1, -1, 0}, {0, 0, 1}, {}}, {{0, 1, 0}, {0, 0, 1}, {}}};
    asset.sections = {{0, 3, 0, "Depth"}, {0, 3, 1, "Stencil"}, {0, 3, 2, "Forward"}, {0, 3, 3, "Cartoon"}};
    asset.slots = {{"Depth", {}}, {"Stencil", {}}, {"Forward", {}}, {"Cartoon", {}}};
    for (auto& slot : asset.slots) { slot.material.shader = key; }
    asset.slots[1].material.renderState.prepassStencilReference = 1;
    asset.slots[2].material.renderState.depthPrepass = false;
    auto& cartoon = asset.slots[3].material;
    cartoon.shader = layer;
    cartoon.renderState.isolatedLayer = true;
    cartoon.renderState.layerStencilMask = 8;
    cartoon.renderState.prepassStencilReference = 8;
    // A forward-only cartoon slot does not write any deferred lighting under its layer.
    asset.sections.push_back({0, 3, 4, "CartoonOnly"});
    asset.slots.push_back({"CartoonOnly", {}});
    asset.slots.back().material.shader = key;
    asset.slots.back().material.renderState = asset.slots[3].material.renderState;
    const std::string model = "Triangle.gltf";
    Check(assets.RegisterMeshAsset(model, asset), "Cannot register G-buffer test geometry");
    auto& registry = world.GetEntityRegistry();
    auto& settings = registry.Add<WorldEnvironmentComponent>(registry.CreateEntity("HDR")).settings;
    settings.sceneColor = SceneColorFormat::RGBA16Float;
    settings.clearColor = glm::vec3(0.f);
    const auto back = registry.CreateEntity("Deferred");
    const auto front = registry.CreateEntity("Forward");
    const auto sky = registry.CreateEntity("Sky");
    registry.Add<StaticMeshComponent>(back) = {0, model};
    registry.Add<StaticMeshComponent>(front) = {2, model};
    registry.Add<StaticMeshComponent>(sky) = {0, model};
    registry.GetMesh(sky)->isSky = true;
    registry.TryGet<TransformComponent>(sky)->scale = glm::vec3(3.f);
    auto& forwardZ = registry.TryGet<TransformComponent>(front)->position.z;
    forwardZ = -.5f;
    RenderTarget target;
    const auto center = [&](SceneViewEnvironment environment = SceneViewEnvironment::None) {
        constexpr uint32 size = 64;
        Check(engine.BeginFrame() && renderer.ResizeSceneTarget(target, size, size, "GBufferSmoke"), "Cannot prepare G-buffer target");
        world.SyncScene();
        SceneViewDescription desc{};
        desc.cameraPosition = {0, 0, 3};
        desc.orthographicHeight = 2.f;
        desc.environment = environment;
        desc.SetRenderTarget(target);
        auto family = world.BuildViewFamily({desc});
        Check(family.IsValid() && family.GetViews().front().UsesHdr() && renderer.RenderViewFamily(family),
              "Cannot render the HDR G-buffer view");
        void* data = nullptr;
        renderer.GetRenderBackend()->GetTextureReadbackData(target.GetHandle(), &data, RenderBackendResourceState::ShaderResource);
        Check(data != nullptr, "Cannot read back G-buffer lighting");
        // The left edge of this row is covered only by sky. Later passes must load its scene color.
        const auto* row = static_cast<const uint8*>(data) + size / 2 * size * 4;
        const auto* background = row + size / 8 * 4;
        Check(background[0] == 0 && background[1] == 0 && background[2] == 255 && background[3] == 255,
              "Sky color was cleared or overwritten outside the shaded surface");
        const auto* pixel = row + size / 2 * 4;
        const std::array<uint8, 4> color{pixel[0], pixel[1], pixel[2], pixel[3]};
        Check(engine.EndFrame(), "Cannot fence G-buffer view");
        return color;
    };
    const std::array<uint8, 4> red{255, 0, 0, 255};
    Check(center() == red, "The forward-only shader did not draw red");
    std::ofstream(source) << deferred << forward;
    Check(assets.RegisterShaderAsset(root, key, &error, true), "Cannot restore the G-buffer entry on a live mesh");
    const auto restored = GetShaderCompilationCount();
    for (uint32 section : {0u, 1u})
    {
        // Exercise both a shared D32 DSV/SRV and a D32S8 DSV with a separate sampled depth snapshot.
        auto& mesh = *registry.GetMesh(back);
        mesh.sectionIndex = section;
        mesh.slotOverrides.clear();
        const auto green = center();
        // With no lights, the default profile applies 0.65 ambient before display gamma.
        Check(green[0] == 0 && green[1] >= 109 && green[1] <= 114 && green[2] == 0 && green[3] == 255,
              "The G-buffer base color or default lighting did not reach the display");
        mesh.slotOverrides[asset.slots[section].name].shaderParameters["GBufferOnly"] = {ShaderParameterType::Float, {1.f}};
        const auto bright = center();
        Check(bright[0] == 0 && bright[1] >= 208 && bright[1] <= 212 && bright[2] == 0,
              "A G-buffer-only material edit did not reach its pixel");
        forwardZ = .5f;
        Check(center() == red, "Deferred lighting overwrote a nearer forward surface without a prepass");
        forwardZ = -.5f;
        Check(center() == bright, "A distant forward surface occluded deferred lighting");
        mesh.primitiveData["Gate"] = {ShaderParameterType::Float, {0.f}};
        Check(center() == red, "A clipped G-buffer pixel still obscured the forward surface");
        mesh.primitiveData.clear();
        // The pearl profile has no direct light in this scene. Only the deferred probe pass can contribute.
        auto& overrides = mesh.slotOverrides[asset.slots[section].name].shaderParameters;
        overrides["UseProbe"] = {ShaderParameterType::Float, {1.f}};
        const auto irradiance = center();
        Check(irradiance[0] == 0 && irradiance[1] > 16 && irradiance[1] < bright[1] && irradiance[2] == 0,
              "The deferred probe contribution did not reach the display");
        overrides["ProbeScale"] = {ShaderParameterType::Float3, {0.f, 0.f, 0.f}};
        Check(center()[1] == 0, "A probe-only material edit did not reach the deferred pass");
    }
    auto& character = *registry.GetMesh(back);
    character.sectionIndex = 3;
    character.slotOverrides.clear();
    const auto composite = center();
    // The isolated layer contributes 0.25 red exactly once, on top of the lit green surface.
    Check(composite[0] >= 134 && composite[0] <= 138 && composite[1] >= 109 && composite[1] <= 114 && composite[2] == 0,
          "Cartoon composite lost or duplicated the isolated color or the underlying deferred lighting");
    character.slotOverrides["Cartoon"].shaderParameters["UseProbe"] = {ShaderParameterType::Float, {1.f}};
    const auto reflected = center();
    Check(reflected[0] == composite[0] && reflected[1] > 16 && reflected[1] < composite[1] && reflected[2] == 0,
          "Deferred reflections did not combine with the isolated cartoon color");
    forwardZ = .5f;
    Check(center() == red, "Cartoon color or deferred reflections leaked over the nearer forward surface");
    Check(GetShaderCompilationCount() == restored, "G-buffer parameter or depth state edits recompiled the shader");
    forwardZ = -.5f;
    character.sectionIndex = 4;
    character.slotOverrides.clear();
    const auto isolated = center();
    Check(isolated[0] >= 134 && isolated[0] <= 138 && isolated[1] == 0 && isolated[2] == 0,
          "An isolated cartoon surface must receive only its own color");
    Check(center(SceneViewEnvironment::Studio) == isolated,
          "Studio background leaked through the isolated cartoon surface");
}

static void CheckCustomSurfaceParameters(World& world, MeshComponent& mesh, const std::filesystem::path& root,
                                         const std::function<std::vector<uint8>(const char*)>& capture)
{
    const std::string shader = "Parameterized.hlsl";
    const auto source = root / shader;
    const auto writeShader = [&](bool glow) {
        std::ofstream program(source);
        program << "// @domain Surface\nfloat Progress = 1.0;\nTexture2D Mask;\nTexture2D ColorInput; // @srgb\n";
        if (glow) { program << "float GlowStrength = 0.15;\n"; }
        program << "float4 PSMain(VertexOutput input) : SV_Target {\n"
                   "    float3 result = Mask.Sample(linearWrap, input.uv).rgb * Progress;\n";
        if (glow) { program << "    result += GlowStrength;\n"; }
        program << "    return SurfaceOutput(result, ColorInput.Sample(linearWrap, input.uv).a);\n}\n";
    };
    writeShader(false);
    auto& assets = world.GetAssetManager();
    const std::string copperMaterial = "Copper.mat", jadeMaterial = "Jade.mat";
    const auto writeMaterial = [&](const std::string& name, const std::string& mask) {
        std::ofstream(root / name) << R"({"version":1,"shader":"Parameterized.hlsl","doubleSided":true,"parameters":{"Mask":")"
                                   << mask << R"("}})";
    };
    writeMaterial(copperMaterial, "Copper.png");
    writeMaterial(jadeMaterial, "Jade.png");
    Check(assets.RegisterMaterial(root, copperMaterial) && assets.RegisterMaterial(root, jadeMaterial) &&
          mesh.SetSlotMaterial("Fabric", copperMaterial) && mesh.SetSlotMaterial("Fabric [2]", jadeMaterial),
          "Failed to assign two materials sharing a parameterized shader");
    const std::vector<uint8> original = capture("parameters-original.png");
    const ShaderParameterValue dim{ShaderParameterType::Float, {.25f}, {}};
    mesh.slotOverrides["Fabric"].shaderParameters["Progress"] = dim;
    const std::vector<uint8> numeric = capture("parameters-scalar.png");
    mesh.slotOverrides["Fabric"].shaderParameters.clear();
    mesh.slotOverrides["Fabric [2]"].shaderParameters["Mask"] = {ShaderParameterType::Texture2D, {}, "Copper.png"};
    const std::vector<uint8> texture = capture("parameters-texture.png");
    mesh.slotOverrides["Fabric"].shaderParameters["Progress"] = dim;
    const std::vector<uint8> combined = capture("parameters-combined.png");
    size_t numericPixels = 0, texturePixels = 0;
    for (size_t pixel = 0; pixel < original.size(); pixel += 4)
    {
        const bool numericChanged = std::memcmp(original.data() + pixel, numeric.data() + pixel, 4) != 0;
        const bool textureChanged = std::memcmp(original.data() + pixel, texture.data() + pixel, 4) != 0;
        Check(!(numericChanged && textureChanged), "A shader parameter override leaked into the other slot");
        const std::vector<uint8>& expected = numericChanged ? numeric : texture;
        Check(std::memcmp(combined.data() + pixel, expected.data() + pixel, 4) == 0,
              "Two surface inputs did not compose correctly in one frame");
        numericPixels += numericChanged;
        texturePixels += textureChanged;
    }
    Check(numericPixels > 0 && texturePixels > 0, "A declared scalar or texture failed to reach the GPU");

    const std::string shadowed = "Shadowed.hlsl";
    std::ofstream(root / shadowed) << R"hlsl(
        // @domain Surface
        float Progress = 1.0;
        Texture2D Mask;
        float4 PSMain(VertexOutput input) : SV_Target
        {
            return SurfaceOutput(Mask.Sample(linearWrap, input.uv).rgb * Progress, 1);
        }
        void ShadowDepthPSMain(VertexOutput input)
        {
            clip(Mask.Sample(linearWrap, input.uv).r - Progress);
        }
    )hlsl";
    std::string error;
    const bool registered = assets.RegisterShaderAsset(root, shadowed, &error);
    Check(registered, error.c_str());
    for (const auto* slot : {"Fabric", "Fabric [2]"})
    {
        Check(mesh.SetSlotShader(slot, shadowed) && mesh.slotOverrides.at(slot).shaderParameters.empty(),
              "Changing shaders retained parameters from a different program");
    }
    const auto shadowDefaults = capture("parameters-shadow-defaults.png");
    Check(shadowDefaults != combined && shadowDefaults != original, "Shader swap inherited the previous material's textures");
    for (const auto* slot : {"Fabric", "Fabric [2]"})
    { mesh.slotOverrides.at(slot).shaderParameters["Mask"] = {ShaderParameterType::Texture2D, {}, "Copper.png"}; }
    mesh.slotOverrides.at("Fabric").shaderParameters["Progress"] = dim;
    Check(capture("parameters-shadowed.png") == combined, "Explicit shader edits did not reproduce both independent inputs");
    const auto hasShadowEntry = [&] {
        const auto& program = world.SyncScene().GetPrimitives().front()->meshBatches[2].surface->parameters.shader;
        return program && program->shadowDepth && program->shadowDepth->GetHandle();
    };
    Check(hasShadowEntry(), "A custom shadow depth entry was not published to the mesh");
    for (const auto* slot : {"Fabric", "Fabric [2]"}) { mesh.SetSlotShader(slot, {}); }
    world.DiscardUnusedShaderAsset(shadowed);
    Check(capture("parameters-restored.png") == original, "Resetting the shader did not restore both material defaults");
    Check(!hasShadowEntry(), "Replacing a surface left its custom shadow program active");

    mesh.slotOverrides["Fabric [2]"].shaderParameters["Mask"] = {ShaderParameterType::Texture2D, {}, ShaderDefaultWhiteTexture};
    Check(capture("parameters-white.png") != original, "The built-in white texture did not override a model texture");
    const uint8 gray[] = {128, 128, 128, 255};
    const std::filesystem::path grayFile = root / "Gray.png";
    Check(stbi_write_png(grayFile.string().c_str(), 1, 1, 4, gray, 4) &&
          world.GetAssetManager().RegisterShaderTexture(root, "Gray.png"), "Could not register the mid-gray mask");
    mesh.slotOverrides["Fabric [2]"].shaderParameters["Progress"] = {ShaderParameterType::Float, {128.f / 255.f}, {}};
    const std::vector<uint8> referenceGray = capture("parameters-half-white.png");
    mesh.slotOverrides["Fabric [2]"].shaderParameters.erase("Progress");
    mesh.slotOverrides["Fabric [2]"].shaderParameters["Mask"].resourceKey = "Gray.png";
    Check(capture("parameters-gray.png") == referenceGray, "Mid-gray data texture was not sampled as 128/255");
    mesh.slotOverrides["Fabric [2]"].shaderParameters.clear();
    world.DiscardUnusedShaderResource("Gray.png");
    MeshSlotOverrides& dualView = mesh.slotOverrides["Fabric [2]"];
    dualView.shaderParameters["ColorInput"] = {ShaderParameterType::Texture2D, {}, "Jade.png"};
    const MeshBatch& dualBatch = world.SyncScene().GetPrimitives().front()->meshBatches[2];
    Check(dualBatch.surface->parameters.textures.size() == 2 &&
          dualBatch.surface->parameters.textures.back().owner->view->GetDesc().format == RenderBackendTextureFormat::R8G8B8A8UnormSrgb &&
          dualBatch.surface->parameters.textures.front().owner->view->GetDesc().format == RenderBackendTextureFormat::R8G8B8A8Unorm,
          "The same asset lost its separate color and data views");
    const std::filesystem::path copper = root / "Copper.png", jade = root / "Jade.png";
    const std::filesystem::path backup = root / "Jade-original.png";
    std::filesystem::copy_file(jade, backup, std::filesystem::copy_options::overwrite_existing);
    std::filesystem::copy_file(copper, jade, std::filesystem::copy_options::overwrite_existing);
    Check(world.GetAssetManager().ReloadResource(root, "Jade.png") && capture("parameters-reloaded-texture.png") == texture,
          "Texture reload did not update every draw using the old descriptor");
    const MeshBatch& reloaded = world.SyncScene().GetPrimitives().front()->meshBatches[2];
    Check(reloaded.surface->parameters.textures.size() == 2, "Texture reload lost the color or data view");
    RenderGraphPersistentTexture* workingColor = reloaded.surface->parameters.textures.back().owner->view;
    RenderGraphPersistentTexture* workingData = reloaded.surface->parameters.textures.front().owner->view;
    std::ofstream(jade, std::ios::binary) << "invalid image";
    Check(!world.GetAssetManager().ReloadResource(root, "Jade.png", &error) && !error.empty() &&
          capture("parameters-failed-texture.png") == texture, "A failed texture reload replaced the working descriptor");
    const MeshBatch& preserved = world.SyncScene().GetPrimitives().front()->meshBatches[2];
    Check(preserved.surface->parameters.textures.size() == 2 && preserved.surface->parameters.textures.back().owner->view == workingColor &&
          preserved.surface->parameters.textures.front().owner->view == workingData,
          "A failed reload partially replaced the color or data view");
    std::filesystem::copy_file(backup, jade, std::filesystem::copy_options::overwrite_existing);
    Check(world.GetAssetManager().RegisterShaderTexture(root, "Jade.png", nullptr, true) && capture("parameters-original-texture.png") == original,
          "Restoring the texture did not restore its sampled pixels");
    std::ofstream(source) << "invalid hlsl";
    Check(!world.GetAssetManager().RegisterShaderAsset(root, shader, &error, true) && !error.empty() &&
          capture("parameters-failed-reload.png") == original, "A failed shader reload replaced the active program");
    writeShader(true);
    Check(world.GetAssetManager().RegisterShaderAsset(root, shader, &error, true) &&
          capture("parameters-extended.png") != original, "A newly declared shader parameter had no effect");
    for (auto& entry : mesh.slotOverrides) { entry.second.shaderParameters["GlowStrength"] = {ShaderParameterType::Float, {0.f}, {}}; }
    Check(capture("parameters-zero-glow.png") == original, "New slot scalar did not override the shader default");
    mesh.slotOverrides.clear();
    mesh.SetSlotMaterial("Fabric", copperMaterial);
    mesh.SetSlotMaterial("Fabric [2]", copperMaterial);
    const auto shared = capture("material-shared.png");
    writeMaterial(copperMaterial, "Missing.png");
    Check(!assets.RegisterMaterial(root, copperMaterial, &error, true) && !error.empty() &&
          capture("material-failed-reload.png") == shared, "Failed reimport replaced a shared material");
    writeMaterial(copperMaterial, "Jade.png");
    Check(assets.RegisterMaterial(root, copperMaterial, &error, true) &&
          capture("material-reloaded.png") != shared, "Material reimport did not refresh the rendered surface");
    const auto& batches = world.SyncScene().GetPrimitives().front()->meshBatches;
    Check(batches[0].surface == batches[1].surface && batches[0].surface == batches[2].surface,
          "Slots with identical material bindings did not share the refreshed surface");
    mesh.slotOverrides.clear();
    world.DiscardUnusedMaterial(copperMaterial);
    world.DiscardUnusedMaterial(jadeMaterial);
    Check(!assets.FindMaterial(copperMaterial) && !assets.FindMaterial(jadeMaterial) && !assets.HasShaderAsset(shader),
          "Discarding both materials retained an unused shader");
}

static void CheckBoneInputs(World& world, SkeletalMeshComponent& mesh, const std::filesystem::path& root,
                            const std::function<std::vector<uint8>(const char*)>& capture)
{
    const std::string shader = "JointOrientation.hlsl";
    std::ofstream(root / shader) << R"hlsl(
        // @domain Surface
        float4 JointOrientation = float4(0, 0, 0, 1); // @primitiveData
        float4 JointPosition = float4(0, 0, 0, 0); // @primitiveData
        float4 PSMain(VertexOutput input) : SV_Target
        {
            return SurfaceOutput(abs(JointOrientation.xyz) + abs(JointPosition.xyz) * JointPosition.w, 1);
        }
    )hlsl";
    std::string error;
    const bool loaded = world.GetAssetManager().RegisterShaderAsset(root, shader, &error);
    Check(loaded, error.c_str());
    mesh.SetSlotShader("Fabric", shader);
    mesh.boneRotations["Tip"] = {0, 0, 90};
    const auto unbound = capture("joint-unbound.png");
    mesh.boneRotationInputs["JointOrientation"] = "Tip";
    const auto bound = capture("joint-bound.png");
    Check(bound != unbound, "A joint input failed to shade the same geometry differently");
    const auto checkInputs = [&](float degrees, glm::vec4 expectedPosition) {
        const auto* proxy = world.SyncScene().GetPrimitives().front();
        for (const auto& batch : proxy->meshBatches)
        {
            if (batch.sectionIndex == 2) { continue; } // This material has no joint inputs.
            const auto& words = batch.meshInputs.words;
            Check(words.size() >= 8, "Missing primitive quaternion or position");
            glm::vec4 rotation, position;
            std::memcpy(&rotation.x, words.data(), 4 * sizeof(float));
            std::memcpy(&position.x, words.data() + 4, 4 * sizeof(float));
            const float angle = glm::radians(degrees * .5f);
            Check(glm::distance(rotation, glm::vec4(0, 0, std::sin(angle), std::cos(angle))) < 1.e-5f,
                  "A primitive rotation lost its parent transform or bind offset");
            Check(glm::distance(position, expectedPosition) < 1.e-5f, "Wrong model-space joint position or validity flag");
        }
    };
    const glm::vec4 tip(.12f, 0, 0, 1);
    checkInputs(90, glm::vec4(0));
    mesh.bonePositionInputs["JointPosition"] = "Tip";
    checkInputs(90, tip);
    Check(capture("joint-position.png") != bound, "A bone position did not affect the shader");
    const auto builds = world.GetScene().GetPrimitiveBuildCount();
    mesh.boneRotations["Base"] = {0, 0, 15};
    mesh.boneRotations["Tip"] = {0, 0, 30};
    const float parentAngle = glm::radians(15.f);
    checkInputs(45, {.12f * std::cos(parentAngle), .12f * std::sin(parentAngle), 0, 1});
    Check(world.GetScene().GetPrimitiveBuildCount() == builds, "Updating a shader joint rebuilt mesh batches");
    mesh.boneRotations = {{"Tip", {0, 0, 90}}};
    checkInputs(90, tip);
    mesh.boneRotationInputs["JointOrientation"] = "Base";
    checkInputs(0, tip);
    mesh.boneRotationInputs["JointOrientation"] = "Tip";
    mesh.bonePositionInputs["JointPosition"] = "Base";
    checkInputs(90, {0, 0, 0, 1});
    mesh.bonePositionInputs["JointPosition"] = "Missing";
    checkInputs(90, glm::vec4(0));
    mesh.bonePositionInputs["JointPosition"] = "Tip";
    checkInputs(90, tip);
    mesh.bonePositionInputs.clear();
    checkInputs(90, glm::vec4(0));
    mesh.boneRotationInputs.clear();
    Check(capture("joint-reset.png") == unbound, "Clearing a bone input left a stale shader value");
    mesh.boneRotations.clear();
    mesh.bonePositionInputs["JointPosition"] = "Tip";
    checkInputs(0, tip);
    mesh.bonePositionInputs.clear();
    mesh.slotOverrides.clear();
    world.DiscardUnusedShaderAsset(shader);
}

static void CheckMaterialSlotsAndSkin(RenderResources& resources, World& world, const std::filesystem::path& root, glm::vec3 center, float size, const std::filesystem::path& output,
                                      const std::function<std::vector<uint8>(const char*)>& capture)
{
    SceneAsset asset{};
    asset.name = "Segmented rig";
    asset.contentRoot = std::filesystem::absolute(output / "RigShaders");
    std::filesystem::create_directories(asset.contentRoot);
    const std::string toon = "Toon.hlsl", lit = "Lit.hlsl", unlit = "Unlit.hlsl";
    for (const auto& name : {toon, lit, unlit})
    { std::filesystem::copy_file(root / "Source/MikuEditor/Content/Shaders/Surfaces" / name, asset.contentRoot / name); }
    const std::string legacy = "Legacy.shader";
    std::ofstream(asset.contentRoot / legacy) << R"({"version":1,"program":"lit","sphereTexture":"Copper.png","sphereMode":"add"})";
    const uint8 copper[] = {120, 36, 24, 255}, jade[] = {32, 116, 98, 255};
    const std::filesystem::path warmMap = asset.contentRoot / "Copper.png", coolMap = asset.contentRoot / "Jade.png";
    Check(stbi_write_png(warmMap.string().c_str(), 1, 1, 4, copper, 4) &&
          stbi_write_png(coolMap.string().c_str(), 1, 1, 4, jade, 4), "Cannot create fixture slot textures");
    const glm::vec3 points[] = {{-.62f, -.4f, 0}, {-.2f, -.4f, 0}, {-.42f, -.04f, 0}, {-.62f, .04f, 0}, {-.2f, .04f, 0},
                                {-.42f, .4f, 0},  {.18f, -.3f, 0}, {.60f, -.3f, 0},   {.4f, .15f, 0}};
    for (const glm::vec3& point : points)
    {
        asset.vertices.push_back({point, {0, 0, 1}, {0, 0}});
    }
    // The right triangle lives in a different vertex block; its updates must preserve both left sections.
    const uint32 tipVertex = 2 * MeshSkinning::VerticesPerBlock;
    const SceneVertex padding = asset.vertices.front();
    asset.vertices.insert(asset.vertices.begin() + 6, tipVertex - 6, padding);
    asset.sections = {{0, 3, 0, "Lower left"}, {3, 3, 0, "Upper left"}, {tipVertex, 3, 1, "Right"}};
    asset.slots.resize(3);
    asset.slots[0].name = asset.slots[1].name = "Fabric";
    asset.slots[0].material.baseColorFactor = {.2f, .6f, .35f, 1};
    asset.slots[0].material.renderState.alphaMode = SurfaceBlendMode::Mask;
    asset.slots[0].material.shader = toon;
    asset.slots[0].material.parameters["ToonRamp"] = {ShaderParameterType::Texture2D, {}, "Copper.png"};
    asset.slots[0].material.parameters["UseRamp"] = {ShaderParameterType::Float, {1.f}};
    asset.slots[0].material.parameters["SphereMap"] = {ShaderParameterType::Texture2D, {}, "Copper.png"};
    asset.slots[0].material.parameters["SphereMode"] = {ShaderParameterType::Float, {2.f}};
    asset.slots[1].material.baseColorFactor = {.65f, .25f, .4f, 1};
    asset.slots[1].material.shader = lit;
    asset.slots[1].material.parameters["SphereMap"] = {ShaderParameterType::Texture2D, {}, "Jade.png"};
    asset.slots[1].material.parameters["SphereMode"] = {ShaderParameterType::Float, {1.f}};
    asset.slots[2].name = "Unused";
    asset.slots[2].material.parameters["BaseColorMap"] = {ShaderParameterType::Texture2D, {}, "UnusedMissingTexture"};
    const glm::mat4 joint = glm::translate(glm::mat4(1), glm::vec3(.12f, 0, 0));
    // Deliberately list the child first. Joint numbers belong to the file, not evaluation order.
    asset.skeleton = MeshSkeleton{{{"Tip", 1, joint, glm::inverse(joint)}, {"Base", -1, glm::mat4(1), glm::mat4(1)}}};
    asset.skinWeights.resize(asset.vertices.size());
    for (size_t i = 0; i < asset.skinWeights.size(); ++i)
    {
        asset.skinWeights[i].joints.x = i < tipVertex ? 1u : 0u;
        asset.skinWeights[i].weights.x = 1;
    }
    // Exercise weighted normals and positions separately from a one-joint rigid triangle.
    SceneAsset weighted = asset;
    weighted.vertices[tipVertex].normal = {1, 0, 0};
    weighted.skinWeights[tipVertex] = {{0, 1, 0, 0}, {1, 1, 0, 0}};
    MeshSkinning skin;
    Check(skin.Initialize(weighted, nullptr), "A valid unordered skeleton or normalized pair of influences was rejected");
    std::vector<SceneVertex> deformed;
    skin.Deform({{"Tip", {0, 0, 90}}}, deformed);
    Check(glm::length(deformed[tipVertex].position - glm::vec3(.30f, -.12f, 0)) < 1e-5f &&
              glm::length(deformed[tipVertex].normal - glm::normalize(glm::vec3(1, 1, 0))) < 1e-5f,
          "Weighted skinning lost the inverse bind or transformed normal");
    weighted.skeleton->bones[1].parent = 0;
    Check(!skin.Initialize(weighted, nullptr), "A cyclic rig was accepted");

    World loaded("Imported", resources);
    EntityRegistry invalid;
    const SceneEntity pending = invalid.CreateEntity("Staged");
    const std::string rigKey = "Preview/Rig.gltf";
    auto& staged = invalid.Add<SkeletalMeshComponent>(pending);
    staged.asset = rigKey;
    staged.boneRotations["Unknown"] = {0, 0, 20};
    const SceneEntity existing = loaded.GetEntityRegistry().CreateEntity("Existing");
    Check(loaded.GetAssetManager().RegisterMeshAsset(rigKey, asset) && !loaded.ReplacePersistentLevel(std::move(invalid)) &&
          loaded.GetEntityRegistry().IsValid(existing), "An invalid pose replaced the live world");
    loaded.DiscardUnusedMeshAsset(rigKey);
    Check(!loaded.GetAssetManager().FindMeshAsset(rigKey) && !loaded.GetAssetManager().HasShaderAsset(toon), "Rejected model kept dependencies");
    Check(loaded.LoadModel(rigKey, asset), "Could not load a rigged asset after a rejected pose");
    const EntityRegistry& imported = loaded.GetEntityRegistry();
    const SceneEntity importedModel = imported.GetEntities()[1];
    Check(imported.IsValid(existing) && imported.GetEntities().size() == 3 &&
              imported.TryGet<SkeletalMeshComponent>(importedModel) &&
              imported.TryGet<NameComponent>(importedModel)->name == asset.name &&
              loaded.SyncScene().GetPrimitives().size() == 1,
          "Loading a rig must create one named skeletal model and one light");
    const std::string key = "Models/RigFixture.gltf";
    Check(world.GetAssetManager().RegisterMeshAsset(key, asset) && world.GetAssetManager().RegisterShaderAsset(asset.contentRoot, unlit) &&
              !world.GetAssetManager().RegisterShaderAsset(asset.contentRoot, legacy),
          "Cannot register rig fixture");
    const MeshAssetInfo* info = world.GetAssetManager().FindMeshAsset(key);
    Check(info && info->slots.size() == 2 && info->slots[0].name == "Fabric" && info->slots[1].name == "Fabric [2]" &&
              info->sectionSlots == std::vector<uint32>{0, 0, 1} &&
              info->slots[0].material.shader == toon && info->slots[1].material.shader == lit,
          "Material slots did not follow imported material indices or did not disambiguate duplicate names");
    world.DiscardUnusedShaderAsset(toon);
    Check(world.GetAssetManager().HasShaderAsset(toon), "Discarded a shader still used as a source-material default");
    EntityRegistry& registry = world.GetEntityRegistry();
    const SceneEntity model = registry.CreateEntity("Posed instance");
    SkeletalMeshComponent& mesh = registry.Add<SkeletalMeshComponent>(model);
    mesh.asset = key;
    TransformComponent& transform = *registry.TryGet<TransformComponent>(model);
    transform.position = center;
    transform.scale = glm::vec3(size);
    const auto ray = [&](glm::vec3 local, WorldRayHit& hit)
    { return world.RaycastMeshes(center + size * local + glm::vec3(0, 0, size), {0, 0, -1}, size * 2, hit); };
    WorldRayHit hit;
    Check(ray({-.43f, -.25f, 0}, hit) && hit.entity == model && hit.slotName == "Fabric" && ray({-.43f, .16f, 0}, hit) &&
              hit.slotName == "Fabric" && ray({.4f, -.15f, 0}, hit) && hit.slotName == "Fabric [2]",
          "Picking sections that share a real material returned inconsistent slots");
    const glm::vec3 snapOrigin = center + size * glm::vec3(-.42f, -.08f, 1.f);
    glm::vec3 corner{};
    Check(world.FindNearestVertex(snapOrigin, {0, 0, -1}, size * 2, {}, corner) &&
              glm::distance(corner, center + size * points[2]) < size * 1.e-4f &&
              !world.FindNearestVertex(snapOrigin, {0, 0, -1}, size * 2, {model}, corner),
          "Vertex snapping chose the wrong corner or snapped the moving model to itself");
    const SceneEntity parent = registry.CreateEntity("Snap parent");
    Check(registry.SetParent(model, parent) &&
              !world.FindNearestVertex(snapOrigin, {0, 0, -1}, size * 2, {parent}, corner) &&
              registry.DestroyEntity(parent), "Snapping included a child of the moving selection");
    const std::vector<uint8> baseline = capture("slots-original.png");
    const PrimitiveSceneProxy* proxy = world.SyncScene().GetPrimitives().front();
    auto primary = [](const MeshBatch& batch) {
        const auto& shader = batch.surface->parameters.shader;
        return shader && shader->primary ? shader->primary->GetHandle() : RenderBackendShaderHandle{};
    };
    Check(proxy->meshBatches.size() == 3 && primary(proxy->meshBatches[0]) &&
              primary(proxy->meshBatches[0]) == primary(proxy->meshBatches[1]) &&
              primary(proxy->meshBatches[0]) != primary(proxy->meshBatches[2]),
          "Default surface programs did not reach batches");
    RenderGraphPersistentBuffer* bindBuffer = proxy->meshBatches[0].Vertices();
    CheckTextureParameterOverrides(world, mesh, asset.contentRoot, baseline, capture);
    Check(!ray({-.43f, -.25f, 0}, hit) && !ray({-.43f, .16f, 0}, hit) &&
          ray({.4f, -.15f, 0}, hit) && hit.slotName == "Fabric [2]", "Alpha picking ignored the slot's replacement base color");
    mesh.slotOverrides.erase("Fabric");
    Check(ray({-.43f, -.25f, 0}, hit) && hit.slotName == "Fabric", "Reset did not restore the imported alpha mask");
    world.DiscardUnusedShaderResource("Transparent.png");
    Check(!world.GetAssetManager().HasShaderTexture("Transparent.png"), "An unused override retained its GPU resource");
    CheckPostProcessChain(world, asset.contentRoot, capture);
    CheckColorGrading(world, asset.contentRoot, capture);
    CheckShaderCacheRecovery(asset.contentRoot);
    CheckCustomSurfaceParameters(world, mesh, asset.contentRoot, capture);
    for (const auto* slot : {"Fabric", "Fabric [2]"}) { mesh.SetSlotShader(slot, toon); }
    auto& right = mesh.slotOverrides.at("Fabric [2]").shaderParameters;
    right["ToonRamp"] = {ShaderParameterType::Texture2D, {}, "Jade.png"};
    right["UseRamp"] = {ShaderParameterType::Float, {1.f}};
    right["SphereMap"] = {ShaderParameterType::Texture2D, {}, "Jade.png"};
    right["SphereMode"] = {ShaderParameterType::Float, {1.f}};
    const std::vector<uint8> sharedProgram = capture("slots-shared-toon.png");
    const MeshBatch& firstSlot = proxy->meshBatches[0];
    const MeshBatch& secondSlot = proxy->meshBatches[2];
    const auto& first = firstSlot.surface->parameters.textures;
    const auto& second = secondSlot.surface->parameters.textures;
    Check(primary(firstSlot) == primary(secondSlot) && first.size() == 3 && second.size() == 3 &&
          first[0].owner->view == second[0].owner->view &&
          first[1].owner->view == first[2].owner->view && second[1].owner->view == second[2].owner->view &&
          first[1].owner->view != second[1].owner->view && sharedProgram != baseline,
          "One program must support independent named textures per slot");
    for (const auto* slot : {"Fabric", "Fabric [2]"}) { mesh.SetSlotShader(slot, lit); }
    const std::vector<uint8> sharedLit = capture("slots-shared-lit.png");
    Check(proxy->meshBatches[0].surface->parameters.textures.size() == 2 && proxy->meshBatches[2].surface->parameters.textures.size() == 2,
          "Lit must bind its declared base color and sphere map");
    auto& secondInstance = mesh.slotOverrides["Fabric [2]"];
    secondInstance.shaderParameters["SphereMap"] = {ShaderParameterType::Texture2D, {}, "Copper.png"};
    secondInstance.shaderParameters["SphereMode"] = {ShaderParameterType::Float, {2.f}};
    Check(capture("slots-instance-texture.png") != sharedLit, "Instance parameter changes were not rendered");
    secondInstance.shaderParameters.clear();
    Check(capture("slots-shared-lit-restored.png") == sharedLit, "Clearing the instance lost imported values");
    mesh.SetSlotShader("Fabric", unlit);
    mesh.slotOverrides["Fabric"].tint = {.4f, .5f, .6f, 1};
    mesh.meshTint = {.75f, .75f, .75f, 1};
    Check(capture("slots-overrides.png") != baseline &&
              proxy->meshBatches[0].surface->parameters.textures.size() == 1 &&
          primary(proxy->meshBatches[0]) == primary(proxy->meshBatches[1]) &&
              primary(proxy->meshBatches[0]) != primary(proxy->meshBatches[2]) &&
              proxy->meshBatches[0].surface->baseColorFactor ==
                  asset.slots[0].material.baseColorFactor * mesh.slotOverrides["Fabric"].tint &&
              proxy->meshTint == mesh.meshTint,
          "Slot shader or combined mesh and slot tint failed");
    world.DiscardUnusedShaderAsset(unlit);
    Check(world.GetAssetManager().HasShaderAsset(unlit), "Discarded a shader referenced by a material slot");
    mesh.slotOverrides["Fabric"].tint.a = 0;
    Check(!ray({-.43f, -.25f, 0}, hit), "A fully masked material slot intercepted a ray");
    mesh.slotOverrides["Fabric"].visible = false;
    glm::vec3 minimum, maximum;
    Check(world.GetEntityMeshBounds(model, minimum, maximum) && minimum.x == .18f &&
              world.SyncScene().GetPrimitives().front()->meshBatches.size() == 1 && !ray({-.43f, .16f, 0}, hit),
          "Hidden material affected bounds, picking, or submitted batches");
    Check(!world.ReplaceMeshAsset(key, SceneAsset{}) && world.GetAssetManager().FindMeshAsset(key) == info,
          "A failed reimport removed the visible asset");
    SceneAsset renamed = asset;
    renamed.slots[0].name = "Renamed";
    renamed.slots[1].name = "Other";
    Check(!world.ReplaceMeshAsset(key, renamed), "Reimport silently dropped a live slot override");
    mesh.slotOverrides.clear();
    mesh.meshTint = glm::vec4(1);
    Check(capture("slots-restored.png") == baseline, "Clearing slot overrides failed to restore source-material pixels");

    CheckBoneInputs(world, mesh, asset.contentRoot, capture);
    mesh.boneRotations["Tip"] = {0, 0, 90};
    Check(world.GetEntityMeshBounds(model, minimum, maximum) && std::abs(maximum.x - .42f) < 1e-5f &&
              std::abs(maximum.y - .48f) < 1e-5f && world.GetMeshBounds(mesh, minimum, maximum) && maximum.x == .60f,
          "Entity bounds and bind bounds did not distinguish the pose");
    Check(!ray({.4f, -.15f, 0}, hit) && ray({.27f, .28f, 0}, hit) && hit.entity == model && hit.slotName == "Fabric [2]",
          "Picking did not follow the deformed triangle before rendering");
    const std::vector<uint8> posed = capture("skin-posed.png");
    RenderGraphPersistentBuffer* posedBuffer = proxy->meshBatches[0].Vertices();
    Check(posed != baseline && posedBuffer != bindBuffer && capture("skin-steady.png") == posed &&
              proxy->meshBatches[0].Vertices() == posedBuffer,
          "A pose did not change pixels or did not reuse its GPU buffer");
    const uint64 posedBuilds = world.GetScene().GetPrimitiveBuildCount();
    mesh.boneRotations["Tip"] = {0, 0, 45};
    Check(capture("skin-45.png") != posed && proxy->meshBatches[0].Vertices() == posedBuffer,
          "Updating an existing pose did not reuse its vertex buffer");
    Check(world.GetScene().GetPrimitiveBuildCount() == posedBuilds, "Bone motion rebuilt mesh batches");
    mesh.boneRotations["Base"] = {0, 0, 30};
    const std::vector<uint8> combined = capture("skin-combined.png");
    mesh.boneRotations = {{"Base", {0, 0, 5}}};
    Check(capture("skin-base-only.png") != combined, "Parent and child edits did not affect the result");
    mesh.boneRotations["Base"] = {0, 0, 30};
    Check(world.GetEntityMeshBounds(model, minimum, maximum), "Queued parent pose lost its bounds");
    mesh.boneRotations["Tip"] = {0, 0, 45};
    Check(capture("skin-combined-incremental.png") == combined, "A second pose change before drawing lost a dirty vertex range");
    mesh.boneRotations.clear();
    Check(capture("skin-bind.png") == baseline && proxy->meshBatches[0].Vertices() == bindBuffer,
          "Clearing the pose did not restore shared bind geometry");
    const SceneEntity other = registry.CreateEntity("Static use of the same rig");
    registry.Add<StaticMeshComponent>(other).asset = key;
    registry.TryGet<TransformComponent>(other)->position = center + glm::vec3(30 * size, 0, 0);
    mesh.boneRotations["Tip"] = {0, 0, 90};
    const std::vector<const PrimitiveSceneProxy*>& instances = world.SyncScene().GetPrimitives();
    Check(instances.size() == 2 && instances[1]->meshBatches.front().Vertices() == bindBuffer &&
              instances[0]->meshBatches.front().Vertices() == posedBuffer,
          "Two instances leaked a bone pose into the same mesh asset");
    registry.DestroyEntity(other);
    registry.DestroyEntity(model);
    world.SyncScene();
    SceneAsset reference = asset;
    reference.skeleton->bones[0].inverseBind = glm::mat4(1);
    const std::string referenceKey = "Models/DefaultIdentityInverseBind.gltf";
    Check(world.GetAssetManager().RegisterMeshAsset(referenceKey, reference), "Cannot register nonidentity reference surface");
    const SceneEntity neutral = registry.CreateEntity("Reference pose");
    registry.SetMeshType(neutral, true);
    registry.GetMesh(neutral)->asset = referenceKey;
    registry.TryGet<TransformComponent>(neutral)->position = center;
    registry.TryGet<TransformComponent>(neutral)->scale = glm::vec3(size);
    Check(world.GetEntityMeshBounds(neutral, minimum, maximum) && std::abs(maximum.x - .72f) < 1e-5f &&
              ray({.68f, -.28f, 0}, hit) && hit.entity == neutral && hit.slotName == "Fabric [2]",
          "The default identity inverse-bind matrix did not move the reference bounds or triangles");
    const std::vector<uint8> referenceImage = capture("skin-reference.png");
    Check(referenceImage != baseline, "Default joint transforms were absent from GPU reference geometry");
    RenderGraphPersistentBuffer* referenceBuffer = world.SyncScene().GetPrimitives().front()->meshBatches[0].Vertices();
    registry.GetMesh(neutral)->slotOverrides["Fabric"].shaderParameters["BaseColorMap"] = {ShaderParameterType::Texture2D, {}, "Jade.png"};
    const std::vector<uint8> rigTexture = capture("model-texture-rig-reference.png");
    Check(rigTexture != referenceImage, "Reference pose ignored its base color override");
    registry.SetMeshType(neutral, false);
    Check(capture("model-texture-static-reference.png") == rigTexture, "Static and skeletal components bound different slot overrides");
    registry.GetMesh(neutral)->slotOverrides.clear();
    Check(capture("skin-static-reference.png") == referenceImage &&
              world.SyncScene().GetPrimitives().front()->meshBatches[0].Vertices() == referenceBuffer,
          "The static form of a skinned mesh did not share its evaluated reference geometry");
    reference.slots[1].material.parameters["SphereMode"] = {ShaderParameterType::Float, {2.f}};
    reference.slots[1].material.parameters["SphereMap"] = {ShaderParameterType::Texture2D, {}, "Copper.png"};
    Check(world.ReplaceMeshAsset(referenceKey, reference), "Cannot publish named material parameters");
    const auto changedMaterial = capture("slots-replaced-material.png");
    registry.GetMesh(neutral)->slotOverrides["Fabric [2]"].shaderAsset = lit;
    Check(capture("slots-inherit-named-parameters.png") == changedMaterial && changedMaterial != referenceImage,
          "Assigning the same shader lost the newly imported parameters");
    registry.DestroyEntity(neutral);
    world.DiscardUnusedMeshAsset(referenceKey);
    world.DiscardUnusedMeshAsset(key);
    world.DiscardUnusedShaderAsset(unlit);
    world.DiscardUnusedShaderAsset(legacy);
    Check(!world.GetAssetManager().HasShaderAsset(toon) && !world.GetAssetManager().HasShaderAsset(unlit) && !world.GetAssetManager().HasShaderAsset(legacy) &&
          !world.GetAssetManager().HasShaderTexture("Copper.png") && !world.GetAssetManager().HasShaderTexture("Jade.png"),
          "Discarded mesh or slot retained unreferenced shader resources");
}

static void CheckProjectBindings(MikuEngine& engine, Renderer& renderer, const std::filesystem::path& content)
{
    // Projects other than the bundled sample can use this smoke executable too.
    const std::string eyes = "Characters/LaevateinLayers/EyeShadows.gltf";
    if (!std::filesystem::is_regular_file(content / eyes)) { return; }
    const auto asset = SceneAsset::Load(content / eyes);
    World world("Project bindings", renderer.GetResources());
    auto& assets = world.GetAssetManager();
    auto& registry = world.GetEntityRegistry();
    const uint64 initialCompiles = GetShaderCompilationCount();
    Check(asset && assets.RegisterMeshAsset(eyes, *asset), "Cannot import project eye layers");
    Check(GetShaderCompilationCount() <= initialCompiles + 1, "Shared eye shader compiled more than once");
    const auto* info = assets.FindMeshAsset(eyes);
    Check(info && info->slots.size() == 2 &&
        info->slots[0].material.shader == info->slots[1].material.shader, "Eye layers lost their shared program");
    const auto& shader = info->slots[0].material.shader;
    const auto* layout = assets.GetShaderLayout(shader);
    Check(layout && layout->Find("Mask") && layout->Find("ShadowTint"), "Missing eye shader parameters");
    std::string error;
    Check(assets.RegisterShaderResource({}, "white_cube") &&
        !assets.ValidateShaderResource(*layout->Find("Mask"), "white_cube", &error), "Cube accepted as 2D eye mask");
    const auto environment = registry.CreateEntity("Environment");
    auto& settings = registry.Add<WorldEnvironmentComponent>(environment).settings;
    settings.SetLightingModel(LightingModel::Studio);
    std::vector<std::string> resources;
    const auto projectShaders = assets.GetShaderAssetKeys();
    Check(assets.PrepareEnvironment(content, settings, resources, &error), "Cannot prepare Studio lighting");
    Check(assets.HasShaderAsset(settings.GetLightingShader(), ShaderTarget::SceneLighting) &&
          assets.HasShaderAsset(settings.GetShadowShader(), ShaderTarget::ShadingMask) &&
          assets.GetShaderAssetKeys() == projectShaders &&
          !assets.RegisterShaderAsset(content, settings.GetLightingShader(), &error, true, nullptr, ShaderTarget::SceneLighting),
          "Engine lighting programs lost their pass roles or became project assets");
    const auto entity = registry.CreateEntity("Eyes");
    registry.Add<StaticMeshComponent>(entity) = {StaticMeshComponent::AllSections, eyes};
    const auto eyeSurfaces = [&]() {
        const auto& proxies = world.SyncScene().GetPrimitives();
        Check(proxies.size() == 1 && proxies.front()->meshBatches.size() == 2, "Invalid eye batches");
        const auto& batches = proxies.front()->meshBatches;
        return std::array<SurfaceRef, 2>{batches[0].surface, batches[1].surface};
    };
    const auto old = eyeSurfaces();
    const auto& a = old[0]->parameters;
    const auto& b = old[1]->parameters;
    Check(a.shader && a.shader == b.shader && a.textures.size() == 1 && b.textures.size() == 1 &&
        a.textures[0].owner != b.textures[0].owner && a.words != b.words &&
        old[0]->renderState.stencilReference == 4 && old[1]->renderState.stencilReference == 20,
        "Shared program merged eye masks, tints or stencil references");
    // Stencil geometry requires a separate sampled depth texture, including its deferred copy pass.
    {
        Check(engine.BeginFrame(), "Cannot open the stencil view frame");
        RenderTarget target;
        Check(renderer.ResizeSceneTarget(target, 128, 128, "StencilDepthResolve"), "Cannot create the stencil view");
        EditorCamera camera;
        camera.FrameBounds(asset->boundsMin, asset->boundsMax, 128, 128);
        SceneViewDescription desc{};
        desc.cameraPosition = camera.position;
        desc.cameraForwardVector = camera.forward;
        desc.verticalFOV = camera.verticalFOV;
        desc.farClippingPlane = camera.farClippingPlane;
        desc.SetRenderTarget(target);
        auto family = world.BuildViewFamily({desc});
        const auto& finiteProjection = family.GetViews().front().GetUnjitteredProjectionMatrix();
        const glm::vec4 distant(0.f, 0.f, -2.f * desc.farClippingPlane, 1.f);
        Check((finiteProjection * distant).z < 0.f, "Finite projection did not clip distant geometry");
        desc.infiniteFarPlane = true;
        auto unbounded = world.BuildViewFamily({desc});
        const auto& projection = unbounded.GetViews().front().GetUnjitteredProjectionMatrix();
        const auto clip = projection * distant;
        Check(unbounded.IsValid() && clip.z == desc.nearClippingPlane && clip.w == -distant.z &&
              projection[2][2] == 0.f && projection[0] == finiteProjection[0] && projection[1] == finiteProjection[1],
              "Infinite perspective changed the image plane or lost distant reverse-Z precision");
        desc.orthographicHeight = 2.f;
        auto orthographic = world.BuildViewFamily({desc});
        Check((orthographic.GetViews().front().GetUnjitteredProjectionMatrix() * distant).z < 0.f,
              "Infinite perspective setting disabled orthographic depth clipping");
        Check(renderer.RenderViewFamily(family), "Separate depth resolve failed for the stencil view");
        Check(engine.EndFrame() && renderer.GetRenderBackend()->FlushRenderDevices(), "Cannot finish the stencil view");
    }
    const auto oldWords = a.words;
    auto& slot = registry.TryGet<StaticMeshComponent>(entity)->slotOverrides[info->slots.front().name];
    slot.shaderParameters["ShadowTint"] = {ShaderParameterType::Float3, {.9f, .6f, .2f}};
    const auto edited = eyeSurfaces();
    Check(old[0] != edited[0] && edited[0]->parameters.words != oldWords && old[0]->parameters.words == oldWords &&
        old[1] == edited[1] && edited[0]->parameters.shader == a.shader, "Tint edit leaked across slots or old versions");

    const auto built = world.GetScene().GetPrimitiveBuildCount();
    const auto point = registry.CreateEntity("Fill");
    registry.Add<PointLightComponent>(point).parameters["model"].numbers[0] = 1.f;
    const auto sun = registry.CreateEntity("Sun");
    registry.Add<DirectionalLightComponent>(sun).parameters["model"].numbers[0] = 2.f;
    const auto spot = registry.CreateEntity("Rim");
    registry.Add<SpotLightComponent>(spot).parameters["model"].numbers[0] = 3.f;
    auto response = [&]() {
        std::vector<uint32> models;
        for (const auto& light : world.SyncScene().GetLights())
        {
            Check(light.parameters.size() == 6, "Wrong project light layout");
            models.push_back(light.parameters.front());
        }
        return models;
    };
    Check(response() == std::vector<uint32>{2, 1, 3} && world.GetScene().HasShadowLights(), "Light sorting detached parameters");
    settings.SetLightingModel(LightingModel::Default);
    Check(world.ValidateLevelAssets(registry) && world.SyncScene().GetLights().front().parameters.empty(),
          "Detaching the lighting pass invalidated the map or left its parameters bound");
    settings.SetLightingModel(LightingModel::Studio);
    Check(response() == std::vector<uint32>{2, 1, 3}, "Reattaching the lighting pass lost its overrides");
    auto& directional = *registry.TryGet<DirectionalLightComponent>(sun);
    directional.parameters["threshold"].numbers[0] = .45f;
    directional.castsShadow = false;
    const auto& lights = world.SyncScene().GetLights();
    float threshold = 0.f;
    std::memcpy(&threshold, &lights[0].parameters[1], sizeof(float));
    Check(threshold == .45f && !world.GetScene().HasShadowLights(), "Shadow toggle or toon threshold was ignored");
    registry.TryGet<VisibilityComponent>(point)->visible = false;
    Check(response() == std::vector<uint32>{2, 3} && registry.DestroyEntity(sun) &&
        response() == std::vector<uint32>{3}, "Hide or destroy left stale light parameters");
    Check(eyeSurfaces() == edited && world.GetScene().GetPrimitiveBuildCount() == built,
        "Lighting changes rebuilt geometry or materials");
    MIKU_CORE_INFO("Verified project eye layers, resource dimensions, light ordering and shadow switches");
}

int wmain(int argc, wchar_t** argv)
{
    Log::Init();
    if (argc == 2 && std::wstring(argv[1]) == L"--selection-edges")
    {
        Check(InitializeEngine("Build/Shaders", false), "Cannot initialize headless selection test");
        EngineShutdown shutdown;
        auto& engine = *MikuEngine::GetInstance();
        CheckSelectionEdges(engine, *engine.GetSubsystem<Renderer>());
        return EXIT_SUCCESS;
    }
    {
        Check(argc >= 2 && argc <= 4, "Usage: RenderSmokeTests --selection-edges | <new-evidence-directory> [project-root [pose-probe-bone-name]]");
        const std::filesystem::path root = argc >= 3 ? std::filesystem::path(argv[2]) : std::filesystem::current_path();
        const std::string probe = argc == 4 ? std::filesystem::path(argv[3]).u8string() : std::string{};
        const std::filesystem::path output(argv[1]);
        Check(!std::filesystem::exists(output), "Evidence directory already exists");
        std::filesystem::create_directories(output);

        Check(!InitializeEngine(root / "Build/Shaders", true, 0) && !MikuEngine::GetInstance(), "Zero frame slots accepted");
        Check(!InitializeEngine(root / "Build/nonexistent-shaders") && !MikuEngine::GetInstance(), "Failed engine initialization left the singleton alive");
        Check(GLFWInit(), "GLFW initialization failed");
        struct GLFWShutdown { ~GLFWShutdown() { GLFWExit(); } } glfwShutdown;
        const WindowCreateInfo windowInfo{};
        Window window(&windowInfo);
        Check(InitializeEngine(root / "Build/Shaders"), "Could not start engine");
        EngineShutdown shutdown;
        MikuEngine* engine = MikuEngine::GetInstance();
        Renderer* renderer = engine->GetSubsystem<Renderer>();
        RenderBackend* backend = renderer->GetRenderBackend();
        RuntimeAssetDatabase* database = engine->GetSubsystem<AssetSystem>()->GetAssetDatabase();
        const std::optional<ProjectDescriptor> project = ProjectDescriptor::Discover(root);
        Check(project.has_value(), "No .project found in the supplied root");
        CheckProjectBindings(*engine, *renderer, project->contentDirectory);
        std::filesystem::path manifestPath = project->editorStartupMap;
        if (AssetFileExtensions::IsMap(manifestPath.extension().u8string()))
        {
            EntityRegistry startup;
            Check(LoadMap(manifestPath, startup), "Cannot read the project startup scene");
            for (SceneEntity entity : startup.GetEntities())
            {
                const MeshComponent* mesh = startup.GetMesh(entity);
                if (mesh && !mesh->asset.empty())
                {
                    manifestPath = project->contentDirectory / std::filesystem::u8path(mesh->asset);
                    break;
                }
            }
        }
        const SceneAsset* asset = database->ImportAsset(manifestPath);
        Check(asset && asset == database->ImportAsset(manifestPath), "Asset database did not cache the import");
        {
            World cpu("Unattached CPU world");
            std::string reason;
            Check(!cpu.GetAssetManager().RegisterMeshAsset("unattached", *asset, &reason) && !reason.empty() &&
                  !cpu.GetAssetManager().FindMeshAsset("unattached"), "A CPU world acquired the active GPU implicitly");
        }
        std::unique_ptr<World> world = std::make_unique<World>("SmokeScene", renderer->GetResources());
        Check(world->LoadModel(manifestPath.filename().u8string(), *asset), "Cannot populate smoke test world");
        MeasurePoseEdits(*engine, *world, *asset, probe);
        RenderBackendSwapChainDesc swapDesc{};
        swapDesc.width = window.GetWidth(); swapDesc.height = window.GetHeight();
        swapDesc.windowHandle = window.GetNativeHandle();
        swapDesc.vsync = true;
        swapDesc.format = RenderBackendTextureFormat::R8G8B8A8Unorm;
        const D3D12GraphicsInterop graphics = GetD3D12GraphicsInterop(*backend, swapDesc.format);
        Check(graphics.device && graphics.resourceHeap && graphics.queue, "DX12 native graphics interop is unavailable");
        Microsoft::WRL::ComPtr<ID3D12InfoQueue> infoQueue;
        Check(SUCCEEDED(graphics.device->QueryInterface(IID_PPV_ARGS(&infoQueue))), "DX12 debug layer is unavailable");
        CheckNativeTextureViews(*backend, graphics);
        Check(engine->BeginFrame(), "Cannot open a ray tracing test frame");
        CheckRayTracing(*backend, renderer->GetFrameArena(), root);
        Check(engine->EndFrame(), "Cannot close a ray tracing test frame");
        CheckFrameUploads(*engine, *renderer, DefaultFramesInFlight);
        CheckGBufferShader(*engine, *renderer, output);
        CheckMeshSectionMaterialPreview(*engine, *renderer, output);
        CheckSelectionEdges(*engine, *renderer);
        RenderBackendSwapChainHandle swapChain = backend->CreateSwapChain(&swapDesc);
        Check(swapChain, "Cannot create smoke test swap chain");
        RenderTarget display;
        struct OutputCleanup
        {
            RenderBackend* backend;
            RenderBackendSwapChainHandle swapChain;
            ~OutputCleanup()
            {
                backend->FlushRenderDevices();
                backend->DestroySwapChain(swapChain);
            }
        } cleanup{backend, swapChain};
        std::vector<uint8> captured;
        const Scene* testScene = nullptr;
        RenderTarget secondTarget;
        bool testMultipleViews = true;
        bool testVolumeViews = false;
        float temporalPan = 0;
        float temporalYaw = 0;
        bool cameraCut = false;
        const auto frame = [&](const char* filename = nullptr, bool shifted = false) {
            window.ProcessEvents();
            if (window.GetState() == WindowState::Minimized)
            {
                if (!filename) { return false; }
                MIKU_CORE_INFO("Waiting for a drawable window to capture {}", filename);
                glfwRestoreWindow(window.GetGLFWwindow());
                WaitFor(window, [&] { return window.GetState() != WindowState::Minimized; });
            }
            Check(engine->BeginFrame(), "Cannot start a scene frame");
            const uint32 width = window.GetWidth(), height = window.GetHeight();
            if (width != swapDesc.width || height != swapDesc.height)
            {
                swapDesc.width = width; swapDesc.height = height;
                backend->ResizeSwapChain(swapChain, &swapDesc.width, &swapDesc.height);
            }
            const RenderBackendTextureHandle previous = display.GetHandle();
            const bool sameSize = display.GetWidth() == width && display.GetHeight() == height;
            Check(renderer->ResizeSceneTarget(display, width, height, "SmokeDisplay"), "Cannot prepare scene render target");
            Check(display.GetHandle() && display.GetWidth() == width && display.GetHeight() == height,
                  "Scene render target dimensions or handle are invalid");
            Check((previous == display.GetHandle()) == sameSize, "Scene render target handle did not follow the window resize");
            EditorCamera camera;
            camera.FrameBounds(asset->boundsMin, asset->boundsMax, width, height);
            SceneViewDescription desc{};
            world->SyncScene();
            desc.cameraPosition = camera.position;
            desc.cameraPosition.x += temporalPan;
            desc.cameraCut = cameraCut;
            if (shifted) { desc.cameraPosition.x += glm::length(asset->boundsMax - asset->boundsMin) * 0.1f; }
            desc.cameraForwardVector = camera.forward;
            desc.cameraForwardVector.x += temporalYaw;
            desc.verticalFOV = camera.verticalFOV;
            desc.aspectRatio = float(width) / height;
            desc.farClippingPlane = camera.farClippingPlane;
            SceneCameraPose active{};
            if (world->GetEntityRegistry().TryGetActiveCamera(active))
            {
                desc.cameraPosition = active.position;
                desc.cameraForwardVector = active.forward;
                desc.cameraUpVector = active.up;
                desc.verticalFOV = glm::radians(active.verticalFovDegrees);
                desc.nearClippingPlane = active.nearClip;
                desc.farClippingPlane = active.farClip;
                desc.infiniteFarPlane = active.infiniteFarPlane;
            }
            desc.SetRenderTarget(display);
            SceneViewDescription second = desc;
            if (testMultipleViews)
            {
                Check(renderer->ResizeSceneTarget(secondTarget, width, height, "SecondView"), "Cannot prepare second view");
                second.SetRenderTarget(secondTarget);
                if (testVolumeViews) { second.cameraPosition.x += 2.f; }
            }
            auto family = testScene ? SceneViewFamily(*testScene) :
                (testMultipleViews ? world->BuildViewFamily({desc, second}) : world->BuildViewFamily({desc}));
            if (testScene)
            {
                family.AddView(desc);
                if (testMultipleViews) { family.AddView(second); }
            }
            if (testMultipleViews)
            {
                Check(family.GetViews().size() == 2 && family.GetViews()[0].GetViewState() != family.GetViews()[1].GetViewState(),
                      "Two targets shared view history");
                SceneViewFamily conflict(world->GetScene());
                conflict.AddView(desc);
                conflict.AddView(desc);
                Check(!conflict.IsValid(), "Accepted two full views writing to one target");
            }
            Check(renderer->RenderViewFamily(family), "Cannot render the viewport");
            if (testMultipleViews)
            {
                const auto pixels = [&](const RenderTarget& target) {
                    void* data = nullptr;
                    backend->GetTextureReadbackData(target.GetHandle(), &data, RenderBackendResourceState::ShaderResource);
                    Check(data != nullptr, "Cannot read back a view family output");
                    const auto* begin = static_cast<const uint8*>(data);
                    return std::vector<uint8>(begin, begin + size_t(width) * height * 4);
                };
                if (testVolumeViews)
                {
                    Check(family.GetViews()[0].GetPostProcessSettings().toneMapping &&
                          !family.GetViews()[1].GetPostProcessSettings().toneMapping &&
                          pixels(display) != pixels(secondTarget), "Cameras inside and outside a volume shared settings");
                }
                else { Check(pixels(display) == pixels(secondTarget), "Views of the same scene did not match"); }
                testMultipleViews = false;
            }
            const RenderBackendTextureHandle backBuffer = renderer->CopyDisplayToSwapChain(display, swapChain);
            Check(backBuffer, "Cannot copy scene render target to the swap chain");
            if (filename) { captured = Capture(backend, backBuffer, width, height, output / filename); }
            Check(backend->PresentSwapChain(swapChain), "Present failed");
            Check(engine->EndFrame(), "Cannot fence the scene frame");
            return true;
        };
        Check(frame("first.png"), "Initial frame was skipped");
        const std::vector<uint8> first = captured;
        const uint64 firstBuilds = world->GetScene().GetPrimitiveBuildCount();
        const uint64 firstRevision = world->GetScene().GetRevision();
        CheckImage(first, 1280, 720);
        for (int i = 0; i < 59; ++i) { frame(); }
        frame("steady.png");
        Check(first == captured, "Persistent resources changed across frames");
        frame("camera.png", true);
        Check(first != captured, "Explicit SceneView camera was ignored");
        Check(world->GetScene().GetPrimitiveBuildCount() == firstBuilds &&
              world->GetScene().GetRevision() == firstRevision, "Camera motion rebuilt the static scene");
        for (const std::pair<uint32, uint32>& size : {std::pair<uint32, uint32>{960, 540}, {1600, 600}, {600, 900}, {1280, 720}})
        {
            window.SetWindowSize(size.first, size.second);
            WaitFor(window, [&] { return window.GetWidth() == size.first && window.GetHeight() == size.second; });
            const std::string filename = std::to_string(size.first) + "x" + std::to_string(size.second) + ".png";
            frame(filename.c_str());
            CheckImage(captured, size.first, size.second);
        }
        glfwIconifyWindow(window.GetGLFWwindow());
        WaitFor(window, [&] { return window.GetState() == WindowState::Minimized; });
        Check(!frame(), "Minimized window rendered");
        glfwRestoreWindow(window.GetGLFWwindow());
        WaitFor(window, [&] { return window.GetState() != WindowState::Minimized; });
        frame("restored.png");
        Check(first == captured, "Resize/minimize/restore changed the render");

        const Scene& sourceScene = world->GetScene();
        const size_t meshCount = sourceScene.GetPrimitives().size();
        Check(meshCount > 0, "Scene did not register a drawable mesh");
        {
            Scene detached;
            testScene = &detached;
            const auto registerMeshes = [&]() {
                SceneUpdateBatch batch;
                batch.lights = sourceScene.GetLights();
                for (uint32 i = 0; i < meshCount; ++i)
                { batch.addedOrChanged.push_back({i, *sourceScene.GetPrimitives()[i]}); }
                detached.ApplyUpdates(std::move(batch));
            };
            registerMeshes();
            registerMeshes();
            Check(detached.GetPrimitives().size() == meshCount, "Duplicate mesh registration");
            SceneUpdateBatch remove;
            for (uint32 i = 0; i < meshCount; ++i) { remove.removed.push_back(i); }
            remove.removed.push_back(0);
            detached.ApplyUpdates(std::move(remove));
            frame("removed.png");
            Check(captured != first && detached.GetPrimitives().empty(), "Removing primitives did not affect rendering");
            const std::vector<uint8> removed = captured;
            registerMeshes();
            frame("readded.png");
            Check(captured == first, "Re-registering scene-owned proxies changed the rendered frame");
            testScene = nullptr;
            captured = removed;
        }
        const std::vector<uint8> emptyFrame = captured;
        EntityRegistry& registry = world->GetEntityRegistry();
        SceneEntity lightEntity = NullSceneEntity;
        struct EditableMesh { SceneEntity entity; MeshComponent component; TransformComponent transform; bool skeletal; };
        std::vector<EditableMesh> meshes;
        for (const SceneEntity entity : registry.GetEntities())
        {
            const MeshComponent* component = registry.GetMesh(entity);
            if (component && registry.TryGet<VisibilityComponent>(entity)->visible)
            { meshes.push_back({entity, *component, *registry.TryGet<TransformComponent>(entity), registry.TryGet<SkeletalMeshComponent>(entity) != nullptr}); }
            if (registry.TryGet<DirectionalLightComponent>(entity)) { lightEntity = entity; }
        }
        Check(meshes.size() == 1 && meshes.front().component.sectionIndex == MeshComponent::AllSections && lightEntity != NullSceneEntity, "Imported model should expose one editable mesh instance and a light");
        const float sceneExtent = glm::length(asset->boundsMax - asset->boundsMin);
        for (const EditableMesh& mesh : meshes) { registry.TryGet<TransformComponent>(mesh.entity)->position.x += sceneExtent * 0.25f; }
        frame("ecs-transform.png");
        Check(captured != first, "Editing an entity transform did not move its mesh");
        for (const EditableMesh& mesh : meshes) { *registry.TryGet<TransformComponent>(mesh.entity) = mesh.transform; }
        frame("ecs-transform-restored.png");
        Check(captured == first, "Restoring the transform did not restore rendering");

        for (const EditableMesh& mesh : meshes) { registry.TryGet<VisibilityComponent>(mesh.entity)->visible = false; }
        frame("ecs-hidden.png");
        Check(captured == emptyFrame && world->SyncScene().GetPrimitives().empty(), "Hidden mesh remained visible");
        for (const EditableMesh& mesh : meshes) { registry.TryGet<VisibilityComponent>(mesh.entity)->visible = true; }
        frame("ecs-visible.png");
        Check(captured == first, "Restoring entity visibility did not restore rendering");
        for (const EditableMesh& mesh : meshes) { Check(mesh.skeletal ? registry.Remove<SkeletalMeshComponent>(mesh.entity) : registry.Remove<StaticMeshComponent>(mesh.entity), "Could not remove mesh renderer"); }
        frame("ecs-mesh-removed.png");
        Check(captured == emptyFrame, "Removing the mesh component retained a drawable");
        for (const EditableMesh& mesh : meshes) { registry.SetMeshType(mesh.entity, mesh.skeletal); *registry.GetMesh(mesh.entity) = mesh.component; }
        frame("ecs-mesh-added.png");
        Check(captured == first && world->SyncScene().GetPrimitives().size() == meshCount,
              "Adding the mesh component did not recreate the drawable");

        DirectionalLightComponent& light = *registry.TryGet<DirectionalLightComponent>(lightEntity);
        const DirectionalLightComponent originalLight = light;
        light.direction = -originalLight.direction;
        frame("ecs-light-direction.png");
        Check(captured != first, "Light direction did not reach the shader");
        light = originalLight;
        light.color = {0.1f, 0.3f, 0.6f};
        frame("ecs-light-color.png");
        Check(captured != first, "Light color did not reach the shader");
        light = originalLight;
        frame("ecs-light-restored.png");
        Check(captured == first, "Restoring the light did not restore rendering");

        EditorCamera referenceCamera;
        referenceCamera.FrameBounds(asset->boundsMin, asset->boundsMax, window.GetWidth(), window.GetHeight());
        const SceneEntity volumeEntity = registry.CreateEntity("Local volume");
        registry.TryGet<TransformComponent>(volumeEntity)->position = referenceCamera.position;
        auto* localVolume = registry.TryAdd<PostProcessVolumeComponent>(volumeEntity);
        localVolume->halfExtent = glm::vec3(1.f);
        localVolume->settings.toneMapping = true;
        localVolume->settings.exposure = .25f;
        const auto buildsBeforeVolume = world->GetScene().GetPrimitiveBuildCount();
        testMultipleViews = testVolumeViews = true;
        frame("inside-volume.png");
        Check(captured != first && world->GetScene().GetPrimitiveBuildCount() == buildsBeforeVolume, "Local volume had no effect");
        testVolumeViews = false;

        // Odd shading dimensions exercise partial rejection tiles and the
        // spatial filter at the right and bottom boundaries.
        auto& temporal = localVolume->settings;
        temporal.antiAliasing = true;
        temporal.temporalAA.emplace();
        temporal.temporalAA->renderScale = 0.457f;
        frame("temporal-first.png");
        const auto coldStart = captured;
        CheckImage(coldStart, window.GetWidth(), window.GetHeight());
        frame();
        frame("temporal-history.png");
        CheckImage(captured, window.GetWidth(), window.GetHeight());
        Check(captured != coldStart, "Temporal reconstruction did not advance");
        SceneViewDescription temporalView;
        temporalView.SetRenderTarget(display);
        const auto& history = *temporalView.viewState;
        const auto stationaryFrame = history.GetFrameIndex();
        temporalPan = (std::min)(0.25f, sceneExtent / window.GetWidth());
        frame("temporal-camera.png");
        CheckImage(captured, window.GetWidth(), window.GetHeight());
        Check(history.GetFrameIndex() == stationaryFrame + 1 && history.GetClipToPreviousClip(),
              "A camera pan dropped the history or failed to provide a reprojection");
        temporalPan = 0;
        cameraCut = true;
        frame("temporal-camera-cut.png");
        cameraCut = false;
        Check(captured == coldStart && history.GetFrameIndex() == 1 && !history.GetClipToPreviousClip(),
              "Camera cut retained temporal history");
        frame();
        frame("temporal-camera-settled.png");
        Check(!history.GetClipToPreviousClip(), "Previous pan persisted while stationary");
        // Translate an existing proxy without rebuilding it. This also exercises
        // the depth-equal velocity draw and the history vote grid at an odd size.
        const auto stationary = captured;
        auto& moving = *registry.TryGet<TransformComponent>(meshes.front().entity);
        moving.position.x += sceneExtent * 0.025f;
        frame("temporal-motion.png");
        CheckImage(captured, window.GetWidth(), window.GetHeight());
        Check(captured != stationary && world->GetScene().GetPrimitiveBuildCount() == buildsBeforeVolume,
              "Temporal mesh motion was lost or rebuilt the primitive");
        temporalYaw = 1.f / window.GetWidth();
        const auto beforeTurn = history.GetFrameIndex();
        moving = meshes.front().transform;
        frame("temporal-camera-and-mesh.png");
        CheckImage(captured, window.GetWidth(), window.GetHeight());
        Check(history.GetFrameIndex() == beforeTurn + 1 && history.GetClipToPreviousClip(),
              "Turning during mesh motion dropped the temporal history");
        temporalYaw = 0;
        frame("temporal-return.png");
        CheckImage(captured, window.GetWidth(), window.GetHeight());
        temporal.temporalAA->renderScale = 1.f;
        frame("temporal-native.png");
        CheckImage(captured, window.GetWidth(), window.GetHeight());
        temporal.temporalAA->renderScale = 0.457f;
        frame("temporal-reset.png");
        Check(captured == coldStart, "Temporal history survived a render scale change");
        temporal.temporalAA.reset();
        temporal.antiAliasing = false;
        registry.TryGet<TransformComponent>(volumeEntity)->position.x += 2.f;
        frame("outside-volume.png");
        Check(captured == first && registry.DestroyEntity(volumeEntity), "Moving the volume left post-processing enabled");

        const SceneEntity cameraEntity = registry.CreateEntity("Smoke viewport camera");
        CameraComponent& sceneCamera = registry.Add<CameraComponent>(cameraEntity);
        sceneCamera.verticalFovDegrees = 50.0f;
        sceneCamera.farClip = referenceCamera.farClippingPlane;
        TransformComponent& cameraTransform = *registry.TryGet<TransformComponent>(cameraEntity);
        cameraTransform.position = referenceCamera.position;
        cameraTransform.rotationDegrees.x = glm::degrees(std::atan2(referenceCamera.forward.y, -referenceCamera.forward.z));
        Check(registry.SetActiveCamera(cameraEntity), "Cannot select ECS camera");
        frame("ecs-camera.png");
        Check(captured != first, "Active camera parameters did not reach the viewport");
        const std::vector<uint8> cameraCapture = captured;
        cameraTransform.position.x += sceneExtent * 0.1f;
        frame("ecs-camera-moved.png");
        Check(captured != cameraCapture, "Editing the active camera transform did not affect the viewport");
        Check(registry.DestroyEntity(cameraEntity), "Cannot delete active camera entity");
        frame("ecs-camera-restored.png");
        Check(captured == first, "Deleting the active camera did not restore the editor view");

        SceneAsset geometry{};
        const glm::vec3 positions[] = {{-0.6f,-0.2f,0}, {-0.1f,-0.2f,0}, {-0.35f,0.3f,0},
                                      { 0.1f,-0.2f,0}, { 0.6f,-0.2f,0}, { 0.35f,0.3f,0}};
        for (const glm::vec3 position : positions) { geometry.vertices.push_back({position, {0,0,1}, {0,0}}); }
        geometry.sections = {{0,3,0,"Left"}, {3,3,1,"Right"}, {0,3,2,"Outline"}};
        geometry.slots = {{"Blue",{}}, {"Green",{}}, {"Outline",{},true}};
        geometry.slots[0].material.baseColorFactor = {0.15f,0.25f,1,1};
        geometry.slots[1].material.baseColorFactor = {0.2f,1,0.1f,1};
        const std::string assetKey = "Props/Triangles.glb";
        CheckSceneUpdates(renderer->GetResources(), geometry, assetKey, display);
        geometry.contentRoot = manifestPath.parent_path();
        geometry.slots[1].material.parameters["BaseColorMap"] = {ShaderParameterType::Texture2D, {}, manifestPath.filename().u8string()};
        Check(!world->GetAssetManager().RegisterMeshAsset(assetKey, geometry) && !world->GetAssetManager().FindMeshAsset(assetKey) && world->SyncScene().GetPrimitives().size() == meshCount,
              "Adding a broken asset changed the loaded scene");
        geometry.slots[1].material.parameters.clear();
        world->GetAssetManager().RegisterMeshAsset(assetKey, geometry);
        const MeshAssetInfo* info = world->GetAssetManager().FindMeshAsset(assetKey);
        world->GetAssetManager().RegisterMeshAsset(assetKey, {});
        glm::vec3 min, max;
        Check(info && world->GetAssetManager().FindMeshAsset(assetKey) == info && info->sectionNames.size() == 3 &&
              world->GetMeshBounds({StaticMeshComponent::AllSections, assetKey}, min, max) &&
              min == glm::vec3(-0.6f,-0.2f,0) && max == glm::vec3(0.6f,0.3f,0) &&
              world->GetMeshBounds({1, assetKey}, min, max) && min.x == 0.1f && max.x == 0.6f,
              "Duplicate registration or section bounds changed the asset");
        for (const StaticMeshComponent& invalid : {StaticMeshComponent{3, assetKey}, StaticMeshComponent{0,"Props/Missing.glb"}})
        {
            EntityRegistry replacement;
            const SceneEntity entity = replacement.CreateEntity("Invalid reference");
            replacement.Add<StaticMeshComponent>(entity) = invalid;
            Check(!world->ReplacePersistentLevel(std::move(replacement)) && world->SyncScene().GetPrimitives().size() == meshCount && registry.IsValid(meshes.front().entity),
                  "A missing asset or section replaced the visible world");
        }
        for (const EditableMesh& mesh : meshes) { registry.TryGet<VisibilityComponent>(mesh.entity)->visible = false; }
        const SceneEntity firstInstance = registry.CreateEntity("Whole mesh");
        registry.Add<StaticMeshComponent>(firstInstance) = {StaticMeshComponent::AllSections, assetKey};
        TransformComponent& placement = *registry.TryGet<TransformComponent>(firstInstance);
        placement.position = (asset->boundsMin + asset->boundsMax) * 0.5f;
        placement.scale = glm::vec3(sceneExtent * 0.5f);
        frame("ecs-whole-asset.png");
        const std::vector<uint8> bothSections = captured;
        const std::vector<const PrimitiveSceneProxy*> proxies = sourceScene.GetPrimitives();
        Check(bothSections != emptyFrame && proxies.size() == 1 && proxies[0]->meshBatches.size() == 2 &&
              proxies[0]->meshBatches[0].Vertices() == proxies[0]->meshBatches[1].Vertices(),
              "Whole mesh did not draw both base sections from one buffer while omitting outline geometry");
        const SceneEntity otherInstance = registry.CreateEntity("Second instance");
        registry.Add<StaticMeshComponent>(otherInstance) = {StaticMeshComponent::AllSections, assetKey};
        registry.TryGet<TransformComponent>(otherInstance)->position.y = 5.0f;
        const std::vector<const PrimitiveSceneProxy*>& instances = world->SyncScene().GetPrimitives();
        Check(instances.size() == 2 && instances[0] == proxies[0] && instances[1] != proxies[0] &&
              instances[1]->meshBatches[0].Vertices() == proxies[0]->meshBatches[0].Vertices() && instances[1]->localToWorld[3].y == 5.0f,
              "Mesh instances did not share GPU data with independent proxies and transforms");
        Check(registry.DestroyEntity(otherInstance), "Could not delete the second mesh instance");
        registry.TryGet<StaticMeshComponent>(firstInstance)->sectionIndex = 1;
        frame("ecs-asset-section.png");
        Check(sourceScene.GetPrimitives().size() == 1 && sourceScene.GetPrimitives().front()->meshBatches.size() == 1 &&
              captured != bothSections && captured != emptyFrame,
              "Switching to a single external section retained the other instance or its section");
        // Place a small caster between each light and the right-hand receiver. The receiver cannot self-shadow.
        auto& receiver = *registry.TryGet<StaticMeshComponent>(firstInstance);
        receiver.castsShadow = false;
        const SceneEntity blocker = registry.CreateEntity("Blocker");
        auto* caster = registry.TryAdd<StaticMeshComponent>(blocker);
        caster->asset = assetKey;
        caster->sectionIndex = 1;
        const glm::vec3 surface(.35f, -.06f, 0.f);
        const glm::vec3 offset(.5f, 0.f, .7f);
        registry.TryGet<TransformComponent>(blocker)->position = placement.position + placement.scale * (surface * .6f + offset * .2f);
        registry.TryGet<TransformComponent>(blocker)->scale = placement.scale * .4f;
        const SceneEntity localLights = registry.CreateEntity("Local lights");
        registry.TryGet<TransformComponent>(localLights)->position = placement.position + placement.scale * (surface + offset);
        auto& point = registry.Add<PointLightComponent>(localLights);
        auto& spot = registry.Add<SpotLightComponent>(localLights);
        point.range = spot.range = sceneExtent * 2.f;
        point.intensity = spot.intensity = .8f;
        light.direction = glm::normalize(offset);
        spot.direction = -light.direction;
        light.castsShadow = point.castsShadow = spot.castsShadow = false;
        light.shadow.resolution = point.shadow.resolution = spot.shadow.resolution = 256;
        light.shadow.receiverBias = point.shadow.receiverBias = spot.shadow.receiverBias = .000001f;
        frame("shadows-off.png");
        const auto noShadows = captured;
        for (auto [switchOn, name] : {std::pair{&light.castsShadow, "shadow-directional.png"},
                                      std::pair{&point.castsShadow, "shadow-point.png"},
                                      std::pair{&spot.castsShadow, "shadow-spot.png"}})
        {
            *switchOn = true;
            frame(name);
            Check(captured != noShadows, name);
            *switchOn = false;
        }
        light.castsShadow = point.castsShadow = spot.castsShadow = true;
        frame("shadows-all.png");
        Check(captured != noShadows, "Shadow atlas lost simultaneous lights");
        caster->castsShadow = false;
        frame("shadows-no-caster.png");
        Check(captured == noShadows, "A non-caster still occluded the receiver");
        caster->shadowOnly = true;
        frame("shadow-only-off.png");
        const auto receiverOnly = captured;
        Check(receiverOnly != noShadows, "A shadow-only mesh was still visible to the camera");
        caster->castsShadow = true;
        frame("shadow-only-on.png");
        Check(captured != receiverOnly, "A shadow-only mesh did not occlude the receiver");
        light.castsShadow = point.castsShadow = spot.castsShadow = false;
        frame("shadow-only-no-lights.png");
        Check(captured == receiverOnly, "A shadow-only mesh changed the camera pass");
        light = originalLight;
        Check(registry.DestroyEntity(localLights) && registry.DestroyEntity(blocker), "Cannot remove shadow fixture");
        Check(registry.DestroyEntity(firstInstance) && world->SyncScene().GetPrimitives().empty(),
              "Deleting the last external instance left stale drawables");
        CheckMaterialSlotsAndSkin(renderer->GetResources(), *world,root,(asset->boundsMin + asset->boundsMax)*0.5f,sceneExtent*0.55f,output,
            [&](const char* image) { Check(frame(image),"Skipped material/skin fixture"); return captured; });
        for (const EditableMesh& mesh : meshes) { registry.TryGet<VisibilityComponent>(mesh.entity)->visible = true; }
        frame("ecs-asset-restored.png");
        Check(captured == first, "External mesh registration or deletion changed the original scene");

        std::unique_ptr<World> secondWorld = std::make_unique<World>("SecondScene", renderer->GetResources());
        SceneAsset invalidAsset{};
        invalidAsset.vertices.assign(asset->vertices.begin(), asset->vertices.begin() + 3);
        invalidAsset.sections = {{0, 3, 0}, {0, 3, 1}};
        invalidAsset.slots = {{"White", {}}, {"Invalid image", {}}};
        invalidAsset.contentRoot = manifestPath.parent_path();
        invalidAsset.slots[1].material.parameters["BaseColorMap"] = {ShaderParameterType::Texture2D, {}, manifestPath.filename().u8string()};
        std::string textureError;
        Check(!secondWorld->LoadModel("Invalid.glb", invalidAsset, &textureError) && textureError.find(manifestPath.filename().u8string()) != std::string::npos,
              "Scene did not report the invalid material texture");
        Check(secondWorld->SyncScene().GetPrimitives().empty(), "Failed texture load left meshes registered");
        secondWorld->GetAssetManager().RegisterMeshAsset(assetKey, geometry);
        EntityRegistry standalone;
        standalone.Add<StaticMeshComponent>(standalone.CreateEntity("External only")) = {StaticMeshComponent::AllSections, assetKey};
        secondWorld->ReplacePersistentLevel(std::move(standalone));
        Check(secondWorld->GetAssetManager().GetMeshAssetKeys() == std::vector<std::string>{assetKey} && secondWorld->SyncScene().GetPrimitives().size() == 1 &&
              secondWorld->SyncScene().GetPrimitives().front()->meshBatches.size() == 2,
              "A project with only named assets required a startup mesh");
        secondWorld->ReplacePersistentLevel(EntityRegistry{});
        Check(secondWorld->LoadModel(manifestPath.filename().u8string(), *asset), "Could not reload project mesh");
        world.swap(secondWorld);
        secondWorld.reset();
        frame("reloaded.png");
        Check(captured == first, "Scene teardown affected another scene's resources");
        SceneViewFamily invalid(world->GetScene());
        invalid.AddView(SceneViewDescription{});
        Check(!invalid.IsValid() && !renderer->RenderViewFamily(invalid), "Invalid SceneView was accepted");
        world.reset();
        Check(backend->FlushRenderDevices(), "Cannot drain frames before releasing the scene render target");
        secondTarget.Reset();
        display.Reset();
        Check(!display.IsValid() && !display.GetHandle() && !display.GetWidth() && !display.GetHeight(),
              "Released scene render target retained a texture or dimensions");
        uint64 errors = 0;
        for (UINT64 i = 0; i < infoQueue->GetNumStoredMessagesAllowedByRetrievalFilter(); ++i)
        {
            SIZE_T size = 0;
            infoQueue->GetMessage(i, nullptr, &size);
            std::vector<uint8> data(size);
            D3D12_MESSAGE* message = reinterpret_cast<D3D12_MESSAGE*>(data.data());
            if (SUCCEEDED(infoQueue->GetMessage(i, message, &size)) && message->Severity <= D3D12_MESSAGE_SEVERITY_WARNING)
            { ++errors; std::cerr << message->pDescription << '\n'; }
        }
        Check(errors == 0, "DX12 debug layer reported warnings or errors");
        glfwSetWindowShouldClose(window.GetGLFWwindow(), GLFW_TRUE);
        Check(window.ShouldClose(), "Close request was ignored");
        MIKU_CORE_INFO("Render smoke tests passed: cache, failed init, in-flight uploads, camera, resize, minimize, mesh registration, scene lifetime, DX12 diagnostics");
        return 0;
    }
}
