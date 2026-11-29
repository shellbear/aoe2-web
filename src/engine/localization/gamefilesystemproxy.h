// gamefilesystemproxy.h: the game's way for the readers of the
// localization's files to reach the files: through the engine's file system
// (engine/filesystem.h), with full paths (StoragePoint::NONE).
//
// Original path: not known; engine/localization/gamefilesystemproxy.h is
// provisional. The class name is from RTTI; the names of the functions are
// FileSystemProxy's (ours). A class without data: LocalizationManager makes
// one on its stack each time it loads a table.

#pragma once

#include "engine/localization/common/filesystemproxy.h"
#include "engine/result.h"

class GameFileSystemProxy : public FileSystemProxy {
public:
    // The deleting destructor (slot 0) is folded with the other proxies' at
    // 0x4481b0, in engine/localization/localizationmanager.cpp's span.

    // A file's size, cut to 32 bits.
    virtual Result getFileSize(const char *path, unsigned int *size);              // 0x446240, slot 1
    // Opens the file for reading and reads `size` bytes of it.
    virtual Result readFile(const char *path, void *buffer, unsigned int size);    // 0x4463b0, slot 2
};
