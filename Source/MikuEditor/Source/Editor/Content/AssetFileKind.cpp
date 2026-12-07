#include "AssetFileKind.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "ProjectContent.h"
#include <algorithm>
#include <cctype>

namespace MIKU
{
    static std::string GetExtension(const std::filesystem::path& file)
    {
        std::string extension = file.extension().u8string();
        std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) { return char(std::tolower(c)); });
        return extension;
    }

    AssetFileKind GetAssetFileKind(const std::filesystem::path& path)
    {
        const std::string extension = GetExtension(path);
        if (extension == ".png" || extension == ".tga" || extension == ".jpg" || extension == ".jpeg") { return AssetFileKind::Texture; }
        if (extension == ".fbx" || IsGltf(extension)) { return AssetFileKind::Mesh; }
        if (AssetFileExtensions::IsScene(extension)) { return AssetFileKind::Scene; }
        if (extension == AssetFileExtensions::Animation) { return AssetFileKind::Animation; }
        if (extension == AssetFileExtensions::Skeleton) { return AssetFileKind::Skeleton; }
        if (extension == ".vmd") { return AssetFileKind::MmdMotion; }
        if (AssetFileExtensions::IsShaderAssetFile(path)) { return AssetFileKind::Shader; }
        if (extension == ".json" || AssetFileExtensions::IsProject(extension)) { return AssetFileKind::Json; }
        if (extension == ".txt" || extension == ".md" || extension == AssetFileExtensions::ShaderSource || extension == AssetFileExtensions::ShaderInclude)
        { return AssetFileKind::Text; }
        return AssetFileKind::File;
    }

    std::string GetShaderDisplayName(const std::filesystem::path& path)
    {
        return AssetFileExtensions::IsShader(path.extension().u8string()) ? path.stem().u8string() : path.filename().u8string();
    }

    AssetAppearance GetAssetAppearance(AssetFileKind kind)
    {
        using EditorIcons::Icon;
        switch (kind)
        {
        case AssetFileKind::Folder:  return {"Folder", Icon::Folder, IM_COL32(223, 192, 128, 255)};
        case AssetFileKind::Mesh:    return {"Mesh", Icon::Mesh, IM_COL32(130, 197, 241, 255)};
        case AssetFileKind::Animation: return {"Animation", Icon::SkeletalMesh, IM_COL32(122, 205, 164, 255)};
        case AssetFileKind::Skeleton: return {"Skeleton", Icon::SkeletalMesh, IM_COL32(130, 197, 241, 255)};
        case AssetFileKind::MmdMotion: return {"MMD motion", Icon::SkeletalMesh, IM_COL32(102, 176, 168, 255)};
        case AssetFileKind::Shader:  return {"Shader", Icon::Layers, IM_COL32(215, 152, 224, 255)};
        case AssetFileKind::Texture: return {"Texture", Icon::Texture, IM_COL32(133, 203, 168, 255)};
        case AssetFileKind::Scene:   return {"Scene", Icon::Scene, IM_COL32(148, 202, 227, 255)};
        case AssetFileKind::Json:    return {"JSON", Icon::Layers, IM_COL32(186, 170, 226, 255)};
        case AssetFileKind::Text:    return {"Document", Icon::File, IM_COL32(204, 187, 174, 255)};
        default:                    return {"File", Icon::File, IM_COL32(174, 184, 198, 255)};
        }
    }
}
