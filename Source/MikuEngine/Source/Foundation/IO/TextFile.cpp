#include "mikupch.h"
#include "TextFile.h"
#include "Foundation/Log/Log.h"
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdio>

namespace MIKU
{
    namespace fs = std::filesystem;
    bool WriteTextFileAtomically(const fs::path& destination, const std::string& bytes, std::string* diagnostic)
    {
        static std::atomic<std::uint64_t> sequence{static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count())};
        for (unsigned attempt = 0; attempt < 32; ++attempt)
        {
            fs::path temporary = destination;
            temporary += "." + std::to_string(sequence.fetch_add(1, std::memory_order_relaxed)) + ".tmp";
#ifdef _WIN32
            std::FILE* file = nullptr;
            const int error = _wfopen_s(&file, temporary.c_str(), L"wbx");
#else
            std::FILE* file = std::fopen(temporary.c_str(), "wbx");
            const int error = file ? 0 : errno;
#endif
            if (!file)
            {
                if (error == EEXIST) { continue; }
                return Log::Error("Cannot create " + temporary.u8string() + ": " + std::generic_category().message(error), diagnostic);
            }
            const bool written = std::fwrite(bytes.data(), 1, bytes.size(), file) == bytes.size();
            const bool closed = std::fclose(file) == 0;
            std::error_code ec;
            if (written && closed)
            {
                fs::rename(temporary, destination, ec);
                if (!ec) { return true; }
            }
            std::error_code ignored;
            fs::remove(temporary, ignored);
            return Log::Error("Cannot save " + destination.u8string() + (ec ? ": " + ec.message() : ": write failed"), diagnostic);
        }
        return Log::Error("Cannot reserve a temporary file for " + destination.u8string(), diagnostic);
    }
}
