#include "mikupch.h"
#include "AssetKey.h"
#include "AssetFileExtensions.h"
#include <algorithm>
#include <string_view>

namespace MIKU
{
    bool IsValidMeshAssetKey(const std::string& key)
    {
        if (key.empty()) { return true; }
        if (key.find_first_of("\\:*?\"<>|") != std::string::npos ||
            std::any_of(key.begin(), key.end(), [](unsigned char c) { return c < 32; })) { return false; }
        std::size_t start = 0;
        while (start < key.size())
        {
            const std::size_t slash = key.find('/', start);
            const std::size_t end = slash == std::string::npos ? key.size() : slash;
            if (end == start || key[end - 1] == '.' || key[end - 1] == ' ') { return false; }
            if (end == key.size()) { return true; }
            start = end + 1;
        }
        return false;
    }

    bool IsValidAnimationAssetKey(const std::string& key)
    {
        if (!IsValidMeshAssetKey(key)) { return false; }
        const std::size_t filename = key.find_last_of('/') + 1;
        const std::size_t dot = key.rfind('.');
        return dot != std::string::npos && dot > filename &&
               AssetFileExtensions::Equals(std::string_view(key).substr(dot), AssetFileExtensions::Animation);
    }

    bool IsValidShaderAssetKey(const std::string& key)
    {
        if (key.empty()) { return true; }
        if (!IsValidMeshAssetKey(key)) { return false; }
        const std::size_t filename = key.find_last_of('/') + 1;
        const std::size_t dot = key.rfind('.');
        return dot != std::string::npos && dot > filename && AssetFileExtensions::IsShader(std::string_view(key).substr(dot));
    }
}
