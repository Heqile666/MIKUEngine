#pragma once
#include "EditorIcons.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Rendering/Renderer/ShaderParameters.h"
#include "TextureThumbnail.h"
#include <array>
#include <filesystem>
#include <string>
#include <vector>
#include <imgui.h>

namespace MIKU
{
    class ImGuiRenderer;
    class AssetPreviewScene;

    enum class AssetFileKind { Folder, Mesh, Texture, Shader, Scene, Json, Text, File, Animation, MmdMotion, Skeleton };
    AssetFileKind GetAssetFileKind(const std::filesystem::path& path);
    std::string GetShaderDisplayName(const std::filesystem::path& path);
    struct AssetAppearance
    {
        const char* label;
        EditorIcons::Icon icon;
        ImU32 color;
    };
    AssetAppearance GetAssetAppearance(AssetFileKind kind);

    struct CpuThumbnail
    {
        int width = 0, height = 0;
        int originalWidth = 0, originalHeight = 0;
        std::vector<unsigned char> rgba;
        std::string error;
        static CpuThumbnail Load(const std::filesystem::path& file, int maxDimension);
        static CpuThumbnail FromImage(const DecodedImage& image, int maxDimension);
    };

    enum class AssetOperation { None, AddMesh, AssignShader, OpenScene, OpenAnimation };

    struct AssetRequest
    {
        AssetOperation operation = AssetOperation::None;
        std::filesystem::path file;
    };

    class AssetPreview
    {
    public:
        explicit AssetPreview(ImGuiRenderer& renderer);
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

        ImGuiRenderer& renderer;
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
