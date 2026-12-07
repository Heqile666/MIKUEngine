#pragma once
#include "Framework/UI/EditorIcons.h"
#include <filesystem>
#include <string>

namespace MIKU
{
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
}
