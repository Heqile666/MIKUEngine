#pragma once
#include "ShaderSourceEditor.h"
#include "Framework/UI/AssetFileKind.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Rendering/Shader/ShaderLayout.h"
#include "Framework/UI/TextureThumbnail.h"
#include <array>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>
#include <imgui.h>

namespace MIKU
{
    class EditorImages;
    class Renderer;
    class AssetPreviewScene;
    class World;
    struct PrimitiveSceneProxy;
    struct Material;

    enum class AssetOperation { None, AddMesh, AssignShader, OpenScene, OpenAnimation, SaveShader };

    struct AssetRequest
    {
        AssetOperation operation = AssetOperation::None;
        std::filesystem::path file;
    };

    class AssetPreview
    {
    public:
        AssetPreview(EditorImages& images, Renderer& renderer);
        ~AssetPreview();
        void Open(const std::filesystem::path& path, AssetFileKind fileKind, bool focusViewer = true);
        void OpenEmbeddedTexture(const TextureThumbnailSource& source, const std::filesystem::path& model);
        TextureThumbnail GetMaterialThumbnail(const std::filesystem::path& root, const std::filesystem::path& path);
        void InvalidateMaterialThumbnails();
        TextureThumbnail GetBatchThumbnail(const PrimitiveSceneProxy& primitive, size_t index,
                                           const World& source);
        void OpenBatch(const std::filesystem::path& model, const PrimitiveSceneProxy& primitive,
                       size_t index, const std::string& section, World& source);
        bool ConsumeSectionEdit() { const bool edited = sectionEdited; sectionEdited = false; return edited; }
        void OpenClothPaint();
        void Clear();
        void Show() { open = true; focus = true; }
        bool IsOpen() const { return open; }
        const std::filesystem::path& GetFile() const { return file; }
        const std::filesystem::path& GetSourceFile() const { return embeddedModel.empty() ? file : embeddedModel; }
        AssetRequest Draw(const TextureThumbnailLookup& thumbnails, const AssetReveal& reveal, ImGuiKeyChord saveShortcut);
        bool IsShaderSourceVisible() const { return open && shaderEditor.IsOpen() && sourceVisible; }
        const ShaderSourceEditor& GetShaderEditor() const { return shaderEditor; }
        bool SaveShader(EditorSceneDocument& document, const std::filesystem::path& path, bool& saved);

    private:
        void SetTexturePreview(std::unique_ptr<DecodedImage> image);
        void LoadJson();
        void LoadText();
        void RefreshShader();
        void DrawModel();
        void DrawTexture();
        void DrawParameters(const TextureThumbnailLookup& thumbnails, const AssetReveal& reveal);

        EditorImages& images;
        Renderer& renderer;
        std::unique_ptr<AssetPreviewScene> modelScene;
        struct MaterialThumbnail;
        std::vector<std::unique_ptr<MaterialThumbnail>> materialThumbnails;
        std::filesystem::path materialRoot;
        struct BatchThumbnail;
        std::vector<std::unique_ptr<BatchThumbnail>> batchThumbnails;
        int lastThumbnailFrame = -1;
        std::filesystem::path file;
        std::filesystem::path embeddedModel;
        AssetFileKind kind = AssetFileKind::File;
        std::string details;
        ShaderParameterLayout shaderLayout;
        ShaderSourceEditor shaderEditor;
        bool sourceVisible = true;
        std::unique_ptr<Material> material;
        ImTextureRef texture;
        std::unique_ptr<DecodedImage> original;
        std::array<int, 7> imageRegion{};
        ImVec2 imageCenter{};
        int channel = 0, zoomIndex = 0;
        float modelZoom = 1.0f;
        float yaw = 0.0f;
        float pitch = 0.0f;
        AssetOperation operation = AssetOperation::None;
        bool open = false;
        bool focus = false;
        bool wrapText = false;
        bool sectionEdited = false;
    };
}
