#include "AudioTestClip.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/AssetManagement/Importers/MaterialRenderState.h"
#include "Engine/Materials/Material.h"
#include "Engine/MikuEngineModule.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Engine/Animation/MeshSkinning.h"
#include "Engine/Serialization/SceneSettingsJson.h"
#include "Engine/Serialization/LightComponentJson.h"
#include "Foundation/Mathematics/MathUtility.h"
#include "mikupch.h"
#include <fstream>
#include <limits>
#include <random>
#include <chrono>
#include <thread>

namespace fs = std::filesystem;
bool CheckAnimationClip(const std::filesystem::path& scratch);

#define CHECK(condition, message) do { if (!(condition)) { std::cerr << (message) << '\n'; return false; } } while (false)

static bool CheckWhiteTextureFallback()
{
    const MIKU::DecodedImage image(std::filesystem::path{});
    CHECK(image.GetWidth() == 1 && image.GetHeight() == 1, "Fallback texture should be one pixel");
    const unsigned char invalid[] = {0, 1};
    const MIKU::DecodedImage damaged(invalid, sizeof(invalid));
    CHECK(!damaged.Data() && !damaged.GetError().empty() && damaged.GetWidth() == 0 && damaged.GetHeight() == 0,
          "Broken image was accepted as the default material texture");
    const unsigned char* rgba = image.Data();
    CHECK(rgba && rgba[0] == 255 && rgba[1] == 255 && rgba[2] == 255 && rgba[3] == 255,
          "Fallback texture should be opaque white");
    return true;
}

static bool CheckRenderSettings()
{
    using namespace MIKU;
    SurfaceRenderState early;
    early.alphaMode = SurfaceBlendMode::Blend;
    CHECK(ReadSurfaceRenderState({{"beforeFog", true}, {"depthWrite", true}}, early) &&
          early.beforeFog && early.depthStencil && early.depthStencil->depthWriteEnable, "Lost pre-fog depth write");
    SurfaceRenderState mirror;
    mirror.alphaMode = SurfaceBlendMode::Blend;
    CHECK(ReadSurfaceRenderState({{"screenSpaceReflections", "hierarchical"}}, mirror) &&
          mirror.screenSpaceReflections && mirror.hierarchicalReflections, "Lost hierarchical reflection mode");
    CHECK(ReadSurfaceRenderState({{"screenSpaceReflections", true}}, mirror) &&
          mirror.screenSpaceReflections && !mirror.hierarchicalReflections, "Legacy reflection mode changed");
    CHECK(!ReadSurfaceRenderState({{"screenSpaceReflections", "other"}}, mirror), "Invalid reflection mode accepted");
    SurfaceRenderState reflector;
    reflector.alphaMode = SurfaceBlendMode::Blend;
    CHECK(!ReadSurfaceRenderState({{"reflectTranslucency", true}}, reflector),
          "Reflection color input enabled without a receiver");
    CHECK(ReadSurfaceRenderState({{"screenSpaceReflections", "hierarchical"}, {"reflectTranslucency", true}}, reflector) &&
          reflector.hierarchicalReflections && reflector.reflectTranslucency, "Lost translucent reflection scene");
    CHECK(!ReadSurfaceRenderState({{"reflectTranslucency", 1}}, reflector), "Invalid reflection source flag accepted");
    SurfaceRenderState opaque;
    CHECK(!ReadSurfaceRenderState({{"beforeFog", true}}, opaque), "Opaque surface accepted a transparency stage");
    CHECK(!ReadSurfaceRenderState({{"beforeFog", true}, {"afterDepthOfField", true}}, early),
          "Accepted conflicting transparency stages");
    SurfaceRenderState caster;
    CHECK(!caster.opaqueDirectionalShadow &&
          ReadSurfaceRenderState({{"opaqueDirectionalShadow", true}, {"directionalShadowLayer", 2}}, caster) &&
          caster.opaqueDirectionalShadow && caster.directionalShadowLayer == 2 &&
          !ReadSurfaceRenderState({{"opaqueDirectionalShadow", 1}}, caster), "Invalid directional shadow coverage");
    CHECK(!caster.directionalShadowDoubleSided.has_value() &&
          ReadSurfaceRenderState({{"directionalShadowDoubleSided", false}}, caster) &&
          !caster.directionalShadowDoubleSided.value_or(true) &&
          !ReadSurfaceRenderState({{"directionalShadowDoubleSided", "false"}}, caster), "Invalid caster sidedness");
    SurfaceRenderState isolated;
    CHECK(ReadSurfaceRenderState({{"isolatedLayer", true}, {"layerStencilMask", 32},
                                  {"prepassPriority", -3}, {"layerPriority", 4}}, isolated) &&
          isolated.isolatedLayer && isolated.prepassPriority == -3 &&
          isolated.layerPriority == 4 && isolated.layerStencilMask == 32, "Lost isolated surface settings");
    SurfaceRenderState regular;
    CHECK(!regular.isolatedLayer && regular.TranslucencySortGroup(false) != isolated.TranslucencySortGroup(false),
          "Layer sorting leaked into regular surfaces");
    for (const auto& invalid : {nlohmann::json{{"isolatedLayer", true}, {"layerStencilMask", 256}},
                                nlohmann::json{{"layerStencilMask", 32}}, nlohmann::json{{"prepassPriority", 0.25}},
                                nlohmann::json{{"isolatedLayer", true}, {"sampleSceneColor", true}}})
    {
        SurfaceRenderState state;
        CHECK(!ReadSurfaceRenderState(invalid, state), "Invalid isolated surface settings accepted");
    }
    PostProcessSettings settings;
    CHECK(!settings.UsesHdr(), "Default volume unexpectedly enabled HDR");
    settings.exposure = 1.5f;
    CHECK(settings.UsesHdr(), "An exposure-only volume skipped the post-processing stage");
    settings.farDepthOfField.emplace();
    settings.farDepthOfField->stabilizePackedHistory = true;
    nlohmann::json data = WritePostProcessSettings(settings);
    PostProcessSettings restored;
    CHECK(ReadPostProcessSettings(data, restored) && !restored.temporalAA, "Unexpected temporal AA settings on load");
    CHECK(restored.farDepthOfField && restored.farDepthOfField->stabilizePackedHistory,
          "Packed depth-of-field history setting was lost on save");
    CHECK(data.size() == 2 && !data.contains("toneMapping"), "Sparse post process mask was expanded");
    PostProcessSettings explicitDefaults;
    const nlohmann::json disabled = {{"bloomIntensity", 0.f}, {"farDepthOfField", nullptr}, {"toneMapping", false}};
    CHECK(ReadPostProcessSettings(disabled, explicitDefaults) && WritePostProcessSettings(explicitDefaults) == disabled,
          "An explicit zero, false or null override did not round-trip");
    World layered("Layered volumes");
    auto& registry = layered.GetEntityRegistry();
    const auto lower = registry.CreateEntity("Base");
    const auto upper = registry.CreateEntity("Overlay");
    auto& low = registry.Add<PostProcessVolumeComponent>(lower);
    auto& high = registry.Add<PostProcessVolumeComponent>(upper);
    low.unbound = high.unbound = true;
    low.blendWeight = 1.f;
    high.blendWeight = .25f;
    low.settings.toneMapping = true;
    low.settings.bloomIntensity = .4f;
    low.settings.postProcessMaterials = {{"Base.mat"}, {"Off.mat", .6f, false}};
    high.settings.postProcessMaterials = {{"Grade.mat", .5f}, {"Zero.mat", 0.f}, {"Film.mat"}};
    const auto stored = WritePostProcessSettings(low.settings);
    PostProcessSettings stack;
    CHECK(ReadPostProcessSettings(stored, stack) && WritePostProcessSettings(stack) == stored &&
          stack.postProcessMaterials.size() == 2 && !stack.postProcessMaterials.back().enabled, "Volume stack lost settings");
    for (const auto& key : {"../Outside.mat", "Shader.hlsl", ""})
    {
        auto invalid = stored;
        invalid["postProcessMaterials"][0]["material"] = key;
        CHECK(!ReadPostProcessSettings(invalid, stack), "Invalid post-process reference accepted");
    }
    layered.SyncScene();
    const auto blend = layered.ResolvePostProcess({});
    const auto& effects = blend.postProcessMaterials;
    CHECK(blend.toneMapping && blend.bloomIntensity == .4f && effects.size() == 3 &&
          effects[0].material == "Base.mat" && effects[0].blendWeight == 1.f &&
          effects[1].material == "Grade.mat" && effects[1].blendWeight == .125f &&
          effects[2].material == "Film.mat" && effects[2].blendWeight == .25f, "Volume order or effect weights were lost");
    high.settings = explicitDefaults;
    high.blendWeight = 1.f;
    layered.SyncScene();
    const auto off = layered.ResolvePostProcess({});
    CHECK(!off.toneMapping && off.bloomIntensity == 0 && off.postProcessMaterials.size() == 1 &&
          off.postProcessMaterials[0].material == "Base.mat",
          "A zero override did not disable bloom or erased an unrelated material");
    WorldEnvironmentSettings world;
    CHECK(!ReadWorldEnvironmentSettings(data, world) && !ReadWorldEnvironmentSettings({{"shadows", true}}, world),
          "World settings accepted volume or light properties");
    LightShadowSettings shadow;
    shadow.projection.emplace();
    shadow.priority = 7;
    shadow.filterRadius = 7.5f;
    shadow.projection->filterScale = {1.f, .5f};
    shadow.projection->twoSidedCasters = true;
    shadow.projection->casterDepthBias = -8;
    shadow.projection->atlasExtent = {4096, 2048};
    shadow.projection->regions.push_back({3, {-2, 1, 0}, {2, 4, 1}, 25.f, {2048, 0, 1024, 1024}});
    shadow.projection->regions.push_back({31, {0, -1, 0}, {1, 1, 1}, -35.f, {3072, 0, 1024, 1024}});
    data = nlohmann::json::object();
    WriteLightShadowSettings(data, shadow);
    LightShadowSettings loaded;
    CHECK(ReadLightShadowSettings(data, loaded) && loaded == shadow, "Light projection was lost");
    auto& crop = data["shadowProjection"]["regions"][1];
    crop["layer"] = 3;
    CHECK(!ReadLightShadowSettings(data, loaded), "Duplicate shadow layer was accepted");
    crop["layer"] = 31;
    crop["viewport"][0] = 3071;
    CHECK(!ReadLightShadowSettings(data, loaded), "Overlapping directional shadow tiles were accepted");
    crop["viewport"][0] = 3073;
    CHECK(!ReadLightShadowSettings(data, loaded), "Shadow tile outside its atlas was accepted");
    crop["viewport"][0] = 3072;
    crop["size"][2] = 0;
    CHECK(!ReadLightShadowSettings(data, loaded), "Empty shadow extent was accepted");
    crop["size"][2] = 1;
    CHECK(ReadLightShadowSettings(data, loaded) && loaded == shadow, "Recovered projection changed");
    data["shadowProjection"]["casterDepthBias"] = 0.5;
    CHECK(!ReadLightShadowSettings(data, loaded), "Non-integral caster bias was accepted");
    return true;
}

static bool CheckParticleEmitter()
{
    using namespace MIKU;
    ParticleEmitterComponent emitter;
    emitter.particlesPerSource = 4;
    emitter.velocity = {1, 0, 0};
    emitter.acceleration = {0, -2, 0};
    emitter.spinDegreesPerSecond = 45;
    emitter.endScale = .5f;
    CHECK(emitter.IsValid(2) && !emitter.IsValid(ParticleEmitterComponent::MaxParticles / 4 + 1), "Invalid particle count limits");
    const auto sample = emitter.Sample(0.0, 0);
    const float t = sample.state.x;
    CHECK(t >= 0 && t < .5f && emitter.Sample(0.0, 3).state.y >= .75f &&
          sample.offset == glm::vec3(t, -t * t, 0.f) && sample.rotationDegrees == 45.f * t &&
          std::abs(sample.scale - (1.f - .5f * sample.state.y)) < 1.e-5f, "Particle motion or staggering changed");
    CHECK(emitter.Sample(2.0, 0).state.w != sample.state.w && emitter.Sample(0.0, 0).state == sample.state,
          "Respawn or reproducible sampling failed");
    emitter.playbackRate = 0.f;
    emitter.startTime = 1.f;
    CHECK(emitter.Sample(17.0, 0).state == emitter.Sample(0.0, 0).state, "A stopped emitter advanced");
    emitter.velocitySpread.z = -1;
    CHECK(!emitter.IsValid(1), "Negative velocity spread accepted");

    PrimitiveSceneProxy proxy;
    proxy.cameraFacing = true;
    proxy.instances.push_back(TransformComponent{{2, 0, 0}, {}, {2, 3, 1}}.GetRelativeTransform());
    proxy.localToWorld = TransformComponent{{0, 1, 0}, {0, 90, 0}, {1, 1, 1}}.GetRelativeTransform();
    const auto a = proxy.InstanceForView(0, glm::mat3(1.f));
    const auto b = proxy.InstanceForView(0, glm::mat3(proxy.localToWorld));
    CHECK(a[3] == b[3] && glm::length(glm::vec3(a[3]) - glm::vec3(0, 1, -2)) < 1.e-5f &&
          std::abs(a[0].x - 2.f) < 1.e-5f && std::abs(b[0].z + 2.f) < 1.e-5f,
          "View-facing instances lost their source transform or shared a camera");
    return true;
}

static bool CheckPrimitiveRegistration()
{
    using namespace MIKU;
    Scene scene;
    CHECK(scene.GetLights().empty(), "A new scene created a light without a component");
    SceneUpdateBatch add;
    for (PrimitiveId id : {19u, 2u, 5u})
    {
        PrimitiveSceneInfo info{id, {}};
        info.proxy.meshBatches.emplace_back();
        add.addedOrChanged.push_back(std::move(info));
    }
    scene.ApplyUpdates(std::move(add));
    const auto order = scene.GetPrimitives();
    CHECK(order.size() == 3, "Incomplete registration");
    const auto frame = scene.GetFrameResources();
    SceneUpdateBatch move;
    move.transforms.push_back({2, glm::mat4(2.f)});
    scene.ApplyUpdates(std::move(move));
    CHECK(scene.GetFrameResources() == frame && order[1]->localToWorld == glm::mat4(2.f),
          "Transform update recreated resources or lost insertion order");
    SceneUpdateBatch hide;
    hide.visibility.push_back({2, false});
    scene.ApplyUpdates(std::move(hide));
    CHECK(scene.GetPrimitives().size() == 2 && scene.GetFrameResources() != frame, "Hidden mesh remained registered");
    SceneUpdateBatch show;
    show.visibility.push_back({2, true});
    scene.ApplyUpdates(std::move(show));
    CHECK(scene.GetPrimitives() == order, "Hiding and restoring a mesh reordered the scene");
    SceneUpdateBatch remove;
    remove.removed = {2, 2};
    scene.ApplyUpdates(std::move(remove));
    CHECK(scene.GetPrimitives().size() == 2 && scene.GetPrimitives().back() == order.back(), "Removing one proxy disturbed its neighbor");
    scene.Reset();
    CHECK(scene.GetPrimitives().empty() && scene.GetLights().empty(), "Reset retained scene data");
    return true;
}

static bool CheckWorldWithoutGraphicsDevice()
{
    using namespace MIKU;
    World world("CPU world");
    EntityRegistry& registry = world.GetEntityRegistry();
    const SceneEntity camera = registry.CreateEntity("Camera");
    registry.Add<CameraComponent>(camera).verticalFovDegrees = 50.0f;
    registry.TryGet<TransformComponent>(camera)->position = {1, 2, 3};
    CHECK(registry.SetActiveCamera(camera), "CPU world could not select its camera");

    const SceneEntity sun = registry.CreateEntity("Sun");
    DirectionalLightComponent& source = registry.Add<DirectionalLightComponent>(sun);
    source.color = {0.25f, 0.5f, 1.0f};
    source.intensity = 2.0f;
    const Scene& scene = world.SyncScene();
    CHECK(scene.GetLights().size() == 1 && scene.GetLights().front().type == RenderLightType::Directional,
          "CPU world did not publish exactly one sun");
    const auto& light = scene.GetLights().front();
    SceneCameraPose pose{};
    CHECK(scene.GetPrimitives().empty() && light.color == source.color && light.intensity == source.intensity &&
          registry.TryGetActiveCamera(pose) && pose.position == glm::vec3(1, 2, 3) && pose.verticalFovDegrees == 50.0f,
          "CPU world did not publish the light and preserve its active camera");
    const SceneEntity pivot = registry.CreateEntity("Light rig");
    registry.TryGet<TransformComponent>(pivot)->rotationDegrees = {18, -32, 14};
    registry.TryGet<TransformComponent>(pivot)->scale = {3, .5f, 2};
    CHECK(registry.SetParent(sun, pivot), "Could not parent the light");
    const glm::vec3 authored = source.direction;
    const glm::vec3 desired = glm::normalize(glm::vec3(.3f, -.7f, .2f));
    glm::quat aim;
    CHECK(registry.AimWorldDirection(sun, source.LocalRay(), desired) &&
          registry.TryGetLightAimRotation(sun, aim) && glm::length(aim * glm::vec3(0, 0, 1) - desired) < .0001f &&
          glm::length(glm::normalize(world.SyncScene().GetLights().front().direction) + desired) < .0001f &&
          source.direction == authored, "Sun rendering and local gizmo disagree after aiming under a scaled parent");
    CHECK(!registry.AimWorldDirection(sun, source.LocalRay(), glm::vec3(0)) &&
          !registry.AimWorldDirection(sun, source.LocalRay(), desired), "Zero or unchanged direction changed the transform");
    const SceneEntity cone = registry.CreateEntity("Spot");
    const SpotLightComponent& spot = registry.Add<SpotLightComponent>(cone);
    CHECK(registry.SetParent(cone, sun) && registry.AimWorldDirection(cone, spot.LocalRay(), -desired) &&
          registry.TryGetLightAimRotation(cone, aim) && glm::length(aim * glm::vec3(0, 0, 1) + desired) < .0001f,
          "Spotlight forward axis does not follow its aim");
    CHECK(!registry.TryGetLightAimRotation(camera, aim), "Camera received a light aim gizmo");
    registry.DestroyEntity(sun);
    CHECK(world.SyncScene().GetLights().size() == 1 && scene.GetLights().front().type == RenderLightType::Spot, "CPU world retained a deleted light");
    return true;
}

static bool CheckPersistentLevel(const fs::path& directory)
{
    using namespace MIKU;
    World world("Map test");
    auto& registry = world.GetEntityRegistry();
    const SceneEntity parent = registry.CreateEntity("Rig");
    const SceneEntity child = registry.CreateEntity("Camera");
    registry.TryGet<TransformComponent>(parent)->position = {2, 0, 0};
    registry.TryGet<TransformComponent>(child)->position = {0, 3, 0};
    CHECK(!registry.TryGet<HierarchyComponent>(child) && !registry.TryGet<HierarchyComponent>(parent) &&
          registry.SetParent(child, parent) && !registry.SetParent(parent, child) &&
          registry.GetParent(child) == parent && !registry.TryGet<HierarchyComponent>(parent) &&
          glm::vec3(registry.GetWorldTransform(child)[3]) == glm::vec3(2, 3, 0), "Entity attachment or transform failed");
    registry.TryGet<VisibilityComponent>(parent)->visible = false;
    CHECK(!registry.IsVisible(child) && registry.TryGet<VisibilityComponent>(child)->visible,
          "Hiding a parent did not preserve the child's local visibility");
    registry.TryGet<VisibilityComponent>(parent)->visible = true;
    CHECK(registry.IsVisible(child), "Showing a parent did not restore the child");
    SceneEntity expired;
    {
        World other("Preview");
        expired = other.GetEntityRegistry().CreateEntity();
        CHECK(!other.GetEntityRegistry().SetParent(expired, parent) && !registry.DestroyEntity(expired), "Cross-world entity reference accepted");
    }
    CHECK(!registry.IsValid(expired) && !registry.TryGet<TransformComponent>(expired), "Destroyed world left an accessible entity");
    const SceneEntity deleted = registry.CreateEntity();
    CHECK(registry.DestroyEntity(deleted), "Cannot delete the entity before recycling");
    const SceneEntity recycled = registry.CreateEntity();
    CHECK(registry.IsValid(recycled) && !registry.IsValid(deleted) &&
          !registry.TryAdd<CameraComponent>(deleted), "Recycled entity ID incorrectly revived a handle");
    CHECK(registry.TryAdd<CameraComponent>(child) && registry.SetActiveCamera(child), "Cannot set camera");
    const SceneEntity global = registry.CreateEntity("Global");
    auto& volume = registry.Add<PostProcessVolumeComponent>(global);
    volume.unbound = true;
    volume.settings.exposure = 1.75f;
    volume.settings.bloomIntensity = .35f;
    const SceneEntity environment = registry.CreateEntity("Environment");
    auto& settings = registry.Add<WorldEnvironmentComponent>(environment).settings;
    settings.worldToReference[3].x = 457.612345;
    settings.sceneColor = SceneColorFormat::R11G11B10Float;
    settings.separateTranslucency = true;
    settings.additiveDistortion = true;
    CHECK(registry.GetActiveEnvironment() == environment, "Environment was not selected");
    const auto& scene = world.SyncScene();
    CHECK(scene.GetEnvironment().separateTranslucency && scene.GetEnvironment().additiveDistortion,
          "Environment lost translucency settings during sync");
    const auto revision = scene.GetRevision();
    const auto generation = scene.GetGeneration();
    volume.settings.exposure = 2.f;
    CHECK(world.GetScene().GetRevision() == revision && world.ResolvePostProcess({}).exposure == 1.75f,
          "Reading the render scene performed an implicit sync");
    world.SyncScene();
    CHECK(scene.GetRevision() == revision && world.ResolvePostProcess({}).exposure == 2.f,
          "Volume edit changed persistent render proxies or was not applied to the next view");

    const SceneEntity local = registry.CreateEntity("Local");
    registry.TryGet<TransformComponent>(local)->position = {3, 0, 0};
    registry.TryGet<TransformComponent>(local)->rotationDegrees = {0, 0, 90};
    registry.TryGet<TransformComponent>(local)->scale = {2, 1, 1};
    auto& box = registry.Add<PostProcessVolumeComponent>(local);
    box.priority = 2;
    box.halfExtent = {2, 1, 1};
    box.blendRadius = 2;
    box.settings.exposure = 4;
    world.SyncScene();
    CHECK(world.ResolvePostProcess({3, 3, 0}).exposure == 4 && world.ResolvePostProcess({4, 0, 0}).exposure == 4 &&
          std::abs(world.ResolvePostProcess({3, 5, 0}).exposure - 3.f) < .001f &&
          world.ResolvePostProcess({3, 7, 0}).exposure == 2, "Box transform or blend distance was ignored");
    CHECK(world.ResolvePostProcess({3, 3, 0}).bloomIntensity == .35f, "Local exposure reset global bloom");
    const auto stableRevision = scene.GetRevision();
    CHECK(world.SyncScene().GetRevision() == stableRevision, "Stationary scene submitted redundant updates");
    const auto backup = registry.CreateEntity("Fallback");
    registry.Add<WorldEnvironmentComponent>(backup).settings.sceneColor = SceneColorFormat::RGBA16Float;
    CHECK(world.SyncScene().GetEnvironment().sceneColor == SceneColorFormat::R11G11B10Float,
          "Duplicating an environment replaced the active one");
    registry.TryGet<VisibilityComponent>(environment)->visible = false;
    CHECK(world.SyncScene().GetEnvironment().sceneColor == SceneColorFormat::RGBA16Float,
          "A hidden environment still supplied the scene format");
    CHECK(registry.DestroyEntity(backup) && !world.SyncScene().GetEnvironment().UsesHdr(),
          "A removed environment retained its settings");
    registry.TryGet<VisibilityComponent>(environment)->visible = true;
    box.priority = -2;
    world.SyncScene();
    CHECK(world.ResolvePostProcess({3, 0, 0}).exposure == 2, "Priority did not override entity order");
    box.priority = 2;
    box.blendWeight = .25f;
    world.SyncScene();
    CHECK(world.ResolvePostProcess({3, 0, 0}).exposure == 2.5f, "Volume ignored blend weight");
    box.enabled = false;
    world.SyncScene();
    CHECK(world.ResolvePostProcess({3, 0, 0}).exposure == 2, "Disabled volume affected camera");
    box.enabled = true;
    const SceneEntity lights = registry.CreateEntity("Lights");
    auto& sun = registry.Add<DirectionalLightComponent>(lights);
    sun.castsShadow = false;
    sun.shadow.projection.emplace();
    CHECK(registry.SetParent(lights, child), "Cannot parent the directional light");
    registry.TryGet<TransformComponent>(parent)->position.x = 4;
    CHECK(glm::vec3(world.SyncScene().GetLights().front().shadow.projection->matrix[3]) == glm::vec3(-4, -3, 0),
          "Parent movement did not reach the light's local projection");
    registry.TryGet<TransformComponent>(parent)->position.x = 2;
    auto& point = registry.Add<PointLightComponent>(lights);
    point.castsShadow = true;
    point.shadow.strength = .45f;
    auto& spot = registry.Add<SpotLightComponent>(lights);
    spot.castsShadow = true;
    spot.shadow.resolution = 1024;
    spot.shadow.filterRadius = 17.f;
    CHECK(!SaveMap(directory / "InvalidShadow.map", world.GetEntityRegistry()), "An out-of-range shadow filter radius was saved");
    spot.shadow.filterRadius = 4;
    SpotLightComponent invalidEmitter;
    CHECK(!LightComponentJson::ReadLocalOptions({{"sourceTangent", {1, 2}}}, invalidEmitter) &&
          !LightComponentJson::ReadLocalOptions({{"sourceTangent", {1, "y", 3}}}, invalidEmitter) &&
          !LightComponentJson::ReadLocalOptions({{"softSourceRadius", -1}}, invalidEmitter),
          "Invalid emitter shape accepted");
    point.softSourceRadius = .5f;
    spot.softSourceRadius = .02f;
    spot.sourceTangent = {2, 1, 0};
    spot.shadow.borderTexels = 512;
    CHECK(!SaveMap(directory / "EmptyCone.map", world.GetEntityRegistry()), "Shadow border consumed the full cone");
    spot.shadow.borderTexels = 4;
    const fs::path file = directory / "Camera.map";
    EntityRegistry loaded;
    CHECK(SaveMap(file, world.GetEntityRegistry()) && LoadMap(file, loaded), "Cannot round-trip entity map");
    CHECK(loaded.GetActiveEnvironment() != NullSceneEntity &&
          loaded.GetRenderSettings().separateTranslucency && loaded.GetRenderSettings().additiveDistortion &&
          loaded.GetRenderSettings().worldToReference[3].x == 457.612345, "Environment or lighting basis lost on map reload");
    CHECK(!SaveMap(directory / "Camera.scene", loaded) && !SaveMap(directory / "Camera.mikuscene", loaded),
          "Obsolete scene suffix accepted");
    const auto cameraId = loaded.GetActiveCamera();
    CHECK(world.ReplacePersistentLevel(std::move(loaded)) && !registry.IsValid(child) && !registry.IsValid(parent) &&
          !registry.IsValid(recycled) && scene.GetGeneration() != generation, "Map swap did not invalidate handles and history");
    world.SyncScene();
    const SceneEntity restored = world.GetWorldSettings().activeCamera;
    CHECK(registry.IsValid(restored) && restored == cameraId && registry.TryGet<CameraComponent>(restored) &&
          glm::vec3(registry.GetWorldTransform(restored)[3]) == glm::vec3(2, 3, 0) &&
          world.ResolvePostProcess({}).exposure == 2.f, "Map lost components, attachments or world settings");
    CHECK(scene.GetLights().front().shadow.projection &&
          glm::vec3(scene.GetLights().front().shadow.projection->matrix[3]) == glm::vec3(-2, -3, 0),
          "Relative shadow projection ignored the entity attachment");
    const auto& renderLights = scene.GetLights();
    CHECK(renderLights.size() == 3 && !renderLights[0].castsShadow && renderLights[0].shadow.projection &&
          renderLights[1].castsShadow && renderLights[1].shadow.strength == .45f &&
          renderLights[2].castsShadow && renderLights[2].shadow.resolution == 1024 && renderLights[2].shadow.borderTexels == 4 &&
          renderLights[2].shadow.filterRadius == 4 &&
          world.ResolvePostProcess({3, 0, 0}).exposure == 2.5f, "Map lost light or volume settings");
    CHECK(renderLights[1].softSourceRadius == .5f && renderLights[2].softSourceRadius == .02f &&
          renderLights[2].sourceTangent == glm::vec3(2, 1, 0) &&
          renderLights[2].GetSourceTangent() == glm::vec3(1, 0, 0), "Lost local emitter frame after round trip");
    auto rotated = renderLights[2];
    rotated.direction = {0, 0, -1};
    rotated.sourceTangent = {0, 3, 1};
    CHECK(glm::length(rotated.GetSourceTangent() - glm::vec3(0, 1, 0)) < 1e-5f &&
          !(rotated == renderLights[2]), "Spotlight source axis did not follow its orientation");
    rotated.sourceTangent = rotated.direction;
    CHECK(glm::length(glm::cross(rotated.direction, rotated.GetSourceTangent())) > .9999f,
          "Degenerate spotlight tangent lost the fallback orientation");
    CHECK(registry.SetParent(restored, NullSceneEntity) && !registry.TryGet<HierarchyComponent>(restored) &&
          registry.Remove<CameraComponent>(restored) && world.GetWorldSettings().activeCamera == NullSceneEntity &&
          !registry.Remove<TransformComponent>(restored), "Invalid root or active camera after component removal");
    return true;
}

static bool CheckLevelStreaming(const fs::path& directory)
{
    using namespace MIKU;
    const auto root = fs::canonical(directory);
    const auto mainMap = root / "Main.map";
    fs::create_directories(root / "Maps");
    LevelStreaming entry;
    entry.map = "Maps/Studio.map";
    entry.loaded = entry.visible = true;
    const auto studioMap = root / fs::u8path(entry.map);
    std::string error;
    {
        // Both maps start at local entity zero and provide their own active camera.
        EntityRegistry main, studio;
        const auto camera = main.CreateEntity("Main camera");
        main.Add<CameraComponent>(camera);
        CHECK(main.SetActiveCamera(camera) && SaveMap(mainMap, main, &error), "Cannot author the main map: " + error);
        const auto rig = studio.CreateEntity("Studio camera");
        studio.Add<CameraComponent>(rig);
        studio.TryGet<TransformComponent>(rig)->position.x = 10.f;
        const auto lamp = studio.CreateEntity("Lamp");
        studio.TryGet<TransformComponent>(lamp)->position.y = 2.f;
        studio.Add<PointLightComponent>(lamp);
        studio.Add<WorldEnvironmentComponent>(lamp).settings.sceneColor = SceneColorFormat::RGBA16Float;
        auto& volume = studio.Add<PostProcessVolumeComponent>(lamp);
        volume.unbound = true;
        volume.settings.exposure = 2.5f;
        CHECK(studio.SetActiveCamera(rig) && studio.SetParent(lamp, rig) && SaveMap(studioMap, studio, &error),
              "Cannot author the sublevel: " + error);
    }

    World world("Streaming test");
    auto& registry = world.GetEntityRegistry();
    const SceneEntity old = registry.CreateEntity("Old map");
    CHECK(world.OpenMap(mainMap, root, &error) && !registry.IsValid(old) && world.GetPersistentLevel().GetEntities().size() == 1,
          "Opening the master map did not retire the previous world: " + error);
    const SceneEntity camera = registry.GetActiveCamera();
    CHECK(registry.IsValid(camera) && !LoadMap(studioMap, registry, &error) && !error.empty() &&
          registry.IsValid(camera) && registry.TryGet<NameComponent>(camera)->name == "Main camera",
          "Low-level map parsing overwrote an active world");
    const auto unknownMap = root / "Unknown.map";
    auto unsupported = nlohmann::json::parse(std::ifstream(mainMap));
    unsupported["sublevels"] = {entry.map};
    std::ofstream(unknownMap) << unsupported;
    CHECK(!world.OpenMap(unknownMap, root, &error) && !error.empty() && registry.IsValid(camera),
          "Opening a map silently discarded unknown sublevel data");
    unsupported.erase("sublevels");
    unsupported["persistentLevel"]["entities"][0]["components"]["custom"] = true;
    std::ofstream(unknownMap) << unsupported;
    CHECK(!world.OpenMap(unknownMap, root, &error) && !error.empty() && registry.IsValid(camera),
          "Opening a map silently discarded an unsupported entity component");
    CHECK(world.AddStreamingLevel(entry, root, &error) && world.GetStreamingLevels().size() == 1,
          "Cannot attach the sublevel: " + error);
    const auto id = world.GetStreamingLevels().front().id;
    CHECK(id != PersistentLevelId && world.GetLevel(id) && world.GetLevel(id)->GetEntities().size() == 2 &&
          registry.GetEntities().size() == 3 && world.GetPersistentLevel().GetEntities().size() == 1,
          "Sublevel entities were merged into the persistent level");
    const SceneEntity rig = world.GetLevel(id)->GetWorldSettings().activeCamera;
    const SceneEntity lamp = world.GetLevel(id)->GetEntities().back();
    CHECK(registry.IsValid(rig) && registry.IsValid(lamp) && registry.GetLevelId(rig) == id && registry.GetLevelId(lamp) == id &&
          registry.GetParent(lamp) == rig && registry.GetActiveCamera() == camera &&
          registry.GetLevelId(camera) == PersistentLevelId && world.GetPersistentLevel().GetEntities().front() == camera,
          "Attachment, ownership or per-map camera was not remapped");
    CHECK(!registry.SetParent(rig, camera) && !world.MoveEntitiesToLevel({rig}, PersistentLevelId, &error) &&
          !world.MoveEntitiesToLevel({lamp}, PersistentLevelId, &error) && registry.GetLevelId(rig) == id &&
          registry.GetParent(lamp) == rig, "Cross-level attachment or partial hierarchy move succeeded");
    const auto studioVisible = [&]() {
        const auto& scene = world.SyncScene();
        return scene.GetLights().size() == 1 && scene.GetLights().front().position == glm::vec3(10, 2, 0) &&
               scene.GetEnvironment().sceneColor == SceneColorFormat::RGBA16Float && world.ResolvePostProcess({}).exposure == 2.5f;
    };
    const auto studioAbsent = [&]() {
        const auto& scene = world.SyncScene();
        return scene.GetLights().empty() && registry.GetActiveEnvironment() == NullSceneEntity &&
               !scene.GetEnvironment().UsesHdr() && world.ResolvePostProcess({}).exposure == PostProcessSettings{}.exposure;
    };
    CHECK(studioVisible() && world.SetCurrentLevel(id), "The loaded level was not visible or editable");
    const SceneEntity first = registry.CreateEntity("New parent"), second = registry.CreateEntity("New child");
    CHECK(registry.IsValid(first) && registry.IsValid(second) && registry.GetLevelId(first) == id && registry.SetParent(second, first) &&
          world.MoveEntitiesToLevel({first, second}, PersistentLevelId, &error) &&
          registry.GetLevelId(first) == PersistentLevelId && registry.GetParent(second) == first &&
          world.MoveEntitiesToLevel({first, second}, id, &error) && registry.GetLevelId(second) == id,
          "Current level creation or moving an intact hierarchy failed: " + error);
    SceneCameraPose pose{};
    CHECK(world.SetLevelVisible(id, false, &error) && !world.SetCurrentLevel(id) &&
          registry.GetCurrentLevelId() == PersistentLevelId && studioAbsent() && registry.IsValid(lamp) &&
          registry.TryGet<VisibilityComponent>(lamp)->visible && !registry.TryGetCameraPose(rig, pose),
          "Hiding the sublevel left scene state behind or changed entity data");
    CHECK(world.SetLevelVisible(id, true, &error) && studioVisible() && registry.TryGetCameraPose(rig, pose),
          "Restoring level visibility did not restore its contributions");
    const auto* originalLevel = world.GetLevel(id);
    LevelStreaming sibling = entry;
    sibling.map = "Maps/Annex.map";
    sibling.visible = false;
    fs::copy_file(studioMap, root / fs::u8path(sibling.map));
    CHECK(world.AddStreamingLevel(sibling, root, &error) && world.GetStreamingLevels().size() == 2 && studioVisible(),
          "A second, initially hidden level changed the first level");
    const auto siblingId = world.GetStreamingLevels().back().id;
    CHECK(originalLevel == world.GetLevel(id) && siblingId != id && world.GetLevel(siblingId) && world.GetLevel(siblingId)->GetEntities().size() == 2,
          "The second level reused another level's identity");
    const SceneEntity other = world.GetLevel(siblingId)->GetEntities().back();
    CHECK(registry.IsValid(other) && other != lamp && world.SetLevelVisible(siblingId, true, &error) &&
          world.SyncScene().GetLights().size() == 2 && world.RemoveStreamingLevel(siblingId, &error) &&
          !registry.IsValid(other) && registry.IsValid(lamp) && studioVisible(), "Two streamed maps shared entities or visibility");
    LevelStreaming missing = entry;
    missing.map = "Maps/Missing.map";
    CHECK(!world.AddStreamingLevel(missing, root, &error) && !world.AddStreamingLevel(entry, root, &error) &&
          !world.OpenMap(studioMap, root, &error, [](EntityRegistry&) { return false; }) &&
          !world.OpenMap(root / "Missing.map", root, &error) && !error.empty() && world.GetStreamingLevels().size() == 1 &&
          registry.IsValid(camera) && registry.IsValid(lamp) && registry.IsValid(first) && studioVisible(), "A failed load damaged the active world");
    CHECK(!IsLevelSaved(registry, id, &error) && registry.DestroyEntity(second) && registry.DestroyEntity(first) &&
          IsLevelSaved(registry, id, &error), "Undoing the added hierarchy left the sublevel dirty: " + error);
    CHECK(world.SetCurrentLevel(id) && world.UnloadStreamLevel(id, &error) && !world.GetLevel(id) && studioAbsent() &&
          registry.FindStreamingLevel(id) && !registry.FindStreamingLevel(id)->loaded && registry.IsValid(camera) &&
          !registry.IsValid(rig) && !registry.IsValid(lamp) && !registry.IsValid(first) && !registry.IsValid(second) &&
          registry.GetCurrentLevelId() == PersistentLevelId && registry.GetEntities().size() == 1,
          "Unloading left stale entities, settings or an invalid current level");
    CHECK(world.LoadStreamLevel(id, root, &error) && (registry.IsLevelVisible(id) || world.SetLevelVisible(id, true, &error)) &&
          world.GetLevel(id) && world.GetLevel(id)->GetEntities().size() == 2 && !registry.IsValid(lamp) && registry.IsValid(camera) && studioVisible(),
          "Reload did not reconstruct the file or resurrected stale handles: " + error);
    const LevelStreamingVolume bounds{{10.f, 0.f, 0.f}, {2.f, 1.f, 3.f}};
    const glm::vec3 outside{0.f}, edge{12.f, 0.f, 0.f};
    CHECK(world.SetLevelVolumes(id, {bounds}, &error) && !world.SetLevelVolumes(id, {LevelStreamingVolume{}}, &error),
          "Level bounds validation failed");
    world.PreviewLevelStreaming(outside);
    CHECK(world.GetLevel(id) && registry.FindStreamingLevel(id)->visible && studioAbsent(),
          "Editor preview unloaded the level or edited its saved visibility");
    world.EndLevelStreamingPreview();
    CHECK(studioVisible() && world.UpdateLevelStreaming(outside, root, &error) && !world.GetLevel(id) && studioAbsent() &&
          world.UpdateLevelStreaming(edge, root, &error) && world.GetLevel(id) && studioVisible(),
          "The streaming volume did not unload or restore the level at its boundary: " + error);
    CHECK(world.SetLevelAlwaysLoaded(id, true, &error) && !world.UnloadStreamLevel(id, &error) &&
          world.UpdateLevelStreaming(outside, root, &error) && world.GetLevel(id) && studioVisible(),
          "An always-loaded level was streamed out");
    const auto editedCamera = world.GetLevel(id)->GetWorldSettings().activeCamera;
    CHECK(registry.TryGet<CameraComponent>(editedCamera), "Streaming lost the sublevel camera");
    registry.TryGet<NameComponent>(editedCamera)->name = "Edited studio camera";
    CHECK(!SaveMap(mainMap, registry, &error) && SaveWorldMap(mainMap, registry, root, &error) &&
          IsLevelSaved(registry, id, &error), "Cannot save the composed world: " + error);
    EntityRegistry childFile;
    CHECK(LoadMap(studioMap, childFile, &error) && childFile.GetEntities().size() == 2 &&
          childFile.TryGet<NameComponent>(childFile.GetActiveCamera()) &&
          childFile.TryGet<NameComponent>(childFile.GetActiveCamera())->name == "Edited studio camera",
          "Sublevel edits were not saved in the referenced map");
    World reopened("Reopened world");
    CHECK(reopened.OpenMap(mainMap, root, &error) && reopened.GetPersistentLevel().GetEntities().size() == 1 &&
          reopened.GetStreamingLevels().size() == 1 && reopened.GetStreamingLevels().front().alwaysLoaded &&
          reopened.GetStreamingLevels().front().map == entry.map && reopened.GetEntityRegistry().GetEntities().size() == 3 &&
          reopened.SyncScene().GetLights().size() == 1, "Opening a saved world lost the reference or duplicated its entities: " + error);
    const auto movedFile = root / "Moved.map";
    fs::rename(studioMap, movedFile);
    const bool rejected = !world.OpenMap(mainMap, root, &error);
    fs::rename(movedFile, studioMap);
    CHECK(rejected && !error.empty() && registry.IsValid(camera) && registry.IsValid(editedCamera) && studioVisible(),
          "Opening a map with a missing required sublevel partially replaced the current world");
    CHECK(world.SetLevelAlwaysLoaded(id, false, &error) && world.RemoveStreamingLevel(id, &error) &&
          world.GetStreamingLevels().empty() && !world.GetLevel(id) && studioAbsent() && registry.IsValid(camera) &&
          fs::is_regular_file(studioMap), "Removing a reference deleted the map or retained its entities");
    return true;
}

static bool CheckAttachmentRules()
{
    using namespace MIKU;
    EntityRegistry registry;
    const auto parent = registry.CreateEntity("Parent");
    const auto child = registry.CreateEntity("Child");
    const auto grandchild = registry.CreateEntity("Grandchild");
    registry.TryGet<TransformComponent>(parent)->position.x = 10.f;
    registry.TryGet<TransformComponent>(child)->position.x = 2.f;
    registry.TryGet<TransformComponent>(grandchild)->position.z = 3.f;
    CHECK(registry.SetParent(child, parent) && registry.SetParent(grandchild, child) &&
          registry.GetWorldTransform(child)[3].x == 12.f, "Restoring local attachment changed the authored transform");
    CHECK(registry.DestroyEntity(parent) && registry.GetParent(child) == NullSceneEntity &&
          registry.GetParent(grandchild) == child && glm::vec3(registry.GetWorldTransform(grandchild)[3]) == glm::vec3(12, 0, 3),
          "Deleting the parent moved or detached its descendants");

    const auto rig = registry.CreateEntity("Moving rig");
    auto& transform = *registry.TryGet<TransformComponent>(rig);
    transform.position = {-8.f, 3.f, 1.f};
    transform.rotationDegrees = {15.f, 22.f, -12.f};
    transform.scale = glm::vec3(2.f);
    // The final detach converts a near-singular quaternion back to Euler angles.
    registry.TryGet<TransformComponent>(child)->rotationDegrees = {21.f, -90.f, 99.f};
    registry.TryGet<TransformComponent>(child)->scale = {-3.f, 1.f, 2.f};
    const auto matches = [&](const glm::mat4& expected) {
        const auto actual = registry.GetWorldTransform(child);
        for (int i = 0; i < 4; ++i) { if (!(glm::length(actual[i] - expected[i]) < 1.e-4f)) { return false; } }
        return true;
    };
    const auto initial = registry.GetWorldTransform(child);
    CHECK(registry.SetParent(child, rig, AttachmentRule::KeepWorld) && matches(initial) &&
          !registry.SetParent(rig, grandchild, AttachmentRule::KeepWorld), "World attachment moved the child or created a cycle");
    transform.position.x += 6.f;
    const auto moved = registry.GetWorldTransform(child);
    const auto copy = registry.DuplicateEntity(child);
    CHECK(registry.GetParent(copy) == rig && *registry.TryGet<TransformComponent>(copy) == *registry.TryGet<TransformComponent>(child),
          "Duplicating an attached child reinterpreted its relative transform");
    CHECK(registry.SetParent(child, NullSceneEntity, AttachmentRule::KeepWorld) && matches(moved),
          "Detaching from a rotated, scaled rig moved the child");
    transform.scale.x = 0.f;
    CHECK(!registry.SetParent(child, rig, AttachmentRule::KeepWorld) && registry.GetParent(child) == NullSceneEntity &&
          matches(moved), "Singular parent left a partially attached entity");
    transform.scale = {2.f, 3.f, .5f};
    const auto before = registry.GetWorldTransform(copy);
    const auto forward = registry.GetWorldRotation(copy) * glm::vec3(0, 0, -1);
    CHECK(registry.DestroyEntity(rig), "Cannot remove a nonuniformly scaled rig");
    const auto after = registry.GetWorldTransform(copy);
    CHECK(glm::length(before[3] - after[3]) < 1.e-4f &&
          glm::length(registry.GetWorldRotation(copy) * glm::vec3(0, 0, -1) - forward) < 1.e-4f,
          "Removing a scaled parent changed the entity position or orientation");
    for (int i = 0; i < 3; ++i)
    {
        CHECK(std::abs(glm::length(before[i]) - glm::length(after[i])) < 1.e-4f, "Removing a scaled parent changed axis length");
    }
    return true;
}

static bool CheckEntityRegistry()
{
    using namespace MIKU;
    EntityRegistry world;
    const SceneEntity entity = world.CreateEntity("Mesh");
    CHECK(world.IsValid(entity) && world.GetEntities().size() == 1, "Entity creation failed");
    NameComponent& name = *world.TryGet<NameComponent>(entity);
    CHECK(name.name == "Mesh", "Entity name was lost");
    name.name = "Renamed mesh";
    TransformComponent& transform = *world.TryGet<TransformComponent>(entity);
    transform.position = {1.0f, 2.0f, 3.0f};
    transform.rotationDegrees.z = 90.0f;
    transform.scale.x = 2.0f;
    const glm::vec3 point(transform.GetRelativeTransform() * glm::vec4(1, 0, 0, 1));
    CHECK(glm::length(point - glm::vec3(1, 4, 3)) < 0.0001f, "Transform does not compose scale, rotation and translation");
    CHECK(!world.Remove<TransformComponent>(entity) && world.TryGet<VisibilityComponent>(entity)->visible,
          "Required entity components were lost");
    world.Add<StaticMeshComponent>(entity).sectionIndex = 3;
    CHECK(world.Add<StaticMeshComponent>(entity).sectionIndex == 3, "Adding an existing component discarded its data");
    CHECK(world.Remove<StaticMeshComponent>(entity) && !world.TryGet<StaticMeshComponent>(entity) &&
          !world.Remove<StaticMeshComponent>(entity), "Mesh renderer removal failed");

    CHECK(!world.SetActiveCamera(entity), "Entity without a camera became active");
    const SceneEntity camera = world.CreateEntity("Camera");
    world.Add<CameraComponent>(camera).verticalFovDegrees = 60.0f;
    world.TryGet<TransformComponent>(camera)->rotationDegrees.y = 90.0f;
    SceneCameraPose pose{};
    CHECK(world.SetActiveCamera(camera) && world.TryGetActiveCamera(pose) && pose.verticalFovDegrees == 60.0f &&
          glm::length(pose.forward - glm::vec3(-1, 0, 0)) < 0.0001f, "Active camera ignored its components");
    world.TryGet<VisibilityComponent>(camera)->visible = false;
    CHECK(!world.TryGetActiveCamera(pose), "Hidden camera remained active in the viewport");
    CHECK(world.Remove<CameraComponent>(camera) && world.GetActiveCamera() == NullSceneEntity,
          "Removing the camera component left a stale active camera");
    world.Add<CameraComponent>(camera);
    CHECK(world.SetActiveCamera(camera) && world.DestroyEntity(camera) && world.GetActiveCamera() == NullSceneEntity,
          "Deleting the active camera did not clear selection");
    const SceneEntity replacement = world.CreateEntity("Replacement");
    CHECK(world.IsValid(replacement) && !world.IsValid(camera) && !world.DestroyEntity(camera) &&
          !world.TryGet<NameComponent>(camera) && world.GetEntities().size() == 2 &&
          world.GetEntities().front() == entity && world.TryGet<NameComponent>(entity)->name == "Renamed mesh",
          "An old handle addressed a new entity or changed another entity");
    CHECK(!world.TryAdd<DirectionalLightComponent>(camera) && !world.TryGet<DirectionalLightComponent>(replacement), "Stale handle modified a replacement entity");
    return true;
}


class TemporaryProjectDirectory
{
public:
    explicit TemporaryProjectDirectory(const fs::path& parent)
    {
        fs::create_directories(parent);
        std::random_device random;
        for (int attempt = 0; attempt < 32; ++attempt)
        {
            fs::path candidate = parent / ("SceneAssetTests-" + std::to_string(random()));
            if (fs::create_directory(candidate)) { path = std::move(candidate); return; }
        }
        std::cerr << "Cannot reserve a test directory under " << parent << '\n';
    }
    ~TemporaryProjectDirectory()
    {
        std::error_code error;
        if (!path.empty()) { fs::remove_all(path, error); }
        if (error) { std::cerr << "Cannot clean up " << path << ": " << error.message() << '\n'; }
    }
    fs::path CreateDirectory(const char* name) const
    {
        const fs::path child = path / name;
        fs::create_directory(child);
        return child;
    }
    TemporaryProjectDirectory(const TemporaryProjectDirectory&) = delete;
    TemporaryProjectDirectory& operator=(const TemporaryProjectDirectory&) = delete;
    fs::path path;
};

static bool CheckShaderParameters(const fs::path& directory)
{
    using namespace MIKU;
    const fs::path file = directory / "Test.hlsl";
    std::ofstream(file) << R"hlsl(
        float Progress = 0.5; // @range(0, 1)
        float2 UvScale = float2(1, 2);
        float3 Light; // @color
        float4 Tint = float4(1, 0, 0.5, 1);
        Texture2D Mask;
        float4 PSMain(VertexOutput input) : SV_Target { return Tint; }
    )hlsl";
    std::string error;
    const std::optional<ShaderAsset> shader = ShaderAsset::Load(file, &error);
    CHECK(shader && shader->entry == "PSMain" && shader->layout.parameters.size() == 5 &&
          shader->layout.byteSize == 44, "Surface layout is incomplete: " + error);
    const std::array<std::uint32_t, 5> offsets{0, 4, 12, 24, 40};
    for (size_t index = 0; index < offsets.size(); ++index)
    {
        CHECK(shader->layout.parameters[index].byteOffset == offsets[index], "Surface words were misaligned");
    }
    const std::vector<ShaderParameter>& parameters = shader->layout.parameters;
    CHECK(parameters[0].defaultValue.numbers[0] == .5f && parameters[0].range && (*parameters[0].range)[1] == 1 &&
          parameters[1].defaultValue.numbers[1] == 2 && parameters[2].color &&
          parameters[3].defaultValue.numbers[2] == .5f && parameters[4].defaultValue.resourceKey == ShaderDefaultWhiteTexture,
          "Shader lost its defaults or editor hints");
    const char* invalid[] = {
        "float A; float4 A;", "float a/b;", "float2 A = float2(1,2,3);",
        "Texture2D A = 0;", "float A; // @range(5, 1)"
    };
    for (const char* declarations : invalid)
    {
        std::ofstream(file) << declarations << "\nfloat4 PSMain(VertexOutput v) : SV_Target { return 1; }\n";
        CHECK(!ShaderAsset::Load(file, &error) && !error.empty(), "Malformed shader parameters were accepted");
    }

    const fs::path standalone = directory / "Standalone.hlsl";
    std::ofstream(standalone) << R"hlsl(
        /* float FromComment; */
        float Progress = 0.125; // @range(0, 1) @label("Dissolve amount")
        Texture2D Mask;
        float3 EdgeColor = float3(1.0, 0.25, 0.1); // @color
        float Unused;
        static const float Bias = 0.5;
        struct Helper { float member; };
        float4 PSMain(VertexOutput input) : SV_Target
        {
            float local = Progress + Bias;
            return Mask.Sample(linearWrap, input.uv) * float4(EdgeColor * local, 1);
        }
    )hlsl";
    const std::optional<ShaderAsset> surface = ShaderAsset::Load(standalone, &error);
    CHECK(surface && surface->entry == "PSMain" && surface->layout.parameters.size() == 4,
          "Standalone HLSL exposed the wrong set of parameters: " + error);
    const ShaderParameter* progress = surface->layout.Find("Progress");
    const ShaderParameter* mask = surface->layout.Find("Mask");
    const ShaderParameter* edge = surface->layout.Find("EdgeColor");
    CHECK(progress && mask && edge && surface->layout.Find("Unused") &&
          progress->defaultValue.numbers[0] == .125f && progress->displayName == "Dissolve amount" &&
          progress->range && (*progress->range)[0] == 0 && (*progress->range)[1] == 1 &&
          mask->defaultValue.type == ShaderParameterType::Texture2D && mask->defaultValue.resourceKey == ShaderDefaultWhiteTexture &&
          edge->color && edge->defaultValue.type == ShaderParameterType::Float3 && edge->defaultValue.numbers[1] == .25f,
          "Standalone HLSL lost authoring metadata or the unused public parameter");
    SurfaceRenderState imported;
    imported.alphaMode = SurfaceBlendMode::Blend;
    imported.depthPrepass = true;
    imported.prepassStencilReference = 42;
    CHECK(ResolveSurfaceState(imported, &surface->layout).prepassStencilReference == 42,
          "Default shader did not inherit the custom slot state");
    std::ofstream(standalone) << "// @domain Surface\n// @blend Masked\n// @twoSided false\n"
        "float4 PSMain(VertexOutput input) : SV_Target { return 1; }\n";
    const auto masked = ShaderAsset::Load(standalone, &error);
    CHECK(masked && masked->layout.blendMode == SurfaceBlendMode::Mask && masked->layout.twoSided == false,
          "Missing surface state directives: " + error);
    const auto state = ResolveSurfaceState(imported, &masked->layout);
    CHECK(!state.depthPrepass && !state.prepassStencilReference && !state.doubleSided && state.alphaMode == SurfaceBlendMode::Mask,
          "An explicit surface preset inherited incompatible pass state");
    for (const auto* header : {"// @blend Unknown", "// @blend Opaque\n// @blend Masked", "// @twoSided yes",
                               "// @domain PostProcess\n// @blend Translucent", "// @domain ScreenPass\n// @pass SceneLighting\n// @twoSided true"})
    {
        std::ofstream(standalone) << header << "\nfloat4 PSMain(VertexOutput input) : SV_Target { return 1; }\n";
        CHECK(!ShaderAsset::Load(standalone, &error) && !error.empty(), "Invalid surface metadata was accepted");
    }
    const auto shared = directory / "SharedParameters.hlsli";
    std::ofstream(shared) << "Texture2D Albedo; // @group(\"Textures\") @srgb\n"
                         << "Texture2D Detail; // @default(normal)\n";
    std::ofstream(standalone) << "#include \"SharedParameters.hlsli\" // @parameters\n"
                              << "float4 PSMain(VertexOutput p) : SV_Target { return 1; }\n";
    const auto linked = ShaderAsset::Load(standalone, &error);
    CHECK(linked && linked->hlsl.parameterFiles.size() == 1 &&
          linked->layout.parameters.size() == 2 && linked->layout.parameters[0].group == "Textures" &&
          linked->layout.parameters[0].srgb && linked->layout.parameters[0].fallback == TextureFallback::White &&
          linked->layout.parameters[1].fallback == TextureFallback::Normal, "Shared parameter metadata lost: " + error);
    for (const auto* invalidField : {"float x; // @default(gray)", "Texture2D T; // @default(baseColor)", "TextureCube T; // @default(gray)",
        "Texture2D T; // @default(missing)", "Texture2D T; // @default(normal) @default(black)",
        "float x; // @group(3)", "float x; float x;", "#include \"SharedParameters.hlsli\""})
    {
        std::ofstream(shared) << invalidField;
        CHECK(!ShaderAsset::Load(standalone, &error) && !error.empty(), "Invalid shared parameter block accepted");
    }
    std::ofstream(standalone) << "float Progress;\nfloat3 Progress;\n"
                                 "float4 PSMain(VertexOutput input) : SV_Target { return 1; }\n";
    CHECK(!ShaderAsset::Load(standalone, &error) && !error.empty(), "Duplicate standalone HLSL parameters were accepted");
    std::ofstream(standalone) << "// @vertexAttribute(\"WindWeight\")\nfloat Strength = 0.25;\n"
        "float3 HitColor = float3(1,0,0); // @primitiveData @color\n"
        "// @instanceData\nfloat2 Phase = float2(0.5,0.25); // @range(0, 1)\n"
        "float Gain = 2;\nfloat4 PSMain(VertexOutput input) : SV_Target { return float4(HitColor * input.Strength, Phase.x); }";
    const auto custom = ShaderAsset::Load(standalone, &error);
    CHECK(custom && custom->layout.parameters.size() == 1 && custom->layout.Find("Gain"),
        "Mesh inputs leaked into the material layout: " + error);
    // Bulk per-draw data is independent of vertex output register limits.
    {
        std::ofstream declarations(standalone);
        for (int i = 0; i != 40; ++i) { declarations << "float4 PerDraw" << i << "; // @primitiveData\n"; }
        declarations << "float4 PSMain(VertexOutput v) : SV_Target { return PerDraw39; }\n";
    }
    const auto many = ShaderAsset::Load(standalone, &error);
    CHECK(many && !many->layout.inputs.HasVertexAttributes() && many->layout.inputs.headerBytes == 40 * 16,
          "Primitive fields were limited by vertex interpolator capacity");
    const auto& inputs = custom->layout.inputs;
    CHECK(inputs.fields.size() == 3 && inputs.headerBytes == 16 && inputs.instanceStride == 8 &&
          inputs.fields[0].attribute == "WindWeight" && inputs.fields[0].field.defaultValue.numbers[0] == .25f &&
          inputs.fields[1].kind == MeshInputKind::PrimitiveData && inputs.fields[1].field.color &&
          inputs.fields[2].kind == MeshInputKind::InstanceData && inputs.fields[2].field.range &&
          inputs.fields[2].field.byteOffset == 0, "Inconsistent typed mesh input layout");
    std::ofstream(standalone) << R"hlsl(
        // @gbuffer Layer
        float Offset; // @primitiveData
        float Weight; // @instanceData
        float GetMaterialCoverage(VertexOutput v) { return Weight + Offset; }
        float4 PSMain(VertexOutput v) : SV_Target { return 1; }
        struct Targets {
            float4 A : SV_Target0; float4 B : SV_Target1; float4 C : SV_Target2;
            float4 D : SV_Target3; uint2 E : SV_Target4;
        };
        Targets GBufferPSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace) { return (Targets)0; }
    )hlsl";
    const auto gBuffer = ShaderAsset::Load(standalone, &error);
    CHECK(gBuffer && gBuffer->layout.hasGBufferEntry && gBuffer->layout.gBufferRequiresLayer && gBuffer->layout.parameters.empty(),
          "Missing G-buffer entry or unexpected reflected fields: " + error);
    for (const auto* source : {&gBuffer->hlsl.authored, &gBuffer->hlsl.bindless})
    {
        const auto start = source->find("Targets GBufferPSMain");
        const auto offset = source->find("Offset = asfloat(", start);
        const auto instance = source->find("Input.instanceID", offset);
        const auto clip = source->find("clip(GetMaterialCoverage(Input))", instance);
        CHECK(clip < source->find("return (Targets)0", start) && clip != std::string::npos,
              "G-buffer did not initialize mesh data before shared coverage");
    }
    std::ofstream(standalone) << "float4 GBufferPSMain(VertexOutput v) : SV_Target;\n"
        "// float4 GBufferPSMain(VertexOutput v) : SV_Target { return 0; }\n"
        "float4 PSMain(VertexOutput v) : SV_Target { return 1; }\n";
    const auto forwardOnly = ShaderAsset::Load(standalone, &error);
    CHECK(forwardOnly && !forwardOnly->layout.hasGBufferEntry, "Prototype or comment enabled G-buffer rendering");
    CHECK(forwardOnly->layout.surfacePass == SurfacePass::Default, "Untagged surface assigned a special pass");
    for (const auto pass : {SurfacePass::CartoonOutline, SurfacePass::SingleLayerWater})
    {
        std::ofstream(standalone) << "// @domain Surface\n// @pass "
            << (pass == SurfacePass::CartoonOutline ? "CartoonOutline" : "SingleLayerWater")
            << "\nfloat4 PSMain(VertexOutput input) : SV_Target { return 1; }\n";
        const auto surface = ShaderAsset::Load(standalone, &error);
        CHECK(surface && surface->layout.surfacePass == pass && ReadShaderTarget(standalone) == ShaderTarget::Surface,
              "Surface pass metadata changed the domain or was lost: " + error);
    }
    for (const auto* header : {"// @instanceData\nuint Index;\n", "// @primitiveData\nTexture2D Map;\n", "// @instanceData\nfloat MyField;\nfloat MyField;\n",
            "// @gbuffer Layer\n", "// @gbuffer Unknown\n",
            "// @domain PostProcess\nfloat4 GBufferPSMain(VertexOutput v) : SV_Target { return 1; }\n",
            "// @domain ScreenPass\n// @pass SceneLighting\nfloat4 GBufferPSMain(VertexOutput v) : SV_Target { return 1; }\n",
            "// @domain PostProcess\n// @vertexAttribute\nfloat Weight;\n", "float x; // @instanceData @primitiveData\n",
            "// @vertexAttribute(\"A\", positionFromOffset)\nfloat2 A;\n", "float uv; // @vertexAttribute\n",
            "float x; // @vertexAttribute(0)\n", "// @vertexAttribute(\"\")\nfloat A;\n",
            "// @domain PostProcess\n// @pass SingleLayerWater\n", "// @domain ScreenPass\n// @pass CartoonOutline\n",
            "// @domain Surface\n// @pass SceneLighting\n", "// @domain ScreenPass\n",
            "// @domain ScreenPass\n// @pass Lighting\n", "// @domain PostProcess\n// @domain Surface\n",
            "// @domain Surface\n// @lightParameters Params.hlsli\n", "float A; // @srgb\n"})
    {
        std::ofstream(standalone) << header << "float4 PSMain(VertexOutput input) : SV_Target { return 1; }\n";
        CHECK(!ShaderAsset::Load(standalone, &error) && !error.empty(), "Invalid shader target or resource metadata accepted");
    }
    std::ofstream(standalone) << "// @domain ScreenPass\n// @pass ShadingMask\nfloat4 PSMain(VertexOutput p) : SV_Target { return 0; }";
    CHECK(ReadShaderTarget(standalone) == ShaderTarget::ShadingMask, "Screen pass target lost");
    const auto descriptor = directory / "Test.shader";
    std::ofstream(descriptor) << R"({"version":3,"source":"Standalone.hlsl","parameters":[]})";
    CHECK(!ShaderAsset::Load(descriptor, &error) && !error.empty(), "Retired shader descriptor accepted");
    const auto lights = directory / "Params.hlsli";
    ShaderParameterLayout fields;
    std::ofstream(lights) << "struct LightParameters { uint tag; float a; };";
    CHECK(LoadLightParameterLayout(lights, fields, &error) && fields.byteSize == 8 && fields.parameters[0].unsignedInteger &&
          fields.parameters[1].byteOffset == 4, "Per-light HLSL layout is not tightly packed");
    std::ofstream(lights) << "struct LightParameters { uint tag; float tag; };";
    CHECK(!LoadLightParameterLayout(lights, fields, &error) && fields.byteSize == 8, "Invalid layout replaced a working version");
    return true;
}

static bool CheckAudio(const fs::path& directory)
{
    using namespace MIKU;
    const auto file = directory / "source.map";
    const auto wave = directory / "voice.wav";
    CHECK(WriteAudioTestClip(wave), "Cannot write audio test clip");
    std::ofstream(directory / "actor.voices") << R"({"clips":[
        {"id":"line","name":"Hello","locale":"Chinese","file":"voice.wav"},
        {"id":"alternate","file":"voice.wav"}]})";
    std::string error;
    AudioWave pcm;
    CHECK(pcm.Load(directory, "voice.wav", &error) && pcm.sampleRate == 8000 && pcm.channels == 1 &&
          pcm.Frames() == 16000 && pcm.samples[0] == -32768 && pcm.samples[1] == 32767, error);
    std::ofstream(directory / "bad.wav") << "RIFF";
    CHECK(!pcm.Load(directory, "bad.wav", &error) && !error.empty() && pcm.Frames() == 16000,
          "Truncated wave replaced the previous clip");
    AudioLibrary library;
    CHECK(library.Load(directory, "voice.wav", &error) && library.clips.size() == 1 &&
          library.Find("") && library.Find("")->file == "voice.wav", "Standalone WAV was not playable");
    std::ofstream(directory / "bad.voices") << R"({"clips":[{"id":"a","file":"../voice.wav"}]})";
    CHECK(!library.Load(directory, "bad.voices"), "Path traversal in audio library");
    std::ofstream(directory / "bad.voices") << R"({"clips":[{"id":"a","file":"voice.wav"},{"id":"a","file":"voice.wav"}]})";
    CHECK(!library.Load(directory, "bad.voices"), "Duplicate audio IDs were accepted");
    EntityRegistry registry;
    const auto entity = registry.CreateEntity("Voice");
    const AudioSourceComponent settings{"actor.voices", "line", 0.f, true, false};
    registry.Add<AudioSourceComponent>(entity) = settings;
    EntityRegistry copy;
    CHECK(registry.CloneTo(copy) && copy.TryGet<AudioSourceComponent>(entity) &&
          *copy.TryGet<AudioSourceComponent>(entity) == settings, "Audio source lost in history snapshot");
    CHECK(SaveMap(file, registry, &error), error);
    registry.TryGet<AudioSourceComponent>(entity)->volume = 2.f;
    CHECK(!SaveMap(directory / "invalid.map", registry), "Out-of-range volume accepted");
    World world("Voice test");
    CHECK(world.OpenMap(file, directory, &error), error);
    auto& loaded = world.GetEntityRegistry();
    const auto actor = loaded.GetEntities().front();
    auto* audio = loaded.TryGet<AudioSourceComponent>(actor);
    CHECK(audio && *audio == settings, "Audio source lost on map reload");
    const auto* bank = world.GetAudioLibrary(actor, &error);
    CHECK(bank && bank->clips.size() == 2 && bank->Find("line") && bank->Find("line")->locale == "Chinese" &&
          bank->Find("line")->name == "Hello" && !bank->Find("missing"), "Audio library lookup failed");
    audio->clip = "missing";
    CHECK(!world.PlayAudio(actor, &error) && !error.empty(), "Unknown clip accepted");
    audio->clip = "line";
    audio->loop = false;

    // Zero gain keeps the hardware check silent. Headless machines still run all PCM and map tests above.
    if (!world.PlayAudio(actor, &error))
    {
        CHECK(error.find("Opening the default audio device") != std::string::npos, error);
        std::cout << "Audio device unavailable, skipping output checks: " << error << std::endl;
        return true;
    }
    world.Tick(0.f);
    for (int i = 0; i < 100 && world.GetAudioPlayback(actor).seconds == 0.f; ++i)
    { std::this_thread::sleep_for(std::chrono::milliseconds(10)); }
    const auto state = world.GetAudioPlayback(actor);
    CHECK(state.playing && state.seconds > 0.f && state.duration == 2.f, "Audio device did not consume PCM");
    audio->loop = true;
    world.UpdateAudio();
    world.PauseAudio(actor);
    CHECK(world.GetAudioPlayback(actor).paused && !world.GetAudioPlayback(actor).playing, "Pause failed");
    audio->loop = false;
    world.UpdateAudio();
    CHECK(world.GetAudioPlayback(actor).paused, "Editing loop discarded paused samples");
    CHECK(world.PlayAudio(actor) && world.GetAudioPlayback(actor).playing, "Resume failed");
    audio->clip = "alternate";
    CHECK(world.PlayAudio(actor), "Switching voice line failed");
    world.Tick(0.f);
    CHECK(world.GetAudioPlayback(actor).playing, "New clip was interrupted on tick");
    world.StopAudio(actor);
    CHECK(!world.GetAudioPlayback(actor).playing && !world.GetAudioPlayback(actor).paused, "Stop failed");
    audio->autoplay = true;
    world.Tick(0.f);
    CHECK(world.GetAudioPlayback(actor).playing, "Autoplay did not start");
    world.StopAudio(actor);
    world.Tick(0.f);
    CHECK(!world.GetAudioPlayback(actor).playing, "Autoplay restarted after Stop");
    CHECK(world.PlayAudio(actor) && loaded.Remove<AudioSourceComponent>(actor) &&
          !world.GetAudioPlayback(actor).playing, "A deleted source left its voice running");
    loaded.Add<AudioSourceComponent>(actor) = {"voice.wav", "", 0.f};
    CHECK(world.PlayAudio(actor), "Direct WAV playback failed");
    world.NewMap();
    CHECK(!world.GetAudioPlayback(actor).playing, "Voice survived a map change");
    std::cout << "XAudio2 playback and lifecycle tests passed" << std::endl;
    return true;
}

static bool CheckMapFile(const fs::path& directory)
{
    using namespace MIKU;
    const fs::path file = directory / "scene.map";
    EntityRegistry source;
    const SceneEntity discarded = source.CreateEntity();
    const SceneEntity model = source.CreateEntity("Edited mesh");
    source.DestroyEntity(discarded);
    const SceneEntity camera = source.CreateEntity("Camera and light");
    source.Add<StaticMeshComponent>(model) = {2, "Models/Edited.glb"};
    source.TryGet<StaticMeshComponent>(model)->meshTint = {0.2f, 0.4f, 0.8f, 1};
    MeshComponent& authored = *source.GetMesh(model);
    authored.shadowOnly = true;
    authored.primitiveData["HitStrength"] = {ShaderParameterType::Float, {.7f}};
    authored.occlusionCapsules.push_back({{1,2,3}, {4,5,6}, .11f, 2.f, .6f});
    authored.occlusionCapsules.emplace_back();
    authored.instances.resize(2);
    authored.instances[1].transform = {{1, 2, 3}, {-20, 40, 90}, {-1, 2, 1}};
    authored.instances[1].customData["Wind"] = {ShaderParameterType::Float2, {.1f, .8f}};
    auto& emitter = source.Add<ParticleEmitterComponent>(model);
    emitter.particlesPerSource = 7;
    emitter.seed = 0xf1234567;
    emitter.velocitySpread = {.3f, .5f, 0};
    emitter.spinDegreesPerSecond = -15.f;
    emitter.faceCamera = false;
    authored.slotOverrides["Lining"].shaderParameters["Progress"] = {ShaderParameterType::Float, {0.35f}, {}};
    authored.slotOverrides["Coat"].shaderParameters["Mask"] = {ShaderParameterType::Texture2D, {}, "Textures/Spots.png"};
    authored.slotOverrides["Coat"].shaderParameters["Glow"] = {ShaderParameterType::Float3, {0.25f, 1.5f, -0.5f}, {}};
    authored.slotOverrides["Coat"].shaderParameters["BaseColorMap"] = {ShaderParameterType::Texture2D, {}, "Textures/衣料.png"};
    authored.slotOverrides["Coat"].shaderParameters["ToonRamp"] = {ShaderParameterType::Texture2D, {}, "white"};
    source.Add<FolderComponent>(camera);
    CHECK(source.SetParent(model, camera), "Cannot attach a child to a later entity");
    source.Add<PointLightComponent>(camera).range = 14;
    source.Add<SpotLightComponent>(model).angleDegrees = 24;
    source.TryGet<VisibilityComponent>(model)->visible = false;
    *source.TryGet<TransformComponent>(model) = {{1, 2, 3}, {-12, 34, 56}, {2, 3, -1}};
    source.Add<CameraComponent>(camera) = {61, 0.2f, 200};
    CHECK(!source.TryGet<CameraComponent>(camera)->infiniteFarPlane, "Existing perspective cameras should keep a finite far plane");
    source.TryGet<CameraComponent>(camera)->infiniteFarPlane = true;
    source.Add<DirectionalLightComponent>(camera) = {{-1, 2, 3}, {1, 0.5f, 0.25f}, 2.0f};
    source.SetActiveCamera(camera);
    EntityRegistry loaded;
    CHECK(SaveMap(file, source) && LoadMap(file, loaded), "Scene round-trip failed");
    const std::vector<SceneEntity>& entities = loaded.GetEntities();
    const MeshComponent* restored = loaded.GetMesh(entities.front());
    CHECK(restored && restored->shadowOnly && restored->occlusionCapsules == authored.occlusionCapsules &&
          restored->primitiveData == authored.primitiveData && restored->instances == authored.instances &&
          restored->slotOverrides == authored.slotOverrides &&
          loaded.TryGet<ParticleEmitterComponent>(entities.front()) &&
          *loaded.TryGet<ParticleEmitterComponent>(entities.front()) == emitter,
        "Primitive data, instances or slot overrides did not survive scene reload");
    emitter.lifetime = 0.f;
    CHECK(!SaveMap(file, source), "An invalid particle lifetime was saved");
    source.Remove<ParticleEmitterComponent>(model);
    authored.occlusionCapsules[0].radius = -1.f;
    CHECK(!SaveMap(file, source), "A negative capsule radius was saved");
    authored.occlusionCapsules.clear();
    authored.instances[0].customData["Bad"] = {ShaderParameterType::Texture2D, {}, "white"};
    CHECK(!SaveMap(file, source), "Per-instance data accepted a material texture");
    authored.instances[0].customData.clear();
    CHECK(entities.size() == 2 && loaded.GetActiveCamera() == entities[1] &&
          loaded.TryGet<NameComponent>(entities[0])->name == "Edited mesh" &&
          loaded.TryGet<NameComponent>(entities[1])->name == "Camera and light", "Entity order, names or camera binding changed");
    const TransformComponent& transform = *loaded.TryGet<TransformComponent>(entities[0]);
    CHECK(transform.position == glm::vec3(1, 2, 3) && transform.rotationDegrees == glm::vec3(-12, 34, 56) &&
          transform.scale == glm::vec3(2, 3, -1) && !loaded.TryGet<VisibilityComponent>(entities[0])->visible &&
          loaded.TryGet<StaticMeshComponent>(entities[0])->sectionIndex == 2 && !loaded.TryGet<CameraComponent>(entities[0]),
          "Mesh components did not round-trip");
    CHECK(loaded.GetParent(entities[0]) == entities[1] && loaded.TryGet<FolderComponent>(entities[1]) &&
          loaded.TryGet<PointLightComponent>(entities[1])->range == 14 && loaded.TryGet<SpotLightComponent>(entities[0])->angleDegrees == 24 &&
          loaded.TryGet<StaticMeshComponent>(entities[0])->meshTint == glm::vec4(0.2f, 0.4f, 0.8f, 1),
          "Hierarchy, light parameters or instance material tint changed after reopening");
    const CameraComponent& lens = *loaded.TryGet<CameraComponent>(entities[1]);
    const DirectionalLightComponent& light = *loaded.TryGet<DirectionalLightComponent>(entities[1]);
    SceneCameraPose savedPose{};
    CHECK(lens.infiniteFarPlane && loaded.TryGetActiveCamera(savedPose) && savedPose.infiniteFarPlane,
          "Camera infinite far plane setting was lost");
    CHECK(lens.verticalFovDegrees == 61.0f && lens.nearClip == 0.2f && lens.farClip == 200.0f &&
          light.direction == glm::vec3(-1, 2, 3) && light.color == glm::vec3(1, 0.5f, 0.25f) &&
          light.intensity == 2.0f && !loaded.TryGet<StaticMeshComponent>(entities[1]), "Camera or light edit was lost");

    source.SetActiveCamera(NullSceneEntity);
    source.TryGet<NameComponent>(model)->name = "Second revision";
    CHECK(SaveMap(file, source) && LoadMap(file, loaded), "Cannot read the second revision");
    CHECK(loaded.GetActiveCamera() == NullSceneEntity &&
          loaded.TryGet<NameComponent>(loaded.GetEntities().front())->name == "Second revision", "Scene replacement was not saved");
    source.TryGet<CameraComponent>(camera)->nearClip = -1.0f;
    std::string error;
    CHECK(!SaveMap(file, source, &error) && !error.empty(), "Invalid edits were accepted");
    EntityRegistry preserved;
    CHECK(LoadMap(file, preserved) && preserved.GetEntities().size() == 2 &&
          preserved.TryGet<NameComponent>(preserved.GetEntities().front())->name == "Second revision",
          "Invalid edits damaged the previous save");
    CHECK(loaded.GetMesh(loaded.GetEntities().front())->asset == "Models/Edited.glb", "Map lost its mesh key");

    for (const char* invalid : {R"({"version":3,"entities":[],"activeCamera":null})",
                                R"({"version":2,"entities":[],"activeCamera":null})",
                                R"({"version":6,"persistentLevel":{"worldSettings":{"activeCamera":0},"entities":[]}})",
                                R"({"version":6,"persistentLevel":{"worldSettings":{"activeCamera":null},"entities":[{}]}})",
                                R"({"version":1,"entities":[],"activeCamera":0})", "{ damaged"})
    {
        std::ofstream(file) << invalid;
        CHECK(!LoadMap(file, loaded, &error) && !error.empty() && loaded.GetEntities().size() == 2, "Broken scene replaced the current world");
    }
    const fs::path existing = directory / "existing-directory";
    fs::create_directory(existing);
    CHECK(!SaveMap(existing, loaded, &error) && !error.empty() && fs::is_directory(existing), "Failed replacement changed the destination");
    for (const fs::directory_entry& entry : fs::directory_iterator(directory))
    { CHECK(entry.path().extension() != ".tmp", "Failed scene replacement left a temporary file"); }

    std::ofstream(file) << R"({"version":6,"persistentLevel":{"worldSettings":{"activeCamera":null},"entities":[{"name":"Legacy","visible":true,"components":{
        "transform":{"position":[0,0,0],"rotationDegrees":[0,0,0],"scale":[1,1,1]},"staticMesh":{"sectionIndex":0}}}]}})";
    EntityRegistry explicitMesh;
    CHECK(!LoadMap(file, explicitMesh, &error) && !error.empty(), "Map accepted a missing mesh key");
    auto& mesh = explicitMesh.Add<StaticMeshComponent>(explicitMesh.CreateEntity("Model"));
    CHECK(!SaveMap(file, explicitMesh, &error) && !error.empty(), "Map wrote an anonymous mesh");
    std::ofstream(file) << R"({"version":6,"persistentLevel":{"worldSettings":{"activeCamera":null},"entities":[{"name":"Empty","visible":true,"components":{
        "transform":{"position":[0,0,0],"rotationDegrees":[0,0,0],"scale":[1,1,1]},"staticMesh":{"asset":"","sectionIndex":"all"}}}]}})";
    CHECK(!LoadMap(file, explicitMesh, &error) && explicitMesh.GetEntities().size() == 1, "Map guessed a model for an empty key");
    mesh = {StaticMeshComponent::AllSections, "Props/Second.gltf"};
    EntityRegistry external;
    CHECK(SaveMap(file, explicitMesh) && LoadMap(file, external), "Cannot round-trip mesh reference");
    StaticMeshComponent* imported = external.TryGet<StaticMeshComponent>(external.GetEntities().front());
    CHECK(imported->asset == mesh.asset && imported->sectionIndex == StaticMeshComponent::AllSections,
          "A full external mesh did not round-trip before asset registration");
    mesh.sectionIndex = 7;
    CHECK(SaveMap(file, explicitMesh) && LoadMap(file, external), "Cannot round-trip external section");
    imported = external.TryGet<StaticMeshComponent>(external.GetEntities().front());
    CHECK(imported->asset == mesh.asset && imported->sectionIndex == 7, "The asset section was not preserved");
    for (const char* unsafe : {"../outside.glb", "Models/../outside.glb", "/outside.glb", "C:/outside.glb",
                               "Models\\outside.glb", "Models/.. /outside.glb"})
    {
        mesh.asset = unsafe;
        CHECK(!SaveMap(file, explicitMesh, &error) && !error.empty(), "A non-project-relative mesh key was saved");
    }
    std::ofstream(file) << R"({"version":6,"persistentLevel":{"worldSettings":{"activeCamera":null},"entities":[{"name":"Invalid","visible":true,"components":{
        "transform":{"position":[0,0,0],"rotationDegrees":[0,0,0],"scale":[1,1,1]},
        "staticMesh":{"asset":"../outside.gltf","sectionIndex":"all"}}}]}})";
    CHECK(!LoadMap(file, external, &error) && !error.empty() && external.TryGet<StaticMeshComponent>(external.GetEntities().front())->asset == "Props/Second.gltf",
          "An escaping asset key replaced the loaded world");
    EntityRegistry pose;
    const SceneEntity modelEntity = pose.CreateEntity("Rig");
    SkeletalMeshComponent& rig = pose.Add<SkeletalMeshComponent>(modelEntity);
    rig.asset = "Model/Rig.gltf";
    rig.boneRotations["Palm"] = {10, 20, -30};
    rig.boneRotationInputs["PalmOrientation"] = "Palm";
    rig.bonePositionInputs["PalmPosition"] = "Palm";
    rig.secondaryMotion.asset = "Model/Rig.secondarymotion";
    rig.secondaryMotion.enabled = true;
    rig.secondaryMotion.debug = true;
    rig.secondaryMotion.hair.mode = MotionMode::Blend;
    rig.secondaryMotion.hair.weight = .35f;
    rig.secondaryMotion.chest.mode = MotionMode::Replace;
    rig.secondaryMotion.thigh.enabled = false;
    rig.secondaryMotion.thigh.limits = {.002f, .004f, .007f};
    rig.secondaryMotion.quality = MotionQuality::Medium;
    rig.secondaryMotion.skirt.mode = MotionMode::Blend;
    rig.secondaryMotion.skirt.gain = .72f;
    rig.secondaryMotion.train.enabled = true;
    rig.secondaryMotion.train.limits = {.035f, .008f, .012f};
    rig.animationOnlySections = {4, 0, 7};
    rig.sectionMotionWeights = {{2, .32f}, {4, .5f}, {5, 0.f}};
    rig.secondaryMotion.clothSections[3] = {.01f, .123f, .75f, .55f};
    rig.secondaryMotion.clothOverrides = {{"gravityScale", .27f}, {"density", .13f}, {"bending", .000021f}};
    rig.sectionPhysics[3] = {rig.secondaryMotion, 6};
    auto& silkMotion = rig.sectionPhysics.at(3).settings;
    silkMotion.asset = "Model/Silk.secondarymotion";
    silkMotion.solver = MotionSolver::XPBD;
    silkMotion.garment = GarmentMode::Baked;
    silkMotion.garmentDrive = GarmentDrive::Replace;
    silkMotion.fabric = GarmentFabric::Chiffon;
    silkMotion.hair.enabled = false;
    silkMotion.hairPhysics = {HairSolver::Baked, .68f, 1.25f, .44f, .7f, false};
    silkMotion.hairPhysics.cohesion = .73f;
    silkMotion.hairPhysics.shapeMemory = 0.f;
    silkMotion.hairPhysics.friction = 1.f;
    silkMotion.hairPhysics.responseTime = .15f;
    silkMotion.thigh.weight = .45f;
    silkMotion.clothOverrides["gravityScale"] = .62f;
    silkMotion.collision = {4, false, false, 13, .65f, .036f};
    silkMotion.collisionDebug = true;
    auto& painted = silkMotion.clothPaint[3];
    painted.topology = 0xfedcba9876543210ULL;
    painted.mask = {0.f, .5f, -1.f, -1.f, 1.f, -1.f};
    painted.maxDistance = {-1.f, 0.f, .48f, .123f, -1.f, -1.f};
    painted.pin = {-1.f, -1.f, -1.f, 1.f, 0.f, .45f};
    painted.thickness = {.0001f, -1.f, -1.f, -1.f, -1.f, .05f};
    rig.secondaryMotion.clothPaint[1] = {1, {}, {}, {.23f, -1.f, -1.f}, {}};
    silkMotion.chainDynamics = true;
    silkMotion.fittedTissue = true;
    auto& links = silkMotion.physicsPaint[3];
    links.kind = PhysicsKind::Chain;
    links.topology = painted.topology;
    links.angle = {1.f, .7f, -1.f, -1.f, 0.f, 2.f};
    links.density = {.5f, -1.f, 1.5f, -1.f, -1.f, -1.f};
    auto& hair = rig.secondaryMotion.physicsPaint[1];
    hair.kind = PhysicsKind::Hair;
    hair.topology = 123;
    hair.inertia = {.2f, -1.f, 1.65f};
    auto& hairSection = rig.sectionPhysics[8].settings;
    hairSection.asset = rig.secondaryMotion.asset;
    hairSection.enabled = true;
    hairSection.hairPhysics.solver = HairSolver::Pmx;
    auto& weightedHair = hairSection.physicsPaint[8];
    weightedHair.kind = PhysicsKind::Hair;
    weightedHair.topology = 456;
    weightedHair.motionWeight = {0.f, .15f, ClothPaint::Unpainted, .9f, 1.f, ClothPaint::Unpainted};
    rig.sectionPhysics[9] = {{}, 10};
    auto& hybridSection = rig.sectionPhysics[9].settings;
    hybridSection.asset = rig.secondaryMotion.asset;
    hybridSection.enabled = true;
    hybridSection.hairPhysics.solver = HairSolver::Hybrid;
    hybridSection.hairPhysics.constraintScale = 0.f;
    hybridSection.hairPhysics.sheetStrength = .81f;
    hybridSection.hairPhysics.shearDamping = .42f;
    hybridSection.hairPhysics.flowShelter = 1.f;
    hybridSection.hairPhysics.flowLift = .23f;
    rig.sectionPhysics[2] = {}; // Explicitly disable one section even though the inherited settings are enabled.
    rig.slotOverrides["Silk"].shaderAsset = "Shaders/Cloth.hlsl";
    rig.slotOverrides["Silk"].tint = {0.25f, 0.5f, 1.f, 1.f};
    rig.slotOverrides["Silk"].visible = false;
    rig.slotOverrides["Silk"].shaderParameters["SphereMap"] = {ShaderParameterType::Texture2D, {}, "Textures/Silk.png"};
    rig.slotOverrides["Inherited"] = {};
    CHECK(SaveMap(file, pose, &error) && LoadMap(file, external, &error), error);
    const SkeletalMeshComponent* savedRig = external.TryGet<SkeletalMeshComponent>(external.GetEntities().front());
    CHECK(savedRig && savedRig->secondaryMotion == rig.secondaryMotion &&
          savedRig->sectionPhysics == rig.sectionPhysics &&
          savedRig->PhysicsSurface(6) == 3 && savedRig->PhysicsSurface(3) == 3 &&
          savedRig->PhysicsSurface(MeshComponent::AllSections) == MeshComponent::AllSections &&
          &savedRig->PhysicsSettings(6) == &savedRig->PhysicsSettings(3) && savedRig->PhysicsSettings(3) == silkMotion &&
          !savedRig->PhysicsSettings(2).enabled && &savedRig->PhysicsSettings(1) == &savedRig->secondaryMotion &&
          savedRig->animationOnlySections == rig.animationOnlySections &&
          savedRig->sectionMotionWeights == rig.sectionMotionWeights &&
          savedRig->boneRotations == rig.boneRotations && savedRig->boneRotationInputs == rig.boneRotationInputs &&
          savedRig->bonePositionInputs == rig.bonePositionInputs && savedRig->slotOverrides.size() == 1 &&
          savedRig->slotOverrides.at("Silk").shaderAsset == "Shaders/Cloth.hlsl" &&
          savedRig->slotOverrides.at("Silk").tint == rig.slotOverrides.at("Silk").tint &&
          !savedRig->slotOverrides.at("Silk").visible &&
          savedRig->slotOverrides.at("Silk").shaderParameters == rig.slotOverrides.at("Silk").shaderParameters,
          "Skeletal mesh pose or named material slot did not round-trip");
    {
        const nlohmann::json::json_pointer sectionsPath("/persistentLevel/entities/0/components/skeletalMesh/animationOnlySections");
        const nlohmann::json::json_pointer motionPath("/persistentLevel/entities/0/components/skeletalMesh/secondaryMotion");
        const nlohmann::json::json_pointer physicsPath("/persistentLevel/entities/0/components/skeletalMesh/sectionPhysics");
        auto document = nlohmann::json::parse(std::ifstream(file));
        const auto& physics = document.at(physicsPath);
        CHECK(physics.size() == 4 && physics[0]["section"] == 2 && !physics[0].contains("outline") &&
              physics[1]["section"] == 3 && physics[1]["outline"] == 6 &&
              physics[1]["settings"]["asset"] == silkMotion.asset && physics[2]["section"] == 8,
              "Section physics entries lost ordering, settings or outline links");
        const auto& hairPaint = physics[2]["settings"]["physicsPaint"][0];
        const auto& restoredHair = savedRig->PhysicsSettings(8).physicsPaint.at(8);
        const nlohmann::json weights = {{0, 0.f, .15f}, {3, .9f, 1.f}};
        const auto channel = std::find_if(std::begin(PhysicsPaintChannels), std::end(PhysicsPaintChannels),
            [](const auto& c) { return c.values == &PhysicsPaint::motionWeight; });
        CHECK(channel != std::end(PhysicsPaintChannels) && channel->Default(PhysicsKind::Hair) == 1.f &&
              hairPaint.at("kind") == "Hair" && hairPaint.at("vertexCount") == 6 && hairPaint.at("motionWeight") == weights &&
              restoredHair.motionWeight == weightedHair.motionWeight &&
              restoredHair.Value(channel->values, 2, channel->Default(PhysicsKind::Hair)) == 1.f &&
              !document.at(motionPath)["physicsPaint"][0].contains("motionWeight"),
              "Hair motion weights lost sparse inheritance, section ownership or their default");
        for (const char* patch : {R"({"kind":"SoftBody"})", R"({"kind":"Chain"})",
                                  R"({"motionWeight":[[0,-0.01]]})", R"({"motionWeight":[[0,1.01]]})"})
        {
            auto bad = document;
            bad.at(physicsPath)[2]["settings"]["physicsPaint"][0].update(nlohmann::json::parse(patch));
            std::ofstream(file) << bad;
            CHECK(!LoadMap(file, external, &error) && error.find("physicsPaint") != std::string::npos &&
                  external.TryGet<SkeletalMeshComponent>(external.GetEntities().front()) == savedRig,
                  std::string("Invalid hair motion weight replaced the loaded rig: ") + patch);
        }
        const auto& paint = physics[1]["settings"]["clothPaint"][0];
        CHECK(paint.at("section") == 3 && paint.at("topology") == "fedcba9876543210" &&
              paint.at("vertexCount") == 6 && paint.at("mask") == nlohmann::json::parse("[[0,0,0.5],[4,1]]") &&
              !physics[0]["settings"].contains("clothPaint") && !document.at(motionPath)["clothPaint"][0].contains("mask") &&
              document.at(motionPath)["clothPaint"][0]["topology"] == "0000000000000001",
              "Sparse corner runs, inherited channels or the exact topology id were lost");
        for (const char* patch : {
                 R"({"kind":"Unknown"})", R"({"kind":"Hair"})", R"({"angle":[[0,3.15]]})",
                 R"({"density":[[3,0]]})", R"({"mask":[[7,1]]})", R"({"volume":[[0,0.8]]})"})
        {
            auto bad = document;
            bad.at(physicsPath)[1]["settings"]["physicsPaint"][0].update(nlohmann::json::parse(patch));
            std::ofstream(file) << bad;
            CHECK(!LoadMap(file, external, &error) && error.find("physicsPaint") != std::string::npos &&
                  external.TryGet<SkeletalMeshComponent>(external.GetEntities().front()) == savedRig,
                  std::string("Invalid dynamics paint replaced the loaded rig: ") + patch);
        }
        for (const char* patch : {
                 R"({"section":4294967295})", R"({"topology":123})", R"({"topology":"0000000000000000"})",
                 R"({"topology":"12345"})", R"({"topology":"fedcba987654321z"})",
                 R"({"vertexCount":0})", R"({"vertexCount":5})", R"({"vertexCount":4194306})",
                 R"({"extra":[]})", R"({"mask":[]})", R"({"mask":[[0]]})", R"({"mask":[[0,-1]]})",
                 R"({"mask":[[-1,1]]})", R"({"mask":[[0.5,1]]})", R"({"mask":[[5,0,1]]})",
                 R"({"mask":[[18446744073709551615,1]]})", R"({"mask":[[2,0,1],[3,1]]})",
                 R"({"mask":[[3,0],[0,1]]})", R"({"mask":[[2,1.01]]})", R"({"mask":[[2,null]]})",
                 R"({"maxDistance":[[0,0.481]]})", R"({"pin":[[1,-0.1]]})",
                 R"({"thickness":[[2,0]]})", R"({"thickness":[[0,0.051]]})"})
        {
            auto bad = document;
            bad.at(physicsPath)[1]["settings"]["clothPaint"][0].update(nlohmann::json::parse(patch));
            std::ofstream(file) << bad;
            CHECK(!LoadMap(file, external, &error) && error.find("clothPaint") != std::string::npos &&
                  external.TryGet<SkeletalMeshComponent>(external.GetEntities().front()) == savedRig,
                  std::string("Invalid cloth paint replaced the loaded rig or lacked a diagnostic: ") + patch);
        }
        {
            auto bad = document;
            auto& entries = bad.at(motionPath)["clothPaint"];
            entries.push_back(paint);
            entries.push_back(paint);
            std::ofstream(file) << bad;
            CHECK(!LoadMap(file, external, &error) && error.find("clothPaint") != std::string::npos,
                  "Duplicate painted section was accepted");
            for (std::size_t i = 0; i < entries.size(); ++i)
            {
                entries[i] = paint;
                entries[i]["section"] = i;
                entries[i]["vertexCount"] = 4194303;
            }
            std::ofstream(file) << bad;
            CHECK(!LoadMap(file, external, &error) && error.find("clothPaint") != std::string::npos,
                  "Sparse runs expanded beyond the map paint budget");
        }
        CHECK(document.at(sectionsPath) == nlohmann::json::array({0, 4, 7}),
              "Per-section animation choices did not serialize as sorted indices");
        CHECK(!document.at(motionPath).contains("solver") && savedRig->secondaryMotion.solver == MotionSolver::Legacy,
              "Saving a legacy scene changed the solver or added a default field");
        const auto& hairData = physics[1]["settings"].at("hairPhysics");
        CHECK(IsLiveHair(HairSolver::Pmx) && IsLiveHair(HairSolver::Realtime) &&
              !IsLiveHair(HairSolver::Legacy) && !IsLiveHair(HairSolver::Baked) &&
              physics[2]["settings"].at("hairPhysics").at("solver") == "Pmx" &&
              savedRig->PhysicsSettings(8).hairPhysics == hairSection.hairPhysics,
              "PMX hair did not round-trip as an independent live section solver");
        const auto& hybridData = physics[3]["settings"].at("hairPhysics");
        CHECK(IsLiveHair(HairSolver::Hybrid) && hybridData.at("solver") == "Hybrid" &&
              hybridData.at("constraintScale") == 0.f && !hairData.contains("constraintScale") &&
              hybridData.at("sheetStrength") == .81f && hybridData.at("shearDamping") == .42f &&
              hybridData.at("flowShelter") == 1.f && hybridData.at("flowLift") == .23f &&
              savedRig->PhysicsSettings(10).hairPhysics == hybridSection.hairPhysics &&
              !hairData.contains("sheetStrength") && !hairData.contains("shearDamping") &&
              !hairData.contains("flowShelter") && !hairData.contains("flowLift"),
              "Hybrid hair settings lost the linked outline or affected another section");
        CHECK(!document.at(motionPath).contains("hairPhysics") &&
              savedRig->secondaryMotion.hairPhysics == HairSettings{} && hairData["solver"] == "Baked" &&
              hairData.at("cohesion") == .73f && hairData.at("shapeMemory") == 0.f &&
              hairData.at("friction") == 1.f && hairData.at("responseTime") == .15f,
              "Section hair solver changed the default Legacy hair settings");
        for (const auto solver : {HairSolver::Realtime, HairSolver::Pmx, HairSolver::Hybrid})
        {
            auto realtime = document;
            realtime.at(motionPath)["hairPhysics"] = {{"solver", HairSolverNames[static_cast<unsigned>(solver)]}};
            std::ofstream(file) << realtime;
            EntityRegistry restored;
            CHECK(LoadMap(file, restored, &error), error);
            auto expected = rig.secondaryMotion;
            expected.hairPhysics.solver = solver;
            const auto* loaded = restored.TryGet<SkeletalMeshComponent>(restored.GetEntities().front());
            CHECK(loaded && loaded->secondaryMotion == expected &&
                  !loaded->secondaryMotion.SameSimulation(rig.secondaryMotion) &&
                  loaded->PhysicsSettings(6).hairPhysics == silkMotion.hairPhysics,
                  "Sparse hair properties or per-section settings were not restored");
            for (const auto field : {&HairSettings::cohesion, &HairSettings::shapeMemory,
                                     &HairSettings::friction, &HairSettings::responseTime,
                                     &HairSettings::sheetStrength, &HairSettings::shearDamping,
                                     &HairSettings::flowShelter, &HairSettings::flowLift})
            {
                auto changed = expected;
                changed.hairPhysics.*field = expected.hairPhysics.*field == 0.f ? .1f : 0.f;
                CHECK(ValidHairSettings(changed.hairPhysics) && !changed.SameSimulation(expected),
                      "A hair response edit did not invalidate the simulation");
            }
        }
        CHECK(!document.at(motionPath).contains("garment") && !document.at(motionPath).contains("fabric") &&
              !document.at(motionPath).contains("garmentDrive") && savedRig->secondaryMotion.garmentDrive == GarmentDrive::Groups &&
              savedRig->secondaryMotion.garment == GarmentMode::Proxy && savedRig->secondaryMotion.fabric == GarmentFabric::Satin,
              "A legacy scene switched garment pipelines or stored unnecessary fields");
        for (const auto mode : {GarmentMode::Realtime, GarmentMode::Baked})
        {
            rig.secondaryMotion.garment = mode;
            rig.secondaryMotion.garmentDrive = GarmentDrive::Replace;
            rig.secondaryMotion.fabric = mode == GarmentMode::Realtime ? GarmentFabric::Chiffon : GarmentFabric::Denim;
            EntityRegistry restored;
            CHECK(SaveMap(file, pose, &error) && LoadMap(file, restored, &error), error);
            CHECK(restored.TryGet<SkeletalMeshComponent>(restored.GetEntities().front())->secondaryMotion == rig.secondaryMotion,
                  "The cloth pipeline, drive or fabric was not restored");
            CHECK(nlohmann::json::parse(std::ifstream(file)).at(motionPath).at("garmentDrive") == "Replace",
                  "Full garment Replace did not serialize");
        }
        rig.secondaryMotion.garment = GarmentMode::Proxy;
        rig.secondaryMotion.garmentDrive = GarmentDrive::Groups;
        rig.secondaryMotion.fabric = GarmentFabric::Satin;
        for (const char* field : {"garment", "garmentDrive", "fabric"})
        {
            auto bad = document;
            bad.at(motionPath)[field] = "invalid";
            std::ofstream(file) << bad;
            CHECK(!LoadMap(file, external, &error) && error.find(std::string("secondaryMotion.") + field) != std::string::npos &&
                  external.TryGet<SkeletalMeshComponent>(external.GetEntities().front()) == savedRig,
                  "An invalid cloth mode or fabric silently replaced a live scene");
        }
        const std::pair<const char*, MotionSolver> solvers[] = {
            {"Legacy", MotionSolver::Legacy}, {"XPBD", MotionSolver::XPBD}, {"VBD", MotionSolver::VBD}
        };
        for (const auto& [name, solver] : solvers)
        {
            document.at(motionPath)["solver"] = name;
            std::ofstream(file) << document;
            EntityRegistry restored;
            CHECK(LoadMap(file, restored, &error), error);
            auto expected = rig.secondaryMotion;
            expected.solver = solver;
            const auto* loaded = restored.TryGet<SkeletalMeshComponent>(restored.GetEntities().front());
            CHECK(loaded && loaded->secondaryMotion == expected && loaded->secondaryMotion.solver == solver,
                  "A solver choice was lost or changed unrelated motion settings");
            CHECK(SaveMap(file, restored, &error), error);
            const auto saved = nlohmann::json::parse(std::ifstream(file)).at(motionPath);
            CHECK(solver == MotionSolver::Legacy ? !saved.contains("solver") : saved.at("solver") == name,
                  "The map did not store the expected secondaryMotion.solver name");
        }
        for (const auto& invalid : {nlohmann::json("PBD"), nlohmann::json(1), nlohmann::json(nullptr)})
        {
            document.at(motionPath)["solver"] = invalid;
            std::ofstream(file) << document;
            CHECK(!LoadMap(file, external, &error) && error.find("secondaryMotion.solver") != std::string::npos &&
                  external.TryGet<SkeletalMeshComponent>(external.GetEntities().front()) == savedRig,
                  "Invalid solver did not identify the field or replaced the loaded map");
        }
        rig.secondaryMotion.solver = static_cast<MotionSolver>(-1);
        CHECK(!SaveMap(file, pose, &error) && !error.empty(), "Invalid solver index was saved");
        rig.secondaryMotion.solver = MotionSolver::Legacy;
    }
    {
        const auto original = painted;
        painted.mask.front() = std::numeric_limits<float>::quiet_NaN();
        CHECK(!SaveMap(file, pose, &error), "NaN paint was saved");
        painted.mask = {1.f, 1.f, 1.f};
        CHECK(!SaveMap(file, pose, &error), "Mismatched paint channel lengths were saved");
        painted.mask.assign(6, ClothPaint::Unpainted);
        CHECK(!ValidClothPaint(painted), "A redundant empty paint channel was accepted");
        painted.Compact();
        CHECK(painted.mask.empty() && painted.VertexCount() == 6 && ValidClothPaint(painted),
              "Clearing mask lost the other painted channels");
        painted = {};
        CHECK(painted.Empty() && !SaveMap(file, pose, &error), "Empty paint was saved");
        painted = original;
    }
    for (float invalid : {-.01f, 1.01f, std::numeric_limits<float>::quiet_NaN()})
    {
        weightedHair.motionWeight.front() = invalid;
        CHECK(!SaveMap(file, pose, &error) && error.find("sectionPhysics") != std::string::npos,
              "Invalid hair motion weight was saved");
    }
    weightedHair.motionWeight.front() = 0.f;
    rig.sectionPhysics[6] = {};
    CHECK(!SaveMap(file, pose, &error) && error.find("sectionPhysics") != std::string::npos,
          "An outline also owned independent settings");
    rig.sectionPhysics.erase(6);
    rig.sectionPhysics[2].settings.enabled = true;
    CHECK(!SaveMap(file, pose, &error) && error.find("sectionPhysics") != std::string::npos,
          "Invalid section physics settings were saved");
    rig.sectionPhysics.clear();
    rig.secondaryMotion.clothSections[3].pin = .123f;
    CHECK(!SaveMap(file, pose, &error) && !error.empty(), "Overlapping cloth pins were saved");
    rig.secondaryMotion.clothSections.clear();
    rig.secondaryMotion.clothOverrides["density"] = -1.f;
    CHECK(!SaveMap(file, pose, &error) && !error.empty(), "Invalid material override was saved");
    rig.secondaryMotion.clothOverrides.clear();
    rig.secondaryMotion.hairPhysics.twist = 1.1f;
    CHECK(!SaveMap(file, pose, &error) && !error.empty(), "Invalid hair twist was saved");
    for (const auto field : {&HairSettings::cohesion, &HairSettings::shapeMemory,
                             &HairSettings::friction, &HairSettings::responseTime,
                             &HairSettings::sheetStrength, &HairSettings::shearDamping,
                             &HairSettings::flowShelter, &HairSettings::flowLift})
    {
        rig.secondaryMotion.hairPhysics = {};
        rig.secondaryMotion.hairPhysics.*field = std::numeric_limits<float>::quiet_NaN();
        CHECK(!SaveMap(file, pose, &error) && !error.empty(), "Non-finite hair response was saved");
    }
    rig.secondaryMotion.hairPhysics = {};
    rig.secondaryMotion.thigh.frequency = 0.f;
    CHECK(!SaveMap(file, pose, &error) && !error.empty(), "Invalid spring tuning was saved");
    rig.secondaryMotion = {};
    rig.bonePositionInputs["PalmOrientation"] = "Wrist";
    CHECK(!SaveMap(file, pose, &error) && !error.empty(), "A rotation and position shared a primitive input name");
    rig.bonePositionInputs.erase("PalmOrientation");
    rig.animationOnlySections.insert(MeshComponent::AllSections);
    CHECK(!SaveMap(file, pose, &error) && error.find("animationOnlySections") != std::string::npos,
          "Animation choices accepted the all-sections sentinel");
    rig.animationOnlySections.clear();
    rig.sectionMotionWeights[4] = 1.1f;
    CHECK(!SaveMap(file, pose, &error) && error.find("sectionMotionWeights") != std::string::npos,
          "Invalid section weight was saved");
    rig.sectionMotionWeights.clear();
    CHECK(SaveMap(file, pose, &error), error);
    const auto emptyRig = nlohmann::json::parse(std::ifstream(file)).at(
        nlohmann::json::json_pointer("/persistentLevel/entities/0/components/skeletalMesh"));
    CHECK(!emptyRig.contains("animationOnlySections") && !emptyRig.contains("sectionPhysics"),
          "Empty section settings modified the default map format");
    const std::string entity = R"({"version":6,"persistentLevel":{"worldSettings":{"activeCamera":null},"entities":[{"name":"Rig","visible":true,"components":{
      "transform":{"position":[0,0,0],"rotationDegrees":[0,0,0],"scale":[1,1,1]},"skeletalMesh":{"asset":"Model/Rig.gltf")";
    for (const char* field : {R"("shaderAsset":"Shaders/Cloth.hlsl")", R"("shaderParameters":{"Energy":1})",
          R"("secondaryMotion":{"asset":"../Outside.secondarymotion"})",
          R"("secondaryMotion":{"asset":"Model/Wrong.anim"})",
          R"("secondaryMotion":{"enabled":true})",
          R"("secondaryMotion":{"hair":{"mode":"Unknown"}})",
          R"("secondaryMotion":{"quality":"Ultra"})",
          R"("secondaryMotion":{"skirt":{"frequency":0}})",
          R"("secondaryMotion":{"train":{"limits":[-1,0,1]}})",
          R"("secondaryMotion":{"train":{"mode":"Replace"}})",
          R"("secondaryMotion":{"thigh":{"limits":[0,0.1,0.1]}})",
          R"("secondaryMotion":{"clothOverrides":{"warp":-1}})",
          R"("secondaryMotion":{"clothOverrides":{"bakedLimit":0.5}})",
          R"("secondaryMotion":{"clothOverrides":{"invalidName":0}})",
          R"("secondaryMotion":{"collision":{"iterations":0}})",
          R"("secondaryMotion":{"collision":{"iterations":33}})",
          R"("secondaryMotion":{"collision":{"target":4294967295}})",
          R"("secondaryMotion":{"collision":{"recovery":1.1}})",
          R"("secondaryMotion":{"collision":{"distance":-0.01}})",
          R"("secondaryMotion":{"collision":{"continuous":0}})",
          R"("secondaryMotion":{"collision":{"selfCollision":"true"}})",
          R"("secondaryMotion":{"collision":{"wrongName":1}})",
          R"("secondaryMotion":{"hairPhysics":{"solver":"XPBD"}})",
          R"("secondaryMotion":{"hairPhysics":{"gravityScale":-1}})",
          R"("secondaryMotion":{"hairPhysics":{"motionAir":4.1}})",
          R"("secondaryMotion":{"hairPhysics":{"drag":"high"}})",
          R"("secondaryMotion":{"hairPhysics":{"twist":1.1}})",
          R"("secondaryMotion":{"hairPhysics":{"selfCollision":1}})",
          R"("secondaryMotion":{"hairPhysics":{"cohesion":1.01}})",
          R"("secondaryMotion":{"hairPhysics":{"shapeMemory":-0.001}})",
          R"("secondaryMotion":{"hairPhysics":{"friction":1.01}})",
          R"("secondaryMotion":{"hairPhysics":{"responseTime":0.151}})",
          R"("secondaryMotion":{"hairPhysics":{"responseTime":"30ms"}})",
          R"("secondaryMotion":{"hairPhysics":{"sheetStrength":-0.01}})",
          R"("secondaryMotion":{"hairPhysics":{"shearDamping":1.01}})",
          R"("secondaryMotion":{"hairPhysics":{"flowShelter":-0.01}})",
          R"("secondaryMotion":{"hairPhysics":{"flowLift":1.01}})",
          R"("secondaryMotion":{"hairPhysics":{"constraintScale":-0.01}})",
          R"("secondaryMotion":{"hairPhysics":{"constraintScale":1.01}})",
          R"("secondaryMotion":{"hairPhysics":{"constraintScale":"0.5"}})",
          R"("sectionPhysics":[{"section":9,"settings":{"hairPhysics":{"solver":"Hybrid","shearDamping":"low"}}}])",
          R"("secondaryMotion":{"hairPhysics":{"unknown":1}})",
          R"("secondaryMotion":{"clothSections":[{"section":2,"pin":0.1,"free":0.05,"follow":0,"mobility":1}]})",
          R"("sectionPhysics":{})",
          R"("sectionPhysics":[{"section":1}])",
          R"("sectionPhysics":[{"section":-1,"settings":{}}])",
          R"("sectionPhysics":[{"section":2,"outline":4294967295,"settings":{}}])",
          R"("sectionPhysics":[{"section":2,"outline":2,"settings":{}}])",
          R"("sectionPhysics":[{"section":2,"settings":{}},{"section":2,"settings":{}}])",
          R"("sectionPhysics":[{"section":2,"settings":{}},{"section":1,"outline":2,"settings":{}}])",
          R"("sectionPhysics":[{"section":1,"outline":2,"settings":{}},{"section":2,"settings":{}}])",
          R"("sectionPhysics":[{"section":1,"outline":2,"settings":{}},{"section":3,"outline":2,"settings":{}}])",
          R"("sectionPhysics":[{"section":1,"settings":{"asset":"../Outside.secondarymotion"}}])",
          R"("sectionPhysics":[{"section":1,"settings":{"garment":"Unknown"}}])",
          R"("sectionPhysics":[{"section":1,"settings":{"clothOverrides":{"density":-1}}}])",
          R"("sectionMotionWeights":[{"section":1,"weight":1},{"section":1,"weight":0}])",
          R"("sectionMotionWeights":[{"section":3,"weight":-0.01}])",
          R"("sectionMotionWeights":[{"section":-1,"weight":0.25}])",
          R"("secondaryMotion":{"chest":{"weight":-1}})",
          R"("secondaryMotion":{"hair":{"enabled":1}})",
          R"("secondaryMotion":{"velocity":[0,0,0]})",
          R"("animationOnlySections":null)", R"("animationOnlySections":[-1])",
          R"("animationOnlySections":[1.5])", R"("animationOnlySections":[4294967295])",
          R"("animationOnlySections":[4294967296])", R"("animationOnlySections":["1"])",
                              R"("occlusionCapsules":[{"start":[0,0,0],"end":[0,1,0],"radius":-1}])",
                              R"("slotOverrides":[])", R"("slotOverrides":{"":{"visible":false}})",
          R"("slotOverrides":{"Silk":{"visible":1}})", R"("slotOverrides":{"Silk":{"unknown":1}})",
          R"("slotOverrides":{"Silk":{"tint":[0,2,0,1]}})", R"("slotOverrides":{"Silk":{"shaderAsset":"../bad.hlsl"}})",
          R"("slotOverrides":{"Silk":{"shaderAsset":"Shaders/Cloth.shader"}})",
          R"("slotOverrides":{"Silk":{"baseColorTexture":"../bad.png"}})",
          R"("slotOverrides":{"Silk":{"textures":{"toonRamp":1}}})",
          R"("slotOverrides":{"Silk":{"textures":{"unknown":""}}})",
          R"("slotOverrides":{"Silk":{"textures":[]}})",
          R"("boneRotationInputs":{"Bad Input":"Palm"})", R"("boneRotationInputs":{"PalmOrientation":0})",
          R"("boneRotationInputs":{"PalmOrientation":""})", R"("boneRotationInputs":["Palm"])",
          R"("bonePositionInputs":{"Bad Input":"Palm"})", R"("bonePositionInputs":{"PalmPosition":0})",
          R"("bonePositionInputs":{"PalmPosition":""})", R"("bonePositionInputs":["Palm"])",
          R"("boneRotationInputs":{"Joint":"Palm"},"bonePositionInputs":{"Joint":"Wrist"})",
          R"("boneRotations":{"Palm":[0,1]})", R"("boneRotations":["Palm"])", R"("sectionIndex":null)"})
    {
        std::ofstream(file) << entity << ',' << field << "}}}]}}";
        CHECK(!LoadMap(file, external, &error) && !error.empty() && external.GetEntities().size() == 1 &&
              external.TryGet<SkeletalMeshComponent>(external.GetEntities().front()) == savedRig, "Invalid material or pose replaced a live scene");
    }
    auto staticEntity = entity;
    staticEntity.replace(staticEntity.find("skeletalMesh"), sizeof("skeletalMesh") - 1, "staticMesh");
    std::ofstream(file) << staticEntity << R"(,"bonePositionInputs":{"Joint":"Palm"}}}}]}})";
    CHECK(!LoadMap(file, external, &error) && !error.empty(), "A static mesh accepted bone position inputs");
    std::ofstream(file) << staticEntity << R"(,"secondaryMotion":{"asset":"Model/Rig.secondarymotion"}}}}]}})";
    CHECK(!LoadMap(file, external, &error) && !error.empty(), "A static mesh accepted secondary motion");
    std::ofstream(file) << staticEntity << R"(,"sectionPhysics":[{"section":0,"settings":{}}]}}}]}})";
    CHECK(!LoadMap(file, external, &error) && error.find("sectionPhysics") != std::string::npos,
          "A static mesh accepted per-section physics");
    std::ofstream(file) << staticEntity << R"(,"animationOnlySections":[0]}}}]}})";
    CHECK(!LoadMap(file, external, &error) && error.find("animationOnlySections") != std::string::npos,
          "A static mesh accepted per-section animation choices");
    std::ofstream(file) << entity << R"(,"secondaryMotion":{"asset":"Model/Rig.secondarymotion","enabled":true}}}}]}})";
    CHECK(LoadMap(file, external, &error) && external.TryGet<SkeletalMeshComponent>(external.GetEntities().front())->secondaryMotion.hair ==
          SecondaryMotionSettings{}.hair, "Preset with omitted tuning lost defaults");
    std::ofstream(file) << entity << "}}}]}}";
    CHECK(LoadMap(file, external) && external.GetMesh(external.GetEntities().front())->sectionIndex == MeshComponent::AllSections,
          "Omitted sectionIndex did not select the whole mesh");
    CHECK(external.TryGet<SkeletalMeshComponent>(external.GetEntities().front())->secondaryMotion == SecondaryMotionSettings{},
          "A legacy scene enabled secondary motion");
    CHECK(external.TryGet<SkeletalMeshComponent>(external.GetEntities().front())->sectionPhysics.empty(),
          "A legacy scene acquired section overrides");
    CHECK(external.TryGet<SkeletalMeshComponent>(external.GetEntities().front())->animationOnlySections.empty(),
          "A legacy scene selected animation-only sections");
    return true;
}

static bool CheckExternalProject(const fs::path& directory)
{
    std::string error = "previous error";
    CHECK(!MIKU::ProjectDescriptor::Discover(directory, &error) && error.empty(), "An empty directory selected a project");
    const fs::path root = directory / "Projects" / "External Game";
    const fs::path content = root / "Game Data";
    const fs::path scene = content / "Scenes" / "Intro.map";
    fs::create_directories(scene.parent_path());
    CHECK(MIKU::SaveMap(scene, MIKU::EntityRegistry{}, &error), error);
    const fs::path descriptor = root / "External.project";
    std::ofstream(root / "Outside.map") << "{}";
    std::ofstream(descriptor) << R"({"version":1,"name":"Outside","contentDirectory":"Game Data","editorStartupMap":"../Outside.map"})";
    CHECK(!MIKU::ProjectDescriptor::Load(descriptor, &error) && !error.empty(), "Accepted a startup map outside Content");
    CHECK(!MIKU::ProjectDescriptor::FindOwner(scene, &error) && !error.empty(),
          "Explicit maps must still reject invalid project metadata");
    CHECK(MIKU::ProjectDescriptor::IsProjectFile("Example.PROJECT") &&
          !MIKU::ProjectDescriptor::IsProjectFile("Example.map"), "Project file recognition is inconsistent");
    std::ofstream(descriptor) << R"({"version":1,"name":"External Game","contentDirectory":"Game Data","editorStartupMap":"Scenes/Intro.map"})";
    const std::optional<MIKU::ProjectDescriptor> result = MIKU::ProjectDescriptor::Load(descriptor);
    CHECK(result.has_value(), "Cannot load external project descriptor");
    const MIKU::ProjectDescriptor& project = *result;
    CHECK(project.name == "External Game" && project.descriptorPath == descriptor && project.rootDirectory == root &&
          project.contentDirectory == content && project.editorStartupMap == scene && project.editorStartupMap.is_absolute(),
          "Project paths must resolve relative to the descriptor and its content directory");
    const fs::path old = root / "External.mikuproject";
    const std::optional<MIKU::ProjectDescriptor> migrated = MIKU::ProjectDescriptor::Load(old);
    CHECK(migrated && migrated->descriptorPath == descriptor, "Old project path did not resolve its renamed descriptor");
    CHECK(MIKU::SaveMap(content / "Scenes" / "Preserved.map", MIKU::EntityRegistry{}, &error), error);
    std::ofstream(old) << R"({"version":1,"name":"Legacy Game","contentDirectory":"Game Data","editorStartupMap":"Scenes/Preserved.map"})";
    const std::optional<MIKU::ProjectDescriptor> legacy = MIKU::ProjectDescriptor::Load(old);
    CHECK(legacy && legacy->name == "Legacy Game" && legacy->editorStartupMap == content / "Scenes" / "Preserved.map",
          "Opening an explicit .mikuproject should load its own startup map");
    for (const fs::path& search : {root, directory})
    {
        const std::optional<MIKU::ProjectDescriptor> found = MIKU::ProjectDescriptor::Discover(search);
        CHECK(found && found->descriptorPath == descriptor, "Cannot discover a single external project");
    }

    const std::optional<MIKU::ProjectDescriptor> owner = MIKU::ProjectDescriptor::FindOwner(scene, &error);
    CHECK(owner && owner->descriptorPath == descriptor && error.empty(), "Incorrect project owner");
    const fs::path secondRoot = directory / "Projects" / "Other";
    fs::create_directory(secondRoot);
    const fs::path other = secondRoot / "Other.project";
    std::ofstream(other) << R"({"version":2})";
    CHECK(!MIKU::ProjectDescriptor::Discover(directory, &error) && error.find("--project") != std::string::npos,
          "Ambiguous discovery must ask for an explicit project");
    CHECK(!MIKU::ProjectDescriptor::Load(other, &error) && error.find("version") != std::string::npos,
          "Unsupported project version was accepted");
    fs::remove(scene);
    CHECK(!MIKU::ProjectDescriptor::Load(descriptor, &error) && error.find("Intro.map") != std::string::npos,
          "Missing startup scene did not identify its path");
    const auto metadata = MIKU::ProjectDescriptor::ReadMetadata(descriptor, &error);
    CHECK(metadata && metadata->editorStartupMap == scene && error.empty(),
          "Cannot inspect or repair the missing startup map setting");
    const fs::path alternate = content / "Scenes" / "Preserved.map";
    const auto alternateOwner = MIKU::ProjectDescriptor::FindOwner(alternate, &error);
    CHECK(alternateOwner && alternateOwner->descriptorPath == descriptor && alternateOwner->contentDirectory == content && error.empty(),
          "Missing startup map blocked opening another map in the same project");
    CHECK(!MIKU::ProjectDescriptor::FindOwner(scene, &error) && !error.empty(),
          "An explicit request for a missing map must still fail");
    return true;
}

static bool CheckGltfImport(const fs::path& project)
{
    using namespace MIKU;
    const fs::path directory = project / "Content";
    fs::create_directory(directory);
    // Interleaved positions and UVs with tightly packed sparse overrides for vertices 1 and 2.
    const float geometry[] = {0,0,0,0,0, 0,0,0,1,0, 0,0,0,0,1};
    const std::uint8_t sparseIndices[] = {1, 2, 0, 0};
    const float overrides[] = {1,0,0, 0,1,0};
    const fs::path buffer = directory / "geometry.bin";
    {
        std::ofstream binary(buffer, std::ios::binary);
        binary.write(reinterpret_cast<const char*>(geometry), sizeof(geometry));
        binary.write(reinterpret_cast<const char*>(sparseIndices), sizeof(sparseIndices));
        binary.write(reinterpret_cast<const char*>(overrides), sizeof(overrides));
    }
    const fs::path path = directory / "triangle.gltf";
    RuntimeAssetDatabase database;
    std::string error;
    std::ofstream(path) << "{";
    CHECK(!database.ImportAsset(path, &error) && !error.empty(), "Damaged glTF asset was accepted");
    const auto writeTriangle = [&](const std::string& extras) {
        std::ofstream(path) << R"({
        "asset":{"version":"2.0"}, "scene":0, "scenes":[{"nodes":[0]}],
        "nodes":[{"translation":[2,3,4],"children":[1]},{"name":"Triangle","mesh":0}],
        "buffers":[{"uri":"geometry.bin","byteLength":88}],
        "bufferViews":[{"buffer":0,"byteLength":60,"byteStride":20},{"buffer":0,"byteOffset":60,"byteLength":2},
                       {"buffer":0,"byteOffset":64,"byteLength":24}],
        "accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3","min":[0,0,0],"max":[1,1,0],
                      "sparse":{"count":2,"indices":{"bufferView":1,"componentType":5121},"values":{"bufferView":2}}},
                     {"bufferView":0,"byteOffset":12,"componentType":5126,"count":3,"type":"VEC2"}],
        "meshes":[{"primitives":[{"attributes":{"POSITION":0,"TEXCOORD_0":1},"material":0}]}],
        "images":[{"uri":"data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR4nGNQcGj4DwADRAHgMqq/hAAAAABJRU5ErkJggg=="}],
        "textures":[{"source":0}], "materials":[{"extras":)" << extras << R"(,"alphaMode":"MASK","alphaCutoff":0.35,
            "pbrMetallicRoughness":{"baseColorFactor":[0.25,0.5,1,1],"baseColorTexture":{"index":0}}}]
    })";
    };
    writeTriangle("{}");
    const SceneAsset* loaded = database.ImportAsset(path, &error);
    CHECK(loaded && error.empty() && database.ImportAsset(path) == loaded, "Repaired glTF was not loaded and cached");
    const SceneAsset& asset = *loaded;
    CHECK(asset.sections.size() == 1 && asset.sections[0].name == "Triangle" && asset.vertices.size() == 3 &&
          asset.boundsMin == glm::vec3(2,3,4) && asset.boundsMax == glm::vec3(3,4,4),
          "glTF hierarchy or primitive import lost geometry");
    CHECK(asset.vertices.front().normal == glm::vec3(0,0,1) && asset.vertices.back().uv == glm::vec2(0,1),
          "glTF normal generation or texture coordinates are incorrect");
    for (const auto& v : asset.vertices)
    {
        CHECK(v.uv1 == v.uv && v.color == glm::vec4(1) && asset.sections.front().attributes.empty() &&
              v.tangent == glm::vec4(1,0,0,1), "Missing UVs, color, empty attribute set or generated tangent fallback");
    }
    // A mirrored node must reverse the handedness of an authored tangent.
    const auto framed = directory / "Framed.gltf";
    {
        const float attributes[][15] = {
            {0,0,0, 1,0,0,-1, 1,0,0, .1f,.2f, 0,0,1},
            {1,0,0, 1,0,0,-1, 0,1,0, .3f,.4f, 1,0,1},
            {0,1,0, 1,0,0,-1, 0,0,1, .5f,.6f, 0,1,1}
        };
        std::ofstream stream(directory / "Frame.bin", std::ios::binary);
        stream.write(reinterpret_cast<const char*>(attributes), sizeof(attributes));
        std::ofstream(framed) << R"({
            "asset":{"version":"2.0"},"scene":0,"scenes":[{"nodes":[0]}],"nodes":[{"mesh":0,"scale":[-2,1,3]}],
            "buffers":[{"uri":"Frame.bin","byteLength":180}],
            "bufferViews":[{"buffer":0,"byteLength":180,"byteStride":60}],
            "accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3","min":[0,0,0],"max":[1,1,0]},
                         {"bufferView":0,"byteOffset":12,"componentType":5126,"count":3,"type":"VEC4"},
                         {"bufferView":0,"byteOffset":28,"componentType":5126,"count":3,"type":"VEC3"},
                         {"bufferView":0,"byteOffset":40,"componentType":5126,"count":3,"type":"VEC2"},
                         {"bufferView":0,"byteOffset":48,"componentType":5126,"count":3,"type":"VEC3"}],
            "meshes":[{"primitives":[{"attributes":{"POSITION":0,"TANGENT":1,"COLOR_0":2,"TEXCOORD_1":3,
                       "TEXCOORD_2":3,"_SmoothNormal":4}}]}]})";
    }
    const auto* framedMesh = database.ImportAsset(framed, &error);
    CHECK(framedMesh && framedMesh->vertices.size() == 3, "Missing typed glTF inputs: " + error);
    const auto& v = framedMesh->vertices.front();
    const auto& attributes = framedMesh->sections.front().attributes;
    CHECK(attributes.count("SmoothNormal") && attributes.count("TEXCOORD_2"), "Missing custom vertex attributes");
    CHECK(v.tangent == glm::vec4(-1,0,0,1) && attributes.at("SmoothNormal").components == 3 &&
          attributes.at("SmoothNormal").values == std::vector<float>({1,0,1, 0,0,1, 0,1,1}) &&
          attributes.at("TEXCOORD_2").components == 2 &&
          attributes.at("TEXCOORD_2").values == std::vector<float>({.3f,.4f, .1f,.2f, .5f,.6f}) &&
          v.color.a == 1 && v.uv1 != v.uv && v.color != glm::vec4(1), "Mirrored glTF vertex lost semantic inputs");
    const Material& material = asset.slots.at(asset.sections[0].slotIndex).material;
    CHECK(material.baseColorFactor == glm::vec4(0.25f,0.5f,1,1) && material.parameters.at("BaseColorMap").embeddedImage &&
          material.renderState.alphaMode == SurfaceBlendMode::Mask && material.renderState.alphaCutoff == 0.35f, "glTF material is incomplete");
    const DecodedImage pixel(material.parameters.at("BaseColorMap").embeddedImage->data(), material.parameters.at("BaseColorMap").embeddedImage->size());
    CHECK(pixel.Data() && pixel.GetWidth() == 1 && pixel.GetHeight() == 1 && pixel.Data()[0] == 32 && pixel.Data()[1] == 64 &&
          pixel.Data()[2] == 128 && pixel.Data()[3] == 255, "Embedded glTF PNG decoded incorrectly");
    std::ofstream(project / "Fixture.project") << R"({"version":1,"name":"Slot fixture","contentDirectory":"Content","editorStartupMap":"triangle.gltf"})";
    const fs::path mat = directory / "Materials" / "Test surface.mat";
    fs::create_directory(mat.parent_path());
    writeTriangle(R"({"mikuMaterial":"Materials/Test%20surface.mat"})");
    std::ofstream(mat) << R"({"version":1,"shader":"Shaders/Toon.hlsl",
        "parameters":{"Env":"white_cube","Fog":"white_volume","Data":"zero_buffer","Mask":"white"}})";
    const auto defaults = SceneAsset::Load(path, &error);
    CHECK(defaults && !defaults->slots.empty(), "Built-in shader resources were treated as external files: " + error);
    const auto& defaultMaterial = defaults->slots[0].material;
    CHECK(defaultMaterial.asset == "Materials/Test surface.mat" && defaultMaterial.shader == "Shaders/Toon.hlsl" &&
          !defaultMaterial.parameters.count("BaseColorMap") &&
          defaultMaterial.baseColorFactor == glm::vec4(1.f) && defaultMaterial.renderState.alphaMode == SurfaceBlendMode::Opaque &&
          !defaultMaterial.renderState.doubleSided, "An external material inherited the embedded glTF surface");
    const auto& values = defaultMaterial.parameters;
    CHECK(values.at("Env").type == ShaderParameterType::TextureCube && values.at("Fog").type == ShaderParameterType::Texture3D &&
          values.at("Data").type == ShaderParameterType::ByteAddressBuffer && values.at("Mask").type == ShaderParameterType::Texture2D,
          "Imported defaults lost their resource dimensions");
    CHECK(defaultMaterial.ParametersFor("Shaders/Toon.hlsl") == values &&
          defaultMaterial.ParametersFor("Shaders/Lit.hlsl").empty(), "Material defaults crossed shader boundaries");
    std::ofstream(mat) << R"({"version":1,"shader":"Shaders/Weights.hlsl","parameters":{"Weights":"Data/Rig.BUFFER"}})";
    const auto rawBuffer = SceneAsset::Load(path, &error);
    CHECK(rawBuffer && rawBuffer->slots[0].material.parameters.at("Weights").type == ShaderParameterType::ByteAddressBuffer &&
          rawBuffer->slots[0].material.parameters.at("Weights").resourceKey == "Data/Rig.BUFFER",
          "A file-backed buffer was interpreted as a texture in the CPU importer");
    const auto sampleManifest = directory / "Asset.JSON";
    std::ofstream(sampleManifest) << R"({"materials":[],"meshes":[]})";
    CHECK(AssetFileExtensions::IsMeshAssetFile(sampleManifest), "FBX manifest was not recognized");
    std::ofstream(sampleManifest) << R"({"materials":[],"meshes":[],"attachments":false})";
    CHECK(!AssetFileExtensions::IsMeshAssetFile(sampleManifest) && !SceneAsset::Load(sampleManifest, &error),
          "A malformed manifest was offered for placement");
    const auto other = directory / "Asset.txt";
    std::ofstream(other) << R"({"materials":[],"meshes":[]})";
    CHECK(!SceneAsset::Load(other, &error) && error.find("Unsupported mesh") != std::string::npos,
          "A file of an unknown format reached the FBX manifest loader");

    const auto color = directory / "Base color.png";
    std::ofstream(color, std::ios::binary).write(reinterpret_cast<const char*>(material.parameters.at("BaseColorMap").embeddedImage->data()),
                                                static_cast<std::streamsize>(material.parameters.at("BaseColorMap").embeddedImage->size()));
    std::ofstream(mat) << R"({"version":1,"shader":"Shaders/Toon.hlsl",
        "baseColorFactor":[1,0.25,0.5,1],"alphaMode":"BLEND","alphaCutoff":0.3,"doubleSided":true,
        "renderState":{"beforeFog":true},"parameters":{"BaseColorMap":"Base color.png","ToonRamp":"Maps/Cool ramp.png","SphereMap":"Maps/Jade.png","SphereMode":1}})";
    const std::optional<SceneAsset> surface = SceneAsset::Load(path, &error);
    CHECK(surface && !surface->slots.empty(), "Cannot load authored material: " + error);
    const auto& external = surface->slots[0].material;
    CHECK(external.shader == "Shaders/Toon.hlsl" && external.parameters.at("BaseColorMap").resourceKey == "Base color.png" &&
          external.baseColorFactor == glm::vec4(1, .25f, .5f, 1) && !external.parameters.at("BaseColorMap").embeddedImage &&
          external.renderState.alphaMode == SurfaceBlendMode::Blend && external.renderState.doubleSided &&
          external.renderState.beforeFog && external.renderState.alphaCutoff == .3f &&
          external.parameters.at("ToonRamp").resourceKey == "Maps/Cool ramp.png" &&
          external.parameters.at("SphereMap").resourceKey == "Maps/Jade.png" && external.parameters.at("SphereMode").numbers[0] == 1,
          "Material lost its shader, textures, render state or named parameters");
    std::ofstream(mat) << R"({"version":1,"domain":"PostProcess","stage":"BeforeBloom","shader":"Shaders/Grade.hlsl"})";
    const auto post = Material::Load(directory, "Materials/Test surface.mat", &error);
    CHECK(post && post->domain == MaterialDomain::PostProcess && post->stage == PostProcessStage::BeforeBloom &&
          !SceneAsset::Load(path, &error), "Post-process material domain was lost or accepted on a mesh");
    for (const auto* fields : {R"("domain":"Decal")", R"("stage":"BeforeBloom")",
                               R"("domain":"PostProcess","stage":"Unknown")", R"("domain":"PostProcess","alphaMode":"BLEND")"})
    {
        std::ofstream(mat) << R"({"version":1,"shader":"Shaders/Grade.hlsl",)" << fields << "}";
        CHECK(!Material::Load(directory, "Materials/Test surface.mat", &error), "Invalid domain, stage or state accepted");
    }
    std::ofstream(mat) << R"({"version":1,"shader":""})";
    CHECK(Material::Load(directory, "Materials/Test surface.mat", &error), "Built-in Lit material was rejected");
    for (const char* invalid : {R"({"mikuMaterial":"%2e%2e/outside.mat"})", R"({"mikuMaterial":"Maps/%ZZ.mat"})",
                                R"({"mikuMaterial":"Maps/cut%00here.mat"})", R"({"mikuMaterial":"missing.mat"})",
                                R"({"mikuShader":"Surface.hlsl"})", R"({"mikuSurface":{}})", R"({"mikuRenderState":{}})"})
    {
        writeTriangle(invalid);
        CHECK(!SceneAsset::Load(path, &error) && !error.empty(), "Invalid glTF material reference was accepted");
    }
    for (const char* invalid : {R"({"version":2,"shader":""})", R"({"version":1})", R"({"version":1,"shader":"Old.shader"})",
                                 R"({"version":1,"shader":"../outside.hlsl"})", R"({"version":1,"shader":"","alphaMode":"BLENDED"})",
                                 R"({"version":1,"shader":"","parameters":{"Bad":"../outside.png"}})",
                                 R"({"version":1,"shader":"","baseColorTexture":"Base color.png"})",
                                 R"({"version":1,"shader":"","parameters":{"BaseColorMap":"../outside.png"}})",
                                 R"({"version":1,"shader":"","baseColorFactor":[1,2]})",
                                 R"({"version":1,"shader":"","renderState":{"beforeFog":true}})",
                                 R"({"version":1,"shader":"","rampTexture":"legacy.png"})"})
    {
        std::ofstream(mat) << invalid;
        CHECK(!Material::Load(directory, "Materials/Test surface.mat", &error) && !error.empty(),
              "An invalid material was accepted");
    }
    writeTriangle("{}");
    fs::resize_file(buffer, sizeof(geometry));
    CHECK(!SceneAsset::Load(path, &error) && !error.empty(), "Truncated geometry was accepted");
    const fs::path manifest = directory / "invalid.json";
    std::ofstream(manifest) << R"({"materials":[{}],"meshes":["sample.fbx"]})";
    CHECK(!SceneAsset::Load(manifest, &error) && !error.empty(), "Malformed FBX material entry was accepted");
    return true;
}

static bool CheckSphericalSkinning()
{
    using namespace MIKU;
    SceneAsset asset;
    MeshSkeleton& rig = asset.skeleton.emplace();
    rig.bones.resize(2);
    rig.bones[0].name = "Upper";
    rig.bones[1].name = "Lower";
    const SceneVertex corner{{1.f,0.f,0.f}, {1.f,0.f,0.f}, {0.f,0.f}};
    const SkinInfluences linear{{0,1,0,0}, {.5f,.5f,0.f,0.f}};
    asset.vertices = {corner, corner};
    asset.skinWeights = {linear, linear};
    asset.skinWeights[0].sphericalDeform = 0;
    asset.sphericalDeforms.push_back({{.2f,0.f,0.f}, {.3f,.1f,0.f}, {.1f,-.1f,0.f}});
    MeshSkinning skin;
    std::string error;
    CHECK(skin.Initialize(asset, &error), error);
    std::vector<BonePose> pose(2);
    pose[1].rotation = glm::angleAxis(glm::radians(90.f), glm::vec3(0.f,0.f,1.f));
    std::vector<SceneVertex> result;
    std::vector<MeshSkinning::Bounds> bounds;
    std::vector<std::uint32_t> changed;
    skin.UpdateLocalPose({}, pose, result, bounds, changed);
    const glm::vec3 direction = glm::normalize(glm::vec3(1.f,1.f,0.f));
    const glm::vec3 expected = .8f * direction + glm::vec3(.2f,.1f,0.f);
    CHECK(glm::distance(result[0].position, expected) < 1e-5f && glm::distance(result[0].normal, direction) < 1e-5f,
          "Two-joint spherical rotation or pivot correction is wrong");
    CHECK(glm::distance(result[1].position, glm::vec3(.5f,.5f,0.f)) < 1e-5f,
          "An ordinary linear-blend vertex changed deformation modes");
    skin.UpdateLocalPose(pose, {}, result, bounds, changed);
    CHECK(glm::distance(result[0].position, corner.position) < 1e-5f, "Clearing a pose did not restore SDEF geometry");
    return true;
}

static bool CheckMorphImport(const fs::path& directory, nlohmann::json rig)
{
    using namespace MIKU;
    const fs::path binary = directory / "expressions.bin", file = directory / "expressions.gltf";
    // Two sparse offsets. Each source vertex occurs twice, with a degenerate face in between.
    const std::uint8_t sparse[] = {0, 2, 0, 0};
    const float offsets[] = {1,2,3, -1,0,2};
    const std::uint8_t indices[] = {0,1,2, 2,2,2, 2,1,0, 0,0,0};
    {
        std::ofstream output(binary, std::ios::binary);
        output.write(reinterpret_cast<const char*>(sparse), sizeof(sparse));
        output.write(reinterpret_cast<const char*>(offsets), sizeof(offsets));
        output.write(reinterpret_cast<const char*>(indices), sizeof(indices));
    }
    rig["buffers"].push_back({{"uri", "expressions.bin"}, {"byteLength", 40}});
    auto& views = rig["bufferViews"];
    views.push_back({{"buffer",1}, {"byteLength",2}});
    views.push_back({{"buffer",1}, {"byteOffset",4}, {"byteLength",24}});
    views.push_back({{"buffer",1}, {"byteOffset",28}, {"byteLength",9}});
    auto& accessors = rig["accessors"];
    accessors.push_back(nlohmann::json::parse(R"({"componentType":5126,"count":3,"type":"VEC3",
        "sparse":{"count":2,"indices":{"bufferView":4,"componentType":5121},"values":{"bufferView":5}}})"));
    accessors.push_back({{"bufferView",6}, {"componentType",5121}, {"count",9}, {"type","SCALAR"}});
    accessors.push_back({{"componentType",5126}, {"count",3}, {"type","VEC3"}});
    auto& mesh = rig["meshes"][0];
    mesh["extras"]["targetNames"] = {"Smile", "Blink"};
    for (auto& primitive : mesh["primitives"])
    {
        primitive["indices"] = 5;
        primitive["targets"] = {{{"POSITION",4}}, {{"POSITION",0}}};
    }
    mesh["primitives"][1]["targets"][1]["POSITION"] = 6; // Zero placeholder
    const auto second = rig["nodes"][4];
    rig["nodes"].push_back(second);
    rig["scenes"][0]["nodes"].push_back(5);

    std::string error;
    RuntimeAssetDatabase cache;
    accessors[4]["type"] = "VEC2";
    std::ofstream(file) << rig;
    CHECK(!cache.ImportAsset(file, &error) && !error.empty(), "Accepted an invalid expression type");
    accessors[4]["type"] = "VEC3";
    std::ofstream(file) << rig;
    const SceneAsset* asset = cache.ImportAsset(file, &error);
    CHECK(asset && asset->skeleton && asset->vertices.size() == 24 && asset->morphTargets.size() == 2 &&
          cache.ImportAsset(file) == asset, "Missing named glTF expressions after mesh import and cache lookup");
    const auto& smile = asset->morphTargets[0];
    const auto& blink = asset->morphTargets[1];
    CHECK(smile.name == "Smile" && smile.deltas.size() == 16 && blink.name == "Blink" && blink.deltas.size() == 8 &&
          blink.deltas.front().vertex == 1 && blink.deltas.back().vertex == 16 &&
          blink.deltas.back().position == glm::vec3(1,0,0), "Dense deltas or zero placeholders were expanded incorrectly");
    for (std::size_t i = 0; i < smile.deltas.size(); ++i)
    {
        const std::uint32_t corners[] = {0,2,3,5};
        const MorphDelta& delta = smile.deltas[i];
        CHECK(delta.vertex == i / 4 * 6 + corners[i % 4] &&
              delta.position == (i % 4 == 0 || i % 4 == 3 ? glm::vec3(1,2,3) : glm::vec3(-1,0,2)),
              "Sparse expression lost corners, section offsets or bind space");
    }
    // Without a skin the node's linear transform applies to the offset, never its translation.
    rig["scenes"][0]["nodes"] = {4};
    rig["nodes"][4].erase("skin");
    rig["nodes"][4]["scale"] = {-2,1,3};
    std::ofstream(file) << rig;
    const auto mirrored = SceneAsset::Load(file, &error);
    CHECK(mirrored && !mirrored->morphTargets.empty() && !mirrored->morphTargets[0].deltas.empty() &&
          mirrored->morphTargets[0].deltas.front().vertex == 1 &&
          mirrored->morphTargets[0].deltas.front().position == glm::vec3(-2,2,9), "Mirrored expression is misaligned");
    std::fstream(binary, std::ios::binary | std::ios::in | std::ios::out).put(2);
    CHECK(!SceneAsset::Load(file, &error) && !error.empty(), "Duplicate sparse expression indices were accepted");
    return true;
}

static bool CheckSkinImport(const fs::path& directory)
{
    using namespace MIKU;
    const std::array<float, 9> points{0,0,0, 1,0,0, 0,1,0};
    const std::array<std::uint8_t, 12> joints{1,0,0,0, 0,0,0,0, 1,0,0,0};
    const std::array<std::uint8_t, 12> weights{255,0,0,0, 255,0,0,0, 127,128,0,0};
    const std::array<glm::mat4, 2> inverseBinds{
        glm::translate(glm::mat4(1.f), glm::vec3(-2,-4,-4)), glm::translate(glm::mat4(1.f), glm::vec3(-2,-3,0))};
    const fs::path binary = directory / "rig.bin", file = directory / "rig.gltf";
    std::ofstream buffer(binary, std::ios::binary);
    buffer.write(reinterpret_cast<const char*>(points.data()), sizeof(points));
    buffer.write(reinterpret_cast<const char*>(joints.data()), sizeof(joints));
    buffer.write(reinterpret_cast<const char*>(weights.data()), sizeof(weights));
    buffer.write(reinterpret_cast<const char*>(inverseBinds.data()), sizeof(inverseBinds));
    buffer.close();
    const std::string json = R"({
        "asset":{"version":"2.0"},"scene":0,"scenes":[{"nodes":[0,4]}],
        "nodes":[{"translation":[2,0,0],"children":[1]},{"name":"Root","translation":[0,3,0],"children":[2]},
                 {"translation":[0,0,4],"children":[3]},{"name":"Palm","translation":[0,1,0]},
                 {"mesh":0,"skin":0,"translation":[20,0,0]}],
        "skins":[{"joints":[3,1],"inverseBindMatrices":3}],
        "meshes":[{"primitives":[{"attributes":{"POSITION":0,"JOINTS_0":1,"WEIGHTS_0":2}},
                                 {"attributes":{"POSITION":0,"JOINTS_0":1,"WEIGHTS_0":2}}]}],
        "buffers":[{"uri":"rig.bin","byteLength":188}],
        "bufferViews":[{"buffer":0,"byteLength":36},{"buffer":0,"byteOffset":36,"byteLength":12},
                       {"buffer":0,"byteOffset":48,"byteLength":12},{"buffer":0,"byteOffset":60,"byteLength":128}],
        "accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3","min":[0,0,0],"max":[1,1,0]},
                     {"bufferView":1,"componentType":5121,"count":3,"type":"VEC4"},
                     {"bufferView":2,"componentType":5121,"normalized":true,"count":3,"type":"VEC4"},
                     {"bufferView":3,"componentType":5126,"count":2,"type":"MAT4"}]})";
    std::ofstream(file) << json;
    std::string glbJson = json;
    const std::string uri = R"("uri":"rig.bin",)";
    glbJson.erase(glbJson.find(uri), uri.size());
    glbJson.resize((glbJson.size()+3)/4*4, ' ');
    const fs::path glb = directory / "rig.glb";
    std::ofstream packed(glb, std::ios::binary);
    const std::array<std::uint32_t, 5> header{0x46546c67, 2, static_cast<std::uint32_t>(28 + glbJson.size() + 188),
                                             static_cast<std::uint32_t>(glbJson.size()), 0x4e4f534a};
    const std::array<std::uint32_t, 2> chunk{188, 0x004e4942};
    packed.write(reinterpret_cast<const char*>(header.data()), sizeof(header));
    packed << glbJson;
    packed.write(reinterpret_cast<const char*>(chunk.data()), sizeof(chunk));
    packed << std::ifstream(binary,std::ios::binary).rdbuf();
    packed.close();
    std::string error;
    for (const fs::path& input : {file, glb})
    {
        const std::optional<SceneAsset> asset = SceneAsset::Load(input, &error);
        CHECK(asset && asset->skeleton && asset->skeleton->bones.size() == 2, error);
        const MeshBone& root = asset->skeleton->bones[0];
        const MeshBone& palm = asset->skeleton->bones[1];
        CHECK(root.name == "Root" && root.parent == -1 && palm.name == "Palm" && palm.parent == 0 &&
              root.localBind[3] == glm::vec4(2,3,0,1) && palm.localBind[3] == glm::vec4(0,1,4,1),
              "Skin joint order or intermediate transforms were lost");
        CHECK(root.localBind * root.inverseBind == glm::mat4(1.f) &&
              root.localBind * palm.localBind * palm.inverseBind == glm::mat4(1.f), "Inverse binds were not remapped with the joints");
        CHECK(asset->sections.size() == 2 && asset->skinWeights.size() == 6 && asset->skinWeights.size() == asset->vertices.size() &&
              asset->vertices[1].position == glm::vec3(1,0,0) && asset->skinWeights[0].joints.x == 0 &&
              asset->skinWeights[1].joints.x == 1 && std::abs(asset->skinWeights[2].weights.y - 128.f/255.f) < 1e-6f &&
              asset->skinWeights[2].joints == asset->skinWeights[5].joints, "Flattened geometry and skin weights disagree");
    }
    if (!CheckMorphImport(directory, nlohmann::json::parse(json))) { return false; }
    const fs::path project = directory / "SkeletonTest";
    const fs::path content = project / "Content";
    fs::create_directories(content);
    std::ofstream(project / "Rig.project") << R"({"version":1,"name":"Rig","contentDirectory":"Content","editorStartupMap":"rig.gltf"})";
    fs::copy_file(binary, content / "rig.bin");
    const std::optional<SceneAsset> original = SceneAsset::Load(file, &error);
    CHECK(original && original->skeleton && original->skeletonAsset.empty(), "Unlinked glTF lost its embedded skeleton");
    SkeletonAsset reference = SkeletonAsset::FromMesh(*original->skeleton);
    const fs::path sidecar = content / "Shared Rig.skeleton";
    CHECK(reference.Save(sidecar, &error), error);
    MeshSkeleton reordered = *original->skeleton;
    std::swap(reordered.bones[0], reordered.bones[1]);
    reordered.bones[0].parent = 1;
    reordered.bones[0].localBind[3].x += 1e-6f;
    CHECK(reference.Matches(reordered, &error), "Equivalent reordered joints or rounding differences rejected");
    {
        auto split = reordered;
        MeshBone extra;
        extra.name = "Segment";
        extra.parent = 1;
        extra.localBind = glm::mat4(1.f);
        extra.localBind[3].x = .25f;
        split.bones[0].localBind[3].x -= .25f;
        split.bones[0].parent = int(split.bones.size());
        split.bones.push_back(extra);
        CHECK(reference.Matches(split, &error), "Pose-preserving segment subdivision rejected");
        split.bones.back().localBind[3].x += .01f;
        CHECK(!reference.Matches(split, &error), "Translated split changed the original joint");
        split.bones.back().localBind[3].x -= .01f;
        split.bones.back().parent = split.bones[0].parent;
        CHECK(!reference.Matches(split, &error), "Cycle in extra joints accepted");
    }
    reordered.bones[0].parent = -1;
    CHECK(!reference.Matches(reordered, &error) && error.find("Palm") != std::string::npos, "Wrong parent accepted");
    reordered.bones[0].parent = 1;
    reordered.bones[0].localBind[3].y += .1f;
    CHECK(!reference.Matches(reordered, &error) && error.find("reference pose") != std::string::npos, "Wrong bind pose accepted");
    reordered.bones[0].name = "Other";
    CHECK(!reference.Matches(reordered, &error) && error.find("Missing skeleton bone: Palm") != std::string::npos, "Missing joint accepted");
    std::string linked = json;
    linked.insert(linked.find("\"joints\""), R"("extras":{"mikuSkeleton":"Shared%20Rig.skeleton"},)");
    std::ofstream(content / "rig.gltf") << linked;
    const std::optional<SceneAsset> result = SceneAsset::Load(content / "rig.gltf", &error);
    CHECK(result && result->skeletonAsset == "Shared Rig.skeleton" && result->sharedSkeleton, "Lost shared skeleton reference");
    reference.bones["Palm"].localBind[3].y += .1f;
    CHECK(reference.Save(sidecar, &error) && !SceneAsset::Load(content / "rig.gltf", &error) &&
          error.find("reference pose") != std::string::npos, "Model import accepted a mismatched linked rig");
    std::fstream damaged(binary, std::ios::in | std::ios::out | std::ios::binary);
    damaged.seekp(36);
    damaged.put(9);
    damaged.close();
    CHECK(!SceneAsset::Load(file, &error) && !error.empty(), "An out-of-range joint was accepted");
    return true;
}

static fs::path FindEngineRoot(const fs::path& executable)
{
    for (fs::path directory = fs::absolute(executable).parent_path(); !directory.empty(); directory = directory.parent_path())
    {
        if (fs::is_regular_file(directory / "premake5.lua") && fs::is_directory(directory / "Source/MikuEngine"))
        { return directory; }
        if (directory == directory.root_path()) { break; }
    }
    return fs::current_path();
}

static fs::path ResolveScene(int argc, char** argv, const fs::path& engineRoot)
{
    using namespace MIKU;
    std::string error;
    const fs::path input = argc == 2 ? fs::absolute(argv[1]).lexically_normal() : fs::current_path();
    std::optional<ProjectDescriptor> project;
    fs::path scene;
    if (fs::is_directory(input))
    {
        project = ProjectDescriptor::Discover(input, &error);
        if (!project && error.empty() && argc == 1 && input != engineRoot)
        { project = ProjectDescriptor::Discover(engineRoot, &error); }
        if (!project) { return {}; }
        scene = project->editorStartupMap;
    }
    else if (MIKU::ProjectDescriptor::IsProjectFile(input))
    {
        project = ProjectDescriptor::Load(input);
        if (!project) { return {}; }
        scene = project->editorStartupMap;
    }
    else { scene = input; }
    if (!MIKU::AssetFileExtensions::IsMap(scene.extension().u8string())) { return scene; }
    if (!project) { project = ProjectDescriptor::FindOwner(scene, &error); }
    if (!project) { return {}; }
    EntityRegistry registry;
    if (!LoadMap(scene, registry)) { return {}; }
    for (const SceneEntity entity : registry.GetEntities())
    {
        const MeshComponent* mesh = registry.GetMesh(entity);
        if (mesh && !mesh->asset.empty()) { return project->contentDirectory / fs::u8path(mesh->asset); }
    }
    return {};
}

static bool RunTests(int argc, char** argv)
{
    CHECK(argc <= 2, "Usage: SceneAssetTests [scene, asset, project directory or .project]");
    const fs::path engineRoot = FindEngineRoot(argv[0]);
    const fs::path manifest = ResolveScene(argc, argv, engineRoot);
    CHECK(!manifest.empty(), "Cannot resolve a model to test");
    std::cout << "Scene under test: " << manifest.u8string() << std::endl;
    fs::path scratch;
    {
        const TemporaryProjectDirectory temporary(engineRoot / "Build" / "Evidence");
        scratch = temporary.path;
        CHECK(!scratch.empty(), "Cannot reserve test directory");
        std::cout << "Test fixtures: " << scratch.u8string() << std::endl;
        if (!CheckGltfImport(temporary.CreateDirectory("gltf")) || !CheckSphericalSkinning() || !CheckSkinImport(temporary.CreateDirectory("skin")) ||
            !CheckAnimationClip(temporary.CreateDirectory("animation")) ||
            !CheckExternalProject(temporary.CreateDirectory("project")) ||
            !CheckShaderParameters(temporary.CreateDirectory("parameters")) ||
            !CheckPersistentLevel(temporary.CreateDirectory("level")) ||
            !CheckLevelStreaming(temporary.CreateDirectory("streaming")) ||
            !CheckAudio(temporary.CreateDirectory("audio")) ||
            !CheckMapFile(temporary.CreateDirectory("world"))) { return false; }
    }
    CHECK(!fs::exists(scratch), "Test fixture cleanup failed");
    if (!CheckParticleEmitter()) { return false; }
    if (!CheckPrimitiveRegistration() || !CheckWorldWithoutGraphicsDevice() || !CheckAttachmentRules() ||
        !CheckEntityRegistry() || !CheckWhiteTextureFallback() || !CheckRenderSettings()) { return false; }
    const std::optional<MIKU::SceneAsset> result = MIKU::SceneAsset::Load(manifest);
    CHECK(result.has_value(), "Model load failed");
    const MIKU::SceneAsset& asset = *result;
    size_t triangles = 0;
    CHECK(!asset.sections.empty() && !asset.vertices.empty(), "Asset contains no geometry");
    glm::vec3 measuredMin = asset.vertices.front().position, measuredMax = measuredMin;
    for (const MIKU::SceneMeshSection& section : asset.sections)
    {
        CHECK(std::size_t(section.firstVertex) + section.vertexCount <= asset.vertices.size(), "Section range out of bounds");
        CHECK(section.vertexCount > 0 && section.vertexCount % 3 == 0 && section.slotIndex < asset.slots.size(), "Invalid section");
        const auto& slot = asset.slots[section.slotIndex];
        size_t nondegenerate = 0;
        for (size_t i = section.firstVertex; i < section.firstVertex + section.vertexCount; i += 3)
        {
            const glm::vec3& a = asset.vertices[i].position;
            const glm::vec3& b = asset.vertices[i + 1].position;
            const glm::vec3& c = asset.vertices[i + 2].position;
            const glm::vec3 cross = glm::cross(b - a, c - a);
            if (glm::dot(cross, cross) > 0.0f)
            {
                ++nondegenerate;
            }
        }
        CHECK(nondegenerate > 0, "Section contains only degenerate triangles");
        if (slot.outlineOnly)
        {
            continue;
        }
        triangles += section.vertexCount / 3;
        const auto& material = slot.material;
        for (const auto& [name, value] : material.parameters)
        {
            if (!MIKU::IsShaderTextureParameter(value.type) || value.embeddedImage || MIKU::BuiltinShaderResourceType(value.resourceKey)) { continue; }
            CHECK(std::filesystem::exists(asset.contentRoot / std::filesystem::u8path(value.resourceKey)), "Material texture missing: " + name);
        }
        CHECK(glm::all(glm::isfinite(material.baseColorFactor)), "Non-finite material base color");
    }
    for (const MIKU::SceneVertex& vertex : asset.vertices)
    {
        CHECK(glm::all(glm::isfinite(vertex.position)) && glm::all(glm::isfinite(vertex.normal)), "Non-finite vertex");
        CHECK(glm::all(glm::isfinite(vertex.uv)) && glm::all(glm::isfinite(vertex.uv1)) &&
              glm::all(glm::isfinite(vertex.color)) &&
              glm::all(glm::isfinite(vertex.tangent)) && std::abs(vertex.tangent.w) == 1, "Invalid vertex frame");
        measuredMin = glm::min(measuredMin, vertex.position);
        measuredMax = glm::max(measuredMax, vertex.position);
    }
    CHECK(triangles > 0 && measuredMin == asset.boundsMin && measuredMax == asset.boundsMax,
          "Missing drawable geometry or bounds do not enclose the imported vertices");
    std::cout << "Scene asset tests passed: " << triangles << " base-pass triangles\n";
    return true;
}

int main(int argc, char** argv)
{
    MIKU::Log::Init();
    return RunTests(argc, argv) ? 0 : 1;
}
