// filestream.h: a stream on a file of the file system (FileStream, by RTTI):
// what the readers of the campaigns' files go through.
//
// Original path: not known; engine/filesystem/filestream.h is provisional
// (filestream.cpp says where the file lies). The stream does not hold a
// reference to its file: its caller keeps the file open.

#pragma once

#include <stddef.h>

#include "Decomp/Placeholders.h"
#include "engine/filesystem.h"
#include "engine/result.h"

// 0xc bytes. The destructor is the compiler's (0x467d50 deleting).
class FileStream : public Stream {
public:
    FileStream(TFile *file);                                            // 0x467ce0
    Result Write(const void *data, unsigned int size) override;        // slot 2, 0x467e10
    Result Read(void *data, unsigned int size) override;               // slot 3, 0x467db0

    TFile *m_file;              // +0x8
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(FileStream, m_file) == 0x8, "");
static_assert(sizeof(FileStream) == 0xc, "");
#endif
