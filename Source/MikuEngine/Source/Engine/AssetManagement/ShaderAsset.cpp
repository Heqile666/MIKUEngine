#include "mikupch.h"
#include "ShaderAsset.h"
#include "AssetFileExtensions.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Foundation/Log/Log.h"

namespace MIKU
{
    std::optional<ShaderAsset> ShaderAsset::Load(const std::filesystem::path& file, std::string* error)
    {
        if (error) { error->clear(); }
        if (!AssetFileExtensions::IsShader(file.extension().u8string()))
        {
            Log::Error("Expected a shader source file ending in .hlsl: " + file.u8string(), error);
            return std::nullopt;
        }
        ShaderAsset asset;
        std::error_code ec;
        asset.source = std::filesystem::absolute(file, ec);
        if (ec)
        {
            Log::Error("Cannot resolve shader path: " + file.u8string(), error);
            return std::nullopt;
        }
        const auto project = ProjectDescriptor::FindOwner(asset.source);
        const auto& root = project ? project->contentDirectory : asset.source.parent_path();
        if (!LoadHlslSource(asset.source, root, asset.hlsl, asset.layout, error)) { return std::nullopt; }
        asset.target = asset.hlsl.target;
        return asset;
    }
}
