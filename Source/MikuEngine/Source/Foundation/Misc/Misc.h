#pragma once
#include "Foundation/FundamentalTypes.h"
#include "Foundation/IO/Unicode.h"

namespace MIKU
{
    uint32 CRC32(const void* data, uint64 size, uint32 crc = 0);
}
