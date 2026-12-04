#pragma once
#include <filesystem>
#include <string>
#include <vector>
#include <ozz/animation/runtime/animation.h>
#include <ozz/base/memory/unique_ptr.h>

namespace MIKU
{
    struct AnimationClip;
    namespace AnimationDerivedData
    {
        std::string Key(const AnimationClip& clip, const std::vector<std::string>& jointNames);
        ozz::unique_ptr<ozz::animation::Animation> Read(const std::filesystem::path& file,
            const std::string& key, const AnimationClip& source);
        void Write(const std::filesystem::path& file, const std::string& key, const ozz::animation::Animation& compiled);
    }
}
