#include "Engine/Animation/AnimationClip.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Foundation/Mathematics/MathUtility.h"
#include "AssetPreview.h"
#include "Framework/UI/BoneDisplayName.h"
#include "Framework/UI/EditorImages.h"
#include "Framework/Viewport/SkeletonOverlay.h"
#include "Editor/AssetTools/ProjectContent.h"
#include "Framework/UI/EditorTheme.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Engine/AssetManagement/SceneAsset.h"
#include "Engine/AssetManagement/SkeletonAsset.h"
#include "Engine/AssetManagement/ShaderAsset.h"
#include "Rendering/Renderer/Renderer.h"
#include "Engine/World/World.h"
#include "Engine/PreviewScene.h"
#include "Rendering/Renderer/View/SceneView.h"
#include "Rendering/Renderer/Resources/RenderTarget.h"
#include <nlohmann/json.hpp>
#include <glm/common.hpp>
#include <algorithm>
#include <cmath>
#include <map>
#include <cstring>
#include <fstream>
#include <memory>
#include "Foundation/Text/Unicode.h"

namespace MIKU
{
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

        bool LoadBatch(const PrimitiveSceneProxy& primitive, size_t index)
        {
            return batchScene.emplace().SetMeshBatch(primitive, index, center, radius);
        }

        bool Render(RenderTarget& target, uint32 width, uint32 height, float yaw, float pitch, float zoom)
        {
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
                desc.viewMode = static_cast<SceneViewMode>(mode);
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
        Renderer& renderer;
        std::unique_ptr<World> world;
        std::optional<PreviewScene> batchScene;
        glm::vec3 center, previous{};
        glm::mat4 modelToClip{1.f};
        float radius;
        RenderTarget display;
        int previousMode = 0;
        bool dirty = true;
    };

    struct AssetPreview::BatchThumbnail
    {
        uint64 surface, geometry, deformation;
        uint32 section;
        int lastUsed;
        RenderTarget target;
    };

    TextureThumbnail AssetPreview::GetBatchThumbnail(const PrimitiveSceneProxy& primitive, size_t index)
    {
        if (index >= primitive.meshBatches.size()) { return {TextureThumbnail::State::Unavailable}; }
        const auto& batch = primitive.meshBatches[index];
        if (!batch.geometry || !batch.surface) { return {TextureThumbnail::State::Unavailable}; }
        const uint64 deformation = batch.deformation ? batch.deformation->id : 0;
        const int frame = ImGui::GetFrameCount();
        const auto found = std::find_if(batchThumbnails.begin(), batchThumbnails.end(), [&](const auto& entry) {
            return entry->surface == batch.surface->id && entry->geometry == batch.geometry->id &&
                   entry->deformation == deformation && entry->section == batch.sectionIndex;
        });
        BatchThumbnail* thumbnail = nullptr;
        if (found != batchThumbnails.end()) { thumbnail = found->get(); }
        else
        {
            // Generate one visible preview per frame. Keep only its image, never a borrowed scene proxy.
            if (lastThumbnailFrame == frame) { return {}; }
            lastThumbnailFrame = frame;
            thumbnail = batchThumbnails.emplace_back(std::make_unique<BatchThumbnail>()).get();
            thumbnail->surface = batch.surface->id;
            thumbnail->geometry = batch.geometry->id;
            thumbnail->deformation = deformation;
            thumbnail->section = batch.sectionIndex;
            AssetPreviewScene scene(renderer);
            if (scene.LoadBatch(primitive, index) && !scene.Render(thumbnail->target, 160, 160, .15f, .08f, 1.f))
            { thumbnail->target.Reset(); }
        }
        thumbnail->lastUsed = frame;
        if (!thumbnail->target.IsValid()) { return {TextureThumbnail::State::Unavailable}; }
        return {TextureThumbnail::State::Image, images.GetSceneImage(thumbnail->target)};
    }

    void AssetPreview::OpenBatch(const std::filesystem::path& model, const PrimitiveSceneProxy& primitive,
                                 size_t index, const std::string& section)
    {
        auto scene = std::make_unique<AssetPreviewScene>(renderer);
        if (!scene->LoadBatch(primitive, index)) { return; }
        Clear();
        file = model;
        kind = AssetFileKind::Mesh;
        open = focus = true;
        yaw = .15f;
        pitch = .08f;
        modelZoom = 1.f;
        details = fmt::format("Batch #{}  ·  {}\n{} triangles per instance  ·  {} instance{}", index, section,
                              primitive.meshBatches[index].vertexCount / 3, primitive.DrawInstanceCapacity(),
                              primitive.DrawInstanceCapacity() == 1 ? "" : "s");
        modelScene = std::move(scene);
    }

    AssetPreview::AssetPreview(EditorImages& images, Renderer& renderer) : images(images), renderer(renderer) {}

    AssetPreview::~AssetPreview() { Clear(); }

    void AssetPreview::Clear()
    {
        if (texture.GetTexID() != ImTextureID_Invalid) { images.ReleaseImage(texture); }
        modelScene.reset();
        shaderLayout = {};
        file.clear(); details.clear(); texture = {}; original.reset();
        embeddedModel.clear();
        operation = AssetOperation::None;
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
        if (kind == AssetFileKind::Texture) { SetTexturePreview(std::make_unique<DecodedImage>(file)); }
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
        else if (IsShaderKind(kind))
        {
            wrapText = true;
            if (std::optional<ShaderAsset> shader = ShaderAsset::Load(file, &details))
            {
                details = std::string("Shader target: ") + ShaderTargetName(shader->target) +
                          "\nSource: " + shader->source.generic_u8string() + " (" + shader->entry + ")";
                shaderLayout = std::move(shader->layout);
                if (shader->target == ShaderTarget::Surface) { operation = AssetOperation::AssignShader; }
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
        ImGui::SetNextItemWidth(ImGui::GetFontSize()*7);
        ImGui::Combo("##MeshViewMode", &modelScene->mode, "Lit\0Unlit\0Wireframe\0");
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
        { modelScene.reset(); details = "Cannot render the asset preview."; }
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

    void AssetPreview::DrawShaderDefaults(const TextureThumbnailLookup& thumbnails, const AssetReveal& reveal)
    {
        if (shaderLayout.parameters.empty()) { return; }
        ImGui::SeparatorText("Shader defaults");
        if (!ImGui::BeginTable("##ShaderDefaults", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoPadOuterX)) { return; }
        ImGui::TableSetupColumn("Parameter", ImGuiTableColumnFlags_WidthStretch, .44f);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, .56f);
        const auto drawImage = [&](const char* id, const std::filesystem::path& texture)
        {
            const bool builtin = BuiltinShaderResourceType(texture.generic_u8string()).has_value();
            const std::filesystem::path file = builtin ? std::filesystem::path{} : texture;
            const auto label = texture == ShaderDefaultWhiteTexture ? "White" : texture.filename().u8string();
            DrawTextureReference(id, {{file, {}}, file, label, {}}, thumbnails,
                                 reveal, ImGui::GetContentRegionAvail().x);
        };
        for (const ShaderParameter& parameter : shaderLayout.parameters)
        {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted(parameter.GetDisplayName().c_str());
            ImGui::TextDisabled("%s", ShaderParameterTypeName(parameter.defaultValue.type).data());
            ImGui::TableSetColumnIndex(1);
            const ShaderParameterValue& value = parameter.defaultValue;
            if (IsShaderResourceParameter(value.type)) { drawImage(parameter.name.c_str(), std::filesystem::u8path(value.resourceKey)); }
            else
            {
                const std::uint32_t count = ShaderParameterComponents(value.type);
                for (std::uint32_t component = 0; component < count; ++component)
                {
                    if (component) { ImGui::SameLine(); }
                    ImGui::Text("%.3g", value.numbers[component]);
                }
            }
        }
        ImGui::EndTable();
    }

    AssetRequest AssetPreview::Draw(const TextureThumbnailLookup& thumbnails, const AssetReveal& reveal)
    {
        const int frame = ImGui::GetFrameCount();
        batchThumbnails.erase(std::remove_if(batchThumbnails.begin(), batchThumbnails.end(),
            [frame](const auto& entry) { return entry->lastUsed < frame - 1; }), batchThumbnails.end());
        AssetRequest request;
        if (!open) { return request; }
        if (focus) { ImGui::SetNextWindowFocus(); focus = false; }
        ImGui::SetNextWindowSize(ImVec2(440, 410), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Asset Viewer", &open))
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
            const std::string assetName = IsShaderKind(kind) ? GetShaderDisplayName(file) : file.filename().u8string();
            ImGui::TextUnformatted(embeddedModel.empty() ? assetName.c_str() : "Embedded texture");
            ImGui::PopTextWrapPos();
            ImGui::PopFont();
            ImGui::TextDisabled("%s", embeddedModel.empty() ? look.label : embeddedModel.filename().u8string().c_str());
            ImGui::EndGroup();
            ImGui::SetItemTooltip("%s", GetSourceFile().u8string().c_str());
            if (operation != AssetOperation::None)
            {
                const char* label = operation == AssetOperation::AssignShader ? "Apply to all slots" :
                    operation == AssetOperation::AddMesh ? "Add to scene" :
                    operation == AssetOperation::OpenAnimation ? "Open in Animation Editor" : "Open scene";
                if (ImGui::Button(label, {-1.0f, 0.0f})) { request = {operation, file}; }
                if (operation == AssetOperation::AssignShader)
                {
                    ImGui::SetItemTooltip("Replace the shader on every used slot of the selected meshes. Keep each slot's parameters.");
                }
                else if (operation == AssetOperation::OpenAnimation)
                {
                    ImGui::SetItemTooltip("Play this clip on a compatible character and scrub its timeline frame by frame.");
                }
            }
            ImGui::Separator();

            const bool image = original && original->Data();
            if (image || modelScene)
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
                    if (wrapText) { ImGui::PushTextWrapPos(0); }
                    ImGui::TextUnformatted(details.data(), details.data() + details.size());
                    if (wrapText) { ImGui::PopTextWrapPos(); }
                    if (IsShaderKind(kind)) { DrawShaderDefaults(thumbnails, reveal); }
                }
                ImGui::EndChild();
            }
        }
        ImGui::End();
        return request;
    }
}
