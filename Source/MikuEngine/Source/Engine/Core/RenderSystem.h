#pragma once
#include "Subsystem.h"
#include "Foundation/FrameConfig.h"
#include "Rendering/RenderBackend/RenderBackendHandles.h"
#include <filesystem>
#include <vector>

namespace MIKU
{
    class RenderBackend;
    class ShaderCollection;
    class RenderGraphPersistentTexture;
    class RenderGraphResourcePool;
    class SceneRenderer;
    class SceneRenderTarget;
    class SceneGpuResources;
    class RenderGraph;
    class RenderGraphPersistentBuffer;
    struct SceneVertex;
    struct MeshVertexRange;
    struct MeshThumbnailGeometry;
    class SceneView;
    class FrameArenaPool;
    class LinearArena;

    // Each slot owns temporary CPU and upload storage until its last direct-queue signal completes.
    class FrameScheduler
    {
    public:
        explicit FrameScheduler(uint32 framesInFlight = DefaultFramesInFlight);
        bool BeginFrame(RenderBackend& backend, uint32& slot);
        bool EndFrame(RenderBackend& backend);
        bool IsFrameOpen() const { return frameOpen; }
    private:
        std::vector<uint64> completionValues;
        uint32 currentSlot = 0;
        bool frameOpen = false;
    };

    class RenderSystem final : public Subsystem
    {
    public:
        RenderSystem();
        ~RenderSystem() override;
        bool Init() override;
        bool Init(uint32 framesInFlight);
        void Exit() override;
        bool Tick(float deltaTimeInSeconds);
        bool EndFrame();
        bool IsFrameOpen() const { return frames.IsFrameOpen(); }
        uint64 GetLastFrameDrawCalls() const { return lastFrameDrawCalls; }
        LinearArena& GetFrameArena() const;
        RenderBackend* GetRenderBackend() const { return renderBackend; }
        ShaderCollection* GetShaderLibrary() const { return shaderLibrary.get(); }
        RenderGraphResourcePool* GetRenderGraphResourcePool() const { return renderGraphResourcePool.get(); }
        std::unique_ptr<SceneGpuResources> CreateSceneGpuResources() const;
        RenderGraphPersistentBuffer* UploadMeshVertices(SceneGpuResources& resources, const std::vector<SceneVertex>& vertices);
        bool UpdateMeshVertices(SceneGpuResources& resources, const std::vector<SceneVertex>& vertices,
                                const std::vector<MeshVertexRange>& ranges);
        bool ResizeSceneTarget(SceneRenderTarget& target, uint32 width, uint32 height, const char* name);
        RenderBackendTextureHandle RenderMeshThumbnail(const MeshThumbnailGeometry& geometry, uint32 size);
        bool RenderSceneView(const SceneView& sceneView);
        bool RenderSceneView(const SceneView& sceneView, uint64& drawCalls);
        // Compatibility for hosts that own a renderer and release it before engine shutdown.
        SceneRenderer* CreateRenderer();
        bool RenderSceneView(const SceneRenderer* renderer, const SceneView* sceneView);
        // Copy a ShaderResource display texture to a swap chain of matching size and format.
        // The display returns to ShaderResource. The returned back buffer is ready for capture or Present.
        RenderBackendTextureHandle CopyDisplayToSwapChain(const RenderGraphPersistentTexture& display, RenderBackendSwapChainHandle swapChain);
        RenderBackendTextureHandle CopyDisplayToSwapChain(const SceneRenderTarget& target, RenderBackendSwapChainHandle swapChain);
        std::filesystem::path shaderDirectory = "Build/Shaders";
        std::filesystem::path pipelineCacheDirectory;
        bool enableDebugLayer = true;
        bool enableGpuValidation = true;
    private:
        struct StandaloneRenderFrames;
        bool SubmitGraph(RenderGraph& graph, LinearArena& recordingArena);
        FrameScheduler frames;
        uint64 drawCallsAtFrameStart = 0;
        uint64 lastFrameDrawCalls = 0;
        std::unique_ptr<FrameArenaPool> frameArenas;
        RenderBackend* renderBackend = nullptr;
        std::unique_ptr<ShaderCollection> shaderLibrary;
        std::unique_ptr<StandaloneRenderFrames> standaloneFrames;
        std::unique_ptr<RenderGraphResourcePool> renderGraphResourcePool;
    };
}
