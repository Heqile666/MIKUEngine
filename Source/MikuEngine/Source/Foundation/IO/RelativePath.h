#pragma once
#include <string_view>
#include <algorithm>

namespace MIKU
{
    // A normalized, nonempty slash-separated path. Callers enforce their own root and extension.
    inline bool IsNormalizedRelativePath(std::string_view key)
    {
        if (key.empty()) { return false; }
        if (key.find_first_of("\\:*?\"<>|") != std::string_view::npos ||
            std::any_of(key.begin(), key.end(), [](unsigned char c) { return c < 32; })) { return false; }
        std::size_t start = 0;
        while (start < key.size())
        {
            const std::size_t slash = key.find('/', start);
            const std::size_t end = slash == std::string_view::npos ? key.size() : slash;
            if (end == start || key[end - 1] == '.' || key[end - 1] == ' ') { return false; }
            if (end == key.size()) { return true; }
            start = end + 1;
        }
        return false;
    }
}
