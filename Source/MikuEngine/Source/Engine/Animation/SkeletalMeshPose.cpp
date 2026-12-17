#include "mikupch.h"
#include "SkeletalMeshPose.h"
#include "Engine/World/World.h"

namespace MIKU
{
    SkeletalMeshPose* World::GetPose(SceneEntity entity, const MeshAsset& asset) const
    {
        const SkeletalMeshComponent* component = GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity);
        if (!asset.skin || !component) { return nullptr; }
        const AnimationPlayer* player = ResolvePlayer(entity);
        if (!player && component->boneRotations.empty()) { return nullptr; }
        const std::shared_ptr<const CompiledAnimation> clip = player ? player->clip : nullptr;
        const float seconds = player ? player->seconds : 0.f;
        std::unique_ptr<SkeletalMeshPose>& cached = poses[entity];
        if (!cached || cached->asset != &asset) { cached = std::make_unique<SkeletalMeshPose>(); }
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
        ++cached->revision;
        cached->pendingUpload.Include(changed);
        for (size_t i = 0; i < asset.sections.size(); ++i)
        {
            const auto& section = asset.sections[i];
            if (section.firstVertex >= last.first + last.count || section.firstVertex + section.vertexCount <= first.first) { continue; }
            const MeshSkinning::Bounds box = asset.skin->GetBounds(section.firstVertex, section.vertexCount,
                                                                   cached->vertices, cached->blockBounds);
            cached->sectionBounds[i] = {box.minimum, box.maximum};
        }
        return cached.get();
    }

    SkeletonPoseView World::GetSkeletonPose(SceneEntity entity) const
    {
        const SkeletalMeshComponent* component = GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity);
        if (!component) { return {}; }
        const MeshAssetMap::const_iterator asset = assetManager.GetMeshes().find(component->asset);
        if (asset == assetManager.GetMeshes().end() || !asset->second.skin) { return {}; }
        const MeshSkinning& skin = *asset->second.skin;
        const SkeletalMeshPose* pose = GetPose(entity, asset->second);
        return {&skin.skeleton.bones, pose ? &pose->modelTransforms : &skin.referenceGlobals};
    }
}
