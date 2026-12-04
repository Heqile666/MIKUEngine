#include "MotionBaker.h"
#include <Saba/Model/MMD/MMDModel.h>
#include <Saba/Model/MMD/VMDAnimation.h>
#include <Saba/Model/MMD/VMDFile.h>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <set>

namespace mmdtool
{
    namespace
    {
        constexpr unsigned MotionFrameRate = 30;

        struct Key
        {
            glm::vec3 translation{0.f};
            glm::quat rotation{1.f, 0.f, 0.f, 0.f};
        };

        bool SameTransform(const Key& a, const Key& b)
        {
            return glm::length(a.translation - b.translation) < 1e-6f &&
                   std::min(glm::length(a.rotation - b.rotation), glm::length(a.rotation + b.rotation)) < 1e-5f;
        }

        struct SampledTrack
        {
            std::vector<std::pair<unsigned, Key>> keys;
            bool differsFromBind = false;

            void Append(unsigned sample, Key key)
            {
                differsFromBind |= !SameTransform(Key{}, key);
                if (!keys.empty())
                {
                    const Key last = keys.back().second;
                    if (SameTransform(last, key)) { return; }
                    // Include the end of a hold so interpolation starts where motion actually resumes.
                    if (keys.back().first + 1 < sample) { keys.emplace_back(sample - 1, last); }
                    if (glm::dot(last.rotation, key.rotation) < 0.f) { key.rotation = -key.rotation; }
                }
                keys.emplace_back(sample, key);
            }
        };
    }

    bool PrepareMotion(saba::VMDFile& motion, saba::MMDModel& model, std::uint32_t& lastFrame)
    {
        std::map<std::string, std::set<std::uint32_t>> channels;
        for (saba::VMDMotion& key : motion.m_motions)
        {
            const std::string name = key.m_boneName.ToUtf8String();
            if (!model.GetNodeManager()->GetMMDNode(name)) { continue; }
            const float length = glm::length(key.m_quaternion);
            if (!std::isfinite(length) || length < 1e-6f || !std::isfinite(glm::length(key.m_translate)) ||
                std::any_of(key.m_interpolation.begin(), key.m_interpolation.begin() + 16,
                            [](std::uint8_t value) { return value > 127; }))
            { std::cerr << "Invalid VMD bone key on " << name << '\n'; return false; }
            key.m_quaternion = glm::normalize(key.m_quaternion);
            if (!channels[name].insert(key.m_frame).second)
            { std::cerr << "Duplicate VMD bone/time on " << name << '\n'; return false; }
            lastFrame = std::max(lastFrame, key.m_frame);
        }
        if (channels.empty()) { std::cerr << "The VMD contains no bone tracks matching the PMX.\n"; return false; }
        for (const saba::VMDIk& key : motion.m_iks)
        {
            for (const saba::VMDIkInfo& ik : key.m_ikInfos)
            {
                if (model.GetIKManager()->GetMMDIKSolver(ik.m_name.ToUtf8String()))
                { lastFrame = std::max(lastFrame, key.m_frame); break; }
            }
        }
        std::cout << channels.size() << " matched VMD bone tracks, " << motion.m_iks.size() << " IK switch keys.\n";
        if (!motion.m_morphs.empty() || !motion.m_cameras.empty() || !motion.m_lights.empty())
        { std::cout << "The clip contains skeletal motion only; camera, light and morph tracks are omitted.\n"; }
        return true;
    }

    bool BakeMotion(saba::MMDModel& model, saba::VMDAnimation& animation, const TargetSkeleton& target,
                    std::uint32_t lastFrame, unsigned sampleRate, std::uint64_t maxJointSamples, nlohmann::json& clip)
    {
        if (sampleRate != 30 && sampleRate != 60 && sampleRate != 120)
        { std::cerr << "Supported MMD bake rates are 30, 60 and 120 Hz.\n"; return false; }
        const unsigned samplesPerFrame = sampleRate / MotionFrameRate;
        // Every whole sample must remain representable on Saba's floating-point clock.
        if (lastFrame >= (1u << 24) / samplesPerFrame)
        { std::cerr << "Motion range exceeds floating point precision at the requested sample rate.\n"; return false; }
        const unsigned lastSample = lastFrame * samplesPerFrame;
        const std::uint64_t jointSamples = std::uint64_t(lastSample + 1) * model.GetNodeManager()->GetNodeCount();
        if (jointSamples > maxJointSamples)
        {
            std::cerr << "Motion requires " << jointSamples << " joint samples. Current --max-joint-samples is "
                      << maxJointSamples << ".\n";
            return false;
        }
        model.InitializeAnimation();
        std::vector<SampledTrack> tracks(target.bones.size());
        for (unsigned sample = 0; sample <= lastSample; ++sample)
        {
            model.BeginAnimation();
            animation.Evaluate(static_cast<float>(sample) / samplesPerFrame);
            model.UpdateNodeAnimation(false);
            model.UpdateNodeAnimation(true);
            model.EndAnimation();
            for (std::size_t index = 0; index < target.bones.size(); ++index)
            {
                const TargetBone& joint = target.bones[index];
                glm::mat4 local = joint.source->GetGlobalTransform();
                if (joint.sourceParent) { local = glm::inverse(joint.sourceParent->GetGlobalTransform()) * local; }
                // Saba already converts PMX/VMD into glTF's right-handed axes.
                local[3] = glm::vec4(glm::vec3(local[3]) * target.unitScale, 1.f);
                const glm::mat4 delta = joint.inverseLocalBind * local;
                Key key{glm::vec3(delta[3]), glm::normalize(glm::quat_cast(glm::mat3(delta)))};
                if (!std::isfinite(glm::length(key.translation)) || !std::isfinite(glm::length(key.rotation)))
                { std::cerr << "Invalid solved transform on " << joint.name << " at sample " << sample << '\n'; return false; }
                tracks[index].Append(sample, key);
            }
        }
        // A one-frame pose is a playable held clip.
        clip = {{"version", 2}, {"duration", std::max(1u, lastFrame) / static_cast<double>(MotionFrameRate)},
                {"sourceFrameRate", MotionFrameRate}, {"sampleRate", sampleRate},
                {"constraintsBaked", true}, {"tracks", nlohmann::json::array()}};
        for (std::size_t index = 0; index < tracks.size(); ++index)
        {
            if (!tracks[index].differsFromBind) { continue; }
            nlohmann::json keys = nlohmann::json::array();
            for (const std::pair<unsigned, Key>& sample : tracks[index].keys)
            {
                const Key& key = sample.second;
                keys.push_back({{"time", sample.first / static_cast<double>(sampleRate)},
                    {"translation", {key.translation.x, key.translation.y, key.translation.z}},
                    {"rotation", {key.rotation.x, key.rotation.y, key.rotation.z, key.rotation.w}}});
            }
            clip["tracks"].push_back({{"bone", target.bones[index].name}, {"keys", std::move(keys)}});
        }
        if (clip["tracks"].empty())
        {
            // A rest-pose motion is valid; represent one identity track for the runtime.
            clip["tracks"].push_back({{"bone", target.bones.front().name}, {"keys", {{{"time", 0},
                {"translation", {0, 0, 0}}, {"rotation", {0, 0, 0, 1}}}}}});
        }
        return true;
    }
}
