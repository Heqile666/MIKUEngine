#include "mikupch.h"
#include "World.h"
#include "Engine/AssetManagement/SkeletonAsset.h"
#include "Engine/Project/ProjectDescriptor.h"
#include <algorithm>
#include <cmath>

namespace MIKU
{
    namespace
    {
        bool ReadReferencedSkeleton(const std::filesystem::path& root, const std::string& key,
                                    SkeletonAsset& skeleton, std::string* error)
        {
            const std::filesystem::path relative = std::filesystem::u8path(key);
            if (root.empty() || !IsValidAssetKey(key) ||
                !AssetFileExtensions::Equals(relative.extension().u8string(), AssetFileExtensions::Skeleton))
            { return Log::Error("Invalid or unresolved animation skeleton: " + key, error); }
            std::error_code ec;
            const std::filesystem::path file = std::filesystem::weakly_canonical(root / relative, ec);
            const std::string resolved = file.lexically_relative(root).generic_u8string();
            if (ec || resolved.empty() || !IsValidAssetKey(resolved))
            { return Log::Error("Skeleton path is outside Content: " + key, error); }
            return skeleton.Load(file, error);
        }

        std::string CheckReferenceTracks(const AnimationClip& clip, const SkeletonAsset& reference)
        {
            for (const BoneTrack& track : clip.tracks)
            {
                if (!reference.bones.count(track.bone)) { return "Animation track is missing from its source skeleton: " + track.bone; }
            }
            return {};
        }

        bool CheckAnimationFileReference(const std::filesystem::path& file, const AnimationClip& clip, std::string* error)
        {
            if (clip.skeletonAsset.empty()) { return true; }
            const std::optional<ProjectDescriptor> project = ProjectDescriptor::FindOwner(file.parent_path());
            if (!project) { return Log::Error("Cannot resolve the animation's project: " + file.u8string(), error); }
            SkeletonAsset skeleton;
            if (!ReadReferencedSkeleton(project->contentDirectory, clip.skeletonAsset, skeleton, error)) { return false; }
            const std::string reason = CheckReferenceTracks(clip, skeleton);
            return reason.empty() || Log::Error(reason, error);
        }
    }

    bool World::IsAnimationCompatible(const std::string& meshKey, const AnimationClip& clip, std::string* error) const
    {
        const MeshAssetMap::const_iterator mesh = sceneAssets.meshes.find(meshKey);
        const std::string reason = mesh == sceneAssets.meshes.end() ? "Unknown mesh asset: " + meshKey : AnimationCompatibilityError(mesh->second, clip);
        if (error) { *error = reason; }
        return reason.empty();
    }

    std::string World::AnimationCompatibilityError(const MeshAsset& mesh, const AnimationClip& clip, bool reload) const
    {
        if (!mesh.skin) { return "An animation requires a skeletal mesh"; }
        SkeletonAsset loaded;
        const SkeletonAsset* reference = nullptr;
        if (!clip.skeletonAsset.empty())
        {
            if (!reload && clip.skeletonAsset == mesh.info.skeletonAsset) { reference = mesh.sharedSkeleton.get(); }
            if (!reference)
            {
                std::string reason;
                if (!ReadReferencedSkeleton(mesh.contentRoot, clip.skeletonAsset, loaded, &reason)) { return reason; }
                reason = loaded.CompatibilityError(mesh.skin->skeleton);
                if (!reason.empty()) { return reason; }
                reference = &loaded;
            }
            return CheckReferenceTracks(clip, *reference);
        }
        for (const BoneTrack& track : clip.tracks)
        {
            if (std::find(mesh.info.boneNames.begin(), mesh.info.boneNames.end(), track.bone) == mesh.info.boneNames.end())
            { return "Animation bone is missing from the target skeleton: " + track.bone; }
        }
        return {};
    }

    std::shared_ptr<const CompiledAnimation> World::CompileClip(const MeshAsset& mesh, const AnimationClip& source,
                                                                bool preview, std::string* error) const
    {
        const std::string reason = AnimationCompatibilityError(mesh, source, !preview);
        if (!reason.empty()) { Log::Error(reason, error); return nullptr; }
        if (preview) { return CompiledAnimation::Build(source, mesh.info.boneNames, error); }
        return CompiledAnimation::BuildCached(source, mesh.info.boneNames, animationCacheDirectory, error);
    }

    bool World::LoadAnimationClip(const std::filesystem::path& file, const std::string& key, std::string* error)
    {
        if (!IsValidAnimationAssetKey(key)) { return Log::Error("Invalid animation asset key: " + key, error); }
        if (HasAnimationClip(key)) { return true; }
        AnimationClip source;
        if (!source.Load(file, error) || !CheckAnimationFileReference(file, source, error)) { return false; }
        animationClips.emplace(key, std::move(source));
        return true;
    }

    std::shared_ptr<const CompiledAnimation> World::BindClip(const MeshAsset& mesh, const std::string& key, std::string* error) const
    {
        const MeshAsset::ClipBindings::const_iterator binding = mesh.animations.find(key);
        if (binding != mesh.animations.end()) { return binding->second; }
        const std::map<std::string, AnimationClip>::const_iterator source = animationClips.find(key);
        if (source == animationClips.end())
        {
            Log::Error("Unknown animation clip: " + key, error);
            return nullptr;
        }
        std::shared_ptr<const CompiledAnimation> clip = CompileClip(mesh, source->second, false, error);
        if (clip) { mesh.animations.emplace(key, clip); }
        return clip;
    }

    bool World::RegisterAnimationClip(const std::string& meshKey, const std::string& clipKey, const AnimationClip& source,
                                      std::string* error)
    {
        const MeshAssetMap::iterator target = sceneAssets.meshes.find(meshKey);
        if (target == sceneAssets.meshes.end() || !target->second.skin) { return Log::Error("Select a skeletal mesh for the animation", error); }
        return UpdateClipBindings(&target->second, clipKey, source, nullptr, error);
    }

    bool World::SaveAnimationClip(const std::filesystem::path& file, const std::string& meshKey, const std::string& clipKey,
                                  const AnimationClip& source, std::string* error)
    {
        const MeshAssetMap::const_iterator target = sceneAssets.meshes.find(meshKey);
        if (target == sceneAssets.meshes.end() || !target->second.skin) { return Log::Error("The target skeleton is unavailable", error); }
        if (source.skeletonAsset.empty() && !target->second.info.skeletonAsset.empty())
        {
            AnimationClip bound = source;
            bound.skeletonAsset = target->second.info.skeletonAsset;
            return UpdateClipBindings(&target->second, clipKey, bound, &file, error);
        }
        return UpdateClipBindings(&target->second, clipKey, source, &file, error);
    }

    bool World::SaveImportedAnimationClip(const std::filesystem::path& file, const std::string& clipKey,
                                          const AnimationClip& source, std::string* error)
    {
        return CheckAnimationFileReference(file, source, error) && UpdateClipBindings(nullptr, clipKey, source, &file, error);
    }

    bool World::ReloadAnimationClip(const std::filesystem::path& file, const std::string& key, std::string* error)
    {
        if (!IsValidAnimationAssetKey(key)) { return Log::Error("Invalid animation asset key: " + key, error); }
        AnimationClip source;
        return source.Load(file, error) && CheckAnimationFileReference(file, source, error) &&
               UpdateClipBindings(nullptr, key, source, nullptr, error);
    }

    bool World::UpdateClipBindings(const MeshAsset* target, const std::string& clipKey, const AnimationClip& source,
                                   const std::filesystem::path* destination, std::string* error)
    {
        if (!IsValidAnimationAssetKey(clipKey)) { return Log::Error("Invalid animation asset key: " + clipKey, error); }
        // Reimport is atomic across all skeletons currently bound to this clip.
        std::map<MeshAsset*, std::shared_ptr<const CompiledAnimation>> bindings;
        for (MeshAssetMap::value_type& asset : sceneAssets.meshes)
        {
            MeshAsset& mesh = asset.second;
            if (&mesh != target && !mesh.animations.count(clipKey)) { continue; }
            std::shared_ptr<const CompiledAnimation> clip = CompileClip(mesh, source, false, error);
            if (!clip) { return false; }
            bindings.emplace(&mesh, std::move(clip));
        }
        if (destination && !source.Save(*destination, error)) { return false; }
        animationClips.insert_or_assign(clipKey, source);
        for (const std::pair<MeshAsset* const, std::shared_ptr<const CompiledAnimation>>& binding : bindings)
        { binding.first->animations.insert_or_assign(clipKey, binding.second); }
        return true;
    }

    std::vector<std::string> World::GetAnimationClipKeys() const
    {
        std::vector<std::string> keys;
        for (const std::pair<const std::string, AnimationClip>& entry : animationClips) { keys.push_back(entry.first); }
        return keys;
    }

    void World::DiscardUnusedAnimationClip(const std::string& key)
    {
        for (SceneEntity entity : GetEntityRegistry().GetEntities())
        {
            const SkeletalMeshComponent* mesh = GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity);
            if (mesh && mesh->animationClip == key) { return; }
        }
        for (MeshAssetMap::value_type& mesh : sceneAssets.meshes) { mesh.second.animations.erase(key); }
        animationClips.erase(key);
    }

    World::AnimationPlayer* World::ResolvePlayer(SceneEntity entity) const
    {
        const SkeletalMeshComponent* rig = GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity);
        std::map<SceneEntity, AnimationPlayer>::iterator current = players.find(entity);
        const bool sameBinding = rig && current != players.end() && current->second.meshKey == rig->asset &&
                                 current->second.clipKey == rig->animationClip;
        if (sameBinding && current->second.preview) { return &current->second; }
        if (!rig || rig->animationClip.empty())
        {
            if (current != players.end()) { players.erase(current); }
            return nullptr;
        }
        if (!sameBinding && current != players.end()) { players.erase(current); }
        const MeshAssetMap::const_iterator mesh = sceneAssets.meshes.find(rig->asset);
        if (mesh == sceneAssets.meshes.end() || !mesh->second.skin) { return nullptr; }
        const std::shared_ptr<const CompiledAnimation> clip = BindClip(mesh->second, rig->animationClip);
        if (!clip) { return nullptr; }
        AnimationPlayer& player = players[entity];
        if (!sameBinding) { player = {rig->asset, rig->animationClip, clip, false, rig->animationAutoPlay, 0.f, std::nullopt}; }
        else if (player.clip != clip)
        {
            player.clip = clip;
            player.seconds = (std::min)(player.seconds, clip->Duration());
        }
        return &player;
    }

    bool World::PreviewAnimationClip(SceneEntity entity, const AnimationClip& source, std::string* error)
    {
        const SkeletalMeshComponent* rig = GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity);
        const MeshAssetMap::const_iterator mesh = rig ? sceneAssets.meshes.find(rig->asset) : sceneAssets.meshes.end();
        if (mesh == sceneAssets.meshes.end() || !mesh->second.skin) { return Log::Error("Select a skeletal mesh to preview an animation", error); }
        std::shared_ptr<const CompiledAnimation> clip = CompileClip(mesh->second, source, true, error);
        if (!clip) { return false; }
        const AnimationPlayer* old = ResolvePlayer(entity);
        const float time = old ? (std::min)(old->seconds, clip->Duration()) : 0.f;
        const bool playing = old && old->playing;
        const std::optional<bool> loop = old && old->preview ? old->previewLoop : std::nullopt;
        players[entity] = {rig->asset, rig->animationClip, std::move(clip), true, playing, time, loop};
        return true;
    }

    void World::SetAnimationPreviewLoop(SceneEntity entity, bool loop)
    {
        AnimationPlayer* player = ResolvePlayer(entity);
        if (player && player->preview) { player->previewLoop = loop; }
    }

    void World::ClearAnimationPreview(SceneEntity entity)
    {
        const std::map<SceneEntity, AnimationPlayer>::iterator player = players.find(entity);
        if (player == players.end() || !player->second.preview) { return; }
        player->second.preview = false;
        player->second.previewLoop.reset();
        ResolvePlayer(entity);
    }

    void World::SetAnimationTime(SceneEntity entity, float seconds)
    {
        AnimationPlayer* player = ResolvePlayer(entity);
        if (player && std::isfinite(seconds)) { player->seconds = std::clamp(seconds, 0.f, player->clip->Duration()); }
    }

    void World::SetAnimationPlaying(SceneEntity entity, bool playing)
    {
        AnimationPlayer* player = ResolvePlayer(entity);
        if (!player) { return; }
        if (playing && player->seconds >= player->clip->Duration()) { player->seconds = 0.f; }
        player->playing = playing;
    }

    float World::GetAnimationTime(SceneEntity entity) const
    {
        const AnimationPlayer* player = ResolvePlayer(entity);
        return player ? player->seconds : 0.f;
    }

    bool World::IsAnimationPlaying(SceneEntity entity) const
    {
        const AnimationPlayer* player = ResolvePlayer(entity);
        return player && player->playing;
    }

    const CompiledAnimation* World::GetBoundAnimation(SceneEntity entity) const
    {
        const AnimationPlayer* player = ResolvePlayer(entity);
        return player ? player->clip.get() : nullptr;
    }

    void World::AdvanceAnimations(float deltaSeconds)
    {
        if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.f) { return; }
        for (std::map<SceneEntity, AnimationPlayer>::iterator it = players.begin(); it != players.end();)
        {
            if (!GetEntityRegistry().TryGet<SkeletalMeshComponent>(it->first)) { it = players.erase(it); }
            else { ++it; }
        }
        for (SceneEntity entity : GetEntityRegistry().GetEntities())
        {
            AnimationPlayer* player = ResolvePlayer(entity);
            if (!player || !player->playing) { continue; }
            const float duration = player->clip->Duration();
            const double next = static_cast<double>(player->seconds) + deltaSeconds;
            if (next < duration) { player->seconds = static_cast<float>(next); continue; }
            const bool loop = player->previewLoop.value_or(GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity)->animationLoop);
            if (duration > 0.f && loop)
            { player->seconds = static_cast<float>(std::fmod(next, duration)); }
            else { player->seconds = duration; player->playing = false; }
        }
    }
}
