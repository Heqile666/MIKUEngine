#include "mikupch.h"
#include "RenderBackendGPUProfiler.h"
#include "RenderBackendCommandList.h"

namespace MIKU 
{
	
    RenderBackendGPUProfiler::RenderBackendGPUProfiler(RenderBackend* renderBackend)
        : renderBackend(renderBackend)
    {

    }

    RenderBackendGPUProfiler::~RenderBackendGPUProfiler()
    {

    }

    void RenderBackendGPUProfiler::BeginFrame(RenderBackendCommandList* commandList) 
    {
        if (!initialized) 
        {
            Init();
        }

        frames[currentBufferIndex].numRegions = 0;

        for (Region& region : frames[currentBufferIndex].regions)
        {
            region.used = false;
        }
    
        const float timestampPeriod = 1.0f;
        double millisecondsPerTick = 1e-6f * timestampPeriod;

        uint32 index = (currentBufferIndex + 1) % 3;
        void* data = nullptr;
        const RenderBackendBufferHandle buffer = frames[index].timingQueryResults;

        renderBackend->MapBuffer(buffer, &data);
        for (uint32 i = 0; i < frames[index].numRegions; i++) 
        {
            results[i] = millisecondsPerTick * (double)(((uint64*)data)[2 * i + 1] - ((uint64*)data)[2 * i + 0]);
        }
        renderBackend->UnmapBuffer(buffer);
    }

    void RenderBackendGPUProfiler::EndFrame(RenderBackendCommandList* commandList)
    {
        const Frame& frame = frames[currentBufferIndex];
        commandList->ResolveTimingQueryResults(frame.timingQueryHeap, 0, frame.numRegions, frame.timingQueryResults, 0);
        currentBufferIndex = (currentBufferIndex + 1) % 3;
    }

    uint32 RenderBackendGPUProfiler::BeginRegion(RenderBackendCommandList* commandList, const char * name) 
    {
        Frame& frame = frames[currentBufferIndex];

        uint32 regionID = frame.numRegions;
        assert(!frame.regions[regionID].used && regionID < MaxTimingQueryRegionCount);

        frame.regions[regionID].used = true;
        frame.regions[regionID].name = name;
        frame.regions[regionID].commandList = commandList;
        frame.regions[regionID].commandList->BeginTimingQuery(frame.timingQueryHeap,regionID);
        frame.numRegions++;
        return regionID;
    }

    void RenderBackendGPUProfiler::EndRegion(uint32 regionID, RenderBackendCommandList* commandList) 
    {
        const Frame& frame = frames[currentBufferIndex];
            
        assert(frame.regions[regionID].used && regionID < MaxTimingQueryRegionCount);
        if (commandList)
        {
            commandList->EndTimingQuery(frame.timingQueryHeap, regionID);
        }
        else
        {
            frame.regions[regionID].commandList->EndTimingQuery(frame.timingQueryHeap, regionID);
        }

    }
}
