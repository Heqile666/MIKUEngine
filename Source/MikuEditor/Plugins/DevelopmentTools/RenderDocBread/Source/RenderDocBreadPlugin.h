#pragma once
#include <filesystem>
#include <string>

namespace MIKU::RenderDocBreadPlugin
{
    // Call before creating the editor's first graphics device, including the project browser.
    void Initialize(const std::filesystem::path& executableDirectory);
    bool Open(std::string& error);
    bool LaunchStandalone(const std::filesystem::path& executableDirectory, std::string& error);
}
