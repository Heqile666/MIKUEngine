#include "mikupch.h"
#include "Memory.h"
#include <new>

namespace MIKU
{
    static LinearArena standaloneArena("Standalone", DefaultFrameArenaBytes);
    LinearArena* GArena = &standaloneArena;

    FrameArenaPool::FrameArenaPool(uint32 frameCount, uint64 bytesPerSlot)
        : arenas(frameCount), bytesPerSlot(bytesPerSlot)
    {
        if (!frameCount || !bytesPerSlot) { MIKU_CORE_ERROR("Frame arena count and size must be positive"); return; }
        BeginFrame(0);
    }

    void SetCurrentFrameArena(LinearArena* arena)
    {
        GArena = arena ? arena : &standaloneArena;
    }

    LinearArena* FrameArenaPool::BeginFrame(uint32 frameSlot)
    {
        if (frameSlot >= arenas.size() || !bytesPerSlot) { MIKU_CORE_ERROR("Invalid frame arena slot {}", frameSlot); return nullptr; }
        std::unique_ptr<LinearArena>& arena = arenas[frameSlot];
        if (!arena) { arena.reset(new (std::nothrow) LinearArena("Frame", bytesPerSlot)); }
        if (!arena) { MIKU_CORE_ERROR("Cannot allocate frame arena"); return nullptr; }
        arena->Reset();
        current = arena.get();
        return current;
    }

	void* ArenaRealloc(MemoryArena* arena, void* ptr, uint64 oldSize, uint64 newSize, uint64 alignment, const char* file, uint32 line) 
	{
		if (!arena) { MIKU_CORE_ERROR("Arena is null"); return nullptr; }
		void* newPtr = nullptr;
		if (newSize) 
		{
			newPtr = arena->Alloc(newSize, alignment);
			if (!newPtr) { return nullptr; }
			if (ptr) 
			{
				memcpy(newPtr, ptr, std::min(oldSize, newSize));
				arena->Free(ptr, oldSize);
			}
		}
		else if (ptr) { arena->Free(ptr, oldSize); }
		return newPtr;
	}


}
