#pragma once

#include "AudioLibrary.h"
#include "Engine/Components/Components.h"
#include <memory>

namespace MIKU
{
    // On-demand, non-spatial voice output. All control operations run on the game thread.
    class AudioDevice
    {
    public:
        AudioDevice();
        ~AudioDevice();
        bool Play(SceneEntity entity, AudioWave wave, float volume, bool loop, std::string* error);
        bool Resume(SceneEntity entity, std::string* error);
        void Pause(SceneEntity entity);
        void Stop(SceneEntity entity);
        void Reset();
        void Update(SceneEntity entity, float volume, bool loop);
        AudioPlayback GetPlayback(SceneEntity entity) const;

    private:
        struct Output;
        std::unique_ptr<Output> output;
    };
}
