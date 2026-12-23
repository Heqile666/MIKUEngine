#pragma once
#include "Framework/UI/EditorIcons.h"
#include <filesystem>

namespace MIKU
{
    enum class ShaderTarget;
    enum class PostProcessStage;
    const char* GetPostProcessStageLabel(PostProcessStage stage);
    void DrawPostProcessStagePicker(PostProcessStage& current, bool requiresToneMapper);
    enum class AssetFileKind { Folder, Mesh, FbxSource, Texture, Buffer, Material, Shader, Map, Json, Text, File, Animation, MmdMotion, Skeleton,
        PostProcessShader, PostProcessMaterial, AudioLibrary, Wave, SecondaryMotion };

    constexpr bool IsMaterialKind(AssetFileKind kind)
    {
        return kind == AssetFileKind::Material || kind == AssetFileKind::PostProcessMaterial;
    }

    constexpr bool IsResourceKind(AssetFileKind kind)
    {
        return kind == AssetFileKind::Texture || kind == AssetFileKind::Buffer;
    }

    constexpr bool HasMeshPreview(AssetFileKind kind)
    {
        return kind == AssetFileKind::Mesh || kind == AssetFileKind::FbxSource;
    }

    AssetFileKind ShaderFileKind(ShaderTarget target);
    constexpr bool IsShaderKind(AssetFileKind kind)
    {
        return kind == AssetFileKind::Shader || kind == AssetFileKind::PostProcessShader;
    }

    AssetFileKind GetAssetFileKind(const std::filesystem::path& path);
    struct AssetAppearance
    {
        const char* label;
        EditorIcons::Icon icon;
        ImU32 color;
    };
    AssetAppearance GetAssetAppearance(AssetFileKind kind);
}
