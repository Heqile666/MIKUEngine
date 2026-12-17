#include "mikupch.h"
#include "Sha256.h"
#include <windows.h>
#include <bcrypt.h>
#include <array>

#pragma comment(lib, "bcrypt.lib")

namespace MIKU
{
    std::string Sha256(std::initializer_list<std::string_view> parts)
    {
        BCRYPT_ALG_HANDLE algorithm = nullptr;
        if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) { return {}; }
        BCRYPT_HASH_HANDLE hash = nullptr;
        bool success = BCryptCreateHash(algorithm, &hash, nullptr, 0, nullptr, 0, 0) >= 0;
        for (std::string_view part : parts)
        {
            while (success && !part.empty())
            {
                const ULONG length = static_cast<ULONG>((std::min)(part.size(), static_cast<size_t>(ULONG_MAX)));
                success = BCryptHashData(hash, reinterpret_cast<PUCHAR>(const_cast<char*>(part.data())), length, 0) >= 0;
                part.remove_prefix(length);
            }
        }
        std::array<UCHAR, 32> digest{};
        success = success && BCryptFinishHash(hash, digest.data(), static_cast<ULONG>(digest.size()), 0) >= 0;
        if (hash) { BCryptDestroyHash(hash); }
        BCryptCloseAlgorithmProvider(algorithm, 0);
        if (!success) { return {}; }
        constexpr char hex[] = "0123456789abcdef";
        std::string key;
        key.reserve(digest.size() * 2);
        for (UCHAR byte : digest) { key += hex[byte >> 4]; key += hex[byte & 15]; }
        return key;
    }
}
