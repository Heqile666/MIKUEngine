#pragma once
#include <cstddef>
#include <cstdlib>
#include "Foundation/Log/Log.h"
#include "Foundation/FrameConfig.h"
#include <corecrt_malloc.h>
#include <Foundation/FundamentalTypes.h>
#include <memory>
#include <vector>


#define MIKU_DEFAULT_ALIGNMENT uint64(8)

#define MIKU_ARENA_ALLOC(arena, size)                                          (::MIKU::ArenaRealloc(arena, nullptr, 0,       size,    MIKU_DEFAULT_ALIGNMENT, __FILE__, __LINE__))
#define MIKU_ARENA_FREE(arena, ptr ,size)                                      (::MIKU::ArenaRealloc(arena, ptr,     size,    0 ,      MIKU_DEFAULT_ALIGNMENT, __FILE__, __LINE__))
#define MIKU_ARENA_REALLOC(arena, ptr, oldSize, newSize)                       (::MIKU::ArenaRealloc(arena, ptr,     oldSize, newSize, MIKU_DEFAULT_ALIGNMENT, __FILE__, __LINE__))
#define MIKU_ARENA_ALIGNED_ALLOC(arena, size, alignment)                       (::MIKU::ArenaRealloc(arena, nullptr, 0,       size,    alignment,            __FILE__, __LINE__))
#define MIKU_ARENA_ALIGNED_FREE(arena, ptr, size, alignment)                   (::MIKU::ArenaRealloc(arena, ptr,     size,    0,       alignment,            __FILE__, __LINE__))
#define MIKU_ARENA_ALIGNED_REALLOC(arena, ptr, oldSize, newSize, alignment)    (::MIKU::ArenaRealloc(arena, ptr,     oldSize, newSize, alignment,            __FILE__, __LINE__))
namespace MIKU
{
	class MemoryArena
	{
	public:
		MemoryArena() = default;
		virtual ~MemoryArena() = default;
		MemoryArena(const MemoryArena&) = delete;
		MemoryArena& operator=(const MemoryArena&) = delete;
		virtual void* Alloc(uint64 size, uint64 alignment) = 0;
		virtual void Free(void* ptr, uint64 size) = 0;
		virtual const char* GetName() const = 0;
	};

	class HeapArena :public MemoryArena
	{
	private:
		const char* name = nullptr;
	public:
		HeapArena() = default;
		HeapArena(const char* name) :name(name) {}
		~HeapArena() = default;
		HeapArena(const HeapArena& rhs) = delete;
		HeapArena& operator=(const HeapArena& rhs) = delete;
		void* Alloc(uint64 size, uint64 alignment = alignof(std::max_align_t)) override
		{
			return _aligned_malloc(size, alignment);
		}
		void Free(void* ptr, uint64 size) override
		{
			_aligned_free(ptr);
		}
		char const* GetName() const override
		{
			return name;
		}
	};

	class LinearArena : public MemoryArena
	{
	private:
		const char* name = nullptr;
		void* begin = nullptr;
		uint64 size = 0;
		uint64 used = 0;
	public:
		LinearArena(const char* name, uint64 size)
			:name(name), size(size)
		{
		}
		~LinearArena()
		{
			free(begin);
		}
		LinearArena(const LinearArena& rhs) = delete;
		LinearArena& operator=(const LinearArena& rhs) = delete;

		void* Alloc(uint64 size, uint64 alignment)
		{
			if (!begin)
			{
				begin = malloc(this->size);
				if (!begin) { return nullptr; }
			}
			void* const p = Align(GetCurrent(), alignment);
			void* const c = Add(p, size);
			bool success = (c <= Add(begin, this->size));
			if (success)
			{
				SetCurrent(c);
			}
			return success ? p : nullptr;
		}

		void Free(void* ptr, uint64 size)
		{

		}

		void Reset()
		{
			used = 0;
		}
		uint64 Allocated() const
		{
			return used;
		}

		uint64 Avaliable() const
		{
			return size - used;
		}

		char const* GetName() const override
		{
			return name;
		}
	private:
		inline void* Add(void* ptr, uint64 offset)
		{
			return (void*)(uint64(ptr) + offset);
		}

		inline void* Align(void* ptr, uint64 alignment)
		{
			//alignment is not 0 and alignment is 1,2,4,8,16,....
			MIKU_CORE_ASSERT(alignment && !(alignment & alignment - 1), "No alignment");
		
			return (void*)((uint64(ptr) + alignment - 1) & ~(alignment - 1));
		}
		void* GetCurrent()
		{
			return Add(begin, used);
		}

		void SetCurrent(void* ptr)
		{
			used = uint64(ptr) - uint64(begin);
		}

	};

	inline constexpr uint64 DefaultFrameArenaBytes = 16 * 1024 * 1024;
	class FrameArenaPool
	{
	public:
		explicit FrameArenaPool(uint32 frameCount = DefaultFramesInFlight, uint64 bytesPerSlot = DefaultFrameArenaBytes);
		FrameArenaPool(const FrameArenaPool&) = delete;
		FrameArenaPool& operator=(const FrameArenaPool&) = delete;

		// The caller has completed the fence for this slot. Slot zero is active after construction.
		LinearArena* BeginFrame(uint32 frameSlot);
		LinearArena* GetCurrentArena() const { return current; }
	private:
		std::vector<std::unique_ptr<LinearArena>> arenas;
		LinearArena* current = nullptr;
		uint64 bytesPerSlot;
	};
	// Non-owning alias for code that records commands against the active engine frame.
	extern LinearArena* GArena;
	// RenderSystem selects its current slot, and restores the standalone arena with nullptr on shutdown.
	void SetCurrentFrameArena(LinearArena* arena);
	void* ArenaRealloc(MemoryArena* arena, void* ptr, uint64 oldSize, uint64 newSize, uint64 alignment, const char* file, uint32 line);

}
