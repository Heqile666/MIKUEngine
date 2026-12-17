#pragma once
#include "Foundation/Subsystem.h"
#include "FrameScheduler.h"
#include "Rendering/RenderBackend/RenderBackendHandles.h"
#include <filesystem>
#include <memory>

namespace MIKU
{
    class RenderBackend;
    class ShaderLibrary;
    class RenderGraphPersistentTexture;
    class RenderGraphResourcePool;
    class RenderTarget;
    class RenderResources;
    class RenderGraph;
    class RenderGraphPersistentBuffer;
    struct SceneVertex;
    struct MeshVertexRange;
    struct MeshThumbnailGeometry;
    class SceneViewFamily;
    class FrameArenaPool;
    class LinearArena;

    // Shared across views for the lifetime of the graphics device.
    class Renderer final : public Subsystem
    {
    public:
        Renderer();
        ~Renderer() override;
        bool Init() override;
        bool Init(uint32 framesInFlight);
        void Exit() override;
        bool BeginFrame();
        bool EndFrame();
        bool IsFrameOpen() const { return frames.IsFrameOpen(); }
        void EnableViewTiming(uint64 timestampFrequency);
        uint64 GetLastFrameDrawCalls() const { return lastFrameDrawCalls; }
        LinearArena& GetFrameArena() const;
        RenderBackend* GetRenderBackend() const { return renderBackend; }
        RenderGraphResourcePool* GetRenderGraphResourcePool() const { return renderGraphResourcePool.get(); }
        RenderResources& GetResources() const { return *resources; }
        bool ResizeSceneTarget(RenderTarget& target, uint32 width, uint32 height, const char* name);
        RenderBackendTextureHandle RenderMeshThumbnail(const MeshThumbnailGeometry& geometry, uint32 size);
        bool RenderViewFamily(SceneViewFamily& family, uint64* drawCalls = nullptr);
        // Copy a ShaderResource display texture to a swap chain of matching size and format.
        // The display returns to ShaderResource. The returned back buffer is ready for capture or Present.
        RenderBackendTextureHandle CopyDisplayToSwapChain(const RenderGraphPersistentTexture& display, RenderBackendSwapChainHandle swapChain);
        RenderBackendTextureHandle CopyDisplayToSwapChain(const RenderTarget& target, RenderBackendSwapChainHandle swapChain);
        std::filesystem::path shaderDirectory = "Build/Shaders";
        std::filesystem::path pipelineCacheDirectory;
        bool enableDebugLayer = true;
        bool enableGpuValidation = true;
    private:
        struct StandaloneRenderFrames;
        bool ExecuteViewFamily(SceneViewFamily& family);
        bool SubmitGraph(RenderGraph& graph, LinearArena& recordingArena, bool sceneView = false);
        struct ViewTiming;
        std::unique_ptr<ViewTiming> timing;
        FrameScheduler frames;
        uint64 drawCallsAtFrameStart = 0;
        uint64 lastFrameDrawCalls = 0;
        std::unique_ptr<FrameArenaPool> frameArenas;
        RenderBackend* renderBackend = nullptr;
        std::unique_ptr<ShaderLibrary> shaderLibrary;
        std::unique_ptr<RenderResources> resources;
        std::unique_ptr<StandaloneRenderFrames> standaloneFrames;
        std::unique_ptr<RenderGraphResourcePool> renderGraphResourcePool;
    };
}
