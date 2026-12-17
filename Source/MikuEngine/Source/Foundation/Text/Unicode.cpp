#include "mikupch.h"
#include "Unicode.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <climits>

namespace MIKU
{
    static int WideLength(std::string_view text)
    {
        if (text.empty() || text.size() > INT_MAX) { return 0; }
        return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0);
    }

    bool IsValidUTF8(std::string_view text) { return text.empty() || WideLength(text) > 0; }

    std::wstring UTF8ToUTF16(std::string_view text)
    {
        const int length = WideLength(text);
        if (!length) { return {}; }
        std::wstring result(length, L'\0');
        if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()),
                                result.data(), length) != length) { return {}; }
        return result;
    }

    std::string UTF16ToUTF8(std::wstring_view text)
    {
        if (text.empty() || text.size() > INT_MAX) { return {}; }
        const int count = static_cast<int>(text.size());
        const int length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), count, nullptr, 0, nullptr, nullptr);
        if (!length) { return {}; }
        std::string result(length, '\0');
        if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), count,
                                result.data(), length, nullptr, nullptr) != length) { return {}; }
        return result;
    }
}
