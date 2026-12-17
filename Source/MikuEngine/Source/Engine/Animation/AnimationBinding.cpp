#include "mikupch.h"
#include "Engine/World/World.h"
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
        const MeshAssetMap::const_iterator mesh = assetManager.GetMeshes().find(meshKey);
        const std::string reason = mesh == assetManager.GetMeshes().end() ? "Unknown mesh asset: " + meshKey : AnimationCompatibilityError(mesh->second, clip);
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
        const MeshAssetMap::const_iterator target = assetManager.GetMeshes().find(meshKey);
        if (target == assetManager.GetMeshes().end() || !target->second.skin) { return Log::Error("Select a skeletal mesh for the animation", error); }
        return UpdateClipBindings(&target->second, clipKey, source, nullptr, error);
    }

    bool World::SaveAnimationClip(const std::filesystem::path& file, const std::string& meshKey, const std::string& clipKey,
                                  const AnimationClip& source, std::string* error)
    {
        const MeshAssetMap::const_iterator target = assetManager.GetMeshes().find(meshKey);
        if (target == assetManager.GetMeshes().end() || !target->second.skin) { return Log::Error("The target skeleton is unavailable", error); }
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
        std::map<const MeshAsset*, std::shared_ptr<const CompiledAnimation>> bindings;
        for (const auto& asset : assetManager.GetMeshes())
        {
            const MeshAsset& mesh = asset.second;
            if (&mesh != target && !mesh.animations.count(clipKey)) { continue; }
            std::shared_ptr<const CompiledAnimation> clip = CompileClip(mesh, source, false, error);
            if (!clip) { return false; }
            bindings.emplace(&mesh, std::move(clip));
        }
        if (destination && !source.Save(*destination, error)) { return false; }
        animationClips.insert_or_assign(clipKey, source);
        for (const auto& [mesh, clip] : bindings) { mesh->animations.insert_or_assign(clipKey, clip); }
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
        for (const auto& mesh : assetManager.GetMeshes()) { mesh.second.animations.erase(key); }
        animationClips.erase(key);
    }
}
