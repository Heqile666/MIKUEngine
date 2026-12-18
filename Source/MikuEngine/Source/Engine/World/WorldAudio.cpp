#include "mikupch.h"
#include "World.h"
#include <set>

namespace MIKU
{
    void World::BindAudioSources()
    {
        // An entity or component can be deleted while the viewport is paused.
        registry.registry.on_destroy<AudioSourceComponent>().connect<&World::RemoveAudioSource>(*this);
    }

    void World::RemoveAudioSource(entt::registry&, SceneEntity entity)
    {
        audioDevice.Stop(entity);
        audioSources.erase(entity);
    }

    void World::SetAudioContentRoot(const std::filesystem::path& contentRoot)
    {
        if (audioContentRoot == contentRoot) { return; }
        audioDevice.Reset();
        audioSources.clear();
        audioLibraries.clear();
        audioContentRoot = contentRoot;
    }

    std::vector<std::string> World::GetAudioAssetKeys() const
    {
        // Cached libraries can still be reached from undo, including after removing a source.
        std::set<std::string> keys;
        for (const auto& entry : audioLibraries) { keys.insert(entry.first); }
        for (const auto entity : registry.GetEntities())
        {
            const auto* source = registry.TryGet<AudioSourceComponent>(entity);
            if (source && !source->library.empty()) { keys.insert(source->library); }
        }
        return {keys.begin(), keys.end()};
    }

    const AudioLibrary* World::GetAudioLibrary(SceneEntity entity, std::string* error)
    {
        if (error) { error->clear(); }
        const auto* source = registry.TryGet<AudioSourceComponent>(entity);
        if (!source || source->library.empty() || !source->IsValid())
        {
            Log::Error("Assign a valid audio library or WAV clip", error);
            return nullptr;
        }
        const auto cached = audioLibraries.find(source->library);
        if (cached != audioLibraries.end()) { return &cached->second; }
        AudioLibrary library;
        if (!library.Load(audioContentRoot, source->library, error)) { return nullptr; }
        return &audioLibraries.emplace(source->library, std::move(library)).first->second;
    }

    bool World::PlayAudio(SceneEntity entity, std::string* error)
    {
        if (error) { error->clear(); }
        const auto* source = registry.TryGet<AudioSourceComponent>(entity);
        if (!source) { return Log::Error("Entity has no audio source", error); }
        auto& previous = audioSources[entity];
        const bool resume = previous.library == source->library && previous.clip == source->clip &&
            audioDevice.GetPlayback(entity).paused;
        previous = *source;
        if (!source->IsValid() || !registry.IsVisible(entity))
        {
            audioDevice.Stop(entity);
            return Log::Error("Cannot play an invalid or hidden audio source", error);
        }
        if (resume)
        {
            if (!audioDevice.Resume(entity, error)) { return false; }
            audioDevice.Update(entity, source->volume, source->loop);
            return true;
        }

        audioDevice.Stop(entity);
        const auto* library = GetAudioLibrary(entity, error);
        if (!library) { return false; }
        const auto* clip = library->Find(source->clip);
        if (!clip) { return Log::Error("Unknown clip in " + source->library + ": " + source->clip, error); }
        AudioWave wave;
        if (!wave.Load(audioContentRoot, clip->file, error)) { return false; }
        return audioDevice.Play(entity, std::move(wave), source->volume, source->loop, error);
    }

    void World::PauseAudio(SceneEntity entity)
    {
        audioDevice.Pause(entity);
    }

    void World::StopAudio(SceneEntity entity)
    {
        audioDevice.Stop(entity);
        // An explicit stop consumes autoplay even before the world has ticked.
        if (const auto* source = registry.TryGet<AudioSourceComponent>(entity)) { audioSources[entity] = *source; }
    }

    AudioPlayback World::GetAudioPlayback(SceneEntity entity) const
    {
        return audioDevice.GetPlayback(entity);
    }

    void World::UpdateAudio()
    {
        const auto sources = registry.registry.view<const AudioSourceComponent>();
        for (const auto entity : sources)
        {
            const auto& source = sources.get<const AudioSourceComponent>(entity);
            if (!registry.IsVisible(entity) || source.library.empty() || !source.IsValid())
            {
                RemoveAudioSource(registry.registry, entity);
                continue;
            }
            auto& previous = audioSources[entity];
            const bool changed = previous.library != source.library || previous.clip != source.clip;
            const bool start = source.autoplay && (changed || !previous.autoplay);
            if (changed) { audioDevice.Stop(entity); }
            if (start) { PlayAudio(entity); }
            else
            {
                audioDevice.Update(entity, source.volume, source.loop);
                if (!(previous == source)) { previous = source; }
            }
        }
    }
}
