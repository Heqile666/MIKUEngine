#pragma once
#include "AssetFileKind.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Rendering/Material/ShaderParameters.h"
#include "Framework/UI/TextureThumbnail.h"
#include <array>
#include <filesystem>
#include <string>
#include <vector>
#include <imgui.h>

namespace MIKU
{
    class EditorImages;
    class RenderSystem;
    class AssetPreviewScene;

    enum class AssetOperation { None, AddMesh, AssignShader, OpenScene, OpenAnimation };

    struct AssetRequest
    {
        AssetOperation operation = AssetOperation::None;
        std::filesystem::path file;
    };

    class AssetPreview
    {
    public:
        AssetPreview(EditorImages& images, RenderSystem& renderSystem);
        ~AssetPreview();
        void Open(const std::filesystem::path& path, AssetFileKind fileKind, bool focusViewer = true);
        void OpenEmbeddedTexture(const TextureThumbnailSource& source, const std::filesystem::path& model);
        void Clear();
        void Show() { open = true; focus = true; }
        bool IsOpen() const { return open; }
        const std::filesystem::path& GetFile() const { return file; }
        const std::filesystem::path& GetSourceFile() const { return embeddedModel.empty() ? file : embeddedModel; }
        AssetRequest Draw(const TextureThumbnailLookup& thumbnails, const AssetReveal& reveal);

    private:
        void SetTexturePreview(std::unique_ptr<DecodedImage> image);
        void LoadJson();
        void LoadText();
        void DrawModel();
        void DrawTexture();
        void DrawShaderDefaults(const TextureThumbnailLookup& thumbnails, const AssetReveal& reveal);

        EditorImages& images;
        RenderSystem& renderSystem;
        std::unique_ptr<AssetPreviewScene> modelScene;
        std::filesystem::path file;
        std::filesystem::path embeddedModel;
        AssetFileKind kind = AssetFileKind::File;
        std::string details;
        ShaderParameterLayout shaderLayout;
        std::vector<std::pair<std::string, std::filesystem::path>> presetTextures;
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
    };
}
