#pragma once
#include "Subsystem.h"
#include "Foundation/FrameConfig.h"
#include <filesystem>

namespace MIKU
{
    enum class RenderValidationMode { Disabled, Cpu, CpuAndGpu };

    class MikuEngine
    {
    public:
        static MikuEngine* GetInstance() { return Instance; }
        ~MikuEngine();
        MikuEngine(const MikuEngine&) = delete;
        MikuEngine& operator=(const MikuEngine&) = delete;
        // Tick opens the next frame. Call EndFrame after the last submission and any Present.
        bool Tick(float deltaTimeInSeconds);
        bool EndFrame();
        template<class T> T* GetSubsystem() const { return subsystemRegistry.GetSubsystem<T>(); }
    private:
        friend bool InitializeEngine(const std::filesystem::path&, RenderValidationMode, uint32, const std::filesystem::path&);
        MikuEngine() = default;
        bool RegisterAndInitializeSubsystems(const std::filesystem::path& shaderDirectory, RenderValidationMode validation,
                                             uint32 framesInFlight, const std::filesystem::path& pipelineCacheDirectory);
        static MikuEngine* Instance;
        SubsystemRegistry subsystemRegistry;
    };
    bool InitializeEngine(const std::filesystem::path& shaderDirectory, bool debugLayer = true,
                          uint32 framesInFlight = DefaultFramesInFlight);
    bool InitializeEngine(const std::filesystem::path& shaderDirectory, RenderValidationMode validation,
                          uint32 framesInFlight = DefaultFramesInFlight, const std::filesystem::path& pipelineCacheDirectory = {});
    void ShutdownEngine();
}
