#pragma once
#include "TargetSkeleton.h"
#include <nlohmann/json.hpp>

namespace saba { struct VMDFile; class VMDAnimation; }

namespace mmdtool
{
    bool PrepareMotion(saba::VMDFile& motion, saba::MMDModel& model, std::uint32_t& lastFrame);
    bool BakeMotion(saba::MMDModel& model, saba::VMDAnimation& animation, const TargetSkeleton& target,
                    std::uint32_t lastFrame, unsigned sampleRate, std::uint64_t maxJointSamples, nlohmann::json& clip);
}
