#pragma once
#include <filesystem>
#include "Rendering/Shader/Shader.h"
#include <string_view>

namespace MIKU::AssetFileExtensions
{
    inline constexpr char Map[] = ".map";
    inline constexpr char Animation[] = ".anim";
    inline constexpr char Skeleton[] = ".skeleton";
    inline constexpr char Shader[] = ".shader";
    inline constexpr char ShaderSource[] = ".hlsl";
    inline constexpr char ShaderInclude[] = ".hlsli";
    inline constexpr char ShaderBytecode[] = ".dxil";
    inline constexpr char Gltf[] = ".gltf";
    inline constexpr char Glb[] = ".glb";
    inline constexpr char Fbx[] = ".fbx";
    inline constexpr char Json[] = ".json";
    inline constexpr char Dds[] = ".dds";
    inline constexpr char Buffer[] = ".buffer";
    inline constexpr char MmdModel[] = ".pmx";
    inline constexpr char MmdMotion[] = ".vmd";
    inline constexpr const char* MeshExtensions[] = {Gltf, Glb, Json};
    inline constexpr const char* TextureExtensions[] = {".png", ".jpg", ".jpeg", ".tga", Dds};

    // Keys from scene files use UTF-8; only the ASCII suffix is case-insensitive.
    inline bool Equals(std::string_view extension, std::string_view lower)
    {
        if (extension.size() != lower.size()) { return false; }
        for (std::size_t i = 0; i < lower.size(); ++i)
        {
            const char c = extension[i];
            if ((c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c) != lower[i]) { return false; }
        }
        return true;
    }

    inline std::string Extension(const std::filesystem::path& path)
    {
        std::string extension = path.extension().u8string();
        for (auto& c : extension) { if (c >= 'A' && c <= 'Z') { c = char(c - 'A' + 'a'); } }
        return extension;
    }

    inline bool IsGltf(std::string_view ext) { return Equals(ext, Gltf) || Equals(ext, Glb); }
    inline bool IsTexture(std::string_view ext)
    {
        for (const auto* candidate : TextureExtensions) { if (Equals(ext, candidate)) { return true; } }
        return false;
    }
    bool IsMeshAssetFile(const std::filesystem::path& file);

    inline bool IsMap(std::string_view ext) { return Equals(ext, Map); }
    inline bool IsShaderDescriptor(std::string_view ext) { return Equals(ext, Shader); }
    inline bool IsShader(std::string_view ext) { return IsShaderDescriptor(ext) || Equals(ext, ShaderSource); }

    // A descriptor may own HLSL source which is not itself a draggable shader asset.
    bool IsShaderAssetFile(const std::filesystem::path& path, ShaderTarget* target = nullptr);
    std::filesystem::path DescriptorShaderSource(const std::filesystem::path& descriptor);
}
