#pragma once
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace MIKU
{
    // glTF file references are UTF-8 URIs, relative to the directory containing the model.
    inline bool DecodeGltfFileUri(std::string_view uri, std::filesystem::path& relative)
    {
        const auto hexValue = [](char c) {
            if (c >= '0' && c <= '9') { return c - '0'; }
            if (c >= 'A' && c <= 'F') { return c - 'A' + 10; }
            if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
            return -1;
        };
        if (uri.empty()) { return false; }
        std::string decoded;
        decoded.reserve(uri.size());
        for (std::size_t i = 0; i < uri.size(); ++i)
        {
            char c = uri[i];
            if (c == '%')
            {
                if (uri.size() - i < 3) { return false; }
                const int high = hexValue(uri[++i]);
                const int low = hexValue(uri[++i]);
                if (high < 0 || low < 0) { return false; }
                c = static_cast<char>(high * 16 + low);
            }
            if (static_cast<unsigned char>(c) < 32 || c == ':' || c == '\\') { return false; }
            decoded.push_back(c);
        }
        std::filesystem::path path;
        try { path = std::filesystem::u8path(decoded); }
        catch (const std::system_error&) { return false; }
        if (path.has_root_path()) { return false; }
        relative = std::move(path);
        return true;
    }
}
