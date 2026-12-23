#pragma once
#include "Engine/Animation/SecondaryMotionBinding.h"
#include "Engine/Animation/SecondaryMotionSolver.h"
#include "Engine/Animation/AnimationClip.h"
#include "Engine/Animation/GarmentPlayer.h"
#include "Engine/Animation/HairPlayer.h"
#include "Engine/Animation/FittedTissue.h"
#include <map>

namespace MIKU
{
    struct SecondaryMotionInstance
    {
        SecondaryMotionSettings settings;
        SecondaryMotionBinding binding;
        SecondaryMotionSolver solver;
        FittedTissue fitted;
        std::uint32_t boundOutline = UINT32_MAX;
        SkirtMotionSolver skirtSolver;
        GarmentPlayer garment;
        HairPlayer hair;
        bool loop = false;
        SecondaryMotionDebug debug;
        std::string meshKey, clipKey;
        std::shared_ptr<const CompiledAnimation> clip;
        AnimationSampler sampler;
        std::map<std::string, glm::vec3> adjustments;
        std::vector<glm::mat4> globals, cleanGlobals;
        std::vector<BonePose> sampled, offsets, finalPose;
        glm::mat4 transform{1.f};
        std::uint64_t revision = 0, epoch = 0;
        double remainder = 0;
        float sampleTime = 0, fade = 0, nearBlend = 0;
        bool seeded = false, suspended = false, trainSeeded = false;
    };
}
