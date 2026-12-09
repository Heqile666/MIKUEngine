#include "mikupch.h"
#include "World.h"
#include "Engine/AssetManagement/AssetLoadProgress.h"
#include "Engine/Core/MikuEngine.h"
#include "Engine/Core/RenderSystem.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Rendering/Renderer/SceneGpuResources.h"
#include <limits>
#include <map>
#include <set>
#include <cmath>

namespace MIKU
{
    namespace
    {
        using TextureCache = std::map<std::filesystem::path, RenderGraphPersistentTexture*>;

        bool LoadSlotTexture(const std::filesystem::path& path, SceneGpuResources& resources, TextureCache& cache,
                             RenderGraphPersistentTexture*& texture, std::string* error)
        {
            if (path.empty()) { return true; }
            RenderGraphPersistentTexture*& cached = cache[path];
            if (!cached)
            {
                const DecodedImage image(path);
                if (!image.Data())
                {
                    if (error) { *error = image.GetError(); }
                    return false;
                }
                cached = resources.UploadColorTexture(path.filename().u8string().c_str(), image.Data(), image.GetWidth(), image.GetHeight());
                if (!cached) { return Log::Error("Cannot upload slot texture: " + path.u8string(), error); }
            }
            texture = cached;
            return true;
        }
    }

    World::World(const std::string& name, std::filesystem::path cacheDirectory)
        : name(name), animationCacheDirectory(std::move(cacheDirectory)) {}

    World::~World() = default;

    const MeshAssetInfo* World::FindMeshAsset(const std::string& key) const
    {
        const MeshAssetMap::const_iterator found = assets.find(key);
        return found == assets.end() ? nullptr : &found->second.info;
    }

    const std::vector<std::string>& World::GetMeshSectionNames() const
    {
        static const std::vector<std::string> empty;
        const MeshAssetInfo* asset = FindMeshAsset("");
        return asset ? asset->sectionNames : empty;
    }

    std::vector<std::string> World::GetMeshAssetKeys() const
    {
        std::vector<std::string> keys;
        keys.reserve(assets.size());
        for (const MeshAssetMap::value_type& entry : assets) { keys.push_back(entry.first); }
        return keys;
    }

    const MeshMaterialOverride* World::MeshAsset::FindOverride(const MeshComponent& mesh, size_t section) const
    {
        if (mesh.materialOverrides.empty()) { return nullptr; }
        const std::string& slot = info.materialSlots[info.sectionMaterialSlots[section]];
        const std::map<std::string, MeshMaterialOverride>::const_iterator it = mesh.materialOverrides.find(slot);
        return it == mesh.materialOverrides.end() ? nullptr : &it->second;
    }

    bool World::MeshAsset::IsVisibleSection(const MeshComponent& mesh, size_t section,
                                             const MeshMaterialOverride* override) const
    {
        const bool included = mesh.sectionIndex == MeshComponent::AllSections
            ? !sections[section].outlineOnly : mesh.sectionIndex == section;
        return included && (!override || override->visible);
    }

    bool World::GetMeshBounds(const MeshComponent& mesh, glm::vec3& minimum, glm::vec3& maximum) const
    {
        const MeshAssetMap::const_iterator found = assets.find(mesh.asset);
        if (found == assets.end()) { return false; }
        return GetBounds(mesh, found->second, nullptr, minimum, maximum);
    }

    bool World::GetEntityMeshBounds(SceneEntity entity, glm::vec3& minimum, glm::vec3& maximum) const
    {
        const MeshComponent* mesh = entities.GetMesh(entity);
        if (!mesh) { return false; }
        const MeshAssetMap::const_iterator found = assets.find(mesh->asset);
        if (found == assets.end()) { return false; }
        if (entities.TryGet<SkeletalMeshComponent>(entity) && !found->second.skin) { return false; }
        return GetBounds(*mesh, found->second, GetPose(entity, found->second), minimum, maximum);
    }

    bool World::GetBounds(const MeshComponent& mesh, const MeshAsset& asset, const PosedMesh* pose,
                          glm::vec3& minimum, glm::vec3& maximum) const
    {
        const bool whole = mesh.sectionIndex == MeshComponent::AllSections;
        const size_t first = whole ? 0 : mesh.sectionIndex;
        if (first >= asset.sections.size()) { return false; }
        const size_t end = whole ? asset.sections.size() : first + 1;
        bool visible = false;
        for (size_t i = first; i < end; ++i)
        {
            if (!asset.IsVisibleSection(mesh, i, asset.FindOverride(mesh, i))) { continue; }
            const MeshSection& section = asset.sections[i];
            const glm::vec3& low = pose ? pose->sectionBounds[i].first : section.boundsMin;
            const glm::vec3& high = pose ? pose->sectionBounds[i].second : section.boundsMax;
            minimum = visible ? glm::min(minimum, low) : low;
            maximum = visible ? glm::max(maximum, high) : high;
            visible = true;
        }
        return visible;
    }

    bool World::ValidateMaterialSlots(const MeshComponent& mesh, const MeshAssetInfo& info,
                                      const std::string& entityName, std::string* error) const
    {
        for (const std::pair<const std::string, MeshMaterialOverride>& entry : mesh.materialOverrides)
        {
            if (std::find(info.materialSlots.begin(), info.materialSlots.end(), entry.first) == info.materialSlots.end())
            { return Log::Error("Unknown material slot on " + entityName + ": " + entry.first, error); }
            if (!entry.second.shaderAsset.empty() && !HasShaderAsset(entry.second.shaderAsset))
            { return Log::Error("Unknown shader on " + entityName + "/" + entry.first + ": " + entry.second.shaderAsset, error); }
            for (const std::pair<const MeshTextureChannel, std::string>& texture : entry.second.textures)
            {
                if (!texture.second.empty() && !HasModelTexture(texture.second))
                { return Log::Error("Unknown texture on " + entityName + "/" + entry.first + ": " + texture.second, error); }
            }
            for (int i = 0; i < 4; ++i)
            {
                const float channel = entry.second.tint[i];
                if (!(channel >= 0 && channel <= 1))
                { return Log::Error("Invalid tint on " + entityName + "/" + entry.first, error); }
            }
        }
        return true;
    }

    bool World::ValidateMeshReferences(const EntityRegistry& candidate, std::string* error) const
    {
        if (error) { error->clear(); }
        const std::string& postProcess = candidate.GetRenderSettings().postProcessShader;
        if (!postProcess.empty() && !HasShaderAsset(postProcess))
        { return Log::Error("Unknown post-process shader: " + postProcess, error); }
        const std::string& shadingMask = candidate.GetRenderSettings().shadingMaskShader;
        if (!shadingMask.empty() && !HasShaderAsset(shadingMask))
        { return Log::Error("Unknown shading-mask shader: " + shadingMask, error); }
        const std::string& lighting = candidate.GetRenderSettings().lightingShader;
        if (!lighting.empty() && !HasShaderAsset(lighting)) { return Log::Error("Unknown lighting shader: " + lighting, error); }
        for (const SceneEntity entity : candidate.GetEntities())
        {
            const MeshComponent* mesh = candidate.GetMesh(entity);
            if (!mesh) { continue; }
            const MeshAssetInfo* asset = FindMeshAsset(mesh->asset);
            const std::string& name = candidate.TryGet<NameComponent>(entity)->name;
            if (!mesh->shaderAsset.empty() && !HasShaderAsset(mesh->shaderAsset))
            { return Log::Error("Unknown shader on " + name + ": " + mesh->shaderAsset, error); }
            if (!asset) { return Log::Error("Unknown mesh asset on " + name + ": " + mesh->asset, error); }
            if (!ValidateMaterialSlots(*mesh, *asset, name, error)) { return false; }
            if (const SkeletalMeshComponent* rig = candidate.TryGet<SkeletalMeshComponent>(entity))
            {
                if (asset->boneNames.empty()) { return Log::Error("Skeletal mesh has no rig: " + name, error); }
                if (!rig->animationClip.empty() && !BindClip(assets.at(mesh->asset), rig->animationClip, error)) { return false; }
                for (const std::pair<const std::string, glm::vec3>& bone : rig->boneRotations)
                {
                    if (std::find(asset->boneNames.begin(), asset->boneNames.end(), bone.first) == asset->boneNames.end() ||
                        !std::isfinite(bone.second.x) || !std::isfinite(bone.second.y) || !std::isfinite(bone.second.z))
                    { return Log::Error("Invalid bone pose on " + name + ": " + bone.first, error); }
                }
            }
            if (mesh->sectionIndex != MeshComponent::AllSections && mesh->sectionIndex >= asset->sectionNames.size())
            { return Log::Error("Invalid mesh section on " + name + ": " + std::to_string(mesh->sectionIndex), error); }
        }
        return true;
    }

    bool World::ReplaceWorld(EntityRegistry replacement, std::string* error)
    {
        if (!ValidateMeshReferences(replacement, error)) { return false; }
        ClearPrimitives();
        entities = std::move(replacement);
        return true;
    }

    bool World::PrepareMeshAsset(const SceneAsset& asset, MeshAsset& prepared, std::string* error)
    {
        if (asset.vertices.empty() || asset.sections.empty() || asset.materials.empty() ||
            asset.vertices.size() > (std::numeric_limits<uint32>::max)() ||
            asset.sections.size() > (std::numeric_limits<uint32>::max)())
        { return Log::Error("Scene requires valid static mesh data", error); }
        for (const SceneMeshSection& section : asset.sections)
        {
            if (section.material >= asset.materials.size() || !section.vertexCount || section.vertexCount % 3 != 0 ||
                uint64(section.firstVertex) + section.vertexCount > asset.vertices.size())
            { return Log::Error("Invalid mesh section", error); }
        }
        if (asset.skeleton)
        {
            prepared.skin = std::make_unique<MeshSkinning>();
            if (!prepared.skin->Initialize(asset, error)) { return false; }
            prepared.contentRoot = asset.contentRoot;
            prepared.info.skeletonAsset = asset.skeletonAsset;
            prepared.sharedSkeleton = asset.sharedSkeleton;
            // glTF allows identity inverse-bind matrices with translated bind joints.
            // Both a rigid instance and an unedited rig display this evaluated reference surface.
            for (const MeshBone& bone : asset.skeleton->bones) { prepared.info.boneNames.push_back(bone.name); }
        }
        else if (!asset.skinWeights.empty()) { return Log::Error("Skin weights require a skeleton", error); }
        const std::vector<SceneVertex>& reference = prepared.skin ? prepared.skin->referenceVertices : asset.vertices;
        std::vector<std::uint32_t> slots(asset.materials.size(), UINT32_MAX);
        std::set<std::string> reservedNames;
        for (const SceneMeshSection& section : asset.sections)
        {
            slots[section.material] = 0;
            if (!asset.materials[section.material].name.empty()) { reservedNames.insert(asset.materials[section.material].name); }
        }
        std::set<std::string> assignedNames;
        for (size_t i = 0; i < asset.materials.size(); ++i)
        {
            if (slots[i] == UINT32_MAX) { continue; }
            const SceneMaterial& material = asset.materials[i];
            const std::string base = material.name.empty() ? "Material " + std::to_string(i + 1) : material.name;
            std::string slot = base;
            if (assignedNames.count(slot) || (material.name.empty() && reservedNames.count(slot)))
            {
                size_t suffix = 2;
                do { slot = base + " [" + std::to_string(suffix++) + "]"; }
                while (reservedNames.count(slot) || assignedNames.count(slot));
            }
            assignedNames.insert(slot);
            slots[i] = static_cast<std::uint32_t>(prepared.info.materialSlots.size());
            prepared.info.materialSlots.push_back(std::move(slot));
            prepared.info.defaultShaders.push_back(material.defaultShader);
            prepared.info.slotParameters.push_back(material.shaderParameters);
            prepared.info.slotTextures.push_back({material.baseColor, material.embeddedBaseColor,
                material.rampTexture, material.sphereTexture, material.sphereMode});
        }
        MikuEngine* engine = MikuEngine::GetInstance();
        RenderSystem* renderSystem = engine ? engine->GetSubsystem<RenderSystem>() : nullptr;
        if (renderSystem) { prepared.resources = renderSystem->CreateSceneGpuResources(); }
        if (!prepared.resources)
        { return Log::Error("Initialize the renderer before uploading a world mesh", error); }
        if (!RegisterModelTexture({}, {}, error)) { return false; }
        TextureCache textureCache;
        textureCache[{}] = modelTextures.at("").view;
        std::map<const std::vector<std::uint8_t>*, RenderGraphPersistentTexture*> embeddedTextures;
        std::vector<RenderGraphPersistentTexture*> materialTextures;
        materialTextures.reserve(asset.materials.size());
        std::map<RenderGraphPersistentTexture*, std::shared_ptr<const AlphaMask>> alphaMasks;
        for (size_t i = 0; i < asset.materials.size(); ++i)
        {
            if (slots[i] == UINT32_MAX) { materialTextures.push_back(nullptr); continue; }
            const SceneMaterial& material = asset.materials[i];
            RenderGraphPersistentTexture*& texture = material.embeddedBaseColor ? embeddedTextures[material.embeddedBaseColor.get()] : textureCache[material.baseColor];
            if (!texture)
            {
                const DecodedImage image = material.embeddedBaseColor
                    ? DecodedImage(material.embeddedBaseColor->data(), material.embeddedBaseColor->size()) : DecodedImage(material.baseColor);
                if (!image.Data())
                {
                    if (error) { *error = image.GetError(); }
                    return false;
                }
                texture = prepared.resources->UploadColorTexture(material.name.c_str(), image.Data(), image.GetWidth(), image.GetHeight());
                if (!texture) { return Log::Error("Cannot upload base color for " + material.name, error); }
                alphaMasks.emplace(texture, AlphaMask::FromImage(image));
            }
            materialTextures.push_back(texture);
        }
        RenderGraphPersistentBuffer* vertices = renderSystem->UploadMeshVertices(*prepared.resources, reference);
        if (!vertices) { return Log::Error("Cannot upload mesh vertices", error); }
        RenderGraphPersistentBuffer* attributes = nullptr;
        if (asset.customAttributeCount)
        {
            if (asset.customAttributeCount > 8 || asset.customVertexAttributes.size() != reference.size() * asset.customAttributeCount ||
                asset.customVertexAttributes.size() > UINT32_MAX / sizeof(glm::vec4))
            { return Log::Error("Invalid custom vertex attribute stream", error); }
            attributes = prepared.resources->UploadRawBuffer("MeshAttributes", asset.customVertexAttributes.data(),
                static_cast<uint32>(asset.customVertexAttributes.size() * sizeof(glm::vec4)));
            if (!attributes) { return Log::Error("Cannot upload mesh attributes", error); }
        }
        prepared.pickVertices.reserve(reference.size());
        for (const SceneVertex& vertex : reference) { prepared.pickVertices.push_back({vertex.position, vertex.uv}); }
        prepared.sections.reserve(asset.sections.size());
        prepared.info.sectionNames.reserve(asset.sections.size());
        for (size_t index = 0; index < asset.sections.size(); ++index)
        {
            const SceneMeshSection& section = asset.sections[index];
            const SceneMaterial& material = asset.materials[section.material];
            std::string label = section.name.empty() ? material.name : section.name;
            if (label.empty()) { label = "Mesh"; }
            prepared.info.sectionMaterialSlots.push_back(slots[section.material]);
            prepared.info.sectionNames.push_back(label + " [" + std::to_string(index + 1) + "]");
            glm::vec3 minimum = reference[section.firstVertex].position, maximum = minimum;
            for (uint32 offset = 1; offset < section.vertexCount; ++offset)
            {
                const glm::vec3& position = reference[size_t(section.firstVertex) + offset].position;
                minimum = glm::min(minimum, position);
                maximum = glm::max(maximum, position);
            }
            prepared.info.boundsMin = index ? glm::min(prepared.info.boundsMin, minimum) : minimum;
            prepared.info.boundsMax = index ? glm::max(prepared.info.boundsMax, maximum) : maximum;
            MeshBatch mesh{vertices, materialTextures[section.material], section.firstVertex, section.vertexCount};
            mesh.customVertexAttributes = attributes;
            mesh.customVertexStride = asset.customAttributeCount * sizeof(glm::vec4);
            if (!LoadSlotTexture(material.rampTexture, *prepared.resources, textureCache, mesh.rampTexture, error) ||
                !LoadSlotTexture(material.sphereTexture, *prepared.resources, textureCache, mesh.sphereTexture, error)) { return false; }
            mesh.sphereMode = material.sphereMode;
            mesh.baseColorFactor = material.baseColorFactor;
            mesh.alphaMode = material.alphaMode;
            mesh.alphaCutoff = material.alphaCutoff;
            mesh.doubleSided = material.doubleSided;
            mesh.renderState = material.renderState;
            mesh.localCenter = (minimum + maximum) * 0.5f;
            mesh.localExtent = (maximum - minimum) * 0.5f;
            prepared.sections.push_back({mesh, minimum, maximum, material.outlineOnly, alphaMasks[mesh.baseColorTexture]});
        }
        return true;
    }

    bool World::RegisterMeshAsset(const std::string& assetKey, const SceneAsset& asset, std::string* error,
                                  std::vector<std::string>* addedShaders, std::vector<std::string>* addedTextures,
                                  AssetLoadProgress* progress)
    {
        if (error) { error->clear(); }
        if (assetKey.empty() || !IsValidMeshAssetKey(assetKey))
        { return Log::Error("Expected a project-relative mesh asset key: " + assetKey, error); }
        if (assets.find(assetKey) != assets.end()) { return true; }
        if (progress && !progress->Continue(error)) { return false; }
        if (progress) { progress->Report(AssetLoadStage::UploadMesh, assetKey); }
        MeshAsset prepared;
        if (!PrepareMeshAsset(asset, prepared, error)) { return false; }
        if (!RegisterModelShaderResources(asset, prepared.info, error, addedShaders, addedTextures, progress)) { return false; }
        assets.emplace(assetKey, std::move(prepared));
        return true;
    }

    bool World::ReplaceMeshAsset(const std::string& key, const SceneAsset& asset, std::string* error)
    {
        if (error) { error->clear(); }
        MeshAssetMap::iterator found = assets.find(key);
        if (found == assets.end()) { return Log::Error("Mesh is not registered: " + key, error); }
        for (SceneEntity entity : entities.GetEntities())
        {
            const MeshComponent* mesh = entities.GetMesh(entity);
            if (mesh && mesh->asset == key && mesh->sectionIndex != MeshComponent::AllSections &&
                mesh->sectionIndex >= asset.sections.size())
            { return Log::Error("Reimport would remove a mesh section used by " + entities.TryGet<NameComponent>(entity)->name, error); }
        }
        MeshAsset replacement;
        if (!PrepareMeshAsset(asset, replacement, error)) { return false; }
        for (SceneEntity entity : entities.GetEntities())
        {
            const MeshComponent* mesh = entities.GetMesh(entity);
            if (!mesh || mesh->asset != key) { continue; }
            if (!ValidateMaterialSlots(*mesh, replacement.info, entities.TryGet<NameComponent>(entity)->name, error)) { return false; }
            if (const SkeletalMeshComponent* rig = entities.TryGet<SkeletalMeshComponent>(entity))
            {
                if (!replacement.skin) { return Log::Error("Reimport removed a skeleton used by a scene instance", error); }
                if (!rig->animationClip.empty() && !BindClip(replacement, rig->animationClip, error)) { return false; }
                for (const std::pair<const std::string, glm::vec3>& bone : rig->boneRotations)
                {
                    const std::vector<std::string>& names = replacement.info.boneNames;
                    if (std::find(names.begin(), names.end(), bone.first) == names.end())
                    { return Log::Error("Reimport removed a posed bone: " + bone.first, error); }
                }
            }
        }
        if (!RegisterModelShaderResources(asset, replacement.info, error)) { return false; }
        // Detach the old batches while their backing resources are still alive.
        for (PrimitiveMap::iterator it = primitives.begin(); it != primitives.end();)
        {
            if (it->second.meshAsset != &found->second && (!it->second.pose || it->second.pose->asset != &found->second)) { ++it; continue; }
            renderScene.RemovePrimitive(&it->second.proxy);
            it = primitives.erase(it);
        }
        const MeshAssetInfo oldInfo = std::move(found->second.info);
        for (std::map<SceneEntity, AnimationPlayer>::iterator it = players.begin(); it != players.end();)
        {
            if (it->second.meshKey == key) { it = players.erase(it); }
            else { ++it; }
        }
        found->second = std::move(replacement);
        UpdateScene();
        DiscardUnusedModelShaderResources(oldInfo);
        return true;
    }

    void World::DiscardUnusedMeshAsset(const std::string& key, bool discardDependencies)
    {
        if (key.empty()) { return; }
        const MeshAssetMap::iterator asset = assets.find(key);
        if (asset == assets.end()) { return; }
        for (SceneEntity entity : entities.GetEntities())
        {
            const MeshComponent* mesh = entities.GetMesh(entity);
            if (mesh && mesh->asset == key) { return; }
        }
        // Synchronize removals or rebindings before releasing the backing GPU resources.
        UpdateScene();
        const MeshAssetInfo oldInfo = std::move(asset->second.info);
        assets.erase(asset);
        if (discardDependencies) { DiscardUnusedModelShaderResources(oldInfo); }
    }

    bool World::Load(const SceneAsset& asset, std::string* error, EntityRegistry* initialEntities, AssetLoadProgress* progress)
    {
        if (error) { error->clear(); }
        if (FindMeshAsset("")) { return Log::Error("Scene is already loaded", error); }
        if (progress && !progress->Continue(error)) { return false; }
        if (progress) { progress->Report(AssetLoadStage::UploadMesh, asset.name); }
        MeshAsset prepared;
        if (!PrepareMeshAsset(asset, prepared, error)) { return false; }
        if (initialEntities)
        {
            std::vector<std::string> addedShaders;
            std::vector<std::string> addedTextures;
            if (!RegisterModelShaderResources(asset, prepared.info, error, &addedShaders, &addedTextures, progress)) { return false; }
            assets.emplace("", std::move(prepared));
            if (!ValidateMeshReferences(*initialEntities, error))
            {
                assets.erase("");
                for (const std::string& shader : addedShaders) { shaderAssets.erase(shader); }
                for (const std::string& texture : addedTextures) { shaderResources.erase(texture); }
                return false;
            }
            ClearPrimitives();
            if (initialEntities != &entities) { entities = std::move(*initialEntities); }
            UpdateScene();
            return true;
        }
        const SceneEntity model = entities.CreateEntity(asset.name.empty() ? name : asset.name);
        if (model == NullSceneEntity) { return Log::Error("Cannot create imported model", error); }
        const SceneEntity light = entities.CreateEntity("Directional Light");
        if (light == NullSceneEntity)
        {
            entities.DestroyEntity(model);
            return Log::Error("Cannot create imported light", error);
        }
        if (!RegisterModelShaderResources(asset, prepared.info, error, nullptr, nullptr, progress))
        {
            entities.DestroyEntity(light);
            entities.DestroyEntity(model);
            return false;
        }
        entities.SetMeshType(model, bool(prepared.skin));
        entities.GetMesh(model)->sectionIndex = MeshComponent::AllSections;
        entities.Add<DirectionalLightComponent>(light);
        assets.emplace("", std::move(prepared));
        UpdateScene();
        return true;
    }
}
