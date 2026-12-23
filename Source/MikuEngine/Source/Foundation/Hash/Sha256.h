#pragma once
#include <initializer_list>
#include <iosfwd>
#include <string>
#include <string_view>

namespace MIKU
{
    // Hash the concatenation without making a copy of each part. Empty on failure.
    std::string Sha256(std::initializer_list<std::string_view> parts);
    std::string Sha256Stream(std::initializer_list<std::string_view> prefix, std::istream& input);
}
