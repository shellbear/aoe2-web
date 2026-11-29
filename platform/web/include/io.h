// The C runtime's low-level files (io.h), as the reconstructed game uses
// them (RgeFile, engine/filesystem/rgefile.cpp), for the browser build:
// platform/web/files.cpp implements them on Emscripten's file system, with
// the game's Windows paths.

#pragma once

#include <fcntl.h>
#include <stdio.h>

// As Visual C++'s headers declare them for C++ (_open's permissions are an
// argument with a default there).
int _open(const char *fileName, int openFlag, int permissionMode = 0);
int _close(int fileHandle);
int _read(int fileHandle, void *buffer, unsigned int maxCharCount);
int _write(int fileHandle, const void *buffer, unsigned int maxCharCount);
long _lseek(int fileHandle, long offset, int origin);
long _tell(int fileHandle);
