#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include <glm/vec2.hpp>

namespace MIKU
{
    struct AlphaMask
    {
        int width, height;
        std::vector<std::uint8_t> values;
        static std::shared_ptr<const AlphaMask> FromRgba(const std::uint8_t* rgba, int width, int height);
        float Sample(glm::vec2 uv) const;
    };
}
