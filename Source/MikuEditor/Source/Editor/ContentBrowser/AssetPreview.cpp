#include "Engine/Animation/AnimationClip.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Foundation/Mathematics/MathUtility.h"
#include "AssetPreview.h"
#include "PhysicsPaintView.h"
#include "Framework/UI/BoneDisplayName.h"
#include "Framework/UI/EditorImages.h"
#include "Framework/Viewport/SkeletonOverlay.h"
#include "Editor/AssetTools/ProjectContent.h"
#include "Framework/UI/EditorTheme.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Engine/AssetManagement/SceneAsset.h"
#include "Engine/AssetManagement/SkeletonAsset.h"
#include "Engine/AssetManagement/ShaderAsset.h"
#include "Engine/Materials/Material.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Rendering/Renderer/Renderer.h"
#include "Engine/World/World.h"
#include "Engine/PreviewScene.h"
#include "Rendering/Renderer/View/SceneView.h"
#include "Rendering/Renderer/Resources/RenderTarget.h"
#include <nlohmann/json.hpp>
#include <glm/common.hpp>
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>
#include <map>
#include <cstring>
#include <fstream>
#include <memory>
#include "Foundation/Text/Unicode.h"

namespace MIKU
{
    // The editor placement sphere has no UVs. Use a closed seam and a full tangent basis for material previews.
    static SceneAsset MakePreviewSphere()
    {
        constexpr unsigned slices = 48, rings = 32;
        SceneAsset sphere;
        sphere.name = "Material sphere";
        sphere.boundsMin = glm::vec3(-1.f);
        sphere.boundsMax = glm::vec3(1.f);
        sphere.slots.push_back({"Surface", {}});
        sphere.vertices.reserve(slices * (rings - 1) * 6);
        const auto vertex = [](unsigned x, unsigned y) {
            const glm::vec2 uv(float(x) / slices, float(y) / rings);
            const float a = (uv.x - .5f) * glm::two_pi<float>();
            const float b = uv.y * glm::pi<float>();
            const float r = y == 0 || y == rings ? 0.f : std::sin(b);
            const glm::vec3 n(std::sin(a) * r, std::cos(b), std::cos(a) * r);
            return SceneVertex{n, n, uv, uv, {std::cos(a), 0.f, -std::sin(a), -1.f}};
        };
        for (unsigned y = 0; y < rings; ++y)
        {
            for (unsigned x = 0; x < slices; ++x)
            {
                const auto a = vertex(x, y), b = vertex(x + 1, y);
                const auto c = vertex(x, y + 1), e = vertex(x + 1, y + 1);
                if (y != 0) { sphere.vertices.insert(sphere.vertices.end(), {a, c, b}); }
                if (y + 1 != rings) { sphere.vertices.insert(sphere.vertices.end(), {b, c, e}); }
            }
        }
        sphere.sections.push_back({0, static_cast<unsigned>(sphere.vertices.size()), 0, sphere.name});
        return sphere;
    }

    class AssetPreviewScene
    {
    public:
        explicit AssetPreviewScene(Renderer& renderer) : renderer(renderer) {}

        bool Load(const std::string& key, const SceneAsset& asset, std::string& details)
        {
            world = std::make_unique<World>("Asset preview", renderer.GetResources());
            if (!world->LoadModel(key, asset, &details)) { return false; }
            model = world->GetAssetManager().FindMeshAsset(key);
            const auto& info = *model;
            center = (info.boundsMin + info.boundsMax) * 0.5f;
            radius = Math::Max(glm::length(info.boundsMax - info.boundsMin) * 0.5f, 0.001f);
            const EntityRegistry& entities = world->GetEntityRegistry();
            for (SceneEntity entity : entities.GetEntities())
            {
                if (entities.TryGet<SkeletalMeshComponent>(entity)) { skeletalModel = entity; break; }
            }
            details = info.boneNames.empty() ? "Static mesh" : "Skeletal mesh   " + std::to_string(info.boneNames.size()) + " bones";
            details += "   " + std::to_string(info.slots.size()) + " mesh slots   " +
                       std::to_string(asset.vertices.size() / 3) + " triangles";
            return true;
        }

        bool LoadMaterial(const std::filesystem::path& root, const Material& value)
        {
            static const auto geometry = MakePreviewSphere();
            SceneAsset sphere = geometry;
            sphere.contentRoot = root;
            if (value.domain == MaterialDomain::Surface)
            {
                auto& surface = sphere.slots.front().material;
                surface = value;
                // A single sphere has no other sections to prime a layer, stencil or depth prepass.
                auto& state = surface.renderState;
                state.isolatedLayer = false;
                state.layerStencilMask = 0;
                state.depthStencil.reset();
                state.prepassDepthStencil.reset();
                state.customDepth.reset();
                state.depthPrepass.reset();
            }
            std::string error;
            if (!Load("MaterialSphere", sphere, error)) { return false; }
            radius = 1.f;
            if (value.domain == MaterialDomain::PostProcess)
            {
                if (!world->GetAssetManager().RegisterMaterial(root, value.asset, &error, false, nullptr,
                                                               MaterialDomain::PostProcess)) { return false; }
                auto& entities = world->GetEntityRegistry();
                auto& volume = entities.Add<PostProcessVolumeComponent>(entities.CreateEntity("Preview effect"));
                volume.unbound = true;
                volume.settings.postProcessMaterials.push_back({value.asset});
            }
            return true;
        }

        bool LoadBatch(const PrimitiveSceneProxy& primitive, size_t index, const World& source)
        {
            const auto& scene = source.GetScene();
            if (!batchScene.emplace().SetMeshBatch(primitive, index, center, radius, SceneViewMode::Lit,
                                                   &scene.GetEnvironment())) { return false; }
            batchTime = source.GetWorldTimeSeconds();
            const MeshBatch& batch = primitive.meshBatches[index];
            batchSection = batch.sectionIndex;
            batchHasCustomShader = batch.surface->parameters.shader && batch.surface->parameters.shader->primary;
            return true;
        }

        void FollowBatch(const PrimitiveSceneProxy& primitive, World& source)
        {
            // Don't retain a proxy pointer. Compact batch indices change on scene sync.
            for (SceneEntity entity : source.GetEntityRegistry().GetEntities())
            {
                if (source.FindPrimitiveSceneProxy(entity) != &primitive) { continue; }
                batchWorld = &source;
                batchEntity = entity;
                batchAsset = source.GetEntityRegistry().GetMesh(entity)->asset;
                batchGeneration = source.GetScene().GetGeneration();
                batchRevision = source.GetScene().GetRevision();
                break;
            }
        }

        PhysicsPaintView paint;
        bool DrawPaint(EditorImages& images, bool& edited)
        {
            RefreshBatch(static_cast<SceneViewMode>(mode));
            if (!batchWorld || !batchAvailable) { paint.Close(); return false; }
            return paint.Draw(images, *batchWorld, batchEntity, batchSection, edited);
        }

        bool IsBatch() const { return batchScene.has_value(); }

        bool Render(RenderTarget& target, uint32 width, uint32 height, float yaw, float pitch, float zoom)
        {
            const auto viewMode = static_cast<SceneViewMode>(mode);
            if (batchScene)
            {
                RefreshBatch(viewMode);
                batchScene->SetMeshBatchViewMode(viewMode);
            }
            if (target.GetWidth() != width || target.GetHeight() != height)
            {
                if (!renderer.ResizeSceneTarget(target, width, height, "AssetViewerDisplay")) { return false; }
                dirty = true;
            }
            const glm::vec3 settings(yaw, pitch, zoom);
            if (dirty || previous != settings || previousMode != mode)
            {
                const glm::vec3 direction(std::sin(yaw)*std::cos(pitch),std::sin(pitch),std::cos(yaw)*std::cos(pitch));
                SceneViewDescription desc;
                if (world) { world->SyncScene(); }
                desc.aspectRatio = float(width) / height;
                const float distance = radius * 1.1f / (std::sin(desc.verticalFOV * 0.5f) * Math::Min(1.0f, desc.aspectRatio)) / zoom;
                desc.cameraPosition = center + direction * distance;
                desc.cameraForwardVector = -direction;
                desc.nearClippingPlane = Math::Max(radius * 0.001f, distance - radius * 1.5f);
                desc.farClippingPlane = distance + radius * 1.5f;
                desc.SetRenderTarget(target);
                desc.environment = SceneViewEnvironment::Studio;
                desc.viewMode = viewMode;
                desc.worldTimeSeconds = batchTime;
                auto family = world ? world->BuildViewFamily({desc}) : batchScene->BuildView(desc);
                if (!renderer.RenderViewFamily(family)) { return false; }
                modelToClip = family.GetViews().front().GetWorldToClipMatrix();
                previous = settings;
                previousMode = mode;
                dirty = false;
            }
            return true;
        }

        bool Draw(EditorImages& images, ImVec2 origin, ImVec2 size, float yaw, float pitch, float zoom)
        {
            const ImVec2 dpi = GetWindowFramebufferScale();
            const uint32 width = Math::Max(1u, static_cast<uint32>(std::lround(size.x * dpi.x)));
            const uint32 height = Math::Max(1u, static_cast<uint32>(std::lround(size.y * dpi.y)));
            if (!Render(display, width, height, yaw, pitch, zoom)) { return false; }
            const ImTextureRef image = images.GetSceneImage(display);
            if (image.GetTexID() == ImTextureID_Invalid) { return false; }
            ImGui::GetWindowDrawList()->AddImage(image, origin, {origin.x + size.x, origin.y + size.y});
            if (showBones)
            {
                DrawSkeletonOverlay(*ImGui::GetWindowDrawList(), world->GetSkeletonPose(skeletalModel),
                                    modelToClip, origin, size, highlightedBone);
            }
            return true;
        }

        const MeshAssetInfo* model = nullptr;
        int mode = 0;
        SceneEntity skeletalModel = NullSceneEntity;
        bool showBones = false;
        std::string highlightedBone;
    private:
        void RefreshBatch(SceneViewMode viewMode)
        {
            if (!batchWorld) { return; }
            const auto& scene = batchWorld->GetScene();
            const auto* mesh = batchWorld->GetEntityRegistry().GetMesh(batchEntity);
            if (scene.GetGeneration() != batchGeneration || !mesh || mesh->asset != batchAsset)
            { batchWorld = nullptr; return; }
            if (scene.GetRevision() != batchRevision)
            {
                batchRevision = scene.GetRevision();
                batchAvailable = false;
                const auto* primitive = batchWorld->FindPrimitiveSceneProxy(batchEntity);
                if (!primitive) { return; }
                const auto& batches = primitive->meshBatches;
                const auto found = std::find_if(batches.begin(), batches.end(),
                    [this](const MeshBatch& batch) { return batch.sectionIndex == batchSection; });
                if (found == batches.end()) { return; }
                glm::vec3 newCenter;
                float newRadius;
                if (!batchScene->SetMeshBatch(*primitive, static_cast<size_t>(found - batches.begin()), newCenter, newRadius,
                                             viewMode, &scene.GetEnvironment())) { return; }
                center = newCenter;
                radius = newRadius;
                dirty = true;
                batchAvailable = true;
                batchHasCustomShader = found->surface->parameters.shader && found->surface->parameters.shader->primary;
            }
            if (!batchAvailable) { return; }
            const float time = batchWorld->GetWorldTimeSeconds();
            if (batchTime != time && batchHasCustomShader) { dirty = true; }
            batchTime = time;
        }

        Renderer& renderer;
        std::unique_ptr<World> world;
        std::optional<PreviewScene> batchScene;
        World* batchWorld = nullptr;
        SceneEntity batchEntity = NullSceneEntity;
        std::string batchAsset;
        uint64 batchGeneration = 0, batchRevision = 0;
        uint32 batchSection = 0;
        float batchTime = 0.f;
        bool batchHasCustomShader = false;
        bool batchAvailable = true;
        glm::vec3 center, previous{};
        glm::mat4 modelToClip{1.f};
        float radius;
        RenderTarget display;
        int previousMode = 0;
        bool dirty = true;
    };

    struct AssetPreview::MaterialThumbnail
    {
        std::filesystem::path path;
        std::map<std::filesystem::path, std::filesystem::file_time_type> sources;
        double nextCheck = 0;
        int lastUsed = -1;
        RenderTarget target;

        void Watch(const std::filesystem::path& source)
        {
            std::error_code ec;
            sources[source] = std::filesystem::last_write_time(source, ec);
        }

        bool NeedsUpdate()
        {
            if (ImGui::GetTime() < nextCheck) { return false; }
            if (sources.empty()) { return true; }
            std::error_code ec;
            for (const auto& [source, modified] : sources)
            {
                if (std::filesystem::last_write_time(source, ec) != modified) { return true; }
            }
            nextCheck = ImGui::GetTime() + 1.0;
            return false;
        }

        void Update(Renderer& renderer, const std::filesystem::path& root)
        {
            sources.clear();
            Watch(path);
            nextCheck = ImGui::GetTime() + 1.0;
            const auto value = Material::Load(root, path.lexically_relative(root).generic_u8string());
            if (!value) { target.Reset(); return; }
            if (!value->shader.empty()) { Watch(root / std::filesystem::u8path(value->shader)); }
            for (const auto& item : value->parameters)
            {
                const auto& key = item.second.resourceKey;
                if (!key.empty() && !BuiltinShaderResourceType(key)) { Watch(root / std::filesystem::u8path(key)); }
            }
            AssetPreviewScene scene(renderer);
            if (!scene.LoadMaterial(root, *value) || !scene.Render(target, 224, 224, .3f, .18f, .97f))
            { target.Reset(); }
        }
    };

    void AssetPreview::InvalidateMaterialThumbnails()
    {
        // Keep targets alive until all draw lists that sampled them have been submitted.
        for (auto& entry : materialThumbnails)
        {
            entry->sources.clear();
            entry->nextCheck = 0;
        }
    }

    TextureThumbnail AssetPreview::GetMaterialThumbnail(const std::filesystem::path& root, const std::filesystem::path& path)
    {
        if (!renderer.IsFrameOpen()) { return {}; }
        const int frame = ImGui::GetFrameCount();
        auto found = std::find_if(materialThumbnails.begin(), materialThumbnails.end(),
                                  [&](const auto& entry) { return entry->path == path; });
        MaterialThumbnail* thumbnail = nullptr;
        if (found != materialThumbnails.end()) { thumbnail = found->get(); }
        else
        {
            if (lastThumbnailFrame == frame) { return {}; }
            thumbnail = materialThumbnails.emplace_back(std::make_unique<MaterialThumbnail>()).get();
            thumbnail->path = path;
        }
        if (lastThumbnailFrame != frame && thumbnail->lastUsed != frame && thumbnail->NeedsUpdate())
        {
            // Share the single-render budget with mesh sections, including the Asset Viewer.
            lastThumbnailFrame = frame;
            thumbnail->Update(renderer, root);
        }
        thumbnail->lastUsed = frame;
        if (!thumbnail->target.IsValid()) { return {TextureThumbnail::State::Unavailable}; }
        return {TextureThumbnail::State::Image, images.GetSceneImage(thumbnail->target)};
    }

    struct AssetPreview::BatchThumbnail
    {
        uint64 surface, geometry, deformation, registration;
        uint64 poseRevision = 0;
        uint32 section;
        int lastUsed = -1, lastRendered = -1;
        RenderTarget target;
    };

    TextureThumbnail AssetPreview::GetBatchThumbnail(const PrimitiveSceneProxy& primitive, size_t index, const World& source)
    {
        if (!renderer.IsFrameOpen()) { return {}; }
        if (index >= primitive.meshBatches.size()) { return {TextureThumbnail::State::Unavailable}; }
        const auto& batch = primitive.meshBatches[index];
        if (!batch.geometry || !batch.surface) { return {TextureThumbnail::State::Unavailable}; }
        const uint64 deformation = batch.deformation ? batch.deformation->id : 0;
        const int frame = ImGui::GetFrameCount();
        const auto found = std::find_if(batchThumbnails.begin(), batchThumbnails.end(), [&](const auto& entry) {
            return entry->surface == batch.surface->id && entry->geometry == batch.geometry->id &&
                   entry->registration == primitive.registration &&
                   entry->deformation == deformation && entry->section == batch.sectionIndex;
        });
        BatchThumbnail* thumbnail = nullptr;
        if (found != batchThumbnails.end()) { thumbnail = found->get(); }
        else
        {
            if (lastThumbnailFrame == frame) { return {}; }
            thumbnail = batchThumbnails.emplace_back(std::make_unique<BatchThumbnail>()).get();
            thumbnail->surface = batch.surface->id;
            thumbnail->geometry = batch.geometry->id;
            thumbnail->deformation = deformation;
            thumbnail->registration = primitive.registration;
            thumbnail->section = batch.sectionIndex;
        }
        // Skinning updates the same buffer in place. Share the one-render budget fairly:
        // each visible section gets a turn and one frame remains for new thumbnails.
        const bool animated = thumbnail->poseRevision != primitive.poseRevision &&
                              frame - thumbnail->lastRendered > static_cast<int>(batchThumbnails.size());
        if (lastThumbnailFrame != frame && (thumbnail->lastRendered < 0 || animated))
        {
            lastThumbnailFrame = thumbnail->lastRendered = frame;
            thumbnail->poseRevision = primitive.poseRevision;
            AssetPreviewScene scene(renderer);
            if (!scene.LoadBatch(primitive, index, source) || !scene.Render(thumbnail->target, 160, 160, .15f, .08f, 1.f))
            { thumbnail->target.Reset(); }
        }
        thumbnail->lastUsed = frame;
        if (!thumbnail->target.IsValid()) { return {TextureThumbnail::State::Unavailable}; }
        return {TextureThumbnail::State::Image, images.GetSceneImage(thumbnail->target)};
    }

    void AssetPreview::OpenBatch(const std::filesystem::path& model, const PrimitiveSceneProxy& primitive,
                                 size_t index, const std::string& section, World& source)
    {
        auto scene = std::make_unique<AssetPreviewScene>(renderer);
        if (!scene->LoadBatch(primitive, index, source)) { return; }
        scene->FollowBatch(primitive, source);
        Clear();
        file = model;
        kind = AssetFileKind::Mesh;
        open = focus = true;
        yaw = .15f;
        pitch = .08f;
        modelZoom = 1.f;
        const auto& batch = primitive.meshBatches[index];
        details = fmt::format("Mesh Section #{}  ·  {}\n{} triangles per instance  ·  {} instance{}",
                              batch.sectionIndex, section, batch.vertexCount / 3, primitive.DrawInstanceCapacity(),
                              primitive.DrawInstanceCapacity() == 1 ? "" : "s");
        modelScene = std::move(scene);
    }

    AssetPreview::AssetPreview(EditorImages& images, Renderer& renderer) : images(images), renderer(renderer) {}

    AssetPreview::~AssetPreview() { Clear(); }

    void AssetPreview::OpenClothPaint()
    {
        if (modelScene && modelScene->IsBatch()) { modelScene->paint.Open(); }
    }

    void AssetPreview::Clear()
    {
        shaderEditor.Leave();
        if (texture.GetTexID() != ImTextureID_Invalid) { images.ReleaseImage(texture); }
        modelScene.reset();
        shaderLayout = {};
        material.reset();
        file.clear(); details.clear(); texture = {}; original.reset();
        embeddedModel.clear();
        operation = AssetOperation::None;
    }

    void AssetPreview::RefreshShader()
    {
        wrapText = true;
        shaderLayout = {};
        details.clear();
        operation = AssetOperation::None;
        kind = AssetFileKind::Text;
        if (auto shader = ShaderAsset::Load(file, &details))
        {
            kind = ShaderFileKind(shader->target);
            details = std::string("Shader target: ") + ShaderTargetName(shader->target) +
                      "\nSource: " + shader->source.filename().u8string() + " (" + shader->entry + ")";
            shaderLayout = std::move(shader->layout);
            if (shader->target == ShaderTarget::Surface) { operation = AssetOperation::AssignShader; }
        }
    }

    bool AssetPreview::SaveShader(EditorSceneDocument& document, const std::filesystem::path& path, bool& saved)
    {
        const bool compiled = shaderEditor.Save(document, path, saved);
        if (saved && path == file) { RefreshShader(); }
        return compiled;
    }

    void AssetPreview::Open(const std::filesystem::path& path, AssetFileKind fileKind, bool focusViewer)
    {
        Clear();
        file = path;
        open = true;
        focus = focusViewer;
        details.clear();
        texture = {};
        wrapText = false;
        operation = AssetOperation::None;
        kind = fileKind;
        // Broken shaders may be classified as plain text. They still need the editor to fix them.
        if (AssetFileExtensions::IsShader(file.extension().u8string()))
        {
            shaderEditor.Open(file);
            sourceVisible = true;
            RefreshShader();
        }
        else if (kind == AssetFileKind::Texture) { SetTexturePreview(std::make_unique<DecodedImage>(file)); }
        else if (HasMeshPreview(kind))
        {
            const bool sourceFbx = kind == AssetFileKind::FbxSource;
            std::optional<SceneAsset> asset = sourceFbx ? SceneAsset::LoadFbxGeometry(file, &details) : SceneAsset::Load(file, &details);
            if (asset)
            {
                modelScene = std::make_unique<AssetPreviewScene>(renderer);
                if (!modelScene->Load(file.filename().u8string(), *asset, details)) { modelScene.reset(); }
                else if (!sourceFbx) { operation = AssetOperation::AddMesh; }
            }
            yaw = 0.15f;
            pitch = 0.08f;
            modelZoom = 1.0f;
        }
        else if (IsMaterialKind(kind))
        {
            wrapText = true;
            const auto project = ProjectDescriptor::FindOwner(file, &details);
            if (!project)
            {
                if (details.empty()) { details = "Open the material inside its project's Content directory."; }
                return;
            }
            const auto key = file.lexically_relative(project->contentDirectory).generic_u8string();
            if (auto loaded = Material::Load(project->contentDirectory, key, &details))
            {
                materialRoot = project->contentDirectory;
                material = std::make_unique<Material>(std::move(*loaded));
            }
        }
        else if (kind == AssetFileKind::MmdMotion) { details = "Drop this VMD in the Animation editor to import it for the selected skeletal mesh."; }
        else if (kind == AssetFileKind::Animation)
        {
            AnimationClip clip;
            if (clip.Load(file, &details))
            {
                operation = AssetOperation::OpenAnimation;
                size_t keys = 0;
                for (const BoneTrack& track : clip.tracks) { keys += track.keys.size(); }
                details = fmt::format("{:.3f} seconds   {} fps\n{} bone tracks   {} keyframes\nSkeleton: {}",
                    clip.duration, clip.sampleRate, clip.tracks.size(), keys,
                    clip.skeletonAsset.empty() ? "Unassigned" : clip.skeletonAsset);
                if (clip.importSource)
                {
                    details += fmt::format("\nSource: {} ({} fps)\nPMX: {}\nTarget: {}", clip.importSource->motion,
                        clip.sourceFrameRate, clip.importSource->model, clip.importSource->targetMesh);
                }
            }
        }
        else if (kind == AssetFileKind::Skeleton)
        {
            SkeletonAsset skeleton;
            if (skeleton.Load(file, &details))
            {
                details = fmt::format("{} bones", skeleton.bones.size());
                for (const std::pair<const std::string, SkeletonAsset::Bone>& entry : skeleton.bones)
                {
                    if (entry.second.parent.empty()) { details += "\nRoot: " + GetBoneDisplayName(entry.first); }
                }
            }
        }
        else if (kind == AssetFileKind::Json || kind == AssetFileKind::Map) { LoadJson(); }
        else if (kind == AssetFileKind::Text) { wrapText = true; LoadText(); }
        else { details = "No preview for this file type."; }
    }

    void AssetPreview::OpenEmbeddedTexture(const TextureThumbnailSource& source, const std::filesystem::path& model)
    {
        if (!source.embedded || model.empty()) { return; }
        Clear();
        kind = AssetFileKind::Texture;
        embeddedModel = model;
        wrapText = false;
        Show();
        SetTexturePreview(std::make_unique<DecodedImage>(source.embedded->data(), source.embedded->size()));
    }

    void AssetPreview::SetTexturePreview(std::unique_ptr<DecodedImage> image)
    {
        original = std::move(image);
        if (!original->Data()) { details = original->GetError(); original.reset(); return; }
        const int width = original->GetWidth(), height = original->GetHeight();
        details = std::to_string(width) + " × " + std::to_string(height) + "   RGBA";
        imageCenter = ImVec2(width * 0.5f, height * 0.5f);
        zoomIndex = channel = 0;
        imageRegion.fill(-1);
    }

    void AssetPreview::LoadJson()
    {
        std::ifstream stream(file, std::ios::binary);
        if (!stream) { details = "Cannot open this document."; return; }
        nlohmann::json document = nlohmann::json::parse(stream, nullptr, false);
        if (document.is_discarded()) { details = "Invalid JSON document."; return; }
        details = document.dump(2);
        if (kind == AssetFileKind::Map) { operation = AssetOperation::OpenScene; }
    }

    void AssetPreview::LoadText()
    {
        std::ifstream input(file, std::ios::binary | std::ios::ate);
        if (!input) { details = "Cannot open this document."; return; }
        const std::streamoff size = input.tellg();
        constexpr std::streamoff MaxDocumentBytes = 512 * 1024;
        if (size < 0 || size > MaxDocumentBytes) { details = "Document exceeds the 512 KiB preview limit."; return; }
        std::string bytes(static_cast<size_t>(size), '\0');
        input.seekg(0);
        if (!input.read(bytes.data(), size)) { details = "Cannot read this document."; return; }

        const bool little = bytes.compare(0, 2, "\xFF\xFE") == 0;
        const bool big = bytes.compare(0, 2, "\xFE\xFF") == 0;
        if (little || big)
        {
            if (bytes.size() % 2) { details = "Incomplete UTF-16 code unit."; return; }
            std::wstring text((bytes.size() - 2) / 2, L'\0');
            for (size_t i = 0; i < text.size(); ++i)
            {
                const unsigned char a = static_cast<unsigned char>(bytes[2 + i * 2]);
                const unsigned char b = static_cast<unsigned char>(bytes[3 + i * 2]);
                text[i] = static_cast<wchar_t>(little ? (b << 8) | a : (a << 8) | b);
            }
            if (text.empty()) { return; }
            bytes = UTF16ToUTF8(text);
            if (bytes.empty()) { details = "Invalid UTF-16 document."; return; }
        }
        else
        {
            if (bytes.compare(0, 3, "\xEF\xBB\xBF") == 0) { bytes.erase(0, 3); }
            if (!IsValidUTF8(bytes))
            { details = "Expected UTF-8 or UTF-16 with a byte-order mark."; return; }
        }
        if (bytes.find('\0') != std::string::npos) { details = "Unexpected null character in document."; return; }
        details.reserve(bytes.size());
        for (size_t i = 0; i < bytes.size(); ++i)
        {
            if (bytes[i] == '\r' && i + 1 < bytes.size() && bytes[i + 1] == '\n') { continue; }
            details.push_back(bytes[i] == '\r' ? '\n' : bytes[i]);
        }
    }

    void AssetPreview::DrawModel()
    {
        const bool batch = modelScene->IsBatch();
        if (batch && modelScene->DrawPaint(images, sectionEdited)) { return; }
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * (batch ? 8.f : 7.f));
        ImGui::Combo("##MeshViewMode", &modelScene->mode,
                     batch ? "Material\0Unlit\0Wireframe\0" : "Lit\0Unlit\0Wireframe\0");
        if (batch)
        { ImGui::SetItemTooltip("Material uses the section's assigned shader and overrides under studio lighting."); }
        ImGui::SameLine();
        if (!modelScene->model)
        {
            if (ImGui::SmallButton("Reset view")) { yaw = .15f; pitch = .08f; modelZoom = 1.f; }
        }
        else
        {
            if (ImGui::SmallButton("Mesh info")) { ImGui::OpenPopup("Mesh info"); }
            ImGui::SetItemTooltip("Inspect the mesh slots and custom vertex attributes.");
        }
        if (modelScene->model && ImGui::BeginPopup("Mesh info"))
        {
            const auto& info = *modelScene->model;
            ImGui::SeparatorText("Mesh slots");
            for (size_t i = 0; i < info.slots.size(); ++i)
            { ImGui::Text("%zu  %s", i, info.slots[i].name.empty() ? "(unnamed)" : info.slots[i].name.c_str()); }

            std::map<std::pair<std::string, uint32>, size_t> attributes;
            for (const auto& section : info.sectionAttributes)
            {
                for (const auto& [name, width] : section) { ++attributes[{name, width}]; }
            }
            if (!attributes.empty())
            {
                ImGui::SeparatorText("Vertex attributes");
                for (const auto& [attribute, count] : attributes)
                {
                    const auto& [name, width] = attribute;
                    const auto type = width == 1 ? "float" : "float" + std::to_string(width);
                    ImGui::Text("%s    %s    %zu/%zu sections", name.c_str(), type.c_str(), count, info.sectionSlots.size());
                }
            }
            ImGui::EndPopup();
        }
        if (modelScene->skeletalModel != NullSceneEntity)
        {
            ImGui::SameLine();
            ImGui::Checkbox("Bones", &modelScene->showBones);
            if (modelScene->showBones && ImGui::BeginCombo("Highlight bone", modelScene->highlightedBone.empty() ?
                "None" : GetBoneDisplayName(modelScene->highlightedBone).c_str()))
            {
                if (ImGui::Selectable("None", modelScene->highlightedBone.empty())) { modelScene->highlightedBone.clear(); }
                const MeshAssetInfo& info = *modelScene->model;
                ImGuiListClipper clipper;
                clipper.Begin(static_cast<int>(info.boneNames.size()));
                while (clipper.Step())
                {
                    for (int index = clipper.DisplayStart; index < clipper.DisplayEnd; ++index)
                    {
                        const std::string& name = info.boneNames[index];
                        const std::string label = GetBoneDisplayName(name);
                        ImGui::PushID(name.data(), name.data() + name.size());
                        if (ImGui::Selectable(label.c_str(), name == modelScene->highlightedBone)) { modelScene->highlightedBone = name; }
                        ImGui::PopID();
                    }
                }
                ImGui::EndCombo();
            }
        }
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const ImVec2 available = ImGui::GetContentRegionAvail();
        const ImVec2 size(Math::Max(1.0f, available.x), Math::Max(80.0f, available.y));
        ImGui::InvisibleButton("Rotate model", size);
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left))
        {
            const ImVec2 delta = ImGui::GetIO().MouseDelta;
            yaw += delta.x * 0.01f;
            pitch = std::clamp(pitch + delta.y * 0.01f, -1.55f, 1.55f);
        }
        if (ImGui::IsItemHovered())
        { modelZoom = std::clamp(modelZoom * std::pow(1.15f, ImGui::GetIO().MouseWheel), 0.25f, 8.0f); }
        if (ImGui::IsItemHovered()) { ImGui::SetTooltip("Drag to rotate; scroll to zoom"); }
        if (!modelScene->Draw(images, origin, size, yaw, pitch, modelZoom))
        {
            if (batch)
            { ImGui::GetWindowDrawList()->AddText(origin, ImGui::GetColorU32(ImGuiCol_TextDisabled),
                                                 "Cannot render this view mode."); }
            else { modelScene.reset(); details = "Cannot render the asset preview."; }
        }
    }

    void AssetPreview::DrawTexture()
    {
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 4.4f);
        ImGui::Combo("##Channel", &channel, "RGBA\0Red\0Green\0Blue\0Alpha\0");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 4.0f);
        ImGui::Combo("##Zoom", &zoomIndex, "Fit\0" "1:1\0" "2x\0" "4x\0" "8x\0");
        ImGui::SetItemTooltip("Scroll over the image to zoom. Double-click for Fit / 1:1.");
        const ImVec2 a = ImGui::GetCursorScreenPos(), space = ImGui::GetContentRegionAvail();
        if (space.x < 1 || space.y < 1) { return; }
        ImGui::InvisibleButton("##TexturePixels", space);
        const int width = original->GetWidth(), height = original->GetHeight();
        const float dpi = GetWindowFramebufferScale().x;
        const float levels[] = {Math::Min(space.x / width, space.y / height), 1.f / dpi, 2.f / dpi, 4.f / dpi, 8.f / dpi};
        const float previousScale = levels[zoomIndex];
        if (ImGui::IsItemHovered())
        {
            ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelY);
            const float wheel = ImGui::GetIO().MouseWheel;
            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) { zoomIndex = zoomIndex == 0 ? 1 : 0; }
            else if (wheel != 0.f)
            {
                // Fit can fall between any two pixel scales, depending on the texture and the pane.
                float nearest = FLT_MAX;
                for (int i = 0; i < IM_ARRAYSIZE(levels); ++i)
                {
                    const float step = wheel > 0.f ? levels[i] - previousScale : previousScale - levels[i];
                    if (step > 0.f && step < nearest) { zoomIndex = i; nearest = step; }
                }
            }
            const ImVec2 mouse = ImGui::GetIO().MousePos;
            const float delta = 1.f / previousScale - 1.f / levels[zoomIndex];
            imageCenter.x += (mouse.x - a.x - space.x * .5f) * delta;
            imageCenter.y += (mouse.y - a.y - space.y * .5f) * delta;
        }
        const float scale = levels[zoomIndex];
        const int cropW = std::clamp(int(space.x / scale + 0.5f), 1, width);
        const int cropH = std::clamp(int(space.y / scale + 0.5f), 1, height);
        if (zoomIndex && ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left))
        {
            const ImVec2 delta = ImGui::GetIO().MouseDelta;
            imageCenter.x -= delta.x / scale;
            imageCenter.y -= delta.y / scale;
        }
        imageCenter.x = std::clamp(imageCenter.x, cropW * 0.5f, width - cropW * 0.5f);
        imageCenter.y = std::clamp(imageCenter.y, cropH * 0.5f, height - cropH * 0.5f);
        const int x0 = int(imageCenter.x - cropW * 0.5f), y0 = int(imageCenter.y - cropH * 0.5f);
        const float sampleScale = zoomIndex ? scale * dpi : Math::Min(1.0f, 768.0f / Math::Max(cropW, cropH));
        const int tw = Math::Max(1, int(cropW * sampleScale + 0.5f)), th = Math::Max(1, int(cropH * sampleScale + 0.5f));
        const std::array<int, 7> region{x0, y0, cropW, cropH, tw, th, channel};
        if (region != imageRegion)
        {
            std::vector<unsigned char> pixels(size_t(tw) * th * 4);
            for (int y = 0; y < th; ++y)
            {
                const int sy = y0 + int(std::int64_t(y) * cropH / th);
                for (int x = 0; x < tw; ++x)
                {
                    const int sx = x0 + int(std::int64_t(x) * cropW / tw);
                    const unsigned char* source = original->Data() + (size_t(sy) * width + sx) * 4;
                    unsigned char* out = pixels.data() + (size_t(y) * tw + x) * 4;
                    if (!channel) { std::memcpy(out, source, 4); }
                    else { out[0] = out[1] = out[2] = source[channel - 1]; out[3] = 255; }
                }
            }
            const ImTextureRef next = images.CreateImage(pixels.data(), tw, th);
            if (next.GetTexID() == ImTextureID_Invalid) { return; }
            if (texture.GetTexID() != ImTextureID_Invalid) { images.ReleaseImage(texture); }
            texture = next;
            imageRegion = region;
        }
        const ImVec2 min(a.x + (space.x - cropW * scale) * 0.5f, a.y + (space.y - cropH * scale) * 0.5f);
        const ImVec2 max(min.x + cropW * scale, min.y + cropH * scale);
        ImDrawList& draw = *ImGui::GetWindowDrawList();
        draw.AddRectFilled(a, {a.x + space.x, a.y + space.y}, ImGui::GetColorU32(ImGuiCol_FrameBg));
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        if (ImGui::IsItemHovered() && mouse.x >= min.x && mouse.x < max.x && mouse.y >= min.y && mouse.y < max.y)
        {
            const int x = x0 + std::clamp(int((mouse.x-min.x)/scale), 0, cropW-1);
            const int y = y0 + std::clamp(int((mouse.y-min.y)/scale), 0, cropH-1);
            const unsigned char* px = original->Data() + (size_t(y)*width+x)*4;
            ImGui::SetTooltip("(%d, %d)   RGBA %u, %u, %u, %u\nScroll to zoom  /  Drag to pan", x, y, unsigned(px[0]), unsigned(px[1]), unsigned(px[2]), unsigned(px[3]));
        }
        const float cell = ImGui::GetFontSize() * 0.65f;
        draw.AddRectFilled(min, max, IM_COL32(52, 59, 69, 255));
        for (int row = 0; min.y + row * cell < max.y; ++row)
        {
            const float top = min.y + row * cell;
            for (float x = min.x + (row % 2) * cell; x < max.x; x += 2 * cell)
            { draw.AddRectFilled({x, top}, {Math::Min(max.x, x + cell), Math::Min(max.y, top + cell)}, IM_COL32(65, 72, 83, 255)); }
        }
        if (texture.GetTexID() != ImTextureID_Invalid) { draw.AddImage(texture, min, max); }
    }

    void AssetPreview::DrawParameters(const TextureThumbnailLookup& thumbnails, const AssetReveal& reveal)
    {
        const auto beginTable = [](const char* id)
        {
            if (!ImGui::BeginTable(id, 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoPadOuterX |
                                          ImGuiTableFlags_BordersInnerH)) { return false; }
            ImGui::TableSetupColumn("Parameter", ImGuiTableColumnFlags_WidthStretch, .44f);
            ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, .56f);
            return true;
        };
        const auto property = [](const char* label, const char* type = nullptr)
        {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextWrapped("%s", label);
            if (type) { ImGui::TextDisabled("%s", type); }
            ImGui::TableSetColumnIndex(1);
        };
        const auto link = [&](const std::string& key)
        {
            const auto path = std::filesystem::u8path(key);
            if (ImGui::TextLink(path.filename().u8string().c_str()) && reveal) { reveal(path); }
            ImGui::SetItemTooltip("%s", key.c_str());
        };
        const auto drawImage = [&](const char* id, const std::filesystem::path& texture, TextureFallback fallback)
        {
            const bool builtin = texture.empty() || BuiltinShaderResourceType(texture.generic_u8string()).has_value();
            const auto target = builtin ? std::filesystem::path{} : texture;
            const std::string label = builtin ? TextureFallbackLabel(fallback) : texture.filename().u8string();
            TextureReference reference{{target}, target, label, {}};
            if (builtin) { reference.fallback = fallback; }
            DrawTextureReference(id, reference, thumbnails, reveal, ImGui::GetContentRegionAvail().x);
        };
        if (material)
        {
            const auto preview = GetMaterialThumbnail(materialRoot, file);
            if (preview.state == TextureThumbnail::State::Image)
            {
                const float width = ImGui::GetContentRegionAvail().x;
                const float size = Math::Min(width, ImGui::GetFontSize() * 13.f);
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (width - size) * .5f);
                ImGui::Image(preview.image, {size, size});
            }
        }
        if (material && beginTable("##Material"))
        {
            property("Domain");
            ImGui::TextUnformatted(material->domain == MaterialDomain::Surface ? "Surface" : "Post Process");
            property("Shader");
            if (material->shader.empty()) { ImGui::TextUnformatted("Built-in Lit"); }
            else { link(material->shader); }
            if (material->domain == MaterialDomain::PostProcess)
            {
                property("Stage");
                ImGui::TextUnformatted(GetPostProcessStageLabel(material->stage));
            }
            else
            {
                property("Base color factor");
                const auto& factor = material->baseColorFactor;
                ImGui::TextWrapped("%.4g   %.4g   %.4g   %.4g", factor.r, factor.g, factor.b, factor.a);
                property("Surface");
                const auto& state = material->renderState;
                ImGui::TextWrapped("%s / %s", state.alphaMode == SurfaceBlendMode::Mask ? "Masked" :
                    state.alphaMode == SurfaceBlendMode::Blend ? "Translucent" : "Opaque",
                    state.doubleSided ? "Two-sided" : "One-sided");
                if (state.alphaMode == SurfaceBlendMode::Mask)
                {
                    property("Alpha cutoff");
                    ImGui::Text("%.4g", state.alphaCutoff);
                }
            }
            ImGui::EndTable();
        }
        const auto drawValue = [&](const std::string& name, const std::string& label, const ShaderParameterValue& value,
                                   TextureFallback fallback)
        {
            ImGui::PushID(name.c_str());
            property(label.c_str(), ShaderParameterTypeName(value.type).data());
            if (IsShaderTextureParameter(value.type)) { drawImage("##Texture", std::filesystem::u8path(value.resourceKey), fallback); }
            else if (value.type == ShaderParameterType::ByteAddressBuffer)
            {
                if (BuiltinShaderResourceType(value.resourceKey)) { ImGui::TextUnformatted("Zero buffer"); }
                else { link(value.resourceKey); }
            }
            else
            {
                std::string numbers;
                for (std::uint32_t i = 0; i < ShaderParameterComponents(value.type); ++i)
                {
                    if (i) { numbers += "   "; }
                    numbers += fmt::format("{:.4g}", value.numbers[i]);
                }
                ImGui::TextWrapped("%s", numbers.c_str());
            }
            ImGui::PopID();
        };
        for (const bool textures : {false, true})
        {
            const auto matches = [textures](const ShaderParameterValue& value) {
                return IsShaderTextureParameter(value.type) == textures;
            };
            const bool hasRows = material
                ? std::any_of(material->parameters.begin(), material->parameters.end(),
                              [&](const auto& entry) { return matches(entry.second); })
                : std::any_of(shaderLayout.parameters.begin(), shaderLayout.parameters.end(),
                              [&](const ShaderParameter& field) { return matches(field.defaultValue); });
            if (!hasRows) { continue; }
            ImGui::SeparatorText(textures ? "Textures" : material ? "Material parameters" : "Shader defaults");
            if (!beginTable(textures ? "##Textures" : "##Parameters")) { continue; }
            if (material)
            {
                for (const auto& [name, value] : material->parameters)
                {
                    if (matches(value)) { drawValue(name, name, value, TextureFallback::White); }
                }
            }
            else
            {
                for (const auto& field : shaderLayout.parameters)
                {
                    if (matches(field.defaultValue))
                    { drawValue(field.name, field.GetDisplayName(), field.defaultValue, field.fallback); }
                }
            }
            ImGui::EndTable();
        }
    }

    AssetRequest AssetPreview::Draw(const TextureThumbnailLookup& thumbnails, const AssetReveal& reveal,
                                    ImGuiKeyChord saveShortcut)
    {
        const int frame = ImGui::GetFrameCount();
        batchThumbnails.erase(std::remove_if(batchThumbnails.begin(), batchThumbnails.end(),
            [frame](const auto& entry) { return entry->lastUsed < frame - 1; }), batchThumbnails.end());
        // Allow a large view to show all its tiles. Evict only offscreen targets.
        while (materialThumbnails.size() > 96)
        {
            const auto oldest = std::min_element(materialThumbnails.begin(), materialThumbnails.end(),
                [](const auto& a, const auto& b) { return a->lastUsed < b->lastUsed; });
            if ((*oldest)->lastUsed >= frame - 1) { break; }
            materialThumbnails.erase(oldest);
        }
        AssetRequest request;
        if (!open)
        {
            if (modelScene) { modelScene->paint.Close(); }
            return request;
        }
        if (focus) { ImGui::SetNextWindowFocus(); focus = false; }
        ImGui::SetNextWindowSize(ImVec2(440, 410), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Asset Viewer", &open, shaderEditor.IsModified() ? ImGuiWindowFlags_UnsavedDocument : 0))
        {
            if (GetSourceFile().empty())
            {
                ImGui::TextWrapped("Select a file in the Content Browser to inspect it.");
                ImGui::End();
                return request;
            }
            const AssetAppearance look = GetAssetAppearance(kind);
            const float font = ImGui::GetFontSize();
            const ImVec2 a = ImGui::GetCursorScreenPos();
            const float badge = font * 2.5f;
            ImGui::Dummy({badge, badge});
            ImDrawList& draw = *ImGui::GetWindowDrawList();
            draw.AddRectFilled(a, {a.x + badge, a.y + badge}, ImGui::GetColorU32(ImGuiCol_FrameBg), 4.0f);
            EditorIcons::Draw(draw, look.icon, {a.x + badge * 0.5f, a.y + badge * 0.5f}, font * 1.45f, look.color);
            ImGui::SameLine();
            ImGui::BeginGroup();
            ImGui::PushFont(GetEditorHeadingFont(), 0.0f);
            ImGui::PushTextWrapPos(0);
            const std::string assetName = file.filename().u8string();
            ImGui::TextUnformatted(embeddedModel.empty() ? assetName.c_str() : "Embedded texture");
            ImGui::PopTextWrapPos();
            ImGui::PopFont();
            ImGui::TextDisabled("%s", embeddedModel.empty() ? look.label : embeddedModel.filename().u8string().c_str());
            ImGui::EndGroup();
            ImGui::SetItemTooltip("%s", GetSourceFile().u8string().c_str());
            if (shaderEditor.IsOpen())
            {
                const auto tab = [this](const char* label, bool source) {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(
                        source == sourceVisible ? ImGuiCol_Header : ImGuiCol_Button));
                    if (ImGui::Button(label)) { sourceVisible = source; }
                    ImGui::PopStyleColor();
                };
                tab("Source", true);
                ImGui::SameLine();
                tab("Parameters", false);
                if (sourceVisible)
                {
                    const auto& style = ImGui::GetStyle();
                    const float width = ImGui::CalcTextSize("Expand").x + 2.f * style.FramePadding.x;
                    const float x = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - width;
                    if (ImGui::GetItemRectMax().x + style.ItemSpacing.x + width <=
                        ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x) { ImGui::SameLine(x); }
                    if (ImGui::Button("Expand")) { ImGui::OpenPopup("###ExpandedShader"); }
                    ImGui::SetItemTooltip("Edit in a larger window");
                }
            }
            if (operation != AssetOperation::None && !IsShaderSourceVisible())
            {
                const char* label = operation == AssetOperation::AssignShader ? "Apply to all slots" :
                    operation == AssetOperation::AddMesh ? "Add to scene" :
                    operation == AssetOperation::OpenAnimation ? "Open in Animation Editor" : "Open scene";
                if (ImGui::Button(label, {-1.0f, 0.0f})) { request = {operation, file}; }
                if (operation == AssetOperation::AssignShader)
                {
                    ImGui::SetItemTooltip("Apply to each used slot. Changing shaders clears local shader parameters.");
                }
                else if (operation == AssetOperation::OpenAnimation)
                {
                    ImGui::SetItemTooltip("Play this clip on a compatible character and scrub its timeline frame by frame.");
                }
            }
            ImGui::Separator();

            const bool image = original && original->Data();
            if (IsShaderSourceVisible())
            {
                ShaderSourceEditor::Action action = ShaderSourceEditor::Action::None;
                if (ImGui::IsPopupOpen("###ExpandedShader"))
                {
                    const auto& viewport = *ImGui::GetWindowViewport();
                    ImGui::SetNextWindowPos(viewport.GetCenter(), ImGuiCond_Appearing, {.5f, .5f});
                    ImGui::SetNextWindowSize({viewport.WorkSize.x * .84f, viewport.WorkSize.y * .84f}, ImGuiCond_Appearing);
                    bool expanded = true;
                    if (ImGui::BeginPopupModal((assetName + "###ExpandedShader").c_str(), &expanded,
                        ImGuiWindowFlags_NoSavedSettings | (shaderEditor.IsModified() ? ImGuiWindowFlags_UnsavedDocument : 0)))
                    {
                        action = shaderEditor.Draw(saveShortcut);
                        ImGui::EndPopup();
                    }
                }
                else { action = shaderEditor.Draw(saveShortcut); }
                if (action == ShaderSourceEditor::Action::Save) { request = {AssetOperation::SaveShader, file}; }
                if (action == ShaderSourceEditor::Action::Reload) { shaderEditor.Reload(); RefreshShader(); }
            }
            else if (image || modelScene)
            {
                ImGui::PushTextWrapPos(0.f);
                ImGui::TextDisabled("%s", details.c_str());
                ImGui::PopTextWrapPos();
                if (image) { DrawTexture(); }
                else { DrawModel(); }
            }
            else
            {
                const ImGuiWindowFlags flags = wrapText ? ImGuiWindowFlags_None : ImGuiWindowFlags_HorizontalScrollbar;
                if (ImGui::BeginChild("##Document", {0, 0}, ImGuiChildFlags_None, flags))
                {
                    if (!details.empty())
                    {
                        if (wrapText) { ImGui::PushTextWrapPos(0); }
                        ImGui::TextUnformatted(details.data(), details.data() + details.size());
                        if (wrapText) { ImGui::PopTextWrapPos(); }
                    }
                    if (material || IsShaderKind(kind)) { DrawParameters(thumbnails, reveal); }
                }
                ImGui::EndChild();
            }
        }
        ImGui::End();
        return request;
    }
}
