#include "mikupch.h"
#include "MeshVertexRange.h"
#include <algorithm>
#include <iterator>
#include <numeric>

namespace MIKU
{
    void PendingVertexUpdates::Include(const std::vector<std::uint32_t>& sortedBlocks)
    {
        if (pending.empty()) { pending = sortedBlocks; return; }
        if (sortedBlocks.empty()) { return; }
        std::vector<std::uint32_t> merged;
        merged.reserve(pending.size() + sortedBlocks.size());
        std::set_union(pending.begin(), pending.end(), sortedBlocks.begin(), sortedBlocks.end(), std::back_inserter(merged));
        pending.swap(merged);
    }

    std::vector<MeshVertexRange> PendingVertexUpdates::GetRanges(const std::vector<MeshVertexRange>& blocks) const
    {
        if (pending.empty()) { return {}; }
        if (pending.back() - pending.front() + 1 == pending.size())
        {
            const MeshVertexRange& first = blocks[pending.front()];
            const MeshVertexRange& last = blocks[pending.back()];
            return {{first.first, last.first + last.count - first.first}};
        }
        std::vector<MeshVertexRange> ranges;
        std::uint32_t changedVertices = 0;
        for (const std::uint32_t index : pending)
        {
            const MeshVertexRange& block = blocks[index];
            changedVertices += block.count;
            if (!ranges.empty() && ranges.back().first + ranges.back().count == block.first) { ranges.back().count += block.count; }
            else { ranges.push_back(block); }
        }
        const std::uint32_t span = ranges.back().first + ranges.back().count - ranges.front().first;
        // Prefer one copy when at most one eighth of its payload would be unchanged vertices.
        if (span - changedVertices <= span / 8) { return {{ranges.front().first, span}}; }

        // For fragmented updates preserve the largest gaps and merge the cheapest intervening holes.
        constexpr std::size_t MaxCopyRegions = 32;
        if (ranges.size() > MaxCopyRegions)
        {
            std::vector<std::size_t> gaps(ranges.size() - 1);
            std::iota(gaps.begin(), gaps.end(), std::size_t{1});
            const auto gapSize = [&](std::size_t i) { return ranges[i].first - (ranges[i-1].first + ranges[i-1].count); };
            std::partial_sort(gaps.begin(), gaps.begin() + MaxCopyRegions - 1, gaps.end(),
                [&](std::size_t a, std::size_t b) { return gapSize(a) > gapSize(b); });
            gaps.resize(MaxCopyRegions - 1);
            std::sort(gaps.begin(), gaps.end());
            gaps.push_back(ranges.size());
            std::vector<MeshVertexRange> bounded;
            bounded.reserve(MaxCopyRegions);
            std::size_t first = 0;
            for (const std::size_t end : gaps)
            {
                const MeshVertexRange& last = ranges[end - 1];
                bounded.push_back({ranges[first].first, last.first + last.count - ranges[first].first});
                first = end;
            }
            return bounded;
        }
        return ranges;
    }
}
