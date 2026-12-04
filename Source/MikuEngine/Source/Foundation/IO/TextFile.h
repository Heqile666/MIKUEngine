#pragma once
#include <filesystem>
#include <string>

namespace MIKU
{
    bool WriteTextFileAtomically(const std::filesystem::path& destination, const std::string& bytes,
                                 std::string* diagnostic = nullptr);
}
