// The Windows file functions the game calls (fileapi.h, shellapi.h, and the C
// runtime's fopen, its low-level files and _get_pgmptr), implemented for the browser on top of
// Emscripten's file system.
//
// Paths. The game runs from C:\AoE2HD\ (its executable is C:\AoE2HD\AoK
// HD.exe) and keeps its temporary files in C:\Temp\. A Windows path is turned
// into one of the browser's file system by making its drive a directory
// (C:\AoE2HD\Logs\ is /c/AoE2HD/Logs/) and its backslashes slashes. Windows
// ignores the case of names and the browser does not, so each part of a path
// is looked up ignoring case and the name found is used; a part that does not
// exist yet keeps the case the game gave it.
//
// The game's data (resources\) lie in /c/AoE2HD/resources. Each data file is
// made there when the program starts, and its contents are read the first
// time the game reads it: under Node (the --explore and --run runs of
// tools/build_web.py) from the folder game/resources of the repository; in a
// browser from the server (tools/serve.py, /resources/...), with the list of
// the files in files.json (written by tools/build_web.py), or from the source
// the page chose (Module.dataSource: the list, and each file's address, a
// blob: URL of a copy kept in the page's IndexedDB). What the game
// writes stays in memory, except its saved games and its profiles: in a browser
// /c/AoE2HD/savegame and /c/AoE2HD/profiles are kept in the page's IndexedDB
// (Emscripten's IDBFS), read back before the game starts and written after
// each change to them.

#include <windows.h>
#include <shellapi.h>
#include <io.h>

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <string>
#include <vector>

#include <emscripten.h>

#include "engine/filesystem/rgefile.h"
#include "game/settings/playerprofilemanager.h"
#include "game/settings/playerprofiles.h"

extern "C" FILE *__real_fopen(const char *path, const char *mode);

// --- the last error -----------------------------------------------------------------

static DWORD s_lastError;

DWORD WINAPI GetLastError(void)
{
    return s_lastError;
}

void WINAPI SetLastError(DWORD error)
{
    s_lastError = error;
}

// The Windows error for the errno of a failed call.
static DWORD ErrorOf(int error)
{
    switch (error) {
    case ENOENT:
        return ERROR_FILE_NOT_FOUND;
    case ENOTDIR:
        return ERROR_PATH_NOT_FOUND;
    case EEXIST:
        return ERROR_ALREADY_EXISTS;
    case EACCES:
    case EPERM:
    case EISDIR:
        return ERROR_ACCESS_DENIED;
    case ENOTEMPTY:
        return ERROR_DIR_NOT_EMPTY;
    case EBADF:
        return ERROR_INVALID_HANDLE;
    default:
        return ERROR_INVALID_PARAMETER;
    }
}

static BOOL Fail(int error)
{
    s_lastError = ErrorOf(error);
    return FALSE;
}

static BOOL Succeed()
{
    s_lastError = ERROR_SUCCESS;
    return TRUE;
}

// --- paths ------------------------------------------------------------------------------

static const char s_programDirectory[] = "C:\\AoE2HD";
static const char s_programPath[] = "C:\\AoE2HD\\AoK HD.exe";
static const char s_tempDirectory[] = "C:\\Temp\\";

// The entry of `directory` whose name is `name` ignoring case, or `name`.
static std::string FindName(const std::string &directory, const std::string &name)
{
    std::string path = directory + "/" + name;
    struct stat info;
    if (stat(path.c_str(), &info) == 0)
        return name;
    DIR *entries = opendir(directory.empty() ? "/" : directory.c_str());
    if (entries == NULL)
        return name;
    std::string found = name;
    while (struct dirent *entry = readdir(entries)) {
        if (strcasecmp(entry->d_name, name.c_str()) == 0) {
            found = entry->d_name;
            break;
        }
    }
    closedir(entries);
    return found;
}

// The path in the browser's file system for a Windows path.
static std::string HostPath(const char *path)
{
    std::string windows = path != NULL ? path : "";
    std::string host;
    size_t start = 0;
    if (windows.size() >= 2 && windows[1] == ':') {
        host = std::string("/") + (char)tolower((unsigned char)windows[0]);
        start = 2;
    }
    else if (!windows.empty() && windows[0] != '\\' && windows[0] != '/') {
        // Relative to the current directory, which is the program's.
        char current[512];
        host = getcwd(current, sizeof current) != NULL ? current : "";
    }
    // Each part, looked up ignoring case; "." and ".." as Windows has them.
    std::vector<std::string> parts;
    size_t i = start;
    while (i <= windows.size()) {
        size_t end = windows.find_first_of("\\/", i);
        if (end == std::string::npos)
            end = windows.size();
        std::string part = windows.substr(i, end - i);
        if (part == "..") {
            size_t slash = host.find_last_of('/');
            host = slash == std::string::npos ? "" : host.substr(0, slash);
        }
        else if (!part.empty() && part != ".") {
            host += "/" + FindName(host, part);
        }
        i = end + 1;
    }
    return host.empty() ? "/" : host;
}

// Makes the directories of a path, as the browser's file system starts with
// none of the game's.
static void MakeDirectories(const std::string &host)
{
    for (size_t slash = host.find('/', 1); slash != std::string::npos; slash = host.find('/', slash + 1))
        mkdir(host.substr(0, slash).c_str(), 0777);
    mkdir(host.c_str(), 0777);
}

// The program's path, as the C runtime gives it.
extern "C" errno_t _get_pgmptr(char **path)
{
    *path = const_cast<char *>(s_programPath);
    return 0;
}

DWORD WINAPI GetCurrentDirectoryA(DWORD size, LPSTR buffer)
{
    DWORD length = sizeof s_programDirectory - 1;
    if (size <= length)
        return length + 1;
    memcpy(buffer, s_programDirectory, length + 1);
    return length;
}

DWORD WINAPI GetTempPathA(DWORD size, LPSTR buffer)
{
    DWORD length = sizeof s_tempDirectory - 1;
    if (size <= length)
        return length + 1;
    memcpy(buffer, s_tempDirectory, length + 1);
    MakeDirectories(HostPath(s_tempDirectory));
    return length;
}

UINT WINAPI GetTempFileNameA(LPCSTR directory, LPCSTR prefix, UINT unique, LPSTR name)
{
    static UINT next = 1;
    for (int tries = 0; tries < 0x10000; tries++) {
        UINT number = unique != 0 ? unique : next++ & 0xffff;
        snprintf(name, MAX_PATH, "%s%s%.3s%X.tmp", directory,
                 directory[0] != 0 && directory[strlen(directory) - 1] != '\\' ? "\\" : "", prefix, number);
        if (unique != 0)
            return number;
        int file = open(HostPath(name).c_str(), O_CREAT | O_EXCL | O_WRONLY, 0666);
        if (file >= 0) {
            close(file);
            return number;
        }
        if (errno != EEXIST)
            break;
    }
    Fail(errno);
    return 0;
}

// The full Windows path of a path: from the current directory when it is
// relative, with "." and ".." resolved.
DWORD WINAPI GetFullPathNameA(LPCSTR path, DWORD size, LPSTR buffer, LPSTR *filePart)
{
    std::string full = path;
    if (!(full.size() >= 2 && full[1] == ':') && !(full.size() >= 1 && (full[0] == '\\' || full[0] == '/')))
        full = std::string(s_programDirectory) + "\\" + full;
    else if (full[0] == '\\' || full[0] == '/')
        full = std::string(s_programDirectory, 2) + full;
    std::vector<std::string> parts;
    size_t i = 3;
    while (i <= full.size()) {
        size_t end = full.find_first_of("\\/", i);
        if (end == std::string::npos)
            end = full.size();
        std::string part = full.substr(i, end - i);
        if (part == "..") {
            if (!parts.empty())
                parts.pop_back();
        }
        else if (part != "." && !(part.empty() && end < full.size())) {
            parts.push_back(part);
        }
        i = end + 1;
    }
    std::string result = full.substr(0, 3);
    for (size_t p = 0; p < parts.size(); p++)
        result += (p > 0 ? "\\" : "") + parts[p];
    if (result.size() + 1 > size)
        return result.size() + 1;
    memcpy(buffer, result.c_str(), result.size() + 1);
    if (filePart != NULL) {
        char *slash = strrchr(buffer, '\\');
        *filePart = slash != NULL && slash[1] != 0 ? slash + 1 : NULL;
    }
    return result.size();
}

// --- handles ----------------------------------------------------------------------------

// The directories the page keeps, under the program's directory: the saved
// games and the profiles (Player.nfp with its campaign progress, each
// profile's hotkeys), and whether a host path lies in one.
static const char s_savedGames[] = "/c/AoE2HD/savegame";
static const char s_profiles[] = "/c/AoE2HD/profiles";

static bool IsInDirectory(const std::string &host, const char *directory)
{
    size_t length = strlen(directory);
    return host.compare(0, length, directory) == 0 && (host.size() == length || host[length] == '/');
}

static bool IsStoredPath(const std::string &host)
{
    return IsInDirectory(host, s_savedGames) || IsInDirectory(host, s_profiles);
}

// Writes the kept directories to their store, soon: a change to one has been
// made. A sync already running is followed by another, as the change may have
// come after it read the directory. The game goes on meanwhile: a sync only
// reads the file system's copy.
// clang-format off
EM_JS(void, SyncStore, (), {
        if (!Module.savedGamesStore || Module.storeQuiet)
            return;
        var store = Module.savedGamesStore;
        store.wanted = true;
        function run() {
            if (store.running || !store.wanted)
                return;
            store.wanted = false;
            store.running = true;
            FS.syncfs(false, function (error) {
                store.running = false;
                if (error)
                    console.warn('saved games: not stored: ' + error);
                run();
            });
        }
        setTimeout(run, 0);
});

// Mounts the store on the kept directories and reads what they hold; the
// program waits for that (its call is suspended). No store (under Node, or a
// browser that refuses one) leaves plain directories in memory. Each directory
// has its own database, named after it.
EM_ASYNC_JS(void, MountStore, (const char *first, const char *second), {
        var paths = [UTF8ToString(first), UTF8ToString(second)];
        paths.forEach(function (path) { FS.mkdirTree(path); });
        if (typeof indexedDB === 'undefined')
            return;
        try {
            paths.forEach(function (path) { FS.mount(IDBFS, {}, path); });
            await new Promise(function (resolve, reject) {
                FS.syncfs(true, function (error) { if (error) reject(error); else resolve(); });
            });
            Module.savedGamesStore = {};
        } catch (error) {
            console.warn('saved games: no store: ' + error);
        }
});

// The executable writes Player.nfp when it exits and when a profile's name is
// set, but a page is closed, not exited: the page writes it every 10 seconds
// and when it is hidden or left (a sync at that point may not finish, so the
// timer is what counts; a change is lost for at most its period).
EM_JS(void, KeepProfilesSaved, (), {
        if (!Module.savedGamesStore)
            return;
        var save = function () {
            if (!Module['webStopped'])
                Module['_WebSaveProfiles']();
        };
        setInterval(save, 10000);
        document.addEventListener('visibilitychange', function () {
            if (document.visibilityState === 'hidden')
                save();
        });
        addEventListener('pagehide', save);
});

EM_JS(void, SetStoreQuiet, (int quiet), {
        Module.storeQuiet = quiet != 0;
});
// clang-format on

// Writes the profiles to their file; the store is told only if they changed.
extern "C" EMSCRIPTEN_KEEPALIVE void WebSaveProfiles()
{
    if (g_playerProfileManager == NULL || g_playerProfileManager->m_profiles.pointer == NULL)
        return;
    static std::string s_lastSaved;
    // A game being loaded holds this false; the profiles' file is always written
    // with it on, as the executable's exit writes it.
    bool compression = g_rgeFileCompression;
    g_rgeFileCompression = true;
    SetStoreQuiet(1);
    static_cast<void>(static_cast<bool>(g_playerProfileManager->m_profiles.pointer->save()));
    SetStoreQuiet(0);
    g_rgeFileCompression = compression;
    std::string bytes;
    if (FILE *file = __real_fopen((std::string(s_profiles) + "/Player.nfp").c_str(), "rb")) {
        char buffer[4096];
        size_t count;
        while ((count = fread(buffer, 1, sizeof buffer, file)) != 0)
            bytes.append(buffer, count);
        fclose(file);
    }
    if (bytes != s_lastSaved) {
        s_lastSaved = bytes;
        SyncStore();
    }
}

// What a HANDLE of this file points to: an open file or a search.
struct WebHandle {
    enum Kind { FILE_HANDLE = 0x46494c45, FIND_HANDLE = 0x46494e44 } kind;
    int descriptor;                     // a file's
    bool storedFileWritten;              // a file's: written, in the saved games' directory
    std::vector<std::string> names;     // a search's matches, in order
    std::string directory;              // the directory searched (host path)
    size_t next;
};

static WebHandle *HandleOf(HANDLE handle, WebHandle::Kind kind)
{
    WebHandle *web = static_cast<WebHandle *>(handle);
    if (handle == NULL || handle == INVALID_HANDLE_VALUE || web->kind != kind)
        return NULL;
    return web;
}

// The other handles of the program (its mutexes) are null and need nothing.
BOOL WINAPI CloseHandle(HANDLE handle)
{
    if (WebHandle *file = HandleOf(handle, WebHandle::FILE_HANDLE)) {
        close(file->descriptor);
        if (file->storedFileWritten)
            SyncStore();
        delete file;
    }
    return Succeed();
}

// --- files ------------------------------------------------------------------------------

// ?debug=missing: each file the game opens to read and does not find is
// logged ("missing: <path>"), to see what a resources tree lacks (the demo's
// stand-ins, docs/web-assets.md). The game goes on as it would.
EM_JS(int, WebLogMissing, (void), {
    if (Module.logMissing === undefined)
        Module.logMissing = new URLSearchParams(location.search).get('debug') === 'missing';
    return Module.logMissing ? 1 : 0;
});

// The first files asked for and not there, kept for the graphics check
// (webgl.js), which names those a palette could be.
EM_JS(void, WebKeepMissing, (const char *name), {
    var list = Module.missingFiles = Module.missingFiles || [];
    if (list.length < 400)
        list.push(UTF8ToString(name));
});

static void NoteMissing(const char *name, bool reading)
{
    if (reading && errno == ENOENT) {
        WebKeepMissing(name);
        if (WebLogMissing())
            printf("missing: %s\n", name);
    }
}

HANDLE WINAPI CreateFileA(LPCSTR name, DWORD access, DWORD, LPSECURITY_ATTRIBUTES, DWORD disposition, DWORD,
                          HANDLE)
{
    int flags = (access & GENERIC_READ) && (access & GENERIC_WRITE) ? O_RDWR
                : access & GENERIC_WRITE                             ? O_WRONLY
                                                                     : O_RDONLY;
    switch (disposition) {
    case CREATE_NEW:
        flags |= O_CREAT | O_EXCL;
        break;
    case CREATE_ALWAYS:
        flags |= O_CREAT | O_TRUNC;
        break;
    case OPEN_ALWAYS:
        flags |= O_CREAT;
        break;
    case TRUNCATE_EXISTING:
        flags |= O_TRUNC;
        break;
    }
    std::string host = HostPath(name);
    struct stat info;
    if (stat(host.c_str(), &info) == 0 && S_ISDIR(info.st_mode)) {
        s_lastError = ERROR_ACCESS_DENIED;
        return INVALID_HANDLE_VALUE;
    }
    int descriptor = open(host.c_str(), flags, 0666);
    if (descriptor < 0) {
        NoteMissing(name, !(flags & O_CREAT));
        Fail(errno);
        // A missing directory on the way is ERROR_PATH_NOT_FOUND on Windows.
        std::string directory = host.substr(0, host.find_last_of('/'));
        if (s_lastError == ERROR_FILE_NOT_FOUND && !directory.empty() && stat(directory.c_str(), &info) != 0)
            s_lastError = ERROR_PATH_NOT_FOUND;
        return INVALID_HANDLE_VALUE;
    }
    WebHandle *file = new WebHandle();
    file->kind = WebHandle::FILE_HANDLE;
    file->descriptor = descriptor;
    file->storedFileWritten = (access & GENERIC_WRITE) && IsStoredPath(host);
    Succeed();
    return file;
}

BOOL WINAPI ReadFile(HANDLE handle, LPVOID buffer, DWORD size, LPDWORD read, LPOVERLAPPED)
{
    WebHandle *file = HandleOf(handle, WebHandle::FILE_HANDLE);
    if (file == NULL)
        return Fail(EBADF);
    ssize_t count = ::read(file->descriptor, buffer, size);
    if (count < 0)
        return Fail(errno);
    if (read != NULL)
        *read = (DWORD)count;
    return Succeed();
}

BOOL WINAPI WriteFile(HANDLE handle, LPCVOID buffer, DWORD size, LPDWORD written, LPOVERLAPPED)
{
    WebHandle *file = HandleOf(handle, WebHandle::FILE_HANDLE);
    if (file == NULL)
        return Fail(EBADF);
    ssize_t count = ::write(file->descriptor, buffer, size);
    if (count < 0)
        return Fail(errno);
    if (written != NULL)
        *written = (DWORD)count;
    return Succeed();
}

BOOL WINAPI SetFilePointerEx(HANDLE handle, LARGE_INTEGER distance, PLARGE_INTEGER position, DWORD method)
{
    WebHandle *file = HandleOf(handle, WebHandle::FILE_HANDLE);
    if (file == NULL)
        return Fail(EBADF);
    int whence = method == FILE_END ? SEEK_END : method == FILE_CURRENT ? SEEK_CUR : SEEK_SET;
    off_t at = lseek(file->descriptor, (off_t)distance.QuadPart, whence);
    if (at < 0)
        return Fail(errno);
    if (position != NULL)
        position->QuadPart = at;
    return Succeed();
}

BOOL WINAPI GetFileSizeEx(HANDLE handle, PLARGE_INTEGER size)
{
    WebHandle *file = HandleOf(handle, WebHandle::FILE_HANDLE);
    struct stat info;
    if (file == NULL)
        return Fail(EBADF);
    if (fstat(file->descriptor, &info) != 0)
        return Fail(errno);
    size->QuadPart = info.st_size;
    return Succeed();
}

BOOL WINAPI FlushFileBuffers(HANDLE handle)
{
    return HandleOf(handle, WebHandle::FILE_HANDLE) != NULL ? Succeed() : Fail(EBADF);
}

// --- the C runtime's low-level files (io.h) ------------------------------------------------------

// _open of a Windows path: Visual C++'s flags as the system's (text and
// binary are the same here); a file made gets the permissions to read and
// write it. The handles are the system's.
// The low-level descriptors open for writing in the saved games' directory.
static std::vector<int> s_storedFilesWriting;

int _open(const char *fileName, int openFlag, int permissionMode)
{
    int access = openFlag & (_O_WRONLY | _O_RDWR);
    int flags = access == _O_RDWR ? O_RDWR : access == _O_WRONLY ? O_WRONLY : O_RDONLY;
    if (openFlag & _O_APPEND)
        flags |= O_APPEND;
    if (openFlag & _O_CREAT)
        flags |= O_CREAT;
    if (openFlag & _O_TRUNC)
        flags |= O_TRUNC;
    if (openFlag & _O_EXCL)
        flags |= O_EXCL;
    std::string host = HostPath(fileName);
    int mode = (permissionMode & _S_IREAD ? 0444 : 0) | (permissionMode & _S_IWRITE ? 0222 : 0);
    int descriptor = open(host.c_str(), flags, mode != 0 ? mode : 0666);
    if (descriptor < 0)
        NoteMissing(fileName, !(flags & O_CREAT));
    // RgeFile writes the saved games with these calls.
    if (descriptor >= 0 && access != 0 && IsStoredPath(host))
        s_storedFilesWriting.push_back(descriptor);
    return descriptor;
}

int _close(int fileHandle)
{
    int result = close(fileHandle);
    for (size_t i = 0; i < s_storedFilesWriting.size(); i++) {
        if (s_storedFilesWriting[i] == fileHandle) {
            s_storedFilesWriting.erase(s_storedFilesWriting.begin() + i);
            SyncStore();
            break;
        }
    }
    return result;
}

int _read(int fileHandle, void *buffer, unsigned int maxCharCount)
{
    return (int)read(fileHandle, buffer, maxCharCount);
}

int _write(int fileHandle, const void *buffer, unsigned int maxCharCount)
{
    return (int)write(fileHandle, buffer, maxCharCount);
}

long _lseek(int fileHandle, long offset, int origin)
{
    return (long)lseek(fileHandle, (off_t)offset, origin);
}

long _tell(int fileHandle)
{
    return (long)lseek(fileHandle, 0, SEEK_CUR);
}

BOOL WINAPI DeleteFileA(LPCSTR name)
{
    std::string host = HostPath(name);
    if (unlink(host.c_str()) != 0)
        return Fail(errno);
    if (IsStoredPath(host))
        SyncStore();
    return Succeed();
}

static bool CopyHostFile(const std::string &from, const std::string &to, bool failIfExists);

BOOL WINAPI MoveFileA(LPCSTR from, LPCSTR to)
{
    std::string source = HostPath(from);
    std::string target = HostPath(to);
    struct stat info;
    if (stat(target.c_str(), &info) == 0)
        return Fail(EEXIST);
    if (rename(source.c_str(), target.c_str()) != 0) {
        // Into or out of the saved games' store, another file system: Windows
        // moves a file between volumes by copying it.
        if (errno != EXDEV)
            return Fail(errno);
        if (!CopyHostFile(source, target, true) || unlink(source.c_str()) != 0)
            return Fail(errno);
    }
    if (IsStoredPath(source) || IsStoredPath(target))
        SyncStore();
    return Succeed();
}

static bool CopyHostFile(const std::string &from, const std::string &to, bool failIfExists)
{
    int source = open(from.c_str(), O_RDONLY);
    if (source < 0)
        return Fail(errno);
    int target = open(to.c_str(), O_WRONLY | O_CREAT | O_TRUNC | (failIfExists ? O_EXCL : 0), 0666);
    if (target < 0) {
        int error = errno;
        close(source);
        return Fail(error);
    }
    std::vector<char> buffer(65536);    // on the heap: the stack is 64 KB in all
    ssize_t count;
    while ((count = ::read(source, buffer.data(), buffer.size())) > 0)
        ::write(target, buffer.data(), count);
    close(source);
    close(target);
    return Succeed();
}

BOOL WINAPI CopyFileA(LPCSTR from, LPCSTR to, BOOL failIfExists)
{
    std::string target = HostPath(to);
    if (!CopyHostFile(HostPath(from), target, failIfExists != FALSE))
        return FALSE;
    if (IsStoredPath(target))
        SyncStore();
    return TRUE;
}

// --- directories ---------------------------------------------------------------------------

BOOL WINAPI CreateDirectoryA(LPCSTR name, LPSECURITY_ATTRIBUTES)
{
    return mkdir(HostPath(name).c_str(), 0777) == 0 ? Succeed() : Fail(errno);
}

BOOL WINAPI RemoveDirectoryA(LPCSTR name)
{
    return rmdir(HostPath(name).c_str()) == 0 ? Succeed() : Fail(errno);
}

static DWORD AttributesOf(const struct stat &info)
{
    return S_ISDIR(info.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_ARCHIVE;
}

DWORD WINAPI GetFileAttributesA(LPCSTR name)
{
    struct stat info;
    if (stat(HostPath(name).c_str(), &info) != 0) {
        Fail(errno);
        return INVALID_FILE_ATTRIBUTES;
    }
    Succeed();
    return AttributesOf(info);
}

// --- searches -------------------------------------------------------------------------------

// Whether a name matches a pattern of * and ?, ignoring case. "*.*" matches
// every name, with a dot or not, as on Windows.
static bool Matches(const char *pattern, const char *name)
{
    if (strcmp(pattern, "*.*") == 0)
        return true;
    for (; *pattern != 0; pattern++, name++) {
        if (*pattern == '*') {
            for (const char *rest = name;; rest++) {
                if (Matches(pattern + 1, rest))
                    return true;
                if (*rest == 0)
                    return false;
            }
        }
        if (*name == 0 || (*pattern != '?' && tolower((unsigned char)*pattern) != tolower((unsigned char)*name)))
            return false;
    }
    return *name == 0;
}

// Windows' time of a file: 100 ns steps since 1601.
static FILETIME FileTimeOf(time_t time)
{
    unsigned long long steps = ((unsigned long long)time + 11644473600ull) * 10000000ull;
    FILETIME result;
    result.dwLowDateTime = (DWORD)steps;
    result.dwHighDateTime = (DWORD)(steps >> 32);
    return result;
}

static BOOL FillFindData(WebHandle *find, LPWIN32_FIND_DATAA data)
{
    while (find->next < find->names.size()) {
        const std::string &name = find->names[find->next++];
        struct stat info;
        if (stat((find->directory + "/" + name).c_str(), &info) != 0)
            continue;
        memset(data, 0, sizeof *data);
        data->dwFileAttributes = AttributesOf(info);
        data->ftCreationTime = FileTimeOf(info.st_ctime);
        data->ftLastAccessTime = FileTimeOf(info.st_atime);
        data->ftLastWriteTime = FileTimeOf(info.st_mtime);
        data->nFileSizeHigh = S_ISDIR(info.st_mode) ? 0 : (DWORD)((unsigned long long)info.st_size >> 32);
        data->nFileSizeLow = S_ISDIR(info.st_mode) ? 0 : (DWORD)info.st_size;
        snprintf(data->cFileName, sizeof data->cFileName, "%s", name.c_str());
        return Succeed();
    }
    s_lastError = ERROR_NO_MORE_FILES;
    return FALSE;
}

HANDLE WINAPI FindFirstFileA(LPCSTR spec, LPWIN32_FIND_DATAA data)
{
    std::string path = spec;
    size_t slash = path.find_last_of("\\/");
    std::string pattern = slash == std::string::npos ? path : path.substr(slash + 1);
    std::string directory = slash == std::string::npos ? "." : path.substr(0, slash + 1);
    WebHandle *find = new WebHandle();
    find->kind = WebHandle::FIND_HANDLE;
    find->directory = HostPath(directory.c_str());
    find->next = 0;
    DIR *entries = opendir(find->directory.c_str());
    if (entries == NULL) {
        Fail(errno);
        if (s_lastError == ERROR_FILE_NOT_FOUND)
            s_lastError = ERROR_PATH_NOT_FOUND;
        delete find;
        return INVALID_HANDLE_VALUE;
    }
    while (struct dirent *entry = readdir(entries))
        if (Matches(pattern.c_str(), entry->d_name))
            find->names.push_back(entry->d_name);
    closedir(entries);
    if (!FillFindData(find, data)) {
        delete find;
        s_lastError = ERROR_FILE_NOT_FOUND;
        return INVALID_HANDLE_VALUE;
    }
    return find;
}

BOOL WINAPI FindNextFileA(HANDLE handle, LPWIN32_FIND_DATAA data)
{
    WebHandle *find = HandleOf(handle, WebHandle::FIND_HANDLE);
    return find != NULL ? FillFindData(find, data) : Fail(EBADF);
}

BOOL WINAPI FindClose(HANDLE handle)
{
    WebHandle *find = HandleOf(handle, WebHandle::FIND_HANDLE);
    if (find == NULL)
        return Fail(EBADF);
    delete find;
    return Succeed();
}

// --- times ---------------------------------------------------------------------------------

BOOL WINAPI FileTimeToSystemTime(const FILETIME *fileTime, LPSYSTEMTIME systemTime)
{
    unsigned long long steps = (unsigned long long)fileTime->dwHighDateTime << 32 | fileTime->dwLowDateTime;
    time_t seconds = (time_t)(steps / 10000000ull - 11644473600ull);
    struct tm parts;
    gmtime_r(&seconds, &parts);
    systemTime->wYear = parts.tm_year + 1900;
    systemTime->wMonth = parts.tm_mon + 1;
    systemTime->wDayOfWeek = parts.tm_wday;
    systemTime->wDay = parts.tm_mday;
    systemTime->wHour = parts.tm_hour;
    systemTime->wMinute = parts.tm_min;
    systemTime->wSecond = parts.tm_sec;
    systemTime->wMilliseconds = (WORD)(steps / 10000ull % 1000);
    return TRUE;
}

// Only the browser's own time zone (a null zone) is asked for.
BOOL WINAPI SystemTimeToTzSpecificLocalTime(const TIME_ZONE_INFORMATION *, const SYSTEMTIME *universal,
                                            LPSYSTEMTIME local)
{
    struct tm parts = {};
    parts.tm_year = universal->wYear - 1900;
    parts.tm_mon = universal->wMonth - 1;
    parts.tm_mday = universal->wDay;
    parts.tm_hour = universal->wHour;
    parts.tm_min = universal->wMinute;
    parts.tm_sec = universal->wSecond;
    time_t seconds = timegm(&parts);
    localtime_r(&seconds, &parts);
    local->wYear = parts.tm_year + 1900;
    local->wMonth = parts.tm_mon + 1;
    local->wDayOfWeek = parts.tm_wday;
    local->wDay = parts.tm_mday;
    local->wHour = parts.tm_hour;
    local->wMinute = parts.tm_min;
    local->wSecond = parts.tm_sec;
    local->wMilliseconds = universal->wMilliseconds;
    return TRUE;
}

// --- the shell's copy and delete of whole directories -------------------------------------------

static bool CopyTree(const std::string &from, const std::string &to)
{
    struct stat info;
    if (stat(from.c_str(), &info) != 0)
        return false;
    if (!S_ISDIR(info.st_mode))
        return CopyHostFile(from, to, false);
    mkdir(to.c_str(), 0777);
    DIR *entries = opendir(from.c_str());
    if (entries == NULL)
        return false;
    bool copied = true;
    while (struct dirent *entry = readdir(entries))
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0)
            copied &= CopyTree(from + "/" + entry->d_name, to + "/" + entry->d_name);
    closedir(entries);
    return copied;
}

static bool DeleteTree(const std::string &path)
{
    struct stat info;
    if (stat(path.c_str(), &info) != 0)
        return false;
    if (!S_ISDIR(info.st_mode))
        return unlink(path.c_str()) == 0;
    DIR *entries = opendir(path.c_str());
    if (entries != NULL) {
        while (struct dirent *entry = readdir(entries))
            if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0)
                DeleteTree(path + "/" + entry->d_name);
        closedir(entries);
    }
    return rmdir(path.c_str()) == 0;
}

// Copies or deletes each path of `pFrom`, a list of texts that ends with an
// empty one. Copying a directory into a target that exists puts it inside, as
// the shell does; the game copies to a target it has not made.
extern "C" int WINAPI SHFileOperationA(LPSHFILEOPSTRUCTA operation)
{
    bool done = true;
    for (const char *from = operation->pFrom; *from != 0; from += strlen(from) + 1) {
        if (operation->wFunc == FO_DELETE)
            done &= DeleteTree(HostPath(from));
        else if (operation->wFunc == FO_COPY)
            done &= CopyTree(HostPath(from), HostPath(operation->pTo));
        else
            done = false;
        if (IsStoredPath(HostPath(from)))
            SyncStore();
    }
    if (operation->wFunc == FO_COPY && IsStoredPath(HostPath(operation->pTo)))
        SyncStore();
    return done ? 0 : 0x7c;   // DE_INVALIDFILES
}

// --- the C runtime's fopen ------------------------------------------------------------------------

// The C runtime's own fopen, which tools/build_web.py links this one in
// front of (-Wl,--wrap=fopen).
extern "C" FILE *__real_fopen(const char *path, const char *mode);

// A log channel's file: what is written goes to the file and to the console,
// each line headed by the channel's name.
struct LogEcho {
    FILE *file;
    std::string channel;
    bool lineStart;
};

static ssize_t EchoWrite(void *cookie, const char *data, size_t size)
{
    LogEcho *echo = static_cast<LogEcho *>(cookie);
    for (size_t i = 0; i < size; i++) {
        if (echo->lineStart)
            printf("[%s] ", echo->channel.c_str());
        putchar(data[i]);
        echo->lineStart = data[i] == '\n';
    }
    return fwrite(data, 1, size, echo->file);
}

static ssize_t EchoRead(void *cookie, char *data, size_t size)
{
    return fread(data, 1, size, static_cast<LogEcho *>(cookie)->file);
}

static int EchoSeek(void *cookie, off_t *offset, int whence)
{
    FILE *file = static_cast<LogEcho *>(cookie)->file;
    if (fseeko(file, *offset, whence) != 0)
        return -1;
    *offset = ftello(file);
    return 0;
}

static int EchoClose(void *cookie)
{
    LogEcho *echo = static_cast<LogEcho *>(cookie);
    if (!echo->lineStart)
        putchar('\n');
    int result = fclose(echo->file);
    delete echo;
    return result;
}

// fopen of a Windows path. The log's channels (<logs>\<session>\<channel>.txt)
// are echoed to the console.
extern "C" FILE *__wrap_fopen(const char *path, const char *mode)
{
    if (path == NULL || (strchr(path, '\\') == NULL && strchr(path, ':') == NULL))
        return __real_fopen(path, mode);
    std::string host = HostPath(path);
    FILE *file = __real_fopen(host.c_str(), mode);
    if (file == NULL)
        NoteMissing(path, mode != NULL && mode[0] == 'r');
    std::string lower = host;
    for (size_t i = 0; i < lower.size(); i++)
        lower[i] = (char)tolower((unsigned char)lower[i]);
    size_t logs = lower.find("/logs/");
    if (file == NULL || logs == std::string::npos || lower.size() < 4 || lower.compare(lower.size() - 4, 4, ".txt") != 0)
        return file;
    LogEcho *echo = new LogEcho();
    echo->file = file;
    size_t slash = host.find_last_of('/');
    echo->channel = host.substr(slash + 1, host.size() - slash - 5);
    echo->lineStart = true;
    cookie_io_functions_t functions = {EchoRead, EchoWrite, EchoSeek, EchoClose};
    FILE *echoed = fopencookie(echo, mode, functions);
    // Unbuffered, so each message shows at once, even when the run stops
    // right after it.
    if (echoed != NULL)
        setvbuf(echoed, NULL, _IONBF, 0);
    return echoed;
}

// --- start ----------------------------------------------------------------------------------------

// Makes the game's data files under the program's directory `program`
// (/c/AoE2HD/resources), each read the first time the game reads it.
// clang-format off
EM_JS(void, MakeDataFiles, (const char *program), {
        var mounted = UTF8ToString(program) + '/resources';
        Module.resourcesRoot = mounted;     // webgl.js's graphics check reads the palette files there
        var node = typeof process === 'object' && process.versions && process.versions.node;
        // The list of the data files: under Node, what game/resources holds;
        // in a browser, files.json, fetched before anything else runs.
        var files = [];
        if (node) {
            var fs = require('fs');
            var root = process.env.AOE2_GAME_RESOURCES;
            var walk = function (directory, relative) {
                fs.readdirSync(directory, { withFileTypes: true }).forEach(function (entry) {
                    var path = directory + '/' + entry.name;
                    var name = relative ? relative + '/' + entry.name : entry.name;
                    if (entry.isDirectory())
                        walk(path, name);
                    else if (entry.isFile())
                        files.push([name, fs.statSync(path).size]);
                });
            };
            if (root && fs.existsSync(root))
                walk(root, "");
        }
        else if (Module.dataSource) {
            // A source the page made (platform/web/demo/source.js): the
            // player's own files, or the demo's, kept in its IndexedDB.
            files = Module.dataSource.files;
        }
        else {
            var request = new XMLHttpRequest();
            request.open('GET', 'files.json', false);
            request.send(null);
            if (request.status === 200)
                files = JSON.parse(request.responseText).files;
            else
                console.warn('files.json: ' + request.status + '; the game has no data files');
        }
        // The contents of a data file, read whole the first time they are
        // needed. In a browser a synchronous request: the game reads its
        // files as Windows gives them, at once. In a page's own thread a
        // synchronous request cannot ask for binary data, so the bytes come
        // as text in a character set that maps each byte to one character.
        // Module.loadedFiles lists the files in the order they were first
        // read (what a page preloads is made from it, demo/preload.js), and
        // Module.preloaded holds the bytes the page fetched ahead, by path
        // in lower case: a file found there needs no request. Module.fetched
        // holds, the same way, the addresses (blob:) of files the page
        // fetched behind the running game and the browser keeps: a request
        // for one is answered at once, with no server. Module.readFrom
        // counts the reads of each kind.
        function load(file) {
            if (file.loaded)
                return;
            var bytes;
            (Module.loadedFiles = Module.loadedFiles || []).push(file.source);
            var ahead = Module.preloaded && Module.preloaded[file.source.toLowerCase()];
            var kept = Module.fetched && Module.fetched[file.source.toLowerCase()];
            var from = Module.readFrom = Module.readFrom || { ahead: 0, kept: 0, asked: 0 };
            if (ahead) {
                bytes = ahead;
                delete Module.preloaded[file.source.toLowerCase()];
                from.ahead++;
            }
            else if (node) {
                bytes = new Uint8Array(require('fs').readFileSync(process.env.AOE2_GAME_RESOURCES + '/' + file.source));
            }
            else {
                // The page's source gives each file's address (a blob: URL
                // of its stored copy, or the server's), else the server's.
                var url = kept ? kept
                          : Module.dataSource ? Module.dataSource.url(file.source)
                                              : 'resources/' + file.source.split('/').map(encodeURIComponent).join('/')
                                                + (Module.resourcesVersion ? '?v=' + Module.resourcesVersion : '');
                var xhr = new XMLHttpRequest();
                xhr.open('GET', url, false);
                xhr.overrideMimeType('text/plain; charset=x-user-defined');
                xhr.send(null);
                if (kept) {
                    URL.revokeObjectURL(kept);
                    delete Module.fetched[file.source.toLowerCase()];
                    from.kept++;
                }
                else
                    from.asked++;
                if (xhr.status !== 200)
                    throw new FS.ErrnoError(29);    // EIO
                var text = xhr.responseText;
                bytes = new Uint8Array(text.length);
                for (var i = 0; i < text.length; i++)
                    bytes[i] = text.charCodeAt(i) & 0xff;
            }
            file.loaded = true;
            Object.defineProperty(file, 'usedBytes', { value: bytes.length, writable: true, configurable: true });
            file.contents = bytes;
        }
        FS.mkdirTree(mounted);
        files.forEach(function (entry) {
            var path = mounted + '/' + entry[0];
            var slash = path.lastIndexOf('/');
            FS.mkdirTree(path.substring(0, slash));
            var file = FS.createFile(path.substring(0, slash), path.substring(slash + 1), {}, true, true);
            file.source = entry[0];
            file.contents = new Uint8Array(0);
            Object.defineProperty(file, 'usedBytes', { value: entry[1], writable: true, configurable: true });
            var streamOps = {};
            Object.keys(file.stream_ops).forEach(function (key) {
                var operation = file.stream_ops[key];
                streamOps[key] = function () {
                    if (key !== 'llseek')
                        load(file);
                    return operation.apply(this, arguments);
                };
            });
            file.stream_ops = streamOps;
        });
        // Directories the game requires (its storage points) that a copy of
        // its data may lack, empty: the credits, the movies, the scenarios,
        // the campaigns' media, and the music's, the streamed sounds' and
        // the civilizations' themes' (a lean copy has none of the three,
        // tools/demo/make_site.py --lean: the game stops at its start
        // without the folders, "Storage Point #19 ... does not exist").
        ['_common/credits', '_common/movies', '_common/scenario', 'en/campaign/media', 'en/campaign/sound',
         '_common/sound/music', '_common/sound/stream', '_common/sound/civ']
            .forEach(function (directory) { FS.mkdirTree(mounted + '/' + directory); });
});
// clang-format on

// Makes the program's directory and the game's data files in it, and makes
// the program's directory the current one. Called by main before
// WinMain.
void InitFiles()
{
    std::string program = HostPath(s_programDirectory);
    MakeDirectories(program);
    MakeDataFiles(program.c_str());
    MountStore(s_savedGames, s_profiles);
    KeepProfilesSaved();
    chdir(program.c_str());
}
