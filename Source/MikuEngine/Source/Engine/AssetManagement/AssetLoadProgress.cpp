#include "mikupch.h"
#include "AssetLoadProgress.h"

namespace MIKU
{
    const char* AssetLoadStageName(AssetLoadStage stage)
    {
        switch (stage)
        {
        case AssetLoadStage::ReadScene: return "Reading scene";
        case AssetLoadStage::ImportModel: return "Importing model";
        case AssetLoadStage::UploadMesh: return "Uploading mesh";
        case AssetLoadStage::ReadShader: return "Reading shader parameters";
        case AssetLoadStage::PrepareShader: return "Preparing shader (cache / compilation)";
        case AssetLoadStage::CreatePipeline: return "Creating graphics pipeline";
        case AssetLoadStage::UploadResource: return "Uploading texture / buffer";
        case AssetLoadStage::CommitWorld: return "Preparing world";
        case AssetLoadStage::Complete: return "Scene ready";
        }
        return "Loading scene";
    }
    void AssetLoadProgress::Report(AssetLoadStage stage, const std::string& asset)
    {
        const Clock::time_point now = Clock::now();
        std::lock_guard<std::mutex> lock(mutex);
        if (!status.asset.empty())
        {
            MIKU_CORE_INFO("Asset load: {} took {:.1f} ms ({})", AssetLoadStageName(status.stage),
                std::chrono::duration<double, std::milli>(now - stageStarted).count(), status.asset);
        }
        status.stage = stage;
        status.asset = asset;
        stageStarted = now;
    }

    void AssetLoadProgress::SetModelCount(std::size_t completed, std::size_t total)
    {
        std::lock_guard<std::mutex> lock(mutex);
        status.completedModels = completed;
        status.totalModels = total;
    }

    void AssetLoadProgress::ShaderLoaded() { std::lock_guard<std::mutex> lock(mutex); ++status.shaders; }
    void AssetLoadProgress::ResourceLoaded() { std::lock_guard<std::mutex> lock(mutex); ++status.resources; }

    AssetLoadStatus AssetLoadProgress::Snapshot() const
    {
        const Clock::time_point now = Clock::now();
        std::lock_guard<std::mutex> lock(mutex);
        AssetLoadStatus result = status;
        result.elapsedSeconds = std::chrono::duration<double>(now - started).count();
        result.stageSeconds = std::chrono::duration<double>(now - stageStarted).count();
        return result;
    }

    bool AssetLoadProgress::Continue(std::string* error) const
    {
        if (!cancelled.load(std::memory_order_relaxed)) { return true; }
        if (error) { *error = "Scene loading cancelled"; }
        return false;
    }
}
