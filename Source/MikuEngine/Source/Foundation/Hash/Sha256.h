#pragma once
#include <initializer_list>
#include <string>
#include <string_view>

namespace MIKU
{
    // Hash the concatenation without making a copy of each part. Empty on failure.
    std::string Sha256(std::initializer_list<std::string_view> parts);
}
