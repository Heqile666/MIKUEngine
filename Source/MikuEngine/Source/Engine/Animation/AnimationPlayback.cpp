#include "mikupch.h"
#include "Engine/World/World.h"
#include <algorithm>
#include <cmath>

namespace MIKU
{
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
        const MeshAssetMap::const_iterator mesh = assetManager.GetMeshes().find(rig->asset);
        if (mesh == assetManager.GetMeshes().end() || !mesh->second.skin) { return nullptr; }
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
        const MeshAssetMap::const_iterator mesh = rig ? assetManager.GetMeshes().find(rig->asset) : assetManager.GetMeshes().end();
        if (mesh == assetManager.GetMeshes().end() || !mesh->second.skin) { return Log::Error("Select a skeletal mesh to preview an animation", error); }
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
        if (player && std::isfinite(seconds))
        {
            player->seconds = std::clamp(seconds, 0.f, player->clip->Duration());
            if (GetPoseSource(entity) == entity) { SeekMotion(entity); }
        }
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
            if (!GetEntityRegistry().IsLevelVisible(GetEntityRegistry().GetLevelId(entity))) { continue; }
            if (GetPoseSource(entity) != entity) { continue; }
            AnimationPlayer* player = ResolvePlayer(entity);
            if (!player) { continue; }
            player->tickStart = player->seconds;
            player->advanced = player->playing;
            if (!player->playing) { continue; }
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
