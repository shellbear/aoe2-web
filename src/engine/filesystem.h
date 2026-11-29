// filesystem.h: the engine's file system. One object, made when the engine
// starts (a subsystem, engine/core/singleton.h), knows the program's path,
// the directory it runs in and the storage points: the numbered directories
// the game's files are in (the game's own, the temporary one, the logs, the
// mods, the saved games, the profiles, and the many directories of
// resources\, some of them per language through "<locale>"). It turns a path
// in a storage point into a file name of the operating system (looking in the
// language's directory and in the mods), opens files as TFile objects,
// finds, copies, moves and deletes files and directories, and reads whole
// files. TFile is an open file: buffered reading, writing, seeking, and
// reading or writing through the compressor.
//
// This is the boundary to the operating system: the logic is the game's and
// is rewritten exactly; the calls to Windows are made as the original makes
// them and the browser build implements those.
//
// Original path: engine/filesystem.cpp (the executable passes it to the error
// handler); the header's name is assumed. TFileSystem and TFile are named by
// RTTI (FilePath and StoragePoint, also by RTTI, have headers of their own);
// CheckFileSpec, DeleteDirectoryInternal, FindAllMatchingFilesInternal and
// GetFileTimeFromOSFileTime by the texts of their own messages; FileResult
// by the text "FileResult::INVALID_OPEN_OPTIONS". CheckFileSpecLength,
// CheckFileSpecStringLength, EnsurePathExists, FillReadBuffer,
// InitDecompression, OpenCheck, OpenFileInternal, Read, SaveMemoryToFile,
// SetLastResult, Write, loadFileToMemoryBuffer and makeAbsolutePath are the
// Definitive Edition's names for the same functions, recovered there from the
// texts of checked calls; they fall where the executable has the functions.
// Every other name is ours, chosen to fall in the order of the decorated
// names (engine/filesystem.cpp). Methods named CreateDirectory, CreateFile,
// DeleteFile and MoveFile are renamed by <windows.h> like the functions of
// Windows (CreateDirectoryA, ...), which is where their names sort.

#pragma once

#include <stddef.h>

#include <functional>
#include <vector>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/core/tarray.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/result.h"
#include "engine/strings/stringlist.h"
#include "engine/strings/strings.h"

struct FormatArgument;

// Not reconstructed yet.

// Defined by this file.

// The codes the file system and TFile record (the name is from the text
// "FileResult::INVALID_OPEN_OPTIONS"). The enumerators are the Definitive
// Edition's, whose binary names them; this build has one code fewer in front
// of FILE_NOT_OPEN and two fewer in front of INVALID_BUFFER, as the messages
// that go with the numbers show ("File not open" with 0x1e, "Invalid seek
// position" with 0x21, "FileResult::INVALID_BUFFER" with 0x29, "Flush error"
// with 0x2a, "Buffering not enabled" with 0x2f).
namespace FileResult {
enum : int {
    OK = 0,
    INIT_ERROR = 0x1,
    FILENAME_INVALID = 0x2,
    FILE_NOT_FOUND = 0x3,
    INVALID_PATH = 0x8,
    DIRECTORY_ALREADY_EXISTS = 0xa,
    DIRECTORY_DOESNT_EXIST = 0xb,
    UNABLE_TO_CREATE_DIRECTORY = 0xc,
    UNABLE_TO_REMOVE_DIRECTORY = 0xd,
    INVALID_FILESPEC = 0xe,
    INVALID_STORAGE_POINT = 0xf,
    ERROR_FINDING_FILE = 0x11,
    ERROR_DELETING_FILE = 0x12,
    ERROR_COPYING_FILE = 0x13,
    ERROR_RENAMING_FILE = 0x14,
    INVALID_OPEN_OPTIONS = 0x16,
    ERROR_OPENING_FILE = 0x17,
    ERROR_GETTING_FILE_INFO = 0x18,
    FILE_NOT_OPEN = 0x1e,
    FILE_SEEK_ERROR = 0x1f,
    INVALID_SEEK_POSITION = 0x21,
    INVALID_IO_PARAMETERS = 0x22,
    READ_PAST_EOF = 0x23,
    READ_ERROR = 0x24,
    WRITE_ERROR = 0x25,
    INVALID_BUFFER = 0x29,
    FLUSH_ERROR = 0x2a,
    ERROR_COMPRESSING_DATA = 0x2b,
    ERROR_DECOMPRESSING_DATA = 0x2c,
    ERROR_MIXING_COMPRESSION = 0x2d,
    ERROR_NO_COMPRESSED_SEEK = 0x2e,
    BUFFERING_NOT_ENABLED = 0x2f,
};
}

// What DeleteDirectoryInternal does with what the directory holds: 0 only
// removes the directory, 1 the directories below it first, 2 their files as
// well (the name is from the text "Unhandled DeleteRule encountered inside
// TFileSystem::DeleteDirectoryInternal()"). The values have no names; the
// fixed type keeps 1 and 2 in its range.
enum DeleteRule : int {
};

// What FindAllMatchingFiles looks for: 1 files, 2 directories, 4 the
// directories below as well, 0x20 skip the files the game does not read,
// 0x40 the mods too, 0x100 keep what the list holds, 0x10000 the names as
// the full path, 0x20000 in lower case, 0x40000 in upper case. Taken as an
// enumeration (its decorated name sorts behind a pointer's) of an unsigned
// type (its shifts are logical) and tested bit by bit.
enum FindFlags : unsigned int {
};

// A time of a file as six numbers of 16 bits: year, month, day, hour,
// minute, second (from the operating system's SYSTEMTIME).
struct FileTime {
    FileTime() : year(0), month(0), day(0), hour(0), minute(0), second(0) {}

    // Whether this time is earlier than another, and the time as a text
    // ("%d-%d-%d %d:%d:%d"): the date and time functions, in a unit of
    // their own (engine/filetime.cpp). The file screens' lists call them.
    bool operator<(const FileTime &other) const;   // 0x4375a0
    String toText() const;                          // 0x437610

    unsigned short year;    // +0x0
    unsigned short month;   // +0x2
    unsigned short day;     // +0x4
    unsigned short hour;    // +0x6
    unsigned short minute;  // +0x8
    unsigned short second;  // +0xa
};

// What getFileInfo finds out of a file.
struct TFileDetails {
    unsigned int attributes;        // +0x0, TFileSystem::TranslateAttributes
    unsigned long long size;        // +0x8
    FileTime created;               // +0x10
    FileTime modified;              // +0x1c
};

// A file FindAllMatchingFiles found. A class: /sdl clears one before its
// constructor runs. The copy constructor makes an empty one (without
// clearing its numbers) and assigns.
class TFileInfo {
public:
    TFileInfo() : size(0), attributes(0), directory(0) {}
    TFileInfo(const TFileInfo &other) { *this = other; }  // 0x81f780 (kept out of line)
    TFileInfo &operator=(const TFileInfo &other)
    {
        if (&other != this) {
            name = other.name;
            size = other.size;
            attributes = other.attributes;
            directory = other.directory;
            created = other.created;
            modified = other.modified;
        }
        return *this;
    }

    String name;                    // +0x0
    unsigned long long size;        // +0x10
    unsigned int attributes;        // +0x18, TFileSystem::TranslateAttributes
    int directory;                  // +0x1c, its directory's index in the list of directories, or -1
    FileTime created;               // +0x20
    FileTime modified;              // +0x2c
};

// A part of a text: where it starts and how long it is.
struct TextRange {
    const char *text;       // +0x0
    unsigned int length;    // +0x4
};

// The parts CheckFileSpec finds in a file name. Only the flags are not
// cleared by the constructor.
struct FileSpecParts {
    FileSpecParts()
    {
        volume.text = NULL;
        volume.length = 0;
        path.text = NULL;
        path.length = 0;
        name.text = NULL;
        name.length = 0;
        extension.text = NULL;
        extension.length = 0;
    }

    unsigned int flags;     // +0x0, what CheckFileSpec found
    TextRange volume;       // +0x4, "C:" or "\\server\share"
    TextRange path;         // +0xc, the directories
    TextRange name;         // +0x14, the file's name
    TextRange extension;    // +0x1c, from its last '.'
};

// What the file system knows of a storage point: its directory, how it was
// given, its parent and flags. The constructor and the destructor empty it;
// the destructor is inline and kept out of line (0x81fd60) for the vector.
struct StoragePointInfo {
    StoragePointInfo() { Reset(); }
    ~StoragePointInfo() { Reset(); }

    void Reset()
    {
        fullPath.Clear(false);
        path.Clear(false);
        point = (StoragePoint)-1;
        parent = (StoragePoint)-1;
        flags = 0;
        exists = false;
        assigned = false;
        localized = false;
        moddable = false;
        underResources = false;
    }

    String fullPath;        // +0x0, ending in '\'
    String path;            // +0xc, as it was given
    StoragePoint point;     // +0x18, its own number
    StoragePoint parent;    // +0x1c, the storage point it lies in
    unsigned int flags;     // +0x20, 2: made when missing, 4: must exist, 0x10: may be replaced by mods
    bool exists;            // +0x24, the directory was there (or was made)
    bool assigned;          // +0x25
    bool localized;         // +0x26, the path has "<locale>" in it
    bool moddable;          // +0x27, flag 0x10
    bool underResources;    // +0x28, the path starts with "resources\"
};

// An open file in the file system's list, and its handle. The constructor
// and the destructor clear it.
struct TOpenFile {
    TOpenFile() : file(NULL), handle(INVALID_HANDLE_VALUE) {}
    ~TOpenFile()
    {
        file = NULL;
        handle = INVALID_HANDLE_VALUE;
    }

    class TFile *file;      // +0x0
    HANDLE handle;          // +0x4
};

// The elements of a vector of the file system that nothing in this file
// fills (unk_0x78). The destructor resets the numbers before the String goes
// (0x81ed30, kept out of line for the vector).
struct TYPE_81ed30 {
    ~TYPE_81ed30()
    {
        unk_0xc = -1;
        unk_0x10 = 0;
        unk_0x18 = 0;
    }

    String unk_0x0;                 // +0x0
    int unk_0xc;                    // +0xc
    int unk_0x10;                   // +0x10
    unsigned long long unk_0x18;    // +0x18
};

class TFile : public RefCounted {
public:
    // Made by OpenFileInternal once the file is open: the name, the handle,
    // the options it was opened with and its size. With the option 0x100 it
    // is set up for compression, with 0x10 it moves to its end.
    TFile(const String &name, HANDLE handle, unsigned int options, unsigned long long size); // 0x81f5a0
    // Hands the file back to the file system when it is still open.
    virtual ~TFile();                                                       // 0x81fdf0, slot 1: 0x81ffc0

    // Ends the compression and closes the handle (TFileSystem::CloseFile).
    void Close();                                                           // 0x8212c0
    // What the deflater calls with a full buffer: writes it to the file
    // `context` is. 1 when the bytes could not all be written.
    static int CompressedBufferFull(void *context, const void *data, unsigned int size); // 0x821490
    // Turns compression on or off. Turned on, a file opened for reading only
    // reads `size` compressed bytes (all that is left for 0) and inflates
    // them; one opened for writing deflates what is written. Turned off, the
    // compressor is ended and its buffers freed.
    Result EnableCompression(bool enable, unsigned int size);              // 0x8230c0
    // Reads the next 32 KB, or what is left, into the read buffer.
    Result FillReadBuffer();                                                // 0x823880
    Result Flush();                                                         // 0x824820
    // Makes the deflater, and reads the compressed bytes for the inflater.
    Result InitCompression();                                               // 0x824e70
    Result InitDecompression();                                             // 0x824f80
    // Whether the position is at or behind the end.
    bool IsEOF();                                                           // 0x826050
    // Fails with "File not open" for a closed file.
    Result OpenCheck();                                                     // 0x826c00
    // Writes a formatted text; true when it worked.
    bool Printf(const char *format, unsigned int count, FormatArgument **arguments); // 0x8274b0
    // Moves to a position, keeping the read buffer when it holds it.
    Result PutReadPosition(unsigned long long position);                    // 0x8275d0
    // ReadFile on the handle.
    BOOL RawRead(void *data, DWORD size, DWORD *read);                      // 0x827720
    // Reads a line without its end.
    Result Read(String *line);                                              // 0x827740
    Result Read(void *data, unsigned int size);                             // 0x827a80
    // Reads the next word; counts the line feeds it passes into `*line`.
    Result ReadWord(String *word, unsigned int *line);                      // 0x827e40
    // Empties the read buffer at the position.
    void ResetReadBuffer();                                                 // 0x828170
    Result Seek(unsigned long long position);                               // 0x828b50
    Result SeekToEnd();                                                     // 0x828d60
    Result SeekToStart();                                                   // 0x828f50
    // Records a code and, unless `noSystemError`, the system's error number;
    // "File system error: %d" for a code that is not 0.
    Result SetLastResult(int code, bool noSystemError);                     // 0x829120
    // Writes a text and "\r\n".
    Result Write(const String &line);                                       // 0x829310
    Result Write(const void *data, unsigned int size);                      // 0x829410
    // WriteFile on the handle.
    BOOL WriteRaw(const void *data, DWORD size, DWORD *written);            // 0x8296f0
    // Hands the file back to the file system, which closes it.
    void close();                                                           // 0x829d50

    // Read and write a number of bytes through the functions above; called,
    // not inlined: their instances are 0x431d80 (Read<char>, kept by
    // engine/strings/strings.cpp) and 0x5494b0 (Write<char>).
    template <class T>
    Result Read(T *data, unsigned int count);
    template <class T>
    Result Write(const T *data, unsigned int count);
    // Read and write one value of its size; 0x42fe80 and 0x42fee0 are the
    // instances for a 4-byte T, kept by engine/strings/stringlist.cpp.
    template <class T>
    Result Read(T *value);
    template <class T>
    Result Write(const T *value);

    String m_name;                          // +0x8
    HANDLE m_handle;                        // +0x14
    unsigned long long m_size;              // +0x18
    unsigned int m_options;                 // +0x20, as OpenFileInternal was given them
    unsigned long long m_position;          // +0x28
    int m_lastCode;                         // +0x30, the last code (FileResult)
    int m_lastError;                        // +0x34, the last code that was not 0
    DWORD m_systemError;                    // +0x38
    bool m_open;                            // +0x3c
    bool m_writable;                        // +0x3d, cleared by a failed write with the option 0x10000
    bool m_buffered;                        // +0x3e, reads through m_buffer
    bool m_handleMoved;                     // +0x3f, the handle is not where the buffer ends
    unsigned int m_bufferLeft;              // +0x40, bytes of the buffer not read yet
    unsigned int m_bufferUsed;              // +0x44, bytes in the buffer
    char *m_buffer;                         // +0x48, 0x8000 bytes from malloc
    char *m_bufferNext;                     // +0x4c
    unsigned long long m_bufferPosition;    // +0x50, the position of the buffer's first byte
    int m_compression;                      // +0x58, 0 off, 1 asked for, 2 inflating, 3 deflating
    void *m_compressor;                     // +0x5c
    char *m_compressed;                     // +0x60, the compressed bytes, or the deflater's 64 KB
    unsigned int m_compressedSize;          // +0x64
    unsigned int m_compressedRead;          // +0x68, compressed bytes inflated so far
};

template <class T>
Result TFile::Read(T *data, unsigned int count)
{
    return Read((void *)data, count);
}

template <class T>
Result TFile::Write(const T *data, unsigned int count)
{
    return Write((const void *)data, count);
}

template <class T>
Result TFile::Read(T *value)
{
    return Read((void *)value, sizeof(T));
}

template <class T>
Result TFile::Write(const T *value)
{
    return Write((const void *)value, sizeof(T));
}

class TFileSystem;
// The file system (0xddc690).
extern TFileSystem *g_fileSystem;

class TFileSystem {
public:
    // Finds the program's path and directory and makes the storage points;
    // `result` gets the failure.
    TFileSystem(Result &result);                                            // 0x81f840
    ~TFileSystem();                                                         // 0x81fea0

    static Result create()
    {
        Result result;
        g_fileSystem = new TFileSystem(result);
        return result;
    }
    static Result destroy()
    {
        delete g_fileSystem;
        g_fileSystem = NULL;
        return Result("", 0);
    }

    // Gives a storage point its directory below its parent's. Flags: 2 make
    // the directory when it is missing, 4 fail when it is missing, 0x10 the
    // mods may replace it.
    Result AddStoragePoint(StoragePoint point, const String &path, StoragePoint parent, unsigned int flags); // 0x820060
    // Checks a file name and finds its parts. `flags` says what it may and
    // must be; `*result` gets what it is.
    static Result CheckFileSpec(const String &fileSpec, unsigned int flags, unsigned int *result,
                                FileSpecParts *parts);                      // 0x820650
    // INVALID_PATH for an empty name and one of 260 characters or more. The
    // second argument is not read.
    Result CheckFileSpecLength(const String &fileSpec, bool unk);           // 0x821080
    // INVALID_PATH for an empty name.
    Result CheckFileSpecStringLength(const String &fileSpec, bool unk);     // 0x8211a0
    // Closes a file TFile hands back: flushes it under the option 0x100000,
    // and deletes it under 0x200000 (0x400000 for an empty file).
    void CloseFile(TFile *file);                                            // 0x821360
    Result CopyDirectory(const String &source, const String &target);       // 0x821620
    // Makes a directory, and the directories it lies in.
    Result CreateDirectory(const char *fullPath);                           // 0x821a70
    Result CreateDirectory(const char *path, StoragePoint point);           // 0x821be0
    // Open a file for writing (options 0xa).
    Result CreateFile(ref_ptr<TFile> *file, const FilePath &path);          // 0x821e20
    Result CreateFile(ref_ptr<TFile> *file, const char *path);              // 0x821e90
    Result CreateFile(ref_ptr<TFile> *file, const char *path, StoragePoint point, unsigned int options); // 0x821ef0
    Result DeleteDirectory(const char *path, DeleteRule rule, StoragePoint point); // 0x821f60
    Result DeleteDirectoryInternal(const char *fullPath, DeleteRule rule); // 0x822150
    Result DeleteFile(const FilePath &path);                                // 0x822aa0
    Result DeleteFile(const char *path, StoragePoint point);                // 0x822b00
    // Deletes a directory with what it holds, through the shell.
    Result DeleteFolder(const char *path);                                  // 0x822cb0
    bool DirectoryExists(const char *path, StoragePoint point);             // 0x822f30
    bool DirectoryExistsInternal(const char *fullPath);                     // 0x823090
    // Makes sure a directory is there; with `create` it is made when it is
    // not.
    Result EnsurePathExists(const char *path, StoragePoint point, bool create); // 0x823370
    Result EnsurePathExists(const char *path, bool create);                 // 0x823540
    Result EnsurePathExistsInternal(const char *fullPath, bool create);     // 0x8235a0
    bool FileExists(const FilePath &path);                                  // 0x823720
    bool FileExists(const char *path, StoragePoint point);                  // 0x8237d0
    // Lists the files and directories a name with wildcards matches.
    void FindAllMatchingFiles(const char *pattern, std::vector<TFileInfo> *found, FindFlags flags); // 0x823a60
    void FindAllMatchingFiles(const char *pattern, StoragePoint point, std::vector<TFileInfo> *found,
                              StringList *directories, FindFlags flags);  // 0x823a80
    void FindAllMatchingFiles(const char *pattern, StoragePoint point, std::vector<TFileInfo> *found,
                              FindFlags flags);                             // 0x823d60
    void FindAllMatchingFilesInternal(String directory, const String &pattern, std::vector<TFileInfo> *found,
                                      StringList *directories, FindFlags flags); // 0x823d80
    // The size, the attributes and the two times of a file; each pointer
    // may be null.
    Result GetFileInfo(const char *path, StoragePoint point, unsigned long long *size, unsigned int *attributes,
                       FileTime *created, FileTime *modified);            // 0x8249f0
    Result GetFileSize(const FilePath &path, unsigned long long *size);     // 0x824c40
    Result GetFileSize(const char *path, unsigned long long *size, StoragePoint point); // 0x824cb0
    // False (and an error reported) when Windows cannot convert the time.
    bool GetFileTimeFromOSFileTime(const FILETIME *osTime, FileTime *time); // 0x824d20
    // A storage point's directory, and its path as it was given; an empty
    // text for one that is not assigned.
    const String &GetStoragePointPath(StoragePoint point);                  // 0x824dd0
    const String &GetStoragePointRelativePath(StoragePoint point);          // 0x824e20
    // Makes the storage points of the game.
    Result InitStoragePoints();                                             // 0x8250b0
    // Whether a file's extension is one the game does not read.
    bool IsForbiddenFile(const String &name);                               // 0x826070
    bool IsStoragePointLocalized(StoragePoint point);                       // 0x826880
    bool IsStoragePointModdable(StoragePoint point);                        // 0x8268c0
    // AUX, CON, PRN, NUL, LPT1 to 9 and COM1 to 9, alone or before a '.'.
    static bool IsWindowsDeviceName(const char *name, unsigned int length);  // 0x826900
    static bool IsWindowsDriveLetter(char c);                               // 0x8269b0
    // The index of a file in the list of open files, or -1.
    int LookupOpenFile(TFile *file);                                        // 0x8269d0
    Result MoveFile(const FilePath &source, const FilePath &target, bool replace); // 0x826a40
    // Open a file for reading (options 0x1004 when none are given).
    Result OpenFile(ref_ptr<TFile> *file, const FilePath &path, unsigned int options); // 0x826d10
    Result OpenFile(ref_ptr<TFile> *file, const char *path);                // 0x826d80
    Result OpenFile(ref_ptr<TFile> *file, const char *path, unsigned int options); // 0x826df0
    Result OpenFileInternal(ref_ptr<TFile> *file, const char *path, StoragePoint point, unsigned int options,
                            bool createParentDirectories);                  // 0x826e60
    // A path with "<locale>" in it, in the language's directory or else in
    // the English one.
    Result ResolveLocalePath(StoragePoint point, const String &path, String *resolved); // 0x828260
    // The same without the mods and without a failure: whether the file or
    // directory is there (true for an empty path). For ModManager.
    bool ResolveLocalePathQuietly(StoragePoint point, const String &path, String *resolved); // 0x828510
    // The file name of the operating system for a path in a storage point.
    Result ResolvePath(StoragePoint point, const char *path, String *resolved, bool allowMods); // 0x828670
    Result SaveMemoryToFile(const char *data, unsigned int size, const char *path, StoragePoint point,
                            bool createParentDirectories);                  // 0x828950
    // Records a code and, unless `noSystemError`, the system's error number;
    // "File Error %d" for a code that is not 0.
    Result SetLastResult(int code, bool noSystemError);                     // 0x8291f0
    // The file system's attributes for those of Windows.
    unsigned int TranslateAttributes(DWORD attributes);                     // 0x8292c0
    Result calculateFileCrc32(const FilePath &path, unsigned int *crc);     // 0x829a60
    Result copyFile(const char *source, const char *target, bool replace, StoragePoint point); // 0x829dc0
    Result getFileCrc32(const FilePath &path, unsigned int *crc);           // 0x82a040
    Result getFileInfo(const FilePath &path, TFileDetails *details);        // 0x82a0b0
    // Checks one part of a file name: 0 the drive, 1 the server, 2 the share,
    // 3 a directory, 4 the file's name.
    static bool isValidComponent(int kind, const TextRange &component, unsigned int flags, unsigned int *result,
                                 TArray<TextRange> *macros);                 // 0x82a280
    Result loadFileToMemoryBuffer(std::vector<char> &buffer, const FilePath &path); // 0x82a4b0
    Result makeAbsolutePath(const char *path, String *absolute);           // 0x82a6b0
    // A new file in the temporary directory.
    FilePath makeTempFilePath();                                            // 0x82a7a0

    int m_lastResult;                               // +0x0, the last code (FileResult)
    DWORD m_systemError;                            // +0x4
    String m_executablePath;                        // +0x8
    String m_currentDirectory;                      // +0x14, ending in '\'
    String m_noPath;                                // +0x20, empty: what an unassigned storage point has
    int unk_0x2c;                                   // +0x2c
    bool m_lastCloseSucceeded;                      // +0x30, whether the last file closed had no error
    StringList unk_0x34;                           // +0x34
    StringList unk_0x50;                           // +0x50
    std::vector<TOpenFile> m_openFiles;             // +0x6c
    std::vector<TYPE_81ed30> unk_0x78;              // +0x78
    std::vector<StoragePointInfo> m_storagePoints;  // +0x84
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(FileTime) == 0xc, "");
static_assert(offsetof(TFileDetails, size) == 0x8, "");
static_assert(offsetof(TFileDetails, created) == 0x10, "");
static_assert(offsetof(TFileDetails, modified) == 0x1c, "");
static_assert(sizeof(TFileDetails) == 0x28, "");
static_assert(offsetof(TFileInfo, size) == 0x10, "");
static_assert(offsetof(TFileInfo, attributes) == 0x18, "");
static_assert(offsetof(TFileInfo, directory) == 0x1c, "");
static_assert(offsetof(TFileInfo, created) == 0x20, "");
static_assert(offsetof(TFileInfo, modified) == 0x2c, "");
static_assert(sizeof(TFileInfo) == 0x38, "");
static_assert(sizeof(FileSpecParts) == 0x24, "");
static_assert(offsetof(StoragePointInfo, point) == 0x18, "");
static_assert(offsetof(StoragePointInfo, flags) == 0x20, "");
static_assert(offsetof(StoragePointInfo, exists) == 0x24, "");
static_assert(offsetof(StoragePointInfo, underResources) == 0x28, "");
static_assert(sizeof(StoragePointInfo) == 0x2c, "");
static_assert(sizeof(TOpenFile) == 0x8, "");
static_assert(sizeof(TYPE_81ed30) == 0x20, "");
static_assert(offsetof(TFile, m_name) == 0x8, "");
static_assert(offsetof(TFile, m_handle) == 0x14, "");
static_assert(offsetof(TFile, m_size) == 0x18, "");
static_assert(offsetof(TFile, m_options) == 0x20, "");
static_assert(offsetof(TFile, m_position) == 0x28, "");
static_assert(offsetof(TFile, m_lastCode) == 0x30, "");
static_assert(offsetof(TFile, m_open) == 0x3c, "");
static_assert(offsetof(TFile, m_bufferLeft) == 0x40, "");
static_assert(offsetof(TFile, m_bufferPosition) == 0x50, "");
static_assert(offsetof(TFile, m_compression) == 0x58, "");
static_assert(offsetof(TFile, m_compressedRead) == 0x68, "");
static_assert(sizeof(TFile) == 0x70, "");
static_assert(offsetof(TFileSystem, m_executablePath) == 0x8, "");
static_assert(offsetof(TFileSystem, m_currentDirectory) == 0x14, "");
static_assert(offsetof(TFileSystem, m_noPath) == 0x20, "");
static_assert(offsetof(TFileSystem, unk_0x2c) == 0x2c, "");
static_assert(offsetof(TFileSystem, m_lastCloseSucceeded) == 0x30, "");
static_assert(offsetof(TFileSystem, unk_0x34) == 0x34, "");
static_assert(offsetof(TFileSystem, unk_0x50) == 0x50, "");
static_assert(offsetof(TFileSystem, m_openFiles) == 0x6c, "");
static_assert(offsetof(TFileSystem, unk_0x78) == 0x78, "");
static_assert(offsetof(TFileSystem, m_storagePoints) == 0x84, "");
static_assert(sizeof(TFileSystem) == 0x90, "");
#endif
