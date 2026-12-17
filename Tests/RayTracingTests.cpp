#include "Miku.h"
#include "Rendering/RenderBackend/RenderBackendCommandList.h"
#include "Rendering/ShaderCompiler/ShaderCompilerModule.h"
#include "Foundation/Memory/Memory.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>

using namespace MIKU;

namespace
{
    void Require(bool condition, const char* message)
    {
        if (!condition)
        {
            MIKU_CORE_ERROR("Ray tracing test failed: {}", message);
            std::exit(EXIT_FAILURE);
        }
    }

    std::string CompileTestShader(const std::filesystem::path& root, bool inlineQuery)
    {
        auto path = root / "Tests/Shaders/RayTracing.hlsl";
        std::ifstream stream(path);
        Require(stream.good(), "Cannot open test shader");
        std::string source(std::istreambuf_iterator<char>(stream), {});
        if (inlineQuery) { source = "#define INLINE_QUERY\n" + source; }
        std::string code, error;
        ShaderCompileInput input{path, path.parent_path(), inlineQuery ? "cs_6_6" : "lib_6_6"};
        auto compiler = ShaderCompiler::Open(input, root / "Build/Shaders", &error);
        if (!compiler || !compiler->Compile(source, inlineQuery ? "QueryCS" : "", code, &error)) { Require(false, error.c_str()); }
        return code;
    }
}

void CheckRayTracing(RenderBackend& backend, MemoryArena& arena, const std::filesystem::path& root)
{
    const auto tier = backend.GetRayTracingTier();
    if (tier == RenderBackendRayTracingTier::Unsupported)
    {
        MIKU_CORE_INFO("Skipping ray tracing on a raster-only device");
        return;
    }
    const bool indirect = tier >= RenderBackendRayTracingTier::Tier1_1;
    using Buffer = RenderBackendBufferDescription;
    using Stage = RenderBackendShaderStage;
    using Group = RenderBackendRayTracingShaderGroupDesc;
    using Flags = RenderBackendRayTracingAccelerationStructureBuildFlags;
    using State = RenderBackendResourceState;

    auto createBuffer = [&](const Buffer& desc, const void* data, const char* name)
    {
        auto handle = backend.CreateBuffer(&desc, data, name);
        Require(handle, name);
        return handle;
    };
    // Interleaved positions, a non-zero index offset, and a separate procedural primitive.
    const float positions[][4] = {{0, -.5f, -.5f, 0}, {0, 0, .5f, 0}, {0, .5f, -.5f, 0}};
    const uint16 indices[] = {0, 0, 1, 2};
    const float bounds[] = {-.5f, -.5f, -.5f, .5f, .5f, .5f};
    auto vertices = createBuffer(Buffer::CreateUpload(sizeof(positions)), positions, "Triangle positions");
    auto index = createBuffer(Buffer::CreateUpload(sizeof(indices)), indices, "Triangle indices");
    auto boxes = createBuffer(Buffer::CreateUpload(sizeof(bounds)), bounds, "Box bounds");
    RenderBackendRayTracingBottomLevelAccelerationStructureDesc mesh;
    mesh.flags = Flags::AllowUpdate;
    mesh.geometries.push_back({RenderBackendRayTracingTriangles{vertices, 4, 3, 16, index, 2, 3, RenderBackendIndexType::UINT16}});
    auto triangle = backend.CreateRayTracingBottomLevelAccelerationStructure(&mesh, "Triangle");
    Require(triangle && backend.GetAccelerationStructureSRVBindlessResourceDescriptorIndex(triangle) == -1, "Invalid triangle BLAS");
    std::get<RenderBackendRayTracingTriangles>(mesh.geometries[0].geometry).vertexOffset += 4;
    Require(!backend.CreateRayTracingBottomLevelAccelerationStructure(&mesh, "Overflow"), "Out-of-range vertices were accepted");
    mesh.geometries[0].geometry = RenderBackendRayTracingAabbs{boxes, 0, 1};
    auto box = backend.CreateRayTracingBottomLevelAccelerationStructure(&mesh, "Box");
    Require(box, "Cannot allocate box BLAS");

    RenderBackendRayTracingTopLevelAccelerationStructureDesc scene;
    scene.flags = Flags::AllowUpdate;
    scene.instances.resize(2);
    scene.instances[0].bottomLevel = triangle;
    scene.instances[0].instanceId = 7;
    scene.instances[1].bottomLevel = box;
    scene.instances[1].instanceId = 9;
    scene.instances[1].transform[0][3] = 4.f;
    scene.instances[1].hitGroupOffset = 1;
    auto tlas = backend.CreateRayTracingTopLevelAccelerationStructure(&scene, "Scene");
    const auto sceneIndex = backend.GetAccelerationStructureSRVBindlessResourceDescriptorIndex(tlas);
    Require(tlas && sceneIndex >= 0, "Cannot bind a TLAS");

    auto shader = [&](const std::string& code, Stage stage, const char* entry)
    {
        RenderBackendShaderDesc desc{stage, code.data(), code.size(), entry};
        auto handle = backend.CreateShader(&desc, entry);
        Require(handle, entry);
        return handle;
    };
    auto library = CompileTestShader(root, false);
    RenderBackendRayTracingPipelineStateDesc pipelineDesc;
    pipelineDesc.localConstantCount = 1;
    pipelineDesc.maxPayloadBytes = 4;
    pipelineDesc.shaders = {
        shader(library, Stage::RayGen, "TracePrimary"), shader(library, Stage::Miss, "Background"),
        shader(library, Stage::ClosestHit, "TriangleHit"), shader(library, Stage::Intersection, "IntersectBox"),
        shader(library, Stage::ClosestHit, "BoxHit")
    };
    pipelineDesc.shaderGroupDescs = {Group::CreateRayGen(1)};
    Require(!backend.CreateRayTracingPipelineState(&pipelineDesc, "Bad stage"), "Miss accepted as ray generation");
    pipelineDesc.shaderGroupDescs = {
        Group::CreateRayGen(0), Group::CreateMiss(1), Group::CreateTrianglesHitGroup(2), Group::CreateProceduralHitGroup(3, 4)
    };
    auto pipeline = backend.CreateRayTracingPipelineState(&pipelineDesc, "Trace rays");
    Require(pipeline, "Cannot create DXR pipeline");
    for (auto handle : pipelineDesc.shaders) { backend.DestroyShader(handle); }
    RenderBackendRayTracingShaderBindingTableDesc records{pipeline, {{2, {100}}, {1, {12}}, {3, {300}}}};
    Require(!backend.CreateRayTracingShaderBindingTable(&records, "Missing raygen"), "Shader table without ray generation accepted");
    records.records.push_back({0, {}});
    auto table = backend.CreateRayTracingShaderBindingTable(&records, "Ray records");
    Require(table, "Cannot create shader table");

    // Use the same bindless TLAS in all three paths. Compute also writes the indirect dimensions.
    constexpr uint32 expected[] = {107, 12, 309, 12, 107, 309, 15, 7, 15};
    auto output = createBuffer(Buffer::CreateByteAddress(sizeof(expected)), nullptr, "Ray results");
    auto readback = createBuffer(Buffer::CreateReadback(sizeof(expected)), nullptr, "Ray readback");
    RenderBackendPushConstantValues constants{};
    constants.BindAccelerationStructure(0, sceneIndex);
    constants.BindBufferUAV(1, backend.GetBufferUAVBindlessResourceDescriptorIndex(output));
    auto submit = [&](RenderBackendCommandList& list)
    {
        auto* commands = &list;
        Require(backend.SubmitCommandLists(&commands, 1, {}), "Cannot submit DXR commands");
    };
    RenderBackendCommandList build(&arena);
    build.BuildRayTracingBottomLevelAccelerationStructure(triangle);
    build.BuildRayTracingBottomLevelAccelerationStructure(box);
    build.BuildRayTracingTopLevelAccelerationStructure(tlas);
    build.DispatchRays(pipeline, table, constants, 3, 1, 1);
    submit(build);

    RenderBackendCommandList update(&arena);
    update.UpdateRayTracingBottomLevelAccelerationStructure(triangle, triangle);
    scene.instances[0].transform[0][3] = 2.f;
    update.UpdateRayTracingTopLevelAccelerationStructure(tlas, tlas, scene.instances.data(), uint32(scene.instances.size()));
    scene.instances[0].transform[0][3] = 0.f; // The command must own its input.
    RenderBackendBufferHandle arguments;
    RenderBackendShaderHandle query;
    auto barrier = [&](RenderBackendBufferHandle buffer, State before, State after)
    {
        RenderBackendBarrier transition(buffer, RenderBackendBufferSubresourceRange::Whole, before, after);
        update.Barriers(&transition, 1);
    };
    if (indirect)
    {
        arguments = createBuffer(Buffer::CreateIndirectArguments(16), nullptr, "Ray arguments");
        query = shader(CompileTestShader(root, true), Stage::Compute, "QueryCS");
        constants.OverrideShaderConstantValue(2, 24u);
        constants.BindBufferUAV(3, backend.GetBufferUAVBindlessResourceDescriptorIndex(arguments));
        update.Dispatch(query, constants, 1, 1, 1);
        barrier(arguments, State::UnorderedAccess, State::IndirectArgument);
        constants.OverrideShaderConstantValue(2, 12u);
        update.DispatchRaysIndirect(pipeline, table, constants, arguments, 4);
    }
    else
    {
        constants.OverrideShaderConstantValue(2, 12u);
        update.DispatchRays(pipeline, table, constants, 3, 1, 1);
    }
    barrier(output, State::UnorderedAccess, State::CopySrc);
    update.CopyBuffer(output, 0, readback, 0, sizeof(expected));
    submit(update);
    const auto fence = backend.SignalFrameCompletion();
    Require(fence && backend.WaitForFrameCompletion(fence), "DXR fence failed");
    void* mapped = nullptr;
    backend.MapBuffer(readback, &mapped);
    Require(mapped != nullptr, "Cannot read ray results");
    const auto* results = static_cast<const uint32*>(mapped);
    for (size_t i = 0; i < (indirect ? 9u : 6u); ++i)
    {
        if (results[i] != expected[i])
        {
            MIKU_CORE_ERROR("Ray result {} was {}, expected {}", i, results[i], expected[i]);
            Require(false, "GPU ray result mismatch");
        }
    }
    backend.UnmapBuffer(readback);
    if (query) { backend.DestroyShader(query); }
    if (arguments) { backend.DestroyBuffer(arguments); }
    for (auto buffer : {output, readback, table}) { backend.DestroyBuffer(buffer); }
    backend.DestroyRayTracingPipelineState(pipeline);
    backend.DestroyRayTracingAccelerationStructure(tlas);
    Require(backend.GetAccelerationStructureSRVBindlessResourceDescriptorIndex(tlas) < 0, "Stale TLAS descriptor");
    backend.DestroyRayTracingAccelerationStructure(box);
    backend.DestroyRayTracingAccelerationStructure(triangle);
    for (auto buffer : {vertices, index, boxes}) { backend.DestroyBuffer(buffer); }
    MIKU_CORE_INFO("Verified DXR triangle, procedural hit, miss, BLAS/TLAS updates and shader records. Inline query and indirect dispatch: {}", indirect);
}
