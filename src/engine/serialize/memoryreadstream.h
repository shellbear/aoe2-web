// memoryreadstream.h: a stream that reads from a block of memory it does not
// own; it cannot be written (MemoryReadStream, by RTTI). The host's state is
// copied by writing it into a MemoryWriteStream and reading it back through
// one (game/comm/commpregamehoststate.cpp).
//
// Original path: not known; engine/serialize/memoryreadstream.h is
// provisional. Its slots lie in game/comm/commfiletransfer.cpp's span, beside
// MemoryWriteStream's: Read (0x56eb80), Skip (0x56f190) and Write (0x56f740);
// its virtual table is 0x9c2368 and its deleting destructor folds with
// another's (0x4330b0). The constructor and the destructor are inline.

#pragma once

#include <stddef.h>

#include "engine/result.h"
#include "engine/serialize/stream.h"

// 0x14 bytes.
class MemoryReadStream : public Stream {
public:
    MemoryReadStream(const char *data, unsigned int size) : m_data(data), m_size(size), m_position(0) {}

    Result Write(const void *data, unsigned int size) override;    // slot 2, 0x56f740
    Result Read(void *data, unsigned int size) override;           // slot 3, 0x56eb80
    Result Skip(unsigned int size) override;                       // slot 4, 0x56f190

    const char *m_data;         // +0x8
    unsigned int m_size;        // +0xc
    unsigned int m_position;    // +0x10, the next byte to read
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(MemoryReadStream, m_position) == 0x10, "");
static_assert(sizeof(MemoryReadStream) == 0x14, "");
#endif
