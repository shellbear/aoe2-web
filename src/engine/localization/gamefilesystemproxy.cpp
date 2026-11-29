// gamefilesystemproxy.cpp: the game's way for the readers of the
// localization's files to reach the files (gamefilesystemproxy.h).
//
// The unit runs from 0x446240 to 0x446550: behind a file of UTF-8
// conversions and in front of JsonStringServer's, whose constructor's
// decorated name sorts in front of these two. A failure of the file system
// is returned as it is. The Definitive Edition's file is
// Engine/Localization/GameFileSystemProxy.cpp; its checked calls read
// "TFileSystem::get()->GetFileSize(p, fileSize)" and
// "TFileSystem::get()->OpenFile(&refFile, p, FileOpen::DefaultOpen)" (0x1004
// here, through the function engine/filesystem.h calls CreateFile).
//
// readFile (tools/compare.py: same 0.82) is the executable's but for its
// last call: the executable returns Read's result through an inlined
// function that returns a Result by value (the flag of the returned object,
// and the unwinding state 7 that destroys it). A local inline wrapper around
// the call gives the same instructions (0.89, the rest being the order of
// the locals on the stack); which function it was is not known (TFile's Read
// template, declared inline, is still called by this compiler), so the call
// is written directly.

#include "engine/localization/gamefilesystemproxy.h"

#include "engine/core/refcounted.h"
#include "engine/filesystem.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/result.h"

// 0x446240
Result GameFileSystemProxy::getFileSize(const char *path, unsigned int *size)
{
    unsigned long long fileSize;
    {
        Result result = g_fileSystem->GetFileSize(path, &fileSize, StoragePoint::NONE);
        if (result.failure)
            return result;
        result.inspected = true;
    }
    *size = (unsigned int)fileSize;
    return Result();
}

// 0x4463b0
// 0.867 (a one-element array for the file, levers ag
// and ba): the executable releases the file's counted pointer inline at both
// exits, where this build destroys the array through the compiler's `eh
// vector destructor iterator`, and flags the Result's temporaries in
// another slot; the calls and tests match. With the
// array's null stored again (lever dx; nullscan: the executable clears the
// slot twice); assigning null to a null pointer releases nothing.
Result GameFileSystemProxy::readFile(const char *path, void *buffer, unsigned int size)
{
    ref_ptr<TFile> file[1] = {NULL};
    file[0] = NULL;
    {
        Result result = g_fileSystem->CreateFile(file, path, StoragePoint::NONE, 0x1004);
        if (result.failure)
            return result;
        result.inspected = true;
    }
    return file[0].pointer->Read(buffer, size);
}
