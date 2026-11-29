// rgefile.h: a file of the game's own formats (RgeFile, by RTTI): the player's
// profiles and hotkeys, saved games and scenarios. It reads and writes
// through the C runtime's low-level files, either plain bytes or the bytes
// of the game's compressor, and counts what goes through so that a long load
// or save can let the rest of the program run (the cooperative callback).
//
// Original path: not known; engine/filesystem/rgefile.h is provisional (the
// Definitive Edition has Engine/FileSystem/RgeFile.cpp). The class name is
// from RTTI; openRead, openReadSubChunk, openWrite, openWriteAppend and
// readUncompressed, writeUncompressed and CooperativeCallback are the names
// the Definitive Edition recovered for the same functions; the others are
// ours, chosen to sort where the functions lie.

#pragma once

#include <stddef.h>

#include <functional>
#include <vector>

#include "engine/core/intrusivelist.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/result.h"

// Whether files are read and written through the compressor (0xaace1c,
// true; the game sets it again before it saves).
extern bool g_rgeFileCompression;

// 0x64 bytes.
class RgeFile : public RefCounted {
public:
    // Calls a function every time enough bytes have gone through the files
    // since it last did (0x1000). There is one; Engine::createContent has it
    // update the update manager.
    class CooperativeCallback {
    public:
        // The argument is not read: the interval is 0x1000.
        CooperativeCallback(unsigned int interval);     // 0x4665f0
        // Counts `count` bytes, and makes the call when it is due.
        void progress(int count);                       // 0x467440

        std::function<void()> m_callback;               // +0x0, does nothing until set
        unsigned int m_bytes;                           // +0x28, the bytes read and written so far
        unsigned int m_lastBytes;                       // +0x2c, m_bytes at the last call
        unsigned int m_interval;                        // +0x30
    };

    // A file open on a handle of the C runtime, of a size; `state` is the
    // compressor's (2: neither reading nor writing yet). The file goes in
    // the list of the open files.
    RgeFile(FilePath path, int handle, bool closeHandle, unsigned char state, int size); // 0x466670
    // Closes the file if it is open (inline; the deleting destructor,
    // 0x466970, expands it).
    ~RgeFile() override
    {
        if (m_open)
            close();
    }

    // Takes the file off the list, ends what the compressor was writing and
    // closes the handle if it is the file's to close.
    void close();                                                       // 0x466b50
    // The failure "<the text IDS_FAILED_TO_OPEN_FILE><name>".
    static Result failedToOpen(const char *name);                       // 0x466bb0
    // Opens a file of a path for reading, writing (from empty) or writing
    // on at its end, as a new RgeFile. openReadSubChunk reads `size` bytes
    // from an offset.
    static Result openRead(ref_ptr<RgeFile> *file, FilePath path);      // 0x466ca0
    static Result openReadSubChunk(ref_ptr<RgeFile> *file, FilePath path, unsigned int offset, int size); // 0x466e80
    static Result openWrite(ref_ptr<RgeFile> *file, FilePath path);     // 0x467080
    static Result openWriteAppend(ref_ptr<RgeFile> *file, FilePath path); // 0x467260
    // The handle moved to an offset from the start: "seek failed" when it
    // is not there. Its code lies in game/comm/commcommandlog.cpp, the
    // command log's chapters' (0x5a6a30); the name is ours.
    Result seek(int offset);
    // Reads and writes through the compressor, or the bytes as they are
    // while g_rgeFileCompression is false.
    Result read(void *data, int size);                                  // 0x467470
    Result readUncompressed(void *data, int size);                      // 0x4677c0
    // Sets what the cooperative callback calls.
    static void setCooperativeCallback(std::function<void()> callback); // 0x4678a0
    Result write(const void *data, int size);                           // 0x467910
    // What the compressor hands its output to; `context` is the file. -1
    // when the bytes could not all be written.
    static int writeCompressed(void *context, const void *data, unsigned int size); // 0x467af0
    Result writeUncompressed(const void *data, int size);               // 0x467b20

    int m_closedHandle;                     // +0x8, -1: the handle once the file is closed
    IntrusiveListLink<RgeFile> m_link;      // +0xc, in the list of the open files
    FilePath m_path;                        // +0x14
    bool m_closeHandle;                     // +0x24, the handle is closed with the file
    bool m_open;                            // +0x25
    int m_size;                             // +0x28, the bytes left to read (the compressed ones)
    std::vector<char> m_compressed;         // +0x2c, the compressed bytes of the whole file
    int m_compressedPosition;               // +0x38, how far the decoder is into them
    std::vector<char> m_buffer;             // +0x3c, the decoder's output, the encoder's
    int m_bufferPosition;                   // +0x48, how far the reader is into it
    unsigned char m_state;                  // +0x4c, 0 reading compressed, 1 writing compressed, 2 neither yet
    int m_chunkUsed;                        // +0x50, the bytes read of the 0x10000 the decoder gives at a time
    std::vector<char> m_coderState;         // +0x54, the state of the decoder or the encoder
    int m_handle;                           // +0x60, a handle of the C runtime's files
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RgeFile::CooperativeCallback, m_bytes) == 0x28, "");
static_assert(sizeof(RgeFile::CooperativeCallback) == 0x38, "");
static_assert(offsetof(RgeFile, m_link) == 0xc, "");
static_assert(offsetof(RgeFile, m_path) == 0x14, "");
static_assert(offsetof(RgeFile, m_size) == 0x28, "");
static_assert(offsetof(RgeFile, m_compressedPosition) == 0x38, "");
static_assert(offsetof(RgeFile, m_state) == 0x4c, "");
static_assert(offsetof(RgeFile, m_coderState) == 0x54, "");
static_assert(offsetof(RgeFile, m_handle) == 0x60, "");
static_assert(sizeof(RgeFile) == 0x64, "");
#endif
