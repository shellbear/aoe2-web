// modmanager.cpp: the mods the game takes its files from (ModManager, which
// src/Decomp/Placeholders.h declares; the browser replaces it with one that
// has no mods). Partly reconstructed: its command-line options (the category
// "ModManager", its three options and the function that adds the category,
// which Engine::create calls third), the test of NOMODS, and what the game
// does once the mods are validated (the rest of the game's setup, the mods
// screen's icons and the pre-order achievement), with the two conversions of
// a time it uses.
//
// Original path: modmanager.cpp, the path its log calls pass (0x7ce440). The
// file lies among the files directly under the source tree, between synclogger.cpp and main.cpp, after
// the developer tools' file (ToolManager's), and runs from 0x7cbd50 to
// 0x7d0170. It starts with instances of templates (`??$`, which sort first):
// std::vector<String>'s assignment from a range (0x7cbd50, which only
// ModManager's 0x7cce60 calls), std::sort's helpers (0x7cbf80 to 0x7cc3f0) and
// Loggg's log for five lists of arguments (0x7cc670 to 0x7ccc10); then
// ModManager's constructor (0x7ccc40), its destructor (0x7ccd40) and its
// methods, in the order of their names. At 0x7d0170 the instances of Loggg's
// log start the next file. Its static initialisers are 512 to 515 (0x4257d0 to
// 0x425990), and its data runs from the manager (0xaf5890, g_modManager) to
// the end of its last option (0xaf5a28).
//
// The adder's name is ours. It lies among ModManager's methods, after
// 0x7ce3b0 and 0x7ce3c0 (which return the names "_preview-icon.jpg" and
// "_publish-info.txt") and 0x7ce3d0 (which the constructor calls: it sets two
// members, asks Steam whether the player is logged on and goes on to
// 0x7cd3b0), and in front of 0x7ce430 (which reads NOMODS): 37 of the
// file's functions lie in front of it and 10 after it, and none of their
// names is known.
// The name takes the form all the adders take: in BaseWorld's and World's
// files the adder sorts between the methods init_sprites and loadDatFile
// (game/baseworld.cpp), where no name starting "add" can.
//
// The names of the functions written here are ours too. TimetToFileTime
// (0x7cd140) is the name of the conversion the Windows documentation gives;
// it must sort between the names of 0x7cce60 and 0x7cd170, as
// timetToSystemTime (0x7cfaa0) must between those of 0x7cfa40 and 0x7cfae0.
// isDisabled (0x7ce430, which reads NOMODS) and onModsValidated (0x7ce440,
// which the Steam workshop's start has the main thread call once the mods
// are validated, or at once with NOMODS) sort after the adder and in front
// of 0x7cf1e0.
//
// Written here: 0x7cd140, the adder (0x7ce410), 0x7ce430, 0x7ce440 and
// 0x7cfaa0. Not reconstructed yet: everything else from 0x7cbd50 to
// 0x7d0170. The instance of Loggg's log for six unsigned shorts and a text
// (0x7cc7e0, with Channel's at 0x7cc670) that onModsValidated calls is one of
// the template instances at the file's start.

#include "modmanager.h"

#include <time.h>

#include <windows.h>

#include <steam/steam_api.h>

#include "Decomp/Placeholders.h"
#include "engine/core/commandline.h"
#include "engine/core/errors.h"
#include "engine/core/log.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "engine/ui/imagefactory.h"
#include "engine/ui/uicolor.h"
#include "game/dlc/gameversionmanager.h"
#include "game/game.h"

// 0x4257d0 (static initialiser 512)
// The mods' options. The manager reads each option's m_set where it needs it,
// in functions: isDisabled (0x7ce430) NOMODS, 0x7ce150 returns
// GETDESYNCSREPORTS and 0x7cf730 (which removes the items the player
// unsubscribed from) reads LOSEDESYNCREPORTS. The names are ours; they sort as
// the static initialisers' addresses do (the compiler emits a file's
// initialisers, ??__E<name>, in the order of their names): NOMODS's lies
// between the category's and GETDESYNCSREPORTS's.
static CommandLineCategory s_commandLineOptions("ModManager");   // 0xaf5898
// 0x425890 (static initialiser 513)
static FlagCommandLineHandler s_disableMods(&s_commandLineOptions, "NOMODS",
                                            "Disable all Mods (Except for DLC/Embedded Mods)");   // 0xaf58d8
// 0x425910 (static initialiser 514)
static FlagCommandLineHandler s_getDesyncsReports(
    &s_commandLineOptions, "GETDESYNCSREPORTS",
    "Subscribe to all desync tagged workshop items. Could be huge...");   // 0xaf5948
// 0x425990 (static initialiser 515)
static FlagCommandLineHandler s_loseDesyncReports(&s_commandLineOptions, "LOSEDESYNCREPORTS",
                                                  "Unsubscribe to all desync tagged workshop items.");   // 0xaf59b8

// The Steam applications whose first purchase the pre-order achievement
// looks at: the game, The Forgotten, The African Kingdoms and Rise of the
// Rajas.
static const uint32 s_baseAppId = 221380;
static const uint32 s_dlc1AppId = 239550;
static const uint32 s_dlc2AppId = 355950;
static const uint32 s_dlc3AppId = 488060;

// Whether a day is the deadline's or an earlier one; the time of day does not
// count. Inline: the executable expands it, with the deadline's numbers.
inline bool isOnOrBefore(const SYSTEMTIME &day, const SYSTEMTIME &deadline)
{
    return day.wYear < deadline.wYear
           || day.wYear == deadline.wYear
                  && (day.wMonth < deadline.wMonth || day.wMonth == deadline.wMonth && day.wDay <= deadline.wDay);
}

// 0x7cd140
// The C runtime's time (seconds since 1970, only its low 32 bits counted) as
// Windows' FILETIME (tenths of a microsecond since 1601).
void ModManager::TimetToFileTime(const time_t &time, FILETIME *fileTime)
{
    LONGLONG ticks = (LONGLONG)(LONG)time * (LONG)10000000 + 116444736000000000LL;
    fileTime->dwLowDateTime = (DWORD)ticks;
    fileTime->dwHighDateTime = (DWORD)(ticks >> 32);
}

// 0x7ce410
void installModManagerOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}

// 0x7ce430
bool ModManager::isDisabled()
{
    return s_disableMods.m_set;
}

// 0x7ce440
// What the game does once the mods are validated (the Steam workshop's start
// has the main thread call it): the interface's colours, the rest of the
// game's setup (which must work), the icons of the mods screen, the pre-order
// achievement (the game or one of its expansions first bought by its
// deadline), and the mods each data set takes its data from.
void ModManager::onModsValidated()
{
    loadUiColors();
    FatalOnFailure(g_game->GameSetupPostModManagerInit());

    FilePath anyIcon(StoragePoint::TEXTURES, "ui\\icon-any.png");
    FilePath dataSetIcon(StoragePoint::TEXTURES, "ui\\mm-dataset-icon-16x16.png");
    FilePath legacyIcon(StoragePoint::TEXTURES, "ui\\mm-legacy1-icon-16x16.png");
    FilePath publishedIcon(StoragePoint::TEXTURES, "ui\\mm-published2-icon-16x16.png");
    FilePath publishedNewerIcon(StoragePoint::TEXTURES, "ui\\mm-published4-icon-16x16.png");
    FilePath subscribedIcon(StoragePoint::TEXTURES, "ui\\mm-subscribed2-icon-16x16.png");
    FilePath unpublishedIcon(StoragePoint::TEXTURES, "ui\\mm-unpublished1-icon-16x16.png");
    m_iconAny = ui::g_imageFactoryManager->GetImage(anyIcon.Resolve().cString());
    m_iconDataSet = ui::g_imageFactoryManager->GetImage(dataSetIcon.Resolve().cString());
    m_iconLegacy = ui::g_imageFactoryManager->GetImage(legacyIcon.Resolve().cString());
    m_iconPublished = ui::g_imageFactoryManager->GetImage(publishedIcon.Resolve().cString());
    m_iconPublishedNewer = ui::g_imageFactoryManager->GetImage(publishedNewerIcon.Resolve().cString());
    m_iconSubscribed = ui::g_imageFactoryManager->GetImage(subscribedIcon.Resolve().cString());
    m_iconUnpublished = ui::g_imageFactoryManager->GetImage(unpublishedIcon.Resolve().cString());

    SYSTEMTIME baseDeadline = {2013, 5, 1, 9, 1, 1, 1, 1};
    SYSTEMTIME dlc1Deadline = {2013, 12, 1, 7, 1, 1, 1, 1};
    SYSTEMTIME dlc2Deadline = {2015, 12, 1, 5, 1, 1, 1, 1};
    SYSTEMTIME dlc3Deadline = {2017, 2, 1, 1, 1, 1, 1, 1};
    SYSTEMTIME baseBought = timetToSystemTime(SteamApps()->GetEarliestPurchaseUnixTime(s_baseAppId));
    SYSTEMTIME dlc1Bought = timetToSystemTime(SteamApps()->GetEarliestPurchaseUnixTime(s_dlc1AppId));
    SYSTEMTIME dlc2Bought = timetToSystemTime(SteamApps()->GetEarliestPurchaseUnixTime(s_dlc2AppId));
    SYSTEMTIME dlc3Bought = timetToSystemTime(SteamApps()->GetEarliestPurchaseUnixTime(s_dlc3AppId));
    bool baseInTime = isOnOrBefore(baseBought, baseDeadline);
    bool dlc1InTime = isOnOrBefore(dlc1Bought, dlc1Deadline);
    bool dlc2InTime = isOnOrBefore(dlc2Bought, dlc2Deadline);
    bool dlc3InTime = isOnOrBefore(dlc3Bought, dlc3Deadline);
    g_log->log(__FILEW__, __LINE__, "Main", true, "Preorder achievement check:"); // :172
    g_log->log(__FILEW__, __LINE__, "Main", true, "  base bought: %04d.%02d.%02d, deadline: %04d.%02d.%02d (%s)", // :174
               baseBought.wYear, baseBought.wMonth, baseBought.wDay, baseDeadline.wYear, baseDeadline.wMonth,
               baseDeadline.wDay, baseInTime ? "SUCCESS!" : "too late");
    g_log->log(__FILEW__, __LINE__, "Main", true, "  dlc1 bought: %04d.%02d.%02d, deadline: %04d.%02d.%02d (%s)", // :176
               dlc1Bought.wYear, dlc1Bought.wMonth, dlc1Bought.wDay, dlc1Deadline.wYear, dlc1Deadline.wMonth,
               dlc1Deadline.wDay, dlc1InTime ? "SUCCESS!" : "too late");
    g_log->log(__FILEW__, __LINE__, "Main", true, "  dlc2 bought: %04d.%02d.%02d, deadline: %04d.%02d.%02d (%s)", // :178
               dlc2Bought.wYear, dlc2Bought.wMonth, dlc2Bought.wDay, dlc2Deadline.wYear, dlc2Deadline.wMonth,
               dlc2Deadline.wDay, dlc2InTime ? "SUCCESS!" : "too late");
    g_log->log(__FILEW__, __LINE__, "Main", true, "  dlc3 bought: %04d.%02d.%02d, deadline: %04d.%02d.%02d (%s)", // :180
               dlc3Bought.wYear, dlc3Bought.wMonth, dlc3Bought.wDay, dlc3Deadline.wYear, dlc3Deadline.wMonth,
               dlc3Deadline.wDay, dlc3InTime ? "SUCCESS!" : "too late");
    if (baseInTime || dlc1InTime || dlc2InTime || dlc3InTime)
        SteamUserStats()->SetAchievement("ACHIEVEMENT_PREORDER");

    g_gameVersionManager->RefreshModDataSets();
}

// 0x7cfaa0
// The C runtime's time as a SYSTEMTIME in UTC.
SYSTEMTIME ModManager::timetToSystemTime(time_t time)
{
    FILETIME fileTime;
    TimetToFileTime(time, &fileTime);
    SYSTEMTIME systemTime;
    FileTimeToSystemTime(&fileTime, &systemTime);
    return systemTime;
}
