#include "Rendering/RenderingModule.h"
#if defined(__d3d12_h__) || defined(IMGUI_VERSION)
#error The public rendering module must compile independently of the native backend and the editor.
#endif
#include "Rendering/RenderBackend/RenderBackendCommands.h"
#include "mikupch.h"
#include "Rendering/Renderer/Mesh/MeshVertexRange.h"
#include "Rendering/Renderer/FrameScheduler.h"
#include "Rendering/Renderer/Scene/Scene.h"
#include "Foundation/Subsystem.h"
#include "Foundation/Text/Unicode.h"
#include <set>
#include <cstdlib>
#include <cstring>

using namespace MIKU;

static void Check(bool condition, const char* message)
{
    if (!condition) { MIKU_CORE_ERROR("RenderGraph test failed: {}", message); std::exit(EXIT_FAILURE); }
}

class FakeBackend final : public RenderBackend
{
public:
    uint32 next = 1;
    std::set<uint32> textures;
    std::map<uint32, std::vector<uint8>> buffers;
    std::map<uint32, uint64> lastTextureUse;
    uint32 regularTextureDestroys = 0;
    bool canSignal = true;
    bool canWait = true;
    bool canSubmit = true;
    uint32 maps = 0, submissions = 0, copies = 0, barriers = 0;
    uint64 lastSignal = 0;
    uint64 completed = 0;
    std::vector<uint64> waits;
    void Tick() override {}
    bool CreateRenderDevices(PhysicalDeviceID*, uint32, uint32*) override { return true; }
    void DestroyRenderDevices() override {}
    bool FlushRenderDevices() override { return true; }
    uint64 SignalFrameCompletion() override { return canSignal ? ++lastSignal : 0; }
    bool IsFrameComplete(uint64 value) override { return value <= completed; }
    bool WaitForFrameCompletion(uint64 value) override
    {
        Check(value > completed && value <= lastSignal, "Unexpected frame fence wait");
        if (!canWait) { return false; }
        waits.push_back(value);
        completed = value;
        return true;
    }
    RenderBackendDeviceContext GetNativeDevice() override { return {}; }
    RenderBackendSwapChainHandle CreateSwapChain(const RenderBackendSwapChainDesc*) override { return {}; }
    void DestroySwapChain(RenderBackendSwapChainHandle) override {}
    void ResizeSwapChain(RenderBackendSwapChainHandle, uint32*, uint32*) override {}
    bool PresentSwapChain(RenderBackendSwapChainHandle) override { return true; }
    RenderBackendTextureHandle GetActiveSwapChainBuffer(RenderBackendSwapChainHandle) override { return {}; }
    RenderBackendBufferHandle CreateBuffer(const RenderBackendBufferDescription* desc, const void*, const char*) override
    {
        const uint32 index = next++;
        buffers[index].resize(desc->size);
        return RenderBackendBufferHandle(index, 1);
    }
    void DestroyBuffer(RenderBackendBufferHandle handle) override { Check(buffers.erase(handle.GetIndex()) == 1, "Buffer destroyed twice"); }
    void ResizeBuffer(RenderBackendBufferHandle handle, uint64 size) override { buffers.at(handle.GetIndex()).resize(size); }
    void MapBuffer(RenderBackendBufferHandle handle, void** data) override { ++maps; *data = buffers.at(handle.GetIndex()).data(); }
    void UnmapBuffer(RenderBackendBufferHandle) override {}
    RenderBackendTextureHandle CreateTexture(const RenderBackendTextureDesc*, const void*, const char*) override
    {
        const uint32 index = next++;
        textures.insert(index);
        return RenderBackendTextureHandle(index, 1);
    }
    void DestroyTexture(RenderBackendTextureHandle handle) override
    {
        ++regularTextureDestroys;
        Check(textures.erase(handle.GetIndex()) == 1, "Texture destroyed twice");
    }
    void DestroyCompletedTexture(RenderBackendTextureHandle handle) override
    {
        const uint32 id = handle.GetIndex();
        Check(lastTextureUse[id] <= completed, "Texture was destroyed before its last GPU use completed");
        Check(textures.erase(id) == 1, "Completed texture destroyed twice");
    }
    void UploadTexture(RenderBackendTextureHandle, const RenderBackendTextureUploadDataDesc&) override {}
    void GetTextureReadbackData(RenderBackendTextureHandle, void**, RenderBackendResourceState) override {}
    int32 GetTextureSRVBindlessResourceDescriptorIndex(RenderBackendTextureHandle) override { return 1; }
    int32 GetStencilSRVBindlessResourceDescriptorIndex(RenderBackendTextureHandle) override { return 2; }
    int32 GetTextureSRVBindlessResourceDescriptorIndex(RenderBackendTextureHandle, uint32) override { return 1; }
    int32 GetTextureUAVBindlessResourceDescriptorIndex(RenderBackendTextureHandle, uint32 mip) override { return int32(100 + mip); }
    int32 GetBufferCBVBindlessResourceDescriptorIndex(RenderBackendBufferHandle) override { return 1; }
    int32 GetBufferSRVBindlessResourceDescriptorIndex(RenderBackendBufferHandle) override { return 1; }
    int32 GetBufferUAVBindlessResourceDescriptorIndex(RenderBackendBufferHandle) override { return 1; }
    RenderBackendTextureViewHandle CreateTextureView(RenderBackendTextureHandle, const RenderBackendTextureViewDesc*, int32*) override { return {}; }
    RenderBackendSamplerHandle CreateSampler(const RenderBackendSamplerDesc*, const char*) override { return {}; }
    void DestroySampler(RenderBackendSamplerHandle) override {}
    RenderBackendShaderHandle CreateShader(const RenderBackendShaderDesc*, const char*) override { return {}; }
    void DestroyShader(RenderBackendShaderHandle) override {}
    bool ValidateGraphicsShaders(RenderBackendShaderHandle, RenderBackendShaderHandle, std::initializer_list<RenderBackendTextureFormat>, RenderBackendTextureFormat) override { return false; }
    RenderBackendTimingQueryHeapHandle CreateTimingQueryHeap(const RenderBackendTimingQueryHeapDesc*, const char*) override { return {}; }
    void DestroyTimingQueryHeap(RenderBackendTimingQueryHeapHandle) override {}
    bool SubmitCommandLists(RenderBackendCommandList** lists, uint32 count, RenderBackendSwapChainHandle) override
    {
        if (!canSubmit) { return false; }
        ++submissions;
        for (uint32 i = 0; i < count; ++i)
        {
            const RenderBackendCommandContainer& commands = *lists[i]->GetCommandContainer();
            for (size_t j = 0; j < commands.types.size(); ++j)
            {
                if (commands.types[j] == RenderBackendCommandType::Barriers) { ++barriers; }
                if (commands.types[j] != RenderBackendCommandType::CopyBuffer) { continue; }
                const RenderBackendCommandCopyBuffer& copy = *static_cast<const RenderBackendCommandCopyBuffer*>(commands.commands[j]);
                const std::vector<uint8>& source = buffers.at(copy.srcBuffer.GetIndex());
                std::vector<uint8>& destination = buffers.at(copy.dstBuffer.GetIndex());
                Check(copy.srcOffset + copy.bytes <= source.size() && copy.dstOffset + copy.bytes <= destination.size(), "Copy bounds");
                std::memcpy(destination.data() + copy.dstOffset, source.data() + copy.srcOffset, copy.bytes);
                ++copies;
            }
        }
        return true;
    }
    uint64 GetSubmittedDrawCalls() const override { return 0; }
    void SetObjectName(RenderBackendTextureHandle, const char*) override {}
    void SetObjectName(RenderBackendBufferHandle, const char*) override {}
};

static void CheckTextureCacheEviction(uint32 frameCount)
{
    FakeBackend backend;
    RenderGraphResourcePool pool(&backend, frameCount);
    FrameScheduler scheduler(frameCount);
    RenderBackendTextureDesc desc = RenderBackendTextureDesc::CreateTexture2D(64, 64, 1, RenderBackendTextureFormat::R8G8B8A8Unorm);
    RenderGraphPersistentTexture* pinned = pool.AllocateTexture(desc, "Exported");
    const uint32 pinnedId = pinned->GetHandle().GetIndex();
    const auto imported = backend.CreateTexture(&desc, nullptr, "Imported");
    backend.lastTextureUse[imported.GetIndex()] = backend.lastSignal + 1;
    pool.RetireTexture(imported);
    uint32 stableId = 0;
    for (uint32 frame = 0; frame < 80; ++frame)
    {
        uint32 slot = UINT32_MAX;
        Check(scheduler.BeginFrame(backend, slot) && pool.BeginFrame(slot), "Failed to begin a texture-cache frame");
        Check((backend.textures.count(imported.GetIndex()) != 0) == (frame < frameCount),
              "Imported texture was not retired by the owning slot fence");
        desc.width = 65;
        RenderGraphPersistentTexture* stable = pool.AllocateTexture(desc, "Recurring");
        if (frame == 0) { stableId = stable->GetHandle().GetIndex(); }
        Check(stable->GetHandle().GetIndex() == stableId, "A recurring texture was needlessly discarded");
        desc.width = 128 + frame;
        RenderGraphPersistentTexture* resized = pool.AllocateTexture(desc, "Resized");
        backend.lastTextureUse[stableId] = backend.lastSignal + 1;
        backend.lastTextureUse[resized->GetHandle().GetIndex()] = backend.lastSignal + 1;
        pool.ReleaseTexture(stable);
        pool.ReleaseTexture(resized);
        Check(scheduler.EndFrame(backend), "Frame failed to signal completion");
        Check(backend.textures.size() <= frameCount + 3, "Resizing retained an unbounded number of textures");
        Check(backend.textures.count(pinnedId) == 1, "An externally held texture was evicted");
    }
    pool.ReleaseTexture(pinned);
    for (uint32 frame = 0; frame < frameCount + 2; ++frame)
    {
        uint32 slot = UINT32_MAX;
        Check(scheduler.BeginFrame(backend, slot) && pool.BeginFrame(slot), "Failed to begin a texture-cache frame");
        Check(scheduler.EndFrame(backend), "Frame failed to signal completion");
    }
    Check(backend.textures.empty(), "Idle textures remained in the cache after their fences completed");
    Check(backend.regularTextureDestroys == 0, "Texture eviction used the synchronous destruction path");
}

static void CheckTextureLastReader()
{
    FakeBackend backend;
    RenderGraphResourcePool pool(&backend, 2);
    const RenderBackendTextureDesc desc = RenderBackendTextureDesc::CreateTexture2D(64, 64, 1, RenderBackendTextureFormat::R8G8B8A8Unorm);
    pool.BeginFrame(0);
    RenderGraphPersistentTexture* first = pool.AllocateTexture(desc, "First reader");
    const uint32 id = first->GetHandle().GetIndex();
    pool.ReleaseTexture(first);
    pool.BeginFrame(1);
    RenderGraphPersistentTexture* next = pool.AllocateTexture(desc, "Last reader");
    Check(next->GetHandle().GetIndex() == id, "Ordered GPU-only reuse unnecessarily waited on an earlier reader");
    backend.lastTextureUse[id] = 2;
    pool.ReleaseTexture(next);

    backend.completed = 1;
    for (uint32 i = 0; i < 5; ++i) { pool.BeginFrame(0); }
    Check(backend.textures.count(id) == 1, "Completing an older slot released a later reader's texture");
    backend.completed = 2;
    pool.BeginFrame(1);
    Check(backend.textures.empty(), "An aged texture outlived its last reader's completion");
}

static void CheckFramesInFlight(uint32 frameCount)
{
    FakeBackend backend;
    FrameScheduler scheduler(frameCount);
    RenderGraphResourcePool pool(&backend, frameCount);
    FrameArenaPool arenas(frameCount);
    std::vector<std::weak_ptr<const int>> versions;
    std::vector<const void*> arenaAllocations;
    const RenderBackendBufferDescription uploadDesc = RenderBackendBufferDescription::CreateUpload(sizeof(uint32));
    std::vector<RenderBackendBufferHandle> stagingHandles;
    std::vector<RenderBackendBufferHandle> uploadHandles;

    uint32 acquiredSlot = UINT32_MAX;
    for (uint32 slot = 0; slot < frameCount; ++slot)
    {
        Check(scheduler.BeginFrame(backend, acquiredSlot) && acquiredSlot == slot, "Frame slot rotation skipped a slot");
        auto version = std::make_shared<const int>(slot);
        scheduler.Retain(version);
        versions.push_back(version);
        pool.BeginFrame(slot);
        void* scratch = arenas.BeginFrame(slot)->Alloc(sizeof(uint32), alignof(uint32));
        Check(scratch && std::find(arenaAllocations.begin(), arenaAllocations.end(), scratch) == arenaAllocations.end(),
              "In-flight frames shared CPU scratch storage");
        arenaAllocations.push_back(scratch);
        const RenderBackendBufferHandle staging = pool.AllocateStagingBuffer(sizeof(uint32))->GetHandle();
        RenderGraphPersistentBuffer* upload = pool.AllocateBuffer(uploadDesc, "FrameUpload");
        Check(std::find(stagingHandles.begin(), stagingHandles.end(), staging) == stagingHandles.end(),
              "In-flight staging storage was reused");
        Check(std::find(uploadHandles.begin(), uploadHandles.end(), upload->GetHandle()) == uploadHandles.end(),
              "In-flight CPU-visible buffer was reused");
        stagingHandles.push_back(staging);
        uploadHandles.push_back(upload->GetHandle());
        pool.ReleaseBuffer(upload);
        Check(scheduler.EndFrame(backend), "Frame failed to signal completion");
    }
    for (const auto& version : versions) { Check(!version.expired(), "In-flight asset version was freed before fence completion"); }
    Check(backend.waits.empty() && backend.lastSignal == frameCount, "CPU waited before the frame slots filled");

    Check(scheduler.BeginFrame(backend, acquiredSlot) && acquiredSlot == 0, "First frame slot did not wrap");
    Check(backend.waits == std::vector<uint64>{1}, "Slot reuse must wait for its own fence");
    Check(versions.front().expired(), "Completed frame retained an obsolete asset");
    for (size_t i = 1; i < versions.size(); ++i) { Check(!versions[i].expired(), "Released the wrong frame slot"); }
    pool.BeginFrame(0);
    Check(arenas.BeginFrame(0)->Alloc(sizeof(uint32), alignof(uint32)) == arenaAllocations.front(),
          "Completed frame arena did not reset");
    Check(pool.AllocateStagingBuffer(sizeof(uint32))->GetHandle() == stagingHandles.front(), "Completed staging buffer was not recycled");
    RenderGraphPersistentBuffer* recycled = pool.AllocateBuffer(uploadDesc, "RecycledFrameUpload");
    Check(recycled->GetHandle() == uploadHandles.front(), "Completed CPU-visible buffer was not recycled");
    pool.ReleaseBuffer(recycled);
    Check(scheduler.EndFrame(backend), "Frame failed to signal completion");

    backend.completed = backend.lastSignal;
    Check(scheduler.BeginFrame(backend, acquiredSlot), "Completed frame failed to begin");
    Check(scheduler.EndFrame(backend), "Frame failed to signal completion");
    Check(backend.waits.size() == 1, "Already completed frame triggered a CPU wait");
}

struct alignas(64) AlignedValue
{
    static int live;
    std::string value;
    explicit AlignedValue(std::string text) : value(std::move(text)) { ++live; }
    ~AlignedValue() { --live; }
};
int AlignedValue::live = 0;

static void CheckFailedFrameAndUpload()
{
    FakeBackend backend;
    FrameScheduler frames(1);
    uint32 slot = UINT32_MAX;
    Check(frames.BeginFrame(backend, slot) && slot == 0, "Cannot start initial frame");
    backend.canSignal = false;
    Check(!frames.EndFrame(backend), "Failed fence signal closed the frame");
    slot = UINT32_MAX;
    Check(!frames.BeginFrame(backend, slot) && slot == UINT32_MAX, "Unconfirmed slot was reused");
    backend.canSignal = true;
    Check(frames.EndFrame(backend), "Frame signal could not be retried");
    backend.canWait = false;
    Check(!frames.BeginFrame(backend, slot) && slot == UINT32_MAX, "Fence wait failure recycled frame memory");
    backend.canWait = true;
    Check(frames.BeginFrame(backend, slot) && frames.EndFrame(backend), "Completed fence wait could not be retried");

    RenderGraphResourcePool pool(&backend, 1);
    LinearArena arena("Upload retry", 16384);
    ResourceUpload asset(backend, pool);
    const uint32 vertices[]{1, 2, 3};
    backend.canSubmit = false;
    Check(!asset.UploadVertices(arena, vertices, sizeof(uint32), 3), "Rejected submission published a vertex buffer");
    backend.canSubmit = true;
    Check(asset.UploadVertices(arena, vertices, sizeof(uint32), 3) != nullptr, "A rejected mesh upload could not be retried");
}

static void CheckSparseVertexUploads()
{
    FakeBackend backend;
    RenderGraphResourcePool pool(&backend, 1);
    LinearArena arena("Sparse uploads", 1 << 17);
    ResourceUpload asset(backend, pool);
    std::vector<uint32> values(20);
    RenderGraphPersistentBuffer* initial = asset.UploadVertices(arena, values.data(), sizeof(uint32), 20);
    Check(initial != nullptr, "Cannot seed sparse update destination");
    std::vector<MeshVertexRange> blocks;
    for (uint32 i = 0; i < 20; i += 2) { blocks.push_back({i, 2}); }
    PendingVertexUpdates dirty;
    dirty.Include({1, 4});
    dirty.Include({2, 4, 9});
    const std::vector<MeshVertexRange> ranges = dirty.GetRanges(blocks);
    Check(ranges.size() == 3 && ranges[0].first == 2 && ranges[0].count == 4, "Overlapping pose queries lost changed blocks");
    const std::vector<uint32> expected{0,0,1,2,3,4,0,0,5,6,0,0,0,0,0,0,0,0,7,8};
    values = expected;
    values[12] = 99;
    backend.canSubmit = false;
    Check(!asset.UpdateVertices(arena, values.data(), 4, 20, ranges, true), "Rejected sparse update reported success");
    backend.canSubmit = true;
    backend.maps = backend.submissions = backend.copies = backend.barriers = 0;
    Check(asset.UpdateVertices(arena, values.data(), 4, 20, ranges, true), "Cannot retry pending ranges");
    dirty.Clear();
    const std::vector<uint8>& result = backend.buffers.at(initial->GetHandle().GetIndex());
    Check(!std::memcmp(result.data(), expected.data(), result.size()), "Untouched gap changed or sparse range lost");
    Check(backend.maps == 1 && backend.submissions == 1 && backend.copies == 3 && backend.barriers == 2 && dirty.Empty(),
          "Sparse updates require one mapped staging buffer, one submission and one pair of transitions");

    ResourceUpload other(backend, pool);
    RenderGraphPersistentBuffer* second = other.UploadVertices(arena, expected.data(), 4, 20);
    RenderGraph graph(&arena, &pool, nullptr);
    const RenderGraphBufferHandle a = graph.ImportExternalBuffer(initial, "first");
    const RenderGraphBufferHandle b = graph.ImportExternalBuffer(second, "second");
    const uint32 inputs[]{100,101,102};
    graph.UploadBufferDeferred(a, inputs, 8, RenderGraphSourceDataLifetimeHint::ValidUntilExecution, 0);
    graph.UploadBufferDeferred(a, inputs + 2, 4, RenderGraphSourceDataLifetimeHint::ValidUntilExecution, 4);
    graph.UploadBufferDeferred(b, inputs, 4, RenderGraphSourceDataLifetimeHint::ValidUntilExecution, 8);
    graph.UploadBufferDeferred(a, inputs + 1, 4, RenderGraphSourceDataLifetimeHint::ValidUntilExecution, 0);
    RenderBackendCommandList commands(&arena);
    RenderBackendCommandList* list = &commands;
    backend.maps = backend.copies = 0;
    Check(graph.Execute(commands) && backend.SubmitCommandLists(&list, 1, {}), "Mixed-target graph upload failed");
    uint32 firstResult[2], secondResult;
    std::memcpy(firstResult, result.data(), sizeof(firstResult));
    std::memcpy(&secondResult, backend.buffers.at(second->GetHandle().GetIndex()).data() + 8, 4);
    Check(backend.maps == 3 && backend.copies == 4 && firstResult[0] == 101 && firstResult[1] == 102 && secondResult == 100,
          "Graph upload grouping changed destination or reordered overlapping writes");

    blocks.clear();
    std::vector<uint32> fragmented, dense;
    for (uint32 i = 0; i < 100; ++i)
    {
        blocks.push_back({i, 1});
        if (i % 2 == 0) { fragmented.push_back(i); }
        if (i != 50) { dense.push_back(i); }
    }
    dirty.Include(fragmented);
    Check(dirty.GetRanges(blocks).size() == 32, "Fragmented uploads exceeded their copy budget");
    dirty.Clear();
    dirty.Include(dense);
    const std::vector<MeshVertexRange> merged = dirty.GetRanges(blocks);
    Check(merged.size() == 1 && merged[0].count == 100, "Dense update did not collapse its small gap");
}

static std::vector<int> subsystemExits;
struct AssetTestSubsystem : Subsystem
{
    void Exit() override { subsystemExits.push_back(1); }
};
struct RenderTestSubsystem : Subsystem
{
    void Exit() override { subsystemExits.push_back(2); }
};

static void CheckGraphVersions()
{
    LinearArena arena("Graph versions", 1 << 18);
    FakeBackend backend;
    RenderGraphResourcePool pool(&backend);
    pool.BeginFrame(0);
    const auto desc = RenderBackendTextureDesc::CreateTexture2D(8, 8, 1, RenderBackendTextureFormat::R8G8B8A8Unorm);
    using State = RenderBackendResourceState;
    using Load = RenderBackendRenderPassLoadOperation;
    using Store = RenderBackendRenderPassStoreOperation;
    const auto empty = [](RenderBackendCommandList&, const RenderGraphResourceRegistry&) {};
    {
        RenderGraph graph(&arena, &pool, nullptr);
        auto lut = graph.CreateTexture(desc, "LUT");
        auto unused = graph.CreateTexture(desc, "Dead intermediate");
        auto color = graph.CreateTexture(desc, "Color");
        std::vector<int> order;
        auto pass = [&](const char* name, int id, RenderGraphTextureHandle target, Load load, RenderGraphTextureHandle source = {}) {
            graph.AddPass(name, RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
                if (source) { builder.ReadTexture(source, State::ShaderResource); builder.ReadTexture(source, State::ShaderResource); }
                builder.SetRenderArea(0, 0, 8, 8);
                builder.SetRenderTargetBinding(0, target, load, Store::Store);
                return [id, &order](RenderBackendCommandList&, const RenderGraphResourceRegistry&) { order.push_back(id); };
            });
        };
        pass("Overwritten", 1, color, Load::Clear);
        pass("LUT", 2, lut, Load::Clear);
        pass("Dead", 3, unused, Load::Discard, lut);
        pass("Bloom::Downsample[0]", 4, color, Load::Discard, lut);
        pass("Bloom::Downsample[0]", 5, color, Load::Load);
        graph.AddPass("Readback", RenderGraphPassFlags::Readback, [&](RenderGraphBuilder& builder) {
            builder.ReadTexture(color, State::CopySrc);
            return [&order](RenderBackendCommandList&, const RenderGraphResourceRegistry&) { order.push_back(6); };
        });
        RenderBackendCommandList commands(&arena);
        Check(graph.Execute(commands) && order == std::vector<int>({2, 4, 5, 6}), "Graph dependency or load order");
        Check(graph.GetCulledPassCount() == 2 && backend.textures.size() == 2, "Dead outputs were allocated");
        const auto dot = graph.Graphviz();
        const auto label = " [label=\"Bloom::Downsample[0]\"";
        const auto first = dot.find(label);
        const auto last = dot.rfind(label);
        Check(first != std::string::npos && first != last && dot.find("Dead intermediate") == std::string::npos,
              "Graphviz lost a repeated pass label or included a culled resource");
        const auto nodeId = [&](size_t pos) {
            const auto start = dot.rfind('\n', pos) + 1;
            return dot.substr(start, pos - start);
        };
        Check(nodeId(first) != nodeId(last), "Graphviz merged distinct passes with the same name");
    }
    {
        RenderGraph graph(&arena, &pool, nullptr);
        const auto texture = graph.CreateTexture(desc, "Generated LUT");
        graph.AddPass("Produce LUT", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            builder.SetRenderArea(0, 0, 8, 8);
            builder.SetRenderTargetBinding(0, texture, Load::Clear, Store::Store);
            return empty;
        });
        RenderGraphParameters parameters;
        parameters.words = {17, UINT32_MAX, 42, UINT32_MAX};
        parameters.Bind(4, texture);
        parameters.Bind(12, texture);
        const auto block = graph.CreateParameterBuffer(std::move(parameters), "LUT bindings");
        RenderBackendBufferHandle gpu;
        graph.AddPass("Read LUT", RenderGraphPassFlags::Readback, [&](RenderGraphBuilder& builder) {
            builder.ReadBuffer(block, State::ShaderResource);
            return [&, block](RenderBackendCommandList&, const RenderGraphResourceRegistry& registry) {
                gpu = registry.GetRenderBackendBufferHandle(block);
            };
        });
        RenderBackendCommandList commands(&arena);
        RenderBackendCommandList* list = &commands;
        Check(graph.Execute(commands) && graph.GetCulledPassCount() == 0 && backend.SubmitCommandLists(&list, 1, {}),
            "Parameter-only dependency was culled");
        const uint32 expected[]{17, 1, 42, 1};
        Check(!std::memcmp(backend.buffers.at(gpu.GetIndex()).data(), expected, sizeof(expected)), "Late descriptor patching failed");
    }
    for (const bool accumulate : {false, true})
    {
        // Descriptor patching alone cannot distinguish a full overwrite from
        // InterlockedAdd. Only the latter must retain the clear pass.
        using Access = RenderGraphParameters::Access;
        RenderGraph graph(&arena, &pool, nullptr);
        auto grid = desc;
        grid.flags = RenderBackendTextureCreateFlags::UnorderedAccess | RenderBackendTextureCreateFlags::ShaderResource;
        const auto votes = graph.CreateTexture(grid, "Votes");
        const auto nearest = graph.CreateBuffer(RenderBackendBufferDescription::CreateStructured(sizeof(uint32), 64), "Nearest");
        bool cleared = false;
        graph.AddPass("Clear", RenderGraphPassFlags::Compute, [&](RenderGraphBuilder& builder) {
            builder.WriteTexture(votes, State::UnorderedAccess);
            builder.WriteBuffer(nearest, State::UnorderedAccess);
            return [&](RenderBackendCommandList&, const RenderGraphResourceRegistry&) { cleared = true; };
        });
        RenderGraphParameters parameters;
        parameters.words = {UINT32_MAX, UINT32_MAX};
        const auto access = accumulate ? Access::ReadWriteUAV : Access::UAV;
        parameters.Bind(0, votes, access, 0);
        parameters.Bind(4, nearest, access);
        const auto block = graph.CreateParameterBuffer(std::move(parameters), "Vote bindings");
        RenderBackendBufferHandle gpu;
        graph.AddPass("Vote", RenderGraphPassFlags::Compute, [&](RenderGraphBuilder& builder) {
            builder.ReadBuffer(block, State::ShaderResource);
            return [&, block](RenderBackendCommandList&, const RenderGraphResourceRegistry& registry) {
                gpu = registry.GetRenderBackendBufferHandle(block);
            };
        });
        graph.AddPass("Read votes", RenderGraphPassFlags::Readback, [&](RenderGraphBuilder& builder) {
            builder.ReadTexture(votes, State::CopySrc);
            builder.ReadBuffer(nearest, State::CopySrc);
            return empty;
        });
        RenderBackendCommandList commands(&arena);
        RenderBackendCommandList* list = &commands;
        Check(graph.Execute(commands) && cleared == accumulate && backend.SubmitCommandLists(&list, 1, {}),
              "UAV access did not preserve the correct producer");
        const uint32 expected[]{100, 1};
        Check(!std::memcmp(backend.buffers.at(gpu.GetIndex()).data(), expected, sizeof(expected)), "Wrong UAV descriptors");
    }
    for (uint32 offset : {1u, 4u, 0u})
    {
        RenderGraph graph(&arena, &pool, nullptr);
        RenderGraphParameters parameters;
        parameters.words = {0};
        parameters.Bind(offset, graph.CreateTexture(desc, "Invalid binding"), RenderGraphParameters::Access::SRV,
            offset ? UINT32_MAX : 3);
        Check(!graph.CreateParameterBuffer(std::move(parameters), "Invalid parameters") && !graph.IsValid(),
            "Invalid parameter offset or mip accepted");
    }
    {
        RenderGraph graph(&arena, &pool, nullptr);
        RenderGraphParameters parameters;
        parameters.words = {0};
        parameters.Bind(0, graph.CreateTexture(desc, "First"));
        parameters.Bind(0, graph.CreateTexture(desc, "Second"));
        Check(!graph.CreateParameterBuffer(std::move(parameters), "Duplicate field") && !graph.IsValid(),
            "Two descriptors occupied one parameter word");
    }
    for (const bool conflict : {false, true})
    {
        RenderGraph graph(&arena, &pool, nullptr);
        auto texture = graph.CreateTexture(desc, "Invalid");
        graph.AddPass("InvalidRead", RenderGraphPassFlags::Readback, [&](RenderGraphBuilder& builder) {
            builder.ReadTexture(texture, State::CopySrc);
            if (conflict) { builder.WriteTexture(texture, State::CopyDst); }
            return empty;
        });
        Check(graph.IsValid() != conflict, "Conflicting access was not diagnosed during setup");
        RenderBackendCommandList commands(&arena);
        Check(!graph.Execute(commands), "Graph accepted an invalid read");
    }
}

static void CheckSectionPoseShaderInputs()
{
    auto shader = std::make_shared<ShaderResource>();
    ShaderParameter joint;
    joint.name = "JointPosition";
    joint.defaultValue.type = ShaderParameterType::Float4;
    shader->layout.inputs.Append(MeshInputKind::PrimitiveData, joint, {});
    auto surface = std::make_shared<SurfaceBinding>();
    surface->parameters.Initialize(shader);
    PrimitiveSceneInfo info{7, {}};
    for (const uint32 section : {2, 5})
    {
        auto& batch = info.proxy.meshBatches.emplace_back();
        batch.sectionIndex = section;
        batch.surface = surface;
        batch.BindInputs({}, {}, {});
    }
    Scene scene;
    SceneUpdateBatch setup;
    setup.addedOrChanged.push_back(std::move(info));
    scene.ApplyUpdates(std::move(setup));

    const glm::vec4 solved(1.f, 2.f, 3.f, 1.f), authored(-1.f, -2.f, -3.f, 1.f);
    for (const uint32 section : {2, 5})
    {
        SceneUpdateBatch update;
        SceneUpdateBatch::DynamicData pose{};
        pose.id = 7;
        pose.sectionBounds.assign(6, {glm::vec3(0.f), glm::vec3(1.f)});
        pose.primitiveVectors.emplace_back(joint.name, solved);
        pose.sectionPrimitiveVectors[section].emplace_back(joint.name, authored);
        update.dynamicData.push_back(std::move(pose));
        scene.ApplyUpdates(std::move(update));
        for (const auto& batch : scene.FindPrimitive(7)->meshBatches)
        {
            Check(batch.meshInputs.words.size() >= 4, "Cannot bind the shader's pose input");
            glm::vec4 result;
            std::memcpy(&result.x, batch.meshInputs.words.data(), 4 * sizeof(float));
            const auto expected = batch.sectionIndex == section ? authored : solved;
            Check(result == expected, "A section's custom shader got the other pose's joint input");
        }
    }
}

int main()
{
    CheckSectionPoseShaderInputs();
    {
        auto shader = std::make_shared<ShaderResource>();
        ShaderParameter field;
        field.name = "Tint";
        field.defaultValue.type = ShaderParameterType::Float2;
        field.defaultValue.numbers = {1.f, 0.5f};
        Check(shader->layout.Append(field), "Shader layout rejected a vector");
        ShaderBindings bindings;
        bindings.Initialize(shader);
        bindings.Set(field, field.defaultValue);
        const auto packed = bindings.words;
        Check(packed.size() == 2 && packed[0] == 0x3f800000 && packed[1] == 0x3f000000,
              "Shader parameters were not packed in layout order");
        bindings.Set(field, ShaderParameterValue{});
        field.byteOffset = 4;
        bindings.Set(field, field.defaultValue);
        Check(bindings.words == packed, "A mismatched or out-of-range field overwrote shader parameters");
    }
    {
        const std::string name = u8"模型/\U0001f3a8.fx";
        Check(IsValidUTF8(name) && UTF16ToUTF8(UTF8ToUTF16(name)) == name, "Unicode resource names changed");
        Check(!IsValidUTF8("\xc0\x80") && UTF16ToUTF8(std::wstring(1, wchar_t(0xd800))).empty(),
              "Malformed Unicode entered a resource label");
    }
    {
        FakeBackend backend;
        RenderBackendRayTracingPipelineStateDesc pipeline;
        Check(backend.GetRayTracingTier() == RenderBackendRayTracingTier::Unsupported &&
              !backend.CreateRayTracingPipelineState(&pipeline, "Unsupported") &&
              backend.GetAccelerationStructureSRVBindlessResourceDescriptorIndex({}) == -1,
              "A raster-only backend exposed ray tracing resources");
    }
    {
        {
            SubsystemRegistry registry;
            Check(!registry.GetSubsystem<AssetTestSubsystem>(), "Missing subsystem must return null");
            AssetTestSubsystem* assets = registry.RegisterSubsystem<AssetTestSubsystem>();
            registry.RegisterSubsystem<RenderTestSubsystem>();
            Check(registry.GetSubsystem<AssetTestSubsystem>() == assets, "Subsystem lookup changed its identity");
            Check(!registry.RegisterSubsystem<AssetTestSubsystem>(), "Duplicate subsystem registration was accepted");
            registry.Shutdown();
            registry.Shutdown();
            Check(!registry.GetSubsystem<AssetTestSubsystem>(), "Shutdown retained a dangling subsystem");
        }
        Check(subsystemExits == std::vector<int>({2, 1}), "Subsystems must exit once in reverse registration order");
        CheckFailedFrameAndUpload();
        CheckSparseVertexUploads();
        for (uint32 frameCount : {1u, 2u, 3u, 4u}) { CheckFramesInFlight(frameCount); }
        LinearArena arena("Tests", 1024 * 1024);
        {
            RenderGraphBlackboard first(&arena), second(&arena);
            int* number = first.Create<int>();
            Check(number != nullptr, "Blackboard allocation");
            *number = 7;
            Check(!first.Create<int>() && *first.Get<int>() == 7, "Duplicate blackboard entry replaced its value");
            Check(first.Create<float>() != nullptr, "Could not create second blackboard type");
            AlignedValue* value = second.Create<AlignedValue>("constructed");
            Check(value && reinterpret_cast<uintptr_t>(value) % 64 == 0, "Blackboard alignment");
            Check(second.Get<AlignedValue>()->value == "constructed", "Blackboard construction");
            Check(!second.GetOptional<int>(), "Missing optional must be empty");
            Check(second.GetOptional<AlignedValue>()->get().value == "constructed", "Optional must refer to stored object");
            second.Clear();
            Check(AlignedValue::live == 0, "Blackboard destructor");
            second.Create<AlignedValue>("reuse");
        }
        Check(AlignedValue::live == 0, "Blackboard scope destructor");
        {
            FakeBackend invalidBackend;
            FrameArenaPool invalidArenas(0);
            Check(!invalidArenas.GetCurrentArena() && !invalidArenas.BeginFrame(0), "Invalid frame arena exposed storage");
            RenderGraphResourcePool pool(&invalidBackend, 1);
            Check(!pool.BeginFrame(1) && !pool.AllocateStagingBuffer(0), "Invalid pool request succeeded");
            LinearArena tiny("Exhausted", 1);
            RenderBackendCommandList exhausted(&tiny);
            exhausted.BeginDebugLabel("Does not fit", Vector4f(1.0f));
            exhausted.EndDebugLabel();
            Check(!exhausted.IsValid() && !exhausted.GetCommandContainer()->numCommands, "Allocation failure recorded a command");
            RenderGraph graph(&tiny, &pool, nullptr);
            const RenderGraphBufferHandle missing = graph.CreateBuffer(RenderBackendBufferDescription::CreateUpload(4), "NoMemory");
            Check(!missing && !graph.Execute(exhausted), "A graph with no arena storage executed");
            RenderGraph tooLarge(&arena, &pool, nullptr);
            const RenderGraphBufferHandle small = tooLarge.CreateBuffer(RenderBackendBufferDescription::CreateUpload(4), "Small");
            const uint64 oversized = 1;
            tooLarge.UploadBufferDeferred(small, &oversized, sizeof(oversized), RenderGraphSourceDataLifetimeHint::OnlyValidNow);
            RenderBackendCommandList recording(&arena);
            Check(!tooLarge.Execute(recording) && recording.GetCommandContainer()->numCommands == 0, "Oversized upload was submitted");
        }
        {
            const RenderBackendBufferDescription desc = RenderBackendBufferDescription::CreateStructured(32, 9);
            Check(EnumClassHasFlags(desc.flags, RenderBackendBufferCreateFlags::StructuredBuffer), "Structured buffer flag missing");
            RenderBackendCommandList commands(&arena);
            RenderBackendPushConstantValues constants = {};
            constants.BindBufferSRV(16, 3);
            constants.BindTextureSRV(17, 7);
            constants.OverrideShaderConstantValue(18, uint32(27));
            commands.Draw({}, {}, {}, constants, 9, 2, 27, 1, RenderBackendPrimitiveTopology::TriangleList);
            constants.OverrideShaderConstantValue(18, uint32(99));
            const RenderBackendCommandDraw* draw = static_cast<RenderBackendCommandDraw*>(commands.GetCommandContainer()->commands[0]);
            Check(draw->draw.vertexCount == 9 && draw->draw.instanceCount == 2, "Draw count changed");
            Check(draw->draw.firstVertex == 27 && draw->draw.firstInstance == 1, "Draw offset changed");
            Check(draw->pushConstantValues.data[16].descriptorIndex == 3 && draw->pushConstantValues.data[17].descriptorIndex == 7,
                "Draw bindless constants changed");
            Check(draw->pushConstantValues.data[18].scalarTypeUint == 27, "Vertex pulling offset was not copied");
        }
        for (const uint32 count : {1u, 2u, 3u, 5u}) { CheckTextureCacheEviction(count); }
        CheckTextureLastReader();
        CheckGraphVersions();
        FakeBackend backend;
        {
            RenderGraphResourcePool pool(&backend);
            RenderBackendTextureDesc desc = RenderBackendTextureDesc::CreateTexture2D(64, 64, 1, RenderBackendTextureFormat::R8G8B8A8Unorm);
            RenderGraphPersistentTexture* exported = nullptr;
            RenderBackendTextureHandle original;
            {
                RenderGraph graph(&arena, &pool, nullptr);
                RenderGraphTextureHandle texture = graph.CreateTexture(desc, "Color");
                graph.AddPass("Write", RenderGraphPassFlags::Graphics, [=](RenderGraphBuilder& builder)
                {
                    builder.SetRenderArea(0, 0, 64, 64);
                    builder.SetRenderTargetBinding(0, texture, RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store);
                    return [=](RenderBackendCommandList&, const RenderGraphResourceRegistry& registry)
                    {
                        Check(registry.GetRenderBackendTextureHandle(texture).IsValid(), "Registry texture");
                    };
                });
                graph.ExportTextureDeferred(texture, &exported);
                RenderBackendCommandList commands(&arena);
                graph.Execute(commands);
                Check(commands.GetCommandContainer()->numCommands >= 4, "Graph did not record commands");
                for (size_t i = 0; i < commands.GetCommandContainer()->types.size(); ++i)
                {
                    if (commands.GetCommandContainer()->types[i] == RenderBackendCommandType::BeginRenderPass)
                    {
                        Check(reinterpret_cast<uintptr_t>(commands.GetCommandContainer()->commands[i]) % alignof(RenderBackendCommandBeginRenderPass) == 0, "Command alignment");
                    }
                }
                original = exported->GetHandle();
            }
            pool.BeginFrame(0);
            RenderGraphPersistentTexture* other = pool.AllocateTexture(desc, "Other");
            Check(other->GetHandle().ToUnit64() != original.ToUnit64(), "Exported texture reused while leased");
            pool.ReleaseTexture(exported);
            RenderGraphPersistentTexture* recycled = pool.AllocateTexture(desc, "Recycled");
            Check(recycled->GetHandle().ToUnit64() == original.ToUnit64(), "Released texture not reused");
            pool.ReleaseTexture(other);
            pool.ReleaseTexture(recycled);
            RenderGraphStagingBuffer* staging = pool.AllocateStagingBuffer(32);
            const RenderBackendBufferHandle stagingHandle = staging->GetHandle();
            const uint32 value = 0x12345678;
            backend.UpdateBuffer(stagingHandle, 8, &value, sizeof(value));
            Check(backend.buffers.at(stagingHandle.GetIndex())[0] == 0, "UpdateBuffer ignored offset");
            Check(backend.buffers.at(stagingHandle.GetIndex())[8] == 0x78, "UpdateBuffer wrote wrong location");
            pool.BeginFrame(0);
            Check(pool.AllocateStagingBuffer(32)->GetHandle().ToUnit64() == stagingHandle.ToUnit64(), "Staging buffer not recycled");
            RenderGraphPersistentBuffer* exportedBuffer = nullptr;
            const RenderBackendBufferDescription vertexDesc = RenderBackendBufferDescription::Create(4, 4,
                RenderBackendBufferCreateFlags::StructuredBuffer | RenderBackendBufferCreateFlags::ShaderResource);
            const uint32 vertices[] = {1, 2, 3, 4};
            {
                RenderGraph graph(&arena, &pool, nullptr);
                const RenderGraphBufferHandle buffer = graph.CreateBuffer(vertexDesc, "Vertices");
                graph.UploadBufferDeferred(buffer, vertices, sizeof(vertices), RenderGraphSourceDataLifetimeHint::ValidUntilExecution);
                graph.ExportBufferDeferred(buffer, &exportedBuffer);
                graph.AddPass("ReadVertices", RenderGraphPassFlags::Copy, [=](RenderGraphBuilder& builder)
                {
                    builder.ReadBuffer(buffer, RenderBackendResourceState::ShaderResource);
                    return [](RenderBackendCommandList&, const RenderGraphResourceRegistry&) {};
                });
                RenderBackendCommandList commands(&arena);
                graph.Execute(commands);
                bool copied = false;
                for (size_t i = 0; i < commands.GetCommandContainer()->types.size(); ++i)
                {
                    if (commands.GetCommandContainer()->types[i] == RenderBackendCommandType::CopyBuffer)
                    {
                        const RenderBackendCommandCopyBuffer* copy = static_cast<RenderBackendCommandCopyBuffer*>(commands.GetCommandContainer()->commands[i]);
                        Check(copy->bytes == sizeof(vertices), "Vertex upload size changed");
                        copied = true;
                    }
                }
                Check(copied && exportedBuffer != nullptr, "Vertex buffer not uploaded/exported");
            }
            pool.BeginFrame(0);
            RenderGraphPersistentBuffer* concurrentBuffer = pool.AllocateBuffer(vertexDesc, "ConcurrentVertices");
            Check(concurrentBuffer->GetHandle().ToUnit64() != exportedBuffer->GetHandle().ToUnit64(), "Exported vertex buffer reused");
            {
                RenderGraph graph(&arena, &pool, nullptr);
                const RenderGraphBufferHandle buffer = graph.ImportExternalBuffer(exportedBuffer, "Vertices");
                graph.AddPass("ReadAgain", RenderGraphPassFlags::Copy, [=](RenderGraphBuilder& builder)
                {
                    builder.ReadBuffer(buffer, RenderBackendResourceState::ShaderResource);
                    return [](RenderBackendCommandList&, const RenderGraphResourceRegistry&) {};
                });
                RenderBackendCommandList commands(&arena);
                graph.Execute(commands);
                for (RenderBackendCommandType type : commands.GetCommandContainer()->types)
                {
                    Check(type != RenderBackendCommandType::CopyBuffer, "Persistent vertices uploaded again");
                }
            }
            pool.ReleaseBuffer(concurrentBuffer);
            pool.ReleaseBuffer(exportedBuffer);
        }
        {
            RenderGraphResourcePool pool(&backend);
            const RenderBackendTextureDesc textureDesc = RenderBackendTextureDesc::CreateTexture2D(64, 64, 1, RenderBackendTextureFormat::R8G8B8A8Unorm);
            const RenderBackendBufferDescription bufferDesc = RenderBackendBufferDescription::CreateStructured(4, 4);
            RenderGraphPersistentTexture* historyTexture = nullptr;
            RenderGraphPersistentBuffer* historyBuffer = nullptr;

            // Horizon's history-frame pattern imports the old result and exports its replacement.
            for (uint32 frame = 0; frame < 4; ++frame)
            {
                pool.BeginFrame(frame % DefaultFramesInFlight);
                RenderGraphPersistentTexture* previousTexture = historyTexture;
                RenderGraphPersistentBuffer* previousBuffer = historyBuffer;
                {
                    RenderGraph graph(&arena, &pool, nullptr);
                    const RenderGraphTextureHandle previousTextureNode = graph.ImportExternalTexture(previousTexture, "PreviousHistoryTexture");
                    const RenderGraphBufferHandle previousBufferNode = graph.ImportExternalBuffer(previousBuffer, "PreviousHistoryBuffer");
                    const RenderGraphTextureHandle texture = graph.CreateTexture(textureDesc, "HistoryTexture");
                    const RenderGraphBufferHandle buffer = graph.CreateBuffer(bufferDesc, "HistoryBuffer");
                    if (previousTexture && previousBuffer)
                    {
                        graph.AddPass("UpdateHistory", RenderGraphPassFlags::Copy, [=](RenderGraphBuilder& builder)
                        {
                            builder.ReadTexture(previousTextureNode, RenderBackendResourceState::CopySrc);
                            builder.ReadBuffer(previousBufferNode, RenderBackendResourceState::CopySrc);
                            builder.WriteTexture(texture, RenderBackendResourceState::CopyDst);
                            builder.WriteBuffer(buffer, RenderBackendResourceState::CopyDst);
                            return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry)
                            {
                                const RenderBackendTextureHandle srcTexture = registry.GetRenderBackendTextureHandle(previousTextureNode);
                                const RenderBackendBufferHandle srcBuffer = registry.GetRenderBackendBufferHandle(previousBufferNode);
                                const RenderBackendTextureHandle dstTexture = registry.GetRenderBackendTextureHandle(texture);
                                const RenderBackendBufferHandle dstBuffer = registry.GetRenderBackendBufferHandle(buffer);
                                Check(srcTexture.ToUnit64() == previousTexture->GetHandle().ToUnit64(), "History texture identity changed on import");
                                Check(srcBuffer.ToUnit64() == previousBuffer->GetHandle().ToUnit64(), "History buffer identity changed on import");
                                Check(srcTexture.ToUnit64() != dstTexture.ToUnit64(), "History texture reused before its read");
                                Check(srcBuffer.ToUnit64() != dstBuffer.ToUnit64(), "History buffer reused before its read");
                                commands.CopyTexture2D(srcTexture, {0, 0}, 0, dstTexture, {0, 0}, 0, {64, 64});
                                commands.CopyBuffer(srcBuffer, 0, dstBuffer, 0, bufferDesc.size);
                            };
                        });
                    }
                    graph.ExportTextureDeferred(texture, &historyTexture);
                    graph.ExportBufferDeferred(buffer, &historyBuffer);
                    Check(historyTexture == previousTexture && historyBuffer == previousBuffer, "History export was not deferred");
                    RenderBackendCommandList commands(&arena);
                    graph.Execute(commands);
                }
                RenderGraphPersistentTexture* spareTexture = pool.AllocateTexture(textureDesc, "SpareTexture");
                RenderGraphPersistentBuffer* spareBuffer = pool.AllocateBuffer(bufferDesc, "SpareBuffer");
                Check(spareTexture != historyTexture && spareBuffer != historyBuffer, "New history was released by graph destruction");
                if (previousTexture && previousBuffer)
                {
                    Check(spareTexture == previousTexture && spareBuffer == previousBuffer, "Replaced history was not returned to the pool");
                }
                pool.ReleaseTexture(spareTexture);
                pool.ReleaseBuffer(spareBuffer);
            }
            pool.ReleaseTexture(historyTexture);
            pool.ReleaseBuffer(historyBuffer);
        }
        Check(backend.textures.empty() && backend.buffers.empty(), "Pool leaked RHI resources");
        std::cout << "RenderGraph tests passed\n";
        return 0;
    }
}
