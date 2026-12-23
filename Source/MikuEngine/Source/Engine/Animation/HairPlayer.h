#pragma once
#include "MeshSkinning.h"
#include "SecondaryMotion.h"
#include <filesystem>
#include <memory>

namespace MIKU
{
    class HairObstacles;
    struct HairStatus
    {
        std::string message;
        std::filesystem::path cache;
        unsigned chains = 0, joints = 0, frames = 0, completed = 0, replacedTracks = 0;
        bool baking = false, ready = false;
    };

    class HairPlayer
    {
    public:
        HairPlayer();
        ~HairPlayer();
        void Bind(const MotionRig& rig, const MeshSkinning& skin, const HairSettings& settings,
                  std::shared_ptr<const CompiledAnimation> clip, const std::map<std::string,glm::vec3>& edits,
                  const std::vector<std::uint32_t>& replaced, const std::filesystem::path& root, bool loop);
        void Step(const MotionRig& rig, const MeshSkinning& skin, const std::vector<glm::mat4>& globals,
                  const glm::mat4& world, float dt, unsigned limit, std::vector<BonePose>& offsets,
                  SecondaryMotionDebug* debug, HairObstacles* objects=nullptr, float begin=0.f, float end=1.f,
                  float sampleDt=0.f);
        HairStatus Status();
        void Poll();
        std::uint64_t Sample(float seconds);
        void Apply(std::vector<BonePose>& local) const;
    private:
        struct Data;
        std::unique_ptr<Data> data;
    };
}
