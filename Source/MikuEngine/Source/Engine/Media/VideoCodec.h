#pragma once

#include <Windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <wrl/client.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "ole32.lib")

namespace MIKU::Video
{
    using Microsoft::WRL::ComPtr;

    inline void Check(HRESULT hr, const char* operation)
    {
        if (SUCCEEDED(hr)) { return; }
        char code[32];
        std::snprintf(code, sizeof(code), " (HRESULT 0x%08lX)", static_cast<unsigned long>(hr));
        throw std::runtime_error(std::string(operation) + code);
    }

    // Own COM and Media Foundation on the calling thread for as long as
    // any of the source/sink objects and their samples are alive.
    class Session
    {
        HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    public:
        Session()
        {
            if (com != RPC_E_CHANGED_MODE) { Check(com, "Initialize COM"); }
            const auto hr = MFStartup(MF_VERSION);
            if (FAILED(hr) && SUCCEEDED(com)) { CoUninitialize(); }
            Check(hr, "Start Media Foundation");
        }
        Session(const Session&) = delete;
        Session& operator=(const Session&) = delete;
        ~Session() { MFShutdown(); if (SUCCEEDED(com)) { CoUninitialize(); } }
    };

    // MF RGB32 stores BGRX. The renderer and image tools use top-down RGBA8.
    inline void SwapRedBlue(BYTE* dst, const BYTE* src, UINT32 width)
    {
        for (UINT32 x = 0; x < width; ++x, dst += 4, src += 4)
        { dst[0] = src[2]; dst[1] = src[1]; dst[2] = src[0]; dst[3] = 255; }
    }

    class Encoder
    {
        Session session;
        std::filesystem::path path;
        ComPtr<IMFByteStream> file;
        ComPtr<IMFSinkWriter> writer;
        DWORD stream = 0;
        UINT32 width = 0, height = 0, rate = 0, scale = 1000;
        std::uint64_t frames = 0;

        LONGLONG Time(std::uint64_t frame) const
        { return std::llround(double(frame) * 10000000. * scale / rate); }

        ComPtr<IMFMediaType> Type(REFGUID format) const
        {
            ComPtr<IMFMediaType> t;
            Check(MFCreateMediaType(&t), "Create video type");
            Check(t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video), "Set video type");
            Check(t->SetGUID(MF_MT_SUBTYPE, format), "Set video format");
            Check(t->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive), "Set progressive scan");
            Check(MFSetAttributeSize(t.Get(), MF_MT_FRAME_SIZE, width, height), "Set frame size");
            Check(MFSetAttributeRatio(t.Get(), MF_MT_FRAME_RATE, rate, scale), "Set frame rate");
            Check(MFSetAttributeRatio(t.Get(), MF_MT_PIXEL_ASPECT_RATIO, 1, 1), "Set pixel aspect ratio");
            return t;
        }

        void Open(UINT32 w, UINT32 h)
        {
            if (!w || !h || (w | h) % 2 || w > 16384 || h > 16384)
            { throw std::runtime_error("H.264 capture requires even dimensions in [2, 16384]"); }
            width = w;
            height = h;
            if (path.has_parent_path()) { std::filesystem::create_directories(path.parent_path()); }
            Check(MFCreateFile(MF_ACCESSMODE_WRITE, MF_OPENMODE_FAIL_IF_EXIST, MF_FILEFLAGS_NONE,
                               path.c_str(), &file), "Create video output");
            ComPtr<IMFAttributes> options;
            Check(MFCreateAttributes(&options, 2), "Create writer settings");
            Check(options->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING, TRUE), "Set offline mode");
            Check(options->SetGUID(MF_TRANSCODE_CONTAINERTYPE, MFTranscodeContainerType_MPEG4), "Select MP4");
            Check(MFCreateSinkWriterFromURL(nullptr, file.Get(), options.Get(), &writer), "Open MP4 writer");
            const auto encoded = Type(MFVideoFormat_H264);
            const double bits = .22 * width * height * rate / scale;
            Check(encoded->SetUINT32(MF_MT_AVG_BITRATE, UINT32(std::clamp(bits, 1000000., 80000000.))), "Set bitrate");
            Check(writer->AddStream(encoded.Get(), &stream), "Add H.264 stream");
            const auto raw = Type(MFVideoFormat_RGB32);
            Check(raw->SetUINT32(MF_MT_DEFAULT_STRIDE, width * 4), "Set RGB stride");
            Check(writer->SetInputMediaType(stream, raw.Get(), nullptr), "Configure H.264 encoder");
            Check(writer->BeginWriting(), "Start MP4 writer");
        }

    public:
        Encoder(const std::filesystem::path& output, float fps) : path(output)
        {
            if (!(fps >= .001f && fps <= 1000.f)) { throw std::runtime_error("Invalid MP4 frame rate"); }
            rate = UINT32(std::llround(double(fps) * scale));
            const auto divisor = std::gcd(rate, scale);
            rate /= divisor;
            scale /= divisor;
        }
        ~Encoder()
        {
            if (!file) { return; }
            // Do not leave an incomplete capture occupying the requested name.
            writer.Reset();
            file->Close();
            file.Reset();
            std::error_code ec;
            std::filesystem::remove(path, ec);
        }

        void Write(const void* rgba, UINT32 w, UINT32 h)
        {
            if (!rgba) { throw std::runtime_error("Missing video frame"); }
            if (!frames) { Open(w, h); }
            if (!writer || w != width || h != height) { throw std::runtime_error("Invalid video frame size or state"); }
            ComPtr<IMFMediaBuffer> buffer;
            const DWORD size = w * h * 4;
            Check(MFCreateMemoryBuffer(size, &buffer), "Allocate frame");
            BYTE* dst = nullptr;
            Check(buffer->Lock(&dst, nullptr, nullptr), "Map frame");
            SwapRedBlue(dst, static_cast<const BYTE*>(rgba), width * height);
            Check(buffer->Unlock(), "Unmap frame");
            Check(buffer->SetCurrentLength(size), "Set frame length");
            ComPtr<IMFSample> sample;
            Check(MFCreateSample(&sample), "Allocate video sample");
            Check(sample->AddBuffer(buffer.Get()), "Attach frame");
            Check(sample->SetSampleTime(Time(frames)), "Set frame timestamp");
            Check(sample->SetSampleDuration(Time(frames + 1) - Time(frames)), "Set frame duration");
            Check(writer->WriteSample(stream, sample.Get()), "Encode video frame");
            ++frames;
        }

        void Finish()
        {
            if (!writer || !frames) { throw std::runtime_error("No video frames to finalize"); }
            Check(writer->Finalize(), "Finalize MP4");
            writer.Reset();
            file->Close();
            file.Reset();
        }
    };

    struct Frame
    {
        UINT32 width = 0, height = 0;
        std::vector<BYTE> rgba;
    };

    // Count decoded frames in presentation order. Time seeking alone cannot
    // identify the requested frame in variable frame rate or B-frame streams.
    inline Frame DecodeFrame(const std::filesystem::path& input, UINT32 index)
    {
        Session session;
        ComPtr<IMFAttributes> options;
        Check(MFCreateAttributes(&options, 1), "Create reader settings");
        Check(options->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE), "Enable RGB conversion");
        ComPtr<IMFSourceReader> reader;
        Check(MFCreateSourceReaderFromURL(input.c_str(), options.Get(), &reader), "Open video");
        constexpr DWORD video = DWORD(MF_SOURCE_READER_FIRST_VIDEO_STREAM);
        Check(reader->SetStreamSelection(DWORD(MF_SOURCE_READER_ALL_STREAMS), FALSE), "Deselect streams");
        Check(reader->SetStreamSelection(video, TRUE), "Select video stream");
        ComPtr<IMFMediaType> raw;
        Check(MFCreateMediaType(&raw), "Create RGB type");
        Check(raw->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video), "Set video type");
        Check(raw->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32), "Select RGB32");
        Check(reader->SetCurrentMediaType(video, nullptr, raw.Get()), "Configure video decoder");
        ComPtr<IMFSample> sample;
        for (;;)
        {
            DWORD flags = 0;
            Check(reader->ReadSample(video, 0, nullptr, &flags, nullptr, sample.ReleaseAndGetAddressOf()), "Decode frame");
            if (flags & MF_SOURCE_READERF_ERROR) { throw std::runtime_error("Video decoder failed"); }
            if (sample && index == 0) { break; }
            if (sample) { --index; }
            if (flags & MF_SOURCE_READERF_ENDOFSTREAM) { throw std::out_of_range("Video frame index past end of stream"); }
        }
        Frame frame;
        Check(reader->GetCurrentMediaType(video, raw.ReleaseAndGetAddressOf()), "Get frame type");
        UINT32 width = 0, height = 0;
        Check(MFGetAttributeSize(raw.Get(), MF_MT_FRAME_SIZE, &width, &height), "Get video dimensions");
        if (!width || !height || width > 16384 || height > 16384)
        { throw std::runtime_error("Unsupported video dimensions"); }
        // H.264 commonly reports macroblock padding, e.g. 1088 stored rows for 1080p.
        MFVideoArea area{};
        if (FAILED(raw->GetBlob(MF_MT_MINIMUM_DISPLAY_APERTURE, reinterpret_cast<BYTE*>(&area), sizeof(area), nullptr)))
        { area.Area = {LONG(width), LONG(height)}; }
        const LONG left = area.OffsetX.value, top = area.OffsetY.value;
        if (left < 0 || top < 0 || area.Area.cx <= 0 || area.Area.cy <= 0 ||
            area.Area.cx > LONG(width) - left || area.Area.cy > LONG(height) - top)
        { throw std::runtime_error("Invalid video aperture"); }
        frame.width = UINT32(area.Area.cx);
        frame.height = UINT32(area.Area.cy);
        ComPtr<IMFMediaBuffer> buffer;
        Check(sample->ConvertToContiguousBuffer(&buffer), "Read frame buffer");
        const DWORD row = frame.width * 4;
        const LONG stride = LONG(MFGetAttributeUINT32(raw.Get(), MF_MT_DEFAULT_STRIDE, UINT32(-LONG(width * 4))));
        const std::uint64_t pitch = std::abs(std::int64_t(stride));
        DWORD bytes = 0;
        Check(buffer->GetCurrentLength(&bytes), "Get frame length");
        if (pitch < width * 4 || pitch * (height - 1) + width * 4 > bytes)
        { throw std::runtime_error("Invalid video frame stride"); }
        frame.rgba.resize(size_t(row) * frame.height);
        BYTE* src = nullptr;
        Check(buffer->Lock(&src, nullptr, nullptr), "Map decoded frame");
        for (UINT32 y = 0; y < frame.height; ++y)
        {
            const UINT32 line = stride < 0 ? height - 1 - UINT32(top) - y : UINT32(top) + y;
            SwapRedBlue(frame.rgba.data() + size_t(y) * row, src + size_t(line) * pitch + left * 4, frame.width);
        }
        Check(buffer->Unlock(), "Unmap decoded frame");
        return frame;
    }
}
