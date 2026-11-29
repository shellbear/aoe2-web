// crc32.h: the CRC-32 of a block of bytes (the common one: reflected, with
// the polynomial 0xedb88320), by table.
//
// Original path: not known (provisional). No name is recovered.

#pragma once

// The CRC-32 of `size` bytes, going on from `crc` (the CRC of what came
// before; neither the start nor the result is inverted here). `size` must
// not be 0: the loop runs before it tests.
unsigned int Crc32(const void *data, unsigned int size, unsigned int crc);     // 0x4a30d0
