#include "mikupch.h"
#include "RenderSystem.h"
#include "Foundation/Memory/Memory.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/ShaderCollection.h"
#include "Rendering/Renderer/SceneView.h"

namespace MIKU
{
    FrameScheduler::FrameScheduler(uint32 framesInFlight) : completionValues(framesInFlight)
    {
        if (!framesInFlight) { MIKU_CORE_ERROR("At least one frame in flight is required"); }
    }

    bool FrameScheduler::BeginFrame(RenderBackend& backend, uint32& slot)
    {
        // A host may resume after a partially submitted frame or use Tick without an explicit EndFrame.
        if (completionValues.empty() || (frameOpen && !EndFrame(backend))) { return false; }
        const uint64 completion = completionValues[currentSlot];
        if (completion && !backend.IsFrameComplete(completion) && !backend.WaitForFrameCompletion(completion)) { return false; }
        frameOpen = true;
        slot = currentSlot;
        return true;
    }

    bool FrameScheduler::EndFrame(RenderBackend& backend)
    {
        if (!frameOpen) { return Log::Error("EndFrame requires an active frame"); }
        const uint64 fence = backend.SignalFrameCompletion();
        if (!fence) { return false; }
        completionValues[currentSlot] = fence;
        currentSlot = (currentSlot + 1) % static_cast<uint32>(completionValues.size());
        frameOpen = false;
        return true;
    }

    RenderSystem::RenderSystem() = default;
    RenderSystem::~RenderSystem() { Exit(); }
    bool RenderSystem::Init()
    {
        return Init(DefaultFramesInFlight);
    }
    bool RenderSystem::Init(uint32 framesInFlight)
    {
        if (renderBackend) { return Log::Error("RenderSystem already initialized"); }
        if (!framesInFlight) { return Log::Error("At least one frame in flight is required"); }
        frames = FrameScheduler(framesInFlight);
        lastFrameDrawCalls = 0;
        RenderBackendDesc desc{};
        desc.type = RenderBackendType::Direct3D12;
        desc.applicationName = "MIKUEngine";
        desc.engineName = "MIKUEngine";
        desc.enableDebugLayer = enableDebugLayer;
        desc.enableGpuValidation = enableGpuValidation;
        renderBackend = RenderBackendCreateInstance(&desc);
        if (!renderBackend) { return Log::Error("Cannot initialize render backend"); }

        uint32 deviceMask = 0;
        if (!renderBackend->CreateRenderDevices(nullptr, 1, &deviceMask))
        {
            Exit();
            return false;
        }
        frameArenas = std::make_unique<FrameArenaPool>(framesInFlight);
        if (!frameArenas->GetCurrentArena())
        {
            Exit();
            return false;
        }
        shaderLibrary = std::make_unique<ShaderCollection>(renderBackend, shaderDirectory);
        if (!shaderLibrary->GetOrLoadShader(ShaderID::SceneVS) ||
            !shaderLibrary->GetOrLoadShader(ShaderID::ScenePS) ||
            !shaderLibrary->GetOrLoadShader(ShaderID::UnlitPS))
        {
            Exit();
            return false;
        }
        renderGraphResourcePool = std::make_unique<RenderGraphResourcePool>(renderBackend, framesInFlight);
        SetCurrentFrameArena(frameArenas->GetCurrentArena());
        return true;
    }
    void RenderSystem::Exit()
    {
        if (!renderBackend) { return; }
        renderBackend->FlushRenderDevices();
        renderGraphResourcePool.reset();
        SetCurrentFrameArena(nullptr);
        frameArenas.reset();
        shaderLibrary.reset();
        RenderBackendDestroyInstance(renderBackend);
        renderBackend = nullptr;
    }
    bool RenderSystem::Tick(float)
    {
        uint32 slot = 0;
        if (!frames.BeginFrame(*renderBackend, slot)) { return false; }
        LinearArena* arena = frameArenas->BeginFrame(slot);
        if (!arena || !renderGraphResourcePool->BeginFrame(slot)) { return false; }
        SetCurrentFrameArena(arena);
        renderBackend->Tick();
        drawCallsAtFrameStart = renderBackend->GetSubmittedDrawCalls();
        return true;
    }
    bool RenderSystem::EndFrame()
    {
        if (!frames.EndFrame(*renderBackend)) { return false; }
        lastFrameDrawCalls = renderBackend->GetSubmittedDrawCalls() - drawCallsAtFrameStart;
        return true;
    }
    LinearArena& RenderSystem::GetFrameArena() const
    {
        return *frameArenas->GetCurrentArena();
    }
    bool RenderSystem::RenderSceneView(const SceneView& sceneView)
    {
        const SceneRenderer renderer(*shaderLibrary);
        return RenderSceneView(&renderer, &sceneView);
    }

    SceneRenderer* RenderSystem::CreateRenderer()
    {
        return new SceneRenderer(*shaderLibrary);
    }
    bool RenderSystem::RenderSceneView(const SceneRenderer* renderer, const SceneView* sceneView)
    {
        if (!renderer || !sceneView) { return Log::Error("Renderer and SceneView are required"); }
        LinearArena* arena = &GetFrameArena();
        RenderBackendCommandList commandList(arena);
        RenderGraph graph(arena, renderGraphResourcePool.get(), nullptr);
        if (!renderer->Render(graph, *sceneView) || !graph.Execute(commandList)) { return false; }
        RenderBackendCommandList* commands = &commandList;
        return renderBackend->SubmitCommandLists(&commands, 1, {});
    }

    RenderBackendTextureHandle RenderSystem::CopyDisplayToSwapChain(const RenderGraphPersistentTexture& display,
                                                                     RenderBackendSwapChainHandle swapChain)
    {
        if (!display.IsValid() || !swapChain)
        {
            MIKU_CORE_ERROR("Display texture and swap chain are required");
            return {};
        }
        const RenderBackendTextureHandle source = display.GetHandle();
        const RenderBackendTextureHandle backBuffer = renderBackend->GetActiveSwapChainBuffer(swapChain);
        if (!backBuffer) { return {}; }
        const RenderBackendTextureDesc& desc = display.GetDesc();
        using State = RenderBackendResourceState;
        const RenderBackendTextureSubresourceRange range{0, 1, 0, 1};
        const RenderBackendBarrier before[] = {
            {source, range, State::ShaderResource, State::CopySrc},
            {backBuffer, range, State::Present, State::CopyDst}};
        const RenderBackendBarrier after[] = {
            {source, range, State::CopySrc, State::ShaderResource},
            {backBuffer, range, State::CopyDst, State::Present}};

        RenderBackendCommandList commands(&GetFrameArena());
        commands.Barriers(before, 2);
        commands.CopyTexture2D(source, {0, 0}, 0, backBuffer, {0, 0}, 0, {desc.width, desc.height});
        commands.Barriers(after, 2);
        RenderBackendCommandList* commandList = &commands;
        if (!renderBackend->SubmitCommandLists(&commandList, 1, swapChain)) { return {}; }
        return backBuffer;
    }
}
