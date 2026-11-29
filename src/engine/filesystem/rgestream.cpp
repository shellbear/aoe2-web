// rgestream.cpp: the stream on an RgeFile (rgestream.h).
//
// Original path: not known (provisional; the Definitive Edition's is
// Engine/FileSystem/RgeStream.cpp). The file holds the stream's two
// functions, from 0x467c00 to 0x467ce0: RgeFile's file
// (engine/filesystem/rgefile.cpp) ends in front of it, and the file of the
// streams on the file system's files (FileStream, from 0x467ce0) begins
// behind it. Read and Write lie in the order of their names.

#include "engine/filesystem/rgestream.h"

#include "engine/filesystem/rgefile.h"
#include "engine/result.h"

// 0x467c00
Result RgeStream::Read(void *data, unsigned int size)
{
    if (m_mode == 0)
        return m_file.pointer->read(data, size);
    return m_file.pointer->readUncompressed(data, size);
}

// 0x467c70
Result RgeStream::Write(const void *data, unsigned int size)
{
    if (m_mode == 0)
        return m_file.pointer->write(data, size);
    return m_file.pointer->writeUncompressed(data, size);
}
