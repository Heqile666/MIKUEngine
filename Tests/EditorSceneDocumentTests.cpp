#include "Editor/Scene/EditorSceneDocument.h"
#include "Editor/Scene/EditorSceneHistory.h"
#include "Editor/Project/ProjectCreation.h"
#include "Editor/Content/AssetDragDrop.h"
#include "Editor/Content/AssetFileKind.h"
#include "Editor/Content/MeshThumbnailLoader.h"
#include "Editor/Animation/MmdMotionImport.h"
#include "Editor/Viewport/ViewportTools.h"
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include "Editor/Content/ProjectContent.h"
#include "Engine/AssetManagement/RuntimeAssetDatabase.h"
#include "Engine/AssetManagement/SkeletonAsset.h"
#include "Engine/Core/MikuEngine.h"
#include "Engine/Core/RenderSystem.h"
#include "Engine/Scene/World.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Engine/Scene/SceneWorldFile.h"
#include "Foundation/Log/Log.h"
#include "Framework/Viewport/EditorCamera.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/SceneView.h"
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

static void CheckMeshThumbnails(RenderSystem& system, const fs::path& model)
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
    RenderBackend& backend = *system.GetRenderBackend();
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
    const RenderBackendTextureHandle first = system.RenderMeshThumbnail(mesh, size);
    std::rotate(mesh.vertices.begin(), mesh.vertices.begin() + 3, mesh.vertices.end());
    const RenderBackendTextureHandle reversed = system.RenderMeshThumbnail(mesh, size);
    mesh.vertices.erase(mesh.vertices.begin(), mesh.vertices.begin() + 3);
    const RenderBackendTextureHandle backOnly = system.RenderMeshThumbnail(mesh, size);
    Check(!system.IsFrameOpen() && system.Tick(0.f), "Standalone thumbnails disturbed the host frame");
    const RenderBackendTextureHandle inFrame = system.RenderMeshThumbnail(mesh, size);
    Check(system.IsFrameOpen() && system.EndFrame(), "Thumbnail rendering prematurely ended the host frame");
    const RenderBackendTextureHandle afterFrame = system.RenderMeshThumbnail(mesh, size);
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

// Preserve the real legacy sidecar when available. Other supplied models get the same v1 section layout.
static void PrepareLegacyWorld(const fs::path& file, const SceneAsset& model)
{
    if (Exists(file) && ReadJson(file).value("version", 0) == 1) { return; }
    Json world = {{"version", 1}, {"activeCamera", nullptr}, {"entities", Json::array()}};
    for (size_t i = 0; i < model.sections.size(); ++i)
    {
        const SceneMeshSection& section = model.sections[i];
        world["entities"].push_back({{"name", "Legacy " + std::to_string(i)}, {"visible", !model.materials.at(section.material).outlineOnly},
            {"transform", {{"position",{0,0,0}}, {"rotationDegrees",{0,0,0}}, {"scale",{1,1,1}}}}, {"meshRenderer",{{"sectionIndex",i}}}});
    }
    WriteJson(file, world);
}

class RenderFixture
{
public:
    static constexpr uint32 Width = 768, Height = 448;
    explicit RenderFixture(RenderSystem& system) : system(system), renderer(system.CreateRenderer())
    {
        RenderBackendTextureDesc desc = RenderBackendTextureDesc::CreateTexture2D(Width, Height, 1, RenderBackendTextureFormat::R8G8B8A8Unorm);
        desc.initialState = RenderBackendResourceState::ShaderResource;
        texture = system.GetRenderGraphResourcePool()->AllocateTexture(desc, "EditorDocumentTest");
        Check(texture && renderer, "Cannot prepare document test viewport");
    }
    ~RenderFixture()
    {
        system.GetRenderBackend()->FlushRenderDevices();
        system.GetRenderGraphResourcePool()->ReleaseTexture(texture);
    }
    std::vector<uint8> Capture(World& world, const fs::path& file,
                               SceneViewEnvironment environment = SceneViewEnvironment::None, float orthographicHeight = 0.0f)
    {
        MikuEngine* engine = MikuEngine::GetInstance();
        Check(engine->Tick(1.0f / 60.0f), "Cannot begin viewport frame");
        SceneViewDescription desc{};
        desc.scene = &world.UpdateScene();
        desc.cameraPosition = camera.position;
        desc.cameraForwardVector = camera.forward;
        desc.verticalFOV = camera.verticalFOV;
        desc.nearClippingPlane = camera.nearClippingPlane;
        desc.farClippingPlane = camera.farClippingPlane;
        desc.aspectRatio = float(Width) / Height;
        desc.displayWidth = Width;
        desc.displayHeight = Height;
        desc.displayTexture = texture;
        desc.environment = environment;
        desc.orthographicHeight = orthographicHeight;
        const SceneView view(desc);
        Check(system.RenderSceneView(renderer.get(), &view), "Document viewport draw failed");
        void* data = nullptr;
        system.GetRenderBackend()->GetTextureReadbackData(texture->GetHandle(), &data, RenderBackendResourceState::ShaderResource);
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
    uint64 LastFrameDrawCalls() const { return system.GetLastFrameDrawCalls(); }
    void CheckProjectionRanges(World& world)
    {
        SceneViewDescription description;
        description.scene = &world.UpdateScene();
        description.displayWidth = Width;
        description.displayHeight = Height;
        description.displayTexture = texture;
        description.nearClippingPlane = 0.01f;
        description.farClippingPlane = 2000.0f;
        for (float height : {0.0f, 3.0f})
        {
            description.orthographicHeight = height;
            const SceneView view(description);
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
    RenderSystem& system;
    std::unique_ptr<SceneRenderer> renderer;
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
    const glm::vec4 oldTint = mesh.materialTint;
    mesh.materialTint = {1, 0.1f, 0.1f, 1};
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
    mesh.materialTint = oldTint;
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

static void CheckShaderParameterEditing(EditorSceneDocument& document, World& world, RenderFixture& viewport,
                                       SceneEntity left, SceneEntity right, const fs::path& content)
{
    const std::string shader = "Surfaces/Parameterized.hlsl";
    const auto writeSource = [&](bool glow) {
        std::ofstream hlsl(content / shader);
        hlsl << "Texture2D Mask;\nfloat Progress = 1.0; // @range(0, 1)\n";
        if (glow) { hlsl << "float GlowStrength = 0.5;\n"; }
        hlsl << "float4 PSMain(VertexOutput input) : SV_Target {\n"
             << "    float3 result = Mask.Sample(linearWrap, input.uv).rgb * Progress;\n";
        if (glow) { hlsl << "    result *= GlowStrength;\n"; }
        hlsl << "    return float4(result, 1);\n}\n";
        hlsl.close();
        Check(hlsl.good(), "Cannot write parameter shader fixture");
    };
    writeSource(false);
    bool changed = false;
    Check(document.AssignMaterialSlotShader({}, {right}, "Body"), document.GetLastError());
    Check(document.AssignShader(shader, {left, right}), document.GetLastError());
    const std::vector<uint8> initial = viewport.Capture(world, {});
    ShaderParameterValue mask{ShaderParameterType::Texture2D};
    mask.texture = "Surfaces/Sphere.png";
    Check(document.SetShaderParameter({left}, "Body", shader, "Mask", mask, changed) && changed, document.GetLastError());
    const std::vector<uint8> masked = viewport.Capture(world, {});
    const std::array<size_t,2> maskDiff = CountPixelChanges(initial, masked);
    Check(maskDiff[0] > 512 && !maskDiff[1], "Slot texture override leaked into another instance or was not bound");
    ShaderParameterValue white{ShaderParameterType::Texture2D};
    white.texture = ShaderDefaultWhiteTexture;
    Check(document.SetShaderParameter({left}, "Body", shader, "Mask", white, changed) && changed &&
          viewport.Capture(world, {}) == initial, "The explicit white texture did not use the built-in descriptor");
    Check(document.SetShaderParameter({left}, "Body", shader, "Mask", std::nullopt, changed) && changed &&
          viewport.Capture(world, {}) == initial, "Removing a texture override did not restore the shader default");
    Check(document.SetShaderParameter({left}, "Body", shader, "Mask", mask, changed), document.GetLastError());
    mask.texture = "../OtherProject.png";
    Check(!document.SetShaderParameter({left}, "Body", shader, "Mask", mask, changed) && !changed &&
          viewport.Capture(world, {}) == masked, "A failed texture assignment changed the slot");
    std::vector<SceneEntity> selected{right};
    EditorSceneHistory history;
    Check(history.Reset(world.GetEntityRegistry(), selected, true), "Cannot initialize parameter history");
    ShaderParameterValue progress;
    progress.numbers[0] = .32f;
    Check(document.SetShaderParameter({right}, {}, shader, "Progress", progress, changed) && changed, document.GetLastError());
    history.NotifyEdit();
    Check(history.Commit(world.GetEntityRegistry(), selected), "Cannot commit parameter edit");
    const std::vector<uint8> edited = viewport.Capture(world, {});
    const std::array<size_t,2> progressDiff = CountPixelChanges(masked, edited);
    Check(!progressDiff[0] && progressDiff[1] > 1024, "Mesh float override affected the wrong mesh");
    Check(history.Undo(world, selected) && viewport.Capture(world,{}) == masked &&
          history.Redo(world, selected) && viewport.Capture(world,{}) == edited, "Parameter undo / redo lost GPU state");
    Check(document.SaveAs("Surfaces/Parameters.scene"), document.GetLastError());
    RuntimeAssetDatabase freshAssets;
    World restored("Parameter overrides");
    EditorSceneDocument reopened(restored, freshAssets, content, {});
    Check(reopened.OpenWorld("Surfaces/Parameters.scene") && viewport.Capture(restored,{}) == edited,
          "Reopened parameter overrides changed the rendered pixels: " + reopened.GetLastError());

    Json migratedScene = ReadJson(content / "Surfaces/Parameters.scene");
    for (Json& entity : migratedScene["entities"])
    {
        if (entity.contains("meshRenderer")) { entity["meshRenderer"]["shaderAsset"] = "Surfaces/Parameterized.shader"; }
    }
    WriteJson(content / "Surfaces/OldReference.scene", migratedScene);
    {
        RuntimeAssetDatabase migratedAssets;
        World migratedWorld("Shader source migration");
        EditorSceneDocument migrated(migratedWorld, migratedAssets, content, {});
        Check(migrated.OpenWorld("Surfaces/OldReference.scene") && viewport.Capture(migratedWorld, {}) == edited,
              "An old descriptor reference failed to resolve its standalone HLSL replacement: " + migrated.GetLastError());
        writeSource(true);
        Check(migrated.Reimport(shader) && viewport.Capture(migratedWorld, {}) != edited,
              "Reimporting the standalone HLSL did not update a mesh loaded from an old reference: " + migrated.GetLastError());
        writeSource(false);
    }

    const std::string transientShader = "Surfaces/Transient.shader";
    const std::string modelTexture = "Surfaces/TransientModel.png";
    const std::string sceneTexture = "Surfaces/TransientOverride.png";
    WriteJson(content / transientShader, {{"version", 2}, {"program", "lit"}});
    std::error_code copyError;
    Check(fs::copy_file(content / "Surfaces/Sphere.png", content / modelTexture, copyError) &&
          fs::copy_file(content / "Surfaces/Sphere.png", content / sceneTexture, copyError), copyError.message());
    const fs::path model = fs::u8path(world.GetEntityRegistry().GetMesh(left)->asset);
    const std::string transientModel = (model.parent_path() / "Transient.gltf").generic_u8string();
    Json temporaryMesh = ReadJson(content / model);
    for (Json& material : temporaryMesh["materials"])
    {
        Json& extras = material["extras"];
        extras["mikuShader"] = "../Surfaces/Transient.shader";
        extras["mikuSurface"]["parameters"]["Mask"] = "../Surfaces/TransientModel.png";
    }
    WriteJson(content / transientModel, temporaryMesh);
    Json failedScene = ReadJson(content / "Surfaces/Parameters.scene");
    for (Json& entity : failedScene["entities"])
    {
        if (!entity.contains("meshRenderer")) { continue; }
        Json& mesh = entity["meshRenderer"];
        mesh["asset"] = transientModel;
        mesh["sectionIndex"] = 700;
        mesh["shaderParameters"]["Mask"] = sceneTexture;
        mesh["materialOverrides"]["Body"]["textures"]["baseColor"] = sceneTexture;
        break;
    }
    WriteJson(content / "Surfaces/BadParameters.scene", failedScene);
    Check(!reopened.OpenWorld("Surfaces/BadParameters.scene") &&
          !restored.FindMeshAsset(transientModel) && !restored.HasShaderAsset(transientShader) &&
          !restored.HasShaderTexture(modelTexture) && !restored.HasShaderTexture(sceneTexture) &&
          !restored.HasModelTexture(sceneTexture) &&
          restored.HasShaderTexture("Surfaces/Sphere.png") && viewport.Capture(restored, {}) == edited,
          "A failed open leaked newly registered resources or changed the original scene");

    std::ofstream(content / shader) << "float Progress;\nfloat4 PSMain(VertexOutput input) : SV_Target { return MissingSymbol(); }";
    Check(!document.Reimport(shader) && !document.GetLastError().empty() && viewport.Capture(world, {}) == edited,
          "A failed HLSL reimport changed the working program or its parameter layout");
    std::ofstream(content / "Surfaces/ForeignBinding.hlsli") << "Texture2D ForeignTexture;\n";
    std::ofstream(content / shader) << "#include \"ForeignBinding.hlsli\"\n"
        "float4 PSMain(VertexOutput input) : SV_Target { return ForeignTexture.Sample(linearWrap, input.uv); }\n";
    Check(!document.Reimport(shader) && document.GetLastError().find("unsupported resource") != std::string::npos &&
          document.GetLastError().find("ForeignTexture") != std::string::npos && viewport.Capture(world, {}) == edited,
          "A resource present only in compiled HLSL must produce a named reflection error and keep the previous program");
    writeSource(true);
    Check(document.Reimport(shader), document.GetLastError());
    const ShaderParameterLayout* layout = world.GetShaderParameterLayout(shader);
    const std::array<size_t,2> glowDiff = CountPixelChanges(edited, viewport.Capture(world,{}));
    Check(layout && layout->Find("GlowStrength") && glowDiff[0] > 512 && glowDiff[1] > 512,
          "Adding a shader parameter failed to update the inspector layout and GPU output");
}

static void CheckSlotTextureEditing(EditorSceneDocument& document, World& world, RenderFixture& viewport,
                                    SceneEntity left, SceneEntity right, const fs::path& content)
{
    const std::string image = "Surfaces/SlotBase.png";
    WriteColorStrip(content / image, {{{185,40,75,255}, {185,40,75,255}}});
    const std::vector<uint8> original = viewport.Capture(world, {});
    std::vector<SceneEntity> selection{left};
    EditorSceneHistory history;
    Check(history.Reset(world.GetEntityRegistry(), selection, true), "Cannot initialize texture history");
    bool changed = false;
    Check(document.SetMaterialSlotTexture(selection, "Body", MeshTextureChannel::BaseColor, image, changed) && changed,
          "Could not set slot base color: " + document.GetLastError());
    Check(document.SetMaterialSlotTexture(selection, "Body", MeshTextureChannel::BaseColor, image, changed) && !changed,
          "Reassigning the same slot texture produced a redundant edit");
    const std::vector<uint8> colored = viewport.Capture(world, {});
    const std::array<size_t, 2> diff = CountPixelChanges(original, colored);
    Check(diff[0] > 512 && diff[1] == 0, "Changing one slot's base color affected the wrong pixels");
    Check(!document.SetMaterialSlotTexture({left, NullSceneEntity}, "Body", MeshTextureChannel::BaseColor, std::nullopt, changed) &&
          !changed && viewport.Capture(world, {}) == colored, "Partial selection changed a valid mesh before failing");
    Check(!document.SetMaterialSlotTexture(selection, "Body", MeshTextureChannel::BaseColor, "Surfaces/Missing.png", changed) &&
          !changed && viewport.Capture(world, {}) == colored, "A missing replacement changed a working texture");
    Check(document.SetMaterialSlotTexture(selection, "Body", MeshTextureChannel::ToonRamp, "Surfaces/Flipped.png", changed) &&
          changed, document.GetLastError());
    Check(document.SetMaterialSlotTexture(selection, "Body", MeshTextureChannel::SphereMap, std::string{}, changed) &&
          changed, document.GetLastError());
    const std::vector<uint8> edited = viewport.Capture(world, {});
    history.NotifyEdit();
    Check(history.Commit(world.GetEntityRegistry(), selection) &&
          history.Undo(world, selection) && viewport.Capture(world, {}) == original &&
          history.Redo(world, selection) && viewport.Capture(world, {}) == edited,
          "Undo or redo lost a model texture binding");
    WriteColorStrip(content / image, {{{15,15,15,255}, {15,15,15,255}}});
    Check(document.ReimportTexture(content / image), document.GetLastError());
    const std::vector<uint8> reimported = viewport.Capture(world, {});
    const std::array<size_t, 2> reimportDiff = CountPixelChanges(edited, reimported);
    Check(reimportDiff[0] > 512 && reimportDiff[1] == 0, "Reloaded texture did not reach the assigned material slot");
    Check(document.SaveAs("Surfaces/SlotTextures.scene"), document.GetLastError());
    RuntimeAssetDatabase freshAssets;
    World restored("Restored texture overrides");
    EditorSceneDocument reopened(restored, freshAssets, content, {});
    Check(reopened.OpenWorld("Surfaces/SlotTextures.scene") && viewport.Capture(restored, {}) == reimported,
          "A saved slot texture changed after reopening: " + reopened.GetLastError());
    for (MeshTextureChannel channel : {MeshTextureChannel::BaseColor, MeshTextureChannel::ToonRamp, MeshTextureChannel::SphereMap})
    {
        Check(document.SetMaterialSlotTexture(selection, "Body", channel, std::nullopt, changed) && changed,
              document.GetLastError());
    }
    Check(world.GetEntityRegistry().GetMesh(left)->materialOverrides.empty() && viewport.Capture(world, {}) == original &&
          world.GetEntityRegistry().GetMesh(right)->materialOverrides.empty(),
          "Resetting the last channel did not restore the model and remove the empty override");
}

static void CheckShaderPixels(const fs::path& shaders, const fs::path& output, RenderFixture& viewport)
{
    const fs::path source = output / "ShaderProject", relocated = output / "RelocatedShaderProject";
    const fs::path content = source / "Content", surfaces = content / "Surfaces";
    const fs::path scene = "Surfaces/Overrides.scene";
    std::error_code ec;
    Check(!Exists(source) && !Exists(relocated) && fs::create_directories(surfaces, ec),
          "Cannot create shader test project");
    WriteJson(source / "PixelTests.project", {{"version", 1},
                                                  {"name", "Shader pixel tests"},
                                                  {"contentDirectory", "Content"},
                                                  {"startupScene", scene.generic_u8string()}});
    std::string startupError;
    Check(SaveSceneWorld(content / scene, EntityRegistry{}, {}, &startupError), startupError);
    const std::string model = CreateTestMesh(content);
    const fs::path lit = "Surfaces/Lit.shader", toon = "Surfaces/Toon.shader", unlit = "Surfaces/Unlit.shader";
    const fs::path ramp = "Surfaces/Ramp.shader", flipped = "Surfaces/Flipped.shader",
                   custom = "Surfaces/Custom.shader";
    WriteJson(content / lit, {{"version", 2}, {"program", "lit"}});
    WriteJson(content / toon, {{"version", 2}, {"program", "toon"}});
    WriteJson(content / unlit, {{"version", 2}, {"program", "unlit"}});
    const std::array<uint8, 4> top{245, 180, 85, 255}, bottom{24, 52, 200, 255}, reflection{105, 82, 126, 255};
    WriteColorStrip(surfaces / "Ramp.png", {top, bottom});
    WriteColorStrip(surfaces / "Flipped.png", {bottom, top});
    WriteColorStrip(surfaces / "Sphere.png", {reflection, reflection});
    const fs::path sphereAdd = "Surfaces/SphereAdd.shader", sphereMultiply = "Surfaces/SphereMultiply.shader";
    for (const fs::path& key : {sphereAdd, sphereMultiply})
    {
        WriteJson(content / key, {{"version", 1},
                                  {"program", "toon"},
                                  {"rampTexture", "Surfaces/Ramp.png"},
                                  {"sphereTexture", "Surfaces/Sphere.png"},
                                  {"sphereMode", key == sphereAdd ? "add" : "multiply"}});
    }
    WriteJson(content / ramp, {{"version", 1}, {"program", "toon"}, {"rampTexture", "Surfaces/Ramp.png"}});
    WriteJson(content / flipped, {{"version", 1}, {"program", "toon"}, {"rampTexture", "Surfaces/Flipped.png"}});
    Check(fs::copy_file(shaders / "UnlitPS.dxil", surfaces / "Custom.dxil", ec),
          "Missing compiled UnlitPS.dxil: " + ec.message());
    WriteJson(content / custom, {{"version", 2}, {"pixelShader", "Surfaces/Custom.dxil"}});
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
        World world("Shader pixel comparison");
        std::string legacyError;
        Check(world.RegisterShaderAsset(content, "Surfaces/Lit.mikushader", &legacyError), "A legacy shader reference could not resolve the migrated file: " + legacyError);
        EditorSceneDocument document(world, database, content, {});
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
        const std::vector<uint8> inherited = viewport.Capture(world, {});
        Check(viewport.LastFrameDrawCalls() == 4, "Expected two draw calls per two-section mesh instance");
        registry.TryGet<VisibilityComponent>(right)->visible = false;
        const std::array<size_t, 2> visibleRight = CountPixelChanges(inherited, viewport.Capture(world, {}));
        Check(viewport.LastFrameDrawCalls() == 2, "Hidden geometry or the previous frame contributed to draw calls");
        registry.TryGet<VisibilityComponent>(left)->visible = false;
        viewport.Capture(world, {});
        Check(viewport.LastFrameDrawCalls() == 0, "Clear, copy or readback counted as a draw");
        std::cout << "Draw calls per frame: 4 with both meshes, 2 with one mesh, 0 with both hidden.\n";
        registry.TryGet<VisibilityComponent>(left)->visible = true;
        registry.TryGet<VisibilityComponent>(right)->visible = true;
        Check(visibleRight[0] == 0 && visibleRight[1] > 1024, "The comparison instance did not render in the right half");
        const auto apply = [&](const fs::path& key)
        {
            bool changed = false;
            Check(document.AssignShader(key, {left}, &changed) && changed,
                  "Could not switch left shader: " + document.GetLastError());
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
            // Open a saved v1 preset assignment after only its preferred .shader sibling ships.
            const fs::path oldScene = surfaces / "legacy-preset.scene";
            StaticMeshComponent& leftMesh = *registry.TryGet<StaticMeshComponent>(left);
            leftMesh.shaderAsset = "Surfaces/SphereAdd.mikushader";
            Check(SaveSceneWorld(oldScene, registry, {}, &legacyError), legacyError);
            leftMesh.shaderAsset = sphereAdd.generic_u8string();
            RuntimeAssetDatabase coldAssets;
            World reopened("Migrated preset");
            EditorSceneDocument reopenedDocument(reopened, coldAssets, content, {});
            Check(reopenedDocument.OpenWorld(oldScene) && viewport.Capture(reopened, {}) == sphereAdded,
                  "Opening a .mikushader assignment lost the migrated preset's ramp or sphere map: " + reopenedDocument.GetLastError());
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
        const std::vector<uint8> customPixels = viewport.Capture(world, output / "shader-custom.png");
        Check(customPixels == frames[2], "The custom UnlitPS.dxil produced pixels different from built-in Unlit");
        for (const fs::path& invalid : std::array<fs::path, 3>{
                 surfaces / "Broken.shader", surfaces / "Escape.shader", source / "Outside.shader"})
        {
            bool changed = true;
            Check(!document.AssignShader(invalid, {left}, &changed) && !changed && !document.GetLastError().empty() &&
                      registry.TryGet<StaticMeshComponent>(left)->shaderAsset == custom.generic_u8string() &&
                      viewport.Capture(world, {}) == customPixels,
                  "Invalid shader changed the visible instance: " + invalid.u8string());
        }
        apply({});
        Check(viewport.Capture(world, output / "shader-cleared.png") == inherited,
              "Clearing the override did not restore the entire frame");
        apply(sphereAdd);
        Check(document.AssignShader(custom, {right}), document.GetLastError());
        const std::vector<uint8> secondCustom = viewport.Capture(world, {});
        const std::array<size_t, 2> assignedRight = CountPixelChanges(secondCustom, sphereAdded);
        Check(assignedRight[0] == 0 && assignedRight[1] > 1024,
              "Applying the custom shader to the second instance changed the first");

        Check(document.AssignShader(sphereMultiply, {right}), document.GetLastError());
        const std::vector<uint8> legacy = viewport.Capture(world, {});
        for (SceneEntity entity : {left, right})
        {
            Json asset = ReadJson(content / model);
            Json surface = {{"rampTexture", "../Surfaces/Ramp.png"}, {"sphereTexture", "../Surfaces/Sphere.png"},
                            {"sphereMode", entity == left ? "add" : "multiply"}};
            for (Json& slot : asset["materials"]) { slot["extras"]["mikuSurface"] = surface; }
            asset["materials"][0]["name"] = "Body";
            const fs::path path = fs::path(model).parent_path() / (entity == left ? "Add.gltf" : "Multiply.gltf");
            WriteJson(content / path, asset);
            Check(document.AssignModel(path, {entity}), document.GetLastError());
        }
        Check(document.AssignShader(toon, {left, right}) && viewport.Capture(world, {}) == legacy,
              "One shared shader did not reproduce the two model-owned texture bindings");
        CheckSlotTextureEditing(document, world, viewport, left, right, content);
        Check(document.AssignMaterialSlotShader(custom, {right}, "Body"), document.GetLastError());
        saved = viewport.Capture(world, output / "shader-saved.png");
        const std::array<size_t, 2> slotChange = CountPixelChanges(legacy, saved);
        Check(slotChange[0] == 0 && slotChange[1] > 512, "A named slot override changed the wrong instance");
        Check(document.SaveAs(scene), document.GetLastError());
        CheckShaderParameterEditing(document, world, viewport, left, right, content);
    }
    fs::rename(source, relocated, ec);
    Check(!ec, "Could not relocate the shader project: " + ec.message());
    const ProjectDescriptor project = LoadProject(relocated / "PixelTests.project");
    RuntimeAssetDatabase database;
    World fresh("Relocated shader project");
    EditorSceneDocument reopened(fresh, database, project.contentDirectory, {});
    Check(reopened.OpenWorld(project.startupScene), reopened.GetLastError());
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
    const MeshAssetInfo* target = world.FindMeshAsset(rig.asset);
    Check(target != nullptr, "Target mesh disappeared");
    if (!target->skeletonAsset.empty())
    {
        AnimationClip saved;
        Check(saved.Load(clipFile, &error) && saved.skeletonAsset == target->skeletonAsset,
              "Saving a bound legacy clip did not record its skeleton");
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
    world.GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity)->animationLoop = false;
    world.AdvanceAnimations(2.f);
    Check(world.GetAnimationTime(entity) == 1.f && !world.IsAnimationPlaying(entity), "Non-looping playback did not stop at the last key");
    world.GetEntityRegistry().DestroyEntity(copy);
    world.SetAnimationTime(entity, .5f);
    Check(document.SaveAs("RoundtripAnimation.scene"), document.GetLastError());
    World reopenedWorld("Reopened animation");
    EditorSceneDocument reopened(reopenedWorld, database, document.GetContentRoot(), {});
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
    const fs::path meshPath = targetKey.empty() ? reopened.GetPrimaryMesh() : document.GetContentRoot() / fs::u8path(targetKey);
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
    if (!EditorSceneDocument::IsWorldFile(project.startupScene)) { return; }
    RuntimeAssetDatabase assets;
    World world("Skeletal editing");
    EditorSceneDocument document(world, assets, project.contentDirectory, {});
    Check(document.OpenWorld(project.startupScene), document.GetLastError());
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
    const MeshAssetInfo* info = world.FindMeshAsset(assetKey);
    Check(info && !info->materialSlots.empty() && info->boneNames.size() == source->skeleton->bones.size(),
          "Mesh metadata differs from the source skeleton");
    Check(info->slotTextures.size() == info->materialSlots.size() && info->sectionMaterialSlots.size() == source->sections.size(),
          "Imported texture metadata did not cover all material slots");
    for (std::size_t i = 0; i < source->sections.size(); ++i)
    {
        const SceneMaterial& material = source->materials[source->sections[i].material];
        const MeshSlotTextures& textures = info->slotTextures.at(info->sectionMaterialSlots[i]);
        Check(textures.baseColor == material.baseColor && textures.embeddedBaseColor == material.embeddedBaseColor &&
              textures.ramp == material.rampTexture && textures.sphere == material.sphereTexture && textures.sphereMode == material.sphereMode,
              "The inspector would show another material's textures for " + material.name);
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
    registry.TryGet<SkeletalMeshComponent>(entity)->boneRotations[bone] = {0.f, 0.f, 24.f};
    history.NotifyEdit();
    Check(history.Commit(registry, selected), "Cannot record pose edit");
    const std::vector<uint8> posed = viewport.Capture(world, output / "skeletal-posed.png");
    Check(posed != bind && history.Undo(world, selected) && viewport.Capture(world, {}) == bind &&
          history.Redo(world, selected) && viewport.Capture(world, {}) == posed, "Pose, undo or redo changed incorrect pixels");
    Check(document.SaveAs("RoundtripPose.scene"), document.GetLastError());
    World reopenedWorld("Reopened pose");
    EditorSceneDocument reopened(reopenedWorld, assets, project.contentDirectory, {});
    Check(reopened.OpenWorld(document.GetPath()) && viewport.Capture(reopenedWorld, {}) == posed, "Saved pose changed on reopen");
    const SceneEntity another = document.AddModel(fs::u8path(assetKey), {4,0,0});
    Check(another != NullSceneEntity && registry.TryGet<SkeletalMeshComponent>(another) &&
          registry.TryGet<SkeletalMeshComponent>(another)->boneRotations.empty(), "A new copy inherited another instance's pose");
    Check(!document.AssignMaterialSlotShader({}, {entity}, "__absent_material_slot__"), "Unknown slot was accepted");
    CheckSkeletalMotion(document, world, assets, entity, bone, output, viewport);
    std::cout << "Verified one skinned instance with " << info->boneNames.size() << " bones, "
              << info->materialSlots.size() << " material slots, pose undo/redo and exact rendered save/reopen.\n";
}

static void CheckMultiAssetWorld(const ProjectDescriptor& project, const fs::path& file, const fs::path& output, RenderFixture& viewport)
{
    std::vector<uint8> before;
    size_t entityCount = 0;
    std::vector<std::string> originalKeys;
    {
        World world("Multi-asset world");
        RuntimeAssetDatabase database;
        EditorSceneDocument document(world, database, project.contentDirectory, {});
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
            Check(!mesh->asset.empty() && world.GetMeshBounds(*mesh, localMin, localMax), "World has a missing visible mesh");
            groups[mesh->asset].push_back(entity);
            const glm::mat4 transform = registry.TryGet<TransformComponent>(entity)->LocalToWorld();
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
        Check(viewport.camera.FrameBounds(minimum, maximum, RenderFixture::Width, RenderFixture::Height), "Invalid world bounds");
        before = viewport.Capture(world, output / "world.png");
        for (const std::pair<const std::string, std::vector<SceneEntity>>& group : groups)
        {
            originalKeys.push_back(group.first);
            for (SceneEntity entity : group.second) { registry.TryGet<VisibilityComponent>(entity)->visible = false; }
            Check(viewport.Capture(world, {}) != before, "World asset contributed no visible pixels: " + group.first);
            for (SceneEntity entity : group.second) { registry.TryGet<VisibilityComponent>(entity)->visible = true; }
        }
        Check(document.Save(), document.GetLastError());
    }
    World reopened("Saved world");
    RuntimeAssetDatabase database;
    EditorSceneDocument document(reopened, database, project.contentDirectory, {});
    Check(document.OpenWorld(file), document.GetLastError());
    Check(reopened.GetEntityRegistry().GetEntities().size() == entityCount, "Saved world changed the entity count");
    for (const std::string& key : originalKeys) { Check(reopened.FindMeshAsset(key), "Saved world lost a model"); }
    Check(viewport.Capture(reopened, output / "world-reopened.png") == before, "Multi-asset world changed after save and reopen");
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
    Check(content.Dependencies(moved, dependencies, error) && dependencies.size() == 3 &&
          std::find(dependencies.begin(), dependencies.end(), imported.parent_path() / "Reflection bright.png") != dependencies.end(),
          "Moving the GLB changed its shader or slot dependencies");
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
    const fs::path descriptor = external / "Ink.shader";
    WriteJson(descriptor, {{"version", 3}, {"source", "Ink.hlsl"}, {"entry", "Shade"}, {"parameters", Json::array()}});
    std::ofstream(external / "Ink.hlsl") << "#define COMMON \"Shared/Common.hlsli\"\n#include COMMON\n"
        "float4 Shade(VertexOutput input) : SV_Target { return InkColor(input.uv); }\n";
    std::ofstream(external / "Shared" / "Common.hlsli") << "#include \"nested/Color.hlsli\"\n";
    std::ofstream(external / "Shared" / "nested" / "Color.hlsli")
        << "float4 InkColor(float2 uv) { return float4(uv, 0, 1); }\n";
    const ProjectContent source(external, shaders);
    std::vector<fs::path> dependencies;
    std::string error;
    Check(source.Dependencies(descriptor, dependencies, error) && dependencies.size() == 3,
          "Could not inspect shader includes before starting the renderer: " + error);
    const ProjectContent missingCompiler(external, external / "MissingShaderDirectory");
    Check(!missingCompiler.Dependencies(descriptor, dependencies, error) && !error.empty(),
          "Dependency scan ignored the configured shader directory");
}

static void CheckShaderSourceDependencies(const ProjectDescriptor& project, const fs::path& external, const fs::path& shaders)
{
    const fs::path descriptor = external / "Ink.shader";
    ProjectContent content(project.contentDirectory, shaders);
    std::string error;
    const fs::path destination = project.contentDirectory / "ShaderImport";
    fs::path imported;
    Check(content.Create(destination, true, error) && content.Import(descriptor, destination, imported, error), error);
    const fs::path leaf = imported.parent_path() / "Shared" / "nested" / "Color.hlsli";
    std::vector<fs::path> references;
    Check(content.Dependencies(imported, references, error) && references.size() == 3 &&
          std::find(references.begin(), references.end(), leaf) != references.end() && Exists(leaf),
          "Imported shader lost its nested include: " + error);
    Check(content.Referencers(leaf, references, error) && references == std::vector<fs::path>{imported} &&
          !content.Change(ContentChange::Delete, leaf, {}, {}, error), "A referenced HLSL include could be deleted");
    Check(GetAssetFileKind(imported.parent_path() / "Ink.hlsl") != AssetFileKind::Shader,
          "A legacy shader's helper source with a custom entry appeared as a standalone asset");
    World world("Imported shader");
    Check(world.RegisterShaderAsset(project.contentDirectory, imported.lexically_relative(project.contentDirectory).generic_u8string(), &error), error);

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

    const fs::path placement = destination / "Placed.scene";
    EntityRegistry saved;
    const SceneEntity mesh = saved.CreateEntity("Single-file shader");
    const std::string sourceKey = imported.lexically_relative(project.contentDirectory).generic_u8string();
    saved.Add<StaticMeshComponent>(mesh).materialOverrides["Body"].shaderAsset = sourceKey;
    Check(SaveSceneWorld(placement, saved, {}, &error) && content.Referencers(imported, references, error) &&
          references == std::vector<fs::path>{placement}, "Saved scene did not reference its HLSL shader: " + error);
    const fs::path renamed = imported.parent_path() / "Renamed.hlsl";
    Check(content.Change(ContentChange::Move, imported, renamed, {}, error), error);
    const std::string movedKey = renamed.lexically_relative(project.contentDirectory).generic_u8string();
    EntityRegistry loaded;
    Check(LoadSceneWorld(placement, loaded, MeshComponent::AllSections, &error) && loaded.GetEntities().size() == 1,
          "Renaming the HLSL shader invalidated the referring scene: " + error);
    const MeshComponent* movedMesh = loaded.GetMesh(loaded.GetEntities().front());
    Check(movedMesh && movedMesh->materialOverrides.count("Body") &&
          movedMesh->materialOverrides.at("Body").shaderAsset == movedKey &&
          world.RegisterShaderAsset(project.contentDirectory, movedKey, &error),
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
                                              {"startupScene", meshKey.generic_u8string()}});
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

static void CheckContentManagement(const ProjectDescriptor& project, const fs::path& external)
{
    std::error_code ec;
    fs::create_directory(external, ec);
    Check(!ec, "Cannot create the external import fixture");
    const fs::path source = external / fs::u8path(CreateTestMesh(external));
    const fs::path sourceShader = source.parent_path() / "Material Toon.shader";
    WriteColorStrip(source.parent_path() / "Ramp.png", {{{255,255,255,255}, {64,64,64,255}}});
    WriteJson(sourceShader, {{"version", 2}, {"program", "toon"}});
    WriteColorStrip(source.parent_path() / "Reflection bright.png", {{{160,130,100,255}, {65,45,25,255}}});
    Json authored = ReadJson(source);
    authored["materials"][0]["name"] = "Body";
    authored["materials"][0]["extras"]["mikuShader"] = "Material%20Toon.shader";
    authored["materials"][0]["extras"]["mikuSurface"] = {{"rampTexture", "Ramp.png"},
        {"sphereTexture", "Reflection%20bright.png"}, {"sphereMode", "add"}};
    WriteJson(source, authored);
    ProjectContent content(project.contentDirectory);
    const fs::path destination = project.contentDirectory / "AssetOperations";
    std::string error;
    fs::path imported, unused;
    Check(content.Create(destination, true, error) && content.Import(source, destination, imported, error), error);
    CheckBinarySlotReferences(content, authored, source, destination);
    Json escaped = authored;
    escaped["materials"][0]["extras"]["mikuSurface"]["rampTexture"] = "%2e%2e/Outside.png";
    const fs::path escapedModel = source.parent_path() / "Escape.gltf";
    WriteJson(escapedModel, escaped);
    WriteColorStrip(external / "Outside.png", {{{255,255,255,255}, {0,0,0,255}}});
    Check(!content.Import(escapedModel, destination, unused, error) && !Exists(destination / "Escape"),
          "Import followed a loose model's escaped slot texture");
    Check(Exists(imported.parent_path()/"quad.bin") && SceneAsset::Load(imported).has_value(), "Imported glTF lost its external buffer");
    Check(!content.Import(source, destination, unused, error), "Conflicting import replaced an asset");
    const fs::path buffer = imported.parent_path()/"quad.bin";
    std::vector<fs::path> references;
    const fs::path importedShader = imported.parent_path() / sourceShader.filename();
    const fs::path slotRamp = imported.parent_path() / "Ramp.png";
    const fs::path slotReflection = imported.parent_path() / "Reflection bright.png";
    Check(content.Dependencies(imported, references, error) && references == std::vector<fs::path>{buffer, importedShader, slotRamp, slotReflection} &&
          Exists(slotRamp) && Exists(slotReflection), "Model import lost its slot textures");
    Check(content.Dependencies(importedShader, references, error) && references.empty(), "A generic shader acquired model texture dependencies");
    Check(content.Referencers(slotRamp, references, error) && references == std::vector<fs::path>{imported},
          "The slot's ramp does not point back to the owning model");
    Check(!content.Change(ContentChange::Delete, slotReflection, {}, {}, error), "Deleted a used slot reflection");
    Check(content.Change(ContentChange::Move, slotReflection, imported.parent_path() / "New #1.png", {}, error) &&
          ReadJson(imported)["materials"][0]["extras"]["mikuSurface"]["sphereTexture"] == "New%20%231.png",
          "Renaming a slot texture did not rewrite its encoded glTF URI");
    Check(!content.Change(ContentChange::Delete, importedShader, {}, {}, error), "Deleted a shader declared by glTF material extras");
    Check(content.Referencers(buffer, references, error) && std::find(references.begin(), references.end(), imported) != references.end(),
          "Asset reverse references omitted the model");
    Check(!content.Change(ContentChange::Delete, buffer, {}, {}, error) && Exists(buffer), "Deleted a referenced buffer");
    const fs::path bundle = imported.parent_path(), renamed = destination/"Renamed";
    const fs::path externalScene = destination / "Placement.scene";
    const fs::path internalScene = bundle / "Inside.scene";
    EntityRegistry fixture;
    const SceneEntity instance = fixture.CreateEntity("Preserved placement");
    StaticMeshComponent& model = fixture.Add<StaticMeshComponent>(instance);
    model.asset = imported.lexically_relative(project.contentDirectory).generic_u8string();
    const fs::path instanceShader = bundle / "Instance.shader";
    Check(content.Create(instanceShader, false, error), error);
    model.materialOverrides["Body"].shaderAsset = instanceShader.lexically_relative(project.contentDirectory).generic_u8string();
    const fs::path slotTexture = bundle / "Unique slot color.png";
    WriteColorStrip(slotTexture, {{{140,180,200,255}, {140,180,200,255}}});
    model.materialOverrides["Body"].textures[MeshTextureChannel::BaseColor] =
        slotTexture.lexically_relative(project.contentDirectory).generic_u8string();
    model.materialOverrides["Body"].textures[MeshTextureChannel::ToonRamp] = "";
    Check(SaveSceneWorld(externalScene, fixture, {}, &error), error);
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
        World world("Reopen moved model");
        EditorSceneDocument document(world, database, project.contentDirectory, {});
        for (const fs::path& scene : {externalScene, renamed / internalScene.filename()})
        {
            Check(ReadJson(scene)["userData"] == "keep this extension", "Move dropped unknown scene metadata");
            Check(ReadJson(scene)["entities"][0]["meshRenderer"]["materialOverrides"]["Body"]["shaderAsset"] ==
                  (renamed / instanceShader.filename()).lexically_relative(project.contentDirectory).generic_u8string(),
                  "Move lost a per-slot shader override");
            const Json textures = ReadJson(scene)["entities"][0]["meshRenderer"]["materialOverrides"]["Body"]["textures"];
            Check(textures.at("baseColor") == (renamed / slotTexture.filename()).lexically_relative(project.contentDirectory).generic_u8string() &&
                  textures.at("toonRamp") == "", "Move lost a per-slot model texture override");
            Check(document.OpenWorld(scene) && world.FindMeshAsset(newKey) && world.UpdateScene().GetPrimitives().size() == 1,
                  "A saved scene could not reopen its moved and renamed model");
        }
    }
    const fs::path duplicate = destination/"Duplicate";
    Check(content.Change(ContentChange::Copy, renamed, duplicate, {}, error) && Exists(duplicate/renamedFile.filename()), error);
    Check(ReadJson(duplicate / internalScene.filename())["entities"][0]["meshRenderer"]["asset"] ==
          (duplicate / renamedFile.filename()).lexically_relative(project.contentDirectory).generic_u8string(),
          "Copied scene still points into the original model package");
    Check(ReadJson(duplicate / internalScene.filename())["entities"][0]["meshRenderer"]["materialOverrides"]["Body"]["textures"]["baseColor"] ==
          (duplicate / slotTexture.filename()).lexically_relative(project.contentDirectory).generic_u8string(),
          "Copied scene still points at the original slot texture");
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
    const fs::path scene = root / "ShaderPlacement.scene";
    const fs::path shader = folder / "Surface.shader";
    const fs::path custom = folder / "Custom.shader";
    const fs::path ramp = folder / "Ramp.png";
    const fs::path sphere = folder / "Highlight.png";
    const fs::path program = folder / "Example.dxil";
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
    Check(content.Create(shader, false, error) && ReadJson(shader) == Json{{"version", 2}, {"program", "lit"}}, "New shader lacks a reusable Lit template");
    WriteJson(shader, {{"version", 1}, {"program", "toon"}, {"rampTexture", "ShaderReferences/Ramp.png"},
                       {"sphereTexture", "ShaderReferences/Highlight.png"}, {"sphereMode", "add"}});
    WriteJson(custom, {{"version", 1}, {"pixelShader", "ShaderReferences/Example.dxil"}});
    EntityRegistry registry;
    const SceneEntity selected = registry.CreateEntity("Overridden");
    StaticMeshComponent& mesh = registry.Add<StaticMeshComponent>(selected);
    const SceneEntity inherited = registry.CreateEntity("Inherited");
    registry.Add<StaticMeshComponent>(inherited);
    mesh.shaderAsset = shaderKey;
    Check(SaveSceneWorld(scene, registry, {}, &error), error);
    const Json saved = ReadJson(scene);
    Check(saved["entities"][0]["meshRenderer"]["shaderAsset"] == shaderKey &&
          !saved["entities"][1]["meshRenderer"].contains("shaderAsset"), "Scene did not preserve shader inheritance");
    EntityRegistry loaded;
    Check(LoadSceneWorld(scene, loaded) && loaded.TryGet<StaticMeshComponent>(loaded.GetEntities()[0])->shaderAsset == shaderKey &&
          loaded.TryGet<StaticMeshComponent>(loaded.GetEntities()[1])->shaderAsset.empty(), "Shader override did not round-trip");
    for (const char* invalid : {"../Bad.shader", "Shaders/Helper.hlsli", "../Outside.hlsl", "D:/Bad.shader"})
    {
        mesh.shaderAsset = invalid;
        Check(!SaveSceneWorld(scene, registry, {}, &error) && ReadJson(scene) == saved, "Invalid shader key replaced a saved scene");
        Json malformed = saved;
        malformed["entities"][0]["meshRenderer"]["shaderAsset"] = invalid;
        WriteJson(scene, malformed);
        Check(!LoadSceneWorld(scene, loaded) && loaded.TryGet<StaticMeshComponent>(loaded.GetEntities()[0])->shaderAsset == shaderKey,
              "Invalid shader input changed the live scene");
        WriteJson(scene, saved);
    }
    std::vector<fs::path> refs;
    const fs::path importFolder = root / "ImportedShaders";
    fs::path imported;
    Check(content.Create(importFolder, true, error) && content.Import(shader, importFolder, imported, error), error);
    Check(content.Dependencies(imported, refs, error) && refs ==
          std::vector<fs::path>{imported.parent_path() / ramp.filename(), imported.parent_path() / sphere.filename()} &&
          Exists(refs.front()) && Exists(refs.back()), "Imported shader textures point outside their new package");
    Check(content.Change(ContentChange::Delete, importFolder, {}, {}, error), error);
    Check(content.Dependencies(shader, refs, error) && refs == std::vector<fs::path>{ramp, sphere}, "Shader textures are missing from dependencies");
    Check(content.Referencers(sphere, refs, error) && refs == std::vector<fs::path>{shader}, "Sphere map has no referring shader");
    Check(content.Referencers(program, refs, error) && refs == std::vector<fs::path>{custom}, "Bytecode has no referring shader");
    Check(content.Referencers(shader, refs, error) && refs == std::vector<fs::path>{scene}, "Missing scene shader reference");
    Check(!content.Change(ContentChange::Delete, shader, {}, {}, error) &&
          !content.Change(ContentChange::Delete, sphere, {}, {}, error) &&
          !content.Change(ContentChange::Move, ramp, folder / "Detached.png", {}, error), "Asset operation broke a shader reference");
    const fs::path moved = root / "MovedShaderReferences";
    Check(content.Change(ContentChange::Move, folder, moved, {}, error), error);
    const fs::path movedShader = moved / shader.filename();
    Check(ReadJson(movedShader)["rampTexture"] == "MovedShaderReferences/Ramp.png" &&
          ReadJson(movedShader)["sphereTexture"] == "MovedShaderReferences/Highlight.png" &&
          ReadJson(moved / custom.filename())["pixelShader"] == "MovedShaderReferences/Example.dxil", "Shader package lost dependencies");
    Check(LoadSceneWorld(scene, loaded) && loaded.TryGet<StaticMeshComponent>(loaded.GetEntities()[0])->shaderAsset ==
          movedShader.lexically_relative(root).generic_u8string(), "Moving a shader did not update the saved scene");
    Check(content.Change(ContentChange::Delete, scene, {}, {}, error) && content.Change(ContentChange::Delete, moved, {}, {}, error), error);
}

static void CheckModelReimport(const ProjectDescriptor& project)
{
    RuntimeAssetDatabase database;
    World world("Reimport");
    EditorSceneDocument document(world, database, project.contentDirectory, {});
    const fs::path model = project.contentDirectory / fs::u8path(CreateTestMesh(project.contentDirectory));
    const std::string key = model.lexically_relative(project.contentDirectory).generic_u8string();
    const SceneEntity instance = document.AddModel(model);
    Check(instance != NullSceneEntity, document.GetLastError());
    EntityRegistry& registry = world.GetEntityRegistry();
    const SceneEntity sibling = registry.CreateEntity("Second target");
    StaticMeshComponent& mesh = *registry.TryGet<StaticMeshComponent>(instance);
    mesh.sectionIndex = 1;
    mesh.materialTint = {0.8f, 0.9f, 1.0f, 1.0f};
    Check(!document.AssignModel(model, {instance, NullSceneEntity}) && mesh.sectionIndex == 1,
          "Assigning to one expired target partially changed the selection");
    Check(!document.AssignModel("Missing.gltf", {sibling}) && !registry.TryGet<StaticMeshComponent>(sibling),
          "Failed assignment added an empty mesh");
    Check(document.AssignModel(model, {instance, sibling}) && mesh.sectionIndex == StaticMeshComponent::AllSections &&
          mesh.materialTint.r == 0.8f && registry.TryGet<StaticMeshComponent>(sibling)->asset == key, "Multi-assignment lost material or binding");
    mesh.sectionIndex = 1;
    Json working = ReadJson(model);
    Json broken = working;
    broken["meshes"][0]["primitives"].erase(1);
    WriteJson(model, broken);
    Check(!document.Reimport(model) && world.FindMeshAsset(key)->sectionNames.size() == 2 &&
          registry.IsValid(instance), "Failed reimport invalidated a live section");
    working["materials"][1]["pbrMetallicRoughness"]["baseColorFactor"] = {0.1,0.2,0.3,1.0};
    WriteJson(model, working);
    Check(document.Reimport(model), document.GetLastError());
    const PrimitiveSceneProxy* proxy = world.UpdateScene().GetPrimitives().front();
    Check(proxy->meshBatches.size() == 1 && proxy->meshBatches.front().baseColorFactor == glm::vec4(0.1f,0.2f,0.3f,1.0f),
          "Reimport did not publish the updated material on the existing instance");
}

static void CheckViewportShaderDrop(World& world, const fs::path& content, SceneEntity lower, SceneEntity upper)
{
    std::string key = "ViewportDrop.hlsl";
    for (unsigned i = 1; Exists(content / key); ++i)
    {
        key = "ViewportDrop-" + std::to_string(i) + ".hlsl";
    }
    std::ofstream(content / key) << "float4 PSMain(VertexOutput input) : SV_Target { return SampleSurface(input); }\n";
    RuntimeAssetDatabase database;
    EditorSceneDocument document(world, database, content, {});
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
    entities.TryGet<StaticMeshComponent>(upper)->materialTint.a = 0;
    Check(!viewport.ApplyShaderDrop(document, world, targetPixel, key, status),
          "A transparent mesh intercepted a shader drop");
    entities.TryGet<StaticMeshComponent>(upper)->materialTint.a = 1;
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
    Check(entities.GetMesh(lower)->materialOverrides.empty() && entities.GetMesh(upper)->shaderAsset.empty() &&
              entities.GetMesh(upper)->materialOverrides.at(slot).shaderAsset == key,
          "Shader drop affected the selection instead of the mesh hit");
    Check(history.Undo(world, selection) && !history.CanUndo() && !history.IsDirty() &&
              entities.GetMesh(upper)->materialOverrides.empty() &&
              selection == std::vector<SceneEntity>{lower},
          "Undo did not restore the dropped mesh shader and prior selection");
    Check(history.Redo(world, selection) && entities.GetMesh(upper)->materialOverrides.at(slot).shaderAsset == key,
          "Redo did not restore the shader on the hit mesh");
}

static void CheckTrianglePicking(const fs::path& content)
{
    SceneAsset asset;
    asset.vertices = {
        {{0,0,0},{0,0,1},{0,0}}, {{1,0,0},{0,0,1},{0,0}}, {{0,1,0},{0,0,1},{0,0}},
        {{0,1,0.2f},{0,0,1},{0,0}}, {{1,0,0.2f},{0,0,1},{0,0}}, {{1,1,0.2f},{0,0,1},{0,0}}
    };
    SceneMaterial material;
    material.alphaMode = MaterialAlphaMode::Mask;
    material.name = "Lower surface";
    asset.materials.push_back(material);
    material.name = "Upper surface";
    asset.materials.push_back(material);
    asset.sections = {{0,3,0,"Lower"}, {3,3,1,"Upper"}};
    World world("Pick tests");
    Check(world.Load(asset), "Could not upload picking fixture");
    EntityRegistry& registry = world.GetEntityRegistry();
    const SceneEntity lower = registry.GetEntities().front();
    WorldRayHit hit;
    Check(world.RaycastMeshes({0.25f,0.25f,1},{0,0,-1},10,hit) && hit.entity == lower && hit.materialSlot == "Lower surface" &&
          world.RaycastMeshes({0.75f,0.75f,1},{0,0,-1},10,hit) && hit.entity == lower && hit.materialSlot == "Upper surface",
          "Different sections must select the same model and report the hit material slot");
    // Exercise picking two independent legacy section instances as well.
    const SceneEntity upper = registry.DuplicateEntity(lower);
    registry.GetMesh(lower)->sectionIndex = 0;
    registry.GetMesh(upper)->sectionIndex = 1;
    Check(world.RaycastMeshes({0.25f,0.25f,1},{0,0,-1},10,hit) && hit.entity == lower,
          "Picking a triangle-free part of a nearer section's AABB hid the real section");
    Check(world.RaycastMeshes({0.75f,0.75f,1},{0,0,-1},10,hit) && hit.entity == upper &&
          std::abs(hit.distance-0.8f) < 1e-5f, "Incorrect nearest section or hit distance");
    CheckViewportShaderDrop(world, content, lower, upper);
    registry.TryGet<StaticMeshComponent>(upper)->materialTint.a = 0.0f;
    Check(!world.RaycastMeshes({0.75f,0.75f,1},{0,0,-1},10,hit), "A fully masked fragment intercepted selection");
    registry.TryGet<StaticMeshComponent>(upper)->materialTint.a = 1.0f;
    registry.TryGet<VisibilityComponent>(upper)->visible = false;
    Check(!world.RaycastMeshes({0.75f,0.75f,1},{0,0,-1},10,hit), "An invisible entity intercepted selection");
    const SceneEntity parent = registry.CreateEntity("Parent");
    registry.TryGet<TransformComponent>(parent)->position = {3,0,0};
    registry.SetParent(lower,parent);
    Check(world.RaycastMeshes({3.25f,0.25f,1},{0,0,-1},10,hit) && hit.entity == lower,
          "Picking ignored parent transform");
}

bool CheckEditorRecovery(const std::filesystem::path& parent);

static void CheckProjectCreation(const fs::path& workspace)
{
    const fs::path templates = workspace / "StarterShaders";
    std::error_code ec;
    Check(fs::create_directory(templates, ec), "Cannot create project template fixture");
    std::ofstream(templates / "Lit.shader") << R"({"version":1,"program":"lit"})";
    std::ofstream(templates / "Lit.mikushader") << R"({"version":1,"program":"unlit"})";
    std::ofstream(templates / "Glow.mikushader") << R"({"version":1,"program":"unlit"})";
    std::ofstream(templates / "Glow.hlsl") << "float4 PSMain(VertexOutput input) : SV_Target { return 1; }";
    std::ofstream(templates / "Rim.mikushader") << R"({"version":1,"program":"toon"})";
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
          created->descriptorPath == workspace / name / proposed.filename() && Exists(created->contentDirectory / "Shaders/Lit.shader") &&
          !Exists(created->contentDirectory / "Shaders/Lit.mikushader") && created->startupScene.extension() == ".scene" &&
          ReadJson(created->contentDirectory / "Shaders/Lit.shader")["program"] == "lit",
          "New project must own its descriptor, starter shaders and content. " + error);
    const fs::path shaders = created->contentDirectory / "Shaders";
    Check(Exists(shaders / "Glow.hlsl") && !Exists(shaders / "Glow.shader") && !Exists(shaders / "Glow.mikushader") &&
          Exists(shaders / "Rim.shader") && !Exists(shaders / "Rim.mikushader"),
          "Installing an older template duplicated a standalone shader or omitted a migrated descriptor");
    EntityRegistry registry;
    Check(!GetNewProjectPath(workspace, name, preview, error) && !error.empty(), "Existing project location was not flagged before Create");
    Check(LoadSceneWorld(created->startupScene, registry) && registry.GetEntities().empty(), "Cannot reopen new project's empty startup scene");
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
    World world("Source reimport");
    EditorSceneDocument document(world, database, project.contentDirectory, {}, importer, project.rootDirectory);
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
    Check(!primaryKey.empty() && IsValidMeshAssetKey(primaryKey) && IsValidMeshAssetKey(secondKey) &&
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
    CheckProjectCreation(output);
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
    saved.replace_extension(".mikuscene"); // A v1 model sidecar predating the short extensions.
    const fs::path savedRelative = saved.lexically_relative(project.contentDirectory);

    CheckOfflineShaderDependencies(output / "ShaderSource", shaders);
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
    RenderFixture viewport(*MikuEngine::GetInstance()->GetSubsystem<RenderSystem>());
    CheckMeshThumbnails(*MikuEngine::GetInstance()->GetSubsystem<RenderSystem>(), second);
    CheckSkeletalEditing(project, output, viewport);
    std::vector<uint8> editedPixels;
    size_t savedEntities = 0;
    {
        RuntimeAssetDatabase database;
        const SceneAsset* base = database.ImportAsset(primary);
        const SceneAsset* other = database.ImportAsset(second);
        Check(base && other, "Cannot import the test models");
        PrepareLegacyWorld(saved, *base);
        const std::optional<ProjectDescriptor> modelOwner = ProjectDescriptor::FindOwner(primary);
        const std::optional<ProjectDescriptor> worldOwner = ProjectDescriptor::FindOwner(saved);
        Check(modelOwner && worldOwner && modelOwner->descriptorPath == project.descriptorPath &&
              worldOwner->descriptorPath == project.descriptorPath, "Standalone model and world paths did not resolve the same project");
        World world("Editing");
        EditorSceneDocument document(world, database, project.contentDirectory, primary);
        Check(document.OpenModel(primary), document.GetLastError());
        Check(document.HasSavedFile() && document.GetPath() == saved && ReadJson(saved).value("version", 0) == 1,
              "Opening the primary model did not restore the v1 sidecar");
        const size_t originalCount = world.GetEntityRegistry().GetEntities().size();
        const float span = glm::length(base->boundsMax - base->boundsMin);
        const float otherSpan = glm::length(other->boundsMax - other->boundsMin);
        Check(span > 0 && otherSpan > 0, "Test models must have finite geometry of positive extent");
        const glm::vec3 center = (base->boundsMin + base->boundsMax) * 0.5f;
        Check(viewport.camera.FrameBounds(center - glm::vec3(span*1.35f, span*0.58f, span*0.15f),
                                    center + glm::vec3(span*1.35f, span*0.58f, span*0.15f), RenderFixture::Width, RenderFixture::Height), "Invalid camera bounds");
        const std::vector<uint8> baseline = viewport.Capture(world, output / "legacy.png");
        const SceneEntity first = document.AddModel(second);
        const MeshAssetInfo* registered = world.FindMeshAsset(secondKey);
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
        const std::vector<PrimitiveSceneProxy*>& proxies = world.UpdateScene().GetPrimitives();
        Check(proxies.size() >= 2, "Two added instances must have two render proxies");
        const PrimitiveSceneProxy* a = proxies[proxies.size() - 2];
        const PrimitiveSceneProxy* b = proxies.back();
        const std::ptrdiff_t baseSections = std::count_if(other->sections.begin(), other->sections.end(),
            [&](const SceneMeshSection& section) { return !other->materials.at(section.material).outlineOnly; });
        Check(first != duplicate && registered && registered == world.FindMeshAsset(secondKey) && a != b &&
              !a->meshBatches.empty() && a->meshBatches.size() == static_cast<size_t>(baseSections) && a->meshBatches.size() == b->meshBatches.size() &&
              a->meshBatches.front().vertexBuffer == b->meshBatches.front().vertexBuffer, "Two instances did not reuse one full GPU asset");
        registry.TryGet<VisibilityComponent>(duplicate)->visible = false;
        const std::vector<uint8> oneInstance = viewport.Capture(world, {});
        registry.TryGet<VisibilityComponent>(duplicate)->visible = true;
        editedPixels = viewport.Capture(world, output / "edited.png");
        Check(oneInstance != baseline && editedPixels != oneInstance, "Each added model must contribute visible pixels");
        Check(document.Save(), document.GetLastError());
        savedEntities = registry.GetEntities().size();
        Check(savedEntities == originalCount + 2 && document.HasSavedFile(), "Save changed the entity count or document state");
        const Json json = ReadJson(saved);
        Check(json.contains("entities") && json["entities"].is_array(), "Saved scene has no entity list");
        Check(json.contains("version") && json["version"] == 2, "Editor did not upgrade the saved scene");
        size_t primaryRefs = 0, secondRefs = 0;
        for (const Json& entity : json["entities"])
        {
            const Json::const_iterator component = entity.contains("skeletalMesh") ? entity.find("skeletalMesh") : entity.find("meshRenderer");
            if (component == entity.end()) { continue; }
            const Json& mesh = *component;
            Check(mesh.contains("asset") && mesh.contains("sectionIndex"), "Saved mesh has no source or section");
            primaryRefs += mesh["asset"] == primaryKey;
            secondRefs += mesh["asset"] == secondKey && mesh["sectionIndex"] == "all";
        }
        Check(primaryRefs > 0 && secondRefs == 2, "Portable save lost the source mesh keys");
        Json broken = json;
        const char* componentKey = other->skeleton ? "skeletalMesh" : "meshRenderer";
        Check(broken["entities"].back().contains(componentKey), "Expected a mesh instance for the invalid-section test");
        broken["entities"].back()[componentKey]["sectionIndex"] = MeshComponent::AllSections - 1;
        const fs::path badFile = project.contentDirectory / "DocumentTestInvalid.scene";
        Check(!Exists(badFile), "Malformed fixture would overwrite a supplied file");
        const std::string additional = CreateTestMesh(project.contentDirectory);
        broken["entities"].front()["meshRenderer"] = {{"asset", additional}, {"sectionIndex", "all"}};
        WriteJson(badFile, broken);
        const bool rejected = !document.OpenWorld(badFile) && !document.GetLastError().empty() && !world.FindMeshAsset(additional);
        Check(rejected && document.GetPath() == saved && document.HasSavedFile() && registry.IsValid(first) &&
              viewport.Capture(world, {}) == editedPixels, "Invalid OpenWorld changed the visible scene or active document");
        MeshComponent* invalid = registry.GetMesh(first);
        invalid->sectionIndex = MeshComponent::AllSections - 1;
        Check(!document.Save() && !document.GetLastError().empty() && ReadJson(saved) == json,
              "Invalid Save replaced the previously saved world");
        invalid->sectionIndex = MeshComponent::AllSections;
        Check(!document.OpenWorld(project.contentDirectory / "missing.scene") && !document.GetLastError().empty() &&
              document.AddModel(project.contentDirectory / "missing.gltf") == NullSceneEntity &&
              registry.GetEntities().size() == savedEntities && viewport.Capture(world, {}) == editedPixels,
              "Missing files changed the visible scene");
        const fs::path backup = output / "autosave.scene";
        Check(document.WriteRecoveryCopy(backup) && document.GetPath() == saved, "Autosave changed the document");
        const MeshAssetInfo* cached = world.FindMeshAsset(secondKey);
        Check(document.NewWorld() && !document.HasSavedFile() && document.GetPath().empty() &&
              registry.GetEntities().empty() && cached && world.FindMeshAsset(secondKey) == cached, "New scene failed to preserve the mesh cache");
        const fs::path freshPath = project.contentDirectory / "Fresh.scene";
        Check(document.SaveAs("Fresh") && document.GetPath() == freshPath && ReadJson(freshPath)["entities"].empty() &&
              ReadJson(saved) == json, "Save As modified the original scene");
        const SceneEntity placed = document.AddModel(second, {2.0f, 0.0f, 3.0f});
        Check(placed != NullSceneEntity && registry.TryGet<TransformComponent>(placed)->position == glm::vec3(2,0,3),
              "Dropped model lost the selected position");
        Check(!document.SaveAs("../Outside.scene") && !document.SaveAs("wrong.gltf") && document.GetPath() == freshPath &&
              !Exists(project.rootDirectory / "Outside.scene") && ReadJson(saved) == json, "Invalid Save As escaped content or changed the active path");
        Check(!document.RestoreRecoveryCopy(badFile, saved) && !document.RestoreRecoveryCopy(backup, "../Outside.scene") &&
              document.GetPath() == freshPath && registry.IsValid(placed), "Failed recovery replaced the open document");
        Check(document.RestoreRecoveryCopy(backup, {}) && !document.HasSavedFile() && document.GetPath().empty() &&
              registry.GetEntities().size() == savedEntities, "Cannot recover into an unnamed scene");
        Check(document.RestoreRecoveryCopy(backup, saved) && document.GetPath() == saved && document.HasSavedFile() &&
              ReadJson(saved) == json, "Named recovery overwrote its original");
        Check(CanPlaceMesh(primary) && CanPlaceMesh("mesh.GLB") && !CanPlaceMesh("mesh.fbx") && !CanPlaceMesh(saved),
              "Unexpected browser mesh drag types");
    }
    const auto reopen = [&](const ProjectDescriptor& location, const fs::path& image) {
        RuntimeAssetDatabase database;
        World fresh("Reopened");
        EditorSceneDocument document(fresh, database, location.contentDirectory, {});
        Check(document.OpenWorld(savedRelative), document.GetLastError());
        Check(document.GetPath() == location.contentDirectory / savedRelative && document.HasSavedFile() && fresh.FindMeshAsset(primaryKey) &&
              fresh.FindMeshAsset(secondKey) && fresh.GetMeshSectionNames().empty() && fresh.GetEntityRegistry().GetEntities().size() == savedEntities,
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
    std::cout << "Passed v1 model opening, two full instances, portable save, invalid open, fresh scene and relocated project.\n"
              << "Compared " << editedPixels.size() << " RGBA bytes per capture in " << output << '\n';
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
