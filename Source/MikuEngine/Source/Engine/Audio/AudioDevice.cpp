#include "mikupch.h"
#include "AudioDevice.h"
#include <map>
#include <windows.h>
#include <xaudio2.h>

#pragma comment(lib, "xaudio2.lib")
#pragma comment(lib, "ole32.lib")

namespace MIKU
{
    namespace
    {
        bool AudioError(const char* operation, HRESULT hr, std::string* error)
        {
            std::ostringstream message;
            message << operation << " failed (XAudio2, 0x" << std::hex << static_cast<unsigned long>(hr) << ')';
            return Log::Error(message.str(), error);
        }

        struct Voice
        {
            AudioWave wave;
            IXAudio2SourceVoice* source = nullptr;
            bool paused = false, loop = false;
            float volume = 1.f;

            ~Voice()
            {
                // DestroyVoice waits for outstanding buffer reads before the PCM storage is released.
                if (source) { source->DestroyVoice(); }
            }

            HRESULT Queue(bool repeat)
            {
                XAUDIO2_BUFFER buffer{};
                buffer.Flags = XAUDIO2_END_OF_STREAM;
                buffer.AudioBytes = static_cast<UINT32>(wave.samples.size() * sizeof(std::int16_t));
                buffer.pAudioData = reinterpret_cast<const BYTE*>(wave.samples.data());
                buffer.LoopCount = repeat ? XAUDIO2_LOOP_INFINITE : 0;
                return source->SubmitSourceBuffer(&buffer);
            }
        };
    }

    struct AudioDevice::Output
    {
        bool ownsCom = false;
        IXAudio2* engine = nullptr;
        IXAudio2MasteringVoice* master = nullptr;
        std::map<SceneEntity, std::unique_ptr<Voice>> voices;

        bool Initialize(std::string* error)
        {
            const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
            if (FAILED(com) && com != RPC_E_CHANGED_MODE) { return AudioError("Audio initialization", com, error); }
            ownsCom = SUCCEEDED(com);
            HRESULT hr = XAudio2Create(&engine);
            if (SUCCEEDED(hr)) { hr = engine->CreateMasteringVoice(&master); }
            return SUCCEEDED(hr) || AudioError("Opening the default audio device", hr, error);
        }

        ~Output()
        {
            voices.clear();
            if (master) { master->DestroyVoice(); }
            if (engine) { engine->Release(); }
            if (ownsCom) { CoUninitialize(); }
        }

        Voice* Find(SceneEntity entity) const
        {
            const auto it = voices.find(entity);
            return it == voices.end() ? nullptr : it->second.get();
        }
    };

    AudioDevice::AudioDevice() = default;
    AudioDevice::~AudioDevice() = default;

    bool AudioDevice::Play(SceneEntity entity, AudioWave wave, float volume, bool loop, std::string* error)
    {
        if (!output)
        {
            auto pending = std::make_unique<Output>();
            if (!pending->Initialize(error)) { return false; }
            output = std::move(pending);
        }
        auto voice = std::make_unique<Voice>();
        voice->volume = volume;
        voice->loop = loop;
        voice->wave = std::move(wave);
        WAVEFORMATEX format{};
        format.wFormatTag = WAVE_FORMAT_PCM;
        format.nChannels = voice->wave.channels;
        format.nSamplesPerSec = voice->wave.sampleRate;
        format.wBitsPerSample = 16;
        format.nBlockAlign = format.nChannels * 2;
        format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;
        HRESULT hr = output->engine->CreateSourceVoice(&voice->source, &format);
        if (SUCCEEDED(hr)) { hr = voice->source->SetVolume(volume); }
        if (SUCCEEDED(hr)) { hr = voice->Queue(loop); }
        if (SUCCEEDED(hr)) { hr = voice->source->Start(); }
        if (FAILED(hr)) { return AudioError("Playing the audio clip", hr, error); }
        output->voices[entity] = std::move(voice);
        return true;
    }

    bool AudioDevice::Resume(SceneEntity entity, std::string* error)
    {
        auto* voice = output ? output->Find(entity) : nullptr;
        if (!voice || !voice->paused) { return false; }
        const HRESULT hr = voice->source->Start();
        if (FAILED(hr)) { return AudioError("Resuming the audio clip", hr, error); }
        voice->paused = false;
        return true;
    }

    void AudioDevice::Pause(SceneEntity entity)
    {
        auto* voice = output ? output->Find(entity) : nullptr;
        if (voice && !voice->paused && SUCCEEDED(voice->source->Stop())) { voice->paused = true; }
    }

    void AudioDevice::Stop(SceneEntity entity)
    {
        if (output) { output->voices.erase(entity); }
    }

    void AudioDevice::Reset()
    {
        output.reset();
    }

    void AudioDevice::Update(SceneEntity entity, float volume, bool loop)
    {
        auto* voice = output ? output->Find(entity) : nullptr;
        if (!voice) { return; }
        XAUDIO2_VOICE_STATE state{};
        voice->source->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
        if (!state.BuffersQueued) { Stop(entity); return; }

        if (volume != voice->volume && SUCCEEDED(voice->source->SetVolume(volume))) { voice->volume = volume; }
        // A stopped XAudio2 voice loses its current buffer on FlushSourceBuffers.
        // Apply loop changes on resume so the paused playback position survives edits.
        if (!voice->paused && loop != voice->loop)
        {
            if (loop)
            {
                if (SUCCEEDED(voice->Queue(true))) { voice->loop = true; }
            }
            else
            {
                const auto hr = state.BuffersQueued > 1 ? voice->source->FlushSourceBuffers() : voice->source->ExitLoop();
                if (SUCCEEDED(hr)) { voice->loop = false; }
            }
        }
    }

    AudioPlayback AudioDevice::GetPlayback(SceneEntity entity) const
    {
        const auto* voice = output ? output->Find(entity) : nullptr;
        if (!voice) { return {}; }
        XAUDIO2_VOICE_STATE state{};
        voice->source->GetState(&state);
        if (!state.BuffersQueued) { return {}; }
        const auto frames = voice->wave.Frames();
        const float rate = static_cast<float>(voice->wave.sampleRate);
        return {!voice->paused, voice->paused, static_cast<float>(state.SamplesPlayed % frames) / rate,
                static_cast<float>(frames) / rate};
    }
}
