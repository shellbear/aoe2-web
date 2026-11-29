// The browser's versions of the engine's subsystems that only talk to
// Windows, Steam or the hardware (docs/reconstruction.md, "What to rewrite").
// The game's code calls them through the declarations in src/; here they do
// what a browser tab needs, and no more than the run has asked of them so far.
// Each grows when the run reaches more of it.

#include <emscripten.h>

#include "Decomp/Placeholders.h"
#include "changescenariodependencies.h"
#include "engine/core/clamp.h"
#include "engine/filesystem.h"
#include "performancetracker.h"
#include "engine/sound/soundmanager.h"
#include "engine/ui/drawable.h"
#include "unit.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#include <map>
#include <string>

void Deferred(const char *what);

// --- Steam ------------------------------------------------------------------------

// No Steam client in a browser: the game runs offline.
Result SteamSystem::create()
{
    return Result();
}

// The executable folded Unit::destroy into this one (0x4702e0); here they are
// two functions again.
Result SteamSystem::destroy()
{
    return Result();
}

// --- developer tools ------------------------------------------------------------------

// The tools of the developers' builds (tool windows, logging of what the tools
// see) do nothing here.
Result ToolManager::create()
{
    return Result();
}

Result ToolManager::destroy()
{
    return Result();
}

ToolManager *ToolManager::get()
{
    static ToolManager tools;
    return &tools;
}

void ToolManager::onFileSystemReady()
{
}

// The tools' tasks (the main menu's "Modify Scenario Dependencies") are not
// run: the browser has no tools.
void ToolManager::runTask(ToolTask *)
{
    Deferred("the developers' tools: a task");
}

// The task of "Modify Scenario Dependencies" (src/changescenariodependencies.h)
// is made as the original makes it; the tool manager above never runs it.
ChangeScenarioDependencies::ChangeScenarioDependencies(const FilePath &path, ref_ptr<DlcOptions> dlcOptions)
    : m_path(path), m_dlcOptions(dlcOptions)
{
}

bool ChangeScenarioDependencies::run(const ToolTaskOptions &)
{
    return false;
}

std::string ChangeScenarioDependencies::getName() const
{
    return "ChangeScenarioDependencies";
}

// The command-line tools of src/toolmanager.cpp's handlers (0x7cb080 to
// 0x7cb560: the translated texts' checks and reports, the regression tests
// on old game data). A browser has no command line to give them: nothing.
void FUN_007cb390()
{
    Deferred("the developers' LOC_VERIFY tool");
}

void FUN_007cb2e0(const String &)
{
    Deferred("the developers' LOC_VERIFY_LANG tool");
}

void FUN_007cb560()
{
    Deferred("the developers' LOC_REPORT tool");
}

void FUN_007cb230(const String &)
{
    Deferred("the developers' LOC_REPORT_LANG tool");
}

void FUN_007cb450()
{
    Deferred("the developers' RUN_REGRESSION_TESTS tool");
}

void FUN_007cb080(const String &)
{
    Deferred("the developers' RUN_REGRESSION_TEST tool");
}

// The kinds of unit of every package (src/unit.h): Unit::create is
// src/unit.cpp's; its destroy (0x4702e0) is the executable's
// SteamSystem::destroy, folded, which returns a Result and does nothing else.
Result Unit::destroy()
{
    return Result();
}

// The log of what each player's simulation did, kept to find where two
// computers in a multiplayer game went out of step. Nothing to keep here:
// every category is off. The random numbers may be used from the start
// (+0x48, as the original's constructor sets it).
SyncLogger::SyncLogger() : unk_0x0(NULL), unk_0x48(true), m_explicitRandomSeed(-1), m_explicitGameRandomSeed(-1),
      m_explicitMapRandomSeed(-1)
{
}

void SyncLogger::FUN_0076bbb0(const char *, int *)
{
}

bool SyncLogger::FUN_0076bc60(int)
{
    return false;
}

// A game starts: there is no log to start.
void SyncLogger::FUN_0076a4c0(int)
{
}

// The world is gone (0x76e1b0: the executable writes the log's summary of
// the game to its file): there is no log to write.
void SyncLogger::FUN_0076e1b0()
{
}

// A timed stretch of code starts or ends: nothing is timed.
void SyncLogger::FUN_0076dca0(int, const char *, const char *, int)
{
}

// The random numbers allowed or held unsafe (as the original: the flag
// debug_rand reads, and the place that holds them).
void SyncLogger::FUN_0076ce40(bool allowed, const char *file, int line)
{
    unk_0x48 = allowed;
    if (!allowed) {
        unk_0x4c = file;
        unk_0x50 = line;
    }
}

void SyncLogger::FUN_0053ce20(const char *, int, int, const char *)
{
}

void SyncLogger::FUN_0053cfe0(const char *, int, int, const char *, const int &)
{
}

void SyncLogger::FUN_005efbd0(const char *, int, int, const char *, const String &)
{
}

void SyncLogger::FUN_005ad120(const char *, int, int, const char *, const unsigned long &)
{
}

void SyncLogger::FUN_0074a5f0(const char *, int, int, const char *, const int &, const String &)
{
}

void SyncLogger::FUN_0074a130(const char *, int, int, const char *, const int &, const float &)
{
}

void SyncLogger::FUN_0074a300(const char *, int, int, const char *, const String &, const int &, const int &,
                              const float &, const String &, const String &, const String &, const unsigned char &,
                              const int &, const int &)
{
}

void SyncLogger::FUN_005f8d00(const char *, int, int, const char *, const char *const &, const int &,
                              const char *const &)
{
}

void SyncLogger::FUN_0056b100(const char *, int, int, const char *, const unsigned long &)
{
}

void SyncLogger::FUN_0075c950(const char *, int, int, const char *, const unsigned long &, const char *const &)
{
}

void SyncLogger::FUN_0075cb20(const char *, int, int, const char *, const unsigned long &, const char *const &,
                              const char *const &, const unsigned int &, const char *const &)
{
}

void SyncLogger::FUN_0075cd70(const char *, int, int, const char *, const unsigned long &, const char *const &,
                              const String &, const char *const &)
{
}

void SyncLogger::FUN_0075cfa0(const char *, int, int, const char *, const unsigned long &, const String &)
{
}

void SyncLogger::FUN_005785d0(const char *, int, int, const char *, const unsigned long &, const unsigned int &,
                              const unsigned int &)
{
}

void SyncLogger::FUN_005781d0(const char *, int, int, const char *, const int &, const unsigned int &,
                              const unsigned int &, const unsigned int &)
{
}

void SyncLogger::FUN_005787e0(const char *, int, int, const char *, const int &, const char *const &,
                              const unsigned int &, const unsigned int &, const char *const &)
{
}

void SyncLogger::FUN_005ae1a0(const char *, int, int, const char *, const char *const &)
{
}

void SyncLogger::FUN_0075d170(const char *, int, int, const char *, const char *const &, const int &,
                              const unsigned int &, const int &)
{
}

void SyncLogger::FUN_0053d1a0(const char *, int, int, const char *, const int &, const int &)
{
}

void SyncLogger::FUN_00804c40(const char *, int, int, const char *, const int &, const String &, const int &,
                              const float &, const float &, const float &)
{
}

void SyncLogger::FUN_00804eb0(const char *, int, int, const char *, const String &, const int &, const String &,
                              const float &, const float &, const float &)
{
}

void SyncLogger::FUN_007f2550(const char *, int, int, const char *, const String &, const String &)
{
}

void SyncLogger::FUN_008a05a0(const char *, int, int, const char *, const int &, const int &, const float &,
                              const int &)
{
}

void SyncLogger::FUN_007f1a80(const char *, int, int, const char *, const int &, const float &, const float &,
                              const float &)
{
}

void SyncLogger::FUN_0089f6f0(const char *, int, int, const char *, const int &, const float &, const float &,
                              const float &, const float &, const int &, const int &, const int &)
{
}

void SyncLogger::FUN_007f2150(const char *, int, int, const char *, const float &)
{
}

void SyncLogger::FUN_007fcda0(const char *, int, int, const char *, const String &, const int &, const int &,
                              const float &, const String &, const float &)
{
}

void SyncLogger::FUN_006883c0(const char *, int, int, const char *, const float &, const float &, const float &)
{
}

void SyncLogger::FUN_0053d370(const char *, int, int, const char *, const int &, const unsigned int &)
{
}

void SyncLogger::FUN_005f5c60(const char *, int, int, const char *, const int &, const unsigned char &, const int &,
                              const int &)
{
}

void SyncLogger::FUN_005acf60(const char *, int, int, const char *, const int &)
{
}

void SyncLogger::FUN_005f60e0(const char *, int, int, const char *, const int &, const int &, const int &,
                              const int &, const int &)
{
}

void SyncLogger::FUN_005f5e90(const char *, int, int, const char *, const int &, const unsigned char &, const int &,
                              const int &, const int &)
{
}

void SyncLogger::FUN_005f6330(const char *, int, int, const char *, const int &, const int &, const int &,
                              const int &)
{
}

void SyncLogger::FUN_005f6560(const char *, int, int, const char *, const int &, const float &, const float &)
{
}

void SyncLogger::FUN_0053d540(const char *, int, int, const char *, const unsigned int &)
{
}

void SyncLogger::FUN_00728ea0(const char *, int, int, const char *, const unsigned int &, const unsigned long &)
{
}

void SyncLogger::FUN_0076ce60(int)
{
}

// A turn begun: only its number is kept (+0x24, the clock's in a multiplayer
// game); the log itself is not.
void SyncLogger::FUN_0076c0f0(unsigned int turn)
{
    m_turn = turn;
}

void SyncLogger::FUN_00578400(const char *, int, int, const char *, const unsigned int &, const unsigned int &)
{
}

void SyncLogger::FUN_0082f8d0(const char *, int, int, const char *, const char (&)[21], const int &,
                              const char *const &)
{
}

// The rest of the log template's instances the game's code calls (SyncLogger's
// header: one template, its instances one per list of argument types, here
// as the callers name them): the multiplayer queue's and out-of-sync checks'
// (com_q.cpp, com_sync.cpp), the vote's, and the movement's and paths'
// (motion.cpp, move_obj.cpp, path.cpp), the new game's (world.cpp), the
// world's (baseworld.cpp) and the objects' (stat_obj.cpp). Nothing is logged.
void SyncLogger::FUN_005aabe0(const char *, int, int, const char *, const char *, const unsigned int &,
      const unsigned int &, const unsigned int &)
{
}

void SyncLogger::FUN_005ac7f0(const char *, int, int, const char *, const int &, const int &, const int &)
{
}

void SyncLogger::FUN_005aca00(const char *, int, int, const char *, const int &, const int &, const int &,
      const int &, const int &, const unsigned int &, const int &, const int &, const int &)
{
}

void SyncLogger::FUN_005accd0(const char *, int, int, const char *, const unsigned int &, const int &, const int &,
      const int &, const int &, const int &, const int &)
{
}

void SyncLogger::FUN_005ad2e0(const char *, int, int, const char *, const int &, const int &)
{
}

void SyncLogger::FUN_005ad4b0(const char *, int, int, const char *, const int &, const int &, const int &,
      const int &, const int &, const int &)
{
}

void SyncLogger::FUN_005ad720(const char *, int, int, const char *, const int &, const int &, const int &)
{
}

void SyncLogger::FUN_005ad930(const char *, int, int, const char *, const unsigned long &, const unsigned long &,
      const unsigned long &)
{
}

void SyncLogger::FUN_005adb40(const char *, int, int, const char *, const unsigned int &, const int &, const int &,
      const int &, const int &, const int &, const int &, const int &, const int &)
{
}

void SyncLogger::FUN_005ade10(const char *, int, int, const char *, const unsigned int &, const char &)
{
}

void SyncLogger::FUN_005adfe0(const char *, int, int, const char *, const double &)
{
}

void SyncLogger::FUN_005ae360(const char *, int, int, const char *, const unsigned long long &)
{
}

void SyncLogger::FUN_006aeae0(const char *, int, int, const char *, const unsigned int &, const char *)
{
}

void SyncLogger::FUN_006aecb0(const char *, int, int, const char *, const char *const &, const unsigned int &)
{
}

void SyncLogger::FUN_007f1cc0(const char *, int, int, const char *, const int &, const int &)
{
}

void SyncLogger::FUN_007f1e90(const char *, int, int, const char *, const int &, const char *const &, const float &,
      const float &, const float &, const float &, const float &, const unsigned int &)
{
}

void SyncLogger::FUN_007f2310(const char *, int, int, const char *, const float &, const float &, const float &,
      const float &)
{
}

void SyncLogger::FUN_007fc730(const char *, int, int, const char *, const int &, const int &, const int &,
      const int &)
{
}

void SyncLogger::FUN_007fc960(const char *, int, int, const char *, const int &, const int &, const int &,
      const int &, const int &, const int &)
{
}

void SyncLogger::FUN_007fcbd0(const char *, int, int, const char *, const int &, const float &)
{
}

void SyncLogger::FUN_007fd010(const char *, int, int, const char *, const bool &, const bool &)
{
}

void SyncLogger::FUN_007fd1e0(const char *, int, int, const char *, const bool &, const bool &, const bool &,
      const char *const &, const float &, const float &, const int &)
{
}

void SyncLogger::FUN_0089f4e0(const char *, int, int, const char *, const int &, const float &, const float &)
{
}

void SyncLogger::FUN_0089f9b0(const char *, int, int, const char *, const int &, const float &, const unsigned char &)
{
}

void SyncLogger::FUN_0089fbc0(const char *, int, int, const char *, const int &, const char *const &, const float &,
      const float &, const float &, const float &, const float &, const unsigned int &, const int &)
{
}

void SyncLogger::FUN_0089fea0(const char *, int, int, const char *, const float &, const int &)
{
}

void SyncLogger::FUN_008a0070(const char *, int, int, const char *, const float &, const float &, const float &,
      const float &, const float &, const float &, const float &)
{
}

void SyncLogger::FUN_008a0320(const char *, int, int, const char *, const float &, const float &, const float &,
      const float &, const float &, const float &)
{
}

void SyncLogger::FUN_008a07d0(const char *, int, int, const char *, const int &, const int &, const int &)
{
}

void SyncLogger::FUN_008a09e0(const char *, int, int, const char *, const unsigned int &, const float &,
      const float &, const float &, const float &)
{
}

void SyncLogger::FUN_008a0c40(const char *, int, int, const char *, const unsigned int &, const float &,
      const float &, const float &, const float &, const float &, const float &)
{
}

void SyncLogger::FUN_008a0ef0(const char *, int, int, const char *, const unsigned int &, const float &,
      const float &, const String &, const String &)
{
}

void SyncLogger::FUN_006881e0(const char *, int, int, const char *, const float &, const float &)
{
}

void SyncLogger::FUN_006885e0(const char *, int, int, const char *, const int &, const int &, const float &,
      const float &, const int &, const int &, const unsigned int &)
{
}

void SyncLogger::FUN_00729070(const char *, int, int, const char *, const int &, const char *const &, const int &)
{
}

void SyncLogger::FUN_007666e0(const char *, int, int, const char *, const String &)
{
}

void SyncLogger::FUN_008a1140(const char *, int, int, const char *, const int &, const String &, const String &)
{
}

void SyncLogger::FUN_008b0f60(const char *, int, int, const char *, const String &, const int &, const short &,
      const float &, const float &, const float &, const String &)
{
}

Result SyncLogger::destroy()
{
    delete g_syncLogger;
    g_syncLogger = NULL;
    return Result();
}

// --- the operating system ---------------------------------------------------------------

// What the game asks of the operating system. The original sets the timer's
// resolution to a millisecond and finds the directory the player's files go
// in; a browser has neither to set up yet.
TOSServices::TOSServices() : unk_0x0(NULL), m_window(NULL)
{
}

TOSServices::~TOSServices()
{
}

// Shows the player an error: on the console here.
void TOSServices::showError(int, const char *title, const char *message, const char *file, int line)
{
    printf("[%s] %s (%s:%d)\n", title != NULL ? title : "", message != NULL ? message : "", file != NULL ? file : "",
           line);
}

// The display: 32 bits per pixel, and the size of the screen the game was
// made for (1366 x 768, Main's default) until the page gives its own.
unsigned int TOSServices::getDisplayBitsPerPixel()
{
    return 32;
}

void TOSServices::getDesktopSize(unsigned int *width, unsigned int *height)
{
    *width = 1366;
    *height = 768;
}

// The game's window, which the original keeps for its message boxes.
void TOSServices::FUN_004c8ad0(HWND)
{
}

// The time of day, from the browser's clock in its time zone.
TOSServices::TimeOfDay TOSServices::getTimeOfDay()
{
    time_t now = time(NULL);
    struct tm parts;
    localtime_r(&now, &parts);
    TimeOfDay result;
    result.year = parts.tm_year + 1900;
    result.month = parts.tm_mon + 1;
    result.day = parts.tm_mday;
    result.hour = parts.tm_hour;
    result.minute = parts.tm_min;
    result.second = parts.tm_sec;
    return result;
}

// Today's date, from the same clock (the original's 0x82b360 reads the date
// its 0x82af40 keeps: the year since 1900 plus 1900, the month plus one).
TOSServices::CalendarDate TOSServices::getDate()
{
    time_t now = time(NULL);
    struct tm parts;
    localtime_r(&now, &parts);
    CalendarDate result;
    result.year = parts.tm_year + 1900;
    result.month = parts.tm_mon + 1;
    result.day = parts.tm_mday;
    return result;
}

// The game's options as Windows keeps them, in the registry; the browser keeps
// the numbers in its local storage (below). The getter and the setter of a
// number are the game's (engine/registryoptions.cpp): the setter keeps the
// value within the table's bounds and writes it through the key's 0x82cab0.
static void ReadStoredNumberOptions(RegistryOptions *options);

// The number options' table, the executable's (0xaaca40, filled at start-up
// by its static initialiser 134, 0x4102f0: the index, the name, the
// default, the least and the most), but for two that differ in the
// browser: 1 "Mode Display" (the executable's 1, maximised, from 0 to 2) is
// 0, windowed, the page's canvas; 14 "Render Vsync" (1; NOVSYNC clears it)
// is 0, the browser paces the frames. Their bounds here are 0 and 0, so
// they stay 0 whatever the game sets; the others are kept in the page's
// local storage, each as it is set.
static const RegistryOptions::NumberOption s_numberTable[20] = {
    {0, "Fps Max v4.8", 60, 10, 1000},
    {1, "Mode Display", 0, 0, 0},
    {2, "Mode Advanced Buttons", 1, 0, 1},
    {3, "Mouse Two Button", 1, 0, 1},
    {4, "Mouse Clamp", 1, 0, 1},
    {5, "Audio Volume Music", 100, 0, 100},
    {6, "Audio Volume Sound", 100, 0, 100},
    {7, "Mode Garrisoning", 1, 0, 1},
    {8, "Mode Player Color", 1, 0, 1},
    {9, "Render 3D Water", 1, 0, 1},
    {10, "RMB Scroll", 1, 0, 1},
    {11, "Rollover Text", 1, 0, 1},
    {12, "Scroll Speed", 20, 5, 100},
    {13, "Render ShadowAA", 1, 0, 1},
    {14, "Render Vsync", 0, 0, 0},
    {15, "Audio Taunts v1.0", 1, 0, 1},
    {16, "Mod Verify Autoclose", 0, 0, 1},
    {17, "Old Files Relocated", 0, 0, 1},
    {18, "Camera Accel", 128, 0, 255},
    {19, "Record Campaign Games", 1, 0, 1},
};

// The game's key (the executable's path); its number values of the table's
// names go to the page's storage.
static const char s_gameKeyPath[] = "Software\\Microsoft\\Microsoft Games\\Age of Empires II HD";

RegistryOptions::RegistryOptions() : m_key(NULL), m_numberTable(s_numberTable)
{
    g_registryOptions = this;
    m_key = new RegistryKey(s_gameKeyPath);
    ReadStoredNumberOptions(this);
}

RegistryOptions::~RegistryOptions()
{
    delete m_key;
    g_registryOptions = NULL;
}

// The text options by name (the language, the language Steam last gave).
// Kept for the page's life only: languages other than English are deferred.
static std::map<std::string, std::string> s_textOptions;

const char *RegistryOptions::getTextOption(const char *name)
{
    std::map<std::string, std::string>::const_iterator found = s_textOptions.find(name);
    return found != s_textOptions.end() ? found->second.c_str() : NULL;
}

void RegistryOptions::setTextOption(const char *name, const char *value)
{
    s_textOptions[name] = value != NULL ? value : "";
}

// clang-format off
EM_JS(int, ReadStoredOption, (int index, int fallback), {
        if (typeof localStorage === 'undefined')
            return fallback;
        var value = localStorage.getItem('aoe2hd.option.' + index);
        return value === null ? fallback : parseInt(value, 10) | 0;
});

EM_JS(void, WriteStoredOption, (int index, int value), {
        if (typeof localStorage !== 'undefined')
            localStorage.setItem('aoe2hd.option.' + index, String(value));
});
// clang-format on

// The executable's reading of the numbers (0x44cd60): each the registry's
// value, its default when there is none, kept within its bounds.
static void ReadStoredNumberOptions(RegistryOptions *options)
{
    for (int i = 0; i < 20; i++) {
        const RegistryOptions::NumberOption &option = s_numberTable[i];
        int value = ReadStoredOption(i, option.defaultValue);
        options->m_numbers[i] = value < option.least ? option.least : value > option.most ? option.most : value;
    }
}

// Writing the options to the registry: nothing to do, each is stored as it is
// set.
void RegistryOptions::writeOptions()
{
}

// --- mods ----------------------------------------------------------------------------------

// No mods in the browser: the manager exists and has none.
ModManager::ModManager()
{
    g_modManager = this;
}

ModManager::~ModManager()
{
}

// With no mods, a file is always the game's own: the path in the storage
// point's directory, in the player's language where the storage point has
// one. (What the original's 0x7cd7c0 does when no mod has the file.)
const String &ModManager::getFilePath(StoragePoint point, const String &path, int)
{
    static String fullPath;
    fullPath = g_fileSystem->GetStoragePointPath(point);
    fullPath += path;
    if (g_fileSystem->IsStoragePointLocalized(point)) {
        String unresolved(fullPath);
        g_fileSystem->ResolveLocalePathQuietly(StoragePoint::NONE, unresolved, &fullPath);
    }
    return fullPath;
}

// With no mods, a file of a package is always the game's own: the storage
// point's directory and the path. (What the original's 0x7cd9c0 does for
// the mod -1, or a mod that is not there.)
const String &ModManager::getModPath(StoragePoint point, const String &path, int)
{
    static String fullPath;
    fullPath = g_fileSystem->GetStoragePointPath(point);
    fullPath += path;
    return fullPath;
}

// With no mods, every file is the game's own, whatever mod is asked for: the
// storage point's directory and the path. (What the original's 0x7cdac0
// does for the id 0, or a mod that is not there.)
const String &ModManager::getFilePathInMod(StoragePoint point, const String &path, unsigned long long, int)
{
    static String fullPath;
    fullPath = g_fileSystem->GetStoragePointPath(point);
    fullPath += path;
    return fullPath;
}

// With no mods, no mod has a directory: a campaign's file is the game's own.
// (What the original's 0x7ce2a0 does when no mod's directory is the path.)
ModPackage *ModManager::getModByDirectory(const String &)
{
    return NULL;
}

// With no mods, none replaces the game's data. (What the original's 0x7ce330
// finds in an empty list of mods.)
ModPackage *ModManager::getDataMod()
{
    return NULL;
}

ref_ptr<ui::Drawable> ModManager::getIconDataSet()
{
    return m_iconDataSet;
}

ref_ptr<ui::Drawable> ModManager::getIconPublishedNewer()
{
    return m_iconPublishedNewer;
}

// With no mods, no mod has a Workshop id. (What the original's 0x7ce240
// finds in an empty list.)
ModPackage *ModManager::getModByWorkshopId(unsigned long long, int)
{
    return NULL;
}

// With no mods, there is none to tell. (The original's 0x7cf9f0 tells each
// mod of the list.)
void ModManager::setModInUse(ModPackage *)
{
}

ModPackage *ModManager::getMod(unsigned int index)
{
    return index < m_mods.size() ? m_mods[index] : NULL;
}

// No mod exists to be asked for its data files' CRC (0x7d2270); a mod
// made only to be described has none.
unsigned int ModPackage::getDataChecksum()
{
    return 0;
}

// With no mods, a description has no files (0x7d20d0), no directory
// (0x7d2100), no file of a storage point (0x7d2760) and no data file of its
// own (0x7d2980). Every caller asks only of a mod the manager lists, and it
// lists none.
std::vector<String> *ModPackage::getFiles(StoragePoint)
{
    return NULL;
}

const String &ModPackage::getDirectory(StoragePoint)
{
    static String directory;
    return directory;
}

bool ModPackage::hasFile(StoragePoint, const String &)
{
    return false;
}

bool ModPackage::hasDataFile()
{
    return false;
}

// A mod's description, which callers make to be told which mod a file comes
// from: with no mods it stays empty (no name).
ModPackage::ModPackage()
    : unk_0x0(0), unk_0x408(0), unk_0x40c(0), m_isEnabled(false), unk_0x419(false), unk_0x41a(false), unk_0x428(0),
      unk_0x42c(0), unk_0x430(0)
{
    memset(unk_0x10, 0, sizeof unk_0x10);
    memset(unk_0x400, 0, sizeof unk_0x400);
    memset(unk_0x410, 0, sizeof unk_0x410);
}

// --- sound -----------------------------------------------------------------------------------

// The mixer's volumes and its silence (NOSOUND); the sound itself goes out
// through DirectSound, which platform/web/dsound.cpp makes over Web Audio.
Result sound::Mixer::create()
{
    // The executable's constructor (0x46b260): the master volume and the
    // movies' from the options 6 and 5, the other kinds whole.
    Mixer *mixer = get();
    mixer->m_masterVolume = Clamp<float>((float)g_registryOptions->getNumberOption(6) / 100.0f, 0.0f, 1.0f);
    mixer->m_silent = false;
    mixer->m_kindVolume[0] = Clamp<float>((float)g_registryOptions->getNumberOption(5) / 100.0f, 0.0f, 1.0f);
    mixer->m_kindVolume[1] = 1.0f;
    mixer->m_kindVolume[2] = 1.0f;
    return Result();
}

Result sound::Mixer::destroy()
{
    return Result();
}

sound::Mixer *sound::Mixer::get()
{
    static Mixer mixer;
    return &mixer;
}

void sound::Mixer::setSilent(bool)
{
}

// Music waits until the game is playable.
Result GameMusicManager::create()
{
    Deferred("music");
    return Result();
}

Result GameMusicManager::destroy()
{
    return Result();
}

// --- the registry, the debugging log, the performance tracker --------------------------------

// A key of the registry (game/basegame.cpp asks for DirectDraw's
// compatibility key): the browser keeps its values for the page's life only,
// by key and name.
static std::map<std::string, std::string> s_registryValues;

RegistryKey::RegistryKey(const char *path) : m_machineKey(NULL), m_userKey(NULL), m_machineReadKey(NULL), m_disposition(0)
{
    // The browser keeps the key's path in the text buffer (the values live
    // in s_registryValues by path and name).
    memset(m_text, 0, sizeof m_text);
    snprintf(m_text, sizeof m_text, "%s", path != NULL ? path : "");
}

RegistryKey::~RegistryKey()
{
}

// The executable's read (0x82c9d0) gives the value or NULL; the text is
// kept apart from the buffer that holds the path.
const char *RegistryKey::getStringValue(bool, const char *name)
{
    static std::string s_read;
    std::map<std::string, std::string>::const_iterator found =
        s_registryValues.find(std::string(m_text) + "\\" + (name != NULL ? name : ""));
    if (found == s_registryValues.end())
        return NULL;
    s_read = found->second.substr(0, 0xff);
    return s_read.c_str();
}

bool RegistryKey::setBinaryValue(bool, const char *name, const void *data, int size)
{
    s_registryValues[std::string(m_text) + "\\" + (name != NULL ? name : "")] =
        std::string(static_cast<const char *>(data), size > 0 ? size : 0);
    return true;
}

bool RegistryKey::setStringValue(bool, const char *name, const char *text, int size)
{
    s_registryValues[std::string(m_text) + "\\" + (name != NULL ? name : "")] =
        std::string(text != NULL ? text : "", text != NULL && size > 0 ? strnlen(text, size) : 0);
    return true;
}

// A number value: the game's options (a name of their table, in the game's
// key) go to the page's storage, by their index; the others are kept for the
// page's life.
bool RegistryKey::setNumberValue(bool, const char *name, int value)
{
    if (name == NULL)
        return false;
    if (strcmp(m_text, s_gameKeyPath) == 0) {
        for (int i = 0; i < 20; i++) {
            if (strcmp(s_numberTable[i].name, name) == 0) {
                WriteStoredOption(i, value);
                return true;
            }
        }
    }
    s_registryValues[std::string(m_text) + "\\" + name] = std::to_string(value);
    return true;
}

// The developers' debugging log: nothing is kept.
TDebuggingLog::TDebuggingLog() : m_timestampMilliseconds(0), m_file(NULL), unk_0xcec(0)
{
}

TDebuggingLog::~TDebuggingLog()
{
}

void TDebuggingLog::setLogToFile(int)
{
}

void TDebuggingLog::setLogToOutput(int)
{
}

void TDebuggingLog::setTimestampMilliseconds(int)
{
}

// The performance tracker measures the frames for the developers' scripts;
// none runs in the browser.
PerformanceTracker::PerformanceTracker() : unk_0x0(0)
{
}

PerformanceTracker::~PerformanceTracker()
{
}

void PerformanceTracker::beginDraw()
{
}

void PerformanceTracker::beginUpdate()
{
}

void PerformanceTracker::endDraw()
{
}

void PerformanceTracker::endUpdate()
{
}

void PerformanceTracker::FUN_00761a10()
{
}

bool PerformanceTracker::isRunning()
{
    return false;
}

bool PerformanceTracker::isDone()
{
    return false;
}

void PerformanceTracker::addFrameRateSample(double)
{
}

void PerformanceTracker::endFrame()
{
}
