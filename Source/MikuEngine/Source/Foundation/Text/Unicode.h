#pragma once
#include <string>
#include <string_view>

namespace MIKU
{
    // Invalid or oversized input returns an empty string. Embedded nulls are preserved.
    std::wstring UTF8ToUTF16(std::string_view text);
    std::string UTF16ToUTF8(std::wstring_view text);
    bool IsValidUTF8(std::string_view text);
}
