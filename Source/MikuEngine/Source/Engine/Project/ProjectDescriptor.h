#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace MIKU
{
    struct ProjectDescriptor
    {
        static constexpr char Extension[] = ".project";
        static constexpr char LegacyExtension[] = ".mikuproject";
        static bool IsProjectFile(const std::filesystem::path& path);
        static std::filesystem::path PreferredPath(const std::filesystem::path& path);

        std::string name;
        std::filesystem::path descriptorPath;
        std::filesystem::path rootDirectory;
        std::filesystem::path contentDirectory;
        std::filesystem::path editorStartupMap;

        // Explicit maps, content lookup and settings only need a valid descriptor and content root.
        static std::optional<ProjectDescriptor> ReadMetadata(const std::filesystem::path& descriptorFile, std::string* error = nullptr);
        // Starting a project without a map override also requires the configured startup map.
        static std::optional<ProjectDescriptor> Load(const std::filesystem::path& descriptorFile, std::string* error = nullptr);
        static std::optional<ProjectDescriptor> FindOwner(const std::filesystem::path& contentFile, std::string* error = nullptr);
        // Inspect the directory itself and each direct project under its Projects directory.
        static bool ListProjects(const std::filesystem::path& root, std::vector<std::filesystem::path>& projects,
                                 std::string* error = nullptr);
        static std::optional<ProjectDescriptor> Discover(const std::filesystem::path& root, std::string* error = nullptr);
    };
}
