// filesystemproxy.h: what the readers of the localization's files read
// through. The game hands them GameFileSystemProxy
// (engine/localization/gamefilesystemproxy.h), which goes through the
// engine's file system; the developers' tools another (FileSystem, by RTTI,
// at 0x7ca790, not reconstructed).
//
// Original path: not known; engine/localization/common/filesystemproxy.h is
// provisional, beside the files of the Definitive Edition's
// Engine/Localization/Common. The class name is from RTTI; the names of the
// functions are ours. An interface: it has no virtual table of its own (the
// compiler left it out, as every function is pure but the destructor, which
// the deleting destructors of its derived classes fold to 0x4481b0).

#pragma once

#include "engine/result.h"

class FileSystemProxy {
public:
    virtual ~FileSystemProxy() = default;                                           // slot 0
    // The size of a file.
    virtual Result getFileSize(const char *path, unsigned int *size) = 0;          // slot 1
    // Reads `size` bytes of a file into a buffer.
    virtual Result readFile(const char *path, void *buffer, unsigned int size) = 0; // slot 2
};
