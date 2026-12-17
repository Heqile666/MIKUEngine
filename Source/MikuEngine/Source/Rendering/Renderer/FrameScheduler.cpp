#include "mikupch.h"
#include "FrameScheduler.h"
#include "Rendering/RenderBackend/RenderBackendInterface.h"

namespace MIKU
{
    FrameScheduler::FrameScheduler(uint32 framesInFlight) : completionValues(framesInFlight), retained(framesInFlight)
    {
        if (!framesInFlight) { MIKU_CORE_ERROR("At least one frame in flight is required"); }
    }

    bool FrameScheduler::BeginFrame(RenderBackend& backend, uint32& slot)
    {
        // A host may resume after a partially submitted frame or use Tick without an explicit EndFrame.
        if (completionValues.empty() || (frameOpen && !EndFrame(backend))) { return false; }
        const uint64 completion = completionValues[currentSlot];
        if (completion && !backend.IsFrameComplete(completion) && !backend.WaitForFrameCompletion(completion)) { return false; }
        retained[currentSlot].clear();
        frameOpen = true;
        slot = currentSlot;
        return true;
    }

    bool FrameScheduler::EndFrame(RenderBackend& backend)
    {
        if (!frameOpen) { return Log::Error("EndFrame requires an active frame"); }
        const uint64 fence = backend.SignalFrameCompletion();
        if (!fence) { return false; }
        completionValues[currentSlot] = fence;
        currentSlot = (currentSlot + 1) % static_cast<uint32>(completionValues.size());
        frameOpen = false;
        return true;
    }
}
