#pragma once

#include <string>
#include <string_view>

namespace MIKU
{
    // Use the source name for skeleton lookup, animation tracks and serialization.
    std::string GetBoneDisplayName(std::string_view sourceName);
}
