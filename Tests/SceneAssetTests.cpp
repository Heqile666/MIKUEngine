#include "Engine/AssetManagement/ImageDecoder.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/AssetManagement/SceneAsset.h"
#include "Engine/AssetManagement/ShaderAsset.h"
#include "Engine/AssetManagement/RuntimeAssetDatabase.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Engine/Scene/EntityRegistry.h"
#include "Engine/Scene/MeshSkinning.h"
#include "Engine/Scene/SceneWorldFile.h"
#include "Engine/Scene/World.h"
#include "Foundation/Mathematics/MathUtility.h"
#include "mikupch.h"
#include "Engine/AssetManagement/SkeletonAsset.h"
#include <fstream>
#include <random>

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
    RenderScene& scene = world.UpdateScene();
    const RenderDirectionalLight& light = scene.GetDirectionalLight();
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
          glm::length(glm::normalize(world.UpdateScene().GetDirectionalLight().direction) + desired) < .0001f &&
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
    CHECK(world.UpdateScene().GetDirectionalLight().intensity == 0.0f, "CPU world retained a deleted light");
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
    const glm::vec3 point(transform.LocalToWorld() * glm::vec4(1, 0, 0, 1));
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

namespace fs = std::filesystem;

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
    const fs::path file = directory / "Test.shader";
    std::ofstream(file) << R"({"version":3,"source":"../shared/Surface.hlsl","parameters":[
        {"name":"Progress","type":"float","default":0.5,"range":[0,1]},
        {"name":"UvScale","type":"float2","default":[1,2]},
        {"name":"Light","type":"float3","color":true},
        {"name":"Tint","type":"float4","default":[1,0,0.5,1]},
        {"name":"Mask","type":"Texture2D"}]})";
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
          parameters[3].defaultValue.numbers[2] == .5f && parameters[4].defaultValue.texture == ShaderDefaultWhiteTexture,
          "Shader descriptor lost its defaults or editor hints");
    const char* invalid[] = {
        R"([{"name":"A","type":"float"},{"name":"A","type":"float4"}])",
        R"([{"name":"a/b","type":"float"}])", R"([{"name":"A","type":"float2","default":[1,2,3]}])",
        R"([{"name":"A","type":"Texture2D","default":0}])", R"([{"name":"A","type":"float","range":[5,1]}])"
    };
    for (const char* declarations : invalid)
    {
        std::ofstream(file) << R"({"version":3,"source":"Surface.hlsl","parameters":)" << declarations << "}";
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
          mask->defaultValue.type == ShaderParameterType::Texture2D && mask->defaultValue.texture == ShaderDefaultWhiteTexture &&
          edge->color && edge->defaultValue.type == ShaderParameterType::Float3 && edge->defaultValue.numbers[1] == .25f,
          "Standalone HLSL lost authoring metadata or the unused public parameter");
    std::ofstream(standalone) << "float Progress;\nfloat3 Progress;\n"
                                 "float4 PSMain(VertexOutput input) : SV_Target { return 1; }\n";
    CHECK(!ShaderAsset::Load(standalone, &error) && !error.empty(), "Duplicate standalone HLSL parameters were accepted");
    return true;
}

static bool CheckSceneWorldFile(const fs::path& directory)
{
    using namespace MIKU;
    const fs::path file = directory / "scene.scene";
    EntityRegistry source;
    const SceneEntity discarded = source.CreateEntity();
    const SceneEntity model = source.CreateEntity("Edited mesh");
    source.DestroyEntity(discarded);
    const SceneEntity camera = source.CreateEntity("Camera and light");
    source.Add<StaticMeshComponent>(model).sectionIndex = 2;
    source.TryGet<StaticMeshComponent>(model)->materialTint = {0.2f, 0.4f, 0.8f, 1};
    MeshComponent& authored = *source.GetMesh(model);
    authored.shaderParameters["Progress"] = {ShaderParameterType::Float, {0.35f}, {}};
    authored.materialOverrides["Coat"].shaderParameters["Mask"] = {ShaderParameterType::Texture2D, {}, "Textures/Spots.png"};
    authored.materialOverrides["Coat"].shaderParameters["Glow"] = {ShaderParameterType::Float3, {0.25f, 1.5f, -0.5f}, {}};
    authored.materialOverrides["Coat"].textures[MeshTextureChannel::BaseColor] = "Textures/衣料.png";
    authored.materialOverrides["Coat"].textures[MeshTextureChannel::ToonRamp] = "";
    source.Add<FolderComponent>(camera);
    CHECK(source.SetParent(model, camera), "Cannot attach a child to a later entity");
    source.Add<PointLightComponent>(camera).range = 14;
    source.Add<SpotLightComponent>(model).angleDegrees = 24;
    source.TryGet<VisibilityComponent>(model)->visible = false;
    *source.TryGet<TransformComponent>(model) = {{1, 2, 3}, {-12, 34, 56}, {2, 3, -1}};
    source.Add<CameraComponent>(camera) = {61, 0.2f, 200};
    source.Add<DirectionalLightComponent>(camera) = {{-1, 2, 3}, {1, 0.5f, 0.25f}, 2.0f};
    source.SetActiveCamera(camera);
    EntityRegistry loaded;
    CHECK(SaveSceneWorld(file, source) && LoadSceneWorld(file, loaded, 3), "Scene round-trip failed");
    const std::vector<SceneEntity>& entities = loaded.GetEntities();
    const MeshComponent* restored = loaded.GetMesh(entities.front());
    CHECK(restored && restored->shaderParameters == authored.shaderParameters &&
          restored->materialOverrides.count("Coat") &&
          restored->materialOverrides.at("Coat").shaderParameters == authored.materialOverrides.at("Coat").shaderParameters &&
          restored->materialOverrides.at("Coat").textures == authored.materialOverrides.at("Coat").textures,
          "Mesh and slot shader parameters or texture overrides did not survive scene reload");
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
          loaded.TryGet<StaticMeshComponent>(entities[0])->materialTint == glm::vec4(0.2f, 0.4f, 0.8f, 1),
          "Hierarchy, light parameters or instance material tint changed after reopening");
    const CameraComponent& lens = *loaded.TryGet<CameraComponent>(entities[1]);
    const DirectionalLightComponent& light = *loaded.TryGet<DirectionalLightComponent>(entities[1]);
    CHECK(lens.verticalFovDegrees == 61.0f && lens.nearClip == 0.2f && lens.farClip == 200.0f &&
          light.direction == glm::vec3(-1, 2, 3) && light.color == glm::vec3(1, 0.5f, 0.25f) &&
          light.intensity == 2.0f && !loaded.TryGet<StaticMeshComponent>(entities[1]), "Camera or light edit was lost");

    source.SetActiveCamera(NullSceneEntity);
    source.TryGet<NameComponent>(model)->name = "Second revision";
    CHECK(SaveSceneWorld(file, source) && LoadSceneWorld(file, loaded, 3), "Cannot read the second revision");
    CHECK(loaded.GetActiveCamera() == NullSceneEntity &&
          loaded.TryGet<NameComponent>(loaded.GetEntities().front())->name == "Second revision", "Scene replacement was not saved");
    source.TryGet<CameraComponent>(camera)->nearClip = -1.0f;
    std::string error;
    CHECK(!SaveSceneWorld(file, source, {}, &error) && !error.empty(), "Invalid edits were accepted");
    EntityRegistry preserved;
    CHECK(LoadSceneWorld(file, preserved, 3) && preserved.GetEntities().size() == 2 &&
          preserved.TryGet<NameComponent>(preserved.GetEntities().front())->name == "Second revision",
          "Invalid edits damaged the previous save");
    CHECK(!LoadSceneWorld(file, loaded, 2, &error) && !error.empty() && loaded.GetEntities().size() == 2,
          "Invalid section reference was accepted");

    for (const char* invalid : {R"({"version":3,"entities":[],"activeCamera":null})",
                                R"({"version":1,"entities":[],"activeCamera":0})", "{ damaged"})
    {
        std::ofstream(file) << invalid;
        CHECK(!LoadSceneWorld(file, loaded, 3, &error) && !error.empty() && loaded.GetEntities().size() == 2, "Broken scene replaced the current world");
    }
    const fs::path existing = directory / "existing-directory";
    fs::create_directory(existing);
    CHECK(!SaveSceneWorld(existing, loaded, {}, &error) && !error.empty() && fs::is_directory(existing), "Failed replacement changed the destination");
    for (const fs::directory_entry& entry : fs::directory_iterator(directory))
    { CHECK(entry.path().extension() != ".tmp", "Failed scene replacement left a temporary file"); }

    std::ofstream(file) << R"({"version":1,"activeCamera":null,"entities":[{"name":"Legacy","visible":true,
        "transform":{"position":[0,0,0],"rotationDegrees":[0,0,0],"scale":[1,1,1]},"meshRenderer":{"sectionIndex":0}}]})";
    EntityRegistry legacy;
    CHECK(LoadSceneWorld(file, legacy, 1), "Cannot load legacy scene");
    StaticMeshComponent& mesh = *legacy.TryGet<StaticMeshComponent>(legacy.GetEntities().front());
    CHECK(mesh.asset.empty() && mesh.sectionIndex == 0, "Legacy mesh failed to bind the startup section");
    mesh.sectionIndex = 15;
    EntityRegistry unbound;
    CHECK(SaveSceneWorld(file, legacy) && LoadSceneWorld(file, unbound), "Cannot round-trip mesh reference");
    const StaticMeshComponent* reference = unbound.TryGet<StaticMeshComponent>(unbound.GetEntities().front());
    CHECK(reference->asset.empty() && reference->sectionIndex == 15, "Reading the world required a preloaded startup mesh");
    EntityRegistry portable;
    CHECK(SaveSceneWorld(file, legacy, "Characters/Startup.glb") && LoadSceneWorld(file, portable, 0), "Cannot round-trip mesh reference");
    reference = portable.TryGet<StaticMeshComponent>(portable.GetEntities().front());
    CHECK(mesh.asset.empty() && reference->asset == "Characters/Startup.glb" && reference->sectionIndex == 15,
          "Saving a standalone world did not expand its startup asset or mutated the live component");
    mesh = {StaticMeshComponent::AllSections, "Props/Second.gltf"};
    EntityRegistry external;
    CHECK(SaveSceneWorld(file, legacy) && LoadSceneWorld(file, external, 0), "Cannot round-trip mesh reference");
    StaticMeshComponent* imported = external.TryGet<StaticMeshComponent>(external.GetEntities().front());
    CHECK(imported->asset == mesh.asset && imported->sectionIndex == StaticMeshComponent::AllSections,
          "A full external mesh did not round-trip before asset registration");
    mesh.sectionIndex = 7;
    CHECK(SaveSceneWorld(file, legacy) && LoadSceneWorld(file, external, 1), "Cannot round-trip external section");
    imported = external.TryGet<StaticMeshComponent>(external.GetEntities().front());
    CHECK(imported->asset == mesh.asset && imported->sectionIndex == 7, "External section used the startup mesh range");
    for (const char* unsafe : {"../outside.glb", "Models/../outside.glb", "/outside.glb", "C:/outside.glb",
                               "Models\\outside.glb", "Models/.. /outside.glb"})
    {
        mesh.asset = unsafe;
        CHECK(!SaveSceneWorld(file, legacy, {}, &error) && !error.empty(), "A non-project-relative mesh key was saved");
    }
    std::ofstream(file) << R"({"version":2,"activeCamera":null,"entities":[{"name":"Invalid","visible":true,
        "transform":{"position":[0,0,0],"rotationDegrees":[0,0,0],"scale":[1,1,1]},
        "meshRenderer":{"asset":"../outside.gltf","sectionIndex":"all"}}]})";
    CHECK(!LoadSceneWorld(file, external, 0, &error) && !error.empty() && external.TryGet<StaticMeshComponent>(external.GetEntities().front())->asset == "Props/Second.gltf",
          "An escaping asset key replaced the loaded world");
    EntityRegistry pose;
    const SceneEntity actor = pose.CreateEntity("Rig");
    SkeletalMeshComponent& rig = pose.Add<SkeletalMeshComponent>(actor);
    rig.asset = "Model/Rig.gltf";
    rig.boneRotations["Palm"] = {10, 20, -30};
    rig.materialOverrides["Silk"] = {"Shaders/Cloth.shader", {0.25f, 0.5f, 1.f, 1.f}, false};
    rig.materialOverrides["Silk"].textures[MeshTextureChannel::SphereMap] = "Textures/Silk.png";
    rig.materialOverrides["Inherited"] = {};
    CHECK(SaveSceneWorld(file, pose, {}, &error) && LoadSceneWorld(file, external, 0, &error), error);
    const SkeletalMeshComponent* savedRig = external.TryGet<SkeletalMeshComponent>(external.GetEntities().front());
    CHECK(savedRig && savedRig->boneRotations == rig.boneRotations && savedRig->materialOverrides.size() == 1 &&
          savedRig->materialOverrides.at("Silk").shaderAsset == "Shaders/Cloth.shader" &&
          savedRig->materialOverrides.at("Silk").tint == rig.materialOverrides.at("Silk").tint &&
          !savedRig->materialOverrides.at("Silk").visible &&
          savedRig->materialOverrides.at("Silk").textures == rig.materialOverrides.at("Silk").textures,
          "Skeletal mesh pose or named material slot did not round-trip");
    const std::string entity = R"({"version":2,"activeCamera":null,"entities":[{"name":"Rig","visible":true,
      "transform":{"position":[0,0,0],"rotationDegrees":[0,0,0],"scale":[1,1,1]},"skeletalMesh":{"asset":"Model/Rig.gltf")";
    for (const char* field : {R"("materialOverrides":[])", R"("materialOverrides":{"":{"visible":false}})",
          R"("materialOverrides":{"Silk":{"visible":1}})", R"("materialOverrides":{"Silk":{"unknown":1}})",
          R"("materialOverrides":{"Silk":{"tint":[0,2,0,1]}})", R"("materialOverrides":{"Silk":{"shaderAsset":"../bad.shader"}})",
          R"("materialOverrides":{"Silk":{"textures":{"baseColor":"../bad.png"}}})",
          R"("materialOverrides":{"Silk":{"textures":{"toonRamp":1}}})",
          R"("materialOverrides":{"Silk":{"textures":{"unknown":""}}})",
          R"("materialOverrides":{"Silk":{"textures":[]}})",
          R"("boneRotations":{"Palm":[0,1]})", R"("boneRotations":["Palm"])", R"("sectionIndex":null)"})
    {
        std::ofstream(file) << entity << ',' << field << "}}]}";
        CHECK(!LoadSceneWorld(file, external, 0, &error) && !error.empty() && external.GetEntities().size() == 1 &&
              external.TryGet<SkeletalMeshComponent>(external.GetEntities().front()) == savedRig, "Invalid material or pose replaced a live scene");
    }
    std::ofstream(file) << entity << "}}]}";
    CHECK(LoadSceneWorld(file, external, 0) && external.GetMesh(external.GetEntities().front())->sectionIndex == MeshComponent::AllSections,
          "Omitted sectionIndex did not select the whole mesh");
    return true;
}

static bool CheckExternalProject(const fs::path& directory)
{
    std::string error = "previous error";
    CHECK(!MIKU::ProjectDescriptor::Discover(directory, &error) && error.empty(), "An empty directory selected a project");
    const fs::path root = directory / "Projects" / "External Game";
    const fs::path content = root / "Game Data";
    const fs::path scene = content / "Scenes" / "Intro.json";
    fs::create_directories(scene.parent_path());
    std::ofstream(scene) << "{}";
    const fs::path descriptor = root / "External.project";
    std::ofstream(descriptor) << R"({"version":1,"name":"External Game","contentDirectory":"Game Data","startupScene":"Scenes/Intro.json"})";
    const std::optional<MIKU::ProjectDescriptor> result = MIKU::ProjectDescriptor::Load(descriptor);
    CHECK(result.has_value(), "Cannot load external project descriptor");
    const MIKU::ProjectDescriptor& project = *result;
    CHECK(project.name == "External Game" && project.descriptorPath == descriptor && project.rootDirectory == root &&
          project.contentDirectory == content && project.startupScene == scene && project.startupScene.is_absolute(),
          "Project paths must resolve relative to the descriptor and its content directory");
    const fs::path old = root / "External.mikuproject";
    const std::optional<MIKU::ProjectDescriptor> migrated = MIKU::ProjectDescriptor::Load(old);
    CHECK(migrated && migrated->descriptorPath == descriptor, "Old project path did not resolve its renamed descriptor");
    std::ofstream(content / "Scenes" / "Preserved.scene") << "{}";
    std::ofstream(old) << R"({"version":1,"name":"Legacy Game","contentDirectory":"Game Data","startupScene":"Scenes/Preserved.mikuscene"})";
    const std::optional<MIKU::ProjectDescriptor> legacy = MIKU::ProjectDescriptor::Load(old);
    CHECK(legacy && legacy->name == "Legacy Game" && legacy->startupScene.extension() == ".scene",
          "Explicit legacy project should retain its own data and find the renamed startup scene");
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
    CHECK(!MIKU::ProjectDescriptor::Load(descriptor, &error) && error.find("Intro.json") != std::string::npos,
          "Missing startup scene did not identify its path");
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
    const MIKU::SceneMaterial& material = asset.materials.at(asset.sections[0].material);
    CHECK(material.baseColorFactor == glm::vec4(0.25f,0.5f,1,1) && material.embeddedBaseColor &&
          material.alphaMode == MaterialAlphaMode::Mask && material.alphaCutoff == 0.35f, "glTF material is incomplete");
    const DecodedImage pixel(material.embeddedBaseColor->data(), material.embeddedBaseColor->size());
    CHECK(pixel.Data() && pixel.GetWidth() == 1 && pixel.GetHeight() == 1 && pixel.Data()[0] == 32 && pixel.Data()[1] == 64 &&
          pixel.Data()[2] == 128 && pixel.Data()[3] == 255, "Embedded glTF PNG decoded incorrectly");
    std::ofstream(project / "Fixture.project") << R"({"version":1,"name":"Slot fixture","contentDirectory":"Content","startupScene":"triangle.gltf"})";
    writeTriangle(R"({"mikuShader":"Shaders/Toon.shader","mikuSurface":{"rampTexture":"Maps/Cool%20ramp.png","sphereTexture":"Maps/Jade.png","sphereMode":"multiply"}})");
    const std::optional<SceneAsset> surface = SceneAsset::Load(path, &error);
    CHECK(surface && surface->materials[0].defaultShader == "Shaders/Toon.shader" &&
          surface->materials[0].rampTexture == directory / "Maps/Cool ramp.png" &&
          surface->materials[0].sphereTexture == directory / "Maps/Jade.png" && surface->materials[0].sphereMode == SphereMapMode::Multiply,
          "glTF did not resolve the program and slot-owned texture URIs independently");
    for (const char* invalid : {R"({"rampTexture":"%2e%2e/outside.png"})", R"({"sphereTexture":"map.png"})",
                                R"({"sphereTexture":"map.png","sphereMode":"unknown"})", R"({"rampTexture":"data:text/plain,invalid"})",
                                R"({"rampTexture":"Maps/%ZZ.png"})", R"({"rampTexture":"Maps/cut%00here.png"})"})
    {
        writeTriangle(std::string(R"({"mikuSurface":)") + invalid + "}");
        CHECK(!SceneAsset::Load(path, &error) && !error.empty(), "Invalid model slot input was accepted");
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
    const fs::path project = directory / "SkeletonTest";
    const fs::path content = project / "Content";
    fs::create_directories(content);
    std::ofstream(project / "Rig.project") << R"({"version":1,"name":"Rig","contentDirectory":"Content","startupScene":"rig.gltf"})";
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
        scene = project->startupScene;
    }
    else if (MIKU::AssetFileExtensions::IsProject(input.extension().u8string()))
    {
        project = ProjectDescriptor::Load(input);
        if (!project) { return {}; }
        scene = project->startupScene;
    }
    else { scene = input; }
    if (!MIKU::AssetFileExtensions::IsScene(scene.extension().u8string())) { return scene; }
    if (!project) { project = ProjectDescriptor::FindOwner(scene, &error); }
    if (!project) { return {}; }
    EntityRegistry registry;
    if (!LoadSceneWorld(scene, registry)) { return {}; }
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
            !CheckSceneWorldFile(temporary.CreateDirectory("world"))) { return false; }
    }
    CHECK(!fs::exists(scratch), "Test fixture cleanup failed");
    if (!CheckWorldWithoutGraphicsDevice() || !CheckEntityRegistry() || !CheckWhiteTextureFallback()) { return false; }
    const std::optional<MIKU::SceneAsset> result = MIKU::SceneAsset::Load(manifest);
    CHECK(result.has_value(), "Model load failed");
    const MIKU::SceneAsset& asset = *result;
    size_t triangles = 0;
    CHECK(!asset.sections.empty() && !asset.vertices.empty(), "Asset contains no geometry");
    glm::vec3 measuredMin = asset.vertices.front().position, measuredMax = measuredMin;
    for (const MIKU::SceneMeshSection& section : asset.sections)
    {
        CHECK(std::size_t(section.firstVertex) + section.vertexCount <= asset.vertices.size(), "Section range out of bounds");
        CHECK(section.vertexCount > 0 && section.vertexCount % 3 == 0 && section.material < asset.materials.size(), "Invalid section");
        const MIKU::SceneMaterial& material = asset.materials[section.material];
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
        if (material.outlineOnly)
        {
            continue;
        }
        triangles += section.vertexCount / 3;
        if (!material.baseColor.empty())
        {
            CHECK(std::filesystem::exists(material.baseColor), "Material texture missing");
        }
        CHECK(glm::all(glm::isfinite(material.baseColorFactor)), "Non-finite material base color");
    }
    for (const MIKU::SceneVertex& vertex : asset.vertices)
    {
        CHECK(glm::all(glm::isfinite(vertex.position)) && glm::all(glm::isfinite(vertex.normal)), "Non-finite vertex");
        CHECK(glm::all(glm::isfinite(vertex.uv)), "Non-finite UV");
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
