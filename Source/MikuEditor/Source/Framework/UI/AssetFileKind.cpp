#include "AssetFileKind.h"
#include "Rendering/Renderer/View/ViewPostProcess.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/Project/ProjectDescriptor.h"

namespace MIKU
{
    const char* GetPostProcessStageLabel(PostProcessStage stage)
    {
        switch (stage)
        {
        case PostProcessStage::BeforeBloom: return "Before bloom";
        case PostProcessStage::BeforeTonemapping: return "Before tone mapping";
        case PostProcessStage::ReplacingTonemapper: return "Replace tone mapper";
        case PostProcessStage::AfterTonemapping: return "After tone mapping";
        }
        return "Unknown";
    }

    void DrawPostProcessStagePicker(PostProcessStage& current, bool requiresToneMapper)
    {
        if (requiresToneMapper)
        {
            current = PostProcessStage::ReplacingTonemapper;
            ImGui::TextUnformatted(GetPostProcessStageLabel(current));
            ImGui::SetItemTooltip("This shader requires the tone mapper stage.");
            return;
        }
        if (!ImGui::BeginCombo("##PostProcessStage", GetPostProcessStageLabel(current))) { return; }
        for (const auto stage : {PostProcessStage::BeforeBloom, PostProcessStage::BeforeTonemapping,
                                 PostProcessStage::ReplacingTonemapper, PostProcessStage::AfterTonemapping})
        {
            if (ImGui::Selectable(GetPostProcessStageLabel(stage), current == stage)) { current = stage; }
        }
        ImGui::EndCombo();
    }

    AssetFileKind ShaderFileKind(ShaderTarget target)
    {
        switch (target)
        {
        case ShaderTarget::Surface: return AssetFileKind::Shader;
        case ShaderTarget::PostProcess: return AssetFileKind::PostProcessShader;
        // Engine lighting passes are not assignable project assets. Keep source files readable.
        case ShaderTarget::SceneLighting:
        case ShaderTarget::ShadingMask: return AssetFileKind::Text;
        }
        return AssetFileKind::File;
    }

    AssetFileKind GetAssetFileKind(const std::filesystem::path& path)
    {
        const std::string extension = AssetFileExtensions::Extension(path);
        if (AssetFileExtensions::IsTexture(extension)) { return AssetFileKind::Texture; }
        if (extension == AssetFileExtensions::Material)
        {
            std::ifstream input(path);
            const auto data = nlohmann::json::parse(input, nullptr, false);
            return data.contains("domain") && data["domain"] == "PostProcess" ?
                AssetFileKind::PostProcessMaterial : AssetFileKind::Material;
        }
        if (extension == AssetFileExtensions::Buffer) { return AssetFileKind::Buffer; }
        if (extension == AssetFileExtensions::Fbx) { return AssetFileKind::FbxSource; }
        if (AssetFileExtensions::IsMeshAssetFile(path)) { return AssetFileKind::Mesh; }
        if (AssetFileExtensions::IsMap(extension)) { return AssetFileKind::Map; }
        if (extension == AssetFileExtensions::AudioLibrary) { return AssetFileKind::AudioLibrary; }
        if (extension == AssetFileExtensions::Wave) { return AssetFileKind::Wave; }
        if (extension == AssetFileExtensions::Animation) { return AssetFileKind::Animation; }
        if (extension == AssetFileExtensions::SecondaryMotion) { return AssetFileKind::SecondaryMotion; }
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

    AssetAppearance GetAssetAppearance(AssetFileKind kind)
    {
        using EditorIcons::Icon;
        switch (kind)
        {
        case AssetFileKind::Folder:  return {"Folder", Icon::Folder, IM_COL32(223, 192, 128, 255)};
        case AssetFileKind::FbxSource: return {"FBX source", Icon::Mesh, IM_COL32(130, 197, 241, 255)};
        case AssetFileKind::Mesh:    return {"Mesh", Icon::Mesh, IM_COL32(130, 197, 241, 255)};
        case AssetFileKind::AudioLibrary: return {"Voice Library", Icon::Audio, IM_COL32(131, 202, 191, 255)};
        case AssetFileKind::Wave: return {"Audio", Icon::Audio, IM_COL32(131, 202, 191, 255)};
        case AssetFileKind::Animation: return {"Animation", Icon::SkeletalMesh, IM_COL32(122, 205, 164, 255)};
        case AssetFileKind::SecondaryMotion: return {"Secondary motion", Icon::SkeletalMesh, IM_COL32(227, 179, 117, 255)};
        case AssetFileKind::Skeleton: return {"Skeleton", Icon::SkeletalMesh, IM_COL32(130, 197, 241, 255)};
        case AssetFileKind::MmdMotion: return {"MMD motion", Icon::SkeletalMesh, IM_COL32(102, 176, 168, 255)};
        case AssetFileKind::PostProcessMaterial: return {"Post Process Material", Icon::Layers, IM_COL32(130, 195, 224, 255)};
        case AssetFileKind::Material: return {"Material", Icon::Layers, IM_COL32(115, 203, 174, 255)};
        case AssetFileKind::Shader:  return {"Shader", Icon::Layers, IM_COL32(215, 152, 224, 255)};
        case AssetFileKind::PostProcessShader: return {"Post Process", Icon::Layers, IM_COL32(157, 170, 241, 255)};
        case AssetFileKind::Buffer:  return {"Buffer", Icon::File, IM_COL32(132, 189, 222, 255)};
        case AssetFileKind::Texture: return {"Texture", Icon::Texture, IM_COL32(133, 203, 168, 255)};
        case AssetFileKind::Map:   return {"Map", Icon::Scene, IM_COL32(148, 202, 227, 255)};
        case AssetFileKind::Json:    return {"JSON", Icon::Layers, IM_COL32(186, 170, 226, 255)};
        case AssetFileKind::Text:    return {"Document", Icon::File, IM_COL32(204, 187, 174, 255)};
        default:                    return {"File", Icon::File, IM_COL32(174, 184, 198, 255)};
        }
    }
}
