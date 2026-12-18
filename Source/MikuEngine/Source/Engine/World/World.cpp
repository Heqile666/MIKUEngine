#include "mikupch.h"
#include "World.h"
#include <cmath>
#include "Engine/Animation/SkeletalMeshPose.h"
#include "Engine/Materials/MaterialBindings.h"
#include "Rendering/Renderer/View/SceneView.h"

namespace MIKU
{
    World::World(const std::string& name, std::filesystem::path cacheDirectory)
        : name(name), animationCacheDirectory(std::move(cacheDirectory)) { registry.liveWorld = true; BindAudioSources(); }

    World::World(const std::string& name, RenderResources& resources, std::filesystem::path cacheDirectory)
        : name(name), animationCacheDirectory(std::move(cacheDirectory)), assetManager(resources) { registry.liveWorld = true; BindAudioSources(); }

    World::~World() = default;

    void World::Tick(float deltaSeconds)
    {
        if (std::isfinite(deltaSeconds) && deltaSeconds > 0.f) { worldTimeSeconds += deltaSeconds; }
        AdvanceAnimations(deltaSeconds);
        UpdateAudio();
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
        audioDevice.Reset();
        audioSources.clear();
        audioLibraries.clear();
        players.clear();
        poses.clear();
        scene.Reset();
        primitives.clear();
        sceneNodes.clear();
        postProcessVolumes.clear();
        lastEnvironment = {};
        renderResourcesDirty = true;
        registry = std::move(replacement);
        registry.liveWorld = true;
        BindAudioSources();
        return true;
    }

    bool World::LoadModel(const std::string& key, const SceneAsset& asset, std::string* error, AssetLoadProgress* progress)
    {
        if (assetManager.FindMeshAsset(key)) { return Log::Error("Model is already registered: " + key, error); }
        if (!assetManager.RegisterMeshAsset(key, asset, error, nullptr, nullptr, progress)) { return false; }
        const SceneEntity model = registry.CreateEntity(asset.name.empty() ? name : asset.name);
        const SceneEntity light = model != NullSceneEntity ? registry.CreateEntity("Directional Light") : NullSceneEntity;
        if (light == NullSceneEntity)
        {
            if (model != NullSceneEntity) { registry.DestroyEntity(model); }
            DiscardUnusedMeshAsset(key);
            return Log::Error("Cannot create model scene for " + key, error);
        }
        registry.SetMeshType(model, !assetManager.FindMeshAsset(key)->boneNames.empty());
        registry.GetMesh(model)->SetModel(key);
        registry.Add<DirectionalLightComponent>(light);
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
            FinalPostProcessSettings finalSettings{settings, {}};
            finalSettings.materials.reserve(settings.postProcessMaterials.size());
            for (const auto& entry : settings.postProcessMaterials)
            {
                const auto* material = assetManager.FindMaterial(entry.material);
                if (!material || material->domain != MaterialDomain::PostProcess)
                {
                    MIKU_CORE_ERROR("Unregistered post-process material: {}", entry.material);
                    return SceneViewFamily(GetScene());
                }
                auto bindings = MaterialBindings::BindPostProcess(assetManager, *material);
                if (!bindings.shader)
                {
                    MIKU_CORE_ERROR("Unregistered post-process shader: {}", material->shader);
                    return SceneViewFamily(GetScene());
                }
                finalSettings.materials.push_back({std::move(bindings), material->stage, entry.blendWeight});
            }
            family.AddView(view, std::move(finalSettings));
        }
        return family;
    }
}
