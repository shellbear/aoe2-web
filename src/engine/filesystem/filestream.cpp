// filestream.cpp: the stream on a file of the file system (filestream.h).
//
// Original path: not known (provisional; the Definitive Edition has
// Engine/FileSystem/FileStream.cpp). The file runs from 0x467ce0 to
// 0x467e70: engine/filesystem/rgestream.cpp ends in front of it and
// engine/filesystem/storagepoint.cpp begins behind it. Its functions lie in
// the order of their decorated names: the constructor, the deleting
// destructor (0x467d50, the compiler's), Read and Write.

#include "engine/filesystem/filestream.h"

#include "engine/filesystem.h"
#include "engine/result.h"
#include "keptoutofline.h"

// 0x467ce0
FileStream::FileStream(TFile *file) : m_file(file)
{
}

// 0x467d50 (deleting)
// The compiler's destructor (the linker folded other classes' deleting
// destructors of the same code into it).
KEPT_OUT_OF_LINE_CALLED(FileStream::~FileStream);

// 0x467db0
Result FileStream::Read(void *data, unsigned int size)
{
    return m_file->Read(data, size);
}

// 0x467e10
Result FileStream::Write(const void *data, unsigned int size)
{
    return m_file->Write(data, size);
}
