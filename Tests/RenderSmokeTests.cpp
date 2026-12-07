#include "Miku.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Engine/Scene/SceneWorldFile.h"
#include <cstdlib>
#include "Framework/Platform/WindowSystem.h"
#include "Framework/Viewport/EditorCamera.h"
#include "Rendering/RenderBackend/Interop/D3D12GraphicsInterop.h"
#include "Rendering/RenderBackend/RenderBackendCommandList.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include "Rendering/Renderer/SceneRenderTarget.h"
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

static void Check(bool value, const char* message)
{
    if (!value)
    {
        MIKU_CORE_ERROR("Render smoke test failed: {}", message);
        std::exit(EXIT_FAILURE);
    }
}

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

static void CheckWorldSceneUpdates(const SceneAsset& geometry, const std::string& assetKey)
{
    World world("World-to-scene lifecycle");
    world.RegisterMeshAsset(assetKey, geometry);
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
    RenderScene& view = world.UpdateScene();
    Check(view.GetLights().size() == 3 && view.GetLights()[1].type == RenderLightType::Point &&
          view.GetLights()[1].position == glm::vec3(1, 2, 3) && view.GetLights()[1].range == 3 &&
          view.GetLights()[2].type == RenderLightType::Spot, "Scene did not publish directional, point and spot lights");
    Check(view.GetPrimitives().size() == 1 && view.GetPrimitives().front()->meshBatches.size() == 2 &&
          view.GetDirectionalLight().intensity == 0.5f, "World did not publish one primitive with its visible sections");
    PrimitiveSceneProxy* proxy = view.GetPrimitives().front();
    const MeshBatch* stableSection = proxy->meshBatches.data();
    TransformComponent& transform = *registry.TryGet<TransformComponent>(model);
    transform.position = {4, 2, -5};
    transform.rotationDegrees.z = 45.0f;
    world.UpdateScene();
    Check(view.GetPrimitives().front() == proxy && proxy->meshBatches.data() == stableSection &&
          proxy->localToWorld == transform.LocalToWorld(), "A transform edit rebuilt the proxy or its geometry");
    view.RemovePrimitive(proxy);
    world.UpdateScene();
    Check(view.GetPrimitives().empty(), "Unchanged world state undid an explicit primitive removal");
    view.AddPrimitive(proxy);
    mesh.sectionIndex = 1;
    world.UpdateScene();
    Check(view.GetPrimitives().front() == proxy && proxy->meshBatches.size() == 1 && proxy->meshBatches.front().firstVertex == 3,
          "Changing sections failed to update the existing entity proxy");
    registry.TryGet<VisibilityComponent>(model)->visible = false;
    world.UpdateScene();
    Check(view.GetPrimitives().empty(), "Hidden entity remained registered");
    view.AddPrimitive(proxy);
    mesh.sectionIndex = 0;
    world.UpdateScene();
    Check(view.GetPrimitives().empty() && proxy->meshBatches.size() == 1 && proxy->meshBatches.front().firstVertex == 0,
          "Rebinding a hidden entity kept its manually registered proxy in the scene");
    registry.TryGet<VisibilityComponent>(model)->visible = true;
    world.UpdateScene();
    Check(view.GetPrimitives().size() == 1 && view.GetPrimitives().front() == proxy, "Visibility discarded the entity proxy");
    mesh.asset = "Unregistered.glb";
    world.UpdateScene();
    Check(view.GetPrimitives().empty(), "Missing mesh asset left an old primitive in the rendering view");
    mesh.asset = assetKey;
    world.UpdateScene();
    registry.Remove<StaticMeshComponent>(model);
    world.UpdateScene();
    Check(view.GetPrimitives().empty(), "Removing a component left a primitive in the rendering view");
    registry.Add<StaticMeshComponent>(model) = {0, assetKey};
    world.UpdateScene();
    registry.DestroyEntity(model);
    world.UpdateScene();
    Check(view.GetPrimitives().empty(), "Deleting an entity left a dangling primitive");
    world.ReplaceWorld(EntityRegistry{});
    Check(world.UpdateScene().GetDirectionalLight().intensity == 0.0f, "Replacing the world left its old directional light active");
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
    backend.DestroyTexture(sampled);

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

static void CheckFrameUploads(MikuEngine& engine, RenderSystem& system, uint32 frameCount)
{
    RenderBackend* backend = system.GetRenderBackend();
    RenderGraphResourcePool* pool = system.GetRenderGraphResourcePool();
    // Wrap the frame ring twice. Each submitted copy must see the value written for its own frame.
    const uint32 samples = 2 * frameCount + 1;
    const RenderBackendBufferDescription desc = RenderBackendBufferDescription::CreateReadback(samples * sizeof(uint32));
    RenderGraphPersistentBuffer* readback = pool->AllocateBuffer(desc, "FrameUploadReadback");
    for (uint32 sample = 0; sample < samples; ++sample)
    {
        Check(engine.Tick(0.0f), "Cannot open an upload frame");
        const uint32 value = sample + 1;
        RenderGraph upload(&system.GetFrameArena(), pool, nullptr);
        const RenderGraphBufferHandle target = upload.ImportExternalBuffer(readback, "FrameUploadReadback");
        upload.UploadBufferDeferred(target, &value, sizeof(value), RenderGraphSourceDataLifetimeHint::ValidUntilExecution,
                                    sample * sizeof(value));
        RenderBackendCommandList commands(&system.GetFrameArena());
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
                Check(engine.Tick(1.f / 60.f), "Cannot start skeletal pose benchmark frame");
                mesh->boneRotations[bones[joint].name] = {float(frame + 1), 0, 0};
                const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
                glm::vec3 low, high;
                Check(world.GetEntityMeshBounds(entity, low, high) && !world.UpdateScene().GetPrimitives().empty(),
                      "Pose drag lost posed bounds or the render proxy");
                const std::chrono::duration<double, std::milli> elapsed = std::chrono::steady_clock::now() - start;
                if (frame >= 4) { samples.push_back(elapsed.count()); }
                Check(engine.EndFrame(), "Cannot finish skeletal pose benchmark frame");
            }
            std::sort(samples.begin(), samples.end());
            MIKU_CORE_INFO("Pose drag [{}] bone={} vertices={} median={:.3f}ms p95={:.3f}ms (bounds + update + submit, 24 samples)",
                           test.first, bones[joint].name, asset.vertices.size(), samples[12], samples[22]);
            mesh->boneRotations.clear();
            world.UpdateScene();
        }
        break;
    }
}

static void CheckModelTextureOverrides(World& world, MeshComponent& mesh, const std::filesystem::path& root,
                                       const std::vector<uint8>& baseline,
                                       const std::function<std::vector<uint8>(const char*)>& capture)
{
    MeshMaterialOverride& fabric = mesh.materialOverrides["Fabric"];
    fabric.visible = false;
    const std::vector<uint8> withoutFabric = capture("model-texture-isolate-slot.png");
    fabric.visible = true;
    Check(withoutFabric != baseline && world.RegisterModelTexture(root, "Jade.png"), "Model texture fixture is missing");

    const std::pair<MeshTextureChannel, const char*> channels[] = {
        {MeshTextureChannel::BaseColor, "base"}, {MeshTextureChannel::ToonRamp, "ramp"}, {MeshTextureChannel::SphereMap, "sphere"}
    };
    for (const std::pair<MeshTextureChannel, const char*>& channel : channels)
    {
        const std::string prefix = std::string("model-texture-") + channel.second;
        fabric.textures[channel.first] = "Jade.png";
        const std::vector<uint8> changed = capture((prefix + "-changed.png").c_str());
        Check(changed != baseline, "A model texture override did not reach the GPU");
        for (size_t pixel = 0; pixel < baseline.size(); pixel += 4)
        {
            if (std::memcmp(baseline.data() + pixel, withoutFabric.data() + pixel, 4) == 0)
            { Check(std::memcmp(baseline.data() + pixel, changed.data() + pixel, 4) == 0, "Texture edit leaked outside its slot"); }
        }
        fabric.textures[channel.first].clear();
        const std::vector<uint8> cleared = capture((prefix + "-cleared.png").c_str());
        Check(cleared != changed, "Clearing a texture left the override bound");
        Check((cleared == baseline) == (channel.first == MeshTextureChannel::BaseColor),
              "Clear should produce white base color or disable an imported ramp/sphere");
        fabric.textures.erase(channel.first);
        Check(capture((prefix + "-restored.png").c_str()) == baseline, "Reset did not restore the imported slot pixels");
    }
    const uint8 transparent[] = {255, 255, 255, 0};
    Check(stbi_write_png((root / "Transparent.png").string().c_str(), 1, 1, 4, transparent, 4) &&
          world.RegisterModelTexture(root, "Transparent.png"), "Cannot register transparent texture");
    fabric.textures[MeshTextureChannel::BaseColor] = "Transparent.png";
    Check(capture("model-texture-alpha-cutout.png") == withoutFabric, "Replacing base alpha did not mask both slot sections");
}

static void CheckCustomSurfaceParameters(World& world, MeshComponent& mesh, const std::filesystem::path& root,
                                         const std::function<std::vector<uint8>(const char*)>& capture)
{
    const std::string shader = "Parameterized.shader";
    const std::filesystem::path descriptor = root / shader, source = root / "Parameterized.hlsl";
    const auto writeShader = [&](bool glow) {
        std::ofstream description(descriptor);
        description << R"({"version":3,"source":"Parameterized.hlsl","entry":"PSMain","parameters":[)"
                    << R"({"name":"Progress","type":"float","default":1},{"name":"Mask","type":"Texture2D","default":"white"})";
        if (glow) { description << R"(,{"name":"GlowStrength","type":"float","default":0.15})"; }
        description << "]}";
        std::ofstream program(source);
        program << "float4 PSMain(VertexOutput input) : SV_Target {\n"
                   "    Texture2D<float4> mask = GetMask();\n"
                   "    float3 result = mask.Sample(linearWrap, input.uv).rgb * GetProgress();\n";
        if (glow) { program << "    result += GetGlowStrength();\n"; }
        program << "    return SurfaceOutput(result, 1);\n}\n";
    };
    writeShader(false);
    Check(world.RegisterShaderAsset(root, shader), "Failed to compile a parameterized surface shader");
    mesh.shaderAsset = shader;
    const std::vector<uint8> original = capture("parameters-original.png");
    const ShaderParameterValue dim{ShaderParameterType::Float, {.25f}, {}};
    mesh.materialOverrides["Fabric"].shaderParameters["Progress"] = dim;
    const std::vector<uint8> numeric = capture("parameters-scalar.png");
    mesh.materialOverrides.clear();
    mesh.materialOverrides["Fabric [2]"].shaderParameters["Mask"] = {ShaderParameterType::Texture2D, {}, "Copper.png"};
    const std::vector<uint8> texture = capture("parameters-texture.png");
    mesh.materialOverrides["Fabric"].shaderParameters["Progress"] = dim;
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

    const std::string standalone = "InlineSurface.hlsl";
    std::ofstream(root / standalone) << R"hlsl(
        float Progress = 1.0;
        Texture2D Mask;
        float4 PSMain(VertexOutput input) : SV_Target
        {
            return SurfaceOutput(Mask.Sample(linearWrap, input.uv).rgb * Progress, 1);
        }
    )hlsl";
    std::string standaloneError;
    const bool registered = world.RegisterShaderAsset(root, standalone, &standaloneError);
    Check(registered, standaloneError.c_str());
    mesh.shaderAsset = standalone;
    Check(capture("parameters-standalone.png") == combined,
          "A standalone shader did not reproduce the two independent bindless slot overrides");
    mesh.shaderAsset = shader;
    world.DiscardUnusedShaderAsset(standalone);
    mesh.materialOverrides.clear();
    Check(capture("parameters-restored.png") == original, "Clearing parameter overrides did not restore slot defaults");

    mesh.materialOverrides["Fabric [2]"].shaderParameters["Mask"] = {ShaderParameterType::Texture2D, {}, ShaderDefaultWhiteTexture};
    Check(capture("parameters-white.png") != original, "The built-in white texture did not override a model texture");
    const uint8 gray[] = {128, 128, 128, 255};
    const std::filesystem::path grayFile = root / "Gray.png";
    Check(stbi_write_png(grayFile.string().c_str(), 1, 1, 4, gray, 4) &&
          world.RegisterShaderTexture(root, "Gray.png"), "Could not register the mid-gray mask");
    mesh.materialOverrides["Fabric [2]"].shaderParameters["Progress"] = {ShaderParameterType::Float, {128.f / 255.f}, {}};
    const std::vector<uint8> referenceGray = capture("parameters-half-white.png");
    mesh.materialOverrides["Fabric [2]"].shaderParameters.erase("Progress");
    mesh.materialOverrides["Fabric [2]"].shaderParameters["Mask"].texture = "Gray.png";
    Check(capture("parameters-gray.png") == referenceGray, "Mid-gray data texture was not sampled as 128/255");
    mesh.materialOverrides.clear();
    world.DiscardUnusedShaderTexture("Gray.png");
    MeshMaterialOverride& dualView = mesh.materialOverrides["Fabric [2]"];
    dualView.textures[MeshTextureChannel::BaseColor] = "Jade.png";
    const MeshBatch& dualBatch = world.UpdateScene().GetPrimitives().front()->meshBatches[2];
    Check(dualBatch.baseColorTexture->GetDesc().format == RenderBackendTextureFormat::R8G8B8A8UnormSrgb &&
          dualBatch.surfaceParameterTextures.size() == 1 &&
          dualBatch.surfaceParameterTextures.front().texture->GetDesc().format == RenderBackendTextureFormat::R8G8B8A8Unorm,
          "The same asset lost its separate color and data views");
    const std::filesystem::path copper = root / "Copper.png", jade = root / "Jade.png";
    const std::filesystem::path backup = root / "Jade-original.png";
    std::filesystem::copy_file(jade, backup, std::filesystem::copy_options::overwrite_existing);
    std::filesystem::copy_file(copper, jade, std::filesystem::copy_options::overwrite_existing);
    Check(world.ReloadTexture(root, "Jade.png") && capture("parameters-reloaded-texture.png") == texture,
          "Texture reload did not update every draw using the old descriptor");
    const MeshBatch& reloaded = world.UpdateScene().GetPrimitives().front()->meshBatches[2];
    RenderGraphPersistentTexture* workingColor = reloaded.baseColorTexture;
    RenderGraphPersistentTexture* workingData = reloaded.surfaceParameterTextures.front().texture;
    std::ofstream(jade, std::ios::binary) << "invalid image";
    std::string error;
    Check(!world.ReloadTexture(root, "Jade.png", &error) && !error.empty() &&
          capture("parameters-failed-texture.png") == texture, "A failed texture reload replaced the working descriptor");
    const MeshBatch& preserved = world.UpdateScene().GetPrimitives().front()->meshBatches[2];
    Check(preserved.baseColorTexture == workingColor && preserved.surfaceParameterTextures.front().texture == workingData,
          "A failed reload partially replaced the color or data view");
    std::filesystem::copy_file(backup, jade, std::filesystem::copy_options::overwrite_existing);
    Check(world.RegisterShaderTexture(root, "Jade.png", nullptr, true) && capture("parameters-original-texture.png") == original,
          "Restoring the texture did not restore its sampled pixels");
    std::ofstream(source) << "invalid hlsl";
    Check(!world.RegisterShaderAsset(root, shader, &error, true) && !error.empty() &&
          capture("parameters-failed-reload.png") == original, "A failed shader reload replaced the active program");
    writeShader(true);
    Check(world.RegisterShaderAsset(root, shader, &error, true) &&
          capture("parameters-extended.png") != original, "A newly declared shader parameter had no effect");
    mesh.shaderParameters["GlowStrength"] = {ShaderParameterType::Float, {0.f}, {}};
    Check(capture("parameters-zero-glow.png") == original, "New mesh-level scalar did not override the shader default");
    mesh.shaderParameters.clear();
    mesh.shaderAsset.clear();
    mesh.materialOverrides.clear();
    world.DiscardUnusedShaderAsset(shader);
}

static void CheckMaterialSlotsAndSkin(World& world, glm::vec3 center, float size, const std::filesystem::path& output,
                                      const std::function<std::vector<uint8>(const char*)>& capture)
{
    SceneAsset asset{};
    asset.name = "Segmented rig";
    asset.contentRoot = std::filesystem::absolute(output / "RigShaders");
    std::filesystem::create_directories(asset.contentRoot);
    const std::string toon = "Original.shader", lit = "Main.shader", unlit = "Accent.shader";
    std::ofstream(asset.contentRoot / toon) << R"({"version":2,"program":"toon"})";
    std::ofstream(asset.contentRoot / lit) << R"({"version":2,"program":"lit"})";
    std::ofstream(asset.contentRoot / unlit) << R"({"version":2,"program":"unlit"})";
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
    asset.materials.resize(3);
    asset.materials[0].name = asset.materials[1].name = "Fabric";
    asset.materials[0].baseColorFactor = {.2f, .6f, .35f, 1};
    asset.materials[0].alphaMode = MaterialAlphaMode::Mask;
    asset.materials[0].defaultShader = toon;
    asset.materials[0].rampTexture = warmMap;
    asset.materials[0].sphereTexture = warmMap;
    asset.materials[0].sphereMode = SphereMapMode::Add;
    asset.materials[0].shaderParameters["Mask"] = {ShaderParameterType::Texture2D, {}, "Copper.png"};
    asset.materials[1].baseColorFactor = {.65f, .25f, .4f, 1};
    asset.materials[1].defaultShader = lit;
    asset.materials[1].rampTexture = coolMap;
    asset.materials[1].sphereTexture = coolMap;
    asset.materials[1].sphereMode = SphereMapMode::Multiply;
    asset.materials[1].shaderParameters["Mask"] = {ShaderParameterType::Texture2D, {}, "Jade.png"};
    asset.materials[2].name = "Unused";
    asset.materials[2].baseColor = "UnusedMissingTexture";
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

    World loaded("Imported");
    EntityRegistry invalid;
    const SceneEntity pending = invalid.CreateEntity("Staged");
    invalid.Add<SkeletalMeshComponent>(pending).boneRotations["Unknown"] = {0, 0, 20};
    const SceneEntity existing = loaded.GetEntityRegistry().CreateEntity("Existing");
    Check(!loaded.Load(asset, nullptr, &invalid) && loaded.GetEntityRegistry().IsValid(existing) &&
              invalid.IsValid(pending) && !loaded.FindMeshAsset("") && !loaded.HasShaderAsset(toon),
          "An invalid sidecar modified the live world");
    Check(loaded.Load(asset), "Could not load a new rigged asset after a rejected sidecar");
    const EntityRegistry& imported = loaded.GetEntityRegistry();
    const SceneEntity importedModel = imported.GetEntities()[1];
    Check(imported.IsValid(existing) && imported.GetEntities().size() == 3 &&
              imported.TryGet<SkeletalMeshComponent>(importedModel) &&
              imported.TryGet<NameComponent>(importedModel)->name == asset.name &&
              loaded.UpdateScene().GetPrimitives().size() == 1,
          "Loading a rig must create one named skeletal model and one light");
    const std::string key = "Models/RigFixture.gltf";
    Check(world.RegisterMeshAsset(key, asset) && world.RegisterShaderAsset(asset.contentRoot, unlit) &&
              world.RegisterShaderAsset(asset.contentRoot, legacy),
          "Cannot register rig fixture");
    const MeshAssetInfo* info = world.FindMeshAsset(key);
    Check(info && info->materialSlots == std::vector<std::string>{"Fabric", "Fabric [2]"} &&
              info->sectionMaterialSlots == std::vector<uint32>{0, 0, 1} &&
              info->defaultShaders == std::vector<std::string>{toon, lit},
          "Material slots did not follow imported material indices or did not disambiguate duplicate names");
    world.DiscardUnusedShaderAsset(toon);
    Check(world.HasShaderAsset(toon), "Discarded a shader still used as a source-material default");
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
    Check(ray({-.43f, -.25f, 0}, hit) && hit.entity == model && hit.materialSlot == "Fabric" && ray({-.43f, .16f, 0}, hit) &&
              hit.materialSlot == "Fabric" && ray({.4f, -.15f, 0}, hit) && hit.materialSlot == "Fabric [2]",
          "Picking sections that share a real material returned inconsistent slots");
    const std::vector<uint8> baseline = capture("slots-original.png");
    const PrimitiveSceneProxy* proxy = world.UpdateScene().GetPrimitives().front();
    Check(proxy->meshBatches.size() == 3 && proxy->meshBatches[0].pixelShader &&
              proxy->meshBatches[0].pixelShader == proxy->meshBatches[1].pixelShader &&
              proxy->meshBatches[0].pixelShader != proxy->meshBatches[2].pixelShader,
          "Default surface programs did not reach batches");
    RenderGraphPersistentBuffer* bindBuffer = proxy->meshBatches[0].vertexBuffer;
    CheckModelTextureOverrides(world, mesh, asset.contentRoot, baseline, capture);
    Check(!ray({-.43f, -.25f, 0}, hit) && !ray({-.43f, .16f, 0}, hit) &&
          ray({.4f, -.15f, 0}, hit) && hit.materialSlot == "Fabric [2]", "Alpha picking ignored the slot's replacement base color");
    mesh.materialOverrides.erase("Fabric");
    Check(ray({-.43f, -.25f, 0}, hit) && hit.materialSlot == "Fabric", "Reset did not restore the imported alpha mask");
    world.DiscardUnusedModelTexture("Transparent.png");
    Check(!world.HasModelTexture("Transparent.png"), "An unused override retained its GPU resource");
    CheckCustomSurfaceParameters(world, mesh, asset.contentRoot, capture);
    mesh.shaderAsset = toon;
    const std::vector<uint8> sharedProgram = capture("slots-shared-toon.png");
    const MeshBatch& firstSlot = proxy->meshBatches[0];
    const MeshBatch& secondSlot = proxy->meshBatches[2];
    Check(firstSlot.pixelShader == secondSlot.pixelShader && firstSlot.rampTexture && secondSlot.rampTexture &&
          firstSlot.rampTexture == firstSlot.sphereTexture && secondSlot.rampTexture == secondSlot.sphereTexture &&
          firstSlot.sphereTexture != secondSlot.sphereTexture && firstSlot.sphereMode == SphereMapMode::Add &&
          secondSlot.sphereMode == SphereMapMode::Multiply && sharedProgram != baseline,
          "Applying a shared shader lost the model slots' distinct textures or uploaded a lookup twice");
    mesh.shaderAsset = lit;
    const std::vector<uint8> sharedLit = capture("slots-shared-lit.png");
    Check(!proxy->meshBatches[0].rampTexture && !proxy->meshBatches[2].rampTexture &&
          proxy->meshBatches[0].sphereTexture && proxy->meshBatches[2].sphereTexture,
          "Lit shader failed to bind the supported inputs");
    mesh.materialOverrides["Fabric [2]"].shaderAsset = legacy;
    Check(capture("slots-legacy-texture.png") != sharedLit && proxy->meshBatches[2].sphereMode == SphereMapMode::Add,
          "Legacy preset parameters no longer affect the resulting pixels");
    mesh.materialOverrides.erase("Fabric [2]");
    Check(capture("slots-shared-lit-restored.png") == sharedLit, "Clearing the legacy shader lost slot-owned texture bindings");
    mesh.materialOverrides["Fabric"].shaderAsset = unlit;
    mesh.materialOverrides["Fabric"].tint = {.4f, .5f, .6f, 1};
    mesh.materialTint = {.75f, .75f, .75f, 1};
    Check(capture("slots-overrides.png") != baseline &&
              !proxy->meshBatches[0].rampTexture && !proxy->meshBatches[0].sphereTexture &&
              proxy->meshBatches[0].sphereMode == SphereMapMode::None &&
              proxy->meshBatches[0].pixelShader == proxy->meshBatches[1].pixelShader &&
              proxy->meshBatches[0].pixelShader != proxy->meshBatches[2].pixelShader &&
              proxy->meshBatches[0].baseColorFactor ==
                  asset.materials[0].baseColorFactor * mesh.materialOverrides["Fabric"].tint &&
              proxy->materialTint == mesh.materialTint,
          "Instance and slot shader/tint precedence failed");
    world.DiscardUnusedShaderAsset(unlit);
    Check(world.HasShaderAsset(unlit), "Discarded a shader referenced by a material slot");
    mesh.materialOverrides["Fabric"].tint.a = 0;
    Check(!ray({-.43f, -.25f, 0}, hit), "A fully masked material slot intercepted a ray");
    mesh.materialOverrides["Fabric"].visible = false;
    glm::vec3 minimum, maximum;
    Check(world.GetEntityMeshBounds(model, minimum, maximum) && minimum.x == .18f &&
              world.UpdateScene().GetPrimitives().front()->meshBatches.size() == 1 && !ray({-.43f, .16f, 0}, hit),
          "Hidden material affected bounds, picking, or submitted batches");
    Check(!world.ReplaceMeshAsset(key, SceneAsset{}) && world.FindMeshAsset(key) == info,
          "A failed reimport removed the visible asset");
    SceneAsset renamed = asset;
    renamed.materials[0].name = "Renamed";
    renamed.materials[1].name = "Other";
    Check(!world.ReplaceMeshAsset(key, renamed), "Reimport silently dropped a live slot override");
    mesh.shaderAsset.clear();
    mesh.materialOverrides.clear();
    mesh.materialTint = glm::vec4(1);
    Check(capture("slots-restored.png") == baseline, "Clearing slot overrides failed to restore source-material pixels");

    mesh.boneRotations["Tip"] = {0, 0, 90};
    Check(world.GetEntityMeshBounds(model, minimum, maximum) && std::abs(maximum.x - .42f) < 1e-5f &&
              std::abs(maximum.y - .48f) < 1e-5f && world.GetMeshBounds(mesh, minimum, maximum) && maximum.x == .60f,
          "Entity bounds and bind bounds did not distinguish the pose");
    Check(!ray({.4f, -.15f, 0}, hit) && ray({.27f, .28f, 0}, hit) && hit.entity == model && hit.materialSlot == "Fabric [2]",
          "Picking did not follow the deformed triangle before rendering");
    const std::vector<uint8> posed = capture("skin-posed.png");
    RenderGraphPersistentBuffer* posedBuffer = proxy->meshBatches[0].vertexBuffer;
    Check(posed != baseline && posedBuffer != bindBuffer && capture("skin-steady.png") == posed &&
              proxy->meshBatches[0].vertexBuffer == posedBuffer,
          "A pose did not change pixels or did not reuse its GPU buffer");
    mesh.boneRotations["Tip"] = {0, 0, 45};
    Check(capture("skin-45.png") != posed && proxy->meshBatches[0].vertexBuffer == posedBuffer,
          "Updating an existing pose did not reuse its vertex buffer");
    mesh.boneRotations["Base"] = {0, 0, 30};
    const std::vector<uint8> combined = capture("skin-combined.png");
    mesh.boneRotations = {{"Base", {0, 0, 5}}};
    Check(capture("skin-base-only.png") != combined, "Parent and child edits did not affect the result");
    mesh.boneRotations["Base"] = {0, 0, 30};
    Check(world.GetEntityMeshBounds(model, minimum, maximum), "Queued parent pose lost its bounds");
    mesh.boneRotations["Tip"] = {0, 0, 45};
    Check(capture("skin-combined-incremental.png") == combined, "A second pose change before drawing lost a dirty vertex range");
    mesh.boneRotations.clear();
    Check(capture("skin-bind.png") == baseline && proxy->meshBatches[0].vertexBuffer == bindBuffer,
          "Clearing the pose did not restore shared bind geometry");
    const SceneEntity other = registry.CreateEntity("Static use of the same rig");
    registry.Add<StaticMeshComponent>(other).asset = key;
    registry.TryGet<TransformComponent>(other)->position = center + glm::vec3(30 * size, 0, 0);
    mesh.boneRotations["Tip"] = {0, 0, 90};
    const std::vector<PrimitiveSceneProxy*>& instances = world.UpdateScene().GetPrimitives();
    Check(instances.size() == 2 && instances[1]->meshBatches.front().vertexBuffer == bindBuffer &&
              instances[0]->meshBatches.front().vertexBuffer == posedBuffer,
          "Two instances leaked a bone pose into the same mesh asset");
    registry.DestroyEntity(other);
    registry.DestroyEntity(model);
    world.UpdateScene();
    SceneAsset reference = asset;
    reference.skeleton->bones[0].inverseBind = glm::mat4(1);
    const std::string referenceKey = "Models/DefaultIdentityInverseBind.gltf";
    Check(world.RegisterMeshAsset(referenceKey, reference), "Cannot register nonidentity reference surface");
    const SceneEntity neutral = registry.CreateEntity("Reference pose");
    registry.SetMeshType(neutral, true);
    registry.GetMesh(neutral)->asset = referenceKey;
    registry.TryGet<TransformComponent>(neutral)->position = center;
    registry.TryGet<TransformComponent>(neutral)->scale = glm::vec3(size);
    Check(world.GetEntityMeshBounds(neutral, minimum, maximum) && std::abs(maximum.x - .72f) < 1e-5f &&
              ray({.68f, -.28f, 0}, hit) && hit.entity == neutral && hit.materialSlot == "Fabric [2]",
          "The default identity inverse-bind matrix did not move the reference bounds or triangles");
    const std::vector<uint8> referenceImage = capture("skin-reference.png");
    Check(referenceImage != baseline, "Default joint transforms were absent from GPU reference geometry");
    RenderGraphPersistentBuffer* referenceBuffer = world.UpdateScene().GetPrimitives().front()->meshBatches[0].vertexBuffer;
    registry.GetMesh(neutral)->materialOverrides["Fabric"].textures[MeshTextureChannel::BaseColor] = "Jade.png";
    const std::vector<uint8> rigTexture = capture("model-texture-rig-reference.png");
    Check(rigTexture != referenceImage, "Reference pose ignored its base color override");
    registry.SetMeshType(neutral, false);
    Check(capture("model-texture-static-reference.png") == rigTexture, "Static and skeletal components bound different slot overrides");
    registry.GetMesh(neutral)->materialOverrides.clear();
    Check(capture("skin-static-reference.png") == referenceImage &&
              world.UpdateScene().GetPrimitives().front()->meshBatches[0].vertexBuffer == referenceBuffer,
          "The static form of a skinned mesh did not share its evaluated reference geometry");
    // An unmigrated model still obtains its slot texture from its original v1 descriptor.
    reference.materials[1].defaultShader = legacy;
    reference.materials[1].sphereTexture.clear();
    reference.materials[1].sphereMode = SphereMapMode::None;
    Check(world.ReplaceMeshAsset(referenceKey, reference), "Cannot register legacy source shader parameters");
    const std::vector<uint8> legacyImage = capture("slots-original-legacy-model.png");
    registry.GetMesh(neutral)->materialOverrides["Fabric [2]"].shaderAsset = lit;
    Check(capture("slots-generic-on-legacy-model.png") == legacyImage &&
          world.UpdateScene().GetPrimitives().front()->meshBatches[2].sphereMode == SphereMapMode::Add,
          "Choosing a generic shader lost a legacy model's source slot texture");
    registry.DestroyEntity(neutral);
    world.DiscardUnusedMeshAsset(referenceKey);
    world.DiscardUnusedMeshAsset(key);
    world.DiscardUnusedShaderAsset(unlit);
    world.DiscardUnusedShaderAsset(legacy);
    Check(!world.HasShaderAsset(toon) && !world.HasShaderAsset(unlit) && !world.HasShaderAsset(legacy) &&
          !world.HasShaderTexture("Copper.png") && !world.HasShaderTexture("Jade.png"),
          "Discarded mesh or slot retained unreferenced shader resources");
}

int wmain(int argc, wchar_t** argv)
{
    Log::Init();
    {
        Check(argc >= 2 && argc <= 4, "Usage: RenderSmokeTests <new-evidence-directory> [project-root [pose-probe-bone-name]]");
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
        RenderSystem* system = engine->GetSubsystem<RenderSystem>();
        RenderBackend* backend = system->GetRenderBackend();
        RuntimeAssetDatabase* database = engine->GetSubsystem<AssetSystem>()->GetAssetDatabase();
        const std::optional<ProjectDescriptor> project = ProjectDescriptor::Discover(root);
        Check(project.has_value(), "No .project found in the supplied root");
        std::filesystem::path manifestPath = project->startupScene;
        if (AssetFileExtensions::IsScene(manifestPath.extension().u8string()))
        {
            EntityRegistry startup;
            Check(LoadSceneWorld(manifestPath, startup), "Cannot read the project startup scene");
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
        std::unique_ptr<World> world = std::make_unique<World>("SmokeScene");
        Check(world->Load(*asset), "Cannot populate smoke test world");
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
        CheckFrameUploads(*engine, *system, DefaultFramesInFlight);
        RenderBackendSwapChainHandle swapChain = backend->CreateSwapChain(&swapDesc);
        Check(swapChain, "Cannot create smoke test swap chain");
        SceneRenderTarget display;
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
        const auto frame = [&](const char* filename = nullptr, bool shifted = false) {
            window.ProcessEvents();
            if (window.GetState() == WindowState::Minimized)
            {
                if (!filename) { return false; }
                MIKU_CORE_INFO("Waiting for a drawable window to capture {}", filename);
                glfwRestoreWindow(window.GetGLFWwindow());
                WaitFor(window, [&] { return window.GetState() != WindowState::Minimized; });
            }
            Check(engine->Tick(1.0f / 60.0f), "Cannot start a scene frame");
            const uint32 width = window.GetWidth(), height = window.GetHeight();
            if (width != swapDesc.width || height != swapDesc.height)
            {
                swapDesc.width = width; swapDesc.height = height;
                backend->ResizeSwapChain(swapChain, &swapDesc.width, &swapDesc.height);
            }
            const RenderBackendTextureHandle previous = display.GetHandle();
            const bool sameSize = display.GetWidth() == width && display.GetHeight() == height;
            Check(system->ResizeSceneTarget(display, width, height, "SmokeDisplay"), "Cannot prepare scene render target");
            Check(display.GetHandle() && display.GetWidth() == width && display.GetHeight() == height,
                  "Scene render target dimensions or handle are invalid");
            Check((previous == display.GetHandle()) == sameSize, "Scene render target handle did not follow the window resize");
            EditorCamera camera;
            camera.FrameBounds(asset->boundsMin, asset->boundsMax, width, height);
            SceneViewDescription desc{};
            desc.scene = &world->UpdateScene();
            desc.cameraPosition = camera.position;
            if (shifted) { desc.cameraPosition.x += glm::length(asset->boundsMax - asset->boundsMin) * 0.1f; }
            desc.cameraForwardVector = camera.forward;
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
            }
            desc.SetRenderTarget(display);
            SceneView view(desc);
            Check(system->RenderSceneView(view), "Cannot render the viewport");
            const RenderBackendTextureHandle backBuffer = system->CopyDisplayToSwapChain(display, swapChain);
            Check(backBuffer, "Cannot copy scene render target to the swap chain");
            if (filename) { captured = Capture(backend, backBuffer, width, height, output / filename); }
            Check(backend->PresentSwapChain(swapChain), "Present failed");
            Check(engine->EndFrame(), "Cannot fence the scene frame");
            return true;
        };
        Check(frame("first.png"), "Initial frame was skipped");
        const std::vector<uint8> first = captured;
        CheckImage(first, 1280, 720);
        for (int i = 0; i < 59; ++i) { frame(); }
        frame("steady.png");
        Check(first == captured, "Persistent resources changed across frames");
        frame("camera.png", true);
        Check(first != captured, "Explicit SceneView camera was ignored");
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

        RenderScene* renderScene = &world->UpdateScene();
        const std::vector<PrimitiveSceneProxy*> registeredPrimitives = renderScene->GetPrimitives();
        const size_t meshCount = registeredPrimitives.size();
        Check(meshCount > 0, "Scene did not register a drawable mesh");
        renderScene->AddPrimitive(registeredPrimitives.front());
        Check(renderScene->GetPrimitives().size() == meshCount, "Duplicate mesh registration");
        for (PrimitiveSceneProxy* mesh : registeredPrimitives) { renderScene->RemovePrimitive(mesh); }
        renderScene->RemovePrimitive(registeredPrimitives.front());
        frame("removed.png");
        Check(captured != first && renderScene->GetPrimitives().empty(), "RemovePrimitive did not affect rendering");
        const std::vector<uint8> emptyFrame = captured;
        for (PrimitiveSceneProxy* mesh : registeredPrimitives) { renderScene->AddPrimitive(mesh); }
        frame("readded.png");
        Check(captured == first, "AddPrimitive did not restore rendering");
        EntityRegistry& registry = world->GetEntityRegistry();
        SceneEntity lightEntity = NullSceneEntity;
        struct EditableMesh { SceneEntity entity; MeshComponent renderer; TransformComponent transform; bool skeletal; };
        std::vector<EditableMesh> meshes;
        for (const SceneEntity entity : registry.GetEntities())
        {
            const MeshComponent* renderer = registry.GetMesh(entity);
            if (renderer && registry.TryGet<VisibilityComponent>(entity)->visible)
            { meshes.push_back({entity, *renderer, *registry.TryGet<TransformComponent>(entity), registry.TryGet<SkeletalMeshComponent>(entity) != nullptr}); }
            if (registry.TryGet<DirectionalLightComponent>(entity)) { lightEntity = entity; }
        }
        Check(meshes.size() == 1 && meshes.front().renderer.sectionIndex == MeshComponent::AllSections && lightEntity != NullSceneEntity, "Imported model should expose one editable mesh instance and a light");
        const float sceneExtent = glm::length(asset->boundsMax - asset->boundsMin);
        for (const EditableMesh& mesh : meshes) { registry.TryGet<TransformComponent>(mesh.entity)->position.x += sceneExtent * 0.25f; }
        frame("ecs-transform.png");
        Check(captured != first, "Editing an entity transform did not move its mesh");
        for (const EditableMesh& mesh : meshes) { *registry.TryGet<TransformComponent>(mesh.entity) = mesh.transform; }
        frame("ecs-transform-restored.png");
        Check(captured == first, "Restoring the transform did not restore rendering");

        for (const EditableMesh& mesh : meshes) { registry.TryGet<VisibilityComponent>(mesh.entity)->visible = false; }
        frame("ecs-hidden.png");
        Check(captured == emptyFrame && world->UpdateScene().GetPrimitives().empty(), "Hidden mesh remained visible");
        for (const EditableMesh& mesh : meshes) { registry.TryGet<VisibilityComponent>(mesh.entity)->visible = true; }
        frame("ecs-visible.png");
        Check(captured == first, "Restoring entity visibility did not restore rendering");
        for (const EditableMesh& mesh : meshes) { Check(mesh.skeletal ? registry.Remove<SkeletalMeshComponent>(mesh.entity) : registry.Remove<StaticMeshComponent>(mesh.entity), "Could not remove mesh renderer"); }
        frame("ecs-mesh-removed.png");
        Check(captured == emptyFrame, "Removing the mesh component retained a drawable");
        for (const EditableMesh& mesh : meshes) { registry.SetMeshType(mesh.entity, mesh.skeletal); *registry.GetMesh(mesh.entity) = mesh.renderer; }
        frame("ecs-mesh-added.png");
        Check(captured == first && world->UpdateScene().GetPrimitives().size() == meshCount,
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
        geometry.materials = {{"Blue",{}}, {"Green",{}}, {"Outline",{},true}};
        geometry.materials[0].baseColorFactor = {0.15f,0.25f,1,1};
        geometry.materials[1].baseColorFactor = {0.2f,1,0.1f,1};
        const std::string assetKey = "Props/Triangles.glb";
        CheckWorldSceneUpdates(geometry, assetKey);
        geometry.materials[1].baseColor = manifestPath;
        Check(!world->RegisterMeshAsset(assetKey, geometry) && !world->FindMeshAsset(assetKey) && world->UpdateScene().GetPrimitives().size() == meshCount,
              "Adding a broken asset changed the loaded scene");
        geometry.materials[1].baseColor.clear();
        world->RegisterMeshAsset(assetKey, geometry);
        const MeshAssetInfo* info = world->FindMeshAsset(assetKey);
        world->RegisterMeshAsset(assetKey, {});
        glm::vec3 min, max;
        Check(info && world->FindMeshAsset(assetKey) == info && info->sectionNames.size() == 3 &&
              world->GetMeshBounds({StaticMeshComponent::AllSections, assetKey}, min, max) &&
              min == glm::vec3(-0.6f,-0.2f,0) && max == glm::vec3(0.6f,0.3f,0) &&
              world->GetMeshBounds({1, assetKey}, min, max) && min.x == 0.1f && max.x == 0.6f,
              "Duplicate registration or section bounds changed the asset");
        for (const StaticMeshComponent& invalid : {StaticMeshComponent{3, assetKey}, StaticMeshComponent{0,"Props/Missing.glb"}})
        {
            EntityRegistry replacement;
            const SceneEntity entity = replacement.CreateEntity("Invalid reference");
            replacement.Add<StaticMeshComponent>(entity) = invalid;
            Check(!world->ReplaceWorld(std::move(replacement)) && world->UpdateScene().GetPrimitives().size() == meshCount && registry.IsValid(meshes.front().entity),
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
        const std::vector<PrimitiveSceneProxy*> proxies = renderScene->GetPrimitives();
        Check(bothSections != emptyFrame && proxies.size() == 1 && proxies[0]->meshBatches.size() == 2 &&
              proxies[0]->meshBatches[0].vertexBuffer == proxies[0]->meshBatches[1].vertexBuffer,
              "Whole mesh did not draw both base sections from one buffer while omitting outline geometry");
        const SceneEntity otherInstance = registry.CreateEntity("Second instance");
        registry.Add<StaticMeshComponent>(otherInstance) = {StaticMeshComponent::AllSections, assetKey};
        registry.TryGet<TransformComponent>(otherInstance)->position.y = 5.0f;
        const std::vector<PrimitiveSceneProxy*>& instances = world->UpdateScene().GetPrimitives();
        Check(instances.size() == 2 && instances[0] == proxies[0] && instances[1] != proxies[0] &&
              instances[1]->meshBatches[0].vertexBuffer == proxies[0]->meshBatches[0].vertexBuffer && instances[1]->localToWorld[3].y == 5.0f,
              "Mesh instances did not share GPU data with independent proxies and transforms");
        Check(registry.DestroyEntity(otherInstance), "Could not delete the second mesh instance");
        registry.TryGet<StaticMeshComponent>(firstInstance)->sectionIndex = 1;
        frame("ecs-asset-section.png");
        Check(renderScene->GetPrimitives().size() == 1 && renderScene->GetPrimitives().front()->meshBatches.size() == 1 &&
              captured != bothSections && captured != emptyFrame,
              "Switching to a single external section retained the other instance or its section");
        Check(registry.DestroyEntity(firstInstance) && world->UpdateScene().GetPrimitives().empty(),
              "Deleting the last external instance left stale drawables");
        CheckMaterialSlotsAndSkin(*world,(asset->boundsMin + asset->boundsMax)*0.5f,sceneExtent*0.55f,output,
            [&](const char* image) { Check(frame(image),"Skipped material/skin fixture"); return captured; });
        for (const EditableMesh& mesh : meshes) { registry.TryGet<VisibilityComponent>(mesh.entity)->visible = true; }
        frame("ecs-asset-restored.png");
        Check(captured == first, "External mesh registration or deletion changed the original scene");

        std::unique_ptr<World> secondWorld = std::make_unique<World>("SecondScene");
        SceneAsset invalidAsset{};
        invalidAsset.vertices.assign(asset->vertices.begin(), asset->vertices.begin() + 3);
        invalidAsset.sections = {{0, 3, 0}, {0, 3, 1}};
        invalidAsset.materials = {{"White", {}}, {"Invalid image", manifestPath}};
        std::string textureError;
        Check(!secondWorld->Load(invalidAsset, &textureError) && textureError.find(manifestPath.filename().u8string()) != std::string::npos,
              "Scene did not report the invalid material texture");
        Check(secondWorld->UpdateScene().GetPrimitives().empty(), "Failed texture load left meshes registered");
        secondWorld->RegisterMeshAsset(assetKey, geometry);
        EntityRegistry standalone;
        standalone.Add<StaticMeshComponent>(standalone.CreateEntity("External only")) = {StaticMeshComponent::AllSections, assetKey};
        secondWorld->ReplaceWorld(std::move(standalone));
        Check(secondWorld->GetMeshSectionNames().empty() && secondWorld->UpdateScene().GetPrimitives().size() == 1 &&
              secondWorld->UpdateScene().GetPrimitives().front()->meshBatches.size() == 2,
              "A project with only named assets required a startup mesh");
        secondWorld->ReplaceWorld(EntityRegistry{});
        secondWorld->Load(*asset);
        world.swap(secondWorld);
        secondWorld.reset();
        frame("reloaded.png");
        Check(captured == first, "Scene teardown affected another scene's resources");
        const SceneView invalid(SceneViewDescription{});
        Check(!invalid.IsValid() && !system->RenderSceneView(invalid), "Invalid SceneView was accepted");
        world.reset();
        Check(backend->FlushRenderDevices(), "Cannot drain frames before releasing the scene render target");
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
