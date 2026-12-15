#include "AssetFileKind.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/Project/ProjectDescriptor.h"
#include <algorithm>

namespace MIKU
{
    AssetFileKind ShaderFileKind(ShaderTarget target)
    {
        switch (target)
        {
        case ShaderTarget::Surface: return AssetFileKind::Shader;
        case ShaderTarget::PostProcess: return AssetFileKind::PostProcessShader;
        case ShaderTarget::SceneLighting: return AssetFileKind::LightingShader;
        case ShaderTarget::ShadingMask: return AssetFileKind::ShadingMaskShader;
        }
        return AssetFileKind::File;
    }

    AssetFileKind GetAssetFileKind(const std::filesystem::path& path)
    {
        const std::string extension = AssetFileExtensions::Extension(path);
        if (AssetFileExtensions::IsTexture(extension)) { return AssetFileKind::Texture; }
        if (extension == AssetFileExtensions::Buffer) { return AssetFileKind::Buffer; }
        if (extension == AssetFileExtensions::Fbx) { return AssetFileKind::FbxSource; }
        if (AssetFileExtensions::IsMeshAssetFile(path)) { return AssetFileKind::Mesh; }
        if (AssetFileExtensions::IsMap(extension)) { return AssetFileKind::Map; }
        if (extension == AssetFileExtensions::Animation) { return AssetFileKind::Animation; }
        if (extension == AssetFileExtensions::Skeleton) { return AssetFileKind::Skeleton; }
        if (extension == AssetFileExtensions::MmdMotion) { return AssetFileKind::MmdMotion; }
        ShaderTarget target;
        if (AssetFileExtensions::IsShaderAssetFile(path, &target))
        {
            return ShaderFileKind(target);
        }
        if (extension == AssetFileExtensions::Json || ProjectDescriptor::IsProjectFile(path)) { return AssetFileKind::Json; }
        if (extension == ".txt" || extension == ".md" || extension == AssetFileExtensions::ShaderSource || extension == AssetFileExtensions::ShaderInclude)
        { return AssetFileKind::Text; }
        return AssetFileKind::File;
    }

    bool IsBrowserPathVisible(const std::filesystem::path& relative)
    {
        // Generated includes remain in the asset dependency graph, but never in browser navigation or search.
        return std::none_of(relative.begin(), relative.end(), [](const std::filesystem::path& component) {
            return AssetFileExtensions::Equals(component.u8string(), "generated");
        });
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
        case AssetFileKind::FbxSource: return {"FBX source", Icon::Mesh, IM_COL32(130, 197, 241, 255)};
        case AssetFileKind::Mesh:    return {"Mesh", Icon::Mesh, IM_COL32(130, 197, 241, 255)};
        case AssetFileKind::Animation: return {"Animation", Icon::SkeletalMesh, IM_COL32(122, 205, 164, 255)};
        case AssetFileKind::Skeleton: return {"Skeleton", Icon::SkeletalMesh, IM_COL32(130, 197, 241, 255)};
        case AssetFileKind::MmdMotion: return {"MMD motion", Icon::SkeletalMesh, IM_COL32(102, 176, 168, 255)};
        case AssetFileKind::Shader:  return {"Shader", Icon::Layers, IM_COL32(215, 152, 224, 255)};
        case AssetFileKind::PostProcessShader: return {"Post Process", Icon::Layers, IM_COL32(157, 170, 241, 255)};
        case AssetFileKind::LightingShader: return {"Lighting", Icon::Layers, IM_COL32(231, 194, 128, 255)};
        case AssetFileKind::ShadingMaskShader: return {"Shading Mask", Icon::Layers, IM_COL32(153, 192, 210, 255)};
        case AssetFileKind::Buffer:  return {"Buffer", Icon::File, IM_COL32(132, 189, 222, 255)};
        case AssetFileKind::Texture: return {"Texture", Icon::Texture, IM_COL32(133, 203, 168, 255)};
        case AssetFileKind::Map:   return {"Map", Icon::Scene, IM_COL32(148, 202, 227, 255)};
        case AssetFileKind::Json:    return {"JSON", Icon::Layers, IM_COL32(186, 170, 226, 255)};
        case AssetFileKind::Text:    return {"Document", Icon::File, IM_COL32(204, 187, 174, 255)};
        default:                    return {"File", Icon::File, IM_COL32(174, 184, 198, 255)};
        }
    }
}
