#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace MIKU
{
    struct ProjectDescriptor
    {
        std::string name;
        std::filesystem::path descriptorPath;
        std::filesystem::path rootDirectory;
        std::filesystem::path contentDirectory;
        std::filesystem::path startupScene;

        static std::optional<ProjectDescriptor> Load(const std::filesystem::path& descriptorFile, std::string* error = nullptr);
        static std::optional<ProjectDescriptor> FindOwner(const std::filesystem::path& contentFile, std::string* error = nullptr);
        // Inspect the directory itself and each direct project under its Projects directory.
        static bool ListProjects(const std::filesystem::path& root, std::vector<std::filesystem::path>& projects,
                                 std::string* error = nullptr);
        static std::optional<ProjectDescriptor> Discover(const std::filesystem::path& root, std::string* error = nullptr);
    };
}
