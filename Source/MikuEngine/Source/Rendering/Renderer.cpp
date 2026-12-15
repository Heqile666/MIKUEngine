#include "mikupch.h"
#include <chrono>
#include "Renderer.h"
#include "Foundation/Memory/Memory.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include "Rendering/Renderer/RendererModule.h"
#include "Rendering/Renderer/Resources/RenderResources.h"
#include "Rendering/Renderer/Thumbnails/MeshThumbnailRenderer.h"

namespace MIKU
{
    // Imports can request previews before the host's first frame or between two host frames.
    struct Renderer::StandaloneRenderFrames
    {
        StandaloneRenderFrames(RenderBackend& backend, uint32 count) : scheduler(count), resources(&backend, count) {}
        FrameScheduler scheduler;
        RenderGraphResourcePool resources;
    };

    FrameScheduler::FrameScheduler(uint32 framesInFlight) : completionValues(framesInFlight), retained(framesInFlight)
    {
        if (!framesInFlight) { MIKU_CORE_ERROR("At least one frame in flight is required"); }
    }

    bool FrameScheduler::BeginFrame(RenderBackend& backend, uint32& slot)
    {
        // A host may resume after a partially submitted frame or use Tick without an explicit EndFrame.
        if (completionValues.empty() || (frameOpen && !EndFrame(backend))) { return false; }
        const uint64 completion = completionValues[currentSlot];
        if (completion && !backend.IsFrameComplete(completion) && !backend.WaitForFrameCompletion(completion)) { return false; }
        retained[currentSlot].clear();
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

    // Read a timestamp pair only after the owning frame slot has completed.
    struct Renderer::ViewTiming
    {
        struct Sample
        {
            RenderBackendBufferHandle buffer{};
            uint64 uploaded = 0;
            double setupMs = 0, recordMs = 0, submitMs = 0;
            bool pending = false;
        };

        RenderBackendTimingQueryHeapHandle heap{};
        std::vector<Sample> slots;
        uint32 current = 0;
        using Clock = std::chrono::steady_clock;
        double setupMs = 0, recordMs = 0, submitMs = 0;
        uint64 frequency = 0, frames = 0, count = 0, ticks = 0, bytes = 0;

        void Collect(RenderBackend& backend, Sample& sample)
        {
            if (!sample.pending) { return; }
            sample.pending = false;
            void* data = nullptr;
            backend.MapBuffer(sample.buffer, &data);
            if (!data) { return; }
            uint64 times[2]{};
            std::memcpy(times, data, sizeof(times));
            backend.UnmapBuffer(sample.buffer);
            if (times[1] <= times[0]) { return; }
            ++count;
            ticks += times[1] - times[0];
            bytes += sample.uploaded;
            setupMs += sample.setupMs;
            recordMs += sample.recordMs;
            submitMs += sample.submitMs;
        }

        void Release(RenderBackend& backend)
        {
            for (auto& sample : slots)
            {
                Collect(backend, sample);
                if (sample.buffer) { backend.DestroyBuffer(sample.buffer); }
            }
            if (heap) { backend.DestroyTimingQueryHeap(heap); }
            if (count)
            {
                MIKU_CORE_INFO("Scene view profile: GPU {:.3f} ms/view, graph buffer uploads {:.1f} bytes/view ({} samples)",
                    1000.0 * ticks / frequency / count, double(bytes) / count, count);
                MIKU_CORE_INFO("Scene view CPU: graph setup {:.3f}, recording {:.3f}, submit {:.3f} ms/view",
                    setupMs / count, recordMs / count, submitMs / count);
            }
        }
    };

    void Renderer::EnableViewTiming(uint64 timestampFrequency)
    {
        if (!renderBackend || !timestampFrequency || timing) { return; }
        auto profiler = std::make_unique<ViewTiming>();
        profiler->frequency = timestampFrequency;
        const RenderBackendTimingQueryHeapDesc desc(frames.SlotCount());
        profiler->heap = renderBackend->CreateTimingQueryHeap(&desc, "Scene view timings");
        if (!profiler->heap) { return; }
        profiler->slots.resize(frames.SlotCount());
        const auto buffer = RenderBackendBufferDescription::CreateReadback(2 * sizeof(uint64));
        for (auto& slot : profiler->slots)
        {
            slot.buffer = renderBackend->CreateBuffer(&buffer, nullptr, "Scene view timestamps");
            if (!slot.buffer) { profiler->Release(*renderBackend); return; }
        }
        timing = std::move(profiler);
    }

    Renderer::Renderer() = default;
    Renderer::~Renderer() { Exit(); }
    bool Renderer::Init()
    {
        return Init(DefaultFramesInFlight);
    }
    bool Renderer::Init(uint32 framesInFlight)
    {
        if (renderBackend) { return Log::Error("Renderer already initialized"); }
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
        shaderLibrary = std::make_unique<ShaderLibrary>(renderBackend, shaderDirectory);
        if (!shaderLibrary->GetOrLoadShader(ShaderID::SceneVS) ||
            !shaderLibrary->GetOrLoadShader(ShaderID::ScenePS) ||
            !shaderLibrary->GetOrLoadShader(ShaderID::UnlitPS))
        {
            Exit();
            return false;
        }
        renderGraphResourcePool = std::make_unique<RenderGraphResourcePool>(renderBackend, framesInFlight);
        resources = std::make_unique<RenderResources>(*renderBackend, *renderGraphResourcePool, *shaderLibrary);
        standaloneFrames = std::make_unique<StandaloneRenderFrames>(*renderBackend, framesInFlight);
        return true;
    }
    void Renderer::Exit()
    {
        if (!renderBackend) { return; }
        renderBackend->FlushRenderDevices();
        if (timing) { timing->Release(*renderBackend); timing.reset(); }
        frames.ReleaseAfterFlush();
        resources.reset();
        standaloneFrames.reset();
        renderGraphResourcePool.reset();
        frameArenas.reset();
        shaderLibrary.reset();
        RenderBackendDestroyInstance(renderBackend);
        renderBackend = nullptr;
    }
    bool Renderer::BeginFrame()
    {
        uint32 slot = 0;
        if (!frames.BeginFrame(*renderBackend, slot)) { return false; }
        if (timing)
        {
            timing->current = slot;
            timing->Collect(*renderBackend, timing->slots[slot]);
            ++timing->frames;
        }
        LinearArena* arena = frameArenas->BeginFrame(slot);
        if (!arena || !renderGraphResourcePool->BeginFrame(slot)) { return false; }
        resources->BeginFrame(*arena);
        renderBackend->Tick();
        drawCallsAtFrameStart = renderBackend->GetSubmittedDrawCalls();
        return true;
    }
    bool Renderer::EndFrame()
    {
        if (!frames.EndFrame(*renderBackend)) { return false; }
        resources->EndFrame();
        lastFrameDrawCalls = renderBackend->GetSubmittedDrawCalls() - drawCallsAtFrameStart;
        return true;
    }
    LinearArena& Renderer::GetFrameArena() const
    {
        return *frameArenas->GetCurrentArena();
    }
    bool Renderer::RenderViewFamily(SceneViewFamily& family, uint64* drawCalls)
    {
        if (drawCalls) { *drawCalls = 0; }
        if (!IsFrameOpen() || !family.IsValid()) { return Log::Error("A current view family and open frame are required"); }
        const uint64 before = renderBackend->GetSubmittedDrawCalls();
        if (!ExecuteViewFamily(family)) { return false; }
        if (drawCalls) { *drawCalls = renderBackend->GetSubmittedDrawCalls() - before; }
        return true;
    }

    bool Renderer::ResizeSceneTarget(RenderTarget& target, uint32 width, uint32 height, const char* name)
    {
        if (!renderGraphResourcePool) { return Log::Error("Initialize the renderer before resizing a scene target"); }
        return target.Resize(*renderGraphResourcePool, width, height, name);
    }

    RenderBackendTextureHandle Renderer::RenderMeshThumbnail(const MeshThumbnailGeometry& geometry, uint32 size)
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

    RenderBackendTextureHandle Renderer::CopyDisplayToSwapChain(const RenderTarget& target,
                                                                    RenderBackendSwapChainHandle swapChain)
    {
        if (!target.IsValid() || target.owner != renderGraphResourcePool.get())
        {
            MIKU_CORE_ERROR("A scene target from this renderer is required");
            return {};
        }
        return CopyDisplayToSwapChain(*target.texture, swapChain);
    }

    bool Renderer::ExecuteViewFamily(SceneViewFamily& family)
    {
        for (SceneView& view : family.views)
        {
            const bool measure = timing && timing->frames > 8 && !timing->slots[timing->current].pending;
            const auto start = measure ? ViewTiming::Clock::now() : ViewTiming::Clock::time_point{};
            view.BeginRender();
            frames.Retain(view.GetScene()->GetFrameResources());
            // The view can be destroyed as soon as we return. Its effect resources are independent of scene proxies.
            const auto& effect = view.GetPostProcessBindings();
            frames.Retain(effect.shader);
            for (const auto& texture : effect.textures) { frames.Retain(texture.owner); }
            for (const auto& buffer : effect.buffers) { frames.Retain(buffer.owner); }
            RenderGraph graph(&GetFrameArena(), renderGraphResourcePool.get(), nullptr);
            SceneRenderer sceneRenderer(view, *shaderLibrary);
            const bool ready = sceneRenderer.Render(graph);
            if (measure)
            {
                timing->slots[timing->current].setupMs =
                    std::chrono::duration<double, std::milli>(ViewTiming::Clock::now() - start).count();
            }
            const bool submitted = ready && SubmitGraph(graph, GetFrameArena(), true);
            sceneRenderer.OnFrameSubmitted(submitted);
            if (!submitted) { return false; }
        }
        return true;
    }

    bool Renderer::SubmitGraph(RenderGraph& graph, LinearArena& recordingArena, bool sceneView)
    {
        RenderBackendCommandList commandList(&recordingArena);
        // Match the host's eight warm-up frames. Profile only the first scene view in each frame.
        const bool measure = sceneView && timing && timing->frames > 8 && !timing->slots[timing->current].pending;
        const auto start = measure ? ViewTiming::Clock::now() : ViewTiming::Clock::time_point{};
        if (measure) { commandList.BeginTimingQuery(timing->heap, timing->current); }
        if (!graph.Execute(commandList)) { return false; }
        if (measure)
        {
            commandList.EndTimingQuery(timing->heap, timing->current);
            commandList.ResolveTimingQueryResults(timing->heap, timing->current, 1, timing->slots[timing->current].buffer, 0);
        }
        RenderBackendCommandList* commands = &commandList;
        const auto recorded = measure ? ViewTiming::Clock::now() : ViewTiming::Clock::time_point{};
        if (!renderBackend->SubmitCommandLists(&commands, 1, {})) { return false; }
        if (measure)
        {
            auto& sample = timing->slots[timing->current];
            sample.recordMs = std::chrono::duration<double, std::milli>(recorded - start).count();
            sample.submitMs = std::chrono::duration<double, std::milli>(ViewTiming::Clock::now() - recorded).count();
            sample.uploaded = graph.GetUploadBytes();
            sample.pending = true;
        }
        return true;
    }

    RenderBackendTextureHandle Renderer::CopyDisplayToSwapChain(const RenderGraphPersistentTexture& display,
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
