#pragma once
#include "Engine/Project/ProjectDescriptor.h"

namespace MIKU
{
    bool GetNewProjectPath(const std::filesystem::path& location, const std::filesystem::path& name,
                           std::filesystem::path& descriptor, std::string& error);
    // Create a new directory beside the chosen name: Location/Name/Name.project.
    std::optional<ProjectDescriptor> CreateBlankProject(const std::filesystem::path& chosenFile,
        const std::filesystem::path& starterShaders, std::string* error = nullptr);
}
