// rgestream.h: a stream on an RgeFile (RgeStream, by RTTI): what the game's
// readers and writers of its own files (the player's profiles and hotkeys)
// go through.
//
// Original path: not known; engine/filesystem/rgestream.h is provisional
// (the Definitive Edition has Engine/FileSystem/RgeStream.cpp).

#pragma once

#include "Decomp/Placeholders.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/rgefile.h"
#include "engine/result.h"

// 0x10 bytes. The constructor and the destructor are inline (0x500560 is the
// destructor kept out of line, 0x500810 the deleting one).
class RgeStream : public Stream {
public:
    RgeStream(const ref_ptr<RgeFile> &file, int mode) : m_file(file), m_mode(mode) {}
    Result Write(const void *data, unsigned int size) override;        // slot 2, 0x467c70
    Result Read(void *data, unsigned int size) override;               // slot 3, 0x467c00

    ref_ptr<RgeFile> m_file;    // +0x8
    int m_mode;                 // +0xc, 0 through the compressor, else the bytes as they are
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RgeStream, m_file) == 0x8, "");
static_assert(sizeof(RgeStream) == 0x10, "");
#endif
