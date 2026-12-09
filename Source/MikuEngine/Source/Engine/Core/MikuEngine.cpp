#include "mikupch.h"
#include "MikuEngine.h"
#include "AssetSystem.h"
#include "RenderSystem.h"

namespace MIKU
{
    MikuEngine* MikuEngine::Instance = nullptr;
    bool InitializeEngine(const std::filesystem::path& shaderDirectory, bool debugLayer, uint32 framesInFlight)
    {
        const RenderValidationMode mode = debugLayer ? RenderValidationMode::CpuAndGpu : RenderValidationMode::Disabled;
        return InitializeEngine(shaderDirectory, mode, framesInFlight);
    }
    bool InitializeEngine(const std::filesystem::path& shaderDirectory, RenderValidationMode validation, uint32 framesInFlight,
                           const std::filesystem::path& pipelineCacheDirectory)
    {
        if (MikuEngine::Instance) { return Log::Error("Engine already initialized"); }
        std::unique_ptr<MikuEngine> engine = std::unique_ptr<MikuEngine>(new MikuEngine());
        MikuEngine::Instance = engine.get();
        if (!engine->RegisterAndInitializeSubsystems(shaderDirectory, validation, framesInFlight, pipelineCacheDirectory)) { return false; }
        engine.release();
        return true;
    }
    void ShutdownEngine() { delete MikuEngine::GetInstance(); }
    MikuEngine::~MikuEngine()
    {
        subsystemRegistry.Shutdown();
        Instance = nullptr;
    }
    bool MikuEngine::RegisterAndInitializeSubsystems(const std::filesystem::path& shaderDirectory, RenderValidationMode validation,
                                                    uint32 framesInFlight, const std::filesystem::path& pipelineCacheDirectory)
    {
        AssetSystem* assets = subsystemRegistry.RegisterSubsystem<AssetSystem>();
        if (!assets || !assets->Init()) { return false; }
        RenderSystem* renderSystem = subsystemRegistry.RegisterSubsystem<RenderSystem>();
        if (!renderSystem) { return false; }
        renderSystem->shaderDirectory = shaderDirectory;
        renderSystem->pipelineCacheDirectory = pipelineCacheDirectory;
        renderSystem->enableDebugLayer = validation != RenderValidationMode::Disabled;
        renderSystem->enableGpuValidation = validation == RenderValidationMode::CpuAndGpu;
        return renderSystem->Init(framesInFlight);
    }
    bool MikuEngine::Tick(float deltaTimeInSeconds)
    {
        return GetSubsystem<RenderSystem>()->Tick(deltaTimeInSeconds);
    }
    bool MikuEngine::EndFrame()
    {
        return GetSubsystem<RenderSystem>()->EndFrame();
    }
}
