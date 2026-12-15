#pragma once

#include "RenderGraphCommon.h"
#include "RenderGraphHandles.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphParameters.h"
#include "RenderGraphBlackboard.h"
#include "RenderGraphResourceRegistry.h"

namespace MIKU
{
    class RenderGraphNode;
    class RenderGraphPass;
    class RenderGraphPersistentBuffer;
    class RenderGraphPersistentTexture;
    class RenderGraphResourcePool;
    class RenderBackendGPUProfiler;

    struct RenderGraphExecuteContext
    {
        RenderBackend* renderBackend;
        std::vector<RenderBackendCommandList*> commandLists;

        RenderGraphExecuteContext() = default;
        ~RenderGraphExecuteContext()
        {
            for (RenderBackendCommandList* commandList : commandLists)
            {
                std::destroy_at(commandList);
            }
        }
    };

    enum class RenderGraphSourceDataLifetimeHint
    {
        OnlyValidNow,
        ValidUntilExecution,
    };

    class RenderGraph
    {
    public:

        RenderGraph(MemoryArena* arena, RenderGraphResourcePool* pool, RenderBackendGPUProfiler* gpuProfiler);
        RenderGraph(const RenderGraph& other) = delete;
        virtual ~RenderGraph();

        RenderGraphBlackboard blackboard;

        // Setup declares dependencies immediately and returns the callback used during Execute().
        template <typename SetupLambdaType>
        void AddPass(const std::string& name, RenderGraphPassFlags flags, SetupLambdaType setup);

        bool Execute(RenderBackendCommandList& commandList);
        bool IsValid() const { return valid; }
        uint32 GetCulledPassCount() const { return culledPassCount; }
        uint64 GetUploadBytes() const { return uploadBytes; }

        void Clear();

        /**
         * @brief Create a string using the Graphviz format.
         * @note Compile() should be called before calling this function.
         * @return std::string in the Graphviz format.
         */
        std::string Graphviz() const;

        /**
         * Create a render graph tracked texture.
         */
        RenderGraphTextureHandle CreateTexture(const RenderGraphTextureDescription& desc, const char* name);

        /**
         * Create a render graph tracked buffer.
         */
        RenderGraphBufferHandle CreateBuffer(const RenderGraphBufferDescription& desc, const char* name);

        // A zero stride gives a ByteAddressBuffer. Structured records use an explicit stride.
        RenderGraphBufferHandle CreateParameterBuffer(RenderGraphParameters data, const char* name, uint32 stride = 0);

        void UploadBufferDeferred(RenderGraphBufferHandle buffer, const void* data, uint64 size,
                                  RenderGraphSourceDataLifetimeHint hint, uint64 destinationOffset = 0);

        /**
         * Find a render graph texture associated with the external texture, or returns null if none is found.
         */
        RenderGraphTextureHandle FindExternalTexture(RenderBackendTextureHandle renderBackendTexture);

        /**
          * Find a render graph buffer associated with the external buffer, or returns null if none is found.
          */
        RenderGraphBufferHandle FindExternalBuffer(RenderBackendBufferHandle renderBackendBuffer);

        /**
         * Import an external texture to be accessed by the render graph.
         * Use the last graph state unless the caller also used the resource outside the graph.
         */
        RenderGraphTextureHandle ImportExternalTexture(RenderGraphPersistentTexture* externalTexture, char const* name);
        RenderGraphTextureHandle ImportExternalTexture(RenderGraphPersistentTexture* externalTexture, char const* name,
            RenderBackendResourceState initialState,
            RenderBackendResourceState finalState = RenderBackendResourceState::ShaderResource);

        /**
         * Import an external buffer to be accessed by the render graph.
         * Readback buffers finish in CopyDst, other buffers in ShaderResource.
         */
        RenderGraphBufferHandle ImportExternalBuffer(RenderGraphPersistentBuffer* externalBuffer, char const* name);


        void ExportTextureDeferred(RenderGraphTextureHandle handle, RenderGraphPersistentTexture** persistentTexture);

        void ExportBufferDeferred(RenderGraphBufferHandle handle, RenderGraphPersistentBuffer** persistentBuffer);

        const RenderGraphTextureDescription& GetTextureDesc(RenderGraphTextureHandle handle) const;

        const RenderGraphBufferDescription& GetBufferDesc(RenderGraphBufferHandle handle) const;

        void BeginTimingQuery();

        void EndTimingQuery();

    private:

        friend class RenderGraphBuilder;
        friend class RenderGraphResourceRegistry;

        RenderGraphPass* CreatePass(const std::string& name, RenderGraphPassFlags flags);
        void RegisterPass(RenderGraphPass* pass, RenderGraphExecuteCallback execute);
        bool Compile();
        bool Validate(RenderGraphTextureHandle texture)
        {
            if (texture && texture.GetIndex() < textures.size()) { return true; }
            return valid = Log::Error("Invalid render graph texture");
        }
        bool Validate(RenderGraphBufferHandle buffer)
        {
            if (buffer && buffer.GetIndex() < buffers.size()) { return true; }
            return valid = Log::Error("Invalid render graph buffer");
        }

        void* Alloc(uint32 size)
        {
            return MIKU_ARENA_ALLOC(arena, size);
        }

        void* AlignedAlloc(uint32 size, uint32 alignment)
        {
            return MIKU_ARENA_ALIGNED_ALLOC(arena, size, alignment);
        }

        template <typename ObjectType, typename... Args>
        FORCEINLINE ObjectType* AllocObject(Args&&... args)
        {
            void* result = MIKU_ARENA_ALIGNED_ALLOC(arena, sizeof(ObjectType), alignof(ObjectType));
            if (!result) { valid = Log::Error("Render graph arena exhausted"); return nullptr; }
            return new(result) ObjectType(std::forward<Args>(args)...);
            //return std::construct_at(reinterpret_cast<ObjectType*>(result), std::forward<Args>(args)...);
        }

        bool ResolveParameterBuffers();
        bool ExecuteBufferUploadJobs(RenderBackendCommandList& commandList);

        bool valid = true;
        MemoryArena* arena;
        RenderBackend* renderBackend;
        RenderGraphResourcePool* resourcePool;
        RenderBackendGPUProfiler* gpuProfiler;

        uint32 culledPassCount = 0;
        uint64 uploadBytes = 0;
        std::vector<RenderGraphPass*> passes;

        std::vector<RenderGraphTexture*> textures;
        std::vector<RenderGraphBuffer*> buffers;

        std::map<uint64, RenderGraphTextureHandle> importedTextures;
        std::map<uint64, RenderGraphBufferHandle> importedBuffers;

        struct RenderGraphExportedTexture
        {
            RenderGraphTexture* source;
            RenderGraphPersistentTexture** target;
        };
        std::vector<RenderGraphExportedTexture> exportedTextures;

        struct RenderGraphExportedBuffer
        {
            RenderGraphBuffer* source;
            RenderGraphPersistentBuffer** target;
        };
        std::vector<RenderGraphExportedBuffer> exportedBuffers;

        struct RenderGraphBufferUploadJobDescription
        {
            RenderGraphBuffer* buffer;
            const void* data;
            uint64 size;
            uint64 destinationOffset;
        };
        std::vector<RenderGraphBufferUploadJobDescription> bufferUploadJobs;
    };

    template <typename SetupLambdaType>
    void RenderGraph::AddPass(const std::string& name, RenderGraphPassFlags flags, SetupLambdaType setup)
    {
        RenderGraphPass* pass = CreatePass(name, flags);
        if (!pass) { return; }
        RenderGraphBuilder builder(this, pass);
        RegisterPass(pass, setup(builder));
    }

    class RenderGraphDebugLabelRegion
    {
    public:
        RenderGraphDebugLabelRegion(RenderGraph& renderGraph, const char* name);
        ~RenderGraphDebugLabelRegion();
    private:
        RenderGraph* renderGraph;
        const char* name;
    };
}
