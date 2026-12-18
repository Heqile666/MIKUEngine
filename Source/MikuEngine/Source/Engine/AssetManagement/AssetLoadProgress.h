#pragma once
#include <atomic>
#include <chrono>
#include <cstddef>
#include <mutex>
#include <string>

namespace MIKU
{
    enum class AssetLoadStage
    {
        ReadScene, ImportModel, UploadMesh, ReadShader, PrepareShader, CreatePipeline, UploadResource, CommitWorld, Complete
    };
    const char* AssetLoadStageName(AssetLoadStage stage);

    struct AssetLoadStatus
    {
        AssetLoadStage stage = AssetLoadStage::ReadScene;
        std::string asset;
        std::size_t completedModels = 0, totalModels = 0, shaders = 0, resources = 0;
        std::size_t completedEntities = 0, totalEntities = 0;
        bool sceneRead = false;
        double elapsedSeconds = 0, stageSeconds = 0;
        // One unit for parsing, one per unique model and entity, and one for the final world commit.
        double Fraction() const;
    };

    // Imports publish plain data; hosts can display it without accessing the world or RHI from another thread.
    class AssetLoadProgress
    {
    public:
        void Report(AssetLoadStage stage, const std::string& asset);
        void BeginPreparation(std::size_t models, std::size_t entities);
        void ModelPrepared();
        void EntityPrepared();
        void ShaderLoaded();
        void ResourceLoaded();
        AssetLoadStatus Snapshot() const;
        void Cancel() { cancelled.store(true, std::memory_order_relaxed); }
        bool Continue(std::string* error) const;
    private:
        using Clock = std::chrono::steady_clock;
        const Clock::time_point started = Clock::now();
        Clock::time_point stageStarted = started;
        mutable std::mutex mutex;
        AssetLoadStatus status;
        std::atomic<bool> cancelled{false};
    };
}
