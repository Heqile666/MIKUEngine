#include "AudioTestClip.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Engine/AssetManagement/ShaderAsset.h"
#include "Engine/AssetManagement/ShaderAssetCompiler.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Editor/Document/EditorSceneHistory.h"
#include "Editor/Project/ProjectCreation.h"
#include "Framework/UI/AssetDragDrop.h"
#include "Framework/UI/AssetFileKind.h"
#include "Editor/Thumbnails/MeshThumbnailLoader.h"
#include "Editor/Import/MmdMotionImport.h"
#include "Editor/Viewport/ViewportTools.h"
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include "Editor/AssetTools/ProjectContent.h"
#include "Engine/AssetManagement/RuntimeAssetDatabase.h"
#include "Engine/AssetManagement/SkeletonAsset.h"
#include "Engine/Core/MikuEngine.h"
#include "Rendering/Renderer/Renderer.h"
#include "Engine/World/World.h"
#include "Engine/Materials/MaterialBindings.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Engine/Serialization/MapFile.h"
#include "Foundation/Log/Log.h"
#include "Framework/Viewport/EditorCamera.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/View/SceneView.h"
#include "Rendering/RenderGraph/RenderGraphResourcePool.h"
#include <nlohmann/json.hpp>
#include <stb_image_write.h>
#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <cstdlib>
#include <memory>

using namespace MIKU;

static RenderResources& TestRenderResources()
{
    return MikuEngine::GetInstance()->GetSubsystem<Renderer>()->GetResources();
}

namespace fs = std::filesystem;
using Json = nlohmann::json;

static void Check(bool condition, const std::string& what)
{
    if (!condition) { std::cerr << what << '\n'; std::exit(EXIT_FAILURE); }
}

static ProjectDescriptor LoadProject(const fs::path& file)
{
    std::string diagnostic;
    std::optional<ProjectDescriptor> result = ProjectDescriptor::Load(file, &diagnostic);
    Check(result.has_value(), diagnostic);
    return std::move(*result);
}

static bool Exists(const fs::path& path)
{
    std::error_code ec;
    const bool exists = fs::exists(path, ec);
    Check(!ec, "Cannot inspect " + path.u8string() + ": " + ec.message());
    return exists;
}

static void CheckMeshThumbnails(Renderer& renderer, const fs::path& model)
{
    std::string error;
    const std::optional<MeshThumbnailGeometry> imported = LoadMeshThumbnailGeometry(model, &error);
    Check(imported && !imported->vertices.empty() && imported->vertices.size() % 3 == 0, "Invalid preview triangles: " + error);
    for (const SceneVertex& vertex : imported->vertices)
    {
        Check(glm::all(glm::greaterThanEqual(vertex.position, imported->boundsMin)) &&
              glm::all(glm::lessThanEqual(vertex.position, imported->boundsMax)), "Preview bounds exclude a vertex");
    }
    constexpr uint32 size = 128;
    RenderBackend& backend = *renderer.GetRenderBackend();
    const auto readPixels = [&](RenderBackendTextureHandle texture) {
        Check(bool(texture), "No mesh preview texture");
        void* data = nullptr;
        backend.GetTextureReadbackData(texture, &data, RenderBackendResourceState::ShaderResource);
        Check(data != nullptr, "Cannot read preview pixels");
        const uint8* rgba = static_cast<const uint8*>(data);
        const std::vector<uint8> pixels(rgba, rgba + size * size * 4);
        backend.DestroyTexture(texture);
        return pixels;
    };

    // Two overlapping triangles differ only in depth and their normals. Interior samples
    // distinguish solid shading from a wireframe, and reversing submission exercises depth testing.
    MeshThumbnailGeometry mesh;
    mesh.boundsMin = {-1.f, -1.f, -.1f};
    mesh.boundsMax = {1.f, 1.f, .1f};
    for (float z : {-.1f, .1f})
    {
        const glm::vec3 normal = z > 0 ? glm::vec3(0.f, .8f, .6f) : glm::vec3(0.f, -.8f, .6f);
        for (const glm::vec2 p : {glm::vec2(-1.f, -1.f), glm::vec2(1.f, -1.f), glm::vec2(0.f, 1.f)})
        { mesh.vertices.push_back({{p.x, p.y, z}, normal, {}}); }
    }
    // The Content Browser can submit several previews before displaying or releasing any of them.
    const RenderBackendTextureHandle first = renderer.RenderMeshThumbnail(mesh, size);
    std::rotate(mesh.vertices.begin(), mesh.vertices.begin() + 3, mesh.vertices.end());
    const RenderBackendTextureHandle reversed = renderer.RenderMeshThumbnail(mesh, size);
    mesh.vertices.erase(mesh.vertices.begin(), mesh.vertices.begin() + 3);
    const RenderBackendTextureHandle backOnly = renderer.RenderMeshThumbnail(mesh, size);
    Check(!renderer.IsFrameOpen() && renderer.BeginFrame(), "Standalone thumbnails disturbed the host frame");
    const RenderBackendTextureHandle inFrame = renderer.RenderMeshThumbnail(mesh, size);
    Check(renderer.IsFrameOpen() && renderer.EndFrame(), "Thumbnail rendering prematurely ended the host frame");
    const RenderBackendTextureHandle afterFrame = renderer.RenderMeshThumbnail(mesh, size);
    Check(first != reversed && first != backOnly && reversed != backOnly, "Live mesh thumbnails must have independent textures");
    const std::vector<uint8> both = readPixels(first);
    Check(readPixels(reversed) == both, "Mesh thumbnail occlusion depends on triangle submission order");
    const size_t center = (size * (size / 2) + size / 2) * 4;
    const size_t nearCenter = center + 2 * 4;
    Check(!std::equal(both.begin(), both.begin() + 3, both.begin() + center) &&
          !std::equal(both.begin(), both.begin() + 3, both.begin() + nearCenter), "Preview triangle interior was left empty");
    const std::vector<uint8> back = readPixels(backOnly);
    Check(readPixels(inFrame) == back && readPixels(afterFrame) == back,
          "Interleaving standalone thumbnails and an editor frame changed their pixels");
    Check(!std::equal(back.begin() + center, back.begin() + center + 3, both.begin() + center),
          "The preview shader did not shade different normals");
}

static Json ReadJson(const fs::path& file)
{
    std::ifstream input(file, std::ios::binary);
    Check(input.good(), "Cannot read fixture JSON");
    Json content = Json::parse(input, nullptr, false);
    Check(!content.is_discarded(), "Malformed fixture JSON: " + file.u8string());
    return content;
}

static void WriteJson(const fs::path& file, const Json& json)
{
    std::ofstream output(file, std::ios::binary);
    output << json.dump(2);
    output.close();
    Check(output.good(), "Cannot write fixture JSON");
}

// Create a two-section mesh only in the copied project so both instances exercise the complete asset binding.
static std::string CreateTestMesh(const fs::path& content)
{
    fs::path directory = content / "DocumentTestFixture";
    for (unsigned suffix = 1; Exists(directory); ++suffix)
    {
        directory = content / ("DocumentTestFixture-" + std::to_string(suffix));
    }
    std::error_code ec;
    Check(fs::create_directory(directory, ec), "Cannot create test mesh directory: " + directory.u8string());
    const float vertices[] = {
        -0.5f,-0.5f,0,  0.5f,-0.5f,0,  0.5f,0.5f,0,
        -0.5f,-0.5f,0,  0.5f, 0.5f,0, -0.5f,0.5f,0
    };
    std::ofstream buffer(directory / "quad.bin", std::ios::binary);
    buffer.write(reinterpret_cast<const char*>(vertices), sizeof(vertices));
    buffer.close();
    Check(buffer.good(), "Cannot write fixture geometry");
    const fs::path file = directory / "Quad.gltf";
    WriteJson(file, Json::parse(R"({
        "asset":{"version":"2.0"}, "scene":0, "scenes":[{"nodes":[0]}], "nodes":[{"mesh":0}],
        "buffers":[{"uri":"quad.bin","byteLength":72}], "bufferViews":[{"buffer":0,"byteLength":72}],
        "accessors":[
            {"bufferView":0,"componentType":5126,"count":3,"type":"VEC3","min":[-0.5,-0.5,0],"max":[0.5,0.5,0]},
            {"bufferView":0,"byteOffset":36,"componentType":5126,"count":3,"type":"VEC3","min":[-0.5,-0.5,0],"max":[0.5,0.5,0]}
        ],
        "materials":[{"doubleSided":true,"pbrMetallicRoughness":{"baseColorFactor":[0.2,0.74,0.67,1]}},
                     {"doubleSided":true,"pbrMetallicRoughness":{"baseColorFactor":[0.12,0.43,0.55,1]}}],
        "meshes":[{"primitives":[{"attributes":{"POSITION":0},"material":0},{"attributes":{"POSITION":1},"material":1}]}]
    })"));
    return file.lexically_relative(content).generic_u8string();
}

// Keep the fixture's original two base colors when exporting its authored materials.
static void WriteTestMaterial(const fs::path& file, Json& slot, Json material)
{
    material["version"] = 1;
    material["doubleSided"] = slot.at("doubleSided");
    material["baseColorFactor"] = slot.at("pbrMetallicRoughness").at("baseColorFactor");
    WriteJson(file, material);
    slot["extras"]["mikuMaterial"] = file.filename().generic_u8string();
}

static void WriteTestMaterials(const fs::path& model, Json& gltf, const Json& material)
{
    auto& slots = gltf.at("materials");
    for (size_t index = 0; index < slots.size(); ++index)
    {
        const auto file = model.parent_path() / (model.stem().u8string() + std::to_string(index) + ".mat");
        WriteTestMaterial(file, slots[index], material);
    }
    WriteJson(model, gltf);
}

// Build a map whose sections explicitly reference the same Content asset.
static void PrepareModelMap(const fs::path& file, const SceneAsset& model, const std::string& key)
{
    EntityRegistry level;
    for (size_t i = 0; i < model.sections.size(); ++i)
    {
        const SceneMeshSection& section = model.sections[i];
        const SceneEntity id = level.CreateEntity("Section " + std::to_string(i));
        level.TryGet<VisibilityComponent>(id)->visible = !model.slots.at(section.slotIndex).outlineOnly;
        level.Add<StaticMeshComponent>(id) = {static_cast<uint32>(i), key};
    }
    std::string error;
    Check(SaveMap(file, level, &error), error);
}

class RenderFixture
{
public:
    static constexpr uint32 Width = 768, Height = 448;
    explicit RenderFixture(Renderer& renderer) : renderer(renderer)
    {
        RenderBackendTextureDesc desc = RenderBackendTextureDesc::CreateTexture2D(Width, Height, 1, RenderBackendTextureFormat::R8G8B8A8Unorm);
        desc.initialState = RenderBackendResourceState::ShaderResource;
        texture = renderer.GetRenderGraphResourcePool()->AllocateTexture(desc, "EditorDocumentTest");
        Check(texture, "Cannot prepare document test viewport");
    }
    ~RenderFixture()
    {
        renderer.GetRenderBackend()->FlushRenderDevices();
        renderer.GetRenderGraphResourcePool()->ReleaseTexture(texture);
    }
    std::vector<uint8> CaptureMap(World& world, const fs::path& file)
    {
        SceneCameraPose pose{};
        const bool active = world.GetEntityRegistry().TryGetActiveCamera(pose);
        return Capture(world, file, SceneViewEnvironment::None, 0, active ? &pose : nullptr);
    }
    std::vector<uint8> Capture(World& world, const fs::path& file,
                               SceneViewEnvironment environment = SceneViewEnvironment::None, float orthographicHeight = 0.0f,
                               const SceneCameraPose* pose = nullptr)
    {
        MikuEngine* engine = MikuEngine::GetInstance();
        Check(engine->BeginFrame(), "Cannot begin viewport frame");
        SceneViewDescription desc{};
        world.SyncScene();
        desc.cameraPosition = pose ? pose->position : camera.position;
        desc.cameraForwardVector = pose ? pose->forward : camera.forward;
        if (pose) { desc.cameraUpVector = pose->up; desc.projectionOffset = pose->projectionOffset; }
        desc.verticalFOV = pose ? glm::radians(pose->verticalFovDegrees) : camera.verticalFOV;
        desc.nearClippingPlane = pose ? pose->nearClip : camera.nearClippingPlane;
        desc.farClippingPlane = pose ? pose->farClip : camera.farClippingPlane;
        desc.infiniteFarPlane = pose ? pose->infiniteFarPlane : camera.infiniteFarPlane;
        desc.aspectRatio = float(Width) / Height;
        desc.displayWidth = Width;
        desc.displayHeight = Height;
        desc.displayTexture = texture;
        desc.environment = environment;
        desc.orthographicHeight = orthographicHeight;
        auto family = world.BuildViewFamily({desc});
        Check(renderer.RenderViewFamily(family), "Document viewport draw failed");
        void* data = nullptr;
        renderer.GetRenderBackend()->GetTextureReadbackData(texture->GetHandle(), &data, RenderBackendResourceState::ShaderResource);
        Check(engine->EndFrame(), "Cannot finish viewport frame");
        Check(data != nullptr, "No pixels from the document viewport");
        const uint8* begin = static_cast<const uint8*>(data);
        std::vector<uint8> bytes(begin, begin + size_t(Width) * Height * 4);
        if (!file.empty())
        {
            std::ofstream png(file, std::ios::binary);
            stbi_write_func* const write = [](void* out, void* data, int size) { static_cast<std::ofstream*>(out)->write(static_cast<char*>(data), size); };
            Check(stbi_write_png_to_func(write, &png, Width, Height, 4, bytes.data(), Width * 4) != 0, "Failed to encode capture");
            png.close();
            Check(png.good(), "Failed to write capture");
        }
        return bytes;
    }
    EditorCamera camera;
    uint64 LastFrameDrawCalls() const { return renderer.GetLastFrameDrawCalls(); }
    void CheckProjectionRanges(World& world)
    {
        SceneViewDescription description;
        world.SyncScene();
        description.displayWidth = Width;
        description.displayHeight = Height;
        description.displayTexture = texture;
        description.nearClippingPlane = 0.01f;
        description.farClippingPlane = 2000.0f;
        for (float height : {0.0f, 3.0f})
        {
            description.orthographicHeight = height;
            const SceneView view(world.GetScene(), description);
            Check(view.IsValid(), "Cannot construct depth precision test view");
            const glm::mat4 forward = view.GetForwardDepthProjectionMatrix();
            for (float distance : {description.nearClippingPlane, description.farClippingPlane})
            {
                const glm::vec4 point{0, 0, -distance, 1};
                const glm::vec4 clip = view.GetProjectionMatrix() * point, editor = forward * point;
                const float expected = distance == description.nearClippingPlane ? 1.0f : 0.0f;
                Check(std::abs(clip.z / clip.w - expected) < 0.0001f &&
                      std::abs(editor.z / editor.w - (1.0f - expected)) < 0.0001f, "Camera clipping boundaries changed");
            }
        }
    }
private:
    Renderer& renderer;
    RenderGraphPersistentTexture* texture{};
};

static std::array<size_t, 2> CountPixelChanges(const std::vector<uint8>& first, const std::vector<uint8>& second)
{
    Check(first.size() == size_t(RenderFixture::Width) * RenderFixture::Height * 4 && first.size() == second.size(),
          "Unexpected shader capture dimensions");
    std::array<size_t, 2> changes{};
    for (size_t pixel = 0; pixel < first.size() / 4; ++pixel)
    {
        if (std::memcmp(first.data() + pixel * 4, second.data() + pixel * 4, 4) != 0)
        {
            ++changes[(pixel % RenderFixture::Width) >= RenderFixture::Width / 2];
        }
    }
    return changes;
}

// Two differently shaded surfaces 20 micrometres apart, viewed from 3 metres.
// Each must occlude the other correctly when nearer, regardless of submission order.
static void CheckLayeredSurfaces(World& world, SceneEntity first, SceneEntity second, RenderFixture& viewport)
{
    viewport.CheckProjectionRanges(world);
    EntityRegistry& registry = world.GetEntityRegistry();
    const EditorCamera originalCamera = viewport.camera;
    TransformComponent& a = *registry.TryGet<TransformComponent>(first);
    TransformComponent& b = *registry.TryGet<TransformComponent>(second);
    const glm::vec3 oldA = a.position, oldB = b.position;
    MeshComponent& mesh = *registry.GetMesh(second);
    const glm::vec4 oldTint = mesh.meshTint;
    mesh.meshTint = {1, 0.1f, 0.1f, 1};
    viewport.camera.position = {0, 0, 3};
    viewport.camera.forward = {0, 0, -1};
    viewport.camera.nearClippingPlane = 0.01f;
    viewport.camera.farClippingPlane = 100.0f;
    a.position = b.position = {0, 0, 0};
    VisibilityComponent& visibleA = *registry.TryGet<VisibilityComponent>(first);
    VisibilityComponent& visibleB = *registry.TryGet<VisibilityComponent>(second);
    const auto center = [&]()
    {
        const std::vector<uint8> pixels = viewport.Capture(world, {});
        const size_t offset = (RenderFixture::Height / 2 * RenderFixture::Width + RenderFixture::Width / 2) * 4;
        return std::array<uint8, 3>{pixels[offset], pixels[offset + 1], pixels[offset + 2]};
    };
    visibleB.visible = false;
    const std::array<uint8, 3> colorA = center();
    visibleB.visible = true;
    visibleA.visible = false;
    const std::array<uint8, 3> colorB = center();
    Check(colorA != colorB, "Depth fixture materials must be distinguishable");
    visibleA.visible = true;
    b.position.z = 0.00002f;
    Check(center() == colorB, "Front layer lost depth precision");
    b.position.z = -0.00002f;
    Check(center() == colorA, "Back layer obscured the nearer surface");

    // With an elevated opaque plane, the ground grid is visible only outside its silhouette.
    const glm::vec3 oldRotation = a.rotationDegrees;
    a.position = {0, 0.2f, 0};
    a.rotationDegrees = {-90, 0, 0};
    visibleB.visible = false;
    viewport.camera.position = {0, 1.25f, 2.0f};
    viewport.camera.forward = glm::normalize(-viewport.camera.position);
    for (float orthoHeight : {0.0f, 2.0f})
    {
        visibleA.visible = false;
        const std::vector<uint8> empty = viewport.Capture(world, {}, SceneViewEnvironment::Studio, orthoHeight);
        const std::vector<uint8> ground = viewport.Capture(world, {}, SceneViewEnvironment::StudioWithGrid, orthoHeight);
        visibleA.visible = true;
        const std::vector<uint8> plane = viewport.Capture(world, {}, SceneViewEnvironment::Studio, orthoHeight);
        const std::vector<uint8> combined = viewport.Capture(world, {}, SceneViewEnvironment::StudioWithGrid, orthoHeight);
        size_t visibleGridPixels = 0, coveredGridPixels = 0;
        for (size_t i = 0; i < empty.size(); i += 4)
        {
            if (std::memcmp(&empty[i], &ground[i], 3) == 0) { continue; }
            if (std::memcmp(&empty[i], &plane[i], 3) == 0) { ++visibleGridPixels; }
            else
            {
                ++coveredGridPixels;
                Check(std::memcmp(&plane[i], &combined[i], 3) == 0, "Grid leaked through the elevated opaque plane");
            }
        }
        Check(visibleGridPixels > 1000 && coveredGridPixels > 500, "Missing studio grid or opaque occluder");
    }
    a.rotationDegrees = oldRotation;
    visibleB.visible = true;
    mesh.meshTint = oldTint;
    a.position = oldA;
    b.position = oldB;
    viewport.camera = originalCamera;
}

static void WriteColorStrip(const fs::path& path, const std::array<std::array<uint8, 4>, 2>& rows)
{
    std::ofstream file(path, std::ios::binary);
    stbi_write_func* const write = [](void* user, void* data, int count)
    { static_cast<std::ofstream*>(user)->write(static_cast<const char*>(data), count); };
    Check(stbi_write_png_to_func(write, &file, 1, 2, 4, rows.data(), 4) != 0, "Could not encode shader ramp");
    file.close();
    Check(file.good(), "Could not write shader ramp");
}

static void CheckBufferEditing(EditorSceneDocument& document, World& world, RenderFixture& viewport,
                               SceneEntity left, const fs::path& content, const std::string& shader,
                               const std::vector<uint8>& initial)
{
    ProjectContent browser(content);
    const auto source = content / "Gain.BuFfEr";
    const auto folder = content / "Surfaces";
    const std::string key = "Surfaces/Gain.BuFfEr";
    const auto write = [](const fs::path& file, uint32 word) {
        std::ofstream stream(file, std::ios::binary);
        stream.write(reinterpret_cast<const char*>(&word), sizeof(word));
        Check(stream.good(), "Cannot write test buffer");
    };
    std::string error;
    fs::path imported;
    std::ofstream(source, std::ios::binary) << "bad";
    Check(!browser.Import(source, folder, imported, error) && !Exists(content / key), "Misaligned buffer was imported");
    write(source, 1);
    Check(browser.Import(source, folder, imported, error) && imported == content / key, error);
    bool changed = false;
    const ShaderParameterValue buffer{ShaderParameterType::ByteAddressBuffer, {}, key};
    Check(document.SetShaderParameter({left}, "Body", shader, "GainData", buffer, changed) && changed, document.GetLastError());
    const auto reduced = viewport.Capture(world, {});
    const auto diff = CountPixelChanges(initial, reduced);
    Check(diff[0] > 512 && !diff[1], "A shader buffer was not bound to exactly one mesh");
    const auto used = document.ReferencedFiles();
    Check(std::find(used.begin(), used.end(), imported) != used.end() && !world.GetAssetManager().HasShaderTexture(key),
          "A buffer must be tracked as a live resource independently of texture views");
    Check(document.SaveAs("Surfaces/Buffer.map"), document.GetLastError());
    {
        RuntimeAssetDatabase freshAssets;
        World restored("Buffer override", TestRenderResources());
        EditorSceneDocument reopened(restored, freshAssets, content);
        Check(reopened.OpenWorld("Surfaces/Buffer.map") && viewport.Capture(restored, {}) == reduced,
              "Buffer override changed after reopening the map: " + reopened.GetLastError());
    }
    std::ofstream(imported, std::ios::binary) << "bad";
    Check(!document.ReimportResource(imported) && viewport.Capture(world, {}) == reduced,
          "A failed buffer reload replaced a valid GPU resource");
    write(imported, 0);
    Check(document.ReimportResource(imported) && viewport.Capture(world, {}) == initial, "A buffer reload did not update the draw");
    Check(document.SetShaderParameter({left}, "Body", shader, "GainData", std::nullopt, changed) && changed &&
          viewport.Capture(world, {}) == initial, "Cannot restore the zero buffer");
}

static void CheckShaderSourceSaving(EditorSceneDocument& document, World& world, RenderFixture& viewport,
                                    const std::string& shader, const std::vector<uint8>& previous)
{
    const auto read = [](const fs::path& path) {
        std::ifstream input(path, std::ios::binary);
        Check(bool(input), "Cannot read " + path.u8string());
        return std::string(std::istreambuf_iterator<char>(input), {});
    };
    const auto& root = document.GetContentRoot();
    const std::string unused = "Surfaces/Unassigned.hlsl";
    const std::string source = "\xef\xbb\xbf// @domain Surface\r\nfloat Intensity = 0.25;\r\n"
        "float4 PSMain(VertexOutput input) : SV_Target { return float4(Intensity, 0, 0, 1); }\r\n";
    const auto& assets = world.GetAssetManager();
    bool written = false;
    std::ofstream(root / unused, std::ios::binary) << "unfinished";
    Check(!assets.HasShaderAsset(unused) && document.SaveShaderSource(unused, "unfinished", source, written) && written &&
          assets.HasShaderAsset(unused, ShaderTarget::Surface) && read(root / unused) == source,
          "Saving unassigned HLSL did not preserve the source bytes and compile it: " + document.GetLastError());
    const auto active = assets.FindShader(unused, ShaderTarget::Surface);
    const auto external = source + "// changed externally\r\n";
    std::ofstream(root / unused, std::ios::binary) << external;
    Check(!document.SaveShaderSource(unused, source, "lost edit", written) && !written && !document.GetLastError().empty() &&
          read(root / unused) == external && assets.FindShader(unused, ShaderTarget::Surface) == active,
          "Saving a stale editor buffer replaced an external edit");
    const auto outside = root.parent_path() / "Outside.hlsl";
    std::ofstream(outside, std::ios::binary) << source;
    const auto scene = root / "Surfaces/Parameters.map";
    const auto originalScene = read(scene);
    Check(!document.SaveShaderSource(outside, source, "test", written) && !written && read(outside) == source &&
          !document.SaveShaderSource(scene, originalScene, source, written) && !written && read(scene) == originalScene,
          "Source editing wrote outside Content or overwrote another asset type");

    const auto file = root / shader;
    const auto original = read(file);
    const auto working = assets.FindShader(shader, ShaderTarget::Surface);
    const std::string invalid = "float4 PSMain(VertexOutput input) : SV_Target { return MissingSymbol(); }";
    Check(!document.SaveShaderSource(file, original, invalid, written) && written && read(file) == invalid &&
          document.GetLastError().find("MissingSymbol") != std::string::npos &&
          assets.FindShader(shader, ShaderTarget::Surface) == working && viewport.Capture(world, {}) == previous,
          "Failed HLSL compilation lost the edit, DXC diagnostic or working program");
    Check(document.SaveShaderSource(file, invalid, source, written) && written && document.GetLastError().empty() &&
          assets.GetShaderLayout(shader) && assets.GetShaderLayout(shader)->Find("Intensity") && viewport.Capture(world, {}) != previous,
          "Correcting HLSL did not refresh the layout and drawn pixels");
    Check(document.SaveShaderSource(shader, source, original, written) && written && viewport.Capture(world, {}) == previous,
          "Restoring HLSL did not restore the original shader parameters and pixels");
}

static void CheckShaderParameterEditing(EditorSceneDocument& document, World& world, RenderFixture& viewport,
                                       SceneEntity left, SceneEntity right, const fs::path& content)
{
    const std::string shader = "Surfaces/Parameterized.hlsl";
    const auto writeSource = [&](bool glow) {
        std::ofstream hlsl(content / shader);
        hlsl << "Texture2D Mask;\nByteAddressBuffer GainData;\nfloat Progress = 1.0; // @range(0, 1)\n";
        if (glow) { hlsl << "float GlowStrength = 0.5;\n"; }
        hlsl << "float4 PSMain(VertexOutput input) : SV_Target {\n"
             << "    float3 result = Mask.Sample(linearWrap, input.uv).rgb * Progress;\n"
             << "    if (GainData.Load(0) != 0) { result *= .25; }\n";
        if (glow) { hlsl << "    result *= GlowStrength;\n"; }
        hlsl << "    return float4(result, 1);\n}\n";
        hlsl.close();
        Check(hlsl.good(), "Cannot write parameter shader fixture");
    };
    writeSource(false);
    bool changed = false;
    Check(document.AssignSlotShader({}, {right}, "Body"), document.GetLastError());
    Check(document.AssignShaderToAllSlots(shader, {left, right}), document.GetLastError());
    const std::vector<uint8> initial = viewport.Capture(world, {});
    CheckBufferEditing(document, world, viewport, left, content, shader, initial);
    ShaderParameterValue mask{ShaderParameterType::Texture2D};
    mask.resourceKey = "Surfaces/Sphere.png";
    Check(document.SetShaderParameter({left}, "Body", shader, "Mask", mask, changed) && changed, document.GetLastError());
    const std::vector<uint8> masked = viewport.Capture(world, {});
    const std::array<size_t,2> maskDiff = CountPixelChanges(initial, masked);
    Check(maskDiff[0] > 512 && !maskDiff[1], "Slot texture override leaked into another instance or was not bound");
    ShaderParameterValue white{ShaderParameterType::Texture2D};
    white.resourceKey = ShaderDefaultWhiteTexture;
    Check(document.SetShaderParameter({left}, "Body", shader, "Mask", white, changed) && changed &&
          viewport.Capture(world, {}) == initial, "The explicit white texture did not use the built-in descriptor");
    Check(document.SetShaderParameter({left}, "Body", shader, "Mask", std::nullopt, changed) && changed &&
          viewport.Capture(world, {}) == initial, "Removing a texture override did not restore the shader default");
    Check(document.SetShaderParameter({left}, "Body", shader, "Mask", mask, changed), document.GetLastError());
    mask.resourceKey = "../OtherProject.png";
    Check(!document.SetShaderParameter({left}, "Body", shader, "Mask", mask, changed) && !changed &&
          viewport.Capture(world, {}) == masked, "A failed texture assignment changed the slot");
    std::vector<SceneEntity> selected{right};
    EditorSceneHistory history;
    Check(history.Reset(world.GetEntityRegistry(), selected, true), "Cannot initialize parameter history");
    ShaderParameterValue progress;
    progress.numbers[0] = .32f;
    Check(!document.SetShaderParameter({right}, {}, shader, "Progress", progress, changed) && !changed,
          "Surface parameters must target a slot");
    Check(document.SetShaderParameter({right}, "Body", shader, "Progress", progress, changed) && changed, document.GetLastError());
    history.NotifyEdit();
    Check(history.Commit(world.GetEntityRegistry(), selected), "Cannot commit parameter edit");
    const std::vector<uint8> edited = viewport.Capture(world, {});
    const std::array<size_t,2> progressDiff = CountPixelChanges(masked, edited);
    Check(!progressDiff[0] && progressDiff[1] > 1024, "Slot float override affected the wrong mesh");
    Check(history.Undo(world, selected) && viewport.Capture(world,{}) == masked &&
          history.Redo(world, selected) && viewport.Capture(world,{}) == edited, "Parameter undo / redo lost GPU state");
    Check(document.SaveAs("Surfaces/Parameters.map"), document.GetLastError());
    RuntimeAssetDatabase freshAssets;
    World restored("Parameter overrides", TestRenderResources());
    EditorSceneDocument reopened(restored, freshAssets, content);
    Check(reopened.OpenWorld("Surfaces/Parameters.map") && viewport.Capture(restored,{}) == edited,
          "Reopened parameter overrides changed the rendered pixels: " + reopened.GetLastError());

    Json migratedScene = ReadJson(content / "Surfaces/Parameters.map");
    for (Json& record : migratedScene["persistentLevel"]["entities"])
    {
        Json& entity = record["components"];
        if (entity.contains("staticMesh")) { entity["staticMesh"]["slotOverrides"]["Body"]["shaderAsset"] = "Surfaces/Parameterized.shader"; }
    }
    WriteJson(content / "Surfaces/OldReference.map", migratedScene);
    {
        RuntimeAssetDatabase migratedAssets;
        World migratedWorld("Shader source migration", TestRenderResources());
        EditorSceneDocument migrated(migratedWorld, migratedAssets, content);
        Check(!migrated.OpenWorld("Surfaces/OldReference.map"), "A retired descriptor was redirected to another program");
        Check(migrated.OpenWorld("Surfaces/Parameters.map"), migrated.GetLastError());
        writeSource(true);
        Check(migrated.Reimport(shader) && viewport.Capture(migratedWorld, {}) != edited, "Reimport did not update a referenced HLSL program");
        writeSource(false);
    }

    const std::string transientShader = "Surfaces/Transient.hlsl";
    const std::string modelTexture = "Surfaces/TransientModel.png";
    const std::string sceneTexture = "Surfaces/TransientOverride.png";
    std::ofstream(content / transientShader) << "Texture2D Mask; float4 PSMain(VertexOutput input) : SV_Target { return Mask.Sample(linearWrap, input.uv); }";
    std::error_code copyError;
    Check(fs::copy_file(content / "Surfaces/Sphere.png", content / modelTexture, copyError) &&
          fs::copy_file(content / "Surfaces/Sphere.png", content / sceneTexture, copyError), copyError.message());
    const fs::path model = fs::u8path(world.GetEntityRegistry().GetMesh(left)->asset);
    const std::string transientModel = (model.parent_path() / "Transient.gltf").generic_u8string();
    Json temporaryMesh = ReadJson(content / model);
    WriteTestMaterials(content / transientModel, temporaryMesh,
                       {{"shader", transientShader}, {"parameters", {{"Mask", modelTexture}}}});
    Json failedScene = ReadJson(content / "Surfaces/Parameters.map");
    for (Json& record : failedScene["persistentLevel"]["entities"])
    {
        Json& entity = record["components"];
        if (!entity.contains("staticMesh")) { continue; }
        Json& mesh = entity["staticMesh"];
        mesh["asset"] = transientModel;
        mesh["sectionIndex"] = 700;
        mesh["slotOverrides"]["Body"]["shaderParameters"]["Mask"] = sceneTexture;
        break;
    }
    WriteJson(content / "Surfaces/BadParameters.map", failedScene);
    Check(!reopened.OpenWorld("Surfaces/BadParameters.map") &&
          !restored.GetAssetManager().FindMeshAsset(transientModel) && !restored.GetAssetManager().HasShaderAsset(transientShader) &&
          !restored.GetAssetManager().HasShaderTexture(modelTexture) && !restored.GetAssetManager().HasShaderTexture(sceneTexture) &&
          restored.GetAssetManager().HasShaderTexture("Surfaces/Sphere.png") && viewport.Capture(restored, {}) == edited,
          "A failed open leaked newly registered resources or changed the original scene");

    CheckShaderSourceSaving(document, world, viewport, shader, edited);
    std::ofstream(content / shader) << "TextureCube Mask;\nfloat4 PSMain(VertexOutput input) : SV_Target "
        "{ return Mask.Sample(linearWrap, float3(input.uv, 1)); }";
    Check(!document.Reimport(shader) && document.GetLastError().find("Mask") != std::string::npos &&
          viewport.Capture(world, {}) == edited, "Dimension-changing reimport replaced a bound 2D mask");
    std::ofstream(content / shader) << "// @domain PostProcess\nfloat4 PSMain(VertexOutput input) : SV_Target { return 1; }";
    Check(!document.Reimport(shader) && viewport.Capture(world, {}) == edited, "Post-process shader replaced a surface on reload");
    std::ofstream(content / "Surfaces/ForeignBinding.hlsli") << "Texture2D ForeignTexture;\n";
    std::ofstream(content / shader) << "#include \"ForeignBinding.hlsli\"\n"
        "float4 PSMain(VertexOutput input) : SV_Target { return ForeignTexture.Sample(linearWrap, input.uv); }\n";
    Check(!document.Reimport(shader) && document.GetLastError().find("unsupported resource") != std::string::npos &&
          document.GetLastError().find("ForeignTexture") != std::string::npos && viewport.Capture(world, {}) == edited,
          "A resource present only in compiled HLSL must produce a named reflection error and keep the previous program");
    writeSource(true);
    Check(document.Reimport(shader), document.GetLastError());
    const ShaderParameterLayout* layout = world.GetAssetManager().GetShaderLayout(shader);
    const std::array<size_t,2> glowDiff = CountPixelChanges(edited, viewport.Capture(world,{}));
    Check(layout && layout->Find("GlowStrength") && glowDiff[0] > 512 && glowDiff[1] > 512,
          "Adding a shader parameter failed to update the inspector layout and GPU output");
}

static void CheckSlotTextureEditing(EditorSceneDocument& document, World& world, RenderFixture& viewport,
                                    SceneEntity left, SceneEntity right, const fs::path& content)
{
    const auto leftSlots = world.GetEntityRegistry().GetMesh(left)->slotOverrides;
    const auto rightSlots = world.GetEntityRegistry().GetMesh(right)->slotOverrides;
    const std::string image = "Surfaces/SlotBase.png";
    WriteColorStrip(content / image, {{{185,40,75,255}, {185,40,75,255}}});
    const std::vector<uint8> original = viewport.Capture(world, {});
    std::vector<SceneEntity> selection{left};
    EditorSceneHistory history;
    Check(history.Reset(world.GetEntityRegistry(), selection, true), "Cannot initialize texture history");
    bool changed = false;
    const auto toon = leftSlots.at("Body").shaderAsset;
    const ShaderParameterValue base{ShaderParameterType::Texture2D, {}, image};
    Check(document.SetShaderParameter(selection, "Body", toon, "BaseColorMap", base, changed) && changed,
          "Could not set slot base color: " + document.GetLastError());
    Check(document.SetShaderParameter(selection, "Body", toon, "BaseColorMap", base, changed) && !changed,
          "Reassigning the same slot texture produced a redundant edit");
    const std::vector<uint8> colored = viewport.Capture(world, {});
    const std::array<size_t, 2> diff = CountPixelChanges(original, colored);
    Check(diff[0] > 512 && diff[1] == 0, "Changing one slot's base color affected the wrong pixels");
    Check(!document.SetShaderParameter({left, NullSceneEntity}, "Body", toon, "BaseColorMap", std::nullopt, changed) &&
          !changed && viewport.Capture(world, {}) == colored, "Partial selection changed a valid mesh before failing");
    Check(!document.SetShaderParameter(selection, "Body", toon, "BaseColorMap",
          ShaderParameterValue{ShaderParameterType::Texture2D, {}, "Surfaces/Missing.png"}, changed) &&
          !changed && viewport.Capture(world, {}) == colored, "A missing replacement changed a working texture");
    Check(document.SetShaderParameter(selection, "Body", toon, "ToonRamp",
          ShaderParameterValue{ShaderParameterType::Texture2D, {}, "Surfaces/Flipped.png"}, changed) && changed, document.GetLastError());
    Check(document.SetShaderParameter(selection, "Body", toon, "SphereMode",
          ShaderParameterValue{ShaderParameterType::Float, {0.f}}, changed) && changed, document.GetLastError());
    const std::vector<uint8> edited = viewport.Capture(world, {});
    history.NotifyEdit();
    Check(history.Commit(world.GetEntityRegistry(), selection) &&
          history.Undo(world, selection) && viewport.Capture(world, {}) == original &&
          history.Redo(world, selection) && viewport.Capture(world, {}) == edited,
          "Undo or redo lost a model texture binding");
    WriteColorStrip(content / image, {{{15,15,15,255}, {15,15,15,255}}});
    Check(document.ReimportResource(content / image), document.GetLastError());
    const std::vector<uint8> reimported = viewport.Capture(world, {});
    const std::array<size_t, 2> reimportDiff = CountPixelChanges(edited, reimported);
    Check(reimportDiff[0] > 512 && reimportDiff[1] == 0, "Reloaded texture did not reach the assigned material slot");
    Check(document.SaveAs("Surfaces/SlotTextures.map"), document.GetLastError());
    RuntimeAssetDatabase freshAssets;
    World restored("Restored texture overrides", TestRenderResources());
    EditorSceneDocument reopened(restored, freshAssets, content);
    Check(reopened.OpenWorld("Surfaces/SlotTextures.map") && viewport.Capture(restored, {}) == reimported,
          "A saved slot texture changed after reopening: " + reopened.GetLastError());
    for (const char* name : {"BaseColorMap", "ToonRamp", "SphereMode"})
    { Check(document.SetShaderParameter(selection, "Body", toon, name, std::nullopt, changed) && changed, document.GetLastError()); }
    Check(world.GetEntityRegistry().GetMesh(left)->slotOverrides == leftSlots && viewport.Capture(world, {}) == original &&
          world.GetEntityRegistry().GetMesh(right)->slotOverrides == rightSlots,
          "Resetting the last channel did not restore the original slot bindings");
}

static fs::path StarterShaders(const fs::path& shaderOutput)
{
    return fs::absolute(shaderOutput).parent_path().parent_path() / "Source/MikuEditor/Content/Shaders";
}

static void CheckShaderPixels(const fs::path& shaders, const fs::path& output, RenderFixture& viewport)
{
    const fs::path source = output / "ShaderProject", relocated = output / "RelocatedShaderProject";
    const fs::path content = source / "Content", surfaces = content / "Surfaces";
    const fs::path scene = "Surfaces/Overrides.map";
    std::error_code ec;
    Check(!Exists(source) && !Exists(relocated) && fs::create_directories(surfaces, ec),
          "Cannot create shader test project");
    WriteJson(source / "PixelTests.project", {{"version", 1},
                                                  {"name", "Shader pixel tests"},
                                                  {"contentDirectory", "Content"},
                                                  {"editorStartupMap", scene.generic_u8string()}});
    std::string startupError;
    Check(SaveMap(content / scene, EntityRegistry{}, &startupError), startupError);
    const std::string model = CreateTestMesh(content);
    const fs::path lit = "Surfaces/Lit.hlsl", toon = "Surfaces/Toon.hlsl", unlit = "Surfaces/Unlit.hlsl";
    const fs::path ramp = "Ramp", flipped = "Flipped", custom = "Surfaces/Custom.hlsl";
    const auto templates = StarterShaders(shaders) / "Surfaces";
    for (const auto& file : {lit, toon, unlit, custom})
    { Check(fs::copy_file(templates / (file == custom ? unlit : file).filename(), content / file, ec), "Cannot copy HLSL fixture: " + templates.u8string()); }
    const std::array<uint8, 4> top{245, 180, 85, 255}, bottom{24, 52, 200, 255}, reflection{105, 82, 126, 255};
    WriteColorStrip(surfaces / "Ramp.png", {top, bottom});
    WriteColorStrip(surfaces / "Flipped.png", {bottom, top});
    WriteColorStrip(surfaces / "Sphere.png", {reflection, reflection});
    const fs::path sphereAdd = "SphereAdd", sphereMultiply = "SphereMultiply";
    WriteJson(surfaces / "Broken.shader", {{"version", 1}, {"pixelShader", "Surfaces/Invalid.dxil"}});
    {
        std::ofstream bytes(surfaces / "Invalid.dxil", std::ios::binary);
        bytes << "Not a DXIL program.";
    }
    WriteJson(surfaces / "Escape.shader", {{"version", 1}, {"program", "toon"}, {"rampTexture", "../Outside.png"}});
    WriteJson(source / "Outside.shader", {{"version", 1}, {"program", "unlit"}});
    std::vector<uint8> saved;
    {
        RuntimeAssetDatabase database;
        World world("Shader pixel comparison", TestRenderResources());
        std::string legacyError;
        Check(!world.GetAssetManager().RegisterShaderAsset(content, "Surfaces/Lit.mikushader", &legacyError), "A removed shader extension was accepted");
        EditorSceneDocument document(world, database, content);
        const SceneEntity left = document.AddModel(model, {-0.70f, 0, 0});
        const SceneEntity right = document.AddModel(model, {0.70f, 0, 0});
        Check(left != NullSceneEntity && right != NullSceneEntity, document.GetLastError());
        EntityRegistry& registry = world.GetEntityRegistry();
        const SceneEntity keyLight = registry.CreateEntity("Key light");
        Check(keyLight != NullSceneEntity, "Cannot create shader test light");
        DirectionalLightComponent& light = registry.Add<DirectionalLightComponent>(keyLight);
        light.direction = {0, 0, 1};
        light.intensity = 0.35f;
        CheckLayeredSurfaces(world, left, right, viewport);
        Check(viewport.camera.FrameBounds({-1.5f, -0.8f, -0.1f}, {1.5f, 0.8f, 0.1f}, RenderFixture::Width,
                                          RenderFixture::Height),
              "Cannot frame shader test instances");
        // ResolveSceneColor draws a full-screen triangle even when all mesh instances are hidden.
        constexpr uint64 resolveDraws = 1;
        light.castsShadow = true;
        viewport.Capture(world, {});
        Check(viewport.LastFrameDrawCalls() == resolveDraws + 8, "Expected one shadow draw per opaque section");
        light.castsShadow = false;
        const std::vector<uint8> inherited = viewport.Capture(world, {});
        Check(viewport.LastFrameDrawCalls() == resolveDraws + 4, "Expected two draws per mesh plus the scene resolve");
        registry.TryGet<VisibilityComponent>(right)->visible = false;
        const std::array<size_t, 2> visibleRight = CountPixelChanges(inherited, viewport.Capture(world, {}));
        Check(viewport.LastFrameDrawCalls() == resolveDraws + 2, "Hidden geometry or the previous frame contributed to draw calls");
        registry.TryGet<VisibilityComponent>(left)->visible = false;
        viewport.Capture(world, {});
        Check(viewport.LastFrameDrawCalls() == resolveDraws, "Only the scene resolve should draw when both meshes are hidden");
        std::cout << "Verified two draws per visible mesh and one scene resolve per frame.\n";
        registry.TryGet<VisibilityComponent>(left)->visible = true;
        registry.TryGet<VisibilityComponent>(right)->visible = true;
        Check(visibleRight[0] == 0 && visibleRight[1] > 1024, "The comparison instance did not render in the right half");
        const auto apply = [&](const fs::path& key, SceneEntity target = NullSceneEntity)
        {
            if (target == NullSceneEntity) { target = left; }
            const bool sphere = key == sphereAdd || key == sphereMultiply;
            const bool useRamp = sphere || key == ramp || key == flipped;
            const auto program = useRamp ? toon : key;
            Check(document.AssignShaderToAllSlots(program, {target}), "Cannot assign HLSL: " + document.GetLastError());
            auto& slots = registry.GetMesh(target)->slotOverrides;
            for (auto& entry : slots) { entry.second.shaderParameters.clear(); }
            if (!useRamp) { return; }
            const auto set = [&](const char* name, ShaderParameterValue value) {
                bool edited = false;
                for (const auto& entry : slots)
                {
                    Check(document.SetShaderParameter({target}, entry.first, toon.generic_u8string(), name, value, edited), document.GetLastError());
                }
            };
            set("UseRamp", {ShaderParameterType::Float, {1.f}});
            set("ToonRamp", {ShaderParameterType::Texture2D, {}, key == flipped ? "Surfaces/Flipped.png" : "Surfaces/Ramp.png"});
            if (sphere)
            {
                set("SphereMap", {ShaderParameterType::Texture2D, {}, "Surfaces/Sphere.png"});
                set("SphereMode", {ShaderParameterType::Float, {key == sphereAdd ? 2.f : 1.f}});
            }
        };
        const std::array<fs::path, 4> modes{lit, toon, unlit, ramp};
        std::array<std::vector<uint8>, 4> frames;
        for (size_t i = 0; i < modes.size(); ++i)
        {
            apply(modes[i]);
            frames[i] = viewport.Capture(world, output / ("shader-" + modes[i].stem().u8string() + ".png"));
            for (size_t earlier = 0; earlier < i; ++earlier)
            {
                const std::array<size_t, 2> differences = CountPixelChanges(frames[earlier], frames[i]);
                Check(differences[0] > 1024 && differences[1] == 0,
                      "Distinct shaders must change only the assigned mesh: " + modes[earlier].u8string() + " / " +
                          modes[i].u8string());
                std::cout << modes[earlier].stem().u8string() << " / " << modes[i].stem().u8string() << " changed "
                          << differences[0] << " left pixels and " << differences[1] << " right pixels.\n";
            }
        }
        Check(frames[0] == inherited, "An explicit Lit shader changed the default material");
        apply(flipped);
        const std::array<size_t, 2> vertical =
            CountPixelChanges(frames[3], viewport.Capture(world, output / "shader-flipped-ramp.png"));
        Check(vertical[0] > 1024 && vertical[1] == 0,
              "Swapping the top and bottom ramp texels did not affect toon lighting");
        apply(sphereAdd);
        const std::vector<uint8> sphereAdded = viewport.Capture(world, output / "shader-sphere-add.png");
        {
        const fs::path savedInstance = surfaces / "SavedMaterial.map";
        Check(SaveMap(savedInstance, registry, &legacyError), legacyError);
        RuntimeAssetDatabase coldAssets;
        World reopened("Saved instance", TestRenderResources());
        EditorSceneDocument reopenedDocument(reopened, coldAssets, content);
        Check(reopenedDocument.OpenWorld(savedInstance) && viewport.Capture(reopened, {}) == sphereAdded,
              "Reopening a material lost its parameters: " + reopenedDocument.GetLastError());
        }
        apply(sphereMultiply);
        const std::vector<uint8> sphereMultiplied = viewport.Capture(world, output / "shader-sphere-multiply.png");
        const std::array<size_t, 2> added = CountPixelChanges(frames[3], sphereAdded);
        const std::array<size_t, 2> multiplied = CountPixelChanges(frames[3], sphereMultiplied);
        Check(added[0] > 1024 && multiplied[0] > 1024 && !added[1] && !multiplied[1],
              "Sphere-map modes must change only the assigned instance");
        bool correctBlend = true;
        for (size_t i = 0; i < frames[3].size() && correctBlend; ++i)
        {
            if (i % 4 != 3)
            {
                correctBlend = sphereMultiplied[i] <= frames[3][i] && frames[3][i] <= sphereAdded[i];
            }
        }
        Check(correctBlend, "Sphere-map multiply brightened a color channel or sphere-map add darkened one");
        apply(custom);
        const auto customSlots = registry.GetMesh(left)->slotOverrides;
        const std::vector<uint8> customPixels = viewport.Capture(world, output / "shader-custom.png");
        Check(customPixels == frames[2], "The copied Unlit HLSL produced pixels different from built-in Unlit");
        for (const fs::path& invalid : std::array<fs::path, 3>{
                 surfaces / "Broken.shader", surfaces / "Escape.shader", source / "Outside.shader"})
        {
            bool changed = true;
            Check(!document.AssignShaderToAllSlots(invalid, {left}, &changed) && !changed && !document.GetLastError().empty() &&
                      registry.GetMesh(left)->slotOverrides == customSlots &&
                      viewport.Capture(world, {}) == customPixels,
                  "Invalid shader changed the visible instance: " + invalid.u8string());
        }
        apply({});
        Check(viewport.Capture(world, output / "shader-cleared.png") == inherited,
              "Clearing the override did not restore the entire frame");
        apply(sphereAdd);
        Check(document.AssignShaderToAllSlots(custom, {right}), document.GetLastError());
        const std::vector<uint8> secondCustom = viewport.Capture(world, {});
        const std::array<size_t, 2> assignedRight = CountPixelChanges(secondCustom, sphereAdded);
        Check(assignedRight[0] == 0 && assignedRight[1] > 1024,
              "Applying the custom shader to the second instance changed the first");

        apply(sphereMultiply, right);
        const std::vector<uint8> assignedPixels = viewport.Capture(world, {});
        for (SceneEntity entity : {left, right})
        {
            Json asset = ReadJson(content / model);
            Json surface = {{"shader", toon.generic_u8string()},
                {"parameters", {{"ToonRamp", "Surfaces/Ramp.png"}, {"UseRamp", 1},
                {"SphereMap", "Surfaces/Sphere.png"}, {"SphereMode", entity == left ? 2 : 1}}}};
            asset["materials"][0]["name"] = "Body";
            const fs::path path = fs::path(model).parent_path() / (entity == left ? "Add.gltf" : "Multiply.gltf");
            WriteTestMaterials(content / path, asset, surface);
            Check(document.AssignModel(path, {entity}), document.GetLastError());
        }
        Check(document.AssignShaderToAllSlots(toon, {left, right}) && viewport.Capture(world, {}) == assignedPixels,
              "One shared shader did not reproduce the two material texture bindings");
        CheckSlotTextureEditing(document, world, viewport, left, right, content);
        Check(document.AssignSlotShader(custom, {right}, "Body"), document.GetLastError());
        saved = viewport.Capture(world, output / "shader-saved.png");
        const std::array<size_t, 2> slotChange = CountPixelChanges(assignedPixels, saved);
        Check(slotChange[0] == 0 && slotChange[1] > 512, "A named slot override changed the wrong instance");
        Check(document.SaveAs(scene), document.GetLastError());
        CheckShaderParameterEditing(document, world, viewport, left, right, content);
    }
    fs::rename(source, relocated, ec);
    Check(!ec, "Could not relocate the shader project: " + ec.message());
    const ProjectDescriptor project = LoadProject(relocated / "PixelTests.project");
    RuntimeAssetDatabase database;
    World fresh("Relocated shader project", TestRenderResources());
    EditorSceneDocument reopened(fresh, database, project.contentDirectory);
    Check(reopened.OpenWorld(project.editorStartupMap), reopened.GetLastError());
    Check(viewport.Capture(fresh, output / "shader-relocated.png") == saved,
          "Reopening the relocated project changed the ramp or custom pixel shader");
    std::cout << "Relocated shader project matched " << saved.size() << " RGBA bytes.\n";
}

static void CheckSkeletalMotion(EditorSceneDocument& document, World& world, RuntimeAssetDatabase& database, SceneEntity entity,
                                const std::string& bone, const fs::path& output, RenderFixture& viewport)
{
    const std::string key = "TestMotion.anim";
    SkeletalMeshComponent& rig = *world.GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity);
    rig.boneRotations.clear();
    rig.animationLoop = true;
    rig.animationAutoPlay = false;
    AnimationClip source;
    source.duration = 1.f;
    BoneTrack track;
    track.bone = bone;
    track.keys = {{0.f, {}}, {.5f, {{.12f, .06f, 0.f}, glm::angleAxis(.5f, glm::vec3(0,0,1))}}, {1.f, {}}};
    source.tracks.push_back(std::move(track));
    std::string error;
    const fs::path clipFile = document.GetContentRoot() / key;
    Check(world.SaveAnimationClip(clipFile, rig.asset, key, source, &error), error);
    const MeshAssetInfo* target = world.GetAssetManager().FindMeshAsset(rig.asset);
    Check(target != nullptr, "Target mesh disappeared");
    if (!target->skeletonAsset.empty())
    {
        AnimationClip saved;
        Check(saved.Load(clipFile, &error) && saved.skeletonAsset == target->skeletonAsset,
              "Saving a bound clip did not record its skeleton");
        SkeletonAsset other;
        Check(other.Load(document.GetContentRoot() / fs::u8path(saved.skeletonAsset), &error), error);
        const std::string badKey = "WrongReference.skeleton";
        other.bones.at(bone).localBind[3][0] += 0.2f;
        Check(other.Save(document.GetContentRoot() / badKey, &error), error);
        saved.skeletonAsset = badKey;
        Check(!world.IsAnimationCompatible(rig.asset, saved, &error) && error.find(bone) != std::string::npos &&
              !world.PreviewAnimationClip(entity, saved, &error) && !world.RegisterAnimationClip(rig.asset, key, saved, &error) &&
              !world.SaveAnimationClip(clipFile, rig.asset, key, saved, &error), "A mismatched bind pose was accepted");
        AnimationClip preserved;
        Check(preserved.Load(clipFile, &error) && preserved.skeletonAsset == target->skeletonAsset,
              "A failed binding replaced the saved animation");
        fs::remove(document.GetContentRoot() / badKey);
    }
    rig.animationClip = key;
    const std::vector<uint8> start = viewport.Capture(world, {});
    world.SetAnimationTime(entity, .5f);
    const std::vector<uint8> middle = viewport.Capture(world, output / "animation-half.png");
    Check(middle != start && viewport.Capture(world, {}) == middle, "Animation seek did not deform the model deterministically");
    world.SetAnimationTime(entity, 0.f);
    Check(viewport.Capture(world, {}) == start, "Seeking backwards did not restore frame zero");
    const SceneEntity copy = world.GetEntityRegistry().DuplicateEntity(entity);
    world.SetAnimationTime(copy, .25f);
    world.SetAnimationPlaying(entity, true);
    world.AdvanceAnimations(1.5f);
    Check(world.GetAnimationTime(entity) == .5f && world.GetAnimationTime(copy) == .25f,
          "Instances of the same rig share a clock or looping discarded elapsed time");
    auto& entities = world.GetEntityRegistry();
    Check(entities.SetParent(copy, entity), "Cannot attach the secondary mesh");
    auto& follower = *entities.TryGet<SkeletalMeshComponent>(copy);
    const auto leaderPose = world.GetSkeletonPose(entity);
    const auto independentPose = world.GetSkeletonPose(copy);
    Check(leaderPose.modelTransforms && independentPose.modelTransforms &&
          *leaderPose.modelTransforms != *independentPose.modelTransforms,
          "Parenting alone must not synchronize separately animated meshes");
    follower.followParentPose = true;
    Check(world.GetPoseSource(copy) == entity &&
          *world.GetSkeletonPose(copy).modelTransforms == *leaderPose.modelTransforms,
          "A following mesh did not pick up the parent's pose");
    Check(entities.SetParent(copy, NullSceneEntity) && world.GetPoseSource(copy) == copy &&
          *world.GetSkeletonPose(copy).modelTransforms != *leaderPose.modelTransforms,
          "Detaching did not restore independent playback");
    world.GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity)->animationLoop = false;
    world.AdvanceAnimations(2.f);
    Check(world.GetAnimationTime(entity) == 1.f && !world.IsAnimationPlaying(entity), "Non-looping playback did not stop at the last key");
    world.GetEntityRegistry().DestroyEntity(copy);
    world.SetAnimationTime(entity, .5f);
    Check(document.SaveAs("RoundtripAnimation.map"), document.GetLastError());
    World reopenedWorld("Reopened animation", TestRenderResources());
    EditorSceneDocument reopened(reopenedWorld, database, document.GetContentRoot());
    Check(reopened.OpenWorld(document.GetPath()), reopened.GetLastError());
    SceneEntity animated = NullSceneEntity;
    for (SceneEntity candidate : reopenedWorld.GetEntityRegistry().GetEntities())
    {
        const SkeletalMeshComponent* mesh = reopenedWorld.GetEntityRegistry().TryGet<SkeletalMeshComponent>(candidate);
        if (mesh && mesh->animationClip == key) { animated = candidate; break; }
    }
    Check(animated != NullSceneEntity && reopenedWorld.GetAnimationTime(animated) == 0.f,
          "Reopened scene lost its clip or saved transient playback time");
    reopenedWorld.SetAnimationTime(animated, .5f);
    Check(viewport.Capture(reopenedWorld, {}) == middle, "Portable animation changed its pose after save/reopen");
    AnimationClip invalid = source;
    invalid.tracks.front().bone = "__missing_joint__";
    const nlohmann::json savedClip = ReadJson(clipFile);
    Check(!reopenedWorld.SaveAnimationClip(clipFile, reopenedWorld.GetEntityRegistry().GetMesh(animated)->asset, key, invalid, &error) &&
          ReadJson(clipFile) == savedClip && viewport.Capture(reopenedWorld, {}) == middle,
          "Failed animation save changed the existing clip on disk or its live pose");
    const std::string& targetKey = reopenedWorld.GetEntityRegistry().GetMesh(animated)->asset;
    const fs::path meshPath = document.GetContentRoot() / fs::u8path(targetKey);
    Check(!reopened.SaveBakedMotion(clipFile, meshPath, invalid, {}) && ReadJson(clipFile) == savedClip &&
          viewport.Capture(reopenedWorld, {}) == middle, "Incompatible reimport replaced the working motion");
    AnimationClip edited = source;
    edited.tracks.front().keys[1].pose.translation *= -1.f;
    Check(reopened.SaveBakedMotion(clipFile, meshPath, edited, savedClip.value("skeleton", std::string{})), reopened.GetLastError());
    Check(viewport.Capture(reopenedWorld, {}) != middle && ReadJson(clipFile) != savedClip,
          "Reimported keys did not reach the file and already playing instances");
    // Reload from the saved artifact is an explicit action for clips without import metadata.
    Check(source.Save(clipFile, &error) && reopened.ReloadSavedAnimation(clipFile), reopened.GetLastError());
    Check(viewport.Capture(reopenedWorld, {}) == middle, "Reload saved clip failed to restore its pose");
    MmdImportRequest request;
    Check(!ResolveMmdReimport(source, output, document.GetContentRoot(), request, error), "A handmade clip acquired a VMD recipe");
    const fs::path pmx = output / "source model.pmx", vmd = output / "source motion.vmd";
    std::ofstream(pmx) << "model";
    std::ofstream(vmd) << "motion";
    edited.sourceFrameRate = 30;
    edited.sampleRate = 120;
    edited.importSource = AnimationImportSource{vmd.filename().generic_u8string(), pmx.generic_u8string(),
                                               meshPath.lexically_relative(output).generic_u8string()};
    Check(ResolveMmdReimport(edited, output, document.GetContentRoot(), request, error) &&
          request.motion == vmd && request.model == pmx && request.targetMesh == meshPath && request.sampleRate == 120,
          "Reimport did not recover the stored bake recipe: " + error);
    edited.importSource->motion = "missing.vmd";
    Check(!ResolveMmdReimport(edited, output, document.GetContentRoot(), request, error) && error.find("missing.vmd") != std::string::npos,
          "Missing VMD diagnostic did not identify the source");
}

// Exercise the editor document path when the supplied project contains a skinned character.
static void CheckSkeletonAssignment(const fs::path& model, const fs::path& contentRoot)
{
    if (!AssetFileExtensions::Equals(model.extension().u8string(), ".gltf")) { return; }
    ProjectContent content(contentRoot);
    Json doc = ReadJson(model);
    for (Json& skin : doc["skins"])
    { if (skin.contains("extras")) { skin["extras"].erase("mikuSkeleton"); } }
    std::string chunk = doc.dump();
    chunk.append((4 - chunk.size() % 4) % 4, ' ');
    const std::array<std::uint32_t, 5> header{0x46546c67, 2, static_cast<std::uint32_t>(20 + chunk.size()),
                                              static_cast<std::uint32_t>(chunk.size()), 0x4e4f534a};
    const fs::path binary = model.parent_path() / "AssignmentTest.glb";
    std::ofstream stream(binary, std::ios::binary);
    stream.write(reinterpret_cast<const char*>(header.data()), sizeof(header));
    stream << chunk;
    stream.close();
    const fs::path sidecar = contentRoot / "AssignmentTest.skeleton";
    std::string error;
    Check(!content.AssignSkeleton(binary, sidecar, error, [] { return false; }) && !Exists(sidecar),
          "Failed reimport published a new skeleton");
    Check(content.AssignSkeleton(binary, sidecar, error) && Exists(sidecar), error);
    const std::optional<SceneAsset> rig = SceneAsset::Load(binary, &error);
    Check(rig && rig->skeletonAsset == sidecar.filename().u8string(), "Generated shared skeleton missing from the GLB");
    std::vector<fs::path> dependencies;
    Check(content.Dependencies(binary, dependencies, error) && std::find(dependencies.begin(), dependencies.end(), sidecar) != dependencies.end(),
          "Shared skeleton not included in the model's dependency list");
    const fs::path text = model.parent_path() / "AssignmentTest.gltf";
    WriteJson(text, doc);
    Check(content.AssignSkeleton(text, sidecar, error), error);
    const std::optional<SceneAsset> reused = SceneAsset::Load(text, &error);
    Check(reused && reused->skeletonAsset == rig->skeletonAsset, "Second mesh failed to share the GLB skeleton");
    fs::remove(binary);
    fs::remove(text);
    fs::remove(sidecar);
}

static void CheckSkeletalEditing(const ProjectDescriptor& project, const fs::path& output, RenderFixture& viewport)
{
    if (!EditorSceneDocument::IsWorldFile(project.editorStartupMap)) { return; }
    RuntimeAssetDatabase assets;
    World world("Skeletal editing", TestRenderResources());
    EditorSceneDocument document(world, assets, project.contentDirectory);
    Check(document.OpenWorld(project.editorStartupMap), document.GetLastError());
    EntityRegistry& registry = world.GetEntityRegistry();
    SceneEntity entity = NullSceneEntity;
    for (SceneEntity candidate : registry.GetEntities())
    {
        if (registry.TryGet<SkeletalMeshComponent>(candidate)) { entity = candidate; break; }
    }
    if (entity == NullSceneEntity) { return; }
    const std::string assetKey = registry.GetMesh(entity)->asset;
    CheckSkeletonAssignment(project.contentDirectory / fs::u8path(assetKey), project.contentDirectory);
    const SceneAsset* source = assets.ImportAsset(project.contentDirectory / fs::u8path(assetKey));
    Check(source && source->skeleton && !source->skinWeights.empty(), "Expected imported bone weights");
    const MeshAssetInfo* info = world.GetAssetManager().FindMeshAsset(assetKey);
    Check(info && !info->slots.empty() && info->boneNames.size() == source->skeleton->bones.size(),
          "Mesh metadata differs from the source skeleton");
    Check(info->sectionSlots.size() == source->sections.size(),
          "Imported texture metadata did not cover all material slots");
    for (std::size_t i = 0; i < source->sections.size(); ++i)
    {
        const auto& slot = source->slots[source->sections[i].slotIndex];
        const auto& material = info->slots.at(info->sectionSlots[i]).material;
        Check(material.asset == slot.material.asset && material.shader == slot.material.shader &&
              material.parameters == slot.material.parameters,
              "The inspector would show another material's textures for " + slot.name);
    }
    glm::vec3 low, high;
    Check(world.GetEntityMeshBounds(entity, low, high) && viewport.camera.FrameBounds(low, high, RenderFixture::Width, RenderFixture::Height),
          "Cannot frame the skeletal instance");
    const std::vector<uint8> bind = viewport.Capture(world, output / "skeletal-bind.png");
    std::vector<float> scores(info->boneNames.size(), 0.f);
    for (const SkinInfluences& vertex : source->skinWeights)
    {
        for (int i = 0; i < 4; ++i) { if (vertex.weights[i] > 0) { scores.at(vertex.joints[i]) += vertex.weights[i]; } }
    }
    const size_t index = std::distance(scores.begin(), std::max_element(scores.begin(), scores.end()));
    const std::string bone = source->skeleton->bones[index].name;
    std::vector<SceneEntity> selected{entity};
    EditorSceneHistory history;
    Check(history.Reset(registry, selected, true), "Cannot snapshot the reference pose");
    const auto savedMotion = registry.TryGet<SkeletalMeshComponent>(entity)->secondaryMotion;
    auto editedMotion = savedMotion;
    editedMotion.thigh.enabled = !savedMotion.thigh.enabled;
    registry.TryGet<SkeletalMeshComponent>(entity)->secondaryMotion = editedMotion;
    history.NotifyEdit();
    Check(history.Undo(world, selected) && registry.TryGet<SkeletalMeshComponent>(entity)->secondaryMotion == savedMotion &&
          history.Redo(world, selected) && registry.TryGet<SkeletalMeshComponent>(entity)->secondaryMotion == editedMotion &&
          history.Undo(world, selected), "Motion-only property edits did not undo and redo");
    registry.TryGet<SkeletalMeshComponent>(entity)->boneRotations[bone] = {0.f, 0.f, 24.f};
    history.NotifyEdit();
    Check(history.Commit(registry, selected), "Cannot record pose edit");
    const std::vector<uint8> posed = viewport.Capture(world, output / "skeletal-posed.png");
    Check(posed != bind && history.Undo(world, selected) && viewport.Capture(world, {}) == bind &&
          history.Redo(world, selected) && viewport.Capture(world, {}) == posed, "Pose, undo or redo changed incorrect pixels");
    Check(document.SaveAs("RoundtripPose.map"), document.GetLastError());
    World reopenedWorld("Reopened pose", TestRenderResources());
    EditorSceneDocument reopened(reopenedWorld, assets, project.contentDirectory);
    Check(reopened.OpenWorld(document.GetPath()) && viewport.Capture(reopenedWorld, {}) == posed, "Saved pose changed on reopen");
    const SceneEntity another = document.AddModel(fs::u8path(assetKey), {4,0,0});
    Check(another != NullSceneEntity && registry.TryGet<SkeletalMeshComponent>(another) &&
          registry.TryGet<SkeletalMeshComponent>(another)->boneRotations.empty(), "A new copy inherited another instance's pose");
    registry.TryGet<SkeletalMeshComponent>(another)->sectionPhysics[0].settings.asset = "Local.secondarymotion";
    const auto files = document.ReferencedFiles();
    Check(std::find(files.begin(), files.end(), document.GetContentRoot() / "Local.secondarymotion") != files.end(),
          "Live section preset omitted from editor references");
    Check(document.AssignModel(fs::u8path(assetKey), {another}) &&
          registry.TryGet<SkeletalMeshComponent>(another)->sectionPhysics.count(0),
          "Reassigning the same mesh lost section settings");
    // Simulate recovering a reference to a missing model. Its old section IDs are no longer meaningful.
    registry.GetMesh(another)->asset = "Missing.gltf";
    Check(document.AssignModel(fs::u8path(assetKey), {another}) &&
          registry.TryGet<SkeletalMeshComponent>(another)->sectionPhysics.empty(),
          "A replacement mesh inherited stale section settings");
    Check(!document.AssignSlotShader({}, {entity}, "__absent_material_slot__"), "Unknown slot was accepted");
    CheckSkeletalMotion(document, world, assets, entity, bone, output, viewport);
    std::cout << "Verified one skinned instance with " << info->boneNames.size() << " bones, "
              << info->slots.size() << " material slots, pose undo/redo and exact rendered save/reopen.\n";
}

static void CheckMultiAssetWorld(const ProjectDescriptor& project, const fs::path& file, const fs::path& output, RenderFixture& viewport)
{
    std::vector<uint8> before;
    size_t entityCount = 0;
    std::vector<std::string> originalKeys;
    {
        World world("Multi-asset world", TestRenderResources());
        RuntimeAssetDatabase database;
        EditorSceneDocument document(world, database, project.contentDirectory);
        Check(document.OpenWorld(file), document.GetLastError());
        EntityRegistry& registry = world.GetEntityRegistry();
        entityCount = registry.GetEntities().size();
        std::map<std::string, std::vector<SceneEntity>> groups;
        glm::vec3 minimum((std::numeric_limits<float>::max)()), maximum(-minimum);
        for (const SceneEntity entity : registry.GetEntities())
        {
            const MeshComponent* mesh = registry.GetMesh(entity);
            if (!mesh || !registry.TryGet<VisibilityComponent>(entity)->visible) { continue; }
            glm::vec3 localMin, localMax;
            Check(!mesh->asset.empty() && world.GetEntityMeshBounds(entity, localMin, localMax), "World has a missing visible mesh");
            groups[mesh->asset].push_back(entity);
            if (mesh->isSky || !mesh->includeInSceneBounds) { continue; }
            const glm::mat4 transform = registry.GetWorldTransform(entity);
            for (unsigned i = 0; i < 8; ++i)
            {
                const glm::vec4 corner(i & 1 ? localMax.x : localMin.x, i & 2 ? localMax.y : localMin.y,
                                       i & 4 ? localMax.z : localMin.z, 1.0f);
                const glm::vec3 point(transform * corner);
                minimum = glm::min(minimum, point);
                maximum = glm::max(maximum, point);
            }
        }
        Check(groups.size() >= 2, "The optional world must contain at least two distinct visible model assets");
        if (registry.GetActiveCamera() == NullSceneEntity)
        { Check(viewport.camera.FrameBounds(minimum, maximum, RenderFixture::Width, RenderFixture::Height), "Invalid world bounds"); }
        before = viewport.CaptureMap(world, output / "world.png");
        for (const std::pair<const std::string, std::vector<SceneEntity>>& group : groups)
        {
            originalKeys.push_back(group.first);
            for (SceneEntity entity : group.second) { registry.TryGet<VisibilityComponent>(entity)->visible = false; }
            bool contributes = viewport.CaptureMap(world, {}) != before;
            if (!contributes && std::all_of(group.second.begin(), group.second.end(),
                [&](SceneEntity entity) { return registry.GetMesh(entity)->isSky; }))
            {
                // A studio set may cover the entire sky from the saved camera. Test it against an empty frame.
                for (const auto& item : groups)
                { for (SceneEntity entity : item.second) { registry.TryGet<VisibilityComponent>(entity)->visible = false; } }
                const auto clear = viewport.CaptureMap(world, {});
                for (SceneEntity entity : group.second) { registry.TryGet<VisibilityComponent>(entity)->visible = true; }
                contributes = viewport.CaptureMap(world, output / "sky.png") != clear;
                for (const auto& item : groups)
                { for (SceneEntity entity : item.second) { registry.TryGet<VisibilityComponent>(entity)->visible = true; } }
            }
            for (SceneEntity entity : group.second) { registry.TryGet<VisibilityComponent>(entity)->visible = true; }
            Check(contributes, "World asset contributed no visible pixels: " + group.first);
        }
        Check(document.Save(), document.GetLastError());
    }
    World reopened("Saved world", TestRenderResources());
    RuntimeAssetDatabase database;
    EditorSceneDocument document(reopened, database, project.contentDirectory);
    Check(document.OpenWorld(file), document.GetLastError());
    Check(reopened.GetEntityRegistry().GetEntities().size() == entityCount, "Saved world changed the entity count");
    for (const std::string& key : originalKeys) { Check(reopened.GetAssetManager().FindMeshAsset(key), "Saved world lost a model"); }
    Check(viewport.CaptureMap(reopened, output / "world-reopened.png") == before, "Multi-asset world changed after save and reopen");
    std::cout << "World save/reopen matched every RGBA byte with " << originalKeys.size()
              << " independently visible assets and " << entityCount << " entities.\n";
}

static void CheckBinarySlotReferences(ProjectContent& content, Json model, const fs::path& source,
                                      const fs::path& destination)
{
    const fs::path binary = source.parent_path() / "Packed.glb";
    model["buffers"][0].erase("uri");
    std::string json = model.dump();
    json.append((4 - json.size() % 4) % 4, ' ');
    std::ifstream meshBytes(source.parent_path() / "quad.bin", std::ios::binary);
    const std::string vertices(std::istreambuf_iterator<char>(meshBytes), {});
    const std::array<std::uint32_t, 5> header{0x46546c67, 2, static_cast<std::uint32_t>(28 + json.size() + vertices.size()),
                                             static_cast<std::uint32_t>(json.size()), 0x4e4f534a};
    const std::array<std::uint32_t, 2> chunk{static_cast<std::uint32_t>(vertices.size()), 0x004e4942};
    std::ofstream packed(binary, std::ios::binary);
    packed.write(reinterpret_cast<const char*>(header.data()), sizeof(header));
    packed << json;
    packed.write(reinterpret_cast<const char*>(chunk.data()), sizeof(chunk));
    packed << vertices;
    packed.close();
    Check(packed.good(), "Cannot encode binary mesh fixture");

    std::string error;
    fs::path imported;
    Check(content.Import(binary, destination, imported, error), "Cannot package GLB texture and shader dependencies: " + error);
    const fs::path moved = destination / "Relocated.glb";
    Check(content.Change(ContentChange::Move, imported, moved, {}, error), "Cannot move a single GLB: " + error);
    std::vector<fs::path> dependencies;
    Check(content.Dependencies(moved, dependencies, error) &&
          dependencies == std::vector<fs::path>{imported.parent_path() / "Body surface.mat"} &&
          Exists(imported.parent_path() / "Reflection bright.png"),
          "Moving the GLB changed its material reference or lost a texture");
    std::ifstream relocated(moved, std::ios::binary);
    const std::string bytes(std::istreambuf_iterator<char>(relocated), {});
    Check(bytes.size() > vertices.size() && bytes.compare(bytes.size() - vertices.size(), vertices.size(), vertices) == 0 &&
          SceneAsset::Load(moved, &error).has_value(), "Rewriting a GLB URI damaged its geometry chunk: " + error);
}

static void CheckOfflineShaderDependencies(const fs::path& external, const fs::path& shaders)
{
    std::error_code ec;
    fs::create_directories(external / "Shared" / "nested", ec);
    Check(!ec, "Cannot create the shader import fixture");
    const fs::path shader = external / "Ink.hlsl";
    std::ofstream(shader) << "#define COMMON \"Shared/Common.hlsli\"\n#include COMMON\n"
        "float4 PSMain(VertexOutput input) : SV_Target { return InkColor(input.uv); }\n";
    std::ofstream(external / "Shared" / "Common.hlsli") << "#include \"nested/Color.hlsli\"\n";
    std::ofstream(external / "Shared" / "nested" / "Color.hlsli")
        << "float4 InkColor(float2 uv) { return float4(uv, 0, 1); }\n";
    const ProjectContent source(external, shaders);
    std::vector<fs::path> dependencies;
    std::string error;
    Check(source.Dependencies(shader, dependencies, error) && dependencies.size() == 2,
          "Could not inspect shader includes before starting the renderer: " + error);
    const ProjectContent missingCompiler(external, external / "MissingShaderDirectory");
    Check(!missingCompiler.Dependencies(shader, dependencies, error) && !error.empty(),
          "Dependency scan ignored the configured shader directory");
}

static void CheckShaderSourceDependencies(const ProjectDescriptor& project, const fs::path& external, const fs::path& shaders)
{
    const fs::path shader = external / "Ink.hlsl";
    ProjectContent content(project.contentDirectory, shaders);
    std::string error;
    const fs::path destination = project.contentDirectory / "ShaderImport";
    fs::path imported;
    Check(content.Create(destination, true, error) && content.Import(shader, destination, imported, error), error);
    const fs::path leaf = imported.parent_path() / "Shared" / "nested" / "Color.hlsli";
    std::vector<fs::path> references;
    Check(content.Dependencies(imported, references, error) && references.size() == 2 &&
          std::find(references.begin(), references.end(), leaf) != references.end() && Exists(leaf),
          "Imported shader lost its nested include: " + error);
    Check(content.Referencers(leaf, references, error) && references == std::vector<fs::path>{imported} &&
          !content.Change(ContentChange::Delete, leaf, {}, {}, error), "A referenced HLSL include could be deleted");
    Check(GetAssetFileKind(imported) == AssetFileKind::Shader, "Imported HLSL is missing from the shader list");
    World world("Imported shader", TestRenderResources());
    Check(world.GetAssetManager().RegisterShaderAsset(project.contentDirectory, imported.lexically_relative(project.contentDirectory).generic_u8string(), &error), error);

    const fs::path singleSource = external / "Surface.hlsl";
    std::ofstream(singleSource) << "float Gain = 1.0;\n#include \"Shared/Common.hlsli\"\n"
        "float4 PSMain(VertexOutput input) : SV_Target { return InkColor(input.uv) * Gain; }\n";
    Check(content.Import(singleSource, destination, imported, error), error);
    const fs::path shared = imported.parent_path() / "Shared/Common.hlsli";
    const fs::path nested = shared.parent_path() / "nested/Color.hlsli";
    Check(content.Dependencies(imported, references, error) && references.size() == 2 &&
          std::find(references.begin(), references.end(), shared) != references.end() &&
          std::find(references.begin(), references.end(), nested) != references.end() && Exists(shared) && Exists(nested),
          "Importing a standalone shader must copy its includes and omit the shader itself from its dependencies: " + error);
    Check(GetAssetFileKind(imported) == AssetFileKind::Shader && GetAssetFileKind(shared) != AssetFileKind::Shader,
          "The browser did not distinguish an assignable HLSL program from its helper");
    const fs::path helper = destination / "Helper.hlsl";
    std::ofstream(helper) << "// Called by float4 PSMain(VertexOutput input) : SV_Target\n"
                             "float4 Multiply(float4 a, float4 b) { return a * b; }\n";
    Check(GetAssetFileKind(helper) != AssetFileKind::Shader, "A comment was mistaken for a shader entry point");

    const fs::path placement = destination / "Placed.map";
    EntityRegistry saved;
    const SceneEntity mesh = saved.CreateEntity("Single-file shader");
    const std::string sourceKey = imported.lexically_relative(project.contentDirectory).generic_u8string();
    auto& placed = saved.Add<StaticMeshComponent>(mesh);
    placed.asset = CreateTestMesh(project.contentDirectory);
    placed.slotOverrides["Body"].shaderAsset = sourceKey;
    Check(SaveMap(placement, saved, &error) && content.Referencers(imported, references, error) &&
          references == std::vector<fs::path>{placement}, "Saved scene did not reference its HLSL shader: " + error);
    const fs::path renamed = imported.parent_path() / "Renamed.hlsl";
    Check(content.Change(ContentChange::Move, imported, renamed, {}, error), error);
    const std::string movedKey = renamed.lexically_relative(project.contentDirectory).generic_u8string();
    EntityRegistry loaded;
    Check(LoadMap(placement, loaded, &error) && loaded.GetEntities().size() == 1,
          "Renaming the HLSL shader invalidated the referring scene: " + error);
    const MeshComponent* movedMesh = loaded.GetMesh(loaded.GetEntities().front());
    Check(movedMesh && movedMesh->slotOverrides.count("Body") &&
          movedMesh->slotOverrides.at("Body").shaderAsset == movedKey &&
          world.GetAssetManager().RegisterShaderAsset(project.contentDirectory, movedKey, &error),
          "Renaming the HLSL shader broke its slot reference or relative includes: " + error);
    Check(content.Change(ContentChange::Delete, destination, {}, {}, error), error);
}

static void CheckAnimationReferences(const ProjectDescriptor& project)
{
    ProjectContent content(project.contentDirectory);
    const fs::path folder = project.contentDirectory / "MotionRefs";
    const fs::path motion = folder / "Step.vmd", rig = folder / "Character.skeleton", file = folder / "Step.anim";
    std::string error;
    Check(content.Create(folder, true, error) && content.Create(rig, false, error) && content.Create(motion, false, error), error);
    AnimationClip animation;
    animation.skeletonAsset = rig.lexically_relative(project.contentDirectory).generic_u8string();
    animation.sourceFrameRate = 30;
    animation.importSource = AnimationImportSource{motion.lexically_relative(project.rootDirectory).generic_u8string(),
        "SourceAssets/Character.pmx", "Content/Character.gltf"};
    Check(animation.Save(file, &error), error);
    std::vector<fs::path> refs;
    Check(content.Referencers(motion, refs, error) && refs == std::vector<fs::path>{file} &&
          !content.Change(ContentChange::Delete, rig, {}, {}, error), "Lost animation import or skeleton dependency");
    const fs::path renamed = folder / "Turn.vmd";
    Check(content.Change(ContentChange::Move, motion, renamed, {}, error) && animation.Load(file, &error) && animation.importSource &&
          animation.importSource->motion == renamed.lexically_relative(project.rootDirectory).generic_u8string(), error);
    const fs::path copy = project.contentDirectory / "CopiedMotion";
    Check(content.Change(ContentChange::Copy, folder, copy, {}, error) && animation.Load(copy / file.filename(), &error) &&
          animation.skeletonAsset == (copy / rig.filename()).lexically_relative(project.contentDirectory).generic_u8string() &&
          animation.importSource && animation.importSource->motion == (copy / renamed.filename()).lexically_relative(project.rootDirectory).generic_u8string() &&
          animation.importSource->model == "SourceAssets/Character.pmx", "Copied clip lost its skeleton or original source paths: " + error);
    Check(content.Change(ContentChange::Delete, copy, {}, {}, error) && content.Change(ContentChange::Delete, folder, {}, {}, error), error);
}

static void CheckCrossProjectAnimationImport(const ProjectDescriptor& destination, const fs::path& sourceRoot)
{
    const fs::path sourceContent = sourceRoot / "Game Data";
    const fs::path rigKey = "Transfer/Shared.skeleton", meshKey = "Transfer/Character.gltf";
    const fs::path folder = destination.contentDirectory / rigKey.parent_path();
    fs::create_directories(sourceContent / rigKey.parent_path());
    fs::create_directories(folder);
    WriteJson(sourceRoot / "Source.project", {{"version", 1}, {"name", "Motion source"}, {"contentDirectory", "Game Data"},
                                              {"editorStartupMap", meshKey.generic_u8string()}});
    SkeletonAsset skeleton;
    skeleton.bones.emplace("Wrist", SkeletonAsset::Bone{});
    std::string error;
    Check(skeleton.Save(sourceContent / rigKey, &error), error);
    skeleton.bones.at("Wrist").localBind[3].y = 0.25f;
    Check(skeleton.Save(destination.contentDirectory / rigKey, &error), error);

    const fs::path motion = sourceRoot / "Wave.vmd", model = sourceRoot / "Source.pmx";
    std::ofstream(motion).put('V');
    std::ofstream(model).put('P');
    WriteJson(sourceContent / meshKey, {{"asset", {{"version", "2.0"}}}});
    WriteJson(destination.contentDirectory / meshKey, {{"asset", {{"version", "2.0"}}}});
    AnimationClip clip;
    clip.skeletonAsset = rigKey.generic_u8string();
    clip.tracks.push_back({"Wrist", {{0.f, {}}}});
    clip.sourceFrameRate = 30;
    clip.importSource = AnimationImportSource{motion.filename().generic_u8string(), model.filename().generic_u8string(),
        (sourceContent / meshKey).lexically_relative(sourceRoot).generic_u8string()};
    const fs::path original = sourceContent / "Wave.anim";
    Check(clip.Save(original, &error), error);

    ProjectContent content(destination.contentDirectory);
    fs::path imported;
    Check(!content.Import(original, folder, imported, error) && error.find("Wrist") != std::string::npos &&
          !Exists(folder / original.filename()), "A different source pose with the same skeleton key was imported");
    skeleton.bones.at("Wrist").localBind = glm::mat4(1.f);
    Check(skeleton.Save(destination.contentDirectory / rigKey, &error), error);
    Check(content.Import(original, folder, imported, error) && clip.Load(imported, &error), error);
    MmdImportRequest request;
    Check(ResolveMmdReimport(clip, destination.rootDirectory, destination.contentDirectory, request, error) &&
          request.motion == motion && request.model == model && request.targetMesh == destination.contentDirectory / meshKey &&
          clip.importSource->targetMesh == request.targetMesh.lexically_relative(destination.rootDirectory).generic_u8string(),
          "Imported motion did not resolve the original VMD and PMX against the destination mesh: " + error);
    Check(content.Change(ContentChange::Delete, folder, {}, {}, error), error);
}

static void CheckStreamingDocument(const fs::path& output, RenderFixture& viewport)
{
    const auto root = output / "Streaming";
    Check(fs::create_directories(root), "Cannot create the level test directory");
    const auto main = root / "Main.map", child = root / "Room.map", backup = output / "LevelsRecovery.map";
    const auto meshKey = CreateTestMesh(root);
    EntityRegistry room;
    room.Add<StaticMeshComponent>(room.CreateEntity("Quad")).SetModel(meshKey);
    Check(SaveMap(child, room) && SaveMap(main, EntityRegistry{}), "Cannot create the level fixtures");
    Json childData = ReadJson(child);
    childData["userData"] = {{"owner", "test"}};
    WriteJson(child, childData);
    World world("Sublevel document", TestRenderResources());
    RuntimeAssetDatabase database;
    EditorSceneDocument document(world, database, root);
    auto& registry = world.GetEntityRegistry();
    Check(document.OpenWorld(main) && !document.AddLevel(main), "Self-reference allowed");
    EditorSceneHistory history;
    std::vector<SceneEntity> selection;
    Check(history.Reset(registry, selection, true), "Cannot seed level history");
    const auto commit = [&] { history.NotifyEdit(); Check(history.Commit(registry, selection), "Cannot record level edit"); };
    Check(document.AddLevel(child) && !document.AddLevel(child) && registry.GetStreamingLevels().size() == 1,
          "Cannot add an independent level exactly once");
    const auto id = registry.GetStreamingLevels().front().id;
    commit();
    Check(history.Undo(world, selection) && registry.GetEntities().empty() && registry.GetStreamingLevels().empty() &&
          history.Redo(world, selection) && registry.GetLevel(id) && registry.GetLevel(id)->GetEntities().size() == 1,
          "Undo/redo did not reconstruct the streaming level and its registered assets");
    const auto entity = registry.GetLevel(id)->GetEntities()[0];
    const auto camera = viewport.camera;
    Check(viewport.camera.FrameBounds(glm::vec3(-.6f), glm::vec3(.6f), RenderFixture::Width, RenderFixture::Height),
          "Cannot frame the sublevel");
    const auto before = viewport.Capture(world, output / "sublevel.png");
    WorldRayHit hit;
    const auto pick = [&] { return world.RaycastMeshes({.1f, .2f, 1.f}, {0, 0, -1}, 10, hit); };
    Check(pick() && hit.entity == entity && document.SetLevelVisible(id, false) && !pick(), "Hidden sublevel remained pickable");
    commit();
    Check(viewport.Capture(world, output / "sublevel-hidden.png") != before && history.Undo(world, selection) &&
          viewport.Capture(world, {}) == before && pick(), "Visibility undo failed to restore rendered and picked geometry");
    Check(document.SetCurrentLevel(id) && document.SetLevelVolumes(id, {{{0, 0, 0}, {2, 2, 2}}}) && document.Save(),
          document.GetLastError());
    const auto rootData = ReadJson(main);
    Check(rootData["version"] == 7 && rootData["persistentLevel"]["entities"].empty() &&
          rootData["streamingLevels"].size() == 1 && rootData["streamingLevels"][0]["map"] == "Room.map" &&
          ReadJson(child) == childData && !document.SaveAs(child), "Saving flattened or rewrote a clean package");
    const auto changed = registry.CreateEntity("Unsaved");
    Check(registry.GetLevelId(changed) == id && !document.SetLevelLoaded(id, false) && !document.RemoveLevel(id) &&
          document.WriteRecoveryCopy(backup) && ReadJson(child) == childData && ReadJson(main) == rootData,
          "Autosave or unload wrote through to the source map");
    Check(document.NewWorld() && document.RestoreRecoveryCopy(backup, main) && !registry.IsValid(changed) &&
          registry.GetLevel(id)->GetEntities().size() == 2 && !document.RemoveLevel(id),
          "Recovery lost a dirty sublevel or its revision");
    const auto badTarget = root / "NotAFile.map";
    Check(fs::create_directory(badTarget) && !document.SaveAs(badTarget) && ReadJson(child) == childData &&
          document.GetPath() == main && ReadJson(main) == rootData, "Failed master write did not roll back the child package");
    Check(fs::remove(badTarget) && document.Save() && ReadJson(child)["persistentLevel"]["entities"].size() == 2 &&
          ReadJson(child)["userData"] == childData["userData"], "Saving the recovered level lost entities or metadata");
    Check(document.SetLevelLoaded(id, false) && !pick() && document.Save() && document.OpenWorld(main) &&
          !registry.GetLevel(id) && registry.GetStreamingLevels().size() == 1 &&
          document.UpdateLevelStreaming(glm::vec3(0)) && pick() && viewport.Capture(world, {}) == before &&
          document.UpdateLevelStreaming(glm::vec3(10)) && !registry.GetLevel(id) && !pick(),
          "Map reopen lost deferred loading, volume streaming or GPU resources");
    Check(document.SetLevelAlwaysLoaded(id, true) && document.Save() && document.OpenWorld(main) &&
          !document.SetLevelLoaded(id, false) && document.UpdateLevelStreaming(glm::vec3(10)) && pick(),
          "Always Loaded did not survive reopening");
    const auto old = hit.entity;
    auto broken = ReadJson(main);
    broken["streamingLevels"][0]["map"] = "../Room.map";
    WriteJson(root / "Invalid.map", broken);
    Check(!document.OpenWorld("Invalid.map") && registry.IsValid(old) && document.GetPath() == main,
          "An invalid streaming reference replaced the live document");
    Json external = ReadJson(child);
    external["persistentLevel"]["entities"][0]["name"] = "Changed externally";
    WriteJson(child, external);
    registry.TryGet<NameComponent>(old)->name = "Local changes";
    Check(!document.Save() && ReadJson(child) == external && registry.IsValid(old), "Save overwrote a concurrent sublevel edit");
    viewport.camera = camera;
}

static void CheckAudioReferences(const fs::path& fixture)
{
    const fs::path content = fixture / "Content", external = fixture / "Source";
    Check(fs::create_directories(content) && fs::create_directories(external / "Japanese"), "Create audio import fixture");
    const auto source = external / "Actor.voices", voice = external / "Japanese/Greet.wav";
    Json expected = Json::parse(R"({"clips":[
        {"id":"intro","name":"Greeting","locale":"Japanese","file":"Japanese/Greet.wav","events":["Play_Greet"]},
        {"id":"repeat","file":"Japanese/Greet.wav"}]})");
    WriteJson(source, expected);
    ProjectContent browser(content);
    std::string error;
    fs::path imported;
    const auto bank = content / "Actor/Actor.voices", clip = content / "Actor/Japanese/Greet.wav";
    Check(!browser.Import(source, content, imported, error) && !Exists(content / "Actor"), "Published a partial voice library");
    std::ofstream(voice) << "RIFF";
    Check(!browser.Import(source, content, imported, error) && !Exists(content / "Actor") &&
          !browser.Import(voice, content, imported, error) && !Exists(content / "Greet.wav"), "Imported corrupt PCM");
    Check(WriteAudioTestClip(voice) && browser.Import(source, content, imported, error) && imported == bank, error);
    for (auto& entry : expected["clips"]) { entry["file"] = "Actor/Japanese/Greet.wav"; }
    Check(Exists(clip) && ReadJson(bank) == expected, "Import failed to relocate a library without losing clip metadata");
    Check(browser.Import(voice, content, imported, error) && imported == content / "Greet.wav", error);
    const auto direct = imported;
    std::vector<fs::path> files;
    Check(browser.Dependencies(bank, files, error) && files == std::vector<fs::path>{clip} &&
          browser.Referencers(clip, files, error) && files == std::vector<fs::path>{bank},
          "Voice library did not reference its shared WAV exactly once");

    EntityRegistry registry;
    const auto actor = registry.CreateEntity("Voice");
    registry.Add<AudioSourceComponent>(actor) = {"Actor/Actor.voices", "intro"};
    registry.Add<AudioSourceComponent>(registry.CreateEntity("Sound")).library = "Greet.wav";
    const auto map = content / "Actor/Show.map";
    Check(SaveMap(map, registry, &error) && browser.Dependencies(map, files, error) &&
          files == std::vector<fs::path>{bank, direct}, "Missing map audio references");
    const auto movedClip = content / "Actor/Japanese/Welcome.wav";
    const auto movedBank = content / "Actor/Welcome.voices";
    Check(!browser.Change(ContentChange::Delete, clip, {}, {}, error) && !browser.Change(ContentChange::Delete, bank, {}, {}, error) &&
          !browser.Change(ContentChange::Delete, direct, {}, {}, error) &&
          !browser.Change(ContentChange::Move, clip, content / "Voice.bin", {}, error),
          "Unsafe changes were allowed to referenced audio");
    RuntimeAssetDatabase database;
    World world("Audio references");
    EditorSceneDocument document(world, database, content);
    auto& live = world.GetEntityRegistry();
    const auto character = live.CreateEntity("Unsaved audio");
    auto& sourceComponent = live.Add<AudioSourceComponent>(character);
    sourceComponent.library = "Greet.wav";
    Check(!browser.Change(ContentChange::Move, direct, content / "Moved.wav", document.ReferencedFiles(), error),
          "A WAV in an unsaved map was moved");
    sourceComponent.library = "Actor/Actor.voices";
    Check(world.GetAudioLibrary(character, &error) && live.Remove<AudioSourceComponent>(character), error);
    Check(!browser.Change(ContentChange::Move, clip, movedClip, document.ReferencedFiles(), error),
          "Moving a clip left an undoable cached library stale");
    world.NewMap();
    Check(browser.Change(ContentChange::Move, clip, movedClip, document.ReferencedFiles(), error) &&
          browser.Change(ContentChange::Move, bank, movedBank, {}, error) &&
          browser.Change(ContentChange::Move, direct, content / "Moved.wav", {}, error), error);
    for (auto& entry : expected["clips"]) { entry["file"] = "Actor/Japanese/Welcome.wav"; }
    Check(ReadJson(movedBank) == expected && browser.Dependencies(map, files, error) &&
          files == std::vector<fs::path>{movedBank, content / "Moved.wav"}, "Audio rename changed IDs or lost dependencies");
    Check(browser.Change(ContentChange::Copy, content / "Actor", content / "Copy", {}, error) &&
          world.OpenMap(content / "Copy/Show.map", content, &error), error);
    const auto& entities = live.GetEntities();
    const auto* copy = world.GetAudioLibrary(entities.front(), &error);
    Check(copy && copy->Find("intro") && copy->Find("intro")->file == "Copy/Japanese/Welcome.wav" &&
          live.TryGet<AudioSourceComponent>(entities.back())->library == "Moved.wav" &&
          ReadJson(movedBank) == expected, "Copied audio did not isolate internal references and preserve external ones");
    expected["clips"][0]["file"] = "../Source/Japanese/Greet.wav";
    WriteJson(movedBank, expected);
    Check(!browser.Dependencies(movedBank, files, error) && !error.empty(), "Accepted a WAV outside Content");
}

static void CheckMotionReferences(const fs::path& root)
{
    const fs::path actor = root / "Actor";
    Check(fs::create_directories(actor), "Cannot create the motion preset fixture");
    const auto preset = actor / "Body.secondarymotion", map = actor / "Main.map";
    const auto clip = actor / "Turn.anim", skeleton = actor / "Rig.skeleton";
    WriteJson(clip, Json::object());
    WriteJson(skeleton, Json::object());
    const auto source = root.parent_path() / "Body.secondarymotion";
    WriteJson(source, Json::parse(R"({"version":1,"skeleton":"Actor/Rig.skeleton","clips":[{"clip":"Actor/Missing.anim"}]})"));
    std::string error;
    ProjectContent content(root);
    fs::path imported;
    Check(!content.Import(source, actor, imported, error) && !Exists(preset), "Accepted a preset with an unresolved clip");
    WriteJson(source, Json::parse(R"({"version":1,"skeleton":"Actor/Rig.skeleton","clips":[{"clip":"Actor/Turn.anim","hair":"Replace"}]})"));
    Check(content.Import(source, actor, imported, error) && imported == preset, error);
    EntityRegistry scene;
    auto& rig = scene.Add<SkeletalMeshComponent>(scene.CreateEntity("Body"));
    rig.asset = "Actor/Rig.gltf";
    WriteJson(actor / "Rig.gltf", Json::object());
    rig.secondaryMotion.asset = "Actor/Body.secondarymotion";
    rig.secondaryMotion.enabled = true;
    const auto local = actor / "Local.secondarymotion";
    WriteJson(local, ReadJson(preset));
    rig.sectionPhysics[1] = {rig.secondaryMotion, 4};
    rig.sectionPhysics[1].settings.asset = "Actor/Local.secondarymotion";
    Check(SaveMap(map, scene, &error), error);
    std::vector<fs::path> refs;
    Check(GetAssetFileKind(preset) == AssetFileKind::SecondaryMotion &&
          content.Referencers(preset, refs, error) && refs == std::vector<fs::path>{map} &&
          content.Referencers(local, refs, error) && refs == std::vector<fs::path>{map} &&
          !content.Change(ContentChange::Delete, local, {}, {}, error) &&
          !content.Change(ContentChange::Delete, preset, {}, {}, error) &&
          !content.Change(ContentChange::Delete, skeleton, {}, {}, error),
          "A referenced secondary motion asset was not protected");
    Check(content.Change(ContentChange::Move, local, actor / "Silk.secondarymotion", {}, error) &&
          content.Change(ContentChange::Move, clip, actor / "Walk.anim", {}, error) &&
          content.Change(ContentChange::Copy, actor, root / "Copy", {}, error), error);
    const auto copy = ReadJson(root / "Copy/Body.secondarymotion");
    Check(copy["skeleton"] == "Copy/Rig.skeleton" && copy["clips"][0]["clip"] == "Copy/Walk.anim" &&
          copy["clips"][0]["hair"] == "Replace", "Preset lost an override during relocation");
    EntityRegistry duplicate;
    Check(LoadMap(root / "Copy/Main.map", duplicate, &error), error);
    const auto* copied = duplicate.TryGet<SkeletalMeshComponent>(duplicate.GetEntities().front());
    Check(copied && copied->secondaryMotion.asset == "Copy/Body.secondarymotion" &&
          copied->PhysicsSettings(1).asset == "Copy/Silk.secondarymotion" && copied->PhysicsSurface(4) == 1,
          "Map copy kept the original mesh or section motion preset");
}

static void CheckStreamingLevelReferences(const fs::path& root)
{
    const fs::path scenes = root / "Scenes";
    const fs::path master = scenes / "Main.map", room = scenes / "Room.map", sky = root / "Sky.map";
    Check(fs::create_directories(scenes), "Cannot create the streaming map fixture");
    ProjectContent content(root);
    std::string error;
    Check(content.Create(master, false, error) && content.Create(room, false, error) && content.Create(sky, false, error), error);
    Json expected = ReadJson(master);
    expected["version"] = 7;
    expected["streamingLevels"] = Json::parse(R"([
        {"map":"Scenes/Room.map","alwaysLoaded":false,"loaded":false,"visible":false,
         "volumes":[{"center":[0,0,0],"halfExtent":[1,2,3]}]},
        {"map":"Sky.map","alwaysLoaded":true,"loaded":true,"visible":true}
    ])");
    expected["userData"] = {{"map", "Scenes/Room.map"}};
    WriteJson(master, expected);
    std::vector<fs::path> paths;
    Check(content.Dependencies(master, paths, error) && paths == std::vector<fs::path>{room, sky},
          "Expected both the unloaded and always-loaded maps in the dependency list");
    Check(content.Referencers(room, paths, error) && paths == std::vector<fs::path>{master},
          "The unloaded sublevel did not list the owning map");
    const fs::path renamed = scenes / "Room 2.map";
    Check(!content.Change(ContentChange::Delete, room, {}, {}, error) &&
          !content.Change(ContentChange::Move, room, renamed, {master}, error) &&
          !content.Change(ContentChange::Move, room, scenes / "Room.json", {}, error) &&
          Exists(room) && !Exists(renamed) && ReadJson(master) == expected,
          "An unsafe edit to a referenced streaming map was accepted");
    Check(content.Change(ContentChange::Move, room, renamed, {}, error), error);
    expected["streamingLevels"][0]["map"] = "Scenes/Room 2.map";
    Check(ReadJson(master) == expected && content.Referencers(renamed, paths, error) &&
          paths == std::vector<fs::path>{master}, "A sublevel rename changed unrelated data or lost the reference");
    Check(content.Change(ContentChange::Copy, scenes, root / "Copy", {}, error), error);
    Json copied = expected;
    copied["streamingLevels"][0]["map"] = "Copy/Room 2.map";
    Check(ReadJson(root / "Copy/Main.map") == copied && ReadJson(master) == expected,
          "Folder duplication failed to isolate internal map references and preserve external ones");
    for (const char* invalid : {R"({})", R"([{}])", R"([{"map":"../Escape.map"}])", R"([{"map":"Room.json"}])"})
    {
        Json broken = expected;
        broken["streamingLevels"] = Json::parse(invalid);
        WriteJson(master, broken);
        Check(!content.Dependencies(master, paths, error) && !error.empty() &&
              !content.Change(ContentChange::Delete, renamed, {}, {}, error) && Exists(renamed),
              "Malformed streaming references allowed unsafe asset changes");
    }
    WriteJson(master, expected);
}

static void CheckContentManagement(const ProjectDescriptor& project, const fs::path& external)
{
    std::error_code ec;
    fs::create_directory(external, ec);
    Check(!ec, "Cannot create the external import fixture");
    const fs::path source = external / fs::u8path(CreateTestMesh(external));
    const fs::path sourceShader = source.parent_path() / "Material Toon.hlsl";
    WriteColorStrip(source.parent_path() / "Ramp.png", {{{255,255,255,255}, {64,64,64,255}}});
    std::ofstream(sourceShader) << "Texture2D ToonRamp; float4 PSMain(VertexOutput input) : SV_Target { return ToonRamp.Sample(linearWrap, input.uv); }";
    WriteColorStrip(source.parent_path() / "Reflection bright.png", {{{160,130,100,255}, {65,45,25,255}}});
    Json authored = ReadJson(source);
    authored["materials"][0]["name"] = "Body";
    authored["materials"][0]["extras"]["mikuMaterial"] = "Body%20surface.mat";
    const fs::path sourceMaterial = source.parent_path() / "Body surface.mat";
    WriteColorStrip(source.parent_path() / "Base.png", {{{180,155,175,255}, {30,42,50,255}}});
    WriteJson(sourceMaterial, {{"version", 1}, {"shader", "Material Toon.hlsl"},
        {"parameters", {{"BaseColorMap", "Base.png"}, {"ToonRamp", "Ramp.png"}, {"SphereMap", "Reflection bright.png"}, {"SphereMode", 2}}}});
    WriteJson(source, authored);
    ProjectContent content(project.contentDirectory);
    const fs::path destination = project.contentDirectory / "AssetOperations";
    std::string error;
    fs::path imported, unused;
    Check(content.Create(destination, true, error) && content.Import(source, destination, imported, error), error);
    CheckBinarySlotReferences(content, authored, source, destination);
    Json escaped = authored;
    escaped["materials"][0]["extras"]["mikuMaterial"] = "%2e%2e/Outside.mat";
    const fs::path escapedModel = source.parent_path() / "Escape.gltf";
    WriteJson(escapedModel, escaped);
    WriteJson(external / "Outside.mat", {{"version", 1}, {"shader", ""}});
    Check(!content.Import(escapedModel, destination, unused, error) && !Exists(destination / "Escape"),
          "Import followed a loose model's escaped material path");
    Check(Exists(imported.parent_path()/"quad.bin") && SceneAsset::Load(imported).has_value(), "Imported glTF lost its external buffer");
    Check(!content.Import(source, destination, unused, error), "Conflicting import replaced an asset");
    const fs::path buffer = imported.parent_path()/"quad.bin";
    std::vector<fs::path> references;
    const fs::path importedMaterial = imported.parent_path() / sourceMaterial.filename();
    const fs::path importedShader = imported.parent_path() / sourceShader.filename();
    const fs::path slotBase = imported.parent_path() / "Base.png";
    const fs::path slotRamp = imported.parent_path() / "Ramp.png";
    const fs::path slotReflection = imported.parent_path() / "Reflection bright.png";
    Check(content.Dependencies(imported, references, error) && references == std::vector<fs::path>{buffer, importedMaterial} &&
          GetAssetFileKind(importedMaterial) == AssetFileKind::Material &&
          content.Referencers(importedMaterial, references, error) && references == std::vector<fs::path>{imported},
          "Imported glTF did not reference its material");
    Check(content.Dependencies(importedMaterial, references, error) && references.size() == 4,
          "Imported material lost a shader or texture dependency: " + error);
    for (const auto& dependency : {importedShader, slotBase, slotRamp, slotReflection})
    {
        Check(Exists(dependency) && std::find(references.begin(), references.end(), dependency) != references.end(),
              "Missing material dependency " + dependency.u8string());
    }
    Check(content.Dependencies(importedShader, references, error) && references.empty(), "A generic shader acquired model texture dependencies");
    Check(content.Referencers(slotRamp, references, error) && references == std::vector<fs::path>{importedMaterial},
          "The ramp does not point back to the owning material");
    Check(!content.Change(ContentChange::Delete, slotReflection, {}, {}, error) &&
          !content.Change(ContentChange::Delete, importedMaterial, {}, {}, error), "Deleted an in-use material or texture");
    Check(content.Change(ContentChange::Move, slotReflection, imported.parent_path() / "New #1.png", {}, error) &&
          ReadJson(importedMaterial)["parameters"]["SphereMap"] ==
              (imported.parent_path() / "New #1.png").lexically_relative(project.contentDirectory).generic_u8string(),
          "Renaming a material texture did not rewrite the Content-relative key");
    Check(!content.Change(ContentChange::Delete, importedShader, {}, {}, error), "Deleted a shader declared by a material");
    Check(content.Referencers(buffer, references, error) && std::find(references.begin(), references.end(), imported) != references.end(),
          "Asset reverse references omitted the model");
    Check(!content.Change(ContentChange::Delete, buffer, {}, {}, error) && Exists(buffer), "Deleted a referenced buffer");
    const fs::path bundle = imported.parent_path(), renamed = destination/"Renamed";
    const fs::path externalScene = destination / "Placement.map";
    const fs::path internalScene = bundle / "Inside.map";
    EntityRegistry fixture;
    const SceneEntity instance = fixture.CreateEntity("Preserved placement");
    StaticMeshComponent& model = fixture.Add<StaticMeshComponent>(instance);
    model.asset = imported.lexically_relative(project.contentDirectory).generic_u8string();
    const fs::path instanceShader = bundle / "Instance.hlsl";
    Check(content.Create(instanceShader, false, error), error);
    model.slotOverrides["Body"].shaderAsset = instanceShader.lexically_relative(project.contentDirectory).generic_u8string();
    model.slotOverrides["Body"].materialAsset = importedMaterial.lexically_relative(project.contentDirectory).generic_u8string();
    const fs::path slotTexture = bundle / "Unique slot color.png";
    WriteColorStrip(slotTexture, {{{140,180,200,255}, {140,180,200,255}}});
    model.slotOverrides["Body"].shaderParameters["BaseColorMap"] = {ShaderParameterType::Texture2D, {},
        slotTexture.lexically_relative(project.contentDirectory).generic_u8string()};
    model.slotOverrides["Body"].shaderParameters["ToonRamp"] = {ShaderParameterType::Texture2D, {}, "white"};
    Check(SaveMap(externalScene, fixture, &error), error);
    Json originalScene = ReadJson(externalScene);
    originalScene["userData"] = "keep this extension";
    WriteJson(externalScene, originalScene);
    WriteJson(internalScene, originalScene);
    Check(!content.Change(ContentChange::Delete, instanceShader, {}, {}, error), "Deleted a shader referenced only by a material slot");
    Check(content.Referencers(slotTexture, references, error) && references.size() == 2 &&
          std::find(references.begin(), references.end(), internalScene) != references.end() &&
          std::find(references.begin(), references.end(), externalScene) != references.end() &&
          !content.Change(ContentChange::Delete, slotTexture, {}, {}, error), "Lost scene-local model texture references");
    Check(!content.Change(ContentChange::Move, bundle, renamed, {imported}, error), "Moved a currently loaded asset");
    Check(!content.Change(ContentChange::Move, bundle, renamed, {externalScene}, error), "Rewrote the currently open scene");
    Check(!content.Change(ContentChange::Delete, bundle, {}, {}, error), "Deleted a model referenced by a saved scene");
    const fs::perms writeAccess = fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write;
    fs::permissions(internalScene, writeAccess, fs::perm_options::remove, ec);
    Check(!ec && !content.Change(ContentChange::Move, bundle, renamed, {}, error), "Replaced a read-only referring scene");
    Check(Exists(imported) && !Exists(renamed) && ReadJson(externalScene) == originalScene && ReadJson(internalScene) == originalScene,
          "Failed rewrite changed the model directory or the referring scenes");
    fs::permissions(internalScene, writeAccess, fs::perm_options::add, ec);
    Check(!ec, "Cannot release fixture write protection");
    Check(content.Change(ContentChange::Move, bundle, renamed, {}, error) && Exists(renamed/"quad.bin"), error);
    const fs::path renamedFile = renamed / "Revised.gltf";
    Check(content.Change(ContentChange::Move, renamed / imported.filename(), renamedFile, {}, error), error);
    const std::string newKey = renamedFile.lexically_relative(project.contentDirectory).generic_u8string();
    {
        RuntimeAssetDatabase database;
        World world("Reopen moved model", TestRenderResources());
        EditorSceneDocument document(world, database, project.contentDirectory);
        for (const fs::path& scene : {externalScene, renamed / internalScene.filename()})
        {
            Check(ReadJson(scene)["userData"] == "keep this extension", "Move dropped unknown scene metadata");
            Check(ReadJson(scene)["persistentLevel"]["entities"][0]["components"]["staticMesh"]["slotOverrides"]["Body"]["shaderAsset"] ==
                  (renamed / instanceShader.filename()).lexically_relative(project.contentDirectory).generic_u8string(),
                  "Move lost a per-slot shader override");
            const Json instance = ReadJson(scene)["persistentLevel"]["entities"][0]["components"]["staticMesh"]["slotOverrides"]["Body"];
            Check(instance.at("shaderParameters").at("BaseColorMap") == (renamed / slotTexture.filename()).lexically_relative(project.contentDirectory).generic_u8string() &&
                  instance.at("materialAsset") == (renamed / importedMaterial.filename()).lexically_relative(project.contentDirectory).generic_u8string() &&
                  instance.at("shaderParameters").at("ToonRamp") == "white", "Move lost a per-slot material or texture override");
            Check(document.OpenWorld(scene) && world.GetAssetManager().FindMeshAsset(newKey) && world.SyncScene().GetPrimitives().size() == 1,
                  "A saved scene could not reopen its moved and renamed model");
        }
    }
    const fs::path duplicate = destination/"Duplicate";
    Check(content.Change(ContentChange::Copy, renamed, duplicate, {}, error) && Exists(duplicate/renamedFile.filename()), error);
    Check(ReadJson(duplicate / internalScene.filename())["persistentLevel"]["entities"][0]["components"]["staticMesh"]["asset"] ==
          (duplicate / renamedFile.filename()).lexically_relative(project.contentDirectory).generic_u8string(),
          "Copied scene still points into the original model package");
    Check(ReadJson(duplicate / internalScene.filename())["persistentLevel"]["entities"][0]["components"]["staticMesh"]["slotOverrides"]["Body"]["shaderParameters"]["BaseColorMap"] ==
          (duplicate / slotTexture.filename()).lexically_relative(project.contentDirectory).generic_u8string(),
          "Copied scene still points at the original slot texture");
    Check(ReadJson(duplicate / importedMaterial.filename())["shader"] ==
          (duplicate / importedShader.filename()).lexically_relative(project.contentDirectory).generic_u8string() &&
          ReadJson(duplicate / importedMaterial.filename())["parameters"]["BaseColorMap"] ==
          (duplicate / slotBase.filename()).lexically_relative(project.contentDirectory).generic_u8string() &&
          ReadJson(duplicate / internalScene.filename())["persistentLevel"]["entities"][0]["components"]["staticMesh"]["slotOverrides"]["Body"]["materialAsset"] ==
          (duplicate / importedMaterial.filename()).lexically_relative(project.contentDirectory).generic_u8string(),
          "Copied scene or material still points at the original package");
    Check(content.Change(ContentChange::Delete, duplicate, {}, {}, error) && !Exists(duplicate), error);
    Check(!content.Change(ContentChange::Move, renamed, external/"Outside", {}, error) && Exists(renamed), "Moved assets outside Content");
    fs::remove(source.parent_path()/"quad.bin", ec);
    Check(!ec && !content.Import(source, destination, unused, error) && !Exists(bundle), "Missing dependencies left a partial bundle");
    Check(content.Change(ContentChange::Delete, destination, {}, {}, error), error);
}

static void CheckShaderDocuments(const ProjectDescriptor& project)
{
    const fs::path root = project.contentDirectory;
    const fs::path folder = root / "ShaderReferences";
    const fs::path scene = root / "ShaderPlacement.map";
    const fs::path shader = folder / "Surface.hlsl";
    const fs::path custom = folder / "Custom.hlsl";
    const fs::path ramp = folder / "Ramp.png";
    const fs::path sphere = folder / "Highlight.png";
    const fs::path program = folder / "Grade.hlsli";
    const std::string shaderKey = shader.lexically_relative(root).generic_u8string();
    ProjectContent content(root);
    std::string error;
    Check(content.Create(folder, true, error) && content.Create(ramp, false, error) &&
          content.Create(sphere, false, error) && content.Create(program, false, error), error);
    const fs::path duplicate = content.SuggestDuplicate(ramp, error);
    Check(duplicate == folder / "Ramp Copy.png" && content.Change(ContentChange::Copy, ramp, duplicate, {}, error) &&
          content.SuggestDuplicate(ramp, error) == folder / "Ramp Copy 2.png", "Duplicate did not avoid overwriting its sibling: " + error);
    Check(content.SuggestDuplicate(folder, error) == root / "ShaderReferences Copy" && content.SuggestDuplicate(root, error).empty(),
          "Duplicating a folder must suggest a sibling and protect the Content root");
    Check(content.Create(shader, false, error) && ReadShaderTarget(shader) == ShaderTarget::Surface, "New surface HLSL is invalid");
    const fs::path createdMaterial = folder / "From shader.mat";
    Check(content.Create(createdMaterial, false, error, shader), error);
    const auto createdAsset = Material::Load(root, createdMaterial.lexically_relative(root).generic_u8string(), &error);
    Check(createdAsset && createdAsset->shader == shader.lexically_relative(root).generic_u8string(), "Material lost its initial shader");
    Check(content.Change(ContentChange::Delete, createdMaterial, {}, {}, error), error);
    std::ofstream(program) << "float4 Grade(float4 value) { return value; }";
    std::ofstream(custom) << "// @domain PostProcess\n#include \"Grade.hlsli\"\nTexture2D Lookup;\n"
                            "float4 PSMain(VertexOutput input) : SV_Target { return Grade(Lookup.Sample(linearWrap, input.uv)); }";
    EntityRegistry registry;
    const SceneEntity selected = registry.CreateEntity("Overridden");
    StaticMeshComponent& mesh = registry.Add<StaticMeshComponent>(selected);
    const SceneEntity inherited = registry.CreateEntity("Inherited");
    mesh.asset = CreateTestMesh(root);
    registry.Add<StaticMeshComponent>(inherited).asset = mesh.asset;
    mesh.SetSlotShader("Body", shaderKey);
    mesh.slotOverrides["Body"].shaderParameters["SphereMap"] = {ShaderParameterType::Texture2D, {}, sphere.lexically_relative(root).generic_u8string()};
    auto& volume = registry.Add<PostProcessVolumeComponent>(registry.CreateEntity("Screen grade"));
    const auto gradeFile = folder / "Grade.mat";
    WriteJson(gradeFile, {{"version", 1}, {"domain", "PostProcess"}, {"shader", custom.lexically_relative(root).generic_u8string()},
                          {"parameters", {{"Lookup", ramp.lexically_relative(root).generic_u8string()}}}});
    volume.settings.postProcessMaterials.push_back({gradeFile.lexically_relative(root).generic_u8string()});
    Check(SaveMap(scene, registry, &error), error);
    const Json saved = ReadJson(scene);
    const auto& savedMesh = saved["persistentLevel"]["entities"][0]["components"]["staticMesh"];
    Check(!savedMesh.contains("shaderAsset") && !savedMesh.contains("shaderParameters") &&
          savedMesh["slotOverrides"]["Body"]["shaderAsset"] == shaderKey &&
          !saved["persistentLevel"]["entities"][1]["components"]["staticMesh"].contains("slotOverrides"), "Scene did not preserve shader inheritance");
    EntityRegistry loaded;
    Check(LoadMap(scene, loaded) && loaded.GetMesh(loaded.GetEntities()[0])->slotOverrides.at("Body").shaderAsset == shaderKey &&
          loaded.GetMesh(loaded.GetEntities()[1])->slotOverrides.empty(), "Shader override did not round-trip");
    for (const char* obsolete : {"materialOverrides", "materialTint", "shaderAsset", "shaderParameters"})
    {
        Json legacy = saved;
        legacy["persistentLevel"]["entities"][0]["components"]["staticMesh"][obsolete] = Json::object();
        WriteJson(scene, legacy);
        Check(!LoadMap(scene, loaded) && loaded.GetMesh(loaded.GetEntities().front())->slotOverrides.at("Body").shaderAsset == shaderKey,
              "Reading obsolete surface settings silently discarded edits");
        WriteJson(scene, saved);
    }
    for (const char* invalid : {"../Bad.shader", "Shaders/Helper.hlsli", "../Outside.hlsl", "D:/Bad.shader"})
    {
        mesh.SetSlotShader("Body", invalid);
        Check(!SaveMap(scene, registry, &error) && ReadJson(scene) == saved, "Invalid shader key replaced a saved scene");
        Json malformed = saved;
        malformed["persistentLevel"]["entities"][0]["components"]["staticMesh"]["slotOverrides"]["Body"]["shaderAsset"] = invalid;
        WriteJson(scene, malformed);
        Check(!LoadMap(scene, loaded) && loaded.GetMesh(loaded.GetEntities()[0])->slotOverrides.at("Body").shaderAsset == shaderKey,
              "Invalid shader input changed the live scene");
        WriteJson(scene, saved);
    }
    std::vector<fs::path> refs;
    const fs::path importFolder = root / "ImportedShaders";
    fs::path imported;
    Check(content.Create(importFolder, true, error) && content.Import(shader, importFolder, imported, error), error);
    Check(content.Dependencies(imported, refs, error) && refs.empty(), "Import made a shader own material textures");
    Check(content.Change(ContentChange::Delete, importFolder, {}, {}, error), error);
    Check(content.Dependencies(shader, refs, error) && refs.empty(), "Shader unexpectedly owns texture values");
    Check(content.Referencers(sphere, refs, error) && refs == std::vector<fs::path>{scene}, "Missing material texture reference");
    Check(content.Referencers(program, refs, error) && refs == std::vector<fs::path>{custom}, "Include has no referring shader");
    Check(content.Referencers(shader, refs, error) && refs == std::vector<fs::path>{scene}, "Missing scene shader reference");
    Check(content.Referencers(gradeFile, refs, error) && refs == std::vector<fs::path>{scene} &&
          content.Referencers(custom, refs, error) && refs == std::vector<fs::path>{gradeFile} &&
          content.Referencers(ramp, refs, error) && std::find(refs.begin(), refs.end(), gradeFile) != refs.end(),
          "Missing post-process volume dependencies");
    Check(!content.Change(ContentChange::Delete, shader, {}, {}, error) &&
          !content.Change(ContentChange::Delete, sphere, {}, {}, error) &&
          !content.Change(ContentChange::Move, program, folder / "Detached.hlsli", {}, error), "Asset operation broke a shader reference");
    const fs::path moved = root / "MovedShaderReferences";
    Check(content.Change(ContentChange::Move, folder, moved, {}, error), error);
    const fs::path movedShader = moved / shader.filename();
    Check(content.Dependencies(moved / custom.filename(), refs, error) && refs == std::vector<fs::path>{moved / program.filename()},
          "Shader package lost its include dependency");
    Check(LoadMap(scene, loaded) && loaded.GetMesh(loaded.GetEntities()[0])->slotOverrides.at("Body").shaderAsset ==
          movedShader.lexically_relative(root).generic_u8string(), "Moving a shader did not update the saved scene");
    const auto* grade = loaded.TryGet<PostProcessVolumeComponent>(loaded.GetEntities().back());
    const auto movedGrade = Material::Load(root, "MovedShaderReferences/Grade.mat", &error);
    Check(grade && grade->settings.postProcessMaterials.size() == 1 &&
          grade->settings.postProcessMaterials.front().material == "MovedShaderReferences/Grade.mat" &&
          movedGrade && movedGrade->shader == "MovedShaderReferences/Custom.hlsl" &&
          movedGrade->parameters.at("Lookup").resourceKey == "MovedShaderReferences/Ramp.png",
          "Moving a folder did not remap the volume material, shader and texture");
    Check(content.Change(ContentChange::Delete, scene, {}, {}, error) && content.Change(ContentChange::Delete, moved, {}, {}, error), error);
}

static void CheckModelReimport(const ProjectDescriptor& project)
{
    RuntimeAssetDatabase database;
    World world("Reimport", TestRenderResources());
    EditorSceneDocument document(world, database, project.contentDirectory);
    const fs::path model = project.contentDirectory / fs::u8path(CreateTestMesh(project.contentDirectory));
    const std::string key = model.lexically_relative(project.contentDirectory).generic_u8string();
    const SceneEntity instance = document.AddModel(model);
    Check(instance != NullSceneEntity, document.GetLastError());
    EntityRegistry& registry = world.GetEntityRegistry();
    const SceneEntity sibling = registry.CreateEntity("Second target");
    StaticMeshComponent& mesh = *registry.TryGet<StaticMeshComponent>(instance);
    mesh.sectionIndex = 1;
    mesh.meshTint = {0.8f, 0.9f, 1.0f, 1.0f};
    Check(!document.AssignModel(model, {instance, NullSceneEntity}) && mesh.sectionIndex == 1,
          "Assigning to one expired target partially changed the selection");
    Check(!document.AssignModel("Missing.gltf", {sibling}) && !registry.TryGet<StaticMeshComponent>(sibling),
          "Failed assignment added an empty mesh");
    Check(document.AssignModel(model, {instance, sibling}) && mesh.sectionIndex == StaticMeshComponent::AllSections &&
          mesh.meshTint.r == 0.8f && registry.TryGet<StaticMeshComponent>(sibling)->asset == key, "Multi-assignment lost material or binding");
    mesh.sectionIndex = 1;
    const auto modelOrder = world.SyncScene().GetPrimitives();
    Check(modelOrder.size() == 2, "Expected both mesh instances before reimport");
    Json working = ReadJson(model);
    Json broken = working;
    broken["meshes"][0]["primitives"].erase(1);
    WriteJson(model, broken);
    Check(!document.Reimport(model) && world.GetAssetManager().FindMeshAsset(key)->sectionNames.size() == 2 &&
          registry.IsValid(instance), "Failed reimport invalidated a live section");
    working["materials"][1]["pbrMetallicRoughness"]["baseColorFactor"] = {0.1,0.2,0.3,1.0};
    WriteJson(model, working);
    Check(document.Reimport(model), document.GetLastError());
    Check(world.SyncScene().GetPrimitives() == modelOrder, "Reimport replaced or reordered registered proxies");
    const PrimitiveSceneProxy* proxy = world.SyncScene().GetPrimitives().front();
    Check(proxy->meshBatches.size() == 1 && proxy->meshBatches.front().surface->baseColorFactor == glm::vec4(0.1f,0.2f,0.3f,1.0f),
          "Reimport did not publish the updated material on the existing instance");
}

static void CheckViewportShaderDrop(World& world, const fs::path& content, SceneEntity lower, SceneEntity upper)
{
    std::string key = "ViewportDrop.hlsl";
    for (unsigned i = 1; Exists(content / key); ++i)
    {
        key = "ViewportDrop-" + std::to_string(i) + ".hlsl";
    }
    std::ofstream(content / key) << "Texture2D BaseColorMap; // @srgb\nfloat4 PSMain(VertexOutput input) : SV_Target { return SampleSurface(input, BaseColorMap); }\n";
    RuntimeAssetDatabase database;
    EditorSceneDocument document(world, database, content);
    std::vector<SceneEntity> selection{lower};
    EntityRegistry& entities = world.GetEntityRegistry();
    EditorSceneHistory history;
    Check(history.Reset(entities, selection, true), "Cannot initialize shader-drop history");
    ViewportTools viewport;
    const glm::mat4 view = glm::lookAtRH(glm::vec3(0, 0, 1), glm::vec3(0), glm::vec3(0, 1, 0));
    const glm::mat4 projection = glm::orthoRH_ZO(0.0f, 1.0f, 0.0f, 1.0f, 0.1f, 5.0f);
    const ImVec2 imageMin(120, 65), imageSize(160, 160);
    viewport.SetView(view, projection, imageMin, imageSize);
    const ImVec2 targetPixel(240, 105);
    std::string status;
    Check(!viewport.ApplyShaderDrop(document, world, {100, 65}, key, status), "A drop in the letterbox assigned a shader");
    entities.TryGet<StaticMeshComponent>(upper)->meshTint.a = 0;
    Check(!viewport.ApplyShaderDrop(document, world, targetPixel, key, status),
          "A transparent mesh intercepted a shader drop");
    entities.TryGet<StaticMeshComponent>(upper)->meshTint.a = 1;
    Check(!viewport.ApplyShaderDrop(document, world, targetPixel, "../outside.shader", status),
          "A viewport shader drop accepted an external file");

    ImGuiContext* previous = ImGui::GetCurrentContext();
    ImGuiContext* context = ImGui::CreateContext();
    ImGui::SetCurrentContext(context);
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {400, 300};
    unsigned char* pixels = nullptr;
    int width = 0, height = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    unsigned edits = 0, deliveries = 0;
    const auto frame = [&]
    {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Project", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);
        ImGui::SetCursorScreenPos({10, 10});
        ImGui::Button("Shader", {80, 35});
        if (ImGui::BeginDragDropSource())
        {
            ImGui::SetDragDropPayload(ShaderAssetPayloadType, key.c_str(), key.size() + 1);
            ImGui::TextUnformatted(key.c_str());
            ImGui::EndDragDropSource();
        }
        ImGui::SetCursorScreenPos(imageMin);
        ImGui::Image(ImTextureRef(ImTextureID(1)), imageSize);
        Check(AcceptMeshDrop().empty(), "A shader payload was decoded as a mesh asset");
        const std::string dropped = AcceptShaderDrop();
        if (!dropped.empty())
        {
            ++deliveries;
            if (viewport.ApplyShaderDrop(document, world, io.MousePos, dropped, status))
            {
                ++edits;
                history.NotifyEdit();
                Check(history.Commit(entities, selection), "Cannot commit a viewport shader change");
            }
        }
        ImGui::End();
        ImGui::Render();
    };
    const auto drop = [&]
    {
        io.AddMousePosEvent(32, 24);
        frame();
        frame();
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        frame();
        io.AddMousePosEvent(63, 27);
        frame();
        io.AddMousePosEvent(targetPixel.x, targetPixel.y);
        frame();
        frame();
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        frame();
    };
    drop();
    drop();
    ImGui::DestroyContext(context);
    ImGui::SetCurrentContext(previous);
    Check(deliveries == 2 && edits == 1 && !history.CanRedo() && history.IsDirty(),
          "Two drops of the same shader should produce exactly one edit: " + status);
    const std::string slot = "Upper surface";
    Check(entities.GetMesh(lower)->slotOverrides.empty() && entities.GetMesh(upper)->slotOverrides.size() == 1 &&
              entities.GetMesh(upper)->slotOverrides.at(slot).shaderAsset == key,
          "Shader drop affected the selection instead of the mesh hit");
    Check(history.Undo(world, selection) && !history.CanUndo() && !history.IsDirty() &&
              entities.GetMesh(upper)->slotOverrides.empty() &&
              selection == std::vector<SceneEntity>{lower},
          "Undo did not restore the dropped mesh shader and prior selection");
    Check(history.Redo(world, selection) && entities.GetMesh(upper)->slotOverrides.at(slot).shaderAsset == key,
          "Redo did not restore the shader on the hit mesh");
}

static void CheckNamedMeshData(const fs::path& content, const fs::path& output, RenderFixture& viewport)
{
    // The upper triangle is section 1. Its extra stream begins at corner zero, not draw.firstVertex.
    const auto model = CreateTestMesh(content);
    const auto directory = fs::u8path(model).parent_path();
    const auto shader = (directory / "MeshData.hlsl").generic_u8string();
    const auto map = directory / "Instances.map";
    const float weights[] = {0, 1, 0};
    std::ofstream(content / directory / "quad.bin", std::ios::binary | std::ios::app)
        .write(reinterpret_cast<const char*>(weights), sizeof(weights));
    Json gltf;
    std::ifstream(content / model) >> gltf;
    gltf["buffers"][0]["byteLength"] = 84;
    gltf["bufferViews"].push_back({{"buffer", 0}, {"byteOffset", 72}, {"byteLength", 12}});
    gltf["accessors"].push_back({{"bufferView", 1}, {"componentType", 5126}, {"count", 3}, {"type", "SCALAR"}});
    gltf["meshes"][0]["primitives"][1]["attributes"]["_WindWeight"] = 2;
    WriteJson(content / model, gltf);
    std::ofstream(content / shader) << R"HLSL(// @domain Surface
// @vertexModifier ModifySurfaceVertex
// @vertexAttribute("WindWeight")
float Weight = 1.0;
// @vertexAttribute("WindWeight")
float3 IncompatibleWidth = float3(1, 0, 1);
// @primitiveData
float HitStrength = 0.0; // @range(0, 1)
// @instanceData
float2 Channels = float2(0, 1);
float Gain = 1.0;
float4 ReadColor(float weight) { return float4(HitStrength, Channels.x, weight * Channels.y * Gain, 1); }
// Red and green must come from the vertex stage. Blue still uses instance data in the pixel stage.
void ModifySurfaceVertex(inout VertexOutput v) { v.color.xy = float2(HitStrength, Channels.x); }
float4 PSMain(VertexOutput Input) : SV_Target
{
    return float4(Input.color.xy, ReadColor(Input.Weight * Input.IncompatibleWidth.z).zw);
}
float4 DepthNormalsPSMain(VertexOutput v) : SV_Target { return ReadColor(v.Weight); }
void ShadowDepthPSMain(VertexOutput v) { clip(v.Weight + HitStrength + Channels.x); }
)HLSL";
    RuntimeAssetDatabase database;
    World world("Named mesh data", TestRenderResources());
    EditorSceneDocument document(world, database, content);
    const auto left = document.AddModel(model, {-1.2f, 0, 0});
    const auto right = document.AddModel(model, {1.2f, 0, 0});
    Check(left != NullSceneEntity && right != NullSceneEntity && document.AssignShaderToAllSlots(shader, {left, right}), document.GetLastError());
    auto& registry = world.GetEntityRegistry();
    const auto* layout = world.GetAssetManager().GetShaderLayout(shader);
    Check(layout && layout->parameters.size() == 1 && layout->Find("Gain"), "Mesh inputs entered the material layout");
    const auto* inputs = &layout->inputs;
    Check(inputs && inputs->fields.size() == 4 && inputs->instanceStride == 8, "Mesh inputs were not published");
    const SceneCameraPose camera{{0,0,4}, {0,0,-1}, {0,1,0}, 55, .01f, 100};
    const auto capture = [&](World& level, const fs::path& file = {}) {
        return viewport.Capture(level, file, SceneViewEnvironment::None, 2.f, &camera);
    };
    auto& leftMesh = *registry.GetMesh(left);
    leftMesh.primitiveData["HitStrength"] = {ShaderParameterType::Float, {1}};
    const auto initial = capture(world);
    const auto calls = viewport.LastFrameDrawCalls();
    const auto compiles = GetShaderCompilationCount();
    std::vector<SceneEntity> selected{left};
    EditorSceneHistory history;
    Check(history.Reset(registry, selected, true), "Cannot initialize instance undo history");
    leftMesh.instances.resize(2);
    leftMesh.instances[1].transform.position.x = 1.2f;
    leftMesh.instances[1].customData["Channels"] = {ShaderParameterType::Float2, {1, 1}};
    history.NotifyEdit();
    Check(history.Commit(registry, selected), "Cannot commit mesh data");
    const auto edited = capture(world, output / "NamedMeshData.png");
    Check(calls == 5 && viewport.LastFrameDrawCalls() == calls && edited != initial,
        "Adding an opaque instance should preserve two section draws per component");
    Check(GetShaderCompilationCount() == compiles, "A mesh data update recompiled the shader");
    const auto& primitives = world.GetScene().GetPrimitives();
    Check(primitives.size() == 2 && primitives[0]->meshBatches[0].surface == primitives[1]->meshBatches[0].surface,
        "Primitive data duplicated the shared material");
    const auto sample = [&](float x, float y, int channel) {
        const auto column = uint32(RenderFixture::Width * .5f + x * RenderFixture::Height * .5f);
        const auto row = uint32((1.f - y) * RenderFixture::Height * .5f);
        return edited[(row * RenderFixture::Width + column) * 4 + channel];
    };
    Check(sample(-1.f, -.2f, 0) > 240 && sample(.2f, -.2f, 0) > 240 && sample(1.4f, -.2f, 0) < 8 &&
          sample(-1.f, -.2f, 1) < 8 && sample(.2f, -.2f, 1) > 240 && sample(1.4f, -.2f, 1) < 8,
          "Per-component and per-instance data did not reach the correct pixels");
    Check(sample(.25f, -.25f, 2) > 240 && sample(-.4f, .4f, 2) + 50 < sample(.2f, .4f, 2) && sample(.2f, .4f, 2) < 235,
          "Missing mesh attribute fallback or section-local vertex interpolation failed");
    glm::vec3 low{}, high{};
    WorldRayHit hit;
    Check(world.GetEntityMeshBounds(left, low, high) && std::abs(low.x + .5f) < .001f && std::abs(high.x - 1.7f) < .001f &&
          world.RaycastMeshes({.1f,-.1f,3}, {0,0,-1}, 5, hit) && hit.entity == left && hit.instanceIndex == 1,
          "Picking or bounds ignored the second instance");
    // A culled prefix must not renumber custom instance data. Compare with the same
    // geometry physically compacted into the first slot.
    const auto both = leftMesh.instances;
    leftMesh.instances.front().transform.position.x = 1000.f;
    const auto culled = capture(world);
    leftMesh.instances.erase(leftMesh.instances.begin());
    Check(culled != edited && capture(world) == culled && viewport.LastFrameDrawCalls() == calls,
          "Culling the first instance changed the surviving instance data");
    leftMesh.instances.front().transform.position.x = 1000.f;
    capture(world);
    Check(viewport.LastFrameDrawCalls() == calls - 2, "Offscreen sections still submitted camera draws");
    leftMesh.instances = both;
    leftMesh.instances[1].transform.scale.x = -1;
    const auto reflected = capture(world);
    Check(viewport.LastFrameDrawCalls() == calls + 2 && reflected != edited,
        "Mirrored instances should split winding groups without losing their data");
    leftMesh.instances[1].transform.scale.x = 1;
    Check(history.Undo(world, selected) && capture(world) == initial &&
          history.Redo(world, selected) && capture(world) == edited, "Instance undo or redo lost GPU state");
    Check(document.SaveAs(map), document.GetLastError());
    RuntimeAssetDatabase fresh;
    World restored("Saved instances", TestRenderResources());
    EditorSceneDocument reopen(restored, fresh, content);
    Check(reopen.OpenWorld(map) && capture(restored) == edited, "Named mesh data changed after save/reopen: " + reopen.GetLastError());
    auto& sun = registry.Add<DirectionalLightComponent>(registry.CreateEntity("Shadow"));
    sun.direction = {0,0,-1};
    sun.castsShadow = true;
    capture(world);
    Check(viewport.LastFrameDrawCalls() == calls + 4, "Shadow passes did not instance the two opaque sections");
    const auto dataOnly = (directory / "InstanceOnly.hlsl").generic_u8string();
    std::ofstream(content / dataOnly) << "float2 Channels = float2(0,1); // @instanceData\n"
        "float4 PSMain(VertexOutput v) : SV_Target { return float4(0, Channels.x, 0, 1); }";
    Check(document.AssignShaderToAllSlots(dataOnly, {left, right}), document.GetLastError());
    const auto valuesOnly = capture(world);
    Check(valuesOnly != edited && valuesOnly[((RenderFixture::Height / 2) * RenderFixture::Width + RenderFixture::Width / 2) * 4 + 1] > 240,
        "The vertex factory was skipped for a shader without material parameters");
    std::cout << "Verified named vertex interpolation, material sharing, instancing, picking, shadows and scene history.\n";
}

static void CheckTranslucentSceneColor(const fs::path& content, RenderFixture& viewport)
{
    RuntimeAssetDatabase database;
    World world("Layered translucency", TestRenderResources());
    EditorSceneDocument document(world, database, content);
    const auto add = [&](int priority, const char* body, bool afterFocus = false) {
        const auto model = CreateTestMesh(content);
        auto gltf = ReadJson(content / model);
        const auto layer = fs::u8path(model).parent_path() / "Layer.hlsl";
        WriteTestMaterials(content / model, gltf, {{"shader", layer.generic_u8string()}, {"alphaMode", "BLEND"},
            {"renderState", {{"translucencySortPriority", priority}, {"sampleSceneColor", priority > 0},
                             {"afterDepthOfField", afterFocus}}}});
        std::ofstream shader(content / layer);
        shader << "// @domain Surface\nfloat4 PSMain(VertexOutput v) : SV_Target {\n";
        if (priority > 0)
        {
            shader << R"(
                if (scenePass.sceneColorTextureIndex == 0xffffffffu) return float4(0,0,0,1);
                Texture2D<float4> bg = ResourceDescriptorHeap[scenePass.sceneColorTextureIndex];
                float3 previous = bg.Load(int3(v.position.xy, 0)).rgb;
            )";
        }
        shader << body << "\n}\n";
        shader.close();
        const auto entity = document.AddModel(model, {});
        Check(entity != NullSceneEntity, document.GetLastError());
        return entity;
    };
    // Register in reverse order. Each color channel depends on the preceding priority.
    add(2, "return float4(previous.g, 0, GetViewUniforms().worldTimeSeconds, 1);");
    const auto middle = add(1, "return float4(0, previous.r, 0, 1);");
    add(-1, "return float4(1,0,0,1);");
    const SceneCameraPose camera{{0,0,4}, {0,0,-1}, {0,1,0}, 55, .01f, 100};
    const auto capture = [&]() { return viewport.Capture(world, {}, SceneViewEnvironment::None, 2.f, &camera); };
    constexpr size_t pixel = 4 * ((RenderFixture::Height / 2 + 10) * RenderFixture::Width + RenderFixture::Width / 2);
    auto frame = capture();
    Check(frame[pixel] > 200 && frame[pixel+1] < 20 && frame[pixel+2] < 20, "Translucent background copy lost a layer");
    world.Tick(1.f);
    frame = capture();
    Check(frame[pixel] > 200 && frame[pixel+2] > 200, "Shader time did not follow the world clock");
    world.GetEntityRegistry().TryGet<VisibilityComponent>(middle)->visible = false;
    frame = capture();
    Check(frame[pixel] < 20 && frame[pixel+2] > 200, "An obsolete scene color snapshot survived a visibility change");
    // The late layer has a lower priority than the blue writer. It can read blue
    // only if the regular pass has finished and the late pass takes a fresh copy.
    add(1, "return float4(0, previous.b, 0, 1);", true);
    frame = capture();
    Check(frame[pixel] < 20 && frame[pixel+1] > 200 && frame[pixel+2] < 20,
          "After-DOF translucency did not sample the completed regular layers");

    // Cover blue with green, then let a second priority sample the
    // accumulated green. The same draw list must work in direct and separate modes.
    auto& registry = world.GetEntityRegistry();
    const auto environment = registry.CreateEntity("Separate translucency");
    registry.Add<WorldEnvironmentComponent>(environment).settings.separateTranslucency = true;
    frame = capture();
    Check(frame[pixel + 1] > 200 && frame[pixel + 2] < 20, "Separate layer failed to read the regular scene");
    add(2, "return float4(previous.g, 0, 0, 0.5);", true);
    frame = capture();
    Check(frame[pixel] > 110 && frame[pixel] < 145 && frame[pixel + 1] > 110 &&
          frame[pixel + 1] < 145 && frame[pixel + 2] < 20,
          "A separate layer lost its prior priority or used opacity instead of transmittance");
    registry.TryGet<WorldEnvironmentComponent>(environment)->settings.separateTranslucency = false;
    const auto direct = capture();
    for (size_t channel = 0; channel < 3; ++channel)
    {
        Check(std::abs(int(direct[pixel + channel]) - int(frame[pixel + channel])) <= 2,
              "Separate composition disagreed with direct blending");
    }
}

static void CheckSurfaceFields(const fs::path& content, RenderFixture& viewport)
{
    RuntimeAssetDatabase database;
    World world("Surface fields", TestRenderResources());
    EditorSceneDocument document(world, database, content);
    auto& registry = world.GetEntityRegistry();
    const auto add = [&](const Json& state, const char* code, float z) {
        const auto model = CreateTestMesh(content);
        auto gltf = ReadJson(content / model);
        const auto field = fs::u8path(model).parent_path() / "Field.hlsl";
        Json material = {{"shader", field.generic_u8string()}};
        if (!state.empty()) { material["alphaMode"] = "BLEND"; material["renderState"] = state; }
        WriteTestMaterials(content / model, gltf, material);
        std::ofstream(content / field) << "// @domain Surface\n" << code;
        const auto entity = document.AddModel(model, {});
        Check(entity != NullSceneEntity, document.GetLastError());
        registry.TryGet<TransformComponent>(entity)->position.z = z;
        return entity;
    };
    const SceneCameraPose camera{{0,0,4}, {0,0,-1}, {0,1,0}, 55, .01f, 100};
    const auto capture = [&]() { return viewport.Capture(world, {}, SceneViewEnvironment::None, 2.f, &camera); };
    constexpr size_t pixel = 4 * ((RenderFixture::Height / 2 + 6) * RenderFixture::Width + RenderFixture::Width / 2 - 12);
    const auto plane = add({}, R"(float4 PSMain(VertexOutput v) : SV_Target {
        return v.position.x < GetViewUniforms().viewportSize.x * 0.5 ? float4(1,0,0,1) : float4(0,0,1,1);
    })", 0.f);
    const auto original = capture();
    Check(original[pixel] > 200 && original[pixel + 2] < 20, "Missing reference plane");
    const auto heat = add({{"distortion", true}}, R"(float4 PSMain(VertexOutput v) : SV_Target {
        return DistortionVector(v, float2(0.08,0), 1);
    })", .12f);
    auto frame = capture();
    Check(frame[pixel] < 20 && frame[pixel + 2] > 200, "Distortion did not sample across the color boundary");
    const auto foreground = add({}, "float4 PSMain(VertexOutput v) : SV_Target { return float4(0,1,0,1); }", 1.f);
    auto& transform = *registry.TryGet<TransformComponent>(foreground);
    transform.position.x = .22f;
    transform.scale = {.18f, .18f, 1.f};
    frame = capture();
    Check(frame[pixel] > 200 && frame[pixel + 1] < 20, "Distortion pulled a foreground object across its silhouette");
    registry.TryGet<VisibilityComponent>(foreground)->visible = false;
    registry.TryGet<VisibilityComponent>(heat)->visible = false;
    const auto environment = registry.CreateEntity("Additive refraction");
    registry.Add<WorldEnvironmentComponent>(environment).settings.additiveDistortion = true;
    const auto offset = R"(float4 PSMain(VertexOutput v) : SV_Target {
        return DistortionVector(v, float2(7 * GetViewUniforms().viewportSize.z, 0), 1);
    })";
    const auto first = add({{"distortion", true}}, offset, .12f);
    frame = capture();
    Check(frame[pixel] > 200, "A single seven-pixel offset crossed a twelve-pixel gap");
    const auto second = add({{"distortion", true}}, offset, .14f);
    frame = capture();
    Check(frame[pixel + 2] > 200, "Overlapping distortion vectors were averaged instead of added");
    const auto third = add({{"distortion", true}}, R"(float4 PSMain(VertexOutput v) : SV_Target {
        return DistortionVector(v, float2(-7 * GetViewUniforms().viewportSize.z, 0), 1);
    })", .16f);
    frame = capture();
    Check(frame[pixel] > 200, "Negative distortion did not cancel the positive displacement");
    for (const auto entity : {first, second, third}) { registry.TryGet<VisibilityComponent>(entity)->visible = false; }
    const auto mirror = add({{"screenSpaceReflections", true}, {"surfaceContact", true}}, R"(
        float4 DepthNormalsPSMain(VertexOutput v) : SV_Target { return ReflectionSurface(v, float3(0.88,0,0.475)); }
        float4 PSMain(VertexOutput v) : SV_Target {
            if (scenePass.sceneReflectionTextureIndex == 0xffffffffu) return float4(0,0,0,1);
            Texture2D<float4> reflections = ResourceDescriptorHeap[scenePass.sceneReflectionTextureIndex];
            float4 hit = reflections.Load(int3(v.position.xy,0));
            if (scenePass.surfaceContactTextureIndex == 0xffffffffu) return float4(0,0,0,1);
            Texture2D<float> contact = ResourceDescriptorHeap[scenePass.surfaceContactTextureIndex];
            float distance = contact.SampleLevel(linearClamp, v.position.xy * GetViewUniforms().viewportSize.zw, 0);
            return float4(hit.r * hit.a, distance, hit.b * hit.a, 1);
        })", .12f);
    registry.TryGet<TransformComponent>(mirror)->scale = {.6f, .6f, 1.f};
    frame = capture();
    Check(frame[pixel] < 20 && frame[pixel + 2] > 180, "Screen reflection missed the second half of the opaque plane");
    Check(frame[pixel + 1] > 42 && frame[pixel + 1] < 94, "Surface contact did not reconstruct a metric edge distance");
    registry.TryGet<VisibilityComponent>(mirror)->visible = false;
    // The oblique ray reaches x = 0.62 m on the plane. Keep the plane
    // wider than the intersection plus a full step of the ray march.
    registry.TryGet<TransformComponent>(plane)->scale = {4, 1, 1};
    const auto roughMirror = add({{"screenSpaceReflections", "hierarchical"}}, R"(
        float4 DepthNormalsPSMain(VertexOutput v) : SV_Target {
            return HierarchicalReflectionSurface(float3(0.88,0,0.475), 0.2, v.position.z);
        }
        float4 PSMain(VertexOutput v) : SV_Target {
            if (scenePass.sceneReflectionTextureIndex == 0xffffffffu) return float4(0,0,0,1);
            Texture2D<float4> reflections = ResourceDescriptorHeap[scenePass.sceneReflectionTextureIndex];
            float4 hit = reflections.Load(int3(v.position.xy, 0));
            return float4(hit.rgb * hit.a, 1);
        })", .45f);
    frame = capture();
    Check(frame[pixel] < 20 && frame[pixel + 2] > 180, "Hierarchical reflection missed the blue half of the plane");
    registry.TryGet<VisibilityComponent>(roughMirror)->visible = false;
    registry.TryGet<TransformComponent>(plane)->scale = {1, 1, 1};
    Check(capture() == original, "Hidden surface effects changed scene color");

    // Both producers are behind the opaque plane. Their independent depth
    // order and masked stencil replacements must survive a subsequent read.
    const auto writer = [&](int order, int bit, float z) {
        const Json stencil = {{"reference", bit}, {"writeMask", bit}, {"pass", "replace"}};
        return add({{"customDepth", {{"priority", order}, {"doubleSided", true}, {"stencil", stencil}}}}, R"(
            // @vertexModifier ModifySurfaceVertex
            void ModifySurfaceVertex(inout VertexOutput v) {
                if (!GetViewUniforms().customDepthPass) { v.position.x += 8 * v.position.w; }
            }
            void CustomDepthPSMain(VertexOutput v) { clip(v.position.x); }
            float4 PSMain(VertexOutput v) : SV_Target { return 0; })", z);
    };
    const auto nearMask = writer(2, 32, -.2f);
    const auto farMask = writer(1, 64, -.4f);
    add({{"translucencySortPriority", 4}}, R"(
        float4 PSMain(VertexOutput v) : SV_Target {
            if (GetViewUniforms().customDepthPass) return 0;
            if (scenePass.customDepthTextureIndex == 0xffffffffu ||
                scenePass.customStencilTextureIndex == 0xffffffffu) return float4(0,0,1,1);
            Texture2D<float> depth = ResourceDescriptorHeap[scenePass.customDepthTextureIndex];
            Texture2D<uint2> stencil = ResourceDescriptorHeap[scenePass.customStencilTextureIndex];
            int3 coord = int3(v.position.xy, 0);
            uint mask = stencil.Load(coord).y;
            return float4((mask & 32u) != 0, (mask & 64u) != 0, depth.Load(coord) > 0, 1);
        })", .2f);
    frame = capture();
    Check(frame[pixel] > 200 && frame[pixel+1] > 200 && frame[pixel+2] > 200, "Missing masked custom depth or stencil plane");
    registry.TryGet<VisibilityComponent>(nearMask)->visible = false;
    frame = capture();
    Check(frame[pixel] < 20 && frame[pixel+1] > 200 && frame[pixel+2] > 200, "Hidden custom stencil was retained");
    registry.TryGet<VisibilityComponent>(farMask)->visible = false;
    frame = capture();
    Check(frame[pixel] < 20 && frame[pixel+1] < 20 && frame[pixel+2] > 200, "Unused custom depth was not removed");
}

static void CheckParticleInstances(const fs::path& content, RenderFixture& viewport)
{
    const auto model = CreateTestMesh(content);
    const auto directory = fs::u8path(model).parent_path();
    auto gltf = ReadJson(content / model);
    const auto blend = Json::parse(R"({
        "enabled":true,"color":{"source":"srcAlpha","destination":"one","operation":"add"},
        "alpha":{"source":"zero","destination":"one","operation":"add"}})");
    WriteTestMaterials(content / model, gltf, {{"shader", (directory / "Emitter.hlsl").generic_u8string()},
        {"alphaMode", "BLEND"}, {"renderState", {{"blend", blend}}}});
    std::ofstream(content / directory / "Emitter.hlsl") << R"(// @domain Surface
// @vertexModifier ModifySurfaceVertex
// @instanceData
float4 ParticleState = float4(0,0,1,0);
// @instanceData
float Blue = 0;
void ModifySurfaceVertex(inout VertexOutput v) { v.color.b = Blue; }
float4 PSMain(VertexOutput v) : SV_Target { return float4(ParticleState.y, ParticleState.w, v.color.b, 0.25); }
)";
    RuntimeAssetDatabase database;
    World world("Particle sources", TestRenderResources());
    EditorSceneDocument document(world, database, content);
    const auto entity = document.AddModel(model, {});
    Check(entity != NullSceneEntity, document.GetLastError());
    auto& mesh = *world.GetEntityRegistry().GetMesh(entity);
    mesh.instances.resize(2);
    mesh.instances[0].transform.position.x = -.65f;
    mesh.instances[1].transform.position.x = .65f;
    mesh.instances[1].customData["Blue"] = {ShaderParameterType::Float, {1.f}};
    auto& emitter = world.GetEntityRegistry().Add<ParticleEmitterComponent>(entity);
    emitter.velocity = {};
    const SceneCameraPose camera{{0,0,4}, {0,0,-1}, {0,1,0}, 55, .01f, 100};
    const auto capture = [&]() { return viewport.Capture(world, {}, SceneViewEnvironment::None, 2.f, &camera); };
    capture();
    const auto calls = viewport.LastFrameDrawCalls();
    emitter.particlesPerSource = 3;
    const auto authored = mesh;
    const auto initial = capture();
    const auto& scene = world.GetScene();
    const auto builds = scene.GetPrimitiveBuildCount();
    Check(scene.GetPrimitives().size() == 1 && scene.GetPrimitives().front()->gpuEmitter &&
          scene.GetPrimitives().front()->InstanceCount() == 2 && scene.GetPrimitives().front()->DrawInstanceCapacity() == 6 &&
          viewport.LastFrameDrawCalls() == calls, "GPU particles expanded on the host or lost instance batching");
    world.Tick(.25f);
    const auto advanced = capture();
    Check(initial != advanced && mesh == authored && scene.GetPrimitiveBuildCount() == builds,
          "Per-instance age did not update in place or modified the authored sources");
    emitter.playbackRate = 0.f;
    emitter.startTime = .25f;
    world.Tick(1.f);
    Check(capture() == advanced, "Seeking the emitter failed to reproduce the rendered state");
    auto& sourceData = mesh.instances[1].customData;
    sourceData["Blue"] = {ShaderParameterType::Float, {0.f}};
    Check(capture() != advanced, "Vertex modifier did not receive the particle source's custom field");
    sourceData["Blue"] = {ShaderParameterType::Float, {1.f}};
    // The first tile is entirely outside the view. The next tiles straddle source
    // boundaries, and the reflected source starts a second draw range.
    mesh.instances.resize(3);
    mesh.instances[0].transform.position.x = -100.f;
    mesh.instances[1].transform.position.x = -.65f;
    mesh.instances[2].transform.position.x = .65f;
    mesh.instances[2].transform.scale.x = -1.f;
    mesh.castsShadow = false;
    emitter.faceCamera = false;
    emitter.particlesPerSource = 129;
    emitter.spawnExtent = {.48f, .7f, 0.f};
    emitter.startScale = emitter.endScale = .045f;
    const auto packed = capture();
    Check(viewport.LastFrameDrawCalls() == calls + 2 && packed == capture(),
          "Mirrored particle ranges were merged or compaction was unstable");
    // Shadow casters use the host reference path. With no lights this produces
    // the same view, including the custom Blue channel on just the second source.
    mesh.castsShadow = true;
    const auto reference = capture();
    Check(!scene.GetPrimitives().front()->gpuEmitter && scene.GetPrimitives().front()->InstanceCount() == 387,
          "Shadow-casting particles lost the sorted host fallback");
    size_t differences = 0;
    for (size_t i = 0; i < packed.size(); ++i)
    { differences += std::abs(int(packed[i]) - int(reference[i])) > 1; }
    Check(differences < 16, "Packed particles lost source transforms, state or instance colors");
    mesh.castsShadow = false;
    mesh.instances.resize(1);
    emitter.particlesPerSource = ParticleEmitterComponent::MaxParticles;
    const auto empty = capture();
    Check(empty != packed && scene.GetPrimitives().front()->InstanceCount() == 1 &&
          scene.GetPrimitives().front()->DrawInstanceCapacity() == ParticleEmitterComponent::MaxParticles,
          "A fully culled emitter expanded its sources on the host");
    mesh.instances[0].transform.position.x = 0.f;
    Check(capture() != empty && viewport.LastFrameDrawCalls() == calls,
          "Indirect draw count failed to recover after zero visible particles");
    mesh.instances.clear();
    Check(capture() != empty && scene.GetPrimitives().front()->gpuEmitter,
          "Implicit origin did not generate a GPU particle stream");
    emitter.particlesPerSource = 3;
    const auto glass = CreateTestMesh(content);
    auto glassMesh = ReadJson(content / glass);
    for (auto& material : glassMesh["materials"]) { material["alphaMode"] = "BLEND"; }
    WriteJson(content / glass, glassMesh);
    const auto pane = document.AddModel(glass, {});
    Check(pane != NullSceneEntity, document.GetLastError());
    capture();
    Check(scene.GetPrimitives().size() == 2 && !scene.GetPrimitives().front()->gpuEmitter &&
          scene.GetPrimitives().front()->InstanceCount() == 3,
          "A sorted alpha surface did not split a shared additive priority");
    auto& layer = *world.GetEntityRegistry().GetMesh(pane);
    layer.castsShadow = false;
    auto& layerEmitter = world.GetEntityRegistry().Add<ParticleEmitterComponent>(pane);
    layerEmitter.particlesPerSource = 5;
    layerEmitter.preserveParticleOrder = true;
    const auto layerFrame = capture();
    Check(scene.GetPrimitives().back()->gpuEmitter && scene.GetPrimitives().back()->DrawInstanceCapacity() == 5 &&
          !scene.GetPrimitives().front()->gpuEmitter && capture() == layerFrame,
          "An ordered alpha emitter lost its GPU batch or incorrectly reordered a different emitter");
    layerEmitter.preserveParticleOrder = false;
    capture();
    Check(!scene.GetPrimitives().back()->gpuEmitter && scene.GetPrimitives().back()->InstanceCount() == 5,
          "Disabling source order did not restore depth sorting");
    world.GetEntityRegistry().TryGet<VisibilityComponent>(pane)->visible = false;
    capture();
    Check(scene.GetPrimitives().size() == 1 && scene.GetPrimitives().front()->gpuEmitter,
          "Removing the alpha sorting constraint did not restore indirect draws");
    // At the same priority, a separate color pass cannot interleave with this
    // emitter. Check both the host fallback decision and the raster batch count.
    const auto lateGlass = CreateTestMesh(content);
    auto lateMesh = ReadJson(content / lateGlass);
    WriteTestMaterials(content / lateGlass, lateMesh,
        {{"shader", ""}, {"alphaMode", "BLEND"}, {"renderState", {{"afterDepthOfField", true}}}});
    Check(document.AddModel(lateGlass, {}) != NullSceneEntity, document.GetLastError());
    capture();
    const auto lateCalls = viewport.LastFrameDrawCalls();
    world.GetEntityRegistry().GetMesh(entity)->instances.resize(2);
    capture();
    Check(scene.GetPrimitives().size() == 2 && scene.GetPrimitives().front()->gpuEmitter &&
          scene.GetPrimitives().front()->DrawInstanceCapacity() == 6 && viewport.LastFrameDrawCalls() == lateCalls,
          "An alpha layer in a separate pass split an additive emitter at the same priority");
    std::cout << "Verified GPU particle seeking, compaction, mirrored sources, host parity and maximum capacity.\n";
}

static void CheckMaterialAssignments(const fs::path& content, RenderFixture& viewport)
{
    const auto model = CreateTestMesh(content);
    const auto folder = fs::u8path(model).parent_path();
    const auto shader = (folder / "Paint.hlsl").generic_u8string();
    const auto texture = (folder / "Red.png").generic_u8string();
    const auto paint = (folder / "Paint.mat").generic_u8string();
    const auto invalid = (folder / "Invalid.mat").generic_u8string();
    const auto map = folder / "Assigned.map";
    auto gltf = ReadJson(content / model);
    gltf["materials"][0]["name"] = "Body";
    WriteTestMaterial(content / folder / "Default.mat", gltf["materials"][0], {{"shader", shader}});
    WriteJson(content / model, gltf);
    std::ofstream(content / shader) << "float Energy = 1;\n"
        "Texture2D BaseColorMap; // @srgb\nfloat4 PSMain(VertexOutput input) : SV_Target { float4 c = SampleSurface(input, BaseColorMap); return float4(c.rgb * Energy, c.a); }\n";
    WriteColorStrip(content / texture, {{{220, 25, 50, 255}, {220, 25, 50, 255}}});
    Json material = {{"version", 1}, {"shader", shader}, {"parameters", {{"Energy", .7}, {"BaseColorMap", texture}}},
        {"doubleSided", true}, {"renderState", {{"castsLocalShadow", false}}}};
    WriteJson(content / paint, material);
    WriteJson(content / invalid, {{"version", 1}, {"shader", "../outside.hlsl"}});

    RuntimeAssetDatabase database;
    World world("Material assignments", TestRenderResources());
    EditorSceneDocument doc(world, database, content);
    const auto left = doc.AddModel(model, {-.7f, 0, 0});
    const auto right = doc.AddModel(model, {.7f, 0, 0});
    Check(left != NullSceneEntity && right != NullSceneEntity, doc.GetLastError());
    const SceneCameraPose camera{{0,0,4}, {0,0,-1}, {0,1,0}, 55, .01f, 100};
    const auto capture = [&](World& scene) { return viewport.Capture(scene, {}, SceneViewEnvironment::None, 2.f, &camera); };
    const auto initial = capture(world);
    auto& slots = world.GetEntityRegistry().GetMesh(left)->slotOverrides;
    bool changed = false;
    Check(!doc.AssignSlotMaterial(invalid, {left}, "Body", &changed) && !changed &&
          !doc.AssignSlotMaterial(shader, {left}, "Body") && !doc.AssignSlotMaterial(paint, {left}, "Missing") &&
          !doc.AssignSlotMaterial(paint, {left, NullSceneEntity}, "Body") && slots.empty() &&
          !world.GetAssetManager().FindMaterial(invalid), "Invalid assignment changed a component or published a broken material");
    Check(fs::remove(content / invalid), "Could not remove the rejected material fixture");
    Check(doc.AssignSlotMaterial(paint, {left}, "Body", &changed) && changed &&
          doc.AssignSlotMaterial(paint, {left}, "Body", &changed) && !changed, doc.GetLastError());
    const auto assigned = capture(world);
    const auto difference = CountPixelChanges(initial, assigned);
    const auto& primitives = world.SyncScene().GetPrimitives();
    Check(difference[0] > 512 && difference[1] == 0 && slots.at("Body").materialAsset == paint &&
          world.GetEntityRegistry().GetMesh(right)->slotOverrides.empty() && world.GetAssetManager().FindMaterial(paint) &&
          !primitives.front()->meshBatches.front().surface->renderState.castsLocalShadow &&
          primitives.back()->meshBatches.front().surface->renderState.castsLocalShadow,
          "A material override lost its state or affected a second component sharing the mesh");
    Check(doc.SaveAs(map), doc.GetLastError());
    const auto saved = ReadJson(content / map)["persistentLevel"]["entities"][0]["components"]["staticMesh"]["slotOverrides"]["Body"];
    Check(saved.size() == 1 && saved.at("materialAsset") == paint, "Material assignment embedded defaults in the map");
    RuntimeAssetDatabase fresh;
    World reopenedWorld("Reopened material", TestRenderResources());
    EditorSceneDocument reopened(reopenedWorld, fresh, content);
    Check(reopened.OpenWorld(map) && capture(reopenedWorld) == assigned,
          "Saved material did not restore all bindings: " + reopened.GetLastError());

    Check(doc.AssignSlotMaterial(paint, {right}, "Body"), doc.GetLastError());
    const auto shared = capture(world);
    WriteColorStrip(content / texture, {{{25, 210, 60, 255}, {25, 210, 60, 255}}});
    Check(doc.ReimportResource(texture), doc.GetLastError());
    const auto reloaded = CountPixelChanges(shared, capture(world));
    Check(reloaded[0] > 512 && reloaded[1] > 512, "Shared material base color did not reload");
    WriteColorStrip(content / texture, {{{220, 25, 50, 255}, {220, 25, 50, 255}}});
    Check(doc.ReimportResource(texture) && capture(world) == shared, "Material base color did not restore");
    WriteJson(content / paint, {{"version", 1}, {"shader", "Missing.hlsl"}});
    Check(!doc.Reimport(paint) && capture(world) == shared, "A failed reimport replaced a working material");
    material["parameters"]["Energy"] = .2;
    WriteJson(content / paint, material);
    Check(doc.Reimport(paint), doc.GetLastError());
    const auto updated = capture(world);
    const auto both = CountPixelChanges(shared, updated);
    Check(both[0] > 512 && both[1] > 512, "Material reimport did not update all instances");
    Check(doc.SetShaderParameter({left}, "Body", shader, "Energy", ShaderParameterValue{ShaderParameterType::Float, {.9f}}, changed) &&
          changed, doc.GetLastError());
    const auto local = CountPixelChanges(updated, capture(world));
    Check(local[0] > 512 && local[1] == 0, "Local parameter edit did not stay on one component");
    const auto copy = (folder / "Local paint.mat").generic_u8string();
    const auto editedAppearance = capture(world);
    Check(!doc.SaveSlotMaterialAs(paint, left, "Body") && !doc.SaveSlotMaterialAs("../Escape.mat", left, "Body") &&
          !doc.SaveSlotMaterialAs(copy, left, "Missing") && !Exists(content / copy), "Invalid Save As modified content");
    Check(doc.SaveSlotMaterialAs(copy, left, "Body"), doc.GetLastError());
    const auto savedMaterial = Material::Load(content, copy);
    Check(savedMaterial && savedMaterial->shader == shader && savedMaterial->parameters.at("BaseColorMap").resourceKey == texture &&
          savedMaterial->parameters.at("Energy").numbers[0] == .9f &&
          savedMaterial->renderState.doubleSided && !savedMaterial->renderState.castsLocalShadow &&
          slots.at("Body").materialAsset == copy && slots.at("Body").shaderParameters.empty() &&
          world.GetEntityRegistry().GetMesh(right)->slotOverrides.at("Body").materialAsset == paint &&
          capture(world) == editedAppearance, "Save As did not preserve appearance, settings or sharing boundaries");
    slots.at("Body").visible = false;
    slots.at("Body").tint = glm::vec4(.3f);
    slots.at("Body").shaderParameters["BaseColorMap"] = {ShaderParameterType::Texture2D, {}, ShaderDefaultWhiteTexture};
    Check(doc.AssignSlotMaterial({}, {left}, "Body", &changed) && changed, doc.GetLastError());
    MeshSlotOverrides hidden;
    hidden.visible = false;
    Check(slots.at("Body") == hidden, "Material reset lost visibility or retained stale values");
    slots.at("Body").visible = true;
    Check(doc.AssignSlotMaterial({}, {right}, "Body") && capture(world) == initial,
          "Clearing material overrides did not restore the mesh defaults");
}

static void CheckDirectSurfaceBinding(const fs::path& content, RenderFixture& viewport)
{
    const auto model = CreateTestMesh(content);
    const auto folder = fs::u8path(model).parent_path();
    const auto authored = (folder / "Tint.hlsl").generic_u8string();
    auto data = ReadJson(content / model);
    data["materials"][0]["name"] = "Front";
    data["materials"][1]["name"] = "Back";
    data["materials"].push_back({{"name", "Unused"}});
    WriteTestMaterial(content / folder / "Front.mat", data["materials"][0], {
        {"shader", authored}, {"parameters", {{"Energy", .7}}}, {"alphaMode", "MASK"}, {"alphaCutoff", .3},
        {"renderState", {{"translucencySortPriority", 2}, {"castsDirectionalShadow", false}, {"receivesShadowMaps", false},
                         {"directionalShadowLayer", 2}, {"directionalShadowMask", 5}, {"depthPrepass", false}}}});
    WriteTestMaterial(content / folder / "Back.mat", data["materials"][1], {
        {"shader", ""}, {"renderState", {{"translucencySortPriority", 5}, {"castsLocalShadow", false}}}});
    WriteJson(content / model, data);
    const auto compatible = (folder / "TintAlternate.hlsl").generic_u8string();
    const auto different = (folder / "Reflection.hlsl").generic_u8string();
    const auto image = (folder / "Mask.png").generic_u8string();
    WriteColorStrip(content / image, {{{190, 20, 10, 255}, {190, 20, 10, 255}}});
    const char* body = R"(
Texture2D Mask;
float Energy = 1;
float4 PSMain(VertexOutput input) : SV_Target { return float4(Mask.Sample(linearWrap, input.uv).rgb * Energy, 1); }
)";
    std::ofstream(content / authored) << body;
    std::ofstream(content / compatible) << "// @domain Surface\n// @blend Opaque\n// @twoSided true\n" << body;
    std::ofstream(content / different) << R"(
// @domain Surface
// @blend Translucent
TextureCube Mask;
float3 Energy = float3(.1, .3, .8);
float4 PSMain(VertexOutput input) : SV_Target
{ return float4(Mask.Sample(linearWrap, float3(input.uv, 1)).rgb * Energy, .7); }
)";
    RuntimeAssetDatabase database;
    World world("Direct shader binding", TestRenderResources());
    EditorSceneDocument doc(world, database, content);
    const auto entity = doc.AddModel(model, {0,0,0});
    std::vector<SceneEntity> selection{entity};
    auto& registry = world.GetEntityRegistry();
    Check(entity != NullSceneEntity, doc.GetLastError());
    auto& component = *registry.GetMesh(entity);
    component.sectionIndex = 1;
    Check(doc.AssignShaderToAllSlots(compatible, selection) && component.slotOverrides.size() == 1 &&
          component.slotOverrides.at("Back").shaderAsset == compatible, "Batch assignment escaped a single-section mesh");
    component.sectionIndex = MeshComponent::AllSections;
    Check(doc.AssignShaderToAllSlots(authored, selection), doc.GetLastError());
    const auto assigned = component.slotOverrides;
    Check(assigned.size() == 2 && assigned.at("Front").shaderAsset == authored && assigned.at("Back").shaderAsset == authored,
          "Batch assignment did not replace exactly the two used slots");
    bool repeated = true;
    Check(doc.AssignShaderToAllSlots(authored, selection, &repeated) && !repeated,
          "Repeating the same assignment created an edit");
    Check(!doc.AssignSlotShader(different, {entity, NullSceneEntity}, "Front") &&
          !doc.AssignSlotShader(different, selection, "Unused") && !doc.AssignSlotShader(different, selection, {}) &&
          !doc.AssignShaderToAllSlots(different, {entity, NullSceneEntity}) && component.slotOverrides == assigned,
          "Invalid slot or group drop changed a valid mesh");
    const SceneCameraPose camera{{0,0,4}, {0,0,-1}, {0,1,0}, 55, .01f, 100};
    const auto capture = [&](World& scene) { return viewport.Capture(scene, {}, SceneViewEnvironment::None, 2.f, &camera); };
    const auto initial = capture(world);
    bool changed = false;
    ShaderParameterValue mask{ShaderParameterType::Texture2D};
    mask.resourceKey = image;
    Check(doc.SetShaderParameter(selection, "Front", authored, "Mask", mask, changed) && changed &&
          doc.SetShaderParameter(selection, "Front", authored, "Energy", ShaderParameterValue{ShaderParameterType::Float, {.4f}}, changed) &&
          changed, doc.GetLastError());
    const auto tinted = capture(world);
    Check(initial != tinted, "Slot texture and scalar did not reach the shader");
    const auto binding = [](World& scene, size_t index = 0) {
        return scene.SyncScene().GetPrimitives().front()->meshBatches.at(index).surface;
    };
    const auto inherited = binding(world);
    Check(inherited->renderState.translucencySortPriority == 2 && binding(world, 1)->renderState.translucencySortPriority == 5,
          "Per-section sort priorities leaked between materials");
    Check(!inherited->renderState.castsDirectionalShadow && inherited->renderState.castsLocalShadow &&
          binding(world, 1)->renderState.castsDirectionalShadow && !binding(world, 1)->renderState.castsLocalShadow,
          "Per-section shadow participation leaked between materials");
    Check(!inherited->renderState.receivesShadowMaps && binding(world, 1)->renderState.receivesShadowMaps,
          "Shadow reception must be independent of local and directional casting");
    Check(inherited->renderState.alphaMode == SurfaceBlendMode::Mask && inherited->renderState.alphaCutoff == .3f &&
          inherited->renderState.depthPrepass == false, "Missing shader state did not inherit the source slot");
    Check(doc.AssignSlotShader(compatible, selection, "Front"), doc.GetLastError());
    const auto same = binding(world);
    Check(same->renderState.translucencySortPriority == 0 && binding(world, 1)->renderState.translucencySortPriority == 5,
          "A blend preset must reset only the selected section's imported sort priority");
    Check(same->renderState.directionalShadowLayer == 2 && same->renderState.directionalShadowMask == 5 &&
          binding(world, 1)->renderState.directionalShadowLayer == 0 && binding(world, 1)->renderState.directionalShadowMask == UINT32_MAX,
          "The shadow layer did not survive a shader change or affected other sections");
    Check(!same->renderState.castsDirectionalShadow && same->renderState.castsLocalShadow,
          "Changing the color blend mode reset shadow participation");
    Check(!same->renderState.receivesShadowMaps && binding(world, 1)->renderState.receivesShadowMaps,
          "Changing the color blend mode reset shadow reception or affected another section");
    const auto alternate = capture(world);
    const auto* energyDefault = same->parameters.shader->layout.Find("Energy");
    Check(same->renderState.alphaMode == SurfaceBlendMode::Opaque && !same->renderState.depthPrepass &&
          component.slotOverrides.at("Front").shaderParameters.empty() && energyDefault &&
          !std::memcmp(same->parameters.words.data() + energyDefault->byteOffset / 4,
                       energyDefault->defaultValue.numbers.data(), sizeof(float)) &&
          same->parameters.textures.at(0).owner != inherited->parameters.textures.at(0).owner &&
          alternate != tinted && alternate != initial,
          "Switching shaders inherited old parameter values or leaked the material depth override into @blend");
    EditorSceneHistory history;
    Check(history.Reset(registry, selection, true), "Cannot snapshot the compatible shader");
    Check(doc.AssignSlotShader(different, selection, "Front"), doc.GetLastError());
    history.NotifyEdit();
    Check(history.Commit(registry, selection), "Cannot commit a direct shader swap");
    const auto reflected = capture(world);
    const auto checkCube = [&](World& scene) {
        const auto bound = binding(scene);
        const auto& params = bound->parameters;
        const auto* energy = params.shader->layout.Find("Energy");
        Check(bound->renderState.alphaMode == SurfaceBlendMode::Blend && params.textures.size() == 1 &&
              params.textures.front().owner->type == ShaderParameterType::TextureCube &&
              energy && !std::memcmp(params.words.data() + energy->byteOffset / 4, energy->defaultValue.numbers.data(), 3 * sizeof(float)) &&
              binding(scene, 1)->parameters.shader != params.shader, "Wrong resource, scalar or secondary slot used after shader swap");
    };
    checkCube(world);
    Check(reflected != alternate && history.Undo(world, selection) && capture(world) == alternate &&
          history.Redo(world, selection) && capture(world) == reflected, "Shader swap did not survive undo/redo");
    const auto map = folder / "Surface.map";
    Check(doc.SaveAs(map), doc.GetLastError());
    const auto mesh = ReadJson(content / map)["persistentLevel"]["entities"][0]["components"]["staticMesh"];
    Check(!mesh.contains("shaderAsset") && !mesh.contains("shaderParameters") &&
          mesh.at("slotOverrides").at("Back").at("shaderAsset") == authored &&
          mesh.at("slotOverrides").at("Front").at("shaderAsset") == different &&
          mesh.at("slotOverrides").at("Front").size() == 1, "A shader swap left stale overrides in the map");
    Check(fs::remove(content / image), "Could not remove the unused texture before reopen");
    World restored("Reopened direct shaders", TestRenderResources());
    EditorSceneDocument reopened(restored, database, content);
    Check(reopened.OpenWorld(map) && capture(restored) == reflected, "Typed fallback did not survive reopen: " + reopened.GetLastError());
    checkCube(restored);
    const auto selected = restored.GetEntityRegistry().GetEntities().front();
    const auto& slots = restored.GetEntityRegistry().GetMesh(selected)->slotOverrides;
    Check(reopened.AssignSlotShader({}, {selected}, "Front") && capture(restored) == initial &&
          !slots.count("Front") && slots.at("Back").shaderAsset == authored,
          "Clearing the shader did not restore the material's own parameters");
    Check(reopened.AssignShaderToAllSlots(different, {selected}) && reopened.AssignSlotShader({}, {selected}, "Front") &&
          !slots.count("Front") &&
          slots.at("Back").shaderAsset == different && binding(restored)->parameters.shader != binding(restored, 1)->parameters.shader,
          "Resetting one shader changed a second slot");
    std::cout << "Verified direct shader assignment, typed resources, pass state, undo, reopen and reset.\n";
}

static void CheckOcclusionCapsules(const fs::path& content, RenderFixture& viewport)
{
    const auto model = CreateTestMesh(content);
    const auto folder = fs::u8path(model).parent_path();
    const auto surface = folder / "ReadLighting.hlsl";
    const auto lut = folder / "Visibility.png";
    // Non-white lookup values give the built-in Studio pass a nonzero log-visibility response.
    WriteColorStrip(content / lut, {{{0,0,249,249}, {0,0,249,249}}});
    std::ofstream(content / surface) << R"(
float4 PSMain(VertexOutput input) : SV_Target
{
    Texture2D<float4> lighting = ResourceDescriptorHeap[scenePass.sceneLightingTextureIndex];
    float4 visibility = lighting.Load(int3(input.position.xy / 2, 0));
    return float4(abs(visibility.xyz), 1);
}
)";
    RuntimeAssetDatabase database;
    World world("Capsule collection", TestRenderResources());
    EditorSceneDocument doc(world, database, content);
    auto& registry = world.GetEntityRegistry();
    const auto environment = registry.CreateEntity("Environment");
    auto& settings = registry.Add<WorldEnvironmentComponent>(environment).settings;
    bool changed = false;
    Check(doc.SetLightingModel(LightingModel::Studio, {environment}, changed) && changed, doc.GetLastError());
    const ShaderParameterValue texture{ShaderParameterType::Texture2D, {}, lut.generic_u8string()};
    Check(doc.SetShaderParameter({environment}, {}, settings.GetLightingShader(), "VisibilityLUT", texture, changed,
                                 ShaderTarget::SceneLighting) && changed, doc.GetLastError());
    const auto receiver = doc.AddModel(model, {});
    const auto caster = doc.AddModel(model, {0, 0, -.3f});
    Check(doc.AssignShaderToAllSlots(surface, {receiver, caster}), doc.GetLastError());
    const auto parent = registry.CreateEntity("Parent");
    Check(registry.SetParent(caster, parent), "Cannot attach capsule caster");
    registry.TryGet<TransformComponent>(caster)->scale = glm::vec3(.25f);
    auto& mesh = *registry.GetMesh(caster);
    const SceneCameraPose camera{{0,0,4}, {0,0,-1}, {0,1,0}, 55, .01f, 100};
    const auto capture = [&]() { return viewport.Capture(world, {}, SceneViewEnvironment::None, 2.f, &camera); };
    const auto empty = capture();
    // The scaled caster is behind the receiver. Its capsule straddles the receiver plane.
    mesh.occlusionCapsules.push_back({{0.f,.25f,.6f}, {0.f,1.25f,1.8f}, .2f});
    const auto one = capture();
    Check(one != empty, "Lighting did not receive the capsule buffer");
    registry.TryGet<TransformComponent>(parent)->position.x = .125f;
    const auto moved = capture();
    Check(moved != one, "Parent movement did not reach the GPU capsule endpoints");
    mesh.instances.resize(2);
    mesh.instances[1].transform.position.x = .5f;
    const auto two = capture();
    Check(two != moved, "Explicit instances shared a single occluder");
    mesh.instances.clear();
    mesh.occlusionCapsules.push_back({{.5f,.25f,.6f}, {.5f,1.25f,1.8f}, .2f});
    Check(capture() == two, "Equivalent instance and local capsule transforms differ");
    mesh.occlusionCapsules.pop_back();
    const auto other = registry.DuplicateEntity(caster);
    registry.TryGet<TransformComponent>(other)->position.x = .125f;
    Check(capture() == two, "Another entity's shadow shape replaced the first one");
    registry.TryGet<VisibilityComponent>(other)->visible = false;
    Check(capture() == moved, "Hiding the second entity removed the wrong capsule");
    registry.GetMesh(caster)->castsShadow = false;
    Check(capture() == empty, "Disabling shadow casting retained a stale capsule descriptor");
}

static void CheckSharedCoverage(const fs::path& content, RenderFixture& viewport)
{
    const auto model = CreateTestMesh(content);
    const auto folder = fs::u8path(model).parent_path();
    const auto program = folder / "Coverage.hlsl";
    std::ofstream(content / program) << R"(
float Coverage = 1.0;
float Offset = 0; // @primitiveData
float Enabled = 1; // @instanceData
float GetMaterialCoverage(VertexOutput v) { return Coverage * Enabled + Offset - .5; }
float4 PSMain(VertexOutput v) : SV_Target { return float4(1,0,0,1); }
)";
    const auto background = folder / "Receiver.hlsl";
    std::ofstream(content / background) << R"(
float4 PSMain(VertexOutput v) : SV_Target
{
    float shadow = SampleSceneShadow(v.worldPosition, float3(0,0,1), 0);
    return float4(0, shadow, 0, 1);
}
)";
    RuntimeAssetDatabase database;
    World world("Material coverage", TestRenderResources());
    EditorSceneDocument doc(world, database, content);
    const auto back = doc.AddModel(model, {});
    const auto front = doc.AddModel(model, {0,0,.3f});
    Check(doc.AssignShaderToAllSlots(program, {front}) && doc.AssignShaderToAllSlots(background, {back}), doc.GetLastError());
    auto& registry = world.GetEntityRegistry();
    registry.GetMesh(back)->castsShadow = false;
    registry.TryGet<TransformComponent>(front)->scale = glm::vec3(.35f);
    auto& light = registry.Add<DirectionalLightComponent>(registry.CreateEntity("Key"));
    light.direction = glm::normalize(glm::vec3(.85f, 0, 1));
    light.shadow.resolution = 256;
    light.castsShadow = false;
    const SceneCameraPose camera{{0,0,4}, {0,0,-1}, {0,1,0}, 55, .01f, 100};
    const auto capture = [&]() { return viewport.Capture(world, {}, SceneViewEnvironment::None, 2.f, &camera); };
    auto& mesh = *registry.GetMesh(front);
    auto& visible = registry.TryGet<VisibilityComponent>(front)->visible;
    const auto setCoverage = [&](std::optional<ShaderParameterValue> value) {
        for (const auto& entry : mesh.slotOverrides)
        {
            bool changed = false;
            Check(doc.SetShaderParameter({front}, entry.first, program.generic_u8string(), "Coverage", value, changed), doc.GetLastError());
        }
    };
    auto& environment = registry.Add<WorldEnvironmentComponent>(registry.CreateEntity("Environment"));
    for (const bool hdr : {false, true})
    {
        environment.settings.sceneColor = hdr ? SceneColorFormat::RGBA16Float : SceneColorFormat::Automatic;
        visible = false;
        const auto hidden = capture();
        visible = true;
        setCoverage(std::nullopt);
        Check(capture() != hidden, "Opaque foreground disappeared");
        setCoverage(ShaderParameterValue{ShaderParameterType::Float, {0}});
        Check(capture() == hidden, "Fully masked foreground still occluded the receiver");
    }
    setCoverage(std::nullopt);
    const auto noShadow = capture();
    light.castsShadow = true;
    Check(capture() != noShadow, "Coverage fixture did not project a shadow");
    visible = false;
    const auto hidden = capture();
    visible = true;
    mesh.instances.resize(1);
    mesh.instances[0].customData["Enabled"] = {ShaderParameterType::Float, {0}};
    Check(capture() == hidden, "Instance coverage did not discard depth and shadow samples");
    mesh.instances.clear();
    mesh.primitiveData["Offset"] = {ShaderParameterType::Float, {-1}};
    Check(capture() == hidden, "Primitive coverage did not discard depth and shadow samples");
    mesh.primitiveData.clear();
    setCoverage(ShaderParameterValue{ShaderParameterType::Float, {0}});
    Check(capture() == hidden, "Reflected material coverage did not reach all passes");
    const auto key = program.generic_u8string();
    auto& assets = world.GetAssetManager();
    const auto* layout = assets.GetShaderLayout(key);
    Check(layout && layout->hasCoverage && !layout->inputs.HasVertexAttributes() &&
          layout->Find("Coverage") && layout->Find("Coverage")->usedByEntry, "Coverage metadata was not published");
    for (auto declaration : {"float Enabled; // @primitiveData", "float Offset;", "float Coverage; // @instanceData"})
    {
        std::ofstream(content / program) << declaration << "\nfloat4 PSMain(VertexOutput v) : SV_Target { return 1; }\n";
        std::string error;
        Check(!assets.RegisterShaderAsset(content, key, &error, true) && !error.empty() &&
              assets.GetShaderLayout(key) == layout && capture() == hidden, "Reimport silently changed the binding source");
    }
    std::cout << "Verified shared coverage in color, depth and shadow passes.\n";
}

static void CheckPassAssets(const fs::path& content, const fs::path& output, const fs::path& shaders)
{
    const auto mesh = CreateTestMesh(content);
    const auto folder = fs::u8path(mesh).parent_path();
    const auto display = (folder / "Grade.hlsl").generic_u8string();
    const auto grade = (folder / "Grade.mat").generic_u8string();
    const auto overlay = (folder / "Overlay.mat").generic_u8string();
    const auto surface = (folder / "Surface.mat").generic_u8string();
    std::ofstream(content / display) << "// @domain PostProcess\nfloat GradeWeight = 0;\n"
        "float4 PSMain(VertexOutput input) : SV_Target { return float4(GradeWeight, 0, 0, 1); }\n";
    ProjectContent project(content, shaders);
    std::string error;
    Check(project.Create(content / surface, false, error), error);
    Check(project.Create(content / overlay, false, error, content / display), error);
    Material authored;
    authored.shader = display;
    authored.domain = MaterialDomain::PostProcess;
    authored.stage = PostProcessStage::BeforeBloom;
    authored.parameters["GradeWeight"] = ShaderParameterValue{ShaderParameterType::Float, {.4f}};
    Check(project.CreateMaterial(content / grade, authored, error), error);
    Check(GetAssetFileKind(content / grade) == AssetFileKind::PostProcessMaterial &&
          GetAssetFileKind(content / surface) == AssetFileKind::Material &&
          ReadJson(content / overlay).at("stage") == "AfterTonemapping" &&
          ReadJson(content / grade).at("stage") == "BeforeBloom", "Incorrect material domain or stage on creation");

    RuntimeAssetDatabase database;
    World world("Pass editing", TestRenderResources());
    EditorSceneDocument doc(world, database, content);
    auto& registry = world.GetEntityRegistry();
    const auto model = doc.AddModel(mesh, {});
    const auto* info = world.GetAssetManager().FindMeshAsset(mesh);
    Check(info && !info->slots.empty() && model != NullSceneEntity, doc.GetLastError());
    const auto slot = info->slots.front().name;
    const auto id = registry.CreateEntity("Volume");
    registry.Add<PostProcessVolumeComponent>(id).unbound = true;
    const auto second = registry.CreateEntity("Overlay");
    auto& box = registry.Add<PostProcessVolumeComponent>(second);
    box.unbound = true;
    box.priority = 5;
    box.blendWeight = .5f;
    const auto entries = [&](SceneEntity entity) -> auto& {
        return registry.TryGet<PostProcessVolumeComponent>(entity)->settings.postProcessMaterials;
    };
    const auto environment = registry.CreateEntity("Environment");
    registry.Add<WorldEnvironmentComponent>(environment);
    bool changed = false;
    Check(!doc.SetLightingModel(LightingModel::Studio, {}, changed) && !changed &&
          !doc.SetLightingModel(LightingModel::Studio, {environment, id}, changed) && !changed &&
          registry.GetRenderSettings().lightingModel == LightingModel::Default,
          "Lighting changed despite an invalid destination");
    Check(doc.SetLightingModel(LightingModel::Studio, {environment}, changed) && changed, doc.GetLastError());
    const auto lighting = registry.GetRenderSettings().GetLightingShader();
    Check(world.GetAssetManager().HasShaderAsset(lighting, ShaderTarget::SceneLighting) &&
          world.GetAssetManager().HasShaderAsset(registry.GetRenderSettings().GetShadowShader(), ShaderTarget::ShadingMask),
          "The studio lighting passes were not loaded");
    Check(doc.AssignSlotMaterial(surface, {model}, slot, &changed) && changed, doc.GetLastError());
    Check(!doc.AssignPostProcessMaterial(surface, {id}, {}, changed) && !changed &&
          !doc.AssignPostProcessMaterial(display, {id}, {}, changed) && !changed &&
          !doc.AssignPostProcessMaterial(grade, {id, environment}, {}, changed) && !changed && entries(id).empty(),
          "A rejected assignment modified the volume");

    std::vector<SceneEntity> selected{id, second};
    EditorSceneHistory history;
    Check(history.Reset(registry, selected, true), "Cannot initialize volume history");
    Check(doc.AssignPostProcessMaterial(grade, selected, {}, changed) && changed &&
          entries(id).size() == 1 && entries(second).size() == 1, doc.GetLastError());
    history.NotifyEdit();
    Check(history.Commit(registry, selected) && history.Undo(world, selected) && entries(id).empty() && entries(second).empty() &&
          history.Redo(world, selected) && entries(id).size() == 1 && entries(second).size() == 1, "Volume undo/redo failed");
    Check(!doc.AssignSlotMaterial(grade, {model}, slot, &changed) && !changed &&
          !doc.AssignSlotShader(display, {model}, slot, &changed) && !changed &&
          registry.GetMesh(model)->slotOverrides.at(slot).materialAsset == surface,
          "The mesh accepted a post process asset");
    Check(!doc.AssignPostProcessMaterial(overlay, selected, 1, changed) && !changed &&
          doc.AssignPostProcessMaterial(grade, selected, 0, changed) && !changed,
          "Replacing a nonexistent or identical entry changed a volume");
    entries(second).front().blendWeight = .25f;
    entries(second).front().enabled = false;
    Check(doc.AssignPostProcessMaterial(overlay, {second}, 0, changed) && changed &&
          entries(second).front() == PostProcessMaterialEntry{overlay, .25f, false}, "Replacing a material reset its controls");
    Check(doc.AssignPostProcessMaterial(grade, {second}, {}, changed) && changed, doc.GetLastError());
    entries(second).back().blendWeight = .75f;
    auto copy = *world.GetAssetManager().FindMaterial(overlay);
    copy.stage = PostProcessStage::ReplacingTonemapper;
    copy.parameters["GradeWeight"] = ShaderParameterValue{ShaderParameterType::Float, {.6f}};
    const auto copyKey = (folder / "Copy.mat").generic_u8string();
    Check(!doc.SavePostProcessMaterialAs(copyKey, selected, 0, copy) && !Exists(content / copyKey) &&
          !doc.SavePostProcessMaterialAs(overlay, {second}, 0, copy), "Save As overwrote a material or accepted stale targets");
    Check(doc.SavePostProcessMaterialAs(copyKey, {second}, 0, copy) &&
          entries(second).front() == PostProcessMaterialEntry{copyKey, .25f, false} &&
          world.GetAssetManager().FindMaterial(copyKey)->parameters.at("GradeWeight").numbers[0] == .6f &&
          world.GetAssetManager().FindMaterial(overlay)->parameters.empty(), "Save As modified the shared source or the entry weight");
    Check(!doc.SetShaderParameter({id}, {}, display, "GradeWeight",
          ShaderParameterValue{ShaderParameterType::Float, {.8f}}, changed, ShaderTarget::PostProcess) && !changed,
          "The volume accepted a direct shader override");

    std::string lut = "Environments/StudioLighting/SourceData/OcclusionVisibility.dds";
    if (Exists(content / lut))
    {
        const DecodedImage preview(content / lut);
        Check(preview.Data() && preview.GetWidth() == 256 && preview.GetHeight() == 1 &&
              preview.Data()[0] == 0 && preview.Data()[255 * 4] == 255, "Cannot preview the lighting DDS lookup");
    }
    else
    {
        lut = (folder / "Visibility.png").generic_u8string();
        WriteColorStrip(content / lut, {{{0,0,0,255}, {255,255,255,255}}});
    }
    const auto* resource = world.GetAssetManager().GetShaderLayout(lighting)->Find("VisibilityLUT");
    Check(resource != nullptr, "Missing reflected lighting texture");
    auto texture = resource->defaultValue;
    texture.resourceKey = lut;
    Check(doc.SetShaderParameter({environment}, {}, lighting, "VisibilityLUT", texture, changed, ShaderTarget::SceneLighting) && changed,
          doc.GetLastError());
    registry.TryGet<VisibilityComponent>(environment)->visible = false;
    world.DiscardUnusedShaderAsset(lighting);
    world.DiscardUnusedShaderResource(lut);
    world.DiscardUnusedMaterial(copyKey);
    Check(world.GetAssetManager().HasShaderAsset(lighting) && world.GetAssetManager().HasShaderResource(lut) &&
          world.GetAssetManager().FindMaterial(copyKey), "An inactive component lost its resources");
    auto& dormant = registry.TryGet<WorldEnvironmentComponent>(environment)->settings.lightingParameters;
    dormant["Unregistered"] = {ShaderParameterType::Texture2D, {}, "Missing.png"};
    Check(!world.ValidateLevelAssets(registry), "Inactive screen-pass override accepted a missing texture");
    dormant.erase("Unregistered");
    registry.TryGet<VisibilityComponent>(environment)->visible = true;
    const auto path = folder / "PassAssets.map";
    Check(doc.SaveAs(path), doc.GetLastError());
    Check(doc.SetLightingModel(LightingModel::Default, {environment}, changed) && changed &&
          registry.GetRenderSettings().lightingParameters.empty(), "Cleared lighting retained stale bindings");

    World restored("Reload passes", TestRenderResources());
    EditorSceneDocument reopened(restored, database, content);
    Check(reopened.OpenWorld(path), reopened.GetLastError());
    restored.SyncScene();
    const auto& settings = restored.GetEntityRegistry().GetRenderSettings();
    const auto& assets = restored.GetAssetManager();
    const auto* material = assets.FindMaterial(grade);
    Check(settings.lightingModel == LightingModel::Studio && settings.lightingParameters.at("VisibilityLUT").resourceKey == lut &&
          assets.FindMaterial(copyKey) && assets.FindMaterial(copyKey)->stage == PostProcessStage::ReplacingTonemapper &&
          material && material->stage == PostProcessStage::BeforeBloom, "Lighting or material was lost on map reload");
    const auto blended = restored.ResolvePostProcess({});
    Check(blended.postProcessMaterials == std::vector<PostProcessMaterialEntry>{{grade, 1.f}, {grade, .375f}},
          "Volume and material weights did not compose independently in order");
    const auto packed = MaterialBindings::BindPostProcess(assets, *material);
    const auto* weight = assets.GetShaderLayout(display)->Find("GradeWeight");
    float gpuValue = 0.f;
    Check(weight && weight->byteOffset / 4 < packed.words.size(), "Lost post-process shader layout");
    std::memcpy(&gpuValue, packed.words.data() + weight->byteOffset / 4, sizeof(gpuValue));
    Check(gpuValue == .4f, "The material's parameter was not packed independently of volume weights");
    auto edited = ReadJson(content / grade);
    edited["stage"] = "BeforeTonemapping";
    WriteJson(content / grade, edited);
    Check(reopened.Reimport(grade) && assets.FindMaterial(grade)->stage == PostProcessStage::BeforeTonemapping,
          "Reimport ignored a post process material stage change");
    WriteJson(content / grade, ReadJson(content / surface));
    Check(!reopened.Reimport(grade) && assets.FindMaterial(grade)->domain == MaterialDomain::PostProcess,
          "Reimport changed the domain of a referenced material");
    WriteJson(content / grade, edited);

    const auto root = output / "PassImports";
    fs::create_directories(root);
    ProjectContent target(root, shaders);
    fs::path imported;
    Check(target.Import(content / lut, root, imported, error) && Exists(imported), error);
    Check(target.Import(content / grade, root, imported, error), error);
    const auto importedMaterial = Material::Load(root, imported.lexically_relative(root).generic_u8string(), &error);
    Check(importedMaterial && importedMaterial->domain == MaterialDomain::PostProcess &&
          importedMaterial->stage == PostProcessStage::BeforeTonemapping && Exists(root / importedMaterial->shader),
          "Material import lost its domain, stage or shader dependency");

    // Layout references can occur without a textual include. Exercise the content tools with an isolated test shader.
    const auto programOnly = content / folder / "LightOnly.hlsl";
    std::ofstream(programOnly) << "// @domain ScreenPass\n// @pass SceneLighting\n// @lightParameters "
        << (folder / "Layout.hlsli").generic_u8string() << "\nfloat4 PSMain(VertexOutput Input) : SV_Target { return 0; }\n";
    std::ofstream(content / folder / "Layout.hlsli") << "struct LightParameters { float Energy; };\n";
    std::vector<fs::path> dependencies;
    Check(project.Dependencies(programOnly, dependencies, error) &&
          std::find(dependencies.begin(), dependencies.end(), content / folder / "Layout.hlsli") != dependencies.end(),
          "A lighting layout without a textual include was not tracked");
    Check(target.Import(programOnly, root, imported, error), error);
    const auto program = ShaderAsset::Load(imported, &error);
    Check(program && Exists(root / program->hlsl.lightParameterFile),
          "Imported shader retained a reference to the old Content root");
    Check(!target.Change(ContentChange::Delete, root / program->hlsl.lightParameterFile, {}, {}, error),
          "The dependency scanner allowed deleting a referenced light layout");
    const auto importedFolder = root / *imported.lexically_relative(root).begin();
    const auto moved = root / "MovedLighting";
    Check(importedFolder.parent_path() == root && target.Change(ContentChange::Move, importedFolder, moved, {}, error), error);
    const auto relocated = ShaderAsset::Load(moved / imported.lexically_relative(importedFolder), &error);
    Check(relocated && Exists(root / relocated->hlsl.lightParameterFile),
          "Moving a shader bundle lost its Content-relative layout");
    std::cout << "Verified post process material domains, ordering, bindings, lighting and content dependencies.\n";
}

static void CheckSurfaceShaderDrops(const fs::path& content, const fs::path& output, RenderFixture& viewport)
{
    const std::string hair = "Characters/Laevatein/Shaders/Hair.hlsl";
    if (!Exists(content / hair)) { return; }
    const auto model = CreateTestMesh(content); // Two slots, POSITION only, no normals or UVs.
    RuntimeAssetDatabase database;
    World world("Surface shader portability", TestRenderResources());
    EditorSceneDocument document(world, database, content);
    const auto target = document.AddModel(model, {0, 0, 0});
    Check(target != NullSceneEntity, document.GetLastError());
    const auto* info = world.GetAssetManager().FindMeshAsset(model);
    Check(info && info->slots.size() == 2, "Missing fixture slots");
    const std::string slot = info->slots.front().name;
    EntityRegistry& registry = world.GetEntityRegistry();
    auto& sun = registry.Add<DirectionalLightComponent>(registry.CreateEntity("Key"));
    sun.direction = {0, 0, 1};
    sun.intensity = 0.35f;
    sun.castsShadow = false;
    Check(viewport.camera.FrameBounds({-.55f,-.55f,-.1f}, {.55f,.55f,.1f}, RenderFixture::Width, RenderFixture::Height),
        "Cannot frame material test");
    ViewportTools tools;
    tools.SetView(glm::lookAtRH(glm::vec3(0,0,1), glm::vec3(0), glm::vec3(0,1,0)),
        glm::orthoRH_ZO(-.5f, .5f, -.5f, .5f, .1f, 5.f), {0,0}, {160,160});
    std::string status;
    const ImVec2 point(120,120);
    std::vector<std::string> surfaces;
    for (const auto* folder : {"Characters/Laevatein", "Characters/LaevateinLayers", "Environments", "Shaders/Surfaces"})
    {
        for (const auto& file : fs::recursive_directory_iterator(content / folder))
        {
            if (file.path().extension() != ".hlsl") { continue; }
            Check(ReadShaderTarget(file.path()) == ShaderTarget::Surface, "Unexpected domain " + file.path().u8string());
            surfaces.push_back(file.path().lexically_relative(content).generic_u8string());
        }
    }
    std::sort(surfaces.begin(), surfaces.end());
    for (const auto& key : surfaces)
    {
        const bool assigned = tools.ApplyShaderDrop(document, world, point, key, status);
        Check(assigned, key + " did not drop on a position-only mesh: " + status);
        const auto& overrides = registry.GetMesh(target)->slotOverrides;
        Check(overrides.size() == 1 && overrides.at(slot).shaderAsset == key, "Drop edited another section: " + key);
        viewport.Capture(world, {});
        Check(viewport.LastFrameDrawCalls() >= 3, "Shader removed a draw: " + key);
    }

    Check(document.AssignSlotShader(hair, {target}, slot), document.GetLastError());
    const auto* layout = world.GetAssetManager().GetShaderLayout(hair);
    Check(layout && layout->Find("HairBaseColor") && layout->Find("HairNormalPairs") && layout->Find("PrimaryShift") &&
        layout->Find("SecondaryTint") && layout->Find("CoverageCutoff") && layout->Find("CoverageCutoff")->usedByEntry &&
        layout->Find("HairBaseColor")->usedByEntry && layout->Find("HairBaseColor")->fallback == TextureFallback::White &&
        layout->Find("HairNormalPairs")->fallback == TextureFallback::Gray &&
        layout->Find("PrimaryShift")->range && layout->Find("SecondaryTint")->color,
        "Missing shader defaults, range or color metadata");
    const auto initial = viewport.Capture(world, output / "material-original.png");
    const auto compiles = GetShaderCompilationCount();
    bool changed = false;
    std::vector<SceneEntity> selection{target};
    EditorSceneHistory history;
    Check(history.Reset(registry, selection, true), "Cannot initialize slot history");
    Check(document.SetShaderParameter(selection, slot, hair, "CharacterExposure",
        ShaderParameterValue{ShaderParameterType::Float, {.05f}}, changed) && changed, document.GetLastError());
    history.NotifyEdit();
    Check(history.Commit(registry, selection), "Cannot commit slot parameter edit");
    const auto edited = viewport.Capture(world, output / "material-edited.png");
    Check(edited != initial && GetShaderCompilationCount() == compiles, "Uniform edit failed or recompiled a shader");
    Check(history.Undo(world, selection) && viewport.Capture(world, {}) == initial &&
        history.Redo(world, selection) && viewport.Capture(world, {}) == edited, "Slot undo or redo changed the image");
    const auto saved = fs::u8path(model).parent_path() / "Material.map";
    Check(document.SaveAs(saved), document.GetLastError());
    RuntimeAssetDatabase fresh;
    World restored("Reopened material", TestRenderResources());
    EditorSceneDocument reopened(restored, fresh, content);
    Check(reopened.OpenWorld(saved) && viewport.Capture(restored, {}) == edited, "Reopened slot lost its parameters");
    Check(document.SetShaderParameter(selection, slot, hair, "CharacterExposure", std::nullopt, changed) && changed &&
        viewport.Capture(world, {}) == initial, "Reset did not restore the inherited value");
    std::cout << "Verified " << surfaces.size() << " Surface shader drops on a POSITION-only mesh and slot edit/undo/reopen.\n";
}

static void CheckTrianglePicking(const fs::path& content)
{
    SceneAsset asset;
    asset.vertices = {
        {{0,0,0},{0,0,1},{0,0}}, {{1,0,0},{0,0,1},{0,0}}, {{0,1,0},{0,0,1},{0,0}},
        {{0,1,0.2f},{0,0,1},{0,0}}, {{1,0,0.2f},{0,0,1},{0,0}}, {{1,1,0.2f},{0,0,1},{0,0}}
    };
    MeshSlot slot;
    slot.material.renderState.alphaMode = SurfaceBlendMode::Mask;
    slot.name = "Lower surface";
    asset.slots.push_back(slot);
    slot.name = "Upper surface";
    asset.slots.push_back(slot);
    asset.sections = {{0,3,0,"Lower"}, {3,3,1,"Upper"}};
    World world("Pick tests", TestRenderResources());
    Check(world.LoadModel("Picking.glb", asset), "Could not upload picking fixture");
    EntityRegistry& registry = world.GetEntityRegistry();
    const SceneEntity lower = registry.GetEntities().front();
    WorldRayHit hit;
    Check(world.RaycastMeshes({0.25f,0.25f,1},{0,0,-1},10,hit) && hit.entity == lower && hit.slotName == "Lower surface" &&
          world.RaycastMeshes({0.75f,0.75f,1},{0,0,-1},10,hit) && hit.entity == lower && hit.slotName == "Upper surface",
          "Different sections must select the same model and report the hit material slot");
    // Exercise picking two independent section instances as well.
    const SceneEntity upper = registry.DuplicateEntity(lower);
    registry.GetMesh(lower)->sectionIndex = 0;
    registry.GetMesh(upper)->sectionIndex = 1;
    Check(world.RaycastMeshes({0.25f,0.25f,1},{0,0,-1},10,hit) && hit.entity == lower,
          "Picking a triangle-free part of a nearer section's AABB hid the real section");
    Check(world.RaycastMeshes({0.75f,0.75f,1},{0,0,-1},10,hit) && hit.entity == upper &&
          std::abs(hit.distance-0.8f) < 1e-5f, "Incorrect nearest section or hit distance");
    CheckViewportShaderDrop(world, content, lower, upper);
    registry.TryGet<StaticMeshComponent>(upper)->meshTint.a = 0.0f;
    Check(!world.RaycastMeshes({0.75f,0.75f,1},{0,0,-1},10,hit), "A fully masked fragment intercepted selection");
    registry.TryGet<StaticMeshComponent>(upper)->meshTint.a = 1.0f;
    registry.TryGet<VisibilityComponent>(upper)->visible = false;
    Check(!world.RaycastMeshes({0.75f,0.75f,1},{0,0,-1},10,hit), "An invisible entity intercepted selection");
    const SceneEntity parent = registry.CreateEntity("Parent");
    registry.TryGet<TransformComponent>(parent)->position = {3,0,0};
    registry.SetParent(lower,parent);
    Check(world.RaycastMeshes({3.25f,0.25f,1},{0,0,-1},10,hit) && hit.entity == lower,
          "Picking ignored parent transform");
}

bool CheckEditorRecovery(const std::filesystem::path& parent);

static void CheckProjectCreation(const fs::path& workspace, const fs::path& shaderOutput)
{
    const fs::path templates = workspace / "StarterShaders";
    std::error_code ec;
    fs::copy(StarterShaders(shaderOutput), templates, fs::copy_options::recursive, ec);
    Check(!ec && fs::create_directory(templates / "Extras", ec), "Cannot copy starter shader templates");
    for (const auto* file : {"Glow.hlsl", "Rim.hlsl"})
    { std::ofstream(templates / "Extras" / file) << "float4 PSMain(VertexOutput input) : SV_Target { return 1; }"; }
    const fs::path name = fs::u8path(u8"初音 Project");
    const fs::path proposed = workspace / (name.wstring() + L".project");
    std::string error;
    fs::path preview;
    Check(GetNewProjectPath(workspace, name, preview, error) && preview == workspace / name / proposed.filename(),
          "New Project preview does not match the destination");
    for (const fs::path& invalid : {fs::path{}, fs::path("COM1"), fs::path(".."), fs::path("Invalid/Name")})
    { Check(!GetNewProjectPath(workspace, invalid, preview, error) && !error.empty(), "Invalid project name accepted"); }
    const std::optional<ProjectDescriptor> created = CreateBlankProject(proposed, templates, &error);
    Check(created && created->rootDirectory == workspace / name && created->name == name.u8string() &&
          created->descriptorPath == workspace / name / proposed.filename() && Exists(created->contentDirectory / "Shaders/Surfaces/Lit.hlsl") &&
          created->editorStartupMap.extension() == ".map" && ReadShaderTarget(created->contentDirectory / "Shaders/Surfaces/Lit.hlsl") == ShaderTarget::Surface,
          "New project must own its descriptor, starter shaders and content. " + error);
    const fs::path shaders = created->contentDirectory / "Shaders";
    Check(Exists(shaders / "Extras/Glow.hlsl") && Exists(shaders / "Extras/Rim.hlsl"),
          "The starter shader subdirectory was lost");
    for (const std::string name : {"Lit", "Toon", "Unlit"})
    {
        const auto asset = ShaderAsset::Load(shaders / "Surfaces" / (name + ".hlsl"), &error);
        Check(asset && asset->target == ShaderTarget::Surface &&
              !Exists(shaders / "Surfaces" / (name + ".shader")),
              "New project has an invalid starter shader " + name + ": " + error);
    }
    const auto dissolve = ShaderAsset::Load(shaders / "Surfaces/Dissolve.hlsl", &error);
    Check(dissolve && dissolve->layout.Find("Progress"), "Missing Dissolve shader: " + error);
    EntityRegistry registry;
    Check(!GetNewProjectPath(workspace, name, preview, error) && !error.empty(), "Existing project location was not flagged before Create");
    Check(LoadMap(created->editorStartupMap, registry) && registry.GetEntities().empty(), "Cannot reopen new project's empty startup scene");
    std::ofstream(created->rootDirectory / "user.txt") << "keep";
    Check(!CreateBlankProject(proposed, templates, &error) && !error.empty() && Exists(created->rootDirectory / "user.txt"),
          "Creating a duplicate project must preserve all existing user files");
    Check(!CreateBlankProject(workspace / "Retry.project", workspace / "Absent", &error) && !Exists(workspace / "Retry"),
          "Failed project creation published a partial directory");
    Check(CreateBlankProject(workspace / "Retry.project", templates, &error).has_value(), "Cannot retry failed project creation");
    std::vector<fs::path> choices;
    Check(ProjectDescriptor::ListProjects(created->rootDirectory, choices, &error) && choices.size() == 1 &&
          choices.front() == created->descriptorPath, "New project cannot be discovered by the Project Browser");
    std::cout << "Project creation, Unicode location, empty scene, duplicate protection, retry and discovery passed.\n";
}

static void CheckSourceReimport(const ProjectDescriptor& original, const ProjectDescriptor& project,
                                const fs::path& animation, const fs::path& importer)
{
    AnimationClip clip;
    std::string error;
    Check(IsValidAnimationAssetKey(animation.generic_u8string()), "Expected a Content-relative source clip key");
    const fs::path file = project.contentDirectory / animation;
    Check(clip.Load(file, &error) && clip.importSource.has_value(), "Expected a source-backed animation: " + error);
    for (const std::string& input : {clip.importSource->model, clip.importSource->motion})
    {
        const fs::path source = fs::u8path(input);
        if (source.is_absolute() || Exists(project.rootDirectory / source)) { continue; }
        std::error_code ec;
        fs::create_directories((project.rootDirectory / source).parent_path(), ec);
        Check(!ec && fs::copy_file(original.rootDirectory / source, project.rootDirectory / source, ec), "Cannot copy source " + input);
    }
    const std::size_t tracks = clip.tracks.size();
    clip.tracks.clear(); // Only the saved recipe can restore these keys.
    Check(tracks > 0 && clip.Save(file, &error), error);
    RuntimeAssetDatabase database;
    World world("Source reimport", TestRenderResources());
    EditorSceneDocument document(world, database, project.contentDirectory, importer, project.rootDirectory);
    Check(document.Reimport(file), "Source reimport failed: " + document.GetLastError());
    Check(clip.Load(file, &error) && clip.tracks.size() == tracks, "Reimport merely reloaded the authored .anim: " + error);
    const fs::path motion = fs::u8path(clip.importSource->motion);
    if (!motion.is_absolute())
    {
        const fs::path path = project.rootDirectory / motion;
        const fs::path hidden = path.wstring() + L".unavailable";
        const Json baked = ReadJson(file);
        std::error_code ec;
        fs::rename(path, hidden, ec);
        Check(!ec, "Cannot move the test copy of the VMD");
        Check(!document.Reimport(file) && document.GetLastError().find("VMD") != std::string::npos &&
              ReadJson(file) == baked, "Missing source replaced the working animation");
        fs::rename(hidden, path, ec);
        Check(!ec, "Cannot restore the test copy of the VMD");
    }
}

static void Run(const fs::path& descriptor, const std::string& primaryKey, std::string secondKey,
                const fs::path& requestedOutput, const fs::path& shaders, const fs::path& worldFile,
                const fs::path& sourceClip, const fs::path& importer)
{
    Check(!primaryKey.empty() && IsValidAssetKey(primaryKey) && IsValidAssetKey(secondKey) &&
          primaryKey != secondKey, "Supply distinct Content-relative model keys");
    const ProjectDescriptor original = LoadProject(descriptor);
    std::error_code ec;
    const fs::path requested = fs::absolute(requestedOutput, ec);
    Check(!ec, "Cannot resolve output path");
    const fs::path output = fs::weakly_canonical(requested, ec);
    Check(!ec, "Invalid test output path");
    const fs::path sourceRoot = original.rootDirectory;
    const fs::path relative = output.lexically_relative(sourceRoot);
    Check((output.root_name() != sourceRoot.root_name() || (!relative.empty() && *relative.begin() == "..")) && !Exists(output),
          "Use a new evidence directory outside the supplied project");
    Check(fs::create_directories(output, ec), "Cannot create evidence directory");
    CheckProjectCreation(output, shaders);
    const fs::path copy = output / "Original", moved = output / "Relocated";
    const fs::path contentRelative = original.contentDirectory.lexically_relative(original.rootDirectory);
    Check(!contentRelative.empty() && *contentRelative.begin() != "..", "The test requires a project-owned Content directory");
    fs::create_directories((copy / contentRelative).parent_path(), ec);
    Check(!ec && fs::copy_file(original.descriptorPath, copy / original.descriptorPath.filename(), ec), "Cannot copy project descriptor");
    fs::copy(original.contentDirectory, copy / contentRelative, fs::copy_options::recursive | fs::copy_options::skip_symlinks, ec);
    Check(!ec, "Cannot copy test project: " + ec.message());
    const ProjectDescriptor project = LoadProject(copy / original.descriptorPath.filename());
    const fs::path primary = project.contentDirectory / fs::u8path(primaryKey);
    if (secondKey.empty()) { secondKey = CreateTestMesh(project.contentDirectory); }
    const fs::path second = project.contentDirectory / fs::u8path(secondKey);
    Check(!fs::equivalent(primary, second, ec) && !ec, "Both model arguments selected the same file");
    fs::path saved = primary;
    saved.replace_extension(".map");
    const fs::path savedRelative = saved.lexically_relative(project.contentDirectory);

    CheckOfflineShaderDependencies(output / "ShaderSource", shaders);
    CheckAudioReferences(output / "AudioReferences");
    CheckMotionReferences(output / "MotionReferences");
    CheckStreamingLevelReferences(output / "StreamingReferences");
    Check(InitializeEngine(shaders, true, 2), "Cannot initialize renderer");
    struct Shutdown { ~Shutdown() { ShutdownEngine(); } } shutdown;
    if (!sourceClip.empty()) { CheckSourceReimport(original, project, sourceClip, fs::absolute(importer)); }
    Check(CheckEditorRecovery(output), "Autosave recovery failed for a named or untitled scene");
    CheckContentManagement(project, output/"ImportSource");
    CheckAnimationReferences(project);
    CheckCrossProjectAnimationImport(project, output / "AnimationSourceProject");
    CheckShaderSourceDependencies(project, output / "ShaderSource", shaders);
    CheckShaderDocuments(project);
    CheckModelReimport(project);
    CheckTrianglePicking(project.contentDirectory);
    RenderFixture viewport(*MikuEngine::GetInstance()->GetSubsystem<Renderer>());
    CheckStreamingDocument(output, viewport);
    CheckMeshThumbnails(*MikuEngine::GetInstance()->GetSubsystem<Renderer>(), second);
    CheckSkeletalEditing(project, output, viewport);
    CheckNamedMeshData(project.contentDirectory, output, viewport);
    CheckParticleInstances(project.contentDirectory, viewport);
    CheckTranslucentSceneColor(project.contentDirectory, viewport);
    CheckSurfaceFields(project.contentDirectory, viewport);
    CheckMaterialAssignments(project.contentDirectory, viewport);
    CheckDirectSurfaceBinding(project.contentDirectory, viewport);
    CheckOcclusionCapsules(project.contentDirectory, viewport);
    CheckSharedCoverage(project.contentDirectory, viewport);
    CheckSurfaceShaderDrops(project.contentDirectory, output, viewport);
    CheckPassAssets(project.contentDirectory, output, shaders);
    std::vector<uint8> editedPixels;
    size_t savedEntities = 0;
    {
        RuntimeAssetDatabase database;
        const SceneAsset* base = database.ImportAsset(primary);
        const SceneAsset* other = database.ImportAsset(second);
        Check(base && other, "Cannot import the test models");
        PrepareModelMap(saved, *base, primaryKey);
        const std::optional<ProjectDescriptor> modelOwner = ProjectDescriptor::FindOwner(primary);
        const std::optional<ProjectDescriptor> worldOwner = ProjectDescriptor::FindOwner(saved);
        Check(modelOwner && worldOwner && modelOwner->descriptorPath == project.descriptorPath &&
              worldOwner->descriptorPath == project.descriptorPath, "Standalone model and world paths did not resolve the same project");
        World world("Editing", TestRenderResources());
        EditorSceneDocument document(world, database, project.contentDirectory);
        Check(document.OpenModel(primary), document.GetLastError());
        Check(document.HasSavedFile() && document.GetPath() == saved && ReadJson(saved).value("version", 0) == 6,
              "Opening the primary model did not open the model map");
        const size_t originalCount = world.GetEntityRegistry().GetEntities().size();
        const float span = glm::length(base->boundsMax - base->boundsMin);
        const float otherSpan = glm::length(other->boundsMax - other->boundsMin);
        Check(span > 0 && otherSpan > 0, "Test models must have finite geometry of positive extent");
        const glm::vec3 center = (base->boundsMin + base->boundsMax) * 0.5f;
        Check(viewport.camera.FrameBounds(center - glm::vec3(span*1.35f, span*0.58f, span*0.15f),
                                    center + glm::vec3(span*1.35f, span*0.58f, span*0.15f), RenderFixture::Width, RenderFixture::Height), "Invalid camera bounds");
        const std::vector<uint8> baseline = viewport.Capture(world, output / "baseline.png");
        const SceneEntity first = document.AddModel(second);
        const MeshAssetInfo* registered = world.GetAssetManager().FindMeshAsset(secondKey);
        const SceneEntity duplicate = document.AddModel(fs::u8path(secondKey));
        EntityRegistry& registry = world.GetEntityRegistry();
        for (const SceneEntity entity : {first, duplicate})
        {
            const MeshComponent* mesh = registry.GetMesh(entity);
            Check(mesh && mesh->sectionIndex == MeshComponent::AllSections && mesh->asset == secondKey &&
                  (registry.TryGet<SkeletalMeshComponent>(entity) != nullptr) == other->skeleton.has_value(),
                  "AddModel lost the full-asset reference");
            TransformComponent& transform = *registry.TryGet<TransformComponent>(entity);
            const float scale = span / otherSpan * 0.8f;
            transform.scale = glm::vec3(scale);
            transform.position = center + glm::vec3((entity == first ? -0.8f : 0.8f) * span, 0, 0) -
                                 (other->boundsMin + other->boundsMax) * (scale * 0.5f);
        }
        const std::vector<const PrimitiveSceneProxy*>& proxies = world.SyncScene().GetPrimitives();
        Check(proxies.size() >= 2, "Two added instances must have two render proxies");
        const PrimitiveSceneProxy* a = proxies[proxies.size() - 2];
        const PrimitiveSceneProxy* b = proxies.back();
        const std::ptrdiff_t baseSections = std::count_if(other->sections.begin(), other->sections.end(),
            [&](const SceneMeshSection& section) { return !other->slots.at(section.slotIndex).outlineOnly; });
        Check(first != duplicate && registered && registered == world.GetAssetManager().FindMeshAsset(secondKey) && a != b &&
              !a->meshBatches.empty() && a->meshBatches.size() == static_cast<size_t>(baseSections) && a->meshBatches.size() == b->meshBatches.size() &&
              a->meshBatches.front().Vertices() == b->meshBatches.front().Vertices(), "Two instances did not reuse one full GPU asset");
        registry.TryGet<VisibilityComponent>(duplicate)->visible = false;
        const std::vector<uint8> oneInstance = viewport.Capture(world, {});
        registry.TryGet<VisibilityComponent>(duplicate)->visible = true;
        editedPixels = viewport.Capture(world, output / "edited.png");
        Check(oneInstance != baseline && editedPixels != oneInstance, "Each added model must contribute visible pixels");
        Check(document.Save(), document.GetLastError());
        savedEntities = registry.GetEntities().size();
        Check(savedEntities == originalCount + 2 && document.HasSavedFile(), "Save changed the entity count or document state");
        const Json json = ReadJson(saved);
        Check(json.contains("persistentLevel") && !json["persistentLevel"]["worldSettings"].contains("renderSettings") && json["persistentLevel"]["entities"].is_array(), "Saved scene has no entity list");
        Check(json.contains("version") && json["version"] == 6, "Editor did not write the map format");
        size_t primaryRefs = 0, secondRefs = 0;
        for (const Json& record : json["persistentLevel"]["entities"])
        {
            const Json& entity = record["components"];
            const Json::const_iterator component = entity.contains("skeletalMesh") ? entity.find("skeletalMesh") : entity.find("staticMesh");
            if (component == entity.end()) { continue; }
            const Json& mesh = *component;
            Check(mesh.contains("asset") && mesh.contains("sectionIndex"), "Saved mesh has no source or section");
            primaryRefs += mesh["asset"] == primaryKey;
            secondRefs += mesh["asset"] == secondKey && mesh["sectionIndex"] == "all";
        }
        Check(primaryRefs > 0 && secondRefs == 2, "Portable save lost the source mesh keys");
        Json broken = json;
        const char* componentKey = other->skeleton ? "skeletalMesh" : "staticMesh";
        Check(broken["persistentLevel"]["entities"].back()["components"].contains(componentKey), "Expected a mesh instance for the invalid-section test");
        broken["persistentLevel"]["entities"].back()["components"][componentKey]["sectionIndex"] = MeshComponent::AllSections - 1;
        const fs::path badFile = project.contentDirectory / "DocumentTestInvalid.map";
        Check(!Exists(badFile), "Malformed fixture would overwrite a supplied file");
        const std::string additional = CreateTestMesh(project.contentDirectory);
        broken["persistentLevel"]["entities"].front()["components"]["staticMesh"] = {{"asset", additional}, {"sectionIndex", "all"}};
        WriteJson(badFile, broken);
        const bool rejected = !document.OpenWorld(badFile) && !document.GetLastError().empty() && !world.GetAssetManager().FindMeshAsset(additional);
        Check(rejected && document.GetPath() == saved && document.HasSavedFile() && registry.IsValid(first) &&
              viewport.Capture(world, {}) == editedPixels, "Invalid OpenWorld changed the visible scene or active document");
        MeshComponent* invalid = registry.GetMesh(first);
        invalid->sectionIndex = MeshComponent::AllSections - 1;
        Check(!document.Save() && !document.GetLastError().empty() && ReadJson(saved) == json,
              "Invalid Save replaced the previously saved world");
        invalid->sectionIndex = MeshComponent::AllSections;
        Check(!document.OpenWorld(project.contentDirectory / "missing.map") && !document.GetLastError().empty() &&
              document.AddModel(project.contentDirectory / "missing.gltf") == NullSceneEntity &&
              registry.GetEntities().size() == savedEntities && viewport.Capture(world, {}) == editedPixels,
              "Missing files changed the visible scene");
        const fs::path backup = output / "autosave.map";
        Check(document.WriteRecoveryCopy(backup) && document.GetPath() == saved, "Autosave changed the document");
        const MeshAssetInfo* cached = world.GetAssetManager().FindMeshAsset(secondKey);
        Check(document.NewWorld() && !document.HasSavedFile() && document.GetPath().empty() &&
              registry.GetEntities().empty() && cached && world.GetAssetManager().FindMeshAsset(secondKey) == cached, "New scene failed to preserve the mesh cache");
        const fs::path freshPath = project.contentDirectory / "Fresh.map";
        Check(document.SaveAs("Fresh") && document.GetPath() == freshPath && ReadJson(freshPath)["persistentLevel"]["entities"].empty() &&
              ReadJson(saved) == json, "Save As modified the original scene");
        const SceneEntity placed = document.AddModel(second, {2.0f, 0.0f, 3.0f});
        Check(placed != NullSceneEntity && registry.TryGet<TransformComponent>(placed)->position == glm::vec3(2,0,3),
              "Dropped model lost the selected position");
        Check(!document.SaveAs("../Outside.map") && !document.SaveAs("wrong.gltf") && document.GetPath() == freshPath &&
              !Exists(project.rootDirectory / "Outside.map") && ReadJson(saved) == json, "Invalid Save As escaped content or changed the active path");
        Check(!document.RestoreRecoveryCopy(badFile, saved) && !document.RestoreRecoveryCopy(backup, "../Outside.map") &&
              document.GetPath() == freshPath && registry.IsValid(placed), "Failed recovery replaced the open document");
        Check(document.RestoreRecoveryCopy(backup, {}) && !document.HasSavedFile() && document.GetPath().empty() &&
              registry.GetEntities().size() == savedEntities, "Cannot recover into an unnamed scene");
        Check(document.RestoreRecoveryCopy(backup, saved) && document.GetPath() == saved && document.HasSavedFile() &&
              ReadJson(saved) == json, "Named recovery overwrote its original");
        Check(AssetFileExtensions::IsMeshAssetFile(primary) && AssetFileExtensions::IsMeshAssetFile("mesh.GLB") && !AssetFileExtensions::IsMeshAssetFile("mesh.fbx") && !AssetFileExtensions::IsMeshAssetFile(saved),
              "Unexpected browser mesh drag types");
    }
    const auto reopen = [&](const ProjectDescriptor& location, const fs::path& image) {
        RuntimeAssetDatabase database;
        World fresh("Reopened", TestRenderResources());
        EditorSceneDocument document(fresh, database, location.contentDirectory);
        Check(document.OpenWorld(savedRelative), document.GetLastError());
        Check(document.GetPath() == location.contentDirectory / savedRelative && document.HasSavedFile() && fresh.GetAssetManager().FindMeshAsset(primaryKey) &&
              fresh.GetAssetManager().FindMeshAsset(secondKey) && !fresh.GetAssetManager().FindMeshAsset("") && fresh.GetEntityRegistry().GetEntities().size() == savedEntities,
              "Standalone OpenWorld needed a preloaded model or lost an asset");
        Check(viewport.Capture(fresh, image) == editedPixels, "Reopened document produced different RGBA pixels");
    };
    reopen(project, output / "reopened.png");
    Check(project.rootDirectory.parent_path() == output && moved.parent_path() == output && !Exists(moved),
          "Relocation must stay inside the test directory");
    fs::rename(copy, moved, ec);
    Check(!ec, "Cannot relocate copied project: " + ec.message());
    const ProjectDescriptor relocated = LoadProject(moved / original.descriptorPath.filename());
    reopen(relocated, output / "relocated.png");
    if (!worldFile.empty()) { CheckMultiAssetWorld(relocated, worldFile, output, viewport); }
    CheckShaderPixels(shaders, output, viewport);
    MIKU_CORE_INFO("Document tests passed: map loading, mesh instances, save, recovery and relocation. "
                   "Compared {} RGBA bytes per capture in {}", editedPixels.size(), output.u8string());
}

int wmain(int argc, wchar_t** argv)
{
    Check(argc >= 5 && argc <= 9, "Usage: EditorSceneDocumentTests <project.project> <primary-model-key> "
                                 "[second-model-key] <new-output-dir> <shader-dir> [multi-asset-world-key] [source-clip-key MmdMotionImporter.exe]");
    Log::Init();
    const bool hasSecondModel = argc >= 6;
    const int outputArgument = hasSecondModel ? 4 : 3;
    const std::string second = hasSecondModel ? fs::path(argv[3]).generic_u8string() : std::string{};
    Run(argv[1], fs::path(argv[2]).generic_u8string(), second, argv[outputArgument], argv[outputArgument + 1],
        argc == 7 || argc == 9 ? fs::path(argv[6]) : fs::path{},
        argc >= 8 ? fs::path(argv[argc - 2]) : fs::path{}, argc >= 8 ? fs::path(argv[argc - 1]) : fs::path{});
    return 0;
}
