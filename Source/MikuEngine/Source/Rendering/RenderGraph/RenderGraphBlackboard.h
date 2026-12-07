#pragma once

#include "RenderGraphCommon.h"
#include "Foundation/Memory/Memory.h"

namespace MIKU
{
    class RenderGraphBlackboard
    {
    public:

        RenderGraphBlackboard(MemoryArena* arena);
        ~RenderGraphBlackboard() { Clear(); }

        void Clear()
        {
            for (const Entry& entry : blackboard)
            {
                if (entry.instance)
                {
                    entry.destroy(entry.instance);
                    arena->Free(entry.instance, entry.size);
                }
            }
            blackboard.clear();
        }

        RenderGraphBlackboard(RenderGraphBlackboard&& other) = delete;
        RenderGraphBlackboard(const RenderGraphBlackboard& other) = delete;
        RenderGraphBlackboard& operator=(RenderGraphBlackboard&&) = delete;
        RenderGraphBlackboard& operator=(const RenderGraphBlackboard&) = delete;

        template <typename StructType, typename... Args>
        StructType* Create(Args&&... args)
        {
            const uint32 structTypeIndex = GetStructTypeIndex<StructType>();
            if (structTypeIndex >= blackboard.size())
            {
                blackboard.resize(structTypeIndex + 1);
            }
            Entry& entry = blackboard[structTypeIndex];
            if (entry.instance) { MIKU_CORE_ERROR("Duplicate RenderGraphBlackboard::Create"); return nullptr; }
            void* storage = MIKU_ARENA_ALIGNED_ALLOC(arena, sizeof(StructType), alignof(StructType));
            if (!storage) { MIKU_CORE_ERROR("No arena memory for blackboard entry"); return nullptr; }
            StructType* result = nullptr;
            try { result = new(storage) StructType(std::forward<Args>(args)...); }
            catch (...) { arena->Free(storage, sizeof(StructType)); MIKU_CORE_ERROR("Cannot construct blackboard entry"); return nullptr; }
            entry = {result, sizeof(StructType), [](void* ptr) { std::destroy_at(static_cast<StructType*>(ptr)); }};
            return result;
        }

        template <typename StructType>
        StructType* Get() const
        {
            const uint32 structTypeIndex = GetStructTypeIndex<StructType>();
            if (structTypeIndex >= blackboard.size() || !blackboard[structTypeIndex].instance)
            {
                MIKU_CORE_ERROR("RenderGraphBlackboard type has not been created"); return nullptr;
            }
            return static_cast<StructType*>(blackboard[structTypeIndex].instance);
        }

        template <typename StructType>
        std::optional<std::reference_wrapper<StructType>> GetOptional() const
        {
            const uint32 structTypeIndex = GetStructTypeIndex<StructType>();
            if (structTypeIndex < blackboard.size() && blackboard[structTypeIndex].instance)
            {
                return std::ref(*static_cast<StructType*>(blackboard[structTypeIndex].instance));
            }
            return std::nullopt;
        }

    private:

        static std::atomic<uint32> RegisteredStructTypeCount;

        struct Entry
        {
            void* instance = nullptr;
            uint64 size = 0;
            void (*destroy)(void*) = nullptr;
        };

        // @todo Optimize this, use static reflection instead.
        template <typename StructType>
        static uint32 GetStructTypeIndex()
        {
            static const uint32 index = RegisteredStructTypeCount.fetch_add(1);
            return index;
        }

        MemoryArena* arena;

        std::vector<Entry> blackboard;
    };
}
