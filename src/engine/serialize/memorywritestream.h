// memorywritestream.h: a stream that writes into memory, growing its buffer
// to the next power of two; it cannot be read (MemoryWriteStream, by RTTI).
// The host's state is compared by writing two of them into it
// (game/comm/commpregamehoststate.cpp).
//
// Original path: not known; engine/serialize/memorywritestream.h is
// provisional. Its slots lie in game/comm/commfiletransfer.cpp's span, the
// first file that needs its virtual table (0x9c24a8): the deleting
// destructor (0x56d250, the compiler's), Read (0x56ec80), Skip (0x56f260)
// and Write (0x56f7a0). The constructor and the destructor are inline.

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/result.h"
#include "engine/serialize/stream.h"

// 0x14 bytes.
class MemoryWriteStream : public Stream {
public:
    MemoryWriteStream() {}

    Result Write(const void *data, unsigned int size) override;    // slot 2, 0x56f7a0
    Result Read(void *data, unsigned int size) override;           // slot 3, 0x56ec80
    Result Skip(unsigned int size) override;                       // slot 4, 0x56f260

    // Room for at least `size` bytes, rounded up to a power of two. Inline:
    // Write and Skip expand it.
    void reserve(unsigned int size)
    {
        unsigned int rounded = size - 1;
        rounded |= rounded >> 1;
        rounded |= rounded >> 2;
        rounded |= rounded >> 4;
        rounded |= rounded >> 8;
        rounded |= rounded >> 16;
        m_buffer.reserve(rounded + 1);
    }

    std::vector<char> m_buffer;     // +0x8, what was written
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(MemoryWriteStream, m_buffer) == 0x8, "");
static_assert(sizeof(MemoryWriteStream) == 0x14, "");
#endif
