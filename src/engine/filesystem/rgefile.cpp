// rgefile.cpp: the files of the game's own formats (rgefile.h).
//
// Original path: not known (provisional; the Definitive Edition's is
// Engine/FileSystem/RgeFile.cpp). The file runs from 0x4665f0 to 0x467c00:
// Result's file (engine/result.cpp) ends in front of it, and RgeStream's
// Read and Write (0x467c00, 0x467c70) start the next one. The compiler
// emitted the functions in the order of their decorated names: the
// constructors of CooperativeCallback (0x4665f0) and RgeFile (0x466670), the
// thunk of the open files' list's destructor (0x4667b0) and the instance of
// std::function's move assignment the callback's setter uses (0x4667c0), the
// deleting destructor (0x466970, the compiler's), the list's instances
// (InsertHead 0x466a20, Remove 0x466a70, RemoveAll 0x466ad0, ToLink
// 0x466b20), the members of the std::function of the callback's lambda
// (0x466b30, 0x466b40), then the members in lower case. The names openRead
// to openWriteAppend, readUncompressed and writeUncompressed are the
// Definitive Edition's; the others are ours, chosen to sort where they lie.
// Its static initialisers are 139 (0x4109a0, the list of the open files at
// 0xada1a4) and 140 (0x410980, the cooperative callback at 0xada1b0); its
// initialised data are g_rgeFileCompression (0xaace1c) and the key of the
// text of the failure to open (0xaace20).
//
// The open files' list's instances (intrusivelist.h: 0x4667b0, 0x466a20 to
// 0x466b20) are claimed below by explicit instantiation.
//
// Not written here, as they come from templates or from the compiler:
//   0x4667c0               std::function<void()>'s move assignment
//   0x466b30, 0x466b40     the std::function's wrapper of the lambda
// The deleting destructor (0x466970, the compiler's) is claimed below.

// _open, as the original calls it (the secure C runtime would warn).
#define _CRT_SECURE_NO_WARNINGS

#include "engine/filesystem/rgefile.h"

#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <sys/stat.h>

#include <functional>
#include <utility>
#include <vector>

#include "engine/compression/deflate.h"
#include "engine/core/intrusivelist.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/localization/localizationmanager.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "keptoutofline.h"

// Not reconstructed yet.

// The decoder of the game's files ("Ensemble data"; the encoder is
// engine/compression/deflate.cpp): the size of its state, and decoding from
// `input` at `inputOffset` (`*inputSize` bytes in, the bytes used out) into
// `output` (`*outputSize` wanted, the bytes made out), -2 for a failure
// (0x401d95, 0x401d9b). The executable's is hand-written assembly, not
// source; the browser's is platform/web/inflate.cpp.
unsigned int FUN_00401d95();
int FUN_00401d9b(const void *input, int inputOffset, int *inputSize, void *output, int outputOffset, int *outputSize,
                 void *state, int unk);

// Defined here.

bool g_rgeFileCompression = true;

// The key of the text in front of the name of a file that does not open.
static const char *s_failedToOpenKey = "IDS_FAILED_TO_OPEN_FILE";

// 0x4109a0 (static initialiser 139)
// The open files (0xada1a4), the one opened last first.
static IntrusiveList<RgeFile, &RgeFile::m_link> s_openFiles;

// 0x410980 (static initialiser 140)
// The one cooperative callback (0xada1b0).
static RgeFile::CooperativeCallback s_cooperativeCallback(0x1000);

// The size of an open file, which leaves the file at its start. Inline: the
// three openers expand it.
inline int fileSize(int handle)
{
    _lseek(handle, 0, SEEK_END);
    int size = _tell(handle);
    _lseek(handle, 0, SEEK_SET);
    return size;
}

// The text of a key of the string tables, "" when there is none. Inline:
// failedToOpen expands it.
inline const char *localizedText(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}

// 0x4665f0
RgeFile::CooperativeCallback::CooperativeCallback(unsigned int interval)
    : m_callback([] {}), m_bytes(0), m_lastBytes(0), m_interval(0x1000)
{
}

// 0x466670
RgeFile::RgeFile(FilePath path, int handle, bool closeHandle, unsigned char state, int size)
    : m_closedHandle(-1), m_path(std::move(path)), m_closeHandle(closeHandle), m_open(true), m_size(size),
      m_compressedPosition(0), m_bufferPosition(0), m_state(state), m_chunkUsed(0), m_handle(handle)
{
    s_openFiles.InsertHead(this);
}

// 0x4667b0
// The open files' list's destructor: a jump to RemoveAll.
template
IntrusiveList<RgeFile, &RgeFile::m_link>::~IntrusiveList();

// 0x466970 (deleting)
// The inline destructor, expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(RgeFile::~RgeFile);

// 0x466a20
template
void IntrusiveList<RgeFile, &RgeFile::m_link>::InsertHead(RgeFile *element);

// 0x466a70
template
void IntrusiveList<RgeFile, &RgeFile::m_link>::Remove(RgeFile *element);

// 0x466ad0
template
void IntrusiveList<RgeFile, &RgeFile::m_link>::RemoveAll();

// 0x466b20
template
IntrusiveListLink<RgeFile> *IntrusiveList<RgeFile, &RgeFile::m_link>::ToLink(RgeFile *element);

// 0x466b50
void RgeFile::close()
{
    s_openFiles.Remove(this);
    if (m_state == 1 && m_coderState.size() != 0) {
        Deflate(m_coderState.data(), NULL, 0, 1);
        DeflateEnd(m_coderState.data());
    }
    if (m_closeHandle) {
        _close(m_handle);
        m_handle = m_closedHandle;
    }
    m_open = false;
}

// 0x466bb0
Result RgeFile::failedToOpen(const char *name)
{
    return Result("", 0, String("%s%s", localizedText(s_failedToOpenKey), name).cString());
}

// 0x466ca0
Result RgeFile::openRead(ref_ptr<RgeFile> *file, FilePath path)
{
    String name = path.Resolve();
    int handle = _open(name.cString(), _O_RDONLY | _O_BINARY);
    if (handle < 0)
        return failedToOpen(name.cString());
    int size = fileSize(handle);
    *file = new RgeFile(std::move(path), handle, true, 2, size);
    return Result("", 0);
}

// 0x466e80
// The file read from an offset, `size` bytes of it.
Result RgeFile::openReadSubChunk(ref_ptr<RgeFile> *file, FilePath path, unsigned int offset, int size)
{
    String name = path.Resolve();
    int handle = _open(name.cString(), _O_RDONLY | _O_BINARY);
    if (handle < 0)
        return failedToOpen(name.cString());
    if (offset != _lseek(handle, offset, SEEK_SET))
        return Result("", 0, "lseek failed");
    *file = new RgeFile(std::move(path), handle, true, 2, size);
    return Result("", 0);
}

// 0x467080
Result RgeFile::openWrite(ref_ptr<RgeFile> *file, FilePath path)
{
    String name = path.Resolve();
    int handle = _open(name.cString(), _O_WRONLY | _O_APPEND | _O_CREAT | _O_TRUNC | _O_BINARY, _S_IREAD | _S_IWRITE);
    if (handle < 0)
        return failedToOpen(name.cString());
    int size = fileSize(handle);
    *file = new RgeFile(std::move(path), handle, true, 2, size);
    return Result("", 0);
}

// 0x467260
Result RgeFile::openWriteAppend(ref_ptr<RgeFile> *file, FilePath path)
{
    String name = path.Resolve();
    int handle = _open(name.cString(), _O_WRONLY | _O_APPEND | _O_CREAT | _O_BINARY, _S_IREAD | _S_IWRITE);
    if (handle < 0)
        return failedToOpen(name.cString());
    int size = fileSize(handle);
    *file = new RgeFile(std::move(path), handle, true, 2, size);
    return Result("", 0);
}

// 0x467440
void RgeFile::CooperativeCallback::progress(int count)
{
    m_bytes += count;
    if (m_bytes - m_lastBytes > m_interval) {
        m_lastBytes = m_bytes;
        m_callback();
    }
}

// 0x467470
// 0.947 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md).
// The first read takes the whole compressed file and decodes its first
// 0x10000 bytes; later ones decode the next ones as they are needed. An
// exception in the decoder is a failure.
Result RgeFile::read(void *data, int size)
{
    s_cooperativeCallback.progress(size);
    if (!g_rgeFileCompression) {
        if (size == 0)
            return Result("", 0);
        if (_read(m_handle, data, size) == size) {
            m_size -= size;
            return Result("", 0);
        }
        return Result("", 0, "Failed to read from file");
    }
    if (m_size <= 0)
        return Result("", 0, "Read past end of file");
    if (m_state != 0) {
        unsigned int stateSize = FUN_00401d95();
        m_coderState.clear();
        m_coderState.resize(stateSize * 2, 0);
        m_buffer.clear();
        m_buffer.resize(0x30000, 0);
        m_bufferPosition = 0;
        m_compressed.resize(m_size, 0);
        _read(m_handle, m_compressed.data(), m_size);
        m_compressedPosition = 0;
        int inputSize = m_size;
        int outputSize = 0x10000;
        try {
            if (FUN_00401d9b(m_compressed.data(), 0, &inputSize, m_buffer.data(), 0, &outputSize, m_coderState.data(),
                             1)
                == -2)
                return Result("", 0, "Decode failed");
        }
        catch (...) {
            return Result("", 0, "Ensemble data decompressor caused an exception");
        }
        m_compressedPosition += inputSize;
        m_state = 0;
    }
    char *out = static_cast<char *>(data);
    int used = m_chunkUsed;
    while (used + size >= 0x10000) {
        int part = 0x10000 - used;
        const char *in = m_buffer.data() + m_bufferPosition;
        for (int i = 0; i < part; i++)
            out[i] = in[i];
        int inputSize = m_size;
        int outputSize = 0x10000;
        try {
            if (FUN_00401d9b(m_compressed.data(), m_compressedPosition, &inputSize, m_buffer.data(), 0, &outputSize,
                             m_coderState.data(), 1)
                == -2)
                return Result("", 0, "Decode failed");
        }
        catch (...) {
            return Result("", 0, "Ensemble data decompressor caused an exception");
        }
        m_compressedPosition += inputSize;
        m_chunkUsed = 0;
        size -= part;
        out += part;
        m_bufferPosition = 0;
        used = 0;
    }
    if (size > 0) {
        const char *in = m_buffer.data() + m_bufferPosition;
        for (int i = 0; i < size; i++)
            out[i] = in[i];
        m_chunkUsed += size;
        m_bufferPosition += size;
    }
    return Result("", 0);
}

// 0x4677c0
Result RgeFile::readUncompressed(void *data, int size)
{
    s_cooperativeCallback.progress(size);
    if (_read(m_handle, data, size) != size)
        return Result("", 0, "Failed to read from file.");
    m_size -= size;
    return Result("", 0);
}

// 0x4678a0
void RgeFile::setCooperativeCallback(std::function<void()> callback)
{
    s_cooperativeCallback.m_callback = callback;
}

// 0x467910
// The first write starts the encoder, which hands its output to
// writeCompressed. The failure of a plain write says "read" (sic).
Result RgeFile::write(const void *data, int size)
{
    s_cooperativeCallback.progress(size);
    if (!g_rgeFileCompression) {
        if (size == 0)
            return Result("", 0);
        if (size != _write(m_handle, data, size))
            return Result("", 0, "Failed to read from file");
        return Result("", 0);
    }
    if (m_state != 1) {
        m_state = 1;
        unsigned int stateSize = DeflateStateSize();
        m_coderState.clear();
        m_coderState.resize(stateSize * 2, 0);
        m_buffer.clear();
        m_buffer.resize(0x20000);
        m_bufferPosition = 0;
        DeflateInit(m_coderState.data(), 75, 2, 1, m_buffer.data(), 0x10000, writeCompressed, this);
    }
    if (Deflate(m_coderState.data(), data, size, 0) == 2)
        return Result("", 0, "Failed to decode data");
    return Result("", 0);
}

// 0x467af0
int RgeFile::writeCompressed(void *context, const void *data, unsigned int size)
{
    s_cooperativeCallback.progress(size);
    return -(_write(static_cast<RgeFile *>(context)->m_handle, data, size) != size);
}

// 0x467b20
Result RgeFile::writeUncompressed(const void *data, int size)
{
    s_cooperativeCallback.progress(size);
    if (_write(m_handle, data, size) != size)
        return Result("", 0, "Failed to write to file.");
    return Result("", 0);
}
