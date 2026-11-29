// filesystem.cpp: see filesystem.h.
//
// The file runs from 0x81eba0 to 0x82a986, between engine/errorhandler.cpp
// (to 0x81eb94) and the operating system's services (TOSServices, whose
// file starts with templates at 0x82a990). The executable names the file in
// the error handler's calls (at 0x820060, 0x821360, 0x822b00, 0x824d20,
// 0x826e60 and 0x828670). Its functions lie in the order of their decorated
// names: the template functions first (`??$`: the lambda's invoker, then
// the standard library's helpers), the constructors and destructors, the
// members of the TArray instances (engine/core/tarray.h), of TFile and of
// TFileSystem by name, the standard library's `?_...` members, then the
// names in lower case. Its data follow the error handler's: the file system
// (0xddc690) and the buffer of paths (0xddc698).
//
// Every function of the file is written except the instances of the
// standard library's templates (std::vector, std::function and its wrapper
// of the lambda: from 0x81edb0 to 0x81f4d0, vector<TFileInfo>'s destruction
// of its elements at 0x81fb00, from 0x81fb60 to 0x81fca0, at 0x81ff60, from
// 0x829710 to 0x8299d0, at 0x829ff0) and the inline
// functions of filesystem.h that the compiler kept out of line: ~TYPE_81ed30
// (0x81ed30), TFileInfo's copy constructor (0x81f780), ~StoragePointInfo
// (0x81fd60) and TFile's deleting destructor (0x81ffc0).
//
// Differences from the executable that are understood (the rest are noted
// at their functions):
//   - the executable expands successes at some returns
//     where the compiler here would call the default constructor out of line
//     (CreateDirectory, EnableCompression, FillReadBuffer, Read(String *),
//     ResolveLocalePath, ResolvePath, SeekToEnd, SeekToStart,
//     calculateFileCrc32): the executable has no out-of-line default
//     constructor, its successes are all `Result("", 0)` (0x4327c0), and
//     with the file's successes written so, the inliner's choices are the
//     executable's (docs/levers.md);
//   - the reverse in the constructor (0x81f840): the executable calls
//     shared_ptr's assignment inside the inlined Result::operator=, the
//     compiler here inlines it;
//   - stack slots and register choices in Read, ReadWord, CheckFileSpec,
//     OpenFileInternal and FindAllMatchingFilesInternal.

// The copies of paths into the buffers of the shell use strcpy, which the
// compiler expands in place.
#define _CRT_SECURE_NO_WARNINGS

#include "engine/filesystem.h"

#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include <windows.h>
#include <shellapi.h>

#include "Decomp/Placeholders.h"
#include "engine/core/errors.h"
#include "engine/core/log.h"
#include "engine/core/crc32.h"
#include "engine/compression/deflate.h"
#include "engine/errorhandler.h"
#include "engine/filesystem/pathutils.h"
#include "engine/localization/localizationmanager.h"
#include "engine/result.h"
#include "engine/strings/formatargument.h"
#include "engine/strings/strings.h"
#include "keptoutofline.h"

// Not reconstructed yet.

// The inflater: the size of its state, and inflating from `input` at
// `inputOffset` (`*inputSize` bytes in, the bytes used out) into `output`
// (`*outputSize` wanted, the bytes made out); -2 for a failure
// (0x401d95, 0x401d9b). The executable's is hand-written assembly, not
// source; the browser's is platform/web/inflate.cpp.
unsigned int FUN_00401d95();
int FUN_00401d9b(const void *input, int inputOffset, int *inputSize, void *output, int outputOffset, int *outputSize,
                 void *state, int unk);

// Defined here.

TFileSystem *g_fileSystem;

// The buffer the program's directories are read into (0xddc698).
static char s_pathBuffer[0x2000];


// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x81f5a0
TFile::TFile(const String &name, HANDLE handle, unsigned int options, unsigned long long size)
{
    m_name = name;
    m_handle = handle;
    m_size = size;
    m_options = options;
    m_position = 0;
    m_lastCode = 0;
    m_lastError = 0;
    m_systemError = 0;
    m_open = true;
    m_writable = true;
    m_buffered = (options & 0x208) == 0x200;
    m_handleMoved = false;
    m_bufferLeft = 0;
    m_bufferUsed = 0;
    m_buffer = NULL;
    m_bufferNext = NULL;
    m_bufferPosition = 0;
    m_compression = 0;
    m_compressor = NULL;
    m_compressed = NULL;
    m_compressedSize = 0;
    m_compressedRead = 0;
    if ((options & 0x100) != 0) {
        if ((options & 0x208) == 0x200)
            m_buffered = false;
        static_cast<bool>(EnableCompression(true, 0));
    }
    if ((options & 0x10) != 0 && m_size > 0)
        static_cast<bool>(SeekToEnd());
    if (m_buffered)
        m_buffer = (char *)malloc(0x8000);
}

// 0x81f780
// TFileInfo's copy constructor (inline in filesystem.h): the copy this file
// calls.
KEPT_OUT_OF_LINE_CALLED(TFileInfo::TFileInfo);

// 0x81f840
// Same 0.83: the executable calls shared_ptr's assignment inside the
// inlined Result::operator=, which the compiler here inlines (see the top of
// the file).
TFileSystem::TFileSystem(Result &result) : m_lastResult(0), m_systemError(0), unk_0x2c(0), m_lastCloseSucceeded(true)
{
    char *path = NULL;
    if (_get_pgmptr(&path) != 0) {
        SetLastResult(FileResult::INIT_ERROR, true);
        return;
    }
    m_executablePath.Assign(path);
    DWORD length = GetCurrentDirectoryA(sizeof(s_pathBuffer), s_pathBuffer);
    if (length == 0 || length > sizeof(s_pathBuffer)) {
        SetLastResult(FileResult::INIT_ERROR, false);
        return;
    }
    m_currentDirectory.Assign(s_pathBuffer);
    AppendBackslash(m_currentDirectory);
    result = InitStoragePoints();
}

// 0x81fd60
// StoragePointInfo's destructor (the compiler's), kept out of line here.
KEPT_OUT_OF_LINE_CALLED(StoragePointInfo::~StoragePointInfo);

// 0x81fdf0, 0x81ffc0 (deleting)
TFile::~TFile()
{
    if (m_open)
        close();
    if (m_buffer != NULL) {
        free(m_buffer);
        m_buffer = NULL;
    }
    if (m_compressor != NULL) {
        free(m_compressor);
        m_compressor = NULL;
    }
    if (m_compressed != NULL) {
        free(m_compressed);
        m_compressed = NULL;
    }
}

// 0x81fea0
TFileSystem::~TFileSystem()
{
}

// TArray<TextRange>::Move expands copyBytes here (defined below, 0x826a00).
template <>
void TArray<TextRange>::Move(const TextRange *source, TextRange *destination, unsigned int count);

// 0x81ff50
// The members of the arrays CheckFileSpec uses that the executable keeps
// in this file (engine/core/tarray.h): instantiated here first.
template
TextRange &TArray<TextRange>::operator[](unsigned int index);

// 0x81fff0
template
void TArray<unsigned int>::Add(const unsigned int &value);

// 0x820020
template
TextRange &TArray<TextRange>::Add();

// 0x820060
Result TFileSystem::AddStoragePoint(StoragePoint point, const String &path, StoragePoint parent, unsigned int flags)
{
    if (path.Length() == 0) {
        String message("Failed to create storagePoint(%d) at empty path.", (unsigned int)point);
        g_errorHandler->Report(4, message.cString(), __FILE__, __LINE__); // :1536
        return SetLastResult(FileResult::INVALID_PATH, true);
    }
    if ((unsigned int)point < (unsigned int)StoragePoint::ROOT || (unsigned int)point >= m_storagePoints.size()) {
        String message("StoragePoint(%d) out of range(%d-%d)", (unsigned int)point, (unsigned int)StoragePoint::ROOT,
                       m_storagePoints.size());
        g_errorHandler->Report(4, message.cString(), __FILE__, __LINE__); // :1545
        return SetLastResult(FileResult::INVALID_STORAGE_POINT, true);
    }
    if ((unsigned int)parent >= m_storagePoints.size()) {
        String message("Parent storagePoint(%d) exceeds max limit (%d).", (unsigned int)parent, m_storagePoints.size());
        g_errorHandler->Report(4, message.cString(), __FILE__, __LINE__); // :1552
        return SetLastResult(FileResult::INVALID_STORAGE_POINT, true);
    }
    if (point == parent) {
        String message("Duplicate storagePoint (%d).", (unsigned int)point);
        g_errorHandler->Report(4, message.cString(), __FILE__, __LINE__); // :1559
        return SetLastResult(FileResult::INVALID_STORAGE_POINT, true);
    }
    if (parent != StoragePoint::NONE && !m_storagePoints[(unsigned int)parent].assigned) {
        String message("Parent storagePoint(%d) is not assigned.", (unsigned int)parent);
        g_errorHandler->Report(4, message.cString(), __FILE__, __LINE__); // :1567
        return SetLastResult(FileResult::INVALID_STORAGE_POINT, true);
    }
    unsigned int specFlags = (parent != StoragePoint::NONE ? 0x20 : 0) | 0x8000004;
    unsigned int specResult;
    if (!CheckFileSpec(path, specFlags, &specResult, NULL)) {
        String message("CheckFileSpec(%s, %u, %u) failed. ", path, specFlags, specResult);
        g_errorHandler->Report(4, message.cString(), __FILE__, __LINE__); // :1580
        return SetLastResult(FileResult::INVALID_STORAGE_POINT, true);
    }

    String fullPath(parent == StoragePoint::NONE ? "" : m_storagePoints[(unsigned int)parent].fullPath.cString());
    fullPath += path;
    RESULT_CHECK(CheckFileSpecLength(fullPath, true));
    bool localized = path.FindNoCase("<locale>", 0) != -1;
    bool underResources = path.StartsWith("resources\\");
    bool exists = EnsurePathExistsInternal(fullPath.cString(), (flags >> 1) & 1);
    if (!exists && (flags & 4) != 0) {
        // The executable passes the String itself through the `...` (a
        // bitwise copy of its 12 bytes, whose first word is the text);
        // its text is passed here, which the browser's compiler accepts.
        if (localized)
            return Result(0, "", 0, "FATAL: Storage Point #%d '%s' contains <locale> and cannot have PathMustExist.",
                          point, path.cString());
        return Result(0, "", 0, "FATAL: Storage Point #%d '%s' does not exist.", point, path.cString());
    }
    AppendBackslash(fullPath);
    m_storagePoints[(unsigned int)point].fullPath = fullPath;
    m_storagePoints[(unsigned int)point].path = path;
    m_storagePoints[(unsigned int)point].point = point;
    m_storagePoints[(unsigned int)point].parent = parent;
    m_storagePoints[(unsigned int)point].flags = flags;
    m_storagePoints[(unsigned int)point].exists = exists;
    m_storagePoints[(unsigned int)point].assigned = true;
    m_storagePoints[(unsigned int)point].localized = localized;
    m_storagePoints[(unsigned int)point].moddable = (flags >> 4) & 1;
    m_storagePoints[(unsigned int)point].underResources = underResources;
    return Result("", 0);
}

// 0x820650
// What it finds goes into `*result` (bit 31 while it is not done): 1 a
// drive and 2 its "X:", 4 a server's "\\server\share", 8 directories, 0x10 a
// relative path, 0x20 one from the root, 0x40 a directory ending in '.',
// 0x80 a file's name, 0x100 one with a name before its extension, 0x200 an
// extension, 0x400 a file in the root, 0x800 macros, 0x1000 and 0x2000
// macros in a directory and in the name, 0x4000 wildcards; the bits from
// 0x10000 up say what was wrong. In `flags` the low 15 bits forbid and the
// next 15 bits require these properties (bit n: 0x80, 0x100, 0x200, 0x2000,
// 0x10, 0x20, 0x40, 8, 1, 2, 4, 0x409, 0x800, 0x1000, 0x4000 in the order of
// the tests below).
//
// Same 0.89: the same tests, with the blocks laid out in another order
// and the locals in other stack slots. 0.882 with the
// arrays' empty Construct and Destruct out of sight (engine/core/
// tarray.cpp, as the executable calls them): the arrays' calls may
// write memory, and the frame's slots moved (the calls, tests and stores
// are the same).
Result TFileSystem::CheckFileSpec(const String &fileSpec, unsigned int flags, unsigned int *result,
                                  FileSpecParts *parts)
{
    FileSpecParts found;
    if (parts != NULL)
        *parts = found;
    *result = 0x80000000;
    unsigned int length = fileSpec.Length();
    if (length == 0) {
        *result = 0x80010000;
        return Result("", 0, "ErrEmptyFileSpec");
    }

    bool hasDrive = false;
    bool hasServer = false;
    bool hasPath = false;
    bool hasName = false;
    unsigned int start = 0;
    if (length > 1) {
        if (fileSpec[1] == ':') {
            if (!IsWindowsDriveLetter(fileSpec[0])) {
                *result = 0x80040000;
                return Result("", 0, "ErrInvalidVolumeName");
            }
            *result = 0x80000002;
            hasDrive = true;
            found.volume.length = 2;
            found.volume.text = fileSpec.cString();
            start = 2;
        }
        else if (fileSpec[0] == '\\' && fileSpec[1] == '\\') {
            if (length < 5 || fileSpec[2] == '\\' || fileSpec[2] == '/'
                || (fileSpec[3] == '\\' && (fileSpec[2] == '.' || fileSpec[2] == '?'))) {
                *result = 0x80040000;
                return Result("", 0, "ErrInvalidVolumeName");
            }
            *result = 0x80000004;
            found.volume.text = fileSpec.cString();
            hasServer = true;
            start = 2;
        }
    }

    // The positions of the separators, the components between them, and the
    // macros ("<...>") in the components.
    TArray<unsigned int> separators;
    TArray<TextRange> components;
    TArray<TextRange> macros;
    int state = 0;
    for (unsigned int i = start; i < length; ++i) {
        if (fileSpec[i] != '\\' && fileSpec[i] != '/') {
            if (state != 2) {
                TextRange &component = components.Add();
                component.text = &fileSpec[i];
                component.length = 1;
                state = 2;
            }
            else {
                ++components.m_data[components.m_count - 1].length;
            }
        }
        else {
            if (state == 1) {
                *result |= 0x20000;
                return Result("", 0, "ErrEmptyComponent");
            }
            separators.Add(i);
            state = 1;
        }
    }

    String unused;
    unsigned int componentCount = components.m_count;
    unsigned int first = 0;
    unsigned int firstSeparator = 0;
    const char *error;
    if (hasServer) {
        if (componentCount < 2) {
            *result |= 0x40000;
            error = "ErrInvalidVolumeName";
            return Result("", 0, error);
        }
        if (!isValidComponent(1, components[0], flags, result, &macros)) {
            *result |= 0x80000;
            return Result("", 0, "ErrInvalidServerName");
        }
        TextRange &share = components[1];
        if (!isValidComponent(2, share, flags, result, &macros)) {
            *result |= 0x100000;
            return Result("", 0, "ErrInvalidShareName");
        }
        first = 2;
        found.volume.length = share.length + 1 + separators[0];
        firstSeparator = 1;
    }

    unsigned int pathComponents = componentCount - first;
    if (pathComponents == 0) {
        if (separators.m_count - firstSeparator == 0)
            goto checkMacros;
    }
    else if ((flags & 0x8000) == 0) {
        unsigned int last = length - 1;
        if (fileSpec[last] != '\\' && fileSpec[last] != '/') {
            if (!isValidComponent(4, components[componentCount - 1], flags, result, &macros)) {
                *result |= 0x400000;
                return Result("", 0, "ErrInvalidFilename");
            }
            hasName = true;
            found.name = components.m_data[componentCount - 1];
            *result |= 0x100;
            for (unsigned int i = found.name.length; i != 0; --i) {
                if (found.name.text[i - 1] == '.') {
                    found.extension.text = found.name.text + i - 1;
                    *result |= 0x200;
                    found.extension.length = found.name.length - i + 1;
                    if (i == 1)
                        *result &= ~0x100;
                    break;
                }
            }
        }
    }
    if (pathComponents < 2 && (pathComponents != 1 || hasName)) {
        hasPath = false;
        if (!hasName)
            goto checkMacros;
    }
    else {
        hasPath = true;
    }
    if (fileSpec[start] == '\\' || fileSpec[start] == '/') {
        if (hasName && !hasPath) {
            *result |= 0x400;
            goto checkMacros;
        }
        if (!hasPath)
            goto checkMacros;
        *result |= 0x20;
    }
    else {
        if (!hasPath)
            goto checkMacros;
        *result |= 0x10;
    }
    for (unsigned int i = first; i < componentCount - hasName; ++i) {
        if (!isValidComponent(3, components[i], flags, result, &macros)) {
            *result |= 0x200000;
            return Result("", 0, "ErrInvalidPathName");
        }
    }
    found.path.text = &fileSpec[start];
    found.path.length = length - found.name.length - start;

checkMacros:
    if (macros.m_count != 0) {
        String macro;
        for (unsigned int i = 0; i < macros.m_count; ++i) {
            TextRange &range = macros[i];
            macro.Assign(range.text, range.length);
            if (!macro.EqualsNoCase("<locale>")) {
                *result |= 0x20000000;
                return Result("", 0, "ErrUnknownMacro");
            }
        }
    }
    *result &= 0x7fffffff;
    if (hasDrive)
        *result |= 1;
    if (hasPath)
        *result |= 8;
    if (hasName)
        *result |= 0x80;
    if (macros.m_count != 0)
        *result |= 0x800;
    if (parts != NULL) {
        found.flags = *result;
        *parts = found;
    }

    unsigned int what = *result;
    if ((flags & 0x7fff) != 0
        && (((what & 0x80) != 0 && (flags & 4) != 0) || ((what & 0x100) != 0 && (flags & 1) != 0)
            || ((what & 0x200) != 0 && (flags & 2) != 0) || ((what & 0x2000) != 0 && (flags & 8) != 0)
            || ((what & 8) != 0 && (flags & 0x80) != 0) || ((what & flags) & 0x40) != 0
            || ((what & flags) & 0x20) != 0 || ((what & flags) & 0x10) != 0
            || ((what & 1) != 0 && (flags & 0x100) != 0) || ((what & 2) != 0 && (flags & 0x200) != 0)
            || ((what & 4) != 0 && (flags & 0x400) != 0) || ((what & 0x409) != 0 && (flags & 0x800) != 0)
            || ((what & flags) & 0x4000) != 0 || ((what & 0x800) != 0 && (flags & 0x1000) != 0)
            || ((what & 0x1000) != 0 && (flags & 0x2000) != 0)))
        return Result("", 0, "CheckFileSpec failed");
    if ((flags & 0x7fff0000) != 0
        && (((what & 0x80) == 0 && (flags & 0x40000) != 0) || ((what & 0x100) == 0 && (flags & 0x10000) != 0)
            || ((what & 0x200) == 0 && (flags & 0x20000) != 0) || ((what & 0x2000) == 0 && (flags & 0x80000) != 0)
            || ((what & 8) == 0 && (flags & 0x800000) != 0) || ((what & 0x40) == 0 && (flags & 0x400000) != 0)
            || ((what & 0x20) == 0 && (flags & 0x200000) != 0) || ((what & 0x10) == 0 && (flags & 0x100000) != 0)
            || ((what & 1) == 0 && (flags & 0x1000000) != 0) || ((what & 2) == 0 && (flags & 0x2000000) != 0)
            || ((what & 4) == 0 && (flags & 0x4000000) != 0) || ((what & 0x409) == 0 && (flags & 0x8000000) != 0)
            || ((what & 0x4000) == 0 && (flags & 0x40000000) != 0)
            || ((what & 0x800) == 0 && (flags & 0x10000000) != 0)
            || ((what & 0x1000) == 0 && (flags & 0x20000000) != 0)))
        return Result("", 0, "CheckFileSpec failed");
    return Result("", 0);
}

// 0x821080
Result TFileSystem::CheckFileSpecLength(const String &fileSpec, bool unk)
{
    if (fileSpec.Length() == 0)
        return SetLastResult(FileResult::INVALID_PATH, true);
    return fileSpec.Length() >= MAX_PATH ? SetLastResult(FileResult::INVALID_PATH, true) : Result("", 0);
}

// 0x8211a0
Result TFileSystem::CheckFileSpecStringLength(const String &fileSpec, bool unk)
{
    if (fileSpec.Length() < 1)
        return SetLastResult(FileResult::INVALID_PATH, true);
    return Result("", 0);
}

// 0x821260
template
bool TArray<unsigned int>::CheckSize(unsigned int extra);

// 0x821290
template
bool TArray<TextRange>::CheckSize(unsigned int extra);

// 0x8212c0
void TFile::Close()
{
    if (m_compression != 0)
        EnableCompression(false, 0);
    CloseHandle(m_handle);
    m_open = false;
}

// 0x821360
// Same 0.92: the compiler here inlines one more release of a Result's
// failure, which the executable leaves to the destructor it calls.
void TFileSystem::CloseFile(TFile *file)
{
    if ((file->m_options & 0x100000) != 0)
        file->Flush();
    file->Close();
    m_lastCloseSucceeded = file->m_lastError == 0;
    unsigned int options = file->m_options;
    bool remove = (options >> 21) & 1;
    if (file->m_lastError != 0 && (options & 0x20000) != 0)
        remove = (options & 8) != 0 ? true : remove;
    if (((file->m_size == 0 && (options & 0x400000) != 0) || remove)
        && FileExists(file->m_name.cString(), StoragePoint::NONE))
        static_cast<bool>(DeleteFile(file->m_name.cString(), StoragePoint::NONE));
}

// 0x821490
int TFile::CompressedBufferFull(void *context, const void *data, unsigned int size)
{
    TFile *file = (TFile *)context;
    if (file == NULL) {
        g_errorHandler->Report(3, "null context in filesystem compressed buffer full", __FILE__, __LINE__); // :3789
        return 0;
    }
    if (!file->OpenCheck())
        return 0;
    if (data == NULL || size == 0) {
        file->SetLastResult(FileResult::INVALID_IO_PARAMETERS, true);
        return 0;
    }
    if (!file->m_writable)
        return 0;
    DWORD written = 0;
    BOOL ok = file->WriteRaw(data, size, &written);
    file->m_position += written;
    if (file->m_position > file->m_size)
        file->m_size = file->m_position;
    if (!ok || written != size) {
        if ((file->m_options & 0x10000) != 0)
            file->m_writable = false;
        file->SetLastResult(FileResult::WRITE_ERROR, false);
        return 1;
    }
    file->SetLastResult(FileResult::OK, false);
    return 0;
}

// 0x821620
// The copy goes to the target as it was given: its absolute path is made
// and checked, then not used.
Result TFileSystem::CopyDirectory(const String &source, const String &target)
{
    String sourcePath;
    RESULT_CHECK(makeAbsolutePath(String("%s\\*", source).cString(), &sourcePath));
    String targetPath;
    RESULT_CHECK(makeAbsolutePath(target.cString(), &targetPath));
    char to[1024];
    char from[1024];
    strcpy(from, sourcePath.cString());
    strcpy(to, target.cString());
    from[strlen(from) + 1] = 0;
    to[strlen(to) + 1] = 0;
    SHFILEOPSTRUCTA operation;
    operation.hwnd = NULL;
    operation.wFunc = FO_COPY;
    operation.pFrom = from;
    operation.pTo = to;
    operation.fFlags = FOF_SILENT | FOF_NOCONFIRMATION | FOF_NOERRORUI;
    operation.fAnyOperationsAborted = FALSE;
    operation.hNameMappings = NULL;
    operation.lpszProgressTitle = NULL;
    if (SHFileOperationA(&operation) != 0)
        return Result(0, "", 0, "Failed to copy directory '%s' to '%s'", source.cString(), target.cString());
    return Result("", 0);
}

// 0x821a50
template
TextRange *TArray<TextRange>::Create(unsigned int count);

// 0x821a70
Result TFileSystem::CreateDirectory(const char *fullPath)
{
    if (DirectoryExistsInternal(fullPath))
        return SetLastResult(FileResult::DIRECTORY_ALREADY_EXISTS, true);
    if (!::CreateDirectoryA(fullPath, NULL)) {
        // Makes the directory it lies in first.
        String parent(fullPath);
        unsigned int length = parent.Length();
        while (length != 0) {
            parent.ChopRight(1);
            --length;
            if (parent.EndsWith('\\') || parent.EndsWith('/')) {
                if (CreateDirectory(parent.cString())) {
                    if (::CreateDirectoryA(fullPath, NULL))
                        return SetLastResult(FileResult::OK, false);
                }
                break;
            }
        }
        return SetLastResult(FileResult::UNABLE_TO_CREATE_DIRECTORY, false);
    }
    return SetLastResult(FileResult::OK, false);
}

// 0x821be0
Result TFileSystem::CreateDirectory(const char *path, StoragePoint point)
{
    String fullPath;
    RESULT_CHECK(ResolvePath(point, path, &fullPath, true));
    RESULT_CHECK(CheckFileSpecLength(fullPath, true));
    RESULT_CHECK(CreateDirectory(fullPath.cString()));
    return Result("", 0);
}

// 0x821e20
Result TFileSystem::CreateFile(ref_ptr<TFile> *file, const FilePath &path)
{
    return OpenFileInternal(file, path.m_fileName.cString(), path.m_storagePoint, 0xa, false);
}

// 0x821e90
Result TFileSystem::CreateFile(ref_ptr<TFile> *file, const char *path)
{
    return OpenFileInternal(file, path, StoragePoint::NONE, 0xa, false);
}

// 0x821ef0
Result TFileSystem::CreateFile(ref_ptr<TFile> *file, const char *path, StoragePoint point, unsigned int options)
{
    return OpenFileInternal(file, path, point, options, false);
}

// 0x821f60
Result TFileSystem::DeleteDirectory(const char *path, DeleteRule rule, StoragePoint point)
{
    String fullPath;
    RESULT_CHECK(ResolvePath(point, path, &fullPath, true));
    RESULT_CHECK(CheckFileSpecLength(fullPath, true));
    if (!DirectoryExists(fullPath.cString(), StoragePoint::NONE))
        return Result("", 0, "No such directory");
    return DeleteDirectoryInternal(fullPath.cString(), rule);
}

// 0x822150
// Rule 1 removes the directories below first, rule 2 their files as well;
// rule 2 fails when anything could not be removed, rule 1 only when nothing
// was.
//
// Same 0.94: the locals in other stack slots, and the offset of the
// directory in the loop counted from another start. The
// path ends with one backslash, the executable's "\\" at 0x9aed84 (checked
// by strscan: compare.py reads a text as an address).
Result TFileSystem::DeleteDirectoryInternal(const char *fullPath, DeleteRule rule)
{
    String path(fullPath);
    path.EnsureEndsWith("\\");
    if (!DirectoryExistsInternal(path.cString()))
        RESULT_CHECK(SetLastResult(FileResult::DIRECTORY_DOESNT_EXIST, true));
    if (rule == 0) {
        if (!RemoveDirectoryA(path.cString()))
            RESULT_CHECK(SetLastResult(FileResult::UNABLE_TO_REMOVE_DIRECTORY, false));
        return SetLastResult(FileResult::OK, false);
    }
    if (rule != 2 && rule != 1)
        return Result("", 0, "Unhandled DeleteRule encountered inside TFileSystem::DeleteDirectoryInternal()");
    bool failed = false;
    bool removed = false;
    String pattern("%s*", path);
    if (rule == 2) {
        std::vector<TFileInfo> files;
        FindAllMatchingFiles(pattern.cString(), StoragePoint::NONE, &files, (FindFlags)0x10025);
        for (unsigned int i = 0; i < files.size(); ++i) {
            String file = files[i].name;
            if (!::DeleteFileA(file.cString())) {
                failed = true;
                SetLastResult(FileResult::ERROR_DELETING_FILE, false);
            }
            else {
                removed = true;
            }
        }
    }
    std::vector<TFileInfo> found;
    StringList directories;
    FindAllMatchingFiles(pattern.cString(), StoragePoint::NONE, &found, &directories, (FindFlags)6);
    unsigned int count = found.size();
    if (count >= 1) {
        for (int i = count; i > 0; --i) {
            TFileInfo directory = found[i - 1];
            String directoryPath("%s%s", *directories.get(directory.directory), directory.name);
            if (!RemoveDirectoryA(directoryPath.cString())) {
                failed = true;
                SetLastResult(FileResult::UNABLE_TO_REMOVE_DIRECTORY, false);
            }
            else {
                removed = true;
            }
        }
    }
    if (!RemoveDirectoryA(path.cString())) {
        failed = true;
        SetLastResult(FileResult::UNABLE_TO_REMOVE_DIRECTORY, false);
    }
    else {
        removed = true;
    }
    if (rule != 2)
        return removed ? Result("", 0) : Result("", 0, "Delete directory failed");
    return !failed ? Result("", 0) : Result("", 0, "Delete directory failed");
}

// 0x822aa0
Result TFileSystem::DeleteFile(const FilePath &path)
{
    return DeleteFile(path.m_fileName.cString(), path.m_storagePoint);
}

// 0x822b00
Result TFileSystem::DeleteFile(const char *path, StoragePoint point)
{
    String fullPath;
    RESULT_CHECK(ResolvePath(point, path, &fullPath, true));
    if (!::DeleteFileA(fullPath.cString())) {
        DWORD error = GetLastError();
        if (error != ERROR_FILE_NOT_FOUND) {
            if (error == ERROR_ACCESS_DENIED)
                g_errorHandler->Report(3, "DeleteFile Failure - access denied", __FILE__, __LINE__); // :2472
            return SetLastResult(FileResult::ERROR_DELETING_FILE, true);
        }
    }
    return SetLastResult(FileResult::OK, false);
}

// 0x822cb0
Result TFileSystem::DeleteFolder(const char *path)
{
    String fullPath;
    RESULT_CHECK(makeAbsolutePath(path, &fullPath));
    char from[2048];
    strcpy(from, fullPath.cString());
    from[strlen(from) + 1] = 0;
    SHFILEOPSTRUCTA operation;
    operation.pFrom = from;
    operation.fFlags = FOF_SILENT | FOF_NOCONFIRMATION | FOF_NOERRORUI;
    operation.hwnd = NULL;
    operation.wFunc = FO_DELETE;
    operation.pTo = "";
    operation.fAnyOperationsAborted = FALSE;
    operation.hNameMappings = NULL;
    operation.lpszProgressTitle = "";
    SHFileOperationA(&operation);
    return Result("", 0);
}

// 0x822f30
bool TFileSystem::DirectoryExists(const char *path, StoragePoint point)
{
    String fullPath;
    if (!ResolvePath(point, path, &fullPath, true))
        return false;
    if (!CheckFileSpecLength(fullPath, true))
        return false;
    return DirectoryExistsInternal(fullPath.cString());
}

// 0x823090
bool TFileSystem::DirectoryExistsInternal(const char *fullPath)
{
    DWORD attributes = GetFileAttributesA(fullPath);
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

// 0x8230c0
// 0.978 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md).
// See the top of the file.
Result TFile::EnableCompression(bool enable, unsigned int size)
{
    RESULT_CHECK(OpenCheck());
    if (enable && m_compression != 0)
        return Result("", 0);
    if (!enable && m_compression == 0)
        return Result("", 0);
    if (m_compression == 0) {
        if ((m_options & 0xc) == 4) {
            m_compressedSize = size;
            RESULT_CHECK(InitDecompression());
        }
        else if ((m_options & 4) == 0 && (m_options & 8) != 0) {
            return InitCompression();
        }
        // A file opened for reading is marked as asked for, though its
        // inflater is ready: the first Read makes another one.
        m_compression = 1;
        return Result("", 0);
    }
    if (m_compression == 3 && m_compressor != NULL) {
        if (Deflate(m_compressor, NULL, 0, 1) == 2)
            SetLastResult(FileResult::ERROR_COMPRESSING_DATA, true);
        DeflateEnd(m_compressor);
    }
    m_compression = 0;
    if (m_compressor != NULL) {
        free(m_compressor);
        m_compressor = NULL;
    }
    if (m_compressed != NULL) {
        free(m_compressed);
        m_compressed = NULL;
    }
    return Result("", 0);
}

// 0x823370
Result TFileSystem::EnsurePathExists(const char *path, StoragePoint point, bool create)
{
    String fullPath;
    RESULT_CHECK(ResolvePath(point, path, &fullPath, true));
    RESULT_CHECK(CheckFileSpecLength(fullPath, true));
    return EnsurePathExistsInternal(fullPath.cString(), create);
}

// 0x823540
Result TFileSystem::EnsurePathExists(const char *path, bool create)
{
    return EnsurePathExists(path, StoragePoint::NONE, create);
}

// 0x8235a0
Result TFileSystem::EnsurePathExistsInternal(const char *fullPath, bool create)
{
    if (DirectoryExistsInternal(fullPath))
        return Result("", 0);
    return create ? CreateDirectory(fullPath) : Result(0, "", 0, "Path doesn't exist: '%s'", fullPath);
}

// 0x8236e0
template
void TArray<unsigned int>::Expand(unsigned int extra);

// 0x823700
template
void TArray<TextRange>::Expand(unsigned int extra);

// 0x823720
bool TFileSystem::FileExists(const FilePath &path)
{
    return GetFileInfo(path.m_fileName.cString(), path.m_storagePoint, NULL, NULL, NULL, NULL);
}

// 0x8237d0
bool TFileSystem::FileExists(const char *path, StoragePoint point)
{
    return GetFileInfo(path, point, NULL, NULL, NULL, NULL);
}

// 0x823880
Result TFile::FillReadBuffer()
{
    if (!m_buffered) {
        SetLastResult(FileResult::BUFFERING_NOT_ENABLED, true);
        return Result("", 0, "Buffering not enabled");
    }
    unsigned long long size = m_size - m_position;
    m_bufferNext = m_buffer;
    m_bufferPosition = m_position;
    if (size > 0x8000)
        size = 0x8000;
    if (m_handleMoved) {
        m_handleMoved = false;
        LARGE_INTEGER distance;
        distance.QuadPart = m_position;
        LARGE_INTEGER moved;
        if (!SetFilePointerEx(m_handle, distance, &moved, FILE_BEGIN) || m_position != (unsigned long long)moved.QuadPart) {
            SetLastResult(FileResult::FILE_SEEK_ERROR, false);
            return Result("", 0, "File seek error");
        }
    }
    m_bufferLeft = (unsigned int)size;
    if ((unsigned int)size == 0)
        return Result("", 0);
    DWORD read = 0;
    BOOL ok = RawRead(m_buffer, (unsigned int)size, &read);
    m_bufferUsed = read;
    if (ok && read == (unsigned int)size)
        return Result("", 0);
    m_bufferLeft = read;
    SetLastResult(FileResult::READ_ERROR, false);
    return Result("", 0, "Read error");
}

// 0x823a60
void TFileSystem::FindAllMatchingFiles(const char *pattern, std::vector<TFileInfo> *found, FindFlags flags)
{
    FindAllMatchingFiles(pattern, StoragePoint::NONE, found, NULL, flags);
}

// 0x823a80
// With the flag 0x40 each enabled mod that has files for the storage point
// is searched first, through the file system's global.
void TFileSystem::FindAllMatchingFiles(const char *pattern, StoragePoint point, std::vector<TFileInfo> *found,
                                       StringList *directories, FindFlags flags)
{
    if ((flags & 0x100) == 0) {
        found->clear();
        if (directories != NULL)
            directories->Clear();
    }
    String fullPath;
    if (ResolvePath(point, pattern, &fullPath, true)) {
        if ((flags & 3) != 0) {
            String directory = GetFolder(fullPath);
            String name = GetFileName(fullPath);
            if ((flags & 0x40) != 0) {
                unsigned int modCount = g_modManager->m_mods.size();
                for (unsigned int i = 0; i < modCount; ++i) {
                    ModPackage *mod = g_modManager->getMod(i);
                    if (mod != NULL && mod->m_isEnabled) {
                        std::vector<String> *files = mod->getFiles(point);
                        if (files != NULL && files->size() != 0) {
                            String modDirectory(mod->getDirectory(point));
                            g_fileSystem->FindAllMatchingFilesInternal(modDirectory, name, found, directories,
                                                                       (FindFlags)(flags | 0x100));
                        }
                    }
                }
            }
            FindAllMatchingFilesInternal(directory, name, found, directories, flags);
        }
    }
}

// 0x823d60
void TFileSystem::FindAllMatchingFiles(const char *pattern, StoragePoint point, std::vector<TFileInfo> *found,
                                       FindFlags flags)
{
    FindAllMatchingFiles(pattern, point, found, NULL, flags);
}

// 0x823d80
// Searches one directory, and with the flag 4 the directories below it.
// The case flags change the name after it was entered in the list, so they
// change nothing.
//
// Same 0.91: the locals in other stack slots and some blocks in another
// order.
// `directoryIndex` is declared at its first use
// (declup.py): 0.917.
void TFileSystem::FindAllMatchingFilesInternal(String directory, const String &pattern,
                                               std::vector<TFileInfo> *found, StringList *directories,
                                               FindFlags flags)
{
    bool firstFound = true;
    bool wantFiles = (flags & 1) != 0;
    bool wantDirectories = (flags >> 1) & 1;
    bool recurse = (flags >> 2) & 1;
    bool skipForbidden = (flags >> 5) & 1;
    bool fullNames = (flags >> 16) & 1;
    bool lowerCase = (flags >> 17) & 1;
    bool upperCase = (flags >> 18) & 1;
    bool unique = (flags >> 6) & 1;
    StringList subdirectories;
    String searchSpec = directory + pattern;
    String extension;
    if (pattern.Length() > 0)
        extension = GetExtension(pattern);
    WIN32_FIND_DATAA data;
    HANDLE find = FindFirstFileA(searchSpec.cString(), &data);
    if (find == INVALID_HANDLE_VALUE)
        return;
    int directoryIndex = -1;
    do {
        std::string name(data.cFileName);
        bool isDirectory = (data.dwFileAttributes >> 4) & 1;
        // "*.abc" also finds "x.abcd": the extension must be the same.
        if (extension.Length() > 0 && !extension.EndsWith("*")) {
            if (!GetExtension(name.c_str()).EqualsNoCase(extension.cString()))
                continue;
        }
        if (isDirectory) {
            if (data.cFileName[0] == '.')
                continue;
            if (recurse)
                subdirectories.Add(name.c_str());
            if (!wantDirectories)
                continue;
        }
        else {
            if (!wantFiles)
                continue;
            if (skipForbidden && IsForbiddenFile(name.c_str())) {
                if (DAT_00af5894 != NULL)
                    g_log->log(__FILEW__, __LINE__, "Mod", true, // :2241
                                      "FindAllMatchingFilesInternal rejected forbidden file: %s", data.cFileName);
                continue;
            }
        }
        if (firstFound && directories != NULL) {
            directoryIndex = directories->Add(directory);
            firstFound = false;
        }
        unsigned long long size;
        if (!isDirectory)
            size = (unsigned long long)data.nFileSizeHigh << 32 | data.nFileSizeLow;
        else
            size = 0;
        unsigned int attributes = TranslateAttributes(data.dwFileAttributes);
        FileTime created;
        FileTime modified;
        GetFileTimeFromOSFileTime(&data.ftCreationTime, &created);
        GetFileTimeFromOSFileTime(&data.ftLastWriteTime, &modified);
        if (unique) {
            unsigned int count = found->size();
            for (unsigned int i = 0; i < count; ++i) {
                if ((*found)[i].name.EqualsNoCase(name.c_str()))
                    goto next;
            }
        }
        {
            TFileInfo info;
            info.name.Assign((fullNames ? directory + name.c_str() : String(name.c_str())).cString());
            info.size = size;
            info.attributes = attributes;
            info.directory = directoryIndex;
            info.created = created;
            info.modified = modified;
            found->push_back(info);
            if (lowerCase)
                info.name.ConvertToLower();
            if (upperCase)
                info.name.ConvertToUpper();
        }
    next:;
    } while (FindNextFileA(find, &data));
    if (FindClose(find)) {
        for (unsigned int i = 0; i < subdirectories.m_Strings.size(); ++i) {
            String path("%s%s\\", directory, *subdirectories.get(i));
            FindAllMatchingFilesInternal(path, pattern, found, directories, flags);
        }
        static_cast<bool>(SetLastResult(FileResult::OK, false));
    }
}

// 0x824820
Result TFile::Flush()
{
    RESULT_CHECK(OpenCheck());
    if (!FlushFileBuffers(m_handle)) {
        SetLastResult(FileResult::FLUSH_ERROR, false);
        return Result("", 0, "Flush error");
    }
    return Result("", 0);
}

// 0x8249b0
// The same code for both element types; the linker kept one.
template
unsigned int TArray<TextRange>::GetCapacity(unsigned int extra);

// 0x8249f0
Result TFileSystem::GetFileInfo(const char *path, StoragePoint point, unsigned long long *size,
                                unsigned int *attributes, FileTime *created, FileTime *modified)
{
    String fullPath;
    RESULT_CHECK(ResolvePath(point, path, &fullPath, true));
    WIN32_FIND_DATAA data;
    HANDLE find = FindFirstFileA(fullPath.cString(), &data);
    if (find == INVALID_HANDLE_VALUE || !FindClose(find))
        return SetLastResult(FileResult::ERROR_FINDING_FILE, false);
    if (size != NULL)
        *size = data.nFileSizeLow | (unsigned long long)data.nFileSizeHigh << 32;
    if (attributes != NULL)
        *attributes = TranslateAttributes(data.dwFileAttributes);
    if (created != NULL)
        GetFileTimeFromOSFileTime(&data.ftCreationTime, created);
    if (modified != NULL)
        GetFileTimeFromOSFileTime(&data.ftLastWriteTime, modified);
    return SetLastResult(FileResult::OK, false);
}

// 0x824c40
// Same 0.90: the executable also keeps the address of its result in a
// local, which nothing in the source here makes the compiler do.
Result TFileSystem::GetFileSize(const FilePath &path, unsigned long long *size)
{
    return GetFileSize(path.m_fileName.cString(), size, path.m_storagePoint);
}

// 0x824cb0
Result TFileSystem::GetFileSize(const char *path, unsigned long long *size, StoragePoint point)
{
    return GetFileInfo(path, point, size, NULL, NULL, NULL);
}

// 0x824d20
bool TFileSystem::GetFileTimeFromOSFileTime(const FILETIME *osTime, FileTime *time)
{
    bool converted = false;
    SYSTEMTIME universal;
    SYSTEMTIME local;
    if (FileTimeToSystemTime(osTime, &universal) && SystemTimeToTzSpecificLocalTime(NULL, &universal, &local)) {
        time->year = local.wYear;
        time->month = local.wMonth;
        time->day = local.wDay;
        time->hour = local.wHour;
        time->minute = local.wMinute;
        time->second = local.wSecond;
        converted = true;
    }
    else {
        g_errorHandler->Report(3, "GetFileTimeFromOSFileTime Failure", __FILE__, __LINE__); // :2438
    }
    return converted;
}

// 0x824dd0
const String &TFileSystem::GetStoragePointPath(StoragePoint point)
{
    if ((unsigned int)point >= (unsigned int)StoragePoint::ROOT && (unsigned int)point < m_storagePoints.size() && m_storagePoints[(unsigned int)point].assigned)
        return m_storagePoints[(unsigned int)point].fullPath;
    return m_noPath;
}

// 0x824e20
const String &TFileSystem::GetStoragePointRelativePath(StoragePoint point)
{
    if ((unsigned int)point >= (unsigned int)StoragePoint::ROOT && (unsigned int)point < m_storagePoints.size() && m_storagePoints[(unsigned int)point].assigned)
        return m_storagePoints[(unsigned int)point].path;
    return m_noPath;
}

// 0x824e70
Result TFile::InitCompression()
{
    if (m_compression != 0 && m_compression != 1)
        return Result(0, "", 0, "File compression error");
    m_compressor = calloc(DeflateStateSize(), 1);
    m_compressedSize = 0x10000;
    m_compressed = (char *)malloc(0x10000);
    DeflateInit(m_compressor, 75, 2, 1, m_compressed, m_compressedSize, CompressedBufferFull, this);
    m_compression = 3;
    return Result("", 0);
}

// 0x824f80
Result TFile::InitDecompression()
{
    if (m_compression != 0 && m_compression != 1)
        return Result(0, "", 0, "FileCompressionError");
    m_compressor = calloc(FUN_00401d95(), 1);
    if (m_compressedSize == 0)
        m_compressedSize = (unsigned int)m_size - (unsigned int)m_position;
    if (m_position + m_compressedSize > m_size) {
        m_compression = 0;
        return SetLastResult(FileResult::READ_PAST_EOF, true);
    }
    m_compressed = (char *)malloc(m_compressedSize);
    unsigned int size = m_compressedSize;
    DWORD read = 0;
    BOOL ok = RawRead(m_compressed, size, &read);
    m_position += read;
    if (!ok || read != size) {
        m_compression = 0;
        return SetLastResult(FileResult::READ_ERROR, false);
    }
    m_compressedRead = 0;
    m_compression = 2;
    return SetLastResult(FileResult::OK, false);
}

// 0x8250b0
Result TFileSystem::InitStoragePoints()
{
    m_noPath = "";
    for (int i = 0; i <= (int)StoragePoint::LOC_STRINGS; ++i) {
        StoragePointInfo info;
        m_storagePoints.push_back(info);
    }
    m_storagePoints[(unsigned int)StoragePoint::NONE].assigned = true;
    m_storagePoints[(unsigned int)StoragePoint::NONE].exists = true;
    m_storagePoints[(unsigned int)StoragePoint::NONE].point = StoragePoint::NONE;
    RESULT_CHECK(AddStoragePoint(StoragePoint::ROOT, m_currentDirectory, StoragePoint::NONE, 0x14));
    if (GetTempPathA(sizeof(s_pathBuffer), s_pathBuffer) != 0)
        RESULT_CHECK(AddStoragePoint(StoragePoint::TEMP_FILES, s_pathBuffer, StoragePoint::NONE, 0));
    RESULT_CHECK(AddStoragePoint(StoragePoint::MODS, "mods\\", StoragePoint::ROOT, 2));
    RESULT_CHECK(AddStoragePoint(StoragePoint::SAVEGAMES, "savegame\\", StoragePoint::ROOT, 0x12));
    RESULT_CHECK(AddStoragePoint(StoragePoint::MP_SAVEGAMES, "savegame\\multi\\", StoragePoint::ROOT, 0x12));
    RESULT_CHECK(AddStoragePoint(StoragePoint::REGRESSION_SAVES, "regression\\", StoragePoint::SAVEGAMES, 0));
    RESULT_CHECK(AddStoragePoint(StoragePoint::PROFILE, "profiles\\", StoragePoint::ROOT, 2));
    RESULT_CHECK(AddStoragePoint(StoragePoint::AI, "resources\\_common\\ai\\", StoragePoint::ROOT, 0x12));
    RESULT_CHECK(AddStoragePoint(StoragePoint::CAMPAIGN, "resources\\_common\\campaign\\", StoragePoint::ROOT, 0x12));
    RESULT_CHECK(AddStoragePoint(StoragePoint::RETAIL_CAMPAIGNS, "resources\\_common\\drs\\retail-campaigns\\", StoragePoint::ROOT,
                                 0x14));
    RESULT_CHECK(AddStoragePoint(StoragePoint::CREDITS, "resources\\_common\\credits\\", StoragePoint::ROOT, 4));
    RESULT_CHECK(AddStoragePoint(StoragePoint::DAT, "resources\\_common\\dat\\", StoragePoint::ROOT, 0x14));
    RESULT_CHECK(AddStoragePoint(StoragePoint::DRS, "resources\\_common\\drs\\", StoragePoint::ROOT, 0x14));
    RESULT_CHECK(AddStoragePoint(StoragePoint::FONTS, "resources\\_common\\fonts\\", StoragePoint::ROOT, 0x14));
    RESULT_CHECK(AddStoragePoint(StoragePoint::MOVIES, "resources\\_common\\movies\\", StoragePoint::ROOT, 0x14));
    RESULT_CHECK(AddStoragePoint(StoragePoint::SLP, "resources\\_common\\slp\\", StoragePoint::ROOT, 0x14));
    RESULT_CHECK(AddStoragePoint(StoragePoint::SCENARIO, "resources\\_common\\scenario\\", StoragePoint::ROOT, 0x12));
    RESULT_CHECK(AddStoragePoint(StoragePoint::SOUND_CIV, "resources\\_common\\sound\\civ\\", StoragePoint::ROOT, 0x14));
    RESULT_CHECK(AddStoragePoint(StoragePoint::SOUND_MUSIC, "resources\\_common\\sound\\music\\", StoragePoint::ROOT, 0x14));
    RESULT_CHECK(AddStoragePoint(StoragePoint::SOUND_STREAM, "resources\\_common\\sound\\stream\\", StoragePoint::ROOT, 0x14));
    RESULT_CHECK(AddStoragePoint(StoragePoint::SOUND_TERRAIN, "resources\\_common\\sound\\terrain\\", StoragePoint::ROOT, 0x14));
    RESULT_CHECK(AddStoragePoint(StoragePoint::TERRAIN, "resources\\_common\\terrain\\", StoragePoint::ROOT, 0x14));
    RESULT_CHECK(AddStoragePoint(StoragePoint::TEXTURES, "resources\\_common\\textures\\", StoragePoint::ROOT, 0x14));
    RESULT_CHECK(AddStoragePoint(StoragePoint::RANDOM_MAP_SCRIPTS, "resources\\_common\\random-map-scripts\\", StoragePoint::ROOT, 0x14));
    RESULT_CHECK(AddStoragePoint(StoragePoint::COMMON_STRINGS, "resources\\_common\\strings\\", StoragePoint::ROOT, 0x14));
    RESULT_CHECK(AddStoragePoint(StoragePoint::SHADERS, "resources\\_common\\shaders\\", StoragePoint::ROOT, 0x14));
    RESULT_CHECK(AddStoragePoint(StoragePoint(0x11), "resources\\_packages\\", StoragePoint::ROOT, 0x10));
    RESULT_CHECK(AddStoragePoint(StoragePoint::LOC_CAMPAIGN_MEDIA, "resources\\<locale>\\campaign\\media\\", StoragePoint::ROOT, 0x10));
    RESULT_CHECK(AddStoragePoint(StoragePoint::LOC_CAMPAIGN_SOUND, "resources\\<locale>\\campaign\\sound\\", StoragePoint::ROOT, 0x10));
    RESULT_CHECK(AddStoragePoint(StoragePoint::LOC_SCENARIO_SOUNDS, "resources\\<locale>\\sound\\scenario\\", StoragePoint::ROOT, 0x10));
    RESULT_CHECK(AddStoragePoint(StoragePoint::LOC_TAUNT, "resources\\<locale>\\sound\\taunt\\", StoragePoint::ROOT, 0x10));
    RESULT_CHECK(AddStoragePoint(StoragePoint::LOC_STRINGS, "resources\\<locale>\\strings\\", StoragePoint::ROOT, 0x10));
    return Result("", 0);
}

// 0x826050
bool TFile::IsEOF()
{
    return m_position >= m_size;
}

// 0x826070
// A file is forbidden unless its extension is one of the game's: the
// extension's first letters pick the candidates, compared letter by letter.
// The comparison for "scn" looks at the second letter twice (`extension[1]
// == 'n'` where the third is meant), so "scn" files are forbidden; kept.
bool TFileSystem::IsForbiddenFile(const String &name)
{
    String lowered(name);
    lowered.ConvertToLower();
    unsigned int length = lowered.Length();
    int dot = lowered.FindReverse('.');
    bool known = false;
    if (dot != -1 && length >= 4) {
        unsigned int count = length - dot - 1;
        String extension = lowered.Right(count);
        if (count > 4) {
            known = extension.StartsWith(String("aoe2"));
        }
        else {
            switch (count) {
            case 2:
                switch (extension[0]) {
                case 'a':
                    known = extension[1] == 'i';
                    break;
                case 'm':
                    known = extension[1] == 'm';
                    break;
                }
                break;
            case 3:
                switch (extension[0]) {
                case 'a':
                    if (extension[1] == 'i')
                        known = extension[2] == '2';
                    else if (extension[1] == 'v')
                        known = extension[2] == 'i';
                    break;
                case 'b':
                    known = extension[1] == 'l' && extension[2] == 'n';
                    break;
                case 'c':
                    if (extension[1] == 'o')
                        known = extension[2] == 'l';
                    else if (extension[1] == 'p')
                        known = extension[2] == 'n' || extension[2] == 'x';
                    break;
                case 'd':
                    if (extension[1] == 'a')
                        known = extension[2] == 't';
                    else if (extension[1] == 'e')
                        known = extension[2] == 'f';
                    break;
                case 'g':
                    known = extension[1] == 'a' && extension[2] == 'x';
                    break;
                case 'i':
                    known = extension[1] == 'n' && extension[2] == 'c';
                    break;
                case 'j':
                    known = extension[1] == 'p' && extension[2] == 'g';
                    break;
                case 'm':
                    if (extension[1] == 'g' || extension[1] == 's')
                        known = extension[2] == 'x';
                    else
                        known = extension[1] == 'p' && (extension[2] == 's' || extension[2] == '3');
                    break;
                case 'p':
                    if (extension[1] == 'a')
                        known = extension[2] == 'l';
                    else if (extension[1] == 'e')
                        known = extension[2] == 'r';
                    else
                        known = extension[1] == 'n' && extension[2] == 'g';
                    break;
                case 'r':
                    known = extension[1] == 'm' && extension[2] == 's';
                    break;
                case 's':
                    if (extension[1] == 'i')
                        known = extension[2] == 'n';
                    else if (extension[1] == 'c')
                        known = extension[1] == 'n' || extension[2] == 'x';
                    else
                        known = extension[1] == 'l' && extension[2] == 'p';
                    break;
                case 't':
                    if (extension[1] == 't')
                        known = extension[2] == 'f';
                    else
                        known = extension[1] == 'x' && extension[2] == 't';
                    break;
                case 'w':
                    known = extension[1] == 'm' && extension[2] == 'v';
                    break;
                }
                break;
            case 4:
                if (extension[3] == '2') {
                    switch (extension[0]) {
                    case 'c':
                        known = extension[1] == 'p' && extension[2] == 'x';
                        break;
                    case 'g':
                        known = extension[1] == 'a' && extension[2] == 'x';
                        break;
                    case 'm':
                        known = (extension[1] == 'g' || extension[1] == 's') && extension[2] == 'x';
                        break;
                    case 'p':
                        known = extension[1] == 'e' && extension[2] == 'r';
                        break;
                    case 'r':
                        known = extension[1] == 'm' && extension[2] == 's';
                        break;
                    case 's':
                        known = extension[1] == 'c' && extension[2] == 'x';
                        break;
                    }
                }
                else if (extension[0] == 'b') {
                    known = extension[1] == 'i' && extension[2] == 'n' && extension[3] == 'a';
                }
                else {
                    known = extension[0] == 'j' && extension[1] == 's' && extension[2] == 'o' && extension[3] == 'n';
                }
                break;
            }
        }
    }
    return !known;
}

// 0x826880
bool TFileSystem::IsStoragePointLocalized(StoragePoint point)
{
    if ((unsigned int)point >= m_storagePoints.size())
        return false;
    return m_storagePoints[(unsigned int)point].localized;
}

// 0x8268c0
bool TFileSystem::IsStoragePointModdable(StoragePoint point)
{
    if ((unsigned int)point >= m_storagePoints.size())
        return false;
    return m_storagePoints[(unsigned int)point].moddable;
}

// 0x826900
bool TFileSystem::IsWindowsDeviceName(const char *name, unsigned int length)
{
    if (length < 3)
        return false;
    if (length == 3 || name[3] == '.') {
        if (_strnicmp(name, "AUX", 3) == 0)
            return true;
        if (_strnicmp(name, "CON", 3) == 0)
            return true;
        if (_strnicmp(name, "PRN", 3) == 0)
            return true;
        if (_strnicmp(name, "NUL", 3) == 0)
            return true;
        return false;
    }
    if (length != 4 && name[4] != '.')
        return false;
    if (name[3] < '1' || name[3] > '9')
        return false;
    if (_strnicmp(name, "LPT", 3) == 0)
        return true;
    if (_strnicmp(name, "COM", 3) == 0)
        return true;
    return false;
}

// 0x8269b0
bool TFileSystem::IsWindowsDriveLetter(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

// 0x8269d0
int TFileSystem::LookupOpenFile(TFile *file)
{
    for (unsigned int i = 0; i < m_openFiles.size(); ++i) {
        if (m_openFiles[i].file == file)
            return i;
    }
    return -1;
}

// copyBytes (engine/strings/strings.h) as Move below expands it.
static __forceinline void copyBytesExpanded(char *destination, const char *source, unsigned int count)
{
    for (unsigned int i = 0; i != count; ++i)
        destination[i] = source[i];
}

// 0x826a00
// TArray's Move (engine/core/tarray.h) for this element: the executable
// expands copyBytes in this instance only (the others call it), so the
// instance is a specialisation with the same body and the loop forced
// inline (0.698 with the call).
template <>
void TArray<TextRange>::Move(const TextRange *source, TextRange *destination, unsigned int count)
{
    if (count != 0 && source != NULL && destination != NULL)
        copyBytesExpanded((char *)destination, (const char *)source, count * sizeof(TextRange));
}

// 0x826a40
Result TFileSystem::MoveFile(const FilePath &source, const FilePath &target, bool replace)
{
    if (replace)
        RESULT_CHECK(DeleteFile(target));
    String sourcePath = source.Resolve();
    String targetPath = target.Resolve();
    static_cast<bool>(CreateDirectory(GetFolder(targetPath).cString(), StoragePoint::NONE));
    if (!::MoveFileA(sourcePath.cString(), targetPath.cString()))
        return SetLastResult(FileResult::ERROR_RENAMING_FILE, false);
    return SetLastResult(FileResult::OK, false);
}

// 0x826c00
Result TFile::OpenCheck()
{
    if (!m_open) {
        SetLastResult(FileResult::FILE_NOT_OPEN, true);
        return Result("", 0, "File not open");
    }
    return Result("", 0);
}

// 0x826d10
Result TFileSystem::OpenFile(ref_ptr<TFile> *file, const FilePath &path, unsigned int options)
{
    return OpenFileInternal(file, path.m_fileName.cString(), path.m_storagePoint, options, false);
}

// 0x826d80
Result TFileSystem::OpenFile(ref_ptr<TFile> *file, const char *path)
{
    return OpenFileInternal(file, path, StoragePoint::NONE, 0x1004, false);
}

// 0x826df0
Result TFileSystem::OpenFile(ref_ptr<TFile> *file, const char *path, unsigned int options)
{
    return OpenFileInternal(file, path, StoragePoint::NONE, options, false);
}

// 0x826e60, 0x81eba0 (lambda)
// With `createParentDirectories` the directory of the file is made first. The
// lambda that makes it takes the directory of the file it opens, not of the
// path it is given, so a directory two levels deep that is missing makes it
// call itself without end.
//
// Same instructions as the binary (same 0.92) but for the stack slots of
// the locals, which the binary shares more tightly, and for the choice of
// OPEN_ALWAYS, which it computes with setne. The lambda's body, inlined in
// the std::function's invoker (_Invoker_functor::_Call, 0x81eba0), is the
// same code.
Result TFileSystem::OpenFileInternal(ref_ptr<TFile> *file, const char *path, StoragePoint point, unsigned int options,
                                     bool createParentDirectories)
{
    String fullPath;
    RESULT_CHECK(ResolvePath(point, path, &fullPath, (options & 0x8000000) == 0));
    unsigned int specResult;
    RESULT_CHECK(CheckFileSpec(fullPath, 0x44000, &specResult, NULL));
    if ((specResult & 0x800) != 0) {
        String localPath = fullPath;
        RESULT_CHECK(ResolveLocalePath(point, localPath, &fullPath));
    }
    RESULT_CHECK(CheckFileSpecStringLength(fullPath, false));

    DWORD access = (options >> 2) << 31;
    if ((options & 8) != 0)
        access |= GENERIC_WRITE;
    DWORD share = (options >> 12) & 1;
    if ((options & 0x2000) != 0)
        share |= FILE_SHARE_WRITE;
    if (access == 0) {
        SetLastResult(FileResult::INVALID_OPEN_OPTIONS, true);
        return Result("", 0, "FileResult::INVALID_OPEN_OPTIONS");
    }
    DWORD disposition;
    if ((options & 2) != 0)
        disposition = CREATE_ALWAYS;
    else
        disposition = (options & 1) != 0 ? OPEN_ALWAYS : OPEN_EXISTING;

    if (createParentDirectories) {
        std::function<void(String)> createDirectories = [&fullPath, &createDirectories](String path) {
            String directory = GetFolder(fullPath);
            directory = directory.SubString(0, directory.Length() - 1);
            if (!::CreateDirectoryA(directory.cString(), NULL) && GetLastError() != ERROR_ALREADY_EXISTS
                && GetLastError() == ERROR_PATH_NOT_FOUND) {
                createDirectories(directory);
                createDirectories(path);
            }
        };
        createDirectories(fullPath);
    }

    HANDLE handle = ::CreateFileA(fullPath.cString(), access, share, NULL, disposition, FILE_ATTRIBUTE_NORMAL, NULL);
    if (handle == INVALID_HANDLE_VALUE) {
        if (GetLastError() == ERROR_FILE_NOT_FOUND) {
            Result result = SetLastResult(FileResult::FILE_NOT_FOUND, false);
            result.prependFailure(__FILE__, __LINE__, String("File not found: '%s'", fullPath.cString()).cString()); // :3167
            return result;
        }
        Result result = SetLastResult(FileResult::ERROR_OPENING_FILE, false);
        result.prependFailure(__FILE__, __LINE__, String("File not found: '%s'", fullPath.cString()).cString()); // :3174
        return result;
    }
    LARGE_INTEGER size;
    size.QuadPart = 0;
    if (!GetFileSizeEx(handle, &size)) {
        SetLastResult(FileResult::ERROR_GETTING_FILE_INFO, false);
        return Result("", 0, "FileResult::ERROR_GETTING_FILE_INFO");
    }
    TFile *opened = new TFile(fullPath, handle, options, size.QuadPart);
    *file = opened;
    TOpenFile entry;
    entry.file = opened;
    entry.handle = handle;
    m_openFiles.push_back(entry);
    return Result("", 0);
}

// 0x8274b0
// Same 0.88: the executable keeps a flag for the Result of Write, as for
// a temporary that is destroyed conditionally; what makes it is not known.
bool TFile::Printf(const char *format, unsigned int count, FormatArgument **arguments)
{
    String text(format, count, arguments);
    return Write((const void *)text.cString(), text.Length());
}

// 0x8275d0
Result TFile::PutReadPosition(unsigned long long position)
{
    if (position == m_position)
        return Result("", 0);
    m_handleMoved = true;
    m_position = position;
    if (position < m_size && position >= m_bufferPosition && position < m_bufferPosition + m_bufferUsed) {
        m_bufferNext = m_buffer + (unsigned int)(position - m_bufferPosition);
        // The bytes left are counted from the buffer's position, not from
        // the new one.
        m_bufferLeft = m_bufferUsed - (unsigned int)m_bufferPosition;
        return Result("", 0);
    }
    ResetReadBuffer();
    return Result("", 0);
}

// 0x827720
BOOL TFile::RawRead(void *data, DWORD size, DWORD *read)
{
    return ReadFile(m_handle, data, size, read, NULL);
}

// 0x827740
// 0.910 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md).
// Reads up to a line feed, dropping carriage returns. A failed read of the
// unbuffered file ends the line as though it had ended there.
//
// Left: the Result temporaries
// in other stack slots.
Result TFile::Read(String *line)
{
    line->Clear(true);
    RESULT_CHECK(OpenCheck());
    if (m_position >= m_size)
        return Result("", 0, "Eof");
    char c = 0;
    while (line->Length() < 0xfffe) {
        if (IsEOF())
            return Result("", 0);
        if (m_buffered) {
            if (m_bufferLeft == 0)
                RESULT_CHECK(FillReadBuffer());
            c = *m_bufferNext++;
            ++m_position;
            --m_bufferLeft;
        }
        else if (!Read((void *)&c, 1)) {
            break;
        }
        if (c != '\r') {
            if (c == '\n')
                break;
            *line += c;
        }
    }
    return Result("", 0);
}

// 0x827a80
// Same 0.85: the Result temporaries in other stack slots.
Result TFile::Read(void *data, unsigned int size)
{
    char *destination = (char *)data;
    RESULT_CHECK(OpenCheck());
    if (size == 0)
        return Result("", 0);
    if (m_compression != 0) {
        if (m_compression == 3) {
            SetLastResult(FileResult::ERROR_MIXING_COMPRESSION, true);
            return Result("", 0, "FileResult::ERROR_MIXING_COMPRESSION");
        }
        if (m_compression == 1)
            RESULT_CHECK(InitDecompression());
        int compressedLeft = m_compressedSize - m_compressedRead;
        int inflated = size;
        if (FUN_00401d9b(m_compressed, m_compressedRead, &compressedLeft, data, 0, &inflated, m_compressor, 1) != -2
            && inflated == size) {
            m_compressedRead += compressedLeft;
            SetLastResult(FileResult::OK, false);
            return Result("", 0);
        }
        m_compression = 0;
        SetLastResult(FileResult::ERROR_DECOMPRESSING_DATA, true);
        return Result("", 0, "Error compressing data");
    }
    if (m_position + size > m_size)
        return SetLastResult(FileResult::READ_PAST_EOF, true);
    if (m_buffered) {
        while (size != 0) {
            unsigned int count = Min(+size, +m_bufferLeft);
            copyBytes(destination, m_bufferNext, count);
            destination += count;
            size -= count;
            m_bufferLeft -= count;
            m_bufferNext += count;
            m_position += count;
            if (size == 0)
                break;
            if (m_bufferLeft == 0)
                RESULT_CHECK(FillReadBuffer());
        }
        return Result("", 0);
    }
    DWORD read = 0;
    BOOL ok = RawRead(data, size, &read);
    m_position += read;
    if (!ok || read != size) {
        SetLastResult(FileResult::READ_ERROR, false);
        return Result("", 0, "Read error");
    }
    return SetLastResult(FileResult::OK, false);
}

// 0x827e40
// Same 0.79: the executable keeps `started` and the Result temporaries
// in other stack slots. Read(&c, 1) is the instance Read<char> (0x431d80).
// The line counter's pointer a one-element array, which puts it
// under the cookie where the executable keeps it (0.867).
Result TFile::ReadWord(String *word, unsigned int *line)
{
    RESULT_CHECK(OpenCheck());
    unsigned int noLine = 0;
    unsigned int *lines[1] = {line != NULL ? line : &noLine};
    word->Clear(true);
    char c = 0;
    bool started = false;
    do {
        if (IsEOF())
            return Result("", 0);
        if (m_buffered) {
            if (m_bufferLeft == 0)
                RESULT_CHECK(FillReadBuffer());
            c = *m_bufferNext++;
            ++m_position;
            --m_bufferLeft;
        }
        else {
            RESULT_CHECK(Read(&c, 1));
        }
        if (c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r') {
            if (c == '\n')
                ++*lines[0];
            if (started)
                return Result("", 0);
        }
        else {
            started = true;
            *word += c;
        }
    } while (word->Length() < 0xfffe);
    return Result("", 0, "Maxed out the string length");
}

// 0x828170
void TFile::ResetReadBuffer()
{
    m_bufferNext = m_buffer;
    m_bufferLeft = 0;
    m_bufferPosition = m_position;
}

// 0x828190
template
void TArray<TextRange>::Resize(unsigned int capacity);

// 0x828260
Result TFileSystem::ResolveLocalePath(StoragePoint point, const String &path, String *resolved)
{
    resolved->Clear(false);
    if (path.Length() == 0)
        return Result("", 0, "Invalid fileSpec");
    LocalizationManager *localization = g_localization;
    String language(localization->IsLanguageSet() ? localization->GetCurrentLanguage() : "en");
    String localized(path);
    localized.ReplaceNoCase("<locale>", language.cString(), 0);
    ModManager *mods = g_modManager;
    *resolved = mods != NULL ? mods->getFilePath(point, localized, 0) : localized;
    if (DirectoryExists(resolved->cString(), StoragePoint::NONE))
        return Result("", 0);
    if (FileExists(resolved->cString(), StoragePoint::NONE))
        return Result("", 0);
    if (language == "en")
        return Result("", 0, "Falling back to english");
    localized = path;
    localized.ReplaceNoCase("<locale>", "en", 0);
    *resolved = mods != NULL ? g_modManager->getFilePath(point, localized, 0) : localized;
    if (DirectoryExists(resolved->cString(), StoragePoint::NONE) || FileExists(resolved->cString(), StoragePoint::NONE))
        return Result("", 0);
    return Result("", 0, "Failed to resolve locale");
}

// 0x828510
// The same without the mods, for ModManager: whether the file or directory
// was found. An empty path counts as found.
bool TFileSystem::ResolveLocalePathQuietly(StoragePoint point, const String &path, String *resolved)
{
    resolved->Clear(false);
    if (path.Length() == 0)
        return true;
    LocalizationManager *localization = g_localization;
    String language(localization->IsLanguageSet() ? localization->GetCurrentLanguage() : "en");
    *resolved = path;
    resolved->ReplaceNoCase("<locale>", language.cString(), 0);
    if (DirectoryExists(resolved->cString(), StoragePoint::NONE) || FileExists(resolved->cString(), StoragePoint::NONE))
        return true;
    if (language == "en")
        return false;
    *resolved = path;
    resolved->ReplaceNoCase("<locale>", "en", 0);
    return DirectoryExists(resolved->cString(), StoragePoint::NONE) || FileExists(resolved->cString(), StoragePoint::NONE);
}

// 0x828670
Result TFileSystem::ResolvePath(StoragePoint point, const char *path, String *resolved, bool allowMods)
{
    String fullPath;
    if (isNullOrEmpty(path))
        return SetLastResult(FileResult::INVALID_FILESPEC, true);
    if ((unsigned int)point >= m_storagePoints.size() || !m_storagePoints[(unsigned int)point].assigned) {
        FormatArgument argument((unsigned int)point);
        FormatArgument *arguments[] = {&argument};
        g_errorHandler->Error(2, "Illegal or Unassigned Storage Point (%d)", 1, arguments, __FILE__, __LINE__); // :1683
        fullPath.Assign(path);
        return SetLastResult(FileResult::INVALID_STORAGE_POINT, true);
    }
    StoragePointInfo &info = m_storagePoints[(unsigned int)point];
    if (point == StoragePoint::NONE) {
        fullPath.Assign(path);
    }
    else if (g_fileSystem->IsStoragePointModdable(point) && g_modManager != NULL && allowMods) {
        fullPath = g_modManager->getFilePath(point, path, 0);
    }
    else if (info.localized) {
        String localPath = info.path + path;
        RESULT_CHECK(ResolveLocalePath(point, localPath, &fullPath));
    }
    else {
        fullPath = g_fileSystem->GetStoragePointPath(point);
        fullPath += path;
    }
    *resolved = static_cast<String &&>(fullPath);
    return Result("", 0);
}

// 0x828950
Result TFileSystem::SaveMemoryToFile(const char *data, unsigned int size, const char *path, StoragePoint point,
                                     bool createParentDirectories)
{
    if (data == NULL || size == 0) {
        SetLastResult(FileResult::INVALID_BUFFER, true);
        return Result("", 0, "FileResult::INVALID_BUFFER");
    }
    ref_ptr<TFile> file;
    RESULT_CHECK(OpenFileInternal(&file, path, point, 0xa, createParentDirectories));
    RESULT_CHECK(file.pointer->Write(data, size));
    return Result("", 0);
}

// 0x828b50
Result TFile::Seek(unsigned long long position)
{
    RESULT_CHECK(OpenCheck());
    if (m_compression != 0) {
        SetLastResult(FileResult::ERROR_NO_COMPRESSED_SEEK, true);
        return Result("", 0, "Can't seek compressed file");
    }
    if (position > m_size) {
        SetLastResult(FileResult::INVALID_SEEK_POSITION, false);
        return Result("", 0, "Invalid seek position");
    }
    if (position == m_position)
        return Result("", 0);
    if (m_buffered)
        return PutReadPosition(position);
    LARGE_INTEGER distance;
    distance.QuadPart = position;
    if (SetFilePointerEx(m_handle, distance, (LARGE_INTEGER *)&m_position, FILE_BEGIN) && m_position == position)
        return SetLastResult(FileResult::OK, false);
    return SetLastResult(FileResult::FILE_SEEK_ERROR, false);
}

// 0x828d60
// Exact with the success written `Result("", 0)`, which the executable
// expands (the default constructor would be called out of line).
Result TFile::SeekToEnd()
{
    RESULT_CHECK(OpenCheck());
    if (m_compression != 0) {
        SetLastResult(FileResult::ERROR_NO_COMPRESSED_SEEK, true);
        return Result("", 0, "No compressed seek");
    }
    if (m_position >= m_size)
        return Result("", 0);
    if (m_buffered)
        return PutReadPosition(m_size);
    LARGE_INTEGER distance;
    distance.QuadPart = 0;
    if (SetFilePointerEx(m_handle, distance, (LARGE_INTEGER *)&m_position, FILE_END) && m_position == m_size)
        return SetLastResult(FileResult::OK, false);
    return SetLastResult(FileResult::FILE_SEEK_ERROR, false);
}

// 0x828f50
// Exact (as SeekToEnd).
Result TFile::SeekToStart()
{
    RESULT_CHECK(OpenCheck());
    if (m_compression != 0) {
        SetLastResult(FileResult::ERROR_NO_COMPRESSED_SEEK, true);
        return Result("", 0, "No compressed seek");
    }
    if (m_position == 0)
        return Result("", 0);
    if (m_buffered)
        return PutReadPosition(0);
    LARGE_INTEGER distance;
    distance.QuadPart = 0;
    if (SetFilePointerEx(m_handle, distance, (LARGE_INTEGER *)&m_position, FILE_BEGIN) && m_position == 0)
        return SetLastResult(FileResult::OK, false);
    return SetLastResult(FileResult::FILE_SEEK_ERROR, false);
}

// 0x829120
Result TFile::SetLastResult(int code, bool noSystemError)
{
    m_lastCode = code;
    if (code == 0)
        return Result("", 0);
    m_lastError = code;
    if (!noSystemError)
        m_systemError = GetLastError();
    return Result(0, "", 0, "File system error: %d", code);
}

// 0x8291f0
Result TFileSystem::SetLastResult(int code, bool noSystemError)
{
    m_lastResult = code;
    if (code == 0)
        return Result("", 0);
    if (!noSystemError)
        m_systemError = GetLastError();
    return Result(0, "", 0, "File Error %d", code);
}

// 0x8292c0
unsigned int TFileSystem::TranslateAttributes(DWORD attributes)
{
    unsigned int result = 0;
    if ((attributes & FILE_ATTRIBUTE_READONLY) != 0)
        result |= 1;
    if ((attributes & FILE_ATTRIBUTE_HIDDEN) != 0)
        result |= 2;
    if ((attributes & FILE_ATTRIBUTE_SYSTEM) != 0)
        result |= 4;
    if ((attributes & FILE_ATTRIBUTE_ARCHIVE) != 0)
        result |= 8;
    if ((attributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
        result |= 0x1000;
    return result;
}

// 0x829310
Result TFile::Write(const String &line)
{
    if (line.Length() != 0)
        RESULT_CHECK(Write(line.cString(), line.Length()));
    return Write((const void *)"\r\n", 2);
}

// 0x829410
Result TFile::Write(const void *data, unsigned int size)
{
    RESULT_CHECK(OpenCheck());
    if (size == 0)
        return Result("", 0);
    if (!m_writable)
        return Result("", 0, "Write Error");
    if (m_compression != 0) {
        if (m_compression == 2) {
            SetLastResult(FileResult::ERROR_MIXING_COMPRESSION, true);
            return Result("", 0, "FileResult::ERROR_MIXING_COMPRESSION");
        }
        if (m_compression == 1)
            RESULT_CHECK(InitCompression());
        if (Deflate(m_compressor, data, size, 0) == 2) {
            SetLastResult(FileResult::ERROR_COMPRESSING_DATA, true);
            return Result("", 0, "Error compressing data.");
        }
        SetLastResult(FileResult::OK, false);
        return Result("", 0);
    }
    DWORD written = 0;
    BOOL ok = WriteRaw(data, size, &written);
    m_position += written;
    if (m_position > m_size)
        m_size = m_position;
    if (!ok || written != size) {
        if ((m_options & 0x10000) != 0)
            m_writable = false;
        return SetLastResult(FileResult::WRITE_ERROR, false);
    }
    return SetLastResult(FileResult::OK, false);
}

// 0x8296f0
BOOL TFile::WriteRaw(const void *data, DWORD size, DWORD *written)
{
    return WriteFile(m_handle, data, size, written, NULL);
}

// 0x829a60
// 0.955 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md).
// See the top of the file.
Result TFileSystem::calculateFileCrc32(const FilePath &path, unsigned int *crc)
{
    ref_ptr<TFile> file;
    RESULT_CHECK(OpenFileInternal(&file, path.m_fileName.cString(), path.m_storagePoint, 0x1004, false));
    unsigned int left = (unsigned int)file.pointer->m_size;
    if (left == 0)
        return Result("", 0);
    unsigned int chunk = 0x40000;
    unsigned int bufferSize = Min(left, chunk);
    char *buffer = (char *)malloc(bufferSize);
    unsigned int value = *crc;
    while (left != 0) {
        unsigned int count = Min(+left, +bufferSize);
        RESULT_CHECK(file.pointer->Read(buffer, count));
        value = Crc32(buffer, count, value);
        left -= count;
    }
    if (buffer != NULL)
        free(buffer);
    *crc = value;
    return Result("", 0);
}

// 0x829d50
void TFile::close()
{
    if (m_open) {
        TFileSystem *fileSystem = g_fileSystem;
        fileSystem->CloseFile(this);
        int index = fileSystem->LookupOpenFile(this);
        if (index != -1)
            fileSystem->m_openFiles.erase(fileSystem->m_openFiles.begin() + index);
    }
}

// 0x829dc0
Result TFileSystem::copyFile(const char *source, const char *target, bool replace, StoragePoint point)
{
    String sourcePath;
    String targetPath;
    RESULT_CHECK(ResolvePath(point, source, &sourcePath, true));
    RESULT_CHECK(ResolvePath(point, target, &targetPath, true));
    if (!::CopyFileA(sourcePath.cString(), targetPath.cString(), !replace))
        return SetLastResult(FileResult::ERROR_COPYING_FILE, false);
    return SetLastResult(FileResult::OK, false);
}

// 0x82a040
Result TFileSystem::getFileCrc32(const FilePath &path, unsigned int *crc)
{
    *crc = 0;
    return calculateFileCrc32(path, crc);
}

// 0x82a0b0
Result TFileSystem::getFileInfo(const FilePath &path, TFileDetails *details)
{
    unsigned long long size;
    unsigned int attributes;
    FileTime created;
    FileTime modified;
    RESULT_CHECK(GetFileInfo(path.m_fileName.cString(), path.m_storagePoint, &size, &attributes, &created, &modified));
    TFileDetails found = {attributes, size, created, modified};
    *details = found;
    return Result("", 0);
}

// 0x82a280
bool TFileSystem::isValidComponent(int kind, const TextRange &component, unsigned int flags, unsigned int *result,
                                   TArray<TextRange> *macros)
{
    unsigned int length = component.length;
    const char *text = component.text;
    bool macrosAllowed = (flags & 0x1000) == 0;
    bool wildcardsAllowed = (flags & 0x4000) == 0;
    if (length < 1) {
        *result |= 0x20000;
        return false;
    }
    switch (kind) {
    case 0:
        if (length != 2) {
            *result |= 0x40000;
            return false;
        }
        break;
    case 1:
    case 2:
        if (length > 0x40) {
            *result |= 0x1000000;
            return false;
        }
        break;
    case 3:
    case 4:
        if (length > 0xf0) {
            *result |= 0x1000000;
            return false;
        }
        break;
    default:
        *result |= 0x80000000;
        return false;
    }
    if (IsWindowsDeviceName(text, length)) {
        *result |= 0x800000;
        return false;
    }
    bool inMacro = false;
    unsigned int dots = 0;
    unsigned int macroStart = 0;
    for (unsigned int i = 0; i < length; ++i) {
        unsigned char c = text[i];
        if (c < ' ' || c == ':' || c == '"' || c == '|') {
            *result |= 0x2000000;
            return false;
        }
        if (c == '?' || c == '*') {
            if (kind != 4 || !wildcardsAllowed) {
                *result |= 0x4000000;
                return false;
            }
            *result |= 0x4000;
        }
        if (c == '<') {
            if (!macrosAllowed) {
                *result |= 0x8000000;
                return false;
            }
            if (inMacro) {
                *result |= 0x10000000;
                return false;
            }
            inMacro = true;
            macroStart = i;
        }
        else if (c == '>') {
            if (!inMacro || i - macroStart <= 1) {
                *result |= 0x10000000;
                return false;
            }
            if (macros != NULL) {
                TextRange &macro = macros->Add();
                macro.text = text + macroStart;
                macro.length = i - macroStart + 1;
                *result |= kind == 4 ? 0x2000 : 0x1000;
            }
            inMacro = false;
        }
        else if (c == '.') {
            ++dots;
        }
    }
    if (inMacro) {
        *result |= 0x10000000;
        return false;
    }
    if (text[length - 1] == '.') {
        if (kind == 3) {
            if (dots == length && length > 2) {
                *result |= 0x40000000;
                return false;
            }
            *result |= 0x40;
        }
        else if (kind != 4 || dots == length) {
            *result |= 0x40000000;
            return false;
        }
    }
    return true;
}

// 0x82a4b0
Result TFileSystem::loadFileToMemoryBuffer(std::vector<char> &buffer, const FilePath &path)
{
    ref_ptr<TFile> file;
    RESULT_CHECK(OpenFileInternal(&file, path.m_fileName.cString(), path.m_storagePoint, 4, false));
    unsigned int size = (unsigned int)file.pointer->m_size;
    buffer.resize(size);
    RESULT_CHECK(file.pointer->Read(buffer.data(), size));
    return Result("", 0);
}

// 0x82a6b0
Result TFileSystem::makeAbsolutePath(const char *path, String *absolute)
{
    char buffer[1024];
    if (GetFullPathNameA(path, sizeof(buffer), buffer, NULL) == 0)
        return Result(0, "", 0, "Failed to rseolve absolute path for file: %s\n", path);
    *absolute = buffer;
    return Result("", 0);
}

// 0x82a7a0
FilePath TFileSystem::makeTempFilePath()
{
    char name[MAX_PATH];
    if (GetTempFileNameA(m_storagePoints[(unsigned int)StoragePoint::TEMP_FILES].fullPath.cString(), "tmp", 0, name) == 0)
        FatalOnFailure(Result("", 0, "GetTempFileNameA failed"));
    return {StoragePoint::TEMP_FILES, GetFileName(name)};
}
