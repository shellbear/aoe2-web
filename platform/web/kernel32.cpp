// The Windows kernel functions the game calls, implemented for the browser.

#include <windows.h>

#include <ctype.h>
#include <stdio.h>
#include <string.h>

// --- processes, synchronisation ----------------------------------------------

// A browser tab runs one copy of the game, so there is never another copy's
// mutex to open. Waiting on anything returns at once. (CloseHandle, which
// also closes files, is in files.cpp.)

HANDLE WINAPI OpenMutexA(DWORD, BOOL, LPCSTR)
{
    return NULL;
}

BOOL WINAPI ReleaseMutex(HANDLE)
{
    return TRUE;
}

DWORD WINAPI WaitForSingleObject(HANDLE, DWORD)
{
    return WAIT_OBJECT_0;
}

BOOL WINAPI IsDebuggerPresent(void)
{
    return FALSE;
}

// --- version resources -----------------------------------------------------------

// The version resource of the executable this is a reconstruction of: 5.8.0.0.
// Only its fixed part is ever asked for.
static const VS_FIXEDFILEINFO executableVersion = {
    0xfeef04bd, 0x10000, 0x50008, 0x0, 0x50008, 0x0, 0x3f, 0x0, 0x40004, 0x1, 0x0, 0x0, 0x0,
};

DWORD WINAPI GetFileVersionInfoSizeA(LPCSTR, LPDWORD handle)
{
    if (handle != NULL)
        *handle = 0;
    return sizeof executableVersion;
}

BOOL WINAPI GetFileVersionInfoA(LPCSTR, DWORD, DWORD size, LPVOID data)
{
    if (size < sizeof executableVersion)
        return FALSE;
    memcpy(data, &executableVersion, sizeof executableVersion);
    return TRUE;
}

BOOL WINAPI VerQueryValueA(LPCVOID block, LPCSTR subBlock, LPVOID *buffer, PUINT size)
{
    if (strcmp(subBlock, "\\") != 0)
        return FALSE;
    *buffer = const_cast<void *>(block);
    *size = sizeof executableVersion;
    return TRUE;
}

// --- ending the program ------------------------------------------------------------

#include <stdlib.h>

// The debugger's output is the browser's console.
void WINAPI OutputDebugStringA(LPCSTR text)
{
    fputs(text, stdout);
}

// What the game asks of the memory: the map's view sizes its tile cache by
// the physical memory (RGE_Map, map.cpp). A browser does not say; the page
// reports 2 GB, as a machine the game was made for would have, with half of
// it free.
void WINAPI GlobalMemoryStatus(LPMEMORYSTATUS status)
{
    status->dwLength = sizeof(MEMORYSTATUS);
    status->dwMemoryLoad = 50;
    status->dwTotalPhys = 0x80000000UL;
    status->dwAvailPhys = 0x40000000UL;
    status->dwTotalPageFile = 0x80000000UL;
    status->dwAvailPageFile = 0x40000000UL;
    status->dwTotalVirtual = 0x7ffe0000UL;
    status->dwAvailVirtual = 0x40000000UL;
}

void WINAPI ExitProcess(UINT exitCode)
{
    exit(exitCode);
}

// --- the Windows version ------------------------------------------------------------------

// The version of Windows 7 SP1, the oldest the game supports (the
// synchroniser's log of a desync names it, game/comm/com_sync.cpp).
BOOL WINAPI GetVersionExW(LPOSVERSIONINFOW versionInformation)
{
    versionInformation->dwMajorVersion = 6;
    versionInformation->dwMinorVersion = 1;
    versionInformation->dwBuildNumber = 7601;
    versionInformation->dwPlatformId = 2;
    versionInformation->szCSDVersion[0] = 0;
    return TRUE;
}

// --- time ------------------------------------------------------------------------------

#include <emscripten.h>

// Milliseconds since the page started, as timeGetTime counts since Windows did.
DWORD WINAPI timeGetTime(void)
{
    return (DWORD)emscripten_get_now();
}

// The same, as GetTickCount counts since Windows started.
DWORD WINAPI GetTickCount(void)
{
    return (DWORD)emscripten_get_now();
}

#include <sys/time.h>
#include <time.h>

// The browser's clock, in Coordinated Universal Time.
void WINAPI GetSystemTime(LPSYSTEMTIME systemTime)
{
    struct timeval now;
    gettimeofday(&now, NULL);
    time_t seconds = now.tv_sec;
    struct tm parts;
    gmtime_r(&seconds, &parts);
    systemTime->wYear = parts.tm_year + 1900;
    systemTime->wMonth = parts.tm_mon + 1;
    systemTime->wDayOfWeek = parts.tm_wday;
    systemTime->wDay = parts.tm_mday;
    systemTime->wHour = parts.tm_hour;
    systemTime->wMinute = parts.tm_min;
    systemTime->wSecond = parts.tm_sec;
    systemTime->wMilliseconds = (WORD)(now.tv_usec / 1000);
}

// The local date or time (or the one given) by a picture: yyyy, yy, MM, M,
// dd, d, HH, H, hh, h, mm, m, ss, s; other characters as they are (quotes
// not handled: the game's pictures have none). The length written with its
// terminator, 0 when it does not fit.
static int formatDateTime(const SYSTEMTIME *given, const char *format, char *out, int size)
{
    SYSTEMTIME now;
    if (given == NULL) {
        time_t seconds = time(NULL);
        struct tm parts;
        localtime_r(&seconds, &parts);
        now.wYear = parts.tm_year + 1900;
        now.wMonth = parts.tm_mon + 1;
        now.wDay = parts.tm_mday;
        now.wHour = parts.tm_hour;
        now.wMinute = parts.tm_min;
        now.wSecond = parts.tm_sec;
        given = &now;
    }
    char text[256];
    int length = 0;
    for (const char *p = format; *p != 0 && length < 200;) {
        char c = *p;
        int run = 1;
        while (p[run] == c)
            run++;
        int value = -1;
        switch (c) {
        case 'y': value = run >= 3 ? given->wYear : given->wYear % 100; break;
        case 'M': value = given->wMonth; break;
        case 'd': value = given->wDay; break;
        case 'H': value = given->wHour; break;
        case 'h': value = given->wHour % 12 == 0 ? 12 : given->wHour % 12; break;
        case 'm': value = given->wMinute; break;
        case 's': value = given->wSecond; break;
        }
        if (value >= 0)
            length += snprintf(text + length, sizeof(text) - length, run >= 2 ? "%02d" : "%d", value);
        else
            for (int i = 0; i < run; i++)
                text[length++] = c;
        p += run;
    }
    text[length] = 0;
    if (out == NULL || size == 0)
        return length + 1;
    if (length + 1 > size)
        return 0;
    memcpy(out, text, length + 1);
    return length + 1;
}

int WINAPI GetDateFormatA(LCID, DWORD, const SYSTEMTIME *date, LPCSTR format, LPSTR out, int size)
{
    return formatDateTime(date, format, out, size);
}

int WINAPI GetTimeFormatA(LCID, DWORD, const SYSTEMTIME *time, LPCSTR format, LPSTR out, int size)
{
    return formatDateTime(time, format, out, size);
}

// --- the performance counter ---------------------------------------------------------

// Microseconds since the page started: a counter of a million ticks a second.
BOOL WINAPI QueryPerformanceFrequency(LARGE_INTEGER *frequency)
{
    frequency->QuadPart = 1000000;
    return TRUE;
}

BOOL WINAPI QueryPerformanceCounter(LARGE_INTEGER *count)
{
    count->QuadPart = (LONGLONG)(emscripten_get_now() * 1000.0);
    return TRUE;
}

// number * numerator / denominator, rounded to the nearest, without overflow
// in between; -1 for a denominator of 0.
int WINAPI MulDiv(int number, int numerator, int denominator)
{
    if (denominator == 0)
        return -1;
    long long product = (long long)number * numerator;
    long long half = (denominator < 0 ? -denominator : denominator) / 2;
    long long result = ((product < 0) != (denominator < 0) ? product - half : product + half) / denominator;
    return (int)result;
}

// --- GUIDs -----------------------------------------------------------------------------

#include <sys/random.h>

// A random GUID of version 4 (RFC 4122), as Windows makes them: 122 random
// bits from the browser's cryptographic source, the version in the top four
// bits of the third part and the variant in the top two of the eighth byte.
HRESULT WINAPI CoCreateGuid(GUID *guid)
{
    unsigned char bytes[16];
    if (getentropy(bytes, sizeof bytes) != 0)
        return (HRESULT)0x80004005L; // E_FAIL
    guid->Data1 = (unsigned long)bytes[0] << 24 | (unsigned long)bytes[1] << 16 | bytes[2] << 8 | bytes[3];
    guid->Data2 = (unsigned short)(bytes[4] << 8 | bytes[5]);
    guid->Data3 = (unsigned short)((bytes[6] & 0x0f) << 8 | bytes[7] | 0x4000);
    memcpy(guid->Data4, bytes + 8, sizeof guid->Data4);
    guid->Data4[0] = (unsigned char)((guid->Data4[0] & 0x3f) | 0x80);
    return 0; // S_OK
}

// --- locales -------------------------------------------------------------------------

// Compares two strings (a length of -1: up to their 0), ignoring case when
// asked. Byte by byte: the strings the game sorts this way are its own
// lists' texts, and Windows' linguistic order differs only on punctuation
// and accents.
int WINAPI CompareStringA(LCID, DWORD flags, LPCSTR first, int firstLength, LPCSTR second, int secondLength)
{
    if (first == NULL || second == NULL)
        return 0;
    size_t a = firstLength < 0 ? strlen(first) : (size_t)firstLength;
    size_t b = secondLength < 0 ? strlen(second) : (size_t)secondLength;
    for (size_t i = 0; i < a && i < b; i++) {
        int x = (unsigned char)first[i], y = (unsigned char)second[i];
        if (flags & NORM_IGNORECASE) {
            x = tolower(x);
            y = tolower(y);
        }
        if (x != y)
            return x < y ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
    }
    return a == b ? CSTR_EQUAL : a < b ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
}

// --- the global and local memory (the bitmaps of dib.cpp) -------------------------------

// A block of global memory: its handle is the block itself, its bytes
// follow the header (no moving, so a lock is the bytes' address).
struct WebGlobalBlock {
    SIZE_T size;
    unsigned int magic;     // 'GLOB', to tell a block's bytes from others
};

static const unsigned int WEB_GLOBAL_MAGIC = 0x474c4f42;

static WebGlobalBlock *WebGlobalBlockOf(LPCVOID bytes)
{
    return bytes == NULL ? NULL : (WebGlobalBlock *)((char *)bytes - sizeof(WebGlobalBlock));
}

HGLOBAL WINAPI GlobalAlloc(UINT flags, SIZE_T size)
{
    WebGlobalBlock *block = (WebGlobalBlock *)calloc(1, sizeof(WebGlobalBlock) + size);
    if (block == NULL)
        return NULL;
    block->size = size;
    block->magic = WEB_GLOBAL_MAGIC;
    return (HGLOBAL)block;
}

HGLOBAL WINAPI GlobalReAlloc(HGLOBAL memory, SIZE_T size, UINT flags)
{
    WebGlobalBlock *block = (WebGlobalBlock *)memory;
    if (block == NULL || block->magic != WEB_GLOBAL_MAGIC)
        return NULL;
    SIZE_T old = block->size;
    block = (WebGlobalBlock *)realloc(block, sizeof(WebGlobalBlock) + size);
    if (block == NULL)
        return NULL;
    if (size > old)
        memset((char *)(block + 1) + old, 0, size - old);
    block->size = size;
    return (HGLOBAL)block;
}

LPVOID WINAPI GlobalLock(HGLOBAL memory)
{
    WebGlobalBlock *block = (WebGlobalBlock *)memory;
    if (block == NULL || block->magic != WEB_GLOBAL_MAGIC)
        return NULL;
    return block + 1;
}

BOOL WINAPI GlobalUnlock(HGLOBAL memory)
{
    return FALSE;
}

HGLOBAL WINAPI GlobalHandle(LPCVOID bytes)
{
    WebGlobalBlock *block = WebGlobalBlockOf(bytes);
    if (block == NULL || block->magic != WEB_GLOBAL_MAGIC)
        return NULL;
    return (HGLOBAL)block;
}

HGLOBAL WINAPI GlobalFree(HGLOBAL memory)
{
    WebGlobalBlock *block = (WebGlobalBlock *)memory;
    if (block == NULL || block->magic != WEB_GLOBAL_MAGIC)
        return memory;
    block->magic = 0;
    free(block);
    return NULL;
}

// Local memory is fixed: its handle is its address.
HLOCAL WINAPI LocalAlloc(UINT flags, SIZE_T size)
{
    return (flags & LMEM_ZEROINIT) ? calloc(1, size) : malloc(size);
}

HLOCAL WINAPI LocalFree(HLOCAL memory)
{
    free(memory);
    return NULL;
}

// --- the executable's resources: the browser build has none ---------------------------

HMODULE WINAPI GetModuleHandleW(LPCWSTR name)
{
    return (HMODULE)0x400000;
}

HRSRC WINAPI FindResourceA(HMODULE module, LPCSTR name, LPCSTR type)
{
    return NULL;
}

HGLOBAL WINAPI LoadResource(HMODULE module, HRSRC resource)
{
    return NULL;
}

LPVOID WINAPI LockResource(HGLOBAL data)
{
    return NULL;
}

// --- code pages ----------------------------------------------------------------------

// An old scenario's text that is not UTF-8 is read again as each of the old
// code pages in turn (engine/filesystem/utf8repair.cpp), Western (1252)
// first, which takes every byte, so the others are never reached for such a
// text: 1252 is converted (its 0x80 to 0x9f by the table, the five it leaves
// undefined kept as they are, as Windows does without MB_ERR_INVALID_CHARS);
// any other code page fails.
static const unsigned short s_cp1252High[32] = {
    0x20ac, 0x0081, 0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021, 0x02c6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008d, 0x017d, 0x008f,
    0x0090, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014, 0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0x009d, 0x017e, 0x0178,
};

int WINAPI MultiByteToWideChar(UINT CodePage, DWORD dwFlags, LPCSTR lpMultiByteStr, int cbMultiByte,
                               LPWSTR lpWideCharStr, int cchWideChar)
{
    if (CodePage != 1252 || lpMultiByteStr == NULL) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    int count = cbMultiByte < 0 ? (int)strlen(lpMultiByteStr) + 1 : cbMultiByte;
    if (cchWideChar == 0)
        return count;
    if (cchWideChar < count) {
        SetLastError(122L);     // ERROR_INSUFFICIENT_BUFFER
        return 0;
    }
    for (int i = 0; i < count; i++) {
        unsigned char c = (unsigned char)lpMultiByteStr[i];
        lpWideCharStr[i] = c >= 0x80 && c < 0xa0 ? s_cp1252High[c - 0x80] : c;
    }
    return count;
}
