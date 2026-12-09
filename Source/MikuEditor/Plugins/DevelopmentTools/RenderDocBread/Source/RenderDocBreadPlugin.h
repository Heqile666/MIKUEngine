#pragma once
#include <filesystem>
#include <string>

namespace MIKU::RenderDocBreadPlugin
{
    // Before device creation: adopt an attached debugger, or load it only on explicit request.
    void Initialize(const std::filesystem::path& executableDirectory, bool enableCapture = false);
    bool Open(std::string& error);
    bool LaunchStandalone(const std::filesystem::path& executableDirectory, std::string& error);
}
