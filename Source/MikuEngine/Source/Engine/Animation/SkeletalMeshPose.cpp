#include "mikupch.h"
#include "SkeletalMeshPose.h"
#include "Engine/World/World.h"
#include <algorithm>
#include <glm/gtc/quaternion.hpp>

namespace MIKU
{
    static glm::vec4 RotationVector(const glm::mat3& deformation)
    {
        // Remove scale before extracting the bind-to-pose rotation. A collapsed
        // bone has no stable basis, so leave the material in its reference pose.
        const glm::vec3 x = deformation[0];
        const glm::vec3 z = glm::cross(x, deformation[1]);
        if (!(glm::dot(x, x) > 1.e-12f && glm::dot(z, z) > 1.e-12f)) { return {0, 0, 0, 1}; }
        const auto right = glm::normalize(x), forward = glm::normalize(z);
        const auto q = glm::normalize(glm::quat_cast(glm::mat3(right, glm::cross(forward, right), forward)));
        return {q.x, q.y, q.z, q.w};
    }

    bool SkeletalMeshPose::UpdateBoneInputs(const SkeletalMeshComponent& owner, bool poseChanged)
    {
        const auto& bones = asset->skin->skeleton.bones;
        if (owner.boneRotationInputs != boneRotationInputs || owner.bonePositionInputs != bonePositionInputs)
        {
            boneRotationInputs = owner.boneRotationInputs;
            bonePositionInputs = owner.bonePositionInputs;
            inputJoints.clear();
            primitiveVectors.clear();
            const auto bind = [&](const auto& bindings, bool position) {
                for (const auto& [input, name] : bindings)
                {
                    const auto it = std::find_if(bones.begin(), bones.end(), [&](const MeshBone& bone) { return bone.name == name; });
                    if (it == bones.end()) { continue; }
                    inputJoints.push_back({static_cast<std::size_t>(it - bones.begin()), position});
                    primitiveVectors.emplace_back(input, glm::vec4(0, 0, 0, 1));
                }
            };
            bind(boneRotationInputs, false);
            bind(bonePositionInputs, true);
            ++inputLayout; // Rebind once so deleted inputs revert to static primitive data or shader defaults.
        }
        else if (!poseChanged) { return false; }
        bool changed = false;
        for (std::size_t i = 0; i < inputJoints.size(); ++i)
        {
            const auto [joint, position] = inputJoints[i];
            const auto value = position ? glm::vec4(glm::vec3(modelTransforms[joint][3]), 1.f)
                                        : RotationVector(glm::mat3(modelTransforms[joint] * bones[joint].inverseBind));
            auto& current = primitiveVectors[i].second;
            if (current != value) { current = value; changed = true; }
        }
        return changed;
    }

    SceneEntity World::GetPoseSource(SceneEntity entity) const
    {
        const auto& entities = GetEntityRegistry();
        const auto& meshes = assetManager.GetMeshes();
        const auto* rig = entities.TryGet<SkeletalMeshComponent>(entity);
        while (rig && rig->followParentPose)
        {
            const SceneEntity parent = entities.GetParent(entity);
            const auto* leader = entities.TryGet<SkeletalMeshComponent>(parent);
            if (!leader) { break; }
            if (leader->asset != rig->asset)
            {
                const auto a = meshes.find(rig->asset);
                const auto b = meshes.find(leader->asset);
                // A compiled clip is indexed by bone order, even with a shared skeleton.
                if (a == meshes.end() || b == meshes.end() || a->second.info.skeletonAsset.empty() ||
                    a->second.info.skeletonAsset != b->second.info.skeletonAsset ||
                    a->second.info.boneNames != b->second.info.boneNames) { break; }
            }
            entity = parent;
            rig = leader;
        }
        return entity;
    }

    SkeletalMeshPose* World::GetPose(SceneEntity entity, const MeshAsset& asset) const
    {
        if (!asset.skin) { return nullptr; }
        const auto source = GetPoseSource(entity);
        const auto* component = GetEntityRegistry().TryGet<SkeletalMeshComponent>(source);
        if (!component) { return nullptr; }
        // A follower shares the leader's animation, but binds its own primitive inputs.
        const auto* owner = source == entity ? component : GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity);
        const AnimationPlayer* player = ResolvePlayer(source);
        if (!player && component->boneRotations.empty() && owner->bonePositionInputs.empty()) { return nullptr; }
        const std::shared_ptr<const CompiledAnimation> clip = player ? player->clip : nullptr;
        const float seconds = player ? player->seconds : 0.f;
        std::unique_ptr<SkeletalMeshPose>& cached = poses[entity];
        if (!cached || cached->asset != &asset) { cached = std::make_unique<SkeletalMeshPose>(); }
        if (cached->asset == &asset && cached->rotations == component->boneRotations &&
            cached->sampledClip == clip && cached->sampleTime == seconds)
        {
            cached->UpdateBoneInputs(*owner, false);
            return cached.get();
        }
        std::vector<BonePose> sampled;
        if (clip && !cached->sampler.Sample(*clip, seconds, sampled)) { return nullptr; }
        std::vector<BonePose> next = asset.skin->ComposePose(sampled, component->boneRotations,
                                                            clip && clip->HasBakedConstraints());
        cached->asset = &asset;
        std::vector<std::uint32_t> changed;
        auto morphs = clip ? clip->SampleMorphs(asset.skin->morphNames, seconds) : std::vector<float>{};
        asset.skin->UpdateLocalPose(cached->localPose, next, cached->vertices, cached->blockBounds, changed,
                                    &cached->modelTransforms, cached->morphWeights, morphs);
        cached->morphWeights = std::move(morphs);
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
        // A helper bone may move without influencing any skinned vertex.
        const bool inputsChanged = cached->UpdateBoneInputs(*owner, true);
        if (inputsChanged || !changed.empty()) { ++cached->revision; }
        if (changed.empty()) { return cached.get(); }
        const MeshSkinning::VertexBlock& first = asset.skin->blocks[changed.front()];
        const MeshSkinning::VertexBlock& last = asset.skin->blocks[changed.back()];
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
