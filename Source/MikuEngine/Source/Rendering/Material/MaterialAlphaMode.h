#pragma once
#include <cstdint>

namespace MIKU
{
    enum class MaterialAlphaMode : std::uint32_t { Opaque = 0, Mask = 1, Blend = 2 };
}
