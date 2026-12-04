#include "mikupch.h"
#include "World.h"
#include "Engine/Core/MikuEngine.h"
#include "Engine/Core/RenderSystem.h"
#include "Foundation/Memory/Memory.h"
#include "Rendering/Renderer/SceneGpuResources.h"
#include <cmath>

namespace MIKU
{
    void World::ClearPrimitives()
    {
        players.clear();
        for (PrimitiveMap::value_type& entry : primitives) { renderScene.RemovePrimitive(&entry.second.proxy); }
        primitives.clear();
        renderScene.SetLights({});
    }

    World::PosedMesh* World::GetPose(SceneEntity entity, const MeshAsset& asset) const
    {
        const SkeletalMeshComponent* component = entities.TryGet<SkeletalMeshComponent>(entity);
        if (!asset.skin || !component) { return nullptr; }
        const AnimationPlayer* player = ResolvePlayer(entity);
        if (!player && component->boneRotations.empty()) { return nullptr; }
        const std::shared_ptr<const CompiledAnimation> clip = player ? player->clip : nullptr;
        const float seconds = player ? player->seconds : 0.f;
        std::unique_ptr<PosedMesh>& cached = primitives[entity].pose;
        if (!cached || cached->asset != &asset) { cached = std::make_unique<PosedMesh>(); }
        if (cached->asset == &asset && cached->rotations == component->boneRotations &&
            cached->sampledClip == clip && cached->sampleTime == seconds) { return cached.get(); }
        std::vector<BonePose> sampled;
        if (clip && !cached->sampler.Sample(*clip, seconds, sampled)) { return nullptr; }
        std::vector<BonePose> next = asset.skin->ComposePose(sampled, component->boneRotations,
                                                            clip && clip->HasBakedConstraints());
        cached->asset = &asset;
        std::vector<std::uint32_t> changed;
        asset.skin->UpdateLocalPose(cached->localPose, next, cached->vertices, cached->blockBounds, changed, &cached->modelTransforms);
        cached->localPose = std::move(next);
        cached->sampledClip = clip;
        cached->sampleTime = seconds;
        cached->rotations = component->boneRotations;
        if (cached->sectionBounds.empty())
        {
            cached->sectionBounds.reserve(asset.sections.size());
            for (const MeshSection& section : asset.sections)
            { cached->sectionBounds.emplace_back(section.boundsMin, section.boundsMax); }
        }
        if (changed.empty()) { return cached.get(); }
        const MeshSkinning::VertexBlock& first = asset.skin->blocks[changed.front()];
        const MeshSkinning::VertexBlock& last = asset.skin->blocks[changed.back()];
        cached->pendingUpload.Include(changed);
        for (size_t i = 0; i < asset.sections.size(); ++i)
        {
            const MeshBatch& section = asset.sections[i].batch;
            if (section.firstVertex >= last.first + last.count || section.firstVertex + section.vertexCount <= first.first) { continue; }
            const MeshSkinning::Bounds box = asset.skin->GetBounds(section.firstVertex, section.vertexCount,
                                                                   cached->vertices, cached->blockBounds);
            cached->sectionBounds[i] = {box.minimum, box.maximum};
        }
        return cached.get();
    }

    SkeletonPoseView World::GetSkeletonPose(SceneEntity entity) const
    {
        const SkeletalMeshComponent* component = entities.TryGet<SkeletalMeshComponent>(entity);
        if (!component) { return {}; }
        const MeshAssetMap::const_iterator asset = assets.find(component->asset);
        if (asset == assets.end() || !asset->second.skin) { return {}; }
        const MeshSkinning& skin = *asset->second.skin;
        const PosedMesh* pose = GetPose(entity, asset->second);
        return {&skin.skeleton.bones, pose ? &pose->modelTransforms : &skin.referenceGlobals};
    }

    bool World::UploadPose(PosedMesh& pose) const
    {
        if (pose.pendingUpload.Empty()) { return true; }
        MikuEngine* engine = MikuEngine::GetInstance();
        RenderSystem* system = engine ? engine->GetSubsystem<RenderSystem>() : nullptr;
        if (!system || !system->GetRenderGraphResourcePool()) { return Log::Error("Cannot upload a pose without a renderer"); }
        if (!pose.resources)
        {
            pose.resources = std::make_unique<SceneGpuResources>(*system->GetRenderBackend(), *system->GetRenderGraphResourcePool());
        }
        const uint32 count = static_cast<uint32>(pose.vertices.size());
        if (!pose.vertexBuffer)
        {
            pose.vertexBuffer = pose.resources->UploadVertices(system->GetFrameArena(), pose.vertices.data(), sizeof(SceneVertex),
                                                              count, system->IsFrameOpen());
            if (!pose.vertexBuffer) { return false; }
        }
        else if (!pose.resources->UpdateVertices(system->GetFrameArena(), pose.vertices.data(), sizeof(SceneVertex), count,
                                                 pose.pendingUpload.GetRanges(pose.asset->skin->blocks), system->IsFrameOpen()))
        { return false; }
        pose.pendingUpload.Clear();
        return true;
    }

    void World::BindSurfaceShader(MeshBatch& batch, const MeshAssetInfo& info, uint32 slot,
                                  const MeshComponent& mesh, const MeshMaterialOverride* slotOverride) const
    {
        const ShaderResource* selected = nullptr;
        const std::map<std::string, ShaderResource>::const_iterator source = shaderAssets.find(info.defaultShaders[slot]);
        if (source != shaderAssets.end())
        {
            selected = &source->second;
            // Older models kept their slot textures in the default .shader descriptor.
            if (!batch.rampTexture) { batch.rampTexture = selected->legacyRamp; }
            if (!batch.sphereTexture && selected->legacySphere)
            {
                batch.sphereTexture = selected->legacySphere;
                batch.sphereMode = selected->legacySphereMode;
            }
        }
        const std::string& overrideKey = slotOverride && !slotOverride->shaderAsset.empty() ? slotOverride->shaderAsset : mesh.shaderAsset;
        if (!overrideKey.empty())
        {
            const std::map<std::string, ShaderResource>::const_iterator override = shaderAssets.find(overrideKey);
            if (override != shaderAssets.end())
            {
                selected = &override->second;
                if (selected->legacyRamp) { batch.rampTexture = selected->legacyRamp; }
                if (selected->legacySphere)
                {
                    batch.sphereTexture = selected->legacySphere;
                    batch.sphereMode = selected->legacySphereMode;
                }
            }
        }
        if (selected) { batch.pixelShader = selected->program; }
        if (slotOverride)
        {
            for (const std::pair<const MeshTextureChannel, std::string>& entry : slotOverride->textures)
            {
                const TextureResource* texture = FindModelTexture(entry.second);
                if (!texture) { continue; }
                switch (entry.first)
                {
                case MeshTextureChannel::BaseColor:
                    batch.baseColorTexture = texture->view;
                    break;
                case MeshTextureChannel::ToonRamp:
                    batch.rampTexture = entry.second.empty() ? nullptr : texture->view;
                    break;
                case MeshTextureChannel::SphereMap:
                    batch.sphereTexture = entry.second.empty() ? nullptr : texture->view;
                    if (!batch.sphereTexture) { batch.sphereMode = SphereMapMode::None; }
                    else if (batch.sphereMode == SphereMapMode::None) { batch.sphereMode = SphereMapMode::Multiply; }
                    break;
                }
            }
        }
        const SurfaceShaderInputs inputs = selected ? selected->inputs : GetSurfaceProgramType(SurfaceProgram::Lit).inputs;
        if (!inputs.ramp) { batch.rampTexture = nullptr; }
        if (!inputs.sphere) { batch.sphereTexture = nullptr; batch.sphereMode = SphereMapMode::None; }
        if (!selected || !selected->layout.byteSize) { return; }
        batch.surfaceParameterWords.resize(selected->layout.byteSize / sizeof(uint32));
        for (const ShaderParameter& parameter : selected->layout.parameters)
        {
            const ShaderParameterValue& value = ResolveShaderParameterValue(parameter, info.slotParameters[slot],
                mesh.shaderParameters, slotOverride ? &slotOverride->shaderParameters : nullptr);
            uint32* destination = batch.surfaceParameterWords.data() + parameter.byteOffset / sizeof(uint32);
            if (value.type == ShaderParameterType::Texture2D)
            {
                TextureMap::const_iterator texture = shaderTextures.find(value.texture);
                if (texture == shaderTextures.end()) { texture = shaderTextures.find(ShaderDefaultWhiteTexture); }
                // Registration creates the white view before publishing any layout that samples a texture.
                if (texture == shaderTextures.end()) { MIKU_CORE_ERROR("Missing default shader texture"); continue; }
                *destination = texture->second.descriptor;
                batch.surfaceParameterTextures.push_back(texture->second.view);
            }
            else
            {
                std::memcpy(destination, value.numbers.data(), ShaderParameterComponents(value.type) * sizeof(float));
            }
        }
    }

    void World::BuildMeshBatches(PrimitiveSceneProxy& proxy, const MeshAsset& asset, const MeshComponent& mesh,
                                 const PosedMesh* pose) const
    {
        const bool whole = mesh.sectionIndex == MeshComponent::AllSections;
        const size_t first = whole ? 0 : mesh.sectionIndex;
        const size_t end = whole ? asset.sections.size() : first + 1;
        proxy.meshBatches.clear();
        proxy.meshBatches.reserve(end - first);
        for (size_t i = first; i < end; ++i)
        {
            const MeshMaterialOverride* override = asset.FindOverride(mesh, i);
            if (!asset.IsVisibleSection(mesh, i, override)) { continue; }
            MeshBatch& batch = proxy.meshBatches.emplace_back(asset.sections[i].batch);
            if (pose && pose->vertexBuffer)
            {
                batch.vertexBuffer = pose->vertexBuffer;
                batch.localCenter = (pose->sectionBounds[i].first + pose->sectionBounds[i].second) * 0.5f;
            }
            if (override) { batch.baseColorFactor *= override->tint; }
            BindSurfaceShader(batch, asset.info, asset.info.sectionMaterialSlots[i], mesh, override);
        }
        proxy.materialTint = mesh.materialTint;
    }

    bool World::BuildMeshPreviewProxy(SceneEntity entity, PrimitiveSceneProxy& proxy) const
    {
        proxy.meshBatches.clear();
        const MeshComponent* mesh = entities.GetMesh(entity);
        if (!mesh) { return false; }
        const MeshAssetMap::const_iterator asset = assets.find(mesh->asset);
        if (asset == assets.end() || (mesh->sectionIndex != MeshComponent::AllSections &&
                                      mesh->sectionIndex >= asset->second.sections.size())) { return false; }
        PosedMesh* pose = GetPose(entity, asset->second);
        if (pose && !UploadPose(*pose)) { return false; }
        BuildMeshBatches(proxy, asset->second, *mesh, pose);
        proxy.localToWorld = glm::mat4(1.0f);
        proxy.visible = true;
        return true;
    }

    void World::UpdatePrimitive(PrimitiveSceneInfo& primitive, const MeshAsset& asset, const MeshComponent& mesh,
                                const glm::mat4& localToWorld, bool visible, PosedMesh* pose) const
    {
        PrimitiveSceneProxy& proxy = primitive.proxy;
        if (primitive.meshAsset != &asset || primitive.sectionIndex != mesh.sectionIndex)
        {
            if (primitive.meshAsset) { renderScene.RemovePrimitive(&proxy); }
            primitive.registered = false;
            primitive.meshAsset = &asset;
            primitive.sectionIndex = mesh.sectionIndex;
        }
        if (pose && visible && !UploadPose(*pose)) { visible = false; }
        BuildMeshBatches(proxy, asset, mesh, pose);
        proxy.localToWorld = localToWorld;
        proxy.visible = visible;
        const bool shouldRegister = visible && !proxy.meshBatches.empty();
        if (shouldRegister != primitive.registered)
        {
            if (shouldRegister) { renderScene.AddPrimitive(&proxy); }
            else { renderScene.RemovePrimitive(&proxy); }
            primitive.registered = shouldRegister;
        }
        primitive.lastSeenRevision = sceneRevision;
    }

    RenderScene& World::UpdateScene() const
    {
        ++sceneRevision;
        std::vector<RenderLight> lights;
        for (SceneEntity entity : entities.GetEntities())
        {
            const glm::mat4 localToWorld = entities.GetWorldTransform(entity);
            const bool visible = entities.TryGet<VisibilityComponent>(entity)->visible;
            const DirectionalLightComponent* component = entities.TryGet<DirectionalLightComponent>(entity);
            if (visible && component)
            {
                const glm::vec3 direction = entities.GetWorldRotation(entity) * component->direction;
                const float lengthSquared = glm::dot(direction, direction);
                if (lengthSquared > 0.0f && std::isfinite(lengthSquared))
                {
                    lights.push_back({RenderLightType::Directional, {}, direction, glm::max(component->color, glm::vec3(0)),
                                      (std::max)(0.0f, component->intensity), 0, 0});
                }
            }

            if (visible)
            {
                if (const PointLightComponent* point = entities.TryGet<PointLightComponent>(entity))
                {
                    lights.push_back({RenderLightType::Point, glm::vec3(localToWorld[3]), {}, point->color,
                                      point->intensity, point->range, 0});
                }
                if (const SpotLightComponent* spot = entities.TryGet<SpotLightComponent>(entity))
                {
                    const glm::vec3 direction = entities.GetWorldRotation(entity) * spot->direction;
                    if (glm::dot(direction, direction) > 0)
                    {
                        lights.push_back({RenderLightType::Spot, glm::vec3(localToWorld[3]), glm::normalize(direction),
                                          spot->color, spot->intensity, spot->range, glm::cos(glm::radians(spot->angleDegrees))});
                    }
                }
            }
            const MeshComponent* mesh = entities.GetMesh(entity);
            if (!mesh) { continue; }
            const MeshAssetMap::const_iterator asset = assets.find(mesh->asset);
            if (asset == assets.end()) { continue; }
            if (mesh->sectionIndex != MeshComponent::AllSections && mesh->sectionIndex >= asset->second.sections.size()) { continue; }
            PrimitiveSceneInfo& primitive = primitives[entity];
            if (entities.TryGet<SkeletalMeshComponent>(entity) && !asset->second.skin) { continue; }
            PosedMesh* pose = visible ? GetPose(entity, asset->second) : nullptr;
            if (!pose && primitive.pose && (primitive.pose->asset != &asset->second || !entities.TryGet<SkeletalMeshComponent>(entity)))
            { primitive.pose.reset(); }
            UpdatePrimitive(primitive, asset->second, *mesh, localToWorld, visible, pose);
        }
        for (PrimitiveMap::iterator it = primitives.begin(); it != primitives.end();)
        {
            PrimitiveSceneInfo& primitive = it->second;
            if (primitive.lastSeenRevision == sceneRevision)
            {
                ++it;
            }
            else
            {
                renderScene.RemovePrimitive(&primitive.proxy);
                it = primitives.erase(it);
            }
        }
        renderScene.SetLights(std::move(lights));
        return renderScene;
    }
}
