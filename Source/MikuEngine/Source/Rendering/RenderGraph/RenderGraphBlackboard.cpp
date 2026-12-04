#include "mikupch.h"
#include "RenderGraphBlackboard.h"

namespace MIKU
{
    std::atomic<uint32> RenderGraphBlackboard::RegisteredStructTypeCount = 0;

    RenderGraphBlackboard::RenderGraphBlackboard(MemoryArena* arena)
        : arena(arena)
    {
        assert(arena);
        blackboard.resize(RegisteredStructTypeCount.load());
    }
}
