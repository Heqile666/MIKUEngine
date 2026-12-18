#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>

inline bool WriteAudioTestClip(const std::filesystem::path& wave)
{
    // Two seconds of mono PCM at 8 kHz. Include an odd, padded chunk before fmt.
    std::ofstream stream(wave, std::ios::binary);
    const auto word = [&](std::uint32_t value) {
        stream.write(reinterpret_cast<const char*>(&value), 4);
    };
    stream.write("RIFF", 4);
    word(32046);
    stream.write("WAVEJUNK", 8);
    word(1);
    stream.write("x\0fmt ", 6);
    word(16);
    word(0x00010001);
    word(8000);
    word(16000);
    word(0x00100002);
    stream.write("data", 4);
    word(32000);
    word(0x7fff8000);
    for (unsigned i = 1; i < 8000; ++i) { word(0); }
    return bool(stream.flush());
}
