// main.cpp: where the program starts. WinMain installs the crash handling and
// runs Main, which starts the engine, creates the game and runs it; a restart
// the game asked for starts a new copy of the program on the way out.
//
// Original path: main.cpp, directly in the source directory; Main's log calls
// pass it as their file.

// The logs' fopen (0x7d4160), which /sdl rejects without this.
#define _CRT_SECURE_NO_WARNINGS

#include <windows.h>
#include <eh.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <steam/steam_api.h>

#include "Decomp/Placeholders.h"
#include "engine/core/commandline.h"
#include "engine/core/errors.h"
#include "engine/core/log.h"
#include "engine/core/timesystem.h"
#include "engine/engine.h"
#include "engine/filesystem.h"
#include "engine/localization/localizationmanager.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/basegame.h"
#include "game/game.h"
#include "ucs2utf8.h"

// Held by a copy of the program that is restarting until the copy that
// started it has exited.
const char *g_restartMutexName = "AgeOfEmpiresRestart";
HANDLE g_restartMutex;
// Set when the game asked to be started again on the way out (0xaf5aa4), and
// the Steam lobby to join (0xaf5aa8) and the mod to load (0xaf5ab0) then.
bool g_restartRequested;
unsigned long long g_restartLobby;
unsigned long long g_restartMod;

// The executable's file version as one number, (major * 100 + minor) * 10000
// + build. Crash dumps are tagged with it.
unsigned int g_buildNumber;

// The time of day the program was built, as the compiler wrote it.
char g_buildTime[32];

// The session GUID the game advertises for multiplayer.
static const GUID gameGuid = {0xb3f2e132, 0xfe6a, 0x11d2, {0x8d, 0xee, 0x00, 0xa0, 0xc9, 0x08, 0x32, 0xb4}};

void ReadBuildNumber();
void RestartIfRequested();
void WaitForRestartMutex();

// 0x7d35a0
// The text copies' instances Main calls for its description's resource
// names (ucs2utf8.h): the palette file's 261 bytes, the icon's and the
// menu's 41 (the name's 101, 0x6838f0, lies in another file's code).
template
void CopyText<261>(char (&buffer)[261], const char *text);

// 0x7d35c0
template
void CopyText<41>(char (&buffer)[41], const char *text);

// 0x7d3610
// The log's instances for Main's Steam account line (":246", engine/core/log.h).
template
void Loggg::Channel::log<unsigned long long, const char *>(const wchar_t *file, int line, bool newLine,
                                                           const char *format, const unsigned long long &,
                                                           const char *const &);

// 0x7d36f0
template
void Loggg::log<unsigned long long, const char *>(const wchar_t *file, int line, const char *channel, bool newLine,
                                                  const char *format, const unsigned long long &,
                                                  const char *const &);

// 0x7d3720
// The structured exception translator: a crash is written to a minidump by
// Steam instead of becoming a C++ exception.
void WriteCrashDump(unsigned int code, EXCEPTION_POINTERS *exception)
{
    SteamAPI_WriteMiniDump(code, exception, g_buildNumber);
}

// 0x7d3740
// Starts the engine, describes the program to the game, creates the game and
// runs it until the player quits.
//
// Same calls, constants and branches as the executable (tools/compare.py:
// same 0.86); what differs is understood. The seed's clock is
// TimeSystem::GetMilliseconds (0x4706d0, which jumps to timeGetTime); the
// description's names are copied by the game's CopyText instances
// (ucs2utf8.h, not strcpy_s: the executable calls
// 0x471830 for the build time, 0x6838f0, 0x7d35c0 and 0x7d35a0, which call
// 0x7cbb40); and it lets the
// String of the error branch share the stack slot of the temporary Result,
// which moves the other locals by 12 bytes.
int Main(HINSTANCE instance, HINSTANCE previous, LPSTR commandLine, int show)
{
    Result result = Engine::create(commandLine);
    if (!result) {
        MessageBoxA(NULL, result.description().c_str(), "Critical Error", MB_OK);
        return 0;
    }
    ReadBuildNumber();
    g_log->log(__FILEW__, __LINE__, "Main", true, "Application started"); // :215
    CopyText(g_buildTime, __TIME__);
    debug_srand(__FILE__, __LINE__, TimeSystem::GetMilliseconds()); // :236
    // A block of a random size between none and 383 KB, held until the game
    // ends: it moves everything allocated after it.
    char *randomBlock = new char[debug_rand(__FILE__, __LINE__) % 384 * 1024]; // :237

    g_log->log(__FILEW__, __LINE__, "Main", true, "Setting Program Defaults"); // :242
    RGE_Prog_Info info;
    CopyText(info.name, "Age of Empires II: HD Edition");
    const char *steamStatus = SteamUser()->BLoggedOn() ? "online" : "IN OFFLINE MODE!";
    unsigned long long steamId = SteamUser()->GetSteamID().ConvertToUint64();
    g_log->log(__FILEW__, __LINE__, "Main", true, // :246
                               "This Steam account %llu is %s", steamId, steamStatus);
    g_log->log(__FILEW__, __LINE__, "Main", true, // :248
                               "Active Launch Options: %s", g_commandLine->getLaunchOptions());
    info.unk_0x37b = false;
    info.unk_0x380 = 101;
    info.unk_0x37c = 0x1f0003;
    sprintf_s(info.title, "%s", info.name);
    CopyText(info.icon, "AppIcon");
    CopyText(info.menu, "");
    CopyText(info.paletteFile, "interface\\palette.pal");
    info.maxScrollStep = 10.0;
    info.instance = instance;
    info.objectMoveStep = 0.05;
    info.previousInstance = previous;
    info.show = show;
    info.unk_0x384 = 1;
    info.skipIntro = false;
    info.unk_0x389 = true;
    info.unk_0x38a = true;
    info.useSystemMemory = false;
    info.unk_0x390 = 0x101;
    info.scrollEdgeMargin = 11;
    info.unk_0x38c = 1;
    info.screenWidth = 1366;
    info.screenHeight = 768;
    info.gameGuid = gameGuid;
    info.dpiScaling = false;
    g_log->log(__FILEW__, __LINE__, "Main", true, "Before creating Game"); // :297

    result = InitGame(&info);
    if (!result) {
        g_log->log(__FILEW__, __LINE__, "Main", true, "game setup returned an error"); // :303
        _itoa_s(2001, DAT_00ada368, 100, 10);
        const char *text = g_localization->GetString(DAT_00ada368);
        String title(text != NULL ? text : "");
        g_osServices->showError(1, title.cString(), result.description().c_str(), __FILE__, __LINE__); // :312
    }
    else {
        g_log->log(__FILEW__, __LINE__, "Main", true, "calling run"); // :318
        g_game->mainLoop();
        g_log->log(__FILEW__, __LINE__, "Main", true, "run is done"); // :320
        ShutdownGame();
    }
    if (randomBlock != NULL)
        delete[] randomBlock;
    g_log->log(__FILEW__, __LINE__, "Main", true, "exiting"); // :334
    Engine::destroy();
    return 0;
}

// 0x7d3d10
void ReadBuildNumber()
{
    VS_FIXEDFILEINFO *info = NULL;
    UINT infoSize = 0;
    DWORD handle = 0;
    DWORD size = GetFileVersionInfoSizeA(g_fileSystem->m_executablePath.cString(), &handle);
    char *data = new char[size + 1];
    GetFileVersionInfoA(g_fileSystem->m_executablePath.cString(), handle, size, data);
    if (VerQueryValueA(data, "\\", (LPVOID *)&info, &infoSize))
        g_buildNumber += (HIWORD(info->dwFileVersionMS) * 100 + LOWORD(info->dwFileVersionMS)) * 10000
                       + HIWORD(info->dwFileVersionLS);
    delete[] data;
}

// 0x7d3e10
// When the game asked to be started again, starts a new copy of the program
// with the same command line, without the intro, and with the lobby or the
// mod to go to; it holds the restart mutex for the new copy to wait on. The
// mutex is let go of in any case. Exact: the path's
// buffer is MAX_PATH + 1 bytes, which the frame rounds to 264, though the
// call is told MAX_PATH.
void RestartIfRequested()
{
    if (g_restartRequested) {
        STARTUPINFOA startupInfo;
        GetStartupInfoA(&startupInfo);
        char executable[MAX_PATH + 1];
        GetModuleFileNameA(NULL, executable, MAX_PATH);
        g_restartMutex = CreateMutexA(NULL, TRUE, g_restartMutexName);
        String commandLine(GetCommandLineA());
        commandLine.ReplaceAll(executable, "", true);
        if (commandLine.FindNoCase("SKIPINTRO", 0) == -1)
            commandLine += " SKIPINTRO";
        if (g_restartLobby != 0 && commandLine.FindNoCase("CONNECTLOBBY", 0) == -1)
            commandLine += String(" CONNECTLOBBY=%u", g_restartLobby);
        if (g_restartMod != 0 && commandLine.FindNoCase("LOADMOD", 0) == -1)
            commandLine += String(" LOADMOD=%u", g_restartMod);
        PROCESS_INFORMATION process;
        if (CreateProcessA(executable, (LPSTR)commandLine.cString(), NULL, NULL, FALSE, DETACHED_PROCESS, NULL, NULL,
                           &startupInfo, &process)) {
            Sleep(500);
            CloseHandle(process.hProcess);
            CloseHandle(process.hThread);
        }
    }
    if (g_restartMutex != NULL) {
        ReleaseMutex(g_restartMutex);
        CloseHandle(g_restartMutex);
    }
}

// 0x7d4110
// A copy of the program started by a restart waits here, for up to eight
// seconds, until the copy that started it has let go of the mutex.
void WaitForRestartMutex()
{
    g_restartMutex = OpenMutexA(MUTEX_ALL_ACCESS, FALSE, g_restartMutexName);
    if (g_restartMutex != NULL && WaitForSingleObject(g_restartMutex, 8000) != WAIT_OBJECT_0) {
        ReleaseMutex(g_restartMutex);
        CloseHandle(g_restartMutex);
    }
}

// 0x7d4160
// fopen, which the logs of the units, the frame rate, the AI and the world
// open their files with.
FILE *openLogFile(const char *path, const char *mode)
{
    return fopen(path, mode);
}

// 0x7d4170, 0x7d3de0 (lambda)
// Under a debugger crashes are left to the debugger; otherwise they are turned
// into minidumps, and anything the game throws ends the program with -1.
int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR commandLine, int show)
{
    SetIsRepaintingCallback([] { return g_game != NULL && g_game->repainting; });
    WaitForRestartMutex();
    if (IsDebuggerPresent()) {
        int result = Main(instance, previous, commandLine, show);
        RestartIfRequested();
        return result;
    }
    _set_se_translator(WriteCrashDump);
    try {
        int result = Main(instance, previous, commandLine, show);
        RestartIfRequested();
        return result;
    }
    catch (...) {
        RestartIfRequested();
        return -1;
    }
}
