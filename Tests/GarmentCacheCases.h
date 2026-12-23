#pragma once
#include "Engine/Animation/GarmentCache.h"
#include "Foundation/Hash/Sha256.h"
#include <chrono>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace
{
    void TestGarmentCacheCases(const std::filesystem::path& scratch, bool large, std::ostringstream& report)
    {
        namespace fs = std::filesystem;
        using namespace MIKU::GarmentCache;
        using Index = std::uint32_t;
        std::string error, bytes;
        const auto check = [&](bool ok, const char* message) {
            if (!ok) { throw std::runtime_error(std::string(message) + " " + error); }
            error.clear();
        };
        fs::create_directories(scratch);
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        const auto dir = fs::absolute(scratch) / ("garment-" + std::to_string(stamp));
        check(fs::create_directory(dir), "Cannot allocate a private cache test directory");
        struct Cleanup
        {
            const fs::path& path;
            ~Cleanup() { std::error_code ec; fs::remove_all(path, ec); }
        } cleanup{dir};
        const auto file = dir / "test.mcloth";
        const auto key = MIKU::Sha256({"garment-cache-test"});
        const auto wrongKey = MIKU::Sha256({"another-clip"});
        const Layout layout = large ? Layout{15201, 17034 * 6} : Layout{7, 18};
        const Index count = layout.frames;
        const auto size = count * (64ull + layout.stride);
        check(layout.Valid() && layout.Size() == size, "Unexpected frame layout");
        check(!Layout{0, 18}.Valid() && !Layout{7, 0}.Valid() && !Layout{2, SIZE_MAX}.Valid(),
              "Accepted empty or overflowing layout");

        // Reuse one binary frame. Mark each end to detect wrong offsets and stale reads.
        std::string buffer(layout.stride, '\0');
        const auto frame = [&](Index i) -> const std::string& {
            std::memcpy(buffer.data(), &i, sizeof(i));
            buffer.back() = static_cast<char>(i % 127);
            return buffer;
        };
        const auto verify = [&](bool looped) {
            Reader in;
            check(in.Open(file, key, layout, error), "Cannot open cloth cache");
            const auto read = [&](Index i) {
                check(in.Read(i, bytes, error) && bytes == frame(looped && !i ? count - 1 : i),
                      "Unexpected cloth frame");
            };
            read(count - 1); read(0); read(1);
            std::minstd_rand rng(42);
            for (int j = 0; j < 32; ++j) { read(Index(rng() % count)); }
            check(!in.Read(count, bytes, error) && !in.Read(UINT32_MAX, bytes, error), "Read outside cache");
        };
        const auto reject = [&](const std::string& id, Index index) {
            Reader in;
            check(!in.Open(file, id, layout, error) || !in.Read(index, bytes, error), "Accepted invalid cloth cache");
        };
        if (!large)
        {
            std::string legacy;
            for (Index i = 0; i < count; ++i) { legacy += frame(i); }
            legacy.insert(0, MIKU::Sha256({key, legacy}));
            std::ofstream(file, std::ios::binary) << legacy;
            verify(false);
            reject(wrongKey, 0);
            const auto preserved = [&]() {
                std::ifstream input(file, std::ios::binary);
                check(std::string(std::istreambuf_iterator<char>(input), {}) == legacy, "Overwrote existing cache");
                check(std::distance(fs::directory_iterator(dir), fs::directory_iterator{}) == 1, "Leaked temporary cache");
            };
            {
                Writer out;
                check(out.Open(file, key, layout, error) && out.Write(0, frame(0), error), "Cannot begin partial cache");
                check(!out.Finish(error) && !out.Commit(error), "Published incomplete cache");
            }
            preserved();
            {
                Writer out;
                check(out.Open(file, key, layout, error), "Cannot open scratch cache");
                check(!out.Write(count, frame(0), error) && !out.Write(0, "short", error), "Accepted invalid write");
                check(!out.Read(UINT32_MAX, bytes, error), "Read outside temporary cache");
            }
            preserved();
            {
                Writer out;
                check(out.Open(file, key, layout, error), "Cannot start cancelled bake");
                for (Index i = 0; i < count; ++i) { check(out.Write(i, frame(i), error), "Write failed"); }
                check(out.Finish(error), "Cannot finish cancelled bake");
                // Cancellation can arrive after the worker finishes but before publication.
            }
            preserved();
        }
        {
            Writer out;
            check(out.Open(file, key, layout, error), "Cannot create cloth cache");
            for (Index i = 0; i < count; ++i) { check(out.Write(i, frame(i), error), "Streaming write failed"); }
            check(out.Read(count - 1, bytes, error) && bytes == frame(count - 1), "Cannot read back final frame");
            check(out.Write(0, bytes, error) && out.Read(0, bytes, error) && bytes == frame(count - 1),
                  "Loop seam rewrite failed");
            check(out.Finish(error) && out.Commit(error), "Cannot publish cloth cache");
        }
        check(fs::file_size(file) == size, "Wrong cache file size");
        verify(true);
        if (!large)
        {
            reject(wrongKey, 1);
            const Index middle = count / 2;
            const auto edit = [&](char c) {
                std::fstream corrupt(file, std::ios::binary | std::ios::in | std::ios::out);
                corrupt.seekp((middle + 1) * (64 + layout.stride) - 1).put(c).flush();
                check(bool(corrupt), "Cannot edit test frame");
            };
            edit('X');
            reject(key, middle);
            edit(frame(middle).back());
            fs::resize_file(file, size - 1);
            reject(key, count - 1);
        }
        report << "Garment cache passed, " << count << " frames, " << size << " bytes.\n";
    }
}
