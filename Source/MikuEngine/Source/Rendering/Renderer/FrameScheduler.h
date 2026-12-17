#pragma once
#include "Foundation/FrameConfig.h"
#include <memory>
#include <utility>
#include <vector>

namespace MIKU
{
    class RenderBackend;

    // Each slot owns temporary CPU and upload storage until its last direct-queue signal completes.
    class FrameScheduler
    {
    public:
        explicit FrameScheduler(uint32 framesInFlight = DefaultFramesInFlight);
        bool BeginFrame(RenderBackend& backend, uint32& slot);
        bool EndFrame(RenderBackend& backend);
        bool IsFrameOpen() const { return frameOpen; }
        uint32 SlotCount() const { return static_cast<uint32>(completionValues.size()); }
        void Retain(std::shared_ptr<const void> version)
        { if (frameOpen && version) { retained[currentSlot].push_back(std::move(version)); } }
        void ReleaseAfterFlush() { for (auto& slot : retained) { slot.clear(); } }
    private:
        std::vector<uint64> completionValues;
        std::vector<std::vector<std::shared_ptr<const void>>> retained;
        uint32 currentSlot = 0;
        bool frameOpen = false;
    };
}
