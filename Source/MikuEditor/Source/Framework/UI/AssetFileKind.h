#pragma once
#include "Framework/UI/EditorIcons.h"
#include <filesystem>
#include <string>

namespace MIKU
{
    enum class ShaderTarget;
    enum class AssetFileKind { Folder, Mesh, FbxSource, Texture, Buffer, Shader, Map, Json, Text, File, Animation, MmdMotion, Skeleton,
        PostProcessShader, LightingShader, ShadingMaskShader };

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
        return kind == AssetFileKind::Shader || kind == AssetFileKind::PostProcessShader ||
               kind == AssetFileKind::LightingShader || kind == AssetFileKind::ShadingMaskShader;
    }

    AssetFileKind GetAssetFileKind(const std::filesystem::path& path);
    bool IsBrowserPathVisible(const std::filesystem::path& relative);
    std::string GetShaderDisplayName(const std::filesystem::path& path);
    struct AssetAppearance
    {
        const char* label;
        EditorIcons::Icon icon;
        ImU32 color;
    };
    AssetAppearance GetAssetAppearance(AssetFileKind kind);
}
