#pragma once
#include "Foundation/Hash/Sha256.h"
#include <array>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

namespace MIKU::GarmentCache
{
    // Existing .mcloth files have one digest for the clip. New records are
    // independently verifiable and fixed size, so even the last seek is O(1).
    constexpr size_t Digest = 64;
    struct Layout
    {
        std::uint32_t frames = 0;
        size_t stride = 0;
        bool Valid() const
        {
            return frames >= 2 && stride && stride <= INT64_MAX / std::uint64_t(frames) - Digest;
        }
        std::uint64_t Offset(std::uint32_t i) const { return i * (std::uint64_t(stride) + Digest); }
        std::uint64_t Size() const { return Offset(frames); }
        std::uint64_t LegacySize() const { return Digest + std::uint64_t(frames) * stride; }
    };

    inline std::string Checksum(std::string_view key, std::uint32_t i, std::string_view frame)
    {
        return Sha256({"MIKU.mcloth.frame.1", key, {reinterpret_cast<const char*>(&i), sizeof(i)}, frame});
    }

    inline bool Fail(std::string& error, const std::string& reason)
    {
        error = reason;
        return false;
    }

    class Reader
    {
        std::filesystem::path path;
        std::string key;
        Layout layout;
        bool legacy = false;
    public:
        bool Open(const std::filesystem::path& source, const std::string& id, Layout expected, std::string& error)
        {
            layout = {};
            if (!expected.Valid()) { return Fail(error, "Invalid cloth cache layout"); }
            std::ifstream file(source, std::ios::binary | std::ios::ate);
            if (!file) { return Fail(error, "No matching cache. Bake this clip."); }
            const auto size = file.tellg();
            legacy = size == std::streamoff(expected.LegacySize());
            if (legacy)
            {
                // Verify old files once without allocating a clip-sized buffer.
                std::string sum(Digest, '\0');
                file.seekg(0);
                if (!file.read(sum.data(), Digest) || Sha256Stream({id}, file) != sum)
                { return Fail(error, "Invalid legacy cloth cache. Bake again."); }
            }
            else if (size != std::streamoff(expected.Size()))
            { return Fail(error, "Incorrect cloth cache size. Bake again."); }
            path = source;
            key = id;
            layout = expected;
            return true;
        }

        bool Read(std::uint32_t i, std::string& bytes, std::string& error) const
        {
            if (i >= layout.frames) { return Fail(error, "Cloth frame outside cache"); }
            // Do not keep an old handle open across playback ticks. On Windows
            // this would prevent an atomic rebake, even from a second player.
            std::ifstream file(path, std::ios::binary | std::ios::ate);
            const auto size = legacy ? layout.LegacySize() : layout.Size();
            if (!file || file.tellg() != std::streamoff(size))
            { return Fail(error, "Cloth cache missing or changed. Reload the clip."); }
            const auto pos = legacy ? Digest + std::uint64_t(i) * layout.stride : layout.Offset(i);
            file.seekg(std::streamoff(pos));
            std::array<char, Digest> sum{};
            if (!legacy) { file.read(sum.data(), sum.size()); }
            bytes.resize(layout.stride);
            if (!file.read(bytes.data(), bytes.size()) ||
                (!legacy && Checksum(key, i, bytes) != std::string_view(sum.data(), sum.size())))
            { return Fail(error, "Invalid cloth cache frame " + std::to_string(i) + ". Bake again."); }
            return true;
        }
    };

    // Only a completed worker can hand this file to the player for publication.
    // A cancelled job, disk error or failed solve removes just its private file.
    class Writer
    {
        std::filesystem::path path, temporary;
        std::string key;
        Layout layout;
        std::FILE* file = nullptr;
        std::uint32_t count = 0;
        bool complete = false;
    public:
        Writer() = default;
        Writer(const Writer&) = delete;
        Writer& operator=(const Writer&) = delete;
        ~Writer()
        {
            if (file) { std::fclose(file); }
            if (!temporary.empty()) { std::error_code ec; std::filesystem::remove(temporary, ec); }
        }

        bool Open(const std::filesystem::path& destination, const std::string& id, Layout expected, std::string& error)
        {
            if (!expected.Valid() || !path.empty()) { return Fail(error, "Invalid cloth cache writer"); }
            path = destination;
            key = id;
            layout = expected;
            std::error_code ec;
            if (path.has_parent_path()) { std::filesystem::create_directories(path.parent_path(), ec); }
            if (ec) { return Fail(error, ec.message()); }
            static std::atomic<std::uint64_t> seq{std::uint64_t(std::chrono::steady_clock::now().time_since_epoch().count())};
            for (int n = 0; n < 32; ++n)
            {
                auto candidate = path;
                candidate += "." + std::to_string(seq.fetch_add(1, std::memory_order_relaxed)) + ".tmp";
                const int e = _wfopen_s(&file, candidate.c_str(), L"w+bx");
                if (file) { temporary = std::move(candidate); return true; }
                if (e != EEXIST) { return Fail(error, "Cannot create cloth cache: " + std::generic_category().message(e)); }
            }
            return Fail(error, "Cannot reserve temporary cloth cache");
        }

        // Append in time order. The loop cross-fade can revisit existing records.
        bool Write(std::uint32_t i, std::string_view bytes, std::string& error)
        {
            if (!file || i > count || i >= layout.frames || bytes.size() != layout.stride)
            { return Fail(error, "Invalid cloth frame write"); }
            const auto sum = Checksum(key, i, bytes);
            if (sum.size() != Digest || _fseeki64(file, std::int64_t(layout.Offset(i)), SEEK_SET) ||
                std::fwrite(sum.data(), 1, Digest, file) != Digest ||
                std::fwrite(bytes.data(), 1, bytes.size(), file) != bytes.size())
            { return Fail(error, "Cannot write cloth cache frame " + std::to_string(i) + ". Check disk space."); }
            if (i == count) { ++count; }
            return true;
        }

        bool Read(std::uint32_t i, std::string& bytes, std::string& error)
        {
            if (!file || i >= count) { return Fail(error, "Missing loop frame"); }
            std::array<char, Digest> sum{};
            bytes.resize(layout.stride);
            if (_fseeki64(file, std::int64_t(layout.Offset(i)), SEEK_SET) ||
                std::fread(sum.data(), 1, Digest, file) != Digest ||
                std::fread(bytes.data(), 1, bytes.size(), file) != bytes.size() ||
                Checksum(key, i, bytes) != std::string_view(sum.data(), sum.size()))
            { return Fail(error, "Cannot read cloth loop frame"); }
            return true;
        }

        bool Finish(std::string& error)
        {
            if (!file || count != layout.frames) { return Fail(error, "Incomplete cloth bake"); }
            const int result = std::fclose(file);
            file = nullptr;
            std::error_code ec;
            if (result || std::filesystem::file_size(temporary, ec) != layout.Size() || ec)
            { return Fail(error, "Incomplete cloth cache on disk"); }
            complete = true;
            return true;
        }

        bool Commit(std::string& error)
        {
            if (!complete) { return Fail(error, "Cannot publish incomplete cloth cache"); }
            std::error_code ec;
            std::filesystem::rename(temporary, path, ec);
            if (ec) { return Fail(error, "Cannot replace cloth cache: " + ec.message()); }
            temporary.clear();
            complete = false;
            return true;
        }
    };
}
