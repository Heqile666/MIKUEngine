#pragma once
#include <cstdint>
#include <vector>

namespace MIKU
{
    struct MeshVertexRange
    {
        std::uint32_t first;
        std::uint32_t count;
    };

    // Merge dirty blocks until upload. Bound fragmented updates to a fixed copy budget.
    class PendingVertexUpdates
    {
    public:
        void Include(const std::vector<std::uint32_t>& sortedBlocks);
        std::vector<MeshVertexRange> GetRanges(const std::vector<MeshVertexRange>& blocks) const;
        bool Empty() const { return pending.empty(); }
        void Clear() { pending.clear(); }

    private:
        std::vector<std::uint32_t> pending;
    };
}
