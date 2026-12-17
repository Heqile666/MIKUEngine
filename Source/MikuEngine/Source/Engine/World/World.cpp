#include "mikupch.h"
#include "World.h"
#include <cmath>
#include "Engine/Animation/SkeletalMeshPose.h"
#include "Engine/Materials/MaterialBindings.h"
#include "Rendering/Renderer/View/SceneView.h"

namespace MIKU
{
    World::World(const std::string& name, std::filesystem::path cacheDirectory)
        : name(name), animationCacheDirectory(std::move(cacheDirectory)) { BindActors(); }

    World::World(const std::string& name, RenderResources& resources, std::filesystem::path cacheDirectory)
        : name(name), animationCacheDirectory(std::move(cacheDirectory)), assetManager(resources) { BindActors(); }

    World::~World() = default;

    void World::BindActors()
    {
        actorContext = std::make_shared<ActorContext>(ActorContext{&registry});
        registry.Bind(actorContext);
    }

    void World::Tick(float deltaSeconds)
    {
        if (std::isfinite(deltaSeconds) && deltaSeconds > 0.f) { worldTimeSeconds += deltaSeconds; }
        AdvanceAnimations(deltaSeconds);
    }

    void World::NewMap()
    {
        ReplacePersistentLevel(EntityRegistry{});
        mapPath.clear();
    }

    bool World::ReplacePersistentLevel(EntityRegistry replacement, std::string* error)
    {
        if (!ValidateLevelAssets(replacement, error)) { return false; }
        worldTimeSeconds = 0.0;
        players.clear();
        poses.clear();
        scene.Reset();
        primitives.clear();
        sceneNodes.clear();
        postProcessVolumes.clear();
        lastEnvironment = {};
        renderResourcesDirty = true;
        registry = std::move(replacement);
        BindActors();
        return true;
    }

    bool World::LoadModel(const std::string& key, const SceneAsset& asset, std::string* error, AssetLoadProgress* progress)
    {
        if (assetManager.FindMeshAsset(key)) { return Log::Error("Model is already registered: " + key, error); }
        if (!assetManager.RegisterMeshAsset(key, asset, error, nullptr, nullptr, progress)) { return false; }
        const Actor model = SpawnActor(asset.name.empty() ? name : asset.name);
        const Actor light = model.IsValid() ? SpawnActor("Directional Light") : Actor{};
        if (!light.IsValid())
        {
            if (model.IsValid()) { DestroyActor(model); }
            DiscardUnusedMeshAsset(key);
            return Log::Error("Cannot create model scene for " + key, error);
        }
        auto& registry = GetEntityRegistry();
        registry.SetMeshType(model.GetId(), !assetManager.FindMeshAsset(key)->boneNames.empty());
        registry.GetMesh(model.GetId())->SetModel(key);
        light.AddComponent<DirectionalLightComponent>();
        SyncScene();
        return true;
    }

    const Scene& World::GetScene() const
    {
        return scene;
    }

    const Scene& World::SyncScene()
    {
        // Synchronous today. Both the main viewport and scene captures consume the same persistent scene.
        scene.ApplyUpdates(CollectSceneUpdates());
        // A pose may also have been sampled by a CPU query before its first render.
        for (auto it = poses.begin(); it != poses.end();)
        {
            const auto* mesh = GetEntityRegistry().TryGet<SkeletalMeshComponent>(it->first);
            const auto asset = mesh ? assetManager.GetMeshes().find(mesh->asset) : assetManager.GetMeshes().end();
            if (asset == assetManager.GetMeshes().end() || it->second->asset != &asset->second) { it = poses.erase(it); }
            else { ++it; }
        }
        return GetScene();
    }

    SceneViewFamily World::BuildViewFamily(std::initializer_list<SceneViewDescription> views) const
    {
        SceneViewFamily family(GetScene());
        for (SceneViewDescription view : views)
        {
            view.worldTimeSeconds = static_cast<float>(worldTimeSeconds);
            const auto settings = ResolvePostProcess(view.cameraPosition);
            FinalPostProcessSettings finalSettings{settings, MaterialBindings::BindPostProcess(assetManager, settings)};
            if (!settings.postProcessShader.empty() && !finalSettings.displayTransform.shader)
            {
                MIKU_CORE_ERROR("Unregistered post-process shader: {}", settings.postProcessShader);
                return SceneViewFamily(GetScene());
            }
            family.AddView(view, std::move(finalSettings));
        }
        return family;
    }
}
