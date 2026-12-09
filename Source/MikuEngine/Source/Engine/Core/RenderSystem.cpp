#include "mikupch.h"
#include "RenderSystem.h"
#include "Foundation/Memory/Memory.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include "Rendering/Renderer/RendererModule.h"
#include "Rendering/Renderer/Thumbnails/MeshThumbnailRenderer.h"

namespace MIKU
{
    // Imports can request previews before the host's first frame or between two host frames.
    struct RenderSystem::StandaloneRenderFrames
    {
        StandaloneRenderFrames(RenderBackend& backend, uint32 count) : scheduler(count), resources(&backend, count) {}
        FrameScheduler scheduler;
        RenderGraphResourcePool resources;
    };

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
        const std::string cacheDirectory = pipelineCacheDirectory.u8string();
        desc.pipelineCacheDirectory = cacheDirectory.empty() ? nullptr : cacheDirectory.c_str();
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
        standaloneFrames = std::make_unique<StandaloneRenderFrames>(*renderBackend, framesInFlight);
        SetCurrentFrameArena(frameArenas->GetCurrentArena());
        return true;
    }
    void RenderSystem::Exit()
    {
        if (!renderBackend) { return; }
        renderBackend->FlushRenderDevices();
        standaloneFrames.reset();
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
    std::unique_ptr<SceneGpuResources> RenderSystem::CreateSceneGpuResources() const
    {
        if (!renderGraphResourcePool) { return {}; }
        return std::make_unique<SceneGpuResources>(*renderBackend, *renderGraphResourcePool);
    }

    RenderGraphPersistentBuffer* RenderSystem::UploadMeshVertices(SceneGpuResources& resources, const std::vector<SceneVertex>& vertices)
    {
        if (vertices.size() > UINT32_MAX) { MIKU_CORE_ERROR("Mesh vertex count exceeds the renderer limit"); return nullptr; }
        return resources.UploadVertices(GetFrameArena(), vertices.data(), sizeof(SceneVertex), static_cast<uint32>(vertices.size()), IsFrameOpen());
    }

    bool RenderSystem::UpdateMeshVertices(SceneGpuResources& resources, const std::vector<SceneVertex>& vertices,
                                          const std::vector<MeshVertexRange>& ranges)
    {
        if (vertices.size() > UINT32_MAX) { return Log::Error("Mesh vertex count exceeds the renderer limit"); }
        return resources.UpdateVertices(GetFrameArena(), vertices.data(), sizeof(SceneVertex), static_cast<uint32>(vertices.size()), ranges, IsFrameOpen());
    }

    bool RenderSystem::RenderSceneView(const SceneView& sceneView)
    {
        const SceneRenderer renderer(*shaderLibrary);
        return RenderSceneView(&renderer, &sceneView);
    }

    bool RenderSystem::RenderSceneView(const SceneView& sceneView, uint64& drawCalls)
    {
        drawCalls = 0;
        const uint64 before = renderBackend->GetSubmittedDrawCalls();
        if (!RenderSceneView(sceneView)) { return false; }
        drawCalls = renderBackend->GetSubmittedDrawCalls() - before;
        return true;
    }

    bool RenderSystem::ResizeSceneTarget(SceneRenderTarget& target, uint32 width, uint32 height, const char* name)
    {
        if (!renderGraphResourcePool) { return Log::Error("Initialize the renderer before resizing a scene target"); }
        return target.Resize(*renderGraphResourcePool, width, height, name);
    }

    RenderBackendTextureHandle RenderSystem::RenderMeshThumbnail(const MeshThumbnailGeometry& geometry, uint32 size)
    {
        if (!renderGraphResourcePool) { return {}; }
        const bool standalone = !IsFrameOpen();
        RenderGraphResourcePool& resources = standalone ? standaloneFrames->resources : *renderGraphResourcePool;
        std::optional<LinearArena> scratch;
        if (standalone)
        {
            uint32 slot = 0;
            if (!standaloneFrames->scheduler.BeginFrame(*renderBackend, slot)) { return {}; }
            if (!resources.BeginFrame(slot)) { standaloneFrames->scheduler.EndFrame(*renderBackend); return {}; }
            scratch.emplace("Mesh thumbnail commands", 16 * 1024);
        }
        LinearArena& arena = scratch ? *scratch : GetFrameArena();
        RenderGraph graph(&arena, &resources, nullptr);
        RenderGraphPersistentTexture* output = nullptr;
        const bool submitted = AddMeshThumbnailPass(graph, *shaderLibrary, geometry, size, output) && SubmitGraph(graph, arena);
        // Even a failed submit can have queued work. A failed signal leaves the slot open for retry.
        const bool fenced = !standalone || standaloneFrames->scheduler.EndFrame(*renderBackend);
        if (!submitted || !fenced || !output || output->GetShaderResourceIndex() < 0)
        {
            if (output) { resources.ReleaseTexture(output); }
            return {};
        }
        return resources.TakeTexture(output);
    }

    RenderBackendTextureHandle RenderSystem::CopyDisplayToSwapChain(const SceneRenderTarget& target,
                                                                    RenderBackendSwapChainHandle swapChain)
    {
        if (!target.IsValid() || target.owner != renderGraphResourcePool.get())
        {
            MIKU_CORE_ERROR("A scene target from this renderer is required");
            return {};
        }
        return CopyDisplayToSwapChain(*target.texture, swapChain);
    }

    SceneRenderer* RenderSystem::CreateRenderer()
    {
        return new SceneRenderer(*shaderLibrary);
    }
    bool RenderSystem::RenderSceneView(const SceneRenderer* renderer, const SceneView* sceneView)
    {
        if (!renderer || !sceneView) { return Log::Error("Renderer and SceneView are required"); }
        RenderGraph graph(&GetFrameArena(), renderGraphResourcePool.get(), nullptr);
        const bool submitted = renderer->Render(graph, *sceneView) && SubmitGraph(graph, GetFrameArena());
        renderer->OnFrameSubmitted(*sceneView, submitted);
        return submitted;
    }

    bool RenderSystem::SubmitGraph(RenderGraph& graph, LinearArena& recordingArena)
    {
        RenderBackendCommandList commandList(&recordingArena);
        if (!graph.Execute(commandList)) { return false; }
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
