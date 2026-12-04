#pragma once
#define _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING
#include <codecvt>
#include <locale>
#include <string>
#include "Foundation/FundamentalTypes.h"
namespace MIKU
{
    uint32 CRC32(const void* data, uint64 size, uint32 crc = 0);
    // Character Encoding
   // https://utf8everywhere.org/
    inline std::string UTF16ToUTF8(const wchar_t* s)
    {
        std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
        return converter.to_bytes(s);
    }

    inline std::wstring UTF8ToUTF16(const char* s)
    {
        std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
        return converter.from_bytes(s);
    }

    inline std::string UTF16ToUTF8(const std::wstring& s)
    {
        std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
        return converter.to_bytes(s);
    }

    inline std::wstring UTF8ToUTF16(const std::string& s)
    {
        std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
        return converter.from_bytes(s);
    }

}
