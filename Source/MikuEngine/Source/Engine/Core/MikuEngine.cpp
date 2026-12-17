#include "mikupch.h"
#include "MikuEngine.h"
#include "Engine/AssetManagement/AssetSystem.h"
#include "Rendering/Renderer/Renderer.h"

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
        Renderer* renderer = subsystemRegistry.RegisterSubsystem<Renderer>();
        if (!renderer) { return false; }
        renderer->shaderDirectory = shaderDirectory;
        renderer->pipelineCacheDirectory = pipelineCacheDirectory;
        renderer->enableDebugLayer = validation != RenderValidationMode::Disabled;
        renderer->enableGpuValidation = validation == RenderValidationMode::CpuAndGpu;
        return renderer->Init(framesInFlight);
    }
    bool MikuEngine::BeginFrame()
    {
        return GetSubsystem<Renderer>()->BeginFrame();
    }
    bool MikuEngine::EndFrame()
    {
        return GetSubsystem<Renderer>()->EndFrame();
    }
}
