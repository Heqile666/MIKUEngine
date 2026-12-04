#pragma once
#include <filesystem>
#include <string_view>

namespace MIKU::AssetFileExtensions
{
    inline constexpr char Project[] = ".project";
    inline constexpr char Scene[] = ".scene";
    inline constexpr char Animation[] = ".anim";
    inline constexpr char Skeleton[] = ".skeleton";
    inline constexpr char Shader[] = ".shader";
    inline constexpr char ShaderSource[] = ".hlsl";
    inline constexpr char ShaderInclude[] = ".hlsli";
    inline constexpr char ShaderBytecode[] = ".dxil";
    inline constexpr char LegacyProject[] = ".mikuproject";
    inline constexpr char LegacyScene[] = ".mikuscene";
    inline constexpr char LegacyShader[] = ".mikushader";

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

    inline bool IsProject(std::string_view ext) { return Equals(ext, Project) || Equals(ext, LegacyProject); }
    inline bool IsScene(std::string_view ext) { return Equals(ext, Scene) || Equals(ext, LegacyScene); }
    inline bool IsShaderDescriptor(std::string_view ext) { return Equals(ext, Shader) || Equals(ext, LegacyShader); }
    inline bool IsShader(std::string_view ext) { return IsShaderDescriptor(ext) || Equals(ext, ShaderSource); }

    // A descriptor may own HLSL source which is not itself a draggable shader asset.
    bool IsShaderAssetFile(const std::filesystem::path& path);
    std::filesystem::path DescriptorShaderSource(const std::filesystem::path& descriptor);

    inline std::filesystem::path PreferredForDisplay(const std::filesystem::path& path)
    {
        const std::string ext = path.extension().u8string();
        const char* extension = Equals(ext, LegacyProject) ? Project : Equals(ext, LegacyScene) ? Scene :
                                Equals(ext, LegacyShader) ? Shader : nullptr;
        if (!extension) { return path; }
        std::filesystem::path current = path;
        current.replace_extension(extension);
        std::error_code ec;
        return std::filesystem::is_regular_file(current, ec) ? current : path;
    }

    // Preserve an exact reference first. A migrated shader may have either an older
    // descriptor suffix or a standalone HLSL replacement with the same basename.
    inline std::filesystem::path ResolveForRead(const std::filesystem::path& path)
    {
        const std::string ext = path.extension().u8string();
        if (!Equals(ext, LegacyProject) && !Equals(ext, LegacyScene) && !IsShaderDescriptor(ext)) { return path; }
        std::error_code ec;
        if (std::filesystem::exists(path, ec) || ec) { return path; }
        if (IsShaderDescriptor(ext))
        {
            std::filesystem::path sibling = path;
            sibling.replace_extension(Equals(ext, Shader) ? LegacyShader : Shader);
            if (std::filesystem::is_regular_file(sibling, ec)) { return sibling; }
            sibling.replace_extension(ShaderSource);
            return IsShaderAssetFile(sibling) ? sibling : path;
        }
        return PreferredForDisplay(path);
    }
}
