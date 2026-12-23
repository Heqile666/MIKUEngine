#pragma once
#include "GarmentData.h"
#include "SecondaryMotion.h"
#include <filesystem>
#include <map>
#include <memory>

namespace MIKU
{
    struct MeshAsset;
    struct SkeletalMeshPose;
    struct ClothProperties;
    class CompiledAnimation;
    class GarmentBinding;

    struct GarmentStatus
    {
        std::string message;
        std::filesystem::path cache;
        unsigned vertices = 0, triangles = 0, bodyTriangles = 0, frames = 0, completed = 0;
        unsigned replacedClothTracks = 0;
        bool baking = false, ready = false;
        GarmentStats stats;
        double stepMs = 0.;
        float peakMm = 0.f;
    };

    // Per motion source. GPU state and bake jobs never belong to the shared mesh asset.
    class GarmentPlayer
    {
    public:
        GarmentPlayer();
        ~GarmentPlayer();
        void Bind(std::shared_ptr<const GarmentBinding> binding, const MeshAsset& mesh,
                  const SecondaryMotionSettings& settings, const ClothProperties& material,
                  std::shared_ptr<const CompiledAnimation> clip,
                  const std::map<std::string, glm::vec3>& adjustments, const std::vector<std::uint32_t>& replaced,
                  const std::filesystem::path& cacheRoot, bool loop);
        void Step(const std::vector<glm::mat4>& globals, const glm::mat4& transform, float dt,
                  bool publish = true, const std::vector<MotionTouch>& touches = {});
        void Apply(SkeletalMeshPose& pose, std::vector<std::uint32_t>& changed, float weight) const;
        GarmentStatus Status();
        void Poll();
        bool Ready() const;
        bool Start(std::string& error);
        void Cancel();
        std::uint64_t SampleCache(float seconds);
    private:
        struct Data;
        std::unique_ptr<Data> data;
    };
}
