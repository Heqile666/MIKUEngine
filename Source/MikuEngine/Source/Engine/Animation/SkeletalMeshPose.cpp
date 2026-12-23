#include "mikupch.h"
#include "SkeletalMeshPose.h"
#include "Engine/World/World.h"
#include "Engine/World/SecondaryMotionInstance.h"
#include <algorithm>
#include <chrono>
#include <glm/gtc/quaternion.hpp>
#include "ChainDynamics.inl"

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
            sectionPrimitiveVectors.clear();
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
        decltype(sectionPrimitiveVectors) overrides;
        for (const auto& [section, transforms] : sectionTransforms) { overrides.emplace(section, primitiveVectors); }
        PrimitiveVectors authored;
        if (!animationTransforms.empty()) { authored = primitiveVectors; }
        for (std::size_t i = 0; i < inputJoints.size(); ++i)
        {
            const auto [joint, position] = inputJoints[i];
            const auto value = [&](const auto& transforms) {
                return position ? glm::vec4(glm::vec3(transforms[joint][3]), 1.f)
                                : RotationVector(glm::mat3(transforms[joint] * bones[joint].inverseBind));
            };
            auto& current = primitiveVectors[i].second;
            const auto solved = value(modelTransforms);
            if (current != solved) { current = solved; changed = true; }
            for (const auto& [section, transforms] : sectionTransforms)
            { overrides.at(section)[i].second = value(transforms); }
            if (!authored.empty()) { authored[i].second = value(animationTransforms); }
        }
        if (!authored.empty())
        {
            for (const auto& [section, weight] : sectionMotionWeights)
            {
                auto& vectors = overrides.try_emplace(section, primitiveVectors).first->second;
                if (weight == 0.f) { vectors = authored; continue; }
                for (std::size_t i = 0; i < inputJoints.size(); ++i)
                {
                    const auto a = authored[i].second;
                    auto& b = vectors[i].second;
                    if (a == b) { continue; }
                    if (inputJoints[i].position) { b = glm::mix(a, b, weight); }
                    // Unit quaternion inputs use the short arc even across a sign flip.
                    else { b = glm::normalize(glm::mix(a, glm::dot(a, b) < 0.f ? -b : b, weight)); }
                }
            }
        }
        if (overrides != sectionPrimitiveVectors)
        {
            sectionPrimitiveVectors = std::move(overrides);
            changed = true;
        }
        return changed;
    }

    void SkeletalMeshPose::CommitVertexOverrides(std::vector<std::uint32_t>& changed, std::vector<std::uint32_t>& dirty)
    {
        if (dirty.empty()) { return; }
        std::sort(dirty.begin(), dirty.end());
        dirty.erase(std::unique(dirty.begin(), dirty.end()), dirty.end());
        for (const auto i : dirty)
        {
            auto& box = blockBounds[i];
            const auto range = asset->skin->blocks[i];
            box.minimum = box.maximum = vertices[range.first].position;
            for (auto v = range.first + 1; v < range.first + range.count; ++v)
            {
                const auto p = vertices[v].position;
                box.minimum = glm::min(box.minimum, p);
                box.maximum = glm::max(box.maximum, p);
            }
        }
        const auto merge = [&](auto& blocks) {
            blocks.insert(blocks.end(), dirty.begin(), dirty.end());
            std::sort(blocks.begin(), blocks.end());
            blocks.erase(std::unique(blocks.begin(), blocks.end()), blocks.end());
        };
        merge(clothBlocks);
        merge(changed);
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
        const auto clip = player ? player->clip : nullptr;
        const float seconds = player ? player->seconds : 0.f;
        struct Motion
        {
            const SecondaryMotionInstance* solved;
            SecondaryMotionInstance* baked;
            std::uint64_t cache;
            std::uint64_t hair;
            bool Active() const { return solved || cache || hair; }
            bool Masked() const { return hair || (cache && !baked->binding.garmentReplaced.empty()); }
            bool NeedsSample() const
            { return !solved || Masked() || !solved->binding.hairMask.empty() || !solved->binding.hairWeights.empty(); }
            std::uint64_t Revision() const { return solved ? solved->revision : 0; }
        };
        // Bakes sample the requested time even while paused or after a seek.
        const auto resolve = [&](std::uint32_t section, const SecondaryMotionSettings& settings) {
            auto* baked = player && settings.garment == GarmentMode::Baked ? GarmentSource(source, section) : nullptr;
            const auto revision = baked ? baked->garment.SampleCache(seconds) : 0;
            std::uint64_t hair=0;
            if (player && settings.enabled && settings.hair.enabled && settings.hairPhysics.solver==HairSolver::Baked)
            {
                if (!baked)
                {
                    const auto it=assetManager.GetMeshes().find(component->asset);
                    if (it!=assetManager.GetMeshes().end() && it->second.skin)
                    { baked=&BindMotion(source,*component,it->second,player,section); }
                }
                if (baked) { hair=baked->hair.Sample(seconds); }
            }
            return Motion{GetMotionPose(source, *component, player, section), baked, revision, hair};
        };
        const auto base = resolve(MeshComponent::AllSections, component->secondaryMotion);
        std::map<std::uint32_t, Motion> local;
        decltype(SkeletalMeshPose::sectionRevisions) revisions;
        std::map<std::uint32_t, float> weights;
        bool needSample = base.NeedsSample();
        if (source == entity)
        {
            for (const auto& [surface, physics] : component->sectionPhysics)
            {
                if (surface >= asset.sections.size()) { continue; }
                const auto motion = resolve(surface, physics.settings);
                if (motion.Active())
                {
                    local.emplace(surface, motion);
                    needSample |= motion.NeedsSample();
                }
                for (const auto index : {surface, physics.outline})
                {
                    if (index >= asset.sections.size()) { continue; }
                    if (motion.Active()) { revisions[index] = {motion.Revision(), motion.cache, motion.hair}; }
                    // Disabled, warming up, or missing a bake. Never leak the inherited solver here.
                    else if (base.Active()) { weights[index] = 0.f; }
                }
            }
        }
        if (!base.Active() && local.empty() && !player && component->boneRotations.empty() &&
            owner->bonePositionInputs.empty() && !ChainDynamics::Enabled(*owner)) { return nullptr; }
        // A follower can be sampled before its leader. Prepare current
        // contact fields once through the normal pose cache in either order.
        const SecondaryMotionInstance* followerSource=nullptr;
        if (source!=entity && base.solved && IsLiveHair(base.solved->settings.hairPhysics.solver)
            && base.solved->binding.HasHairFollower(asset)
            && registry.GetWorldTransform(source)==registry.GetWorldTransform(entity))
        {
            const auto leader=assetManager.GetMeshes().find(component->asset);
            if (leader!=assetManager.GetMeshes().end() && GetPose(source,leader->second))
            { followerSource=base.solved; }
        }
        auto& cached = poses[entity];
        if (!cached || cached->asset != &asset) { cached = std::make_unique<SkeletalMeshPose>(); }
        std::vector<std::uint32_t> debugOwners;
        if (source==entity)
        {
            if (base.Active() && component->secondaryMotion.collisionDebug) { debugOwners.push_back(MeshComponent::AllSections); }
            for (const auto& [surface,motion] : local)
            {
                if (component->PhysicsSettings(surface).collisionDebug) { debugOwners.push_back(surface); }
            }
        }
        const auto inspect=[&]() {
            cached->clothContacts.clear();
            for (const auto key : debugOwners)
            {
                const auto& motion=key==MeshComponent::AllSections ? base : local.at(key);
                const auto* state=motion.solved ? motion.solved : motion.baked;
                if (state && state->binding.garment && state->garment.Ready())
                { state->binding.garment->InspectContacts(*cached,*component,key); }
            }
            cached->collisionDebugOwners=std::move(debugOwners);
        };
        const auto* chainProfile = entity == source && owner->secondaryMotion.enabled && owner->secondaryMotion.chainDynamics
                                 ? GetSectionPhysicsProfile(entity, MeshComponent::AllSections) : nullptr;
        const bool linksChanged = cached->chains.Configure(asset, *owner, chainProfile);
        if (base.Active() || !local.empty() || cached->chains.Active())
        {
            // Followers use their own draw indices. Ignore sections removed by asset reimports.
            for (const auto& [index, weight] : owner->sectionMotionWeights)
            {
                if (index < asset.sections.size() && weight >= 0.f && weight < 1.f) { weights.emplace(index, weight); }
            }
            for (auto index : owner->animationOnlySections)
            {
                if (index < asset.sections.size()) { weights[index] = 0.f; }
            }
        }
        const bool advanceStatic = !player && cached->chains.Active() && cached->chainTime != worldTimeSeconds;
        if (!linksChanged && !advanceStatic && cached->asset == &asset && cached->rotations == component->boneRotations &&
            cached->sampledClip == clip && cached->sampleTime == seconds && cached->motionRevision == base.Revision() &&
            cached->garmentRevision == base.cache && cached->hairRevision == base.hair &&
            cached->sectionMotionWeights == weights &&
            cached->sectionRevisions == revisions)
        {
            // Enabling inspection while paused must not advance the cloth.
            if (cached->collisionDebugOwners!=debugOwners) { inspect(); }
            cached->UpdateBoneInputs(*owner, false);
            return cached.get();
        }
        const auto& skin = *asset.skin;
        std::vector<BonePose> sampled;
        if (clip && (needSample || !weights.empty()) && !cached->sampler.Sample(*clip, seconds, sampled))
        { return nullptr; }
        const bool constraintsBaked = clip && clip->HasBakedConstraints();
        const auto morphs = clip ? clip->SampleMorphs(skin.morphNames, seconds) : std::vector<float>{};
        const auto start = std::chrono::steady_clock::now();
        const auto deform = [&](SkeletalMeshPose& target, const Motion& motion, std::vector<std::uint32_t>& dirty) {
            const auto* solved = motion.solved;
            std::vector<BonePose> next;
            if (solved) { next = solved->finalPose; }
            if (motion.Masked())
            {
                auto masked = sampled;
                const auto& binding = motion.baked->binding;
                if (motion.cache) { for (auto j : binding.garmentReplaced) { masked[j]={}; } }
                if (motion.hair) { for (auto j : binding.hairReplaced) { masked[j]={}; } }
                auto pose = skin.ComposePose(masked, component->boneRotations, constraintsBaked);
                if (pose.empty()) { pose.resize(skin.skeleton.bones.size()); }
                if (!solved) { next = std::move(pose); }
                else
                {
                    if (motion.cache) { for (auto j : binding.garmentReplaced) { next[j]=pose[j]; } }
                    if (motion.hair) { for (auto j : binding.hairReplaced) { next[j]=pose[j]; } }
                }
                if (motion.hair) { motion.baked->hair.Apply(next); }
            }
            else if (!solved) { next = skin.ComposePose(sampled, component->boneRotations, constraintsBaked); }

            target.asset = &asset;
            skin.UpdateLocalPose(target.localPose, next, target.vertices, target.blockBounds, dirty,
                                 &target.modelTransforms, target.morphWeights, morphs, &target.clothBlocks);
            target.clothBlocks.clear();
            target.localPose = std::move(next);
            target.morphWeights = morphs;
            if (entity != source) { return; }
            if (solved && solved->trainSeeded && solved->nearBlend > 0.f && solved->fade > 0.f)
            {
                const float blend = solved->fade * solved->nearBlend;
                if (solved->binding.garment) { solved->garment.Apply(target, dirty, blend); }
                else { solved->binding.train.Apply(target, dirty, blend); }
            }
            if (motion.cache) { motion.baked->garment.Apply(target, dirty, 1.f); }
            if (solved && !solved->cleanGlobals.empty() && solved->fade > 0.f)
            { solved->solver.ApplyTissue(target, solved->cleanGlobals, solved->fade, dirty); }
            const auto* hairOwner = motion.hair ? motion.baked : solved;
            if (hairOwner && !hairOwner->binding.hairWeights.empty() &&
                (motion.hair || hairOwner->settings.hairPhysics.solver!=HairSolver::Baked))
            {
                // Re-skin just the painted corners against the unsimulated
                // guide pose. Keep parent motion and manual edits. Replace
                // must not reintroduce the clip's hair keys at weight zero.
                const auto& binding=hairOwner->binding;
                auto clean=sampled;
                if (!clean.empty()) { for (auto j : binding.hairReplaced) { clean[j]={}; } }
                auto sourcePose=skin.ComposePose(clean,component->boneRotations,constraintsBaked);
                auto reference=target.localPose;
                if (!reference.empty())
                {
                    for (const auto& chain : binding.rig.chains)
                    {
                        for (auto j : chain.joints) { reference[j]=sourcePose.empty() ? BonePose{} : sourcePose[j]; }
                    }
                }
                std::vector<glm::mat4> transforms;
                auto blocks=skin.OverwriteVertices(reference,morphs,binding.hairWeights,target.vertices,transforms);
                target.CommitVertexOverrides(dirty,blocks);
            }
            if (hairOwner && !hairOwner->binding.hairMask.empty())
            {
                // A fractional pin can be much smaller than a bone span. Re-skin
                // the affected corners in the original animation, including SDEF.
                std::vector<glm::mat4> authoredTransforms;
                auto authored = skin.ComposePose(sampled, component->boneRotations, constraintsBaked);
                auto blocks = skin.OverwriteVertices(authored, morphs, hairOwner->binding.hairMask,
                                                      target.vertices, authoredTransforms);
                target.CommitVertexOverrides(dirty, blocks);
            }
        };

        cached->motionRevision = base.Revision();
        cached->garmentRevision = base.cache;
        cached->hairRevision = base.hair;
        cached->motionEpoch = base.solved ? base.solved->epoch : 0;
        cached->sectionRevisions = std::move(revisions);
        cached->sectionTransforms.clear();
        std::vector<std::uint32_t> changed, dirty;
        deform(*cached, base, changed);
        // A shared skeleton can drive several materials. Evaluate each independent
        // solution against the same clean clip and copy only its own draw corners.
        if (local.empty()) { cached->sectionScratch.reset(); }
        for (const auto& [surface, motion] : local)
        {
            if (!cached->sectionScratch) { cached->sectionScratch = std::make_unique<SkeletalMeshPose>(); }
            auto& scratch = *cached->sectionScratch;
            std::vector<std::uint32_t> scratchBlocks;
            deform(scratch, motion, scratchBlocks);
            if (motion.solved) { cached->motionEpoch = (std::max)(cached->motionEpoch, motion.solved->epoch); }
            for (const auto index : {surface, component->sectionPhysics.at(surface).outline})
            {
                if (index >= asset.sections.size()) { continue; }
                cached->sectionTransforms.emplace(index, scratch.modelTransforms);
                const auto& part = asset.sections[index];
                if (!part.vertexCount) { continue; }
                std::copy_n(scratch.vertices.begin() + part.firstVertex, part.vertexCount,
                            cached->vertices.begin() + part.firstVertex);
                const auto last = (part.firstVertex + part.vertexCount - 1) / MeshSkinning::VerticesPerBlock;
                for (auto block = part.firstVertex / MeshSkinning::VerticesPerBlock; block <= last; ++block)
                { dirty.push_back(block); }
            }
        }
        // Resolve skin and its close-fitting layers only after independent
        // sections have been composed. A local body edit can drive several
        // draws, but must never be added on top of the inherited simulation.
        if (entity == source)
        {
            const auto apply = [&](const Motion& motion, std::uint32_t key) {
                if (const auto* s = motion.solved) { s->fitted.Apply(*cached, s->fade, dirty, *component, key); }
            };
            apply(base, MeshComponent::AllSections);
            for (const auto& [surface, motion] : local) { apply(motion, surface); }
            // Resolve the residual gap on the assembled render surfaces. The
            // collider includes independent section poses and tissue motion.
            // Apply the user's final animation/physics mix only afterwards.
            const auto contact = [&](const Motion& motion, std::uint32_t key) {
                const auto* s = motion.solved;
                if (s && s->binding.garment && s->trainSeeded && s->garment.Ready())
                {
                    s->binding.garment->ResolveContacts(*cached, *component, key, s->fade*s->nearBlend, dirty,
                                                        s->binding.rig.touches);
                }
            };
            contact(base, MeshComponent::AllSections);
            for (const auto& [surface, motion] : local) { contact(motion, surface); }
            // The garment pass treats short rigid ornaments independently.
            // Reconcile linked pieces after the last skin contact.
            if (const auto* s=base.solved)
            { s->fitted.ResolveLinks(*cached,s->fade*s->nearBlend,dirty,*component,MeshComponent::AllSections); }
            const auto hairContact = [&](const Motion& motion, std::uint32_t key) {
                const auto* s=motion.hair ? motion.baked : motion.solved;
                if (s && (motion.hair || IsLiveHair(s->settings.hairPhysics.solver)))
                {
                    // This pose already includes the fade-in. Scaling a newly
                    // measured penetration again would leave the fringe inside
                    // the face for the first frames of playback.
                    const bool leaving=!motion.hair && s->debug.quality==MotionQuality::Far;
                    s->binding.ResolveHair(*cached,*component,key,leaving ? s->fade : 1.f,dirty);
                }
            };
            hairContact(base, MeshComponent::AllSections);
            for (const auto& [surface, motion] : local) { hairContact(motion,surface); }
        }
        if (cached->chains.Active())
        {
            // Use the same timeline as the source animation. Redraws, seeking
            // and changing the clip must never inject extra simulation steps.
            float dt = -1.f;
            if (player && clip == cached->sampledClip && cached->rotations == component->boneRotations)
            {
                if (seconds == cached->sampleTime) { dt = 0.f; }
                else if (player->advanced && player->tickStart == cached->sampleTime)
                { dt = seconds - player->tickStart; }
            }
            else if (!player && !cached->sampledClip) { dt = float(worldTimeSeconds - cached->chainTime); }
            cached->chains.Apply(*cached, registry.GetWorldTransform(entity), dt, dirty);
            cached->chainTime = worldTimeSeconds;
        }
        // Apply each draw's animation weight last, including on local simulations.
        if (!weights.empty())
        {
            std::vector<MeshSkinning::SectionRange> ranges;
            for (const auto& [index, weight] : weights)
            {
                const auto& part = asset.sections[index];
                ranges.push_back({part.firstVertex, part.vertexCount, weight});
            }
            auto authored = skin.ComposePose(sampled, component->boneRotations, constraintsBaked);
            auto blocks = skin.OverwriteVertices(authored, morphs, std::move(ranges), cached->vertices, cached->animationTransforms);
            dirty.insert(dirty.end(), blocks.begin(), blocks.end());
        }
        else { cached->animationTransforms.clear(); }
        if (entity == source)
        {
            const auto sync = [&](const Motion& motion, std::uint32_t key) {
                const auto* s=motion.hair ? motion.baked : motion.solved;
                if (s) { s->binding.SyncHairLayers(*cached,*component,key,dirty); }
            };
            sync(base,MeshComponent::AllSections);
            for (const auto& [surface,motion] : local) { sync(motion,surface); }
        }
        else if (followerSource)
        {
            const bool leaving=followerSource->debug.quality==MotionQuality::Far;
            followerSource->binding.ResolveHairFollower(*cached,leaving ? followerSource->fade : 1.f,dirty);
        }
        inspect();
        cached->CommitVertexOverrides(changed, dirty);
        cached->skinMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        cached->dirtyBlocks = changed.size();
        cached->uploadBytes = 0;
        cached->sampledClip = clip;
        cached->sampleTime = seconds;
        cached->rotations = component->boneRotations;
        cached->sectionMotionWeights = std::move(weights);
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

    PoseStats World::GetPoseStats(SceneEntity entity) const
    {
        const auto it = poses.find(entity);
        if (it == poses.end()) { return {}; }
        const auto& p = *it->second;
        return {p.dirtyBlocks, p.uploadBytes, p.skinMs};
    }

    SkeletonPoseView World::GetSkeletonPose(SceneEntity entity) const
    {
        const SkeletalMeshComponent* component = GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity);
        if (!component) { return {}; }
        const MeshAssetMap::const_iterator asset = assetManager.GetMeshes().find(component->asset);
        if (asset == assetManager.GetMeshes().end() || !asset->second.skin) { return {}; }
        const MeshSkinning& skin = *asset->second.skin;
        const SkeletalMeshPose* pose = GetPose(entity, asset->second);
        return {&skin.skeleton.bones, pose ? &pose->modelTransforms : &skin.referenceGlobals,
                pose ? &pose->vertices : &skin.referenceVertices,
                pose && !pose->collisionDebugOwners.empty() ? &pose->clothContacts : nullptr};
    }
}
