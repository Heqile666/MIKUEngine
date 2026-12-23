#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace MIKU
{
    inline constexpr std::size_t MaxClothPaintVertices = 4u * 1024u * 1024u;

    // Indices are section-local triangle corners. Missing channels and unpainted
    // corners inherit the procedural result, including after preset changes.
    struct ClothPaint
    {
        static constexpr float Unpainted = -1.f;
        std::uint64_t topology = 0;
        std::vector<float> mask, maxDistance, pin, thickness;

        std::size_t VertexCount() const;
        bool Empty() const { return VertexCount() == 0; }
        void Compact();
        bool operator==(const ClothPaint& b) const
        {
            return topology == b.topology && mask == b.mask && maxDistance == b.maxDistance &&
                   pin == b.pin && thickness == b.thickness;
        }
    };

    struct ClothPaintChannelSpec
    {
        const char* name;
        std::vector<float> ClothPaint::* values;
        float minimum, maximum;
        bool Accepts(float value) const { return value >= minimum && value <= maximum; }
    };

    // Distances and collision thickness are in metres.
    inline constexpr ClothPaintChannelSpec ClothPaintChannels[] = {
        {"mask", &ClothPaint::mask, 0.f, 1.f},
        {"maxDistance", &ClothPaint::maxDistance, 0.f, .48f},
        {"pin", &ClothPaint::pin, 0.f, 1.f},
        {"thickness", &ClothPaint::thickness, .0001f, .05f}
    };

    inline std::size_t ClothPaint::VertexCount() const
    {
        for (const auto& channel : ClothPaintChannels)
        {
            const auto& data = this->*channel.values;
            if (!data.empty()) { return data.size(); }
        }
        return 0;
    }

    inline void ClothPaint::Compact()
    {
        for (const auto& channel : ClothPaintChannels)
        {
            auto& data = this->*channel.values;
            if (std::all_of(data.begin(), data.end(), [](float v) { return v == Unpainted; })) { data.clear(); }
        }
    }

    inline bool ValidClothPaint(const ClothPaint& paint)
    {
        const auto count = paint.VertexCount();
        if (!paint.topology || !count || count > MaxClothPaintVertices || count % 3 != 0) { return false; }
        for (const auto& channel : ClothPaintChannels)
        {
            const auto& data = paint.*channel.values;
            if (data.empty()) { continue; }
            if (data.size() != count) { return false; }
            bool authored = false;
            for (float v : data)
            {
                if (v == ClothPaint::Unpainted) { continue; }
                if (!channel.Accepts(v)) { return false; }
                authored = true;
            }
            if (!authored) { return false; }
        }
        return true;
    }
}
