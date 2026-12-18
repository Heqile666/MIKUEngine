#pragma once
#include <nlohmann/json.hpp>
#include <filesystem>
#include <fstream>
#include <string_view>

namespace MIKU
{
    // The character importer emits the complete metadata on the first line,
    // ending with the opening bracket of the track array. A hand-authored or
    // reformatted file can always be read through the regular JSON loader.
    inline bool TryReadAnimationHeader(const std::filesystem::path& file, nlohmann::json& header)
    {
        std::ifstream input(file, std::ios::binary);
        char line[2048];
        if (!input.getline(line, sizeof(line))) { return false; }
        constexpr std::string_view suffix = R"("tracks":[)";
        std::string prefix(line);
        if (prefix.size() < suffix.size() || prefix.compare(prefix.size() - suffix.size(), suffix.size(), suffix)) { return false; }
        header = nlohmann::json::parse(prefix + "]}", nullptr, false);
        return header.is_object() && header.contains("skeleton") && header["skeleton"].is_string();
    }
}
