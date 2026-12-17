#pragma once
#include "Engine/Animation/AnimationClip.h"
#include <atomic>
#include <filesystem>
#include <string>

namespace MIKU
{
    struct MmdImportResult
    {
        AnimationClip clip;
        std::string error;
    };
    struct MmdImportRequest
    {
        std::filesystem::path model, motion, targetMesh;
        std::filesystem::path projectRoot, contentRoot;
        std::uint32_t sampleRate = 60;
    };
    std::filesystem::path FindSourcePmx(const std::filesystem::path& directory, const std::filesystem::path& targetModel);
    bool ReadAnimationFileTime(const std::filesystem::path& file, std::optional<std::filesystem::file_time_type>& stamp, std::string& error);
    bool ResolveMmdReimport(const AnimationClip& clip, const std::filesystem::path& projectRoot,
        const std::filesystem::path& contentRoot, MmdImportRequest& request, std::string& error);
    MmdImportResult ImportMmdMotion(const std::filesystem::path& executable, const MmdImportRequest& request,
        const std::atomic_bool& cancelled);
}
