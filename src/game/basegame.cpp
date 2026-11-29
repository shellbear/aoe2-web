// basegame.cpp: the game (BaseGame, basegame.h), the game's random numbers
// and its command-line options. Partly reconstructed: what the program runs
// from the game's creation to the main loop (the constructor and the
// destructor, both setups and every part of them, the window class and the
// window, the palette, the draw system, the chat and the comm handler), the
// window's procedure and the handlers of the messages it hands on, the
// update, the program modes, the timings, the random numbers, the options,
// and the list of the hooks that see the window's messages first.
//
// Original path: game/basegame.cpp, the path its checks pass (at 0x53ecd0,
// at 0x53f780 and others). The file runs from 0x53c680 to 0x5437e0, its static
// initialisers are 170 to 270 (0x4151f0 to 0x418390, all of them the
// category and its options) and the category and the options lie from
// 0xaef02c to 0xaf1af0 in .bss, among the file's other globals (0xaeef98 to
// 0xaf1af2). In front of it lies the last of game/ai (taiuaimd.cpp, to
// 0x53c680). It starts with NumberCommandLineHandler's deleting destructor,
// which lies with the first file that makes such a handler, out of the order
// of decorated names, as the log's handlers' destructors do in log.cpp; then
// come the instances of templates (`??$`, 0x53c6f0 to 0x53d840), the
// constructors (BaseGame's at 0x53d840, ObjectIdLists' at 0x53dfa0), the
// destructors (BaseGame's at 0x53e490, ObjectIdLists' at 0x53e920,
// ProgramMode's at 0x53e980), the deleting destructors (BaseGame's at
// 0x53ea90, slot 0; ProgramMode's at 0x53eac0) and from 0x53eb30 BaseGame's
// methods and the file's other functions, in the order of their names. The
// last is BaseGame's slot 1 (0x542f40); at 0x5437e0 AchievementsSequenceItem's
// constructor starts the next file.
//
// The function that adds the category (0x541580) lies among BaseGame's
// methods, 75 functions after 0x53eb30 and 45 before the end: after two that
// count something (0x541560 and 0x541570 add one to +0x1e0 and +0x1dc) and in
// front of one that tells whether a command (by its number) is allowed
// (0x5415a0), then slot 15, an empty function. None of their names is known.
// The adder's name is ours, of the form all the adders take: in BaseWorld's
// and World's files the adder sorts between the methods init_sprites and
// loadDatFile (game/baseworld.cpp), where no name starting "add" can; here
// too it sorts late. The random numbers' names are the old engine's
// (debug_rand, debug_srand): their texts call them rand() and srand(), and
// they sort in the right order (0x5404f0 in front of 0x540680).
//
// Not written here, as they come from templates, from headers or from the
// compiler:
//   0x53c6f0 to 0x53d840   instances of templates: std::operator!= of the
//                          unique_ptr of the world and nullptr (0x53c6f0),
//                          std::vector<BaseGameSpan>::resize (0x53c960), the
//                          String option's copy of its value into a buffer
//                          (0x53cce0, 0x53d700), SyncLogger's log for five
//                          lists of arguments (0x53ce20 to 0x53d540), and
//                          Loggg::Channel::log and Loggg::log for one list of
//                          arguments (0x53d750, 0x53d810)
//   0x53eac0               ProgramMode's deleting destructor
//   0x53ea90               BaseGame's deleting destructor
//   0x541660               ProgramMode's slot 9 (inline in basegame.h)
// Also a span's getter (0x53f450); the copies
// of slots 50 and 51 (0x53fc60, which return 1) and 15 (0x541650, empty),
// inline in basegame.h, claimed, and the out-of-line copies of the
// constructors of FlagCommandLineHandler, StringCommandLineHandler and
// ValueCommandLineHandler (0x53de60, 0x53e0f0, 0x53e270) and ProgramMode's
// destructor (0x53e980).
// Also String's formatting constructors of two and one
// arguments (0x53e030, 0x53e090), the copies the compiler kept out of line.
// Not reconstructed yet: everything else from 0x53eb30 to 0x5437e0, 51
// functions (most of them under 0x80 bytes), none of which the functions
// written here call directly. Among them BaseGame's slots 59 (0x53fee0) and
// 60 (0x53fd60), the function that tells whether a command is allowed
// (0x5415a0) and the one that asks the hooks about a message (0x53f630).
//
// The names RegisterDirectDrawCompatibility (0x53f780), handleMouseWheel
// (0x540e70), handleUserCommand (0x540e80), repaint (0x541680),
// setup_base_palette (0x541c20), setup_window_class (0x542ab0),
// show_window_title (0x542c70), AddHookKeyAndCommands (0x53eb30) and
// OnHookKeyAndCommandsDestroyed (0x53f5e0) are ours, chosen to sort where the
// functions lie. WndProc (0x541830), the window class's procedure, is not: lying
// between repaint and setProgramMode, its real name sorts between them.

#include "game/basegame.h"

#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <windows.h>
#include <d3d9.h>

#include <steam/steam_api.h>

#include "Decomp/Placeholders.h"
#include "keptoutofline.h"
#include "engine/core/commandline.h"
#include "engine/core/errors.h"
#include "engine/core/log.h"
#include "engine/core/strformat.h"
#include "engine/core/timesystem.h"
#include "engine/core/updatemanager.h"
#include "engine/errorhandler.h"
#include "engine/filesystem.h"
#include "engine/filesystem/pathutils.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/localization/common/utf8conversion.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/cursor.h"
#include "engine/render/drawarea.h"
#include "engine/render/drawsystem.h"
#include "engine/render/mousepointer.h"
#include "engine/render/palette.h"
#include "engine/render/shape.h"
#include "engine/resource/resourcename.h"
#include "engine/result.h"
#include "engine/sound/soundmanager.h"
#include "engine/strings/strings.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/standardcursors.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/comm/com_sync.h"
#include "game/dlc/civilization.h"
#include "game/world/worldplayer.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/settings/playerprofilemanager.h"
#include "m_s_obj.h"
#include "paletteresource.h"
#include "pauserequest.h"
#include "stat_obj.h"
#include "ucs2utf8.h"

// Not reconstructed yet.


// fopen, kept in a function of main.cpp (0x7d4160).
FILE *openLogFile(const char *path, const char *mode);

// Defined here.

void RegisterDirectDrawCompatibility();

BaseGame *g_baseGame;                   // 0xaeef98
int DAT_00aeefa8;                       // 0xaeefa8, handed to the debugging log
HINSTANCE g_instance;                   // 0xaeefac
HWND g_mainWindow;                      // 0xaeefb0
TChat *g_chat;                          // 0xaeefb4
CommHandler *g_commHandler;             // 0xaeefb8
int g_logFps;                           // 0xaeefe4, the option LOGFPS
FILE *g_fpsLog;                         // 0xaeefe8, logs\fps.txt while LOGFPS is on
// 0xaeeff0 to 0xaeeffc: four numbers the frames' log writes after the
// world's time; nothing in the executable sets them.
unsigned long DAT_00aeeff0;
long DAT_00aeeff4;
long DAT_00aeeff8;
long DAT_00aeeffc;
int DAT_00aef004;                       // 0xaef004, handed to the comm handler
int DAT_00aef008;                       // 0xaef008
int g_outOfSync;                       // 0xaef010, the game's (game.cpp clears and reads them)
int g_endedByDesync;                       // 0xaef014
int g_recordingFailed;                       // 0xaef018

// 0x4155f0 (static initialiser 170)
// The game's options. The game reads each option's m_set (+0x40) or m_value
// (+0x44) where it needs it: setup_cmd_options reads DPISCALING, SKIPINTRO,
// SYSTEMMEMORY, WINDOW, NO_COLOR_FILL, NOVSYNC and LOGFPS,
// setup_debugging_log copies the values of LOGDIR and LOGNAME,
// setup_sound_system (0x5429b0) reads NOSOUND and check_multi_copies LOBBY.
// Nothing in this build reads the others.
//
// The names are ours. They sort as the static initialisers' addresses do (the
// compiler emits a file's initialisers, ??__E<name>, in the order of their
// names), which explains those that are not the option's own: NOAICHEAT's
// initialiser sorts between ALLGRASS's and ALLOWCP's, LOGMOVE's between
// CUBEOUTLINE's and DEVELOPER's, DONOTUSELOWLEVELPATHING's after
// DONOTUSEOLDPATHING's, SYSTEMMEMORY's after USEOLDPATHING's, NOCP's after
// NOCOMMSPEED's, and the String LOGNET's in front of the flag LOGNET's; LOGAI
// sorts after LOGACTION, so its "AI" is not in capitals.
static CommandLineCategory s_commandLineOptions("BaseGame");   // 0xaef02c
// 0x417cb0 (static initialiser 171)
static FlagCommandLineHandler s_skipIntro(&s_commandLineOptions, "SKIPINTRO", "Skip the intro movies");   // 0xaef068
// 0x415a30 (static initialiser 172)
static FlagCommandLineHandler s_dpiScaling(&s_commandLineOptions, "DPISCALING", "???");   // 0xaef0d8
// 0x418290 (static initialiser 173)
static FlagCommandLineHandler s_useSystemMemory(&s_commandLineOptions, "SYSTEMMEMORY", "???");   // 0xaef148
// 0x416fd0 (static initialiser 174)
static FlagCommandLineHandler s_noColorFill(
    &s_commandLineOptions, "NO_COLOR_FILL",
    "Disbales use of the graphics blitter to fill a rectange with a solid color");   // 0xaef1b8
// 0x418390 (static initialiser 175)
static FlagCommandLineHandler s_window(&s_commandLineOptions, "WINDOW",
                                       "Always launch app in windowed mode");   // 0xaef228
// 0x417450 (static initialiser 176)
static FlagCommandLineHandler s_noVSync(&s_commandLineOptions, "NOVSYNC",
                                        "Disable Vertical Synchronization");   // 0xaef298
// 0x4164f0 (static initialiser 177)
static FlagCommandLineHandler s_logFPS(&s_commandLineOptions, "LOGFPS", "Log Frames per Second");   // 0xaef308
// 0x416e40 (static initialiser 178)
static FlagCommandLineHandler s_networkDebug(&s_commandLineOptions, "NETWORK_DEBUG",
                                             "Debug network activity");   // 0xaef378
// 0x4174d0 (static initialiser 179)
static FlagCommandLineHandler s_oldLOS(&s_commandLineOptions, "OLDLOS",
                                       " used for savegame compatibility with old LOS shape");   // 0xaef3e8
// 0x417150 (static initialiser 180)
static FlagCommandLineHandler s_noFootprints(&s_commandLineOptions, "NOFOOTPRINTS",
                                             "Disable snow footprints");   // 0xaef458
// 0x417830 (static initialiser 181)
static FlagCommandLineHandler s_rollover(&s_commandLineOptions, "ROLLOVER", "???");   // 0xaef4c8
// 0x418310 (static initialiser 182)
static FlagCommandLineHandler s_useVideoMemory(&s_commandLineOptions, "VIDEOMEMORY", "???");   // 0xaef538
// 0x415270 (static initialiser 183)
static FlagCommandLineHandler s_allCP(&s_commandLineOptions, "ALLCP", "All computer players?");   // 0xaef5a8
// 0x415d30 (static initialiser 184)
static FlagCommandLineHandler s_fastView(&s_commandLineOptions, "FASTVIEW", "???");   // 0xaef618
// 0x417d30 (static initialiser 185)
static FlagCommandLineHandler s_slowView(&s_commandLineOptions, "SLOWVIEW", "???");   // 0xaef688
// 0x417550 (static initialiser 186)
static FlagCommandLineHandler s_oneButton(&s_commandLineOptions, "ONEBUTTON", "Force One Button Mouse");   // 0xaef6f8
// 0x418010 (static initialiser 187)
static FlagCommandLineHandler s_twoButton(&s_commandLineOptions, "TWOBUTTON", "Force two button mouse");   // 0xaef768
// 0x4178b0 (static initialiser 188)
static FlagCommandLineHandler s_runLog(&s_commandLineOptions, "RUNLOG", "???");   // 0xaef7d8
// 0x417050 (static initialiser 189)
static FlagCommandLineHandler s_noCommSpeed(&s_commandLineOptions, "NOCOMMSPEED", "???");   // 0xaef848
// 0x417f90 (static initialiser 190)
static FlagCommandLineHandler s_syncStop(&s_commandLineOptions, "SYNCSTOP", "???");   // 0xaef8b8
// 0x417f10 (static initialiser 191)
static FlagCommandLineHandler s_stepMode(&s_commandLineOptions, "STEPMODE", "???");   // 0xaef928
// 0x417e90 (static initialiser 192)
static FlagCommandLineHandler s_squareOutline(&s_commandLineOptions, "SQUAREOUTLINE", "???");   // 0xaef998
// 0x4156b0 (static initialiser 193)
static FlagCommandLineHandler s_cubeOutline(&s_commandLineOptions, "CUBEOUTLINE", "???");   // 0xaefa08
// 0x415f10 (static initialiser 194)
static FlagCommandLineHandler s_groundOutline(&s_commandLineOptions, "GROUNDOUTLINE", "???");   // 0xaefa78
// 0x415cb0 (static initialiser 195)
static FlagCommandLineHandler s_edgeOutline(&s_commandLineOptions, "EDGEOUTLINE", "???");   // 0xaefae8
// 0x417650 (static initialiser 196)
static FlagCommandLineHandler s_profile(&s_commandLineOptions, "PROFILE", "Enable profiling");   // 0xaefb58
// 0x4170d0 (static initialiser 197)
static FlagCommandLineHandler s_noComputerPlayers(&s_commandLineOptions, "NOCP", "No Computer Players");   // 0xaefbc8
// 0x4153f0 (static initialiser 198)
static FlagCommandLineHandler s_allowCP(&s_commandLineOptions, "ALLOWCP", "Allow computer players");   // 0xaefc38
// 0x416090 (static initialiser 199)
static FlagCommandLineHandler s_logAi(&s_commandLineOptions, "LOGAI", "???");   // 0xaefca8
// 0x416110 (static initialiser 200)
static NumberCommandLineHandler s_logAiPlayer(&s_commandLineOptions, "LOGAI",
                                             "Output debug lgs for player index to logs");   // 0xaefd18
// 0x4171d0 (static initialiser 201)
static FlagCommandLineHandler s_noLogStatus(&s_commandLineOptions, "NOLOGSTATUS", "???");   // 0xaefd68
// 0x4159b0 (static initialiser 202)
static FlagCommandLineHandler s_dontUseLowLevelPathing(&s_commandLineOptions, "DONOTUSELOWLEVELPATHING",
                                                       "???");   // 0xaefdd8
// 0x418110 (static initialiser 203)
static FlagCommandLineHandler s_useLowLevelPathing(&s_commandLineOptions, "USELOWLEVELPATHING", "???");   // 0xaefe48
// 0x4158b0 (static initialiser 204)
static FlagCommandLineHandler s_doNotUseMidLevelPathing(&s_commandLineOptions, "DONOTUSEMIDLEVELPATHING",
                                                        "???");   // 0xaefeb8
// 0x418190 (static initialiser 205)
static FlagCommandLineHandler s_useMidLevelPathing(&s_commandLineOptions, "USEMIDLEVELPATHING", "???");   // 0xaeff28
// 0x415930 (static initialiser 206)
static FlagCommandLineHandler s_doNotUseOldPathing(&s_commandLineOptions, "DONOTUSEOLDPATHING", "???");   // 0xaeff98
// 0x418210 (static initialiser 207)
static FlagCommandLineHandler s_useOldPathing(&s_commandLineOptions, "USEOLDPATHING", "???");   // 0xaf0008
// 0x415830 (static initialiser 208)
static FlagCommandLineHandler s_doLogStatus(&s_commandLineOptions, "DOLOGSTATUS", "???");   // 0xaf0078
// 0x415370 (static initialiser 209)
// Given, it turns the computer players' cheating off.
static FlagCommandLineHandler s_allowAiCheat(&s_commandLineOptions, "NOAICHEAT", "???");   // 0xaf00e8
// 0x416f40 (static initialiser 210)
static FlagCommandLineHandler s_noChatCheatCodes(&s_commandLineOptions, "NOCHATCHEATCODES", "???");   // 0xaf0158
// 0x416c40 (static initialiser 211)
static FlagCommandLineHandler s_logUpdateChanges(&s_commandLineOptions, "LOGUPDATECHANGES", "???");   // 0xaf01c8
// 0x418090 (static initialiser 212)
static FlagCommandLineHandler s_uip(&s_commandLineOptions, "UIP", "Use InfluencePlacement");   // 0xaf0238
// 0x4152f0 (static initialiser 213)
static FlagCommandLineHandler s_allGrass(&s_commandLineOptions, "ALLGRASS", "All Terrain type Grass (0)");   // 0xaf02a8
// 0x4151f0 (static initialiser 214)
static FlagCommandLineHandler s_allCP1(&s_commandLineOptions, "ALLCP1", "???");   // 0xaf0318
// 0x417350 (static initialiser 215)
static FlagCommandLineHandler s_noPathLimit(&s_commandLineOptions, "NOPATHLIMIT", "???");   // 0xaf0388
// 0x416960 (static initialiser 216)
static FlagCommandLineHandler s_logPath(&s_commandLineOptions, "LOGPATH", "???");   // 0xaf03f8
// 0x416cc0 (static initialiser 217)
static FlagCommandLineHandler s_logUpdateTime(&s_commandLineOptions, "LOGUPDATETIME", "???");   // 0xaf0468
// 0x417ab0 (static initialiser 218)
static FlagCommandLineHandler s_showObs1(&s_commandLineOptions, "SHOWOBS1", "???");   // 0xaf04d8
// 0x417b30 (static initialiser 219)
static FlagCommandLineHandler s_showObs2(&s_commandLineOptions, "SHOWOBS2", "???");   // 0xaf0548
// 0x417bb0 (static initialiser 220)
static FlagCommandLineHandler s_showObs3(&s_commandLineOptions, "SHOWOBS3", "???");   // 0xaf05b8
// 0x417a30 (static initialiser 221)
static FlagCommandLineHandler s_showGroupIDs(&s_commandLineOptions, "SHOWGROUPIDS", "???");   // 0xaf0628
// 0x417c30 (static initialiser 222)
static FlagCommandLineHandler s_showUnitIDs(&s_commandLineOptions, "SHOWUNITIDS", "???");   // 0xaf0698
// 0x4179b0 (static initialiser 223)
static FlagCommandLineHandler s_showAiGroups(&s_commandLineOptions, "SHOWAIGROUPS", "???");   // 0xaf0708
// 0x415db0 (static initialiser 224)
static NumberCommandLineHandler s_fixedDeltaSeconds(&s_commandLineOptions, "FIXEDDELTASECONDS", "???");   // 0xaf0778
// 0x416280 (static initialiser 225)
static FlagCommandLineHandler s_logDebug(&s_commandLineOptions, "LOGDEBUG", "???");   // 0xaf07c8
// 0x416300 (static initialiser 226)
static NumberCommandLineHandler s_logDebugUnit(&s_commandLineOptions, "LOGDEBUG",
                                               "Specific unit to log debug,");   // 0xaf0838
// 0x4165f0 (static initialiser 227)
static NumberCommandLineHandler s_logGroupID(&s_commandLineOptions, "LOGGROUP",
                                             "Specific group to log debug.");   // 0xaf0888
// 0x416570 (static initialiser 228)
static FlagCommandLineHandler s_logGroup(&s_commandLineOptions, "LOGGROUP", "???");   // 0xaf08d8
// 0x415ab0 (static initialiser 229)
static FlagCommandLineHandler s_drawGroupF(&s_commandLineOptions, "DRAWGROUPF", "???");   // 0xaf0948
// 0x415b30 (static initialiser 230)
static FlagCommandLineHandler s_drawGroupP(&s_commandLineOptions, "DRAWGROUPP", "???");   // 0xaf09b8
// 0x4172d0 (static initialiser 231)
static FlagCommandLineHandler s_noPathCap(&s_commandLineOptions, "NOPATHCAP", "???");   // 0xaf0a28
// 0x416ad0 (static initialiser 232)
static FlagCommandLineHandler s_logRandom(&s_commandLineOptions, "LOGRANDOM", "???");   // 0xaf0a98
// 0x416a50 (static initialiser 233)
static FlagCommandLineHandler s_logRandom2(&s_commandLineOptions, "LOGRANDOM2", "???");   // 0xaf0b08
// 0x416bc0 (static initialiser 234)
static FlagCommandLineHandler s_logUnitAi(&s_commandLineOptions, "LOGUAI", "???");   // 0xaf0b78
// 0x416470 (static initialiser 235)
static FlagCommandLineHandler s_logExplore(&s_commandLineOptions, "LOGEXPLORE", "???");   // 0xaf0be8
// 0x416dc0 (static initialiser 236)
static FlagCommandLineHandler s_logWaypoint(&s_commandLineOptions, "LOGWAYPOINT", "???");   // 0xaf0c58
// 0x416d40 (static initialiser 237)
static FlagCommandLineHandler s_logWaypoint2(&s_commandLineOptions, "LOGWAYPOINT2", "???");   // 0xaf0cc8
// 0x415470 (static initialiser 238)
static FlagCommandLineHandler s_autoGroupUnits(&s_commandLineOptions, "AUTOGROUPUNITS", "???");   // 0xaf0d38
// 0x416ec0 (static initialiser 239)
static FlagCommandLineHandler s_noAutoFormation(&s_commandLineOptions, "NOAUTOFORMATION", "???");   // 0xaf0da8
// 0x415730 (static initialiser 240)
static FlagCommandLineHandler s_debugMove(&s_commandLineOptions, "LOGMOVE", "???");   // 0xaf0e18
// 0x4166e0 (static initialiser 241)
static FlagCommandLineHandler s_logMoveConstant(&s_commandLineOptions, "LOGMOVECONSTANT", "???");   // 0xaf0e88
// 0x415e20 (static initialiser 242)
static FlagCommandLineHandler s_fixedUpdate(&s_commandLineOptions, "FIXEDUPDATE", "???");   // 0xaf0ef8
// 0x416010 (static initialiser 243)
static FlagCommandLineHandler s_logAction(&s_commandLineOptions, "LOGACTION", "???");   // 0xaf0f68
// 0x4167e0 (static initialiser 244)
static StringCommandLineHandler s_logNetPath(&s_commandLineOptions, "LOGNET",
                                             "Custom path for logging to network.");   // 0xaf0fd8
// 0x416660 (static initialiser 245)
static FlagCommandLineHandler s_logLocal(&s_commandLineOptions, "LOGLOCAL", "???");   // 0xaf1050
// 0x416860 (static initialiser 246)
static FlagCommandLineHandler s_logNetwork(&s_commandLineOptions, "LOGNET", "???");   // 0xaf10c0
// 0x4163f0 (static initialiser 247)
static FlagCommandLineHandler s_logESNet(&s_commandLineOptions, "LOGESNET", "???");   // 0xaf1130
// 0x415ea0 (static initialiser 248)
static NumberCommandLineHandler s_fixedUpdateInterval(&s_commandLineOptions, "FIXEDUPDATE", "???");   // 0xaf11a0
// 0x4169e0 (static initialiser 249)
static NumberCommandLineHandler s_logPlayer(&s_commandLineOptions, "LOGPLAYER", "Player ID to log");   // 0xaf11f0
// 0x416b50 (static initialiser 250)
static NumberCommandLineHandler s_logStart(&s_commandLineOptions, "LOGSTART", "Time to begin logging");   // 0xaf1240
// 0x4176d0 (static initialiser 251)
static NumberCommandLineHandler s_randomGame(&s_commandLineOptions, "RANDOMGAME",
                                             " Starting random game seed");   // 0xaf1290
// 0x417740 (static initialiser 252)
static NumberCommandLineHandler s_randomMap(&s_commandLineOptions, "RANDOMMAP",
                                            "Starting random map seed.");   // 0xaf12e0
// 0x415c30 (static initialiser 253)
static StringCommandLineHandler s_drawLogFile(&s_commandLineOptions, "DRAWLOG", "Draw logging file");   // 0xaf1330
// 0x415bb0 (static initialiser 254)
static FlagCommandLineHandler s_drawLog(&s_commandLineOptions, "DRAWLOG", "???");   // 0xaf13a8
// 0x417930 (static initialiser 255)
static FlagCommandLineHandler s_safeDrawLog(&s_commandLineOptions, "SAFEDRAWLOG", "???");   // 0xaf1418
// 0x4175d0 (static initialiser 256)
static StringCommandLineHandler s_oosDirectory(&s_commandLineOptions, "OOS",
                                               "Out of sync save directory");   // 0xaf1488
// 0x416200 (static initialiser 257)
static FlagCommandLineHandler s_logCommands(&s_commandLineOptions, "LOGCOMMANDS", "???");   // 0xaf1500
// 0x416180 (static initialiser 258)
static FlagCommandLineHandler s_logComm(&s_commandLineOptions, "LOGCOMM", "???");   // 0xaf1570
// 0x4154f0 (static initialiser 259)
static FlagCommandLineHandler s_commLogResynch(&s_commandLineOptions, "COMMLOG_RESYNCH", "???");   // 0xaf15e0
// 0x4177b0 (static initialiser 260)
static FlagCommandLineHandler s_replayCommands(&s_commandLineOptions, "REPLAYCOMMANDS", "???");   // 0xaf1650
// 0x415570 (static initialiser 261)
static FlagCommandLineHandler s_commLogRouting(&s_commandLineOptions, "COMMLOG_ROUTING", "???");   // 0xaf16c0
// 0x4168e0 (static initialiser 262)
static FlagCommandLineHandler s_logOutput(&s_commandLineOptions, "LOGOUTPUT", "???");   // 0xaf1730
// 0x4157b0 (static initialiser 263)
static FlagCommandLineHandler s_developer(&s_commandLineOptions, "DEVELOPER", "???");   // 0xaf17a0
// 0x417db0 (static initialiser 264)
static NumberCommandLineHandler s_speed1(&s_commandLineOptions, "SPEED1", "???");   // 0xaf1810
// 0x417e20 (static initialiser 265)
static NumberCommandLineHandler s_speed2(&s_commandLineOptions, "SPEED2", "???");   // 0xaf1860
// 0x416370 (static initialiser 266)
static StringCommandLineHandler s_logDir(&s_commandLineOptions, "LOGDIR", "???");   // 0xaf18b0
// 0x416760 (static initialiser 267)
static StringCommandLineHandler s_logName(&s_commandLineOptions, "LOGNAME:", "???");   // 0xaf1928
// 0x4173d0 (static initialiser 268)
static FlagCommandLineHandler s_noSound(&s_commandLineOptions, "NOSOUND", "Disable Sound");   // 0xaf19a0
// 0x417250 (static initialiser 269)
static FlagCommandLineHandler s_noMusic(&s_commandLineOptions, "NOMUSIC", "No Music");   // 0xaf1a10
// 0x415f90 (static initialiser 270)
static FlagCommandLineHandler s_lobby(&s_commandLineOptions, "LOBBY", "???");   // 0xaf1a80

// Set while the window procedure paints (0xaf1af0), while handle_size changes
// the window's style (0xaf1af1); and the empty text of slot 17 (0xaf1af2).
static bool s_painting;
static bool s_resizing;
static char s_noText;
// The program's own window that took the activation from the main window
// (0xaef024).
HWND g_ownActivatedWindow;

// The directory and the name of the debugging log, which the options LOGDIR
// and LOGNAME replace (0xab1ba0, "logs\", and 0xdda178).
extern char g_debuggingLogDirectory[260];
extern char DAT_00dda178[260];
// The debugging log, for those that write to it (0xdda27c).
extern TDebuggingLog *g_debuggingLog;

// 0x53c680 (deleting)
// The compiler's destructor (implicit), expanded in the deleting one; the
// file's options need it.
KEPT_OUT_OF_LINE_CALLED(NumberCommandLineHandler::~NumberCommandLineHandler);

// 0x53d840
BaseGame::BaseGame(RGE_Prog_Info *info)
{
    g_baseGame = this;
    g_log->log(__FILEW__, __LINE__, "Main", true, "  BaseGame constructor 1 "); // :841
    // The two calls of Windows Vista and later that the game needs, made once
    // with nothing so that the program does not start on an older Windows.
    g_log->log(__FILEW__, __LINE__, "Main", true, "  BaseGame constructor Before OpenFileById() "); // :848
    GetFileInformationByHandleEx(NULL, (FILE_INFO_BY_HANDLE_CLASS)999, NULL, 0);
    OpenFileById(NULL, NULL, 0, 0, NULL, 0);
    g_log->log(__FILEW__, __LINE__, "Main", true, "  BaseGame constructor After OpenFileById() "); // :854
    memset(countdowns, 0, sizeof(countdowns));
    memset(unk_0x710, 0, sizeof(unk_0x710));
    g_log->log(__FILEW__, __LINE__, "Main", true, "  BaseGame constructor 3"); // :867
    setDeveloperMode(false);
    g_log->log(__FILEW__, __LINE__, "Main", true, "  BaseGame constructor 4"); // :871
    setPathSearchLevel(2);
    prog_info = info;
    prog_window = NULL;
    prog_ready = 0;
    prog_active = 1;
    unk_0x2c = 0;
    screen_saver_active = FALSE;
    timer = 0;
    draw_system = NULL;
    draw_area = NULL;
    frame_draw_mode = 2;
    shapes = NULL;
    unk_0x74 = 0;
    unk_0x78 = 0;
    unk_0x7c = 0;
    unk_0x80 = 0;
    unk_0x84 = "";
    unk_0x90 = 0;
    unk_0x94 = 0;
    debug_log = NULL;
    unk_0xac = NULL;
    unk_0xb0 = 0;
    unk_0x9c = 0;
    unk_0xa0 = 0;
    unk_0xa4 = 1;
    prog_mutex = NULL;
    prog_mode = new ProgramMode(0);
    game_mode = 0;
    brush_size = 1;
    sub_game_mode = 0;
    placed_master_id = -1;
    placed_facing = 0;
    placed_ignore_selected = 0; painted_terrain = 0xff;
    painted_height = -1;
    window_title[0] = '\0';
    for (int i = 0; i < 9; i++)
        frame_counts[i] = 0;
    unk_0x5c4 = 0;
    for (int i = 0; i < 30; i++) {
        timings[i].total = 0;
        timings[i].last_second = 0;
        timings[i].second_start = 0;
        timings[i].last = 0;
        timings[i].largest = 0;
        timings[i].last_second_largest = 0;
        timings[i].is_summed = 0;
        timings[i].is_derived = 0;
    }
    spans.resize(5);
    timed_age = 0;
    frame_rate_shown = 0;
    unk_0x5c0 = 0;
    unk_0x30 = 0;
    g_debuggingLog = NULL;
    g_instance = prog_info->instance;
    g_mainWindow = NULL;
    g_chat = NULL;
    g_commHandler = NULL;
    memset(player_resigned, 0, sizeof(player_resigned));
    memset(player_dropped, 0, sizeof(player_dropped));
    map_save_area = NULL;
    g_log->log(__FILEW__, __LINE__, "Main", true, "  BaseGame constructor 6"); // :966
    RegisterDirectDrawCompatibility();
    g_log->log(__FILEW__, __LINE__, "Main", true, "  BaseGame constructor 7"); // :968
    setup_debugging_log();
    g_log->log(__FILEW__, __LINE__, "Main", true, "  BaseGame constructor 8"); // :972
    g_debuggingLog = debug_log;
    unk_0x5dc = 0;
    unit_group_numbers_shown = 0;
    min_width = 960;
    min_height = 600;
    editor_placement_mode = 0;
    g_log->log(__FILEW__, __LINE__, "Main", true, "  BaseGame constructor done"); // :982
}

// 0x53de60
// FlagCommandLineHandler's constructor (engine/core/commandline.h), the copy
// the compiler kept out of line; the static initialisers of the files with
// several flags call it.
KEPT_OUT_OF_LINE_CALLED(FlagCommandLineHandler::FlagCommandLineHandler);

// 0x53dfa0
ObjectIdLists::ObjectIdLists()
{
    clear();
}

// 0x53e030
// String's formatting constructor of two arguments (inline in
// engine/strings/strings.h), the copy the compiler kept out of line; SyncLogger's
// log instances call it (from 0x53d1a0), terrainrenderer's OutOfLineText too.
KEPT_OUT_OF_LINE_CALLED(String::String);

// 0x53e090
// The same of one argument (called from 0x53cfe0 and 0x53d540).
KEPT_OUT_OF_LINE_CALLED(String::String);

// 0x53e0f0
// The copies the compiler kept out of line of StringCommandLineHandler's
// constructor and of ValueCommandLineHandler's (0x53e270), which it calls
// (engine/core/commandline.h); the static initialisers of the files with
// such handlers call them.
KEPT_OUT_OF_LINE_CALLED(StringCommandLineHandler::StringCommandLineHandler);

// 0x53e270
KEPT_OUT_OF_LINE_CALLED(ValueCommandLineHandler::ValueCommandLineHandler);

// 0x53e490, 0x53ea90 (deleting)
// Gives back what the setup took (the screen saver, the low-power mode, the
// mutex), closes the window and the help, and deletes the parts.
BaseGame::~BaseGame()
{
    unk_0x1c.reset();
    if (g_fpsLog != NULL) {
        fclose(g_fpsLog);
        g_fpsLog = NULL;
    }
    if (g_playerProfileManager->m_profiles.pointer != NULL)
        static_cast<void>(static_cast<bool>(g_playerProfileManager->m_profiles.pointer->save()));
    prog_mode.pointer->exit();
    prog_mode = NULL;
    if (map_save_area != NULL) {
        delete map_save_area;
        map_save_area = NULL;
    }
    if (g_mousePointer != NULL) {
        FatalOnFailure(MousePointer::shutdown());
    }
    comm_handler.reset();
    if (g_chat != NULL) {
        delete g_chat;
        g_chat = NULL;
    }
    if (draw_system != NULL) {
        delete draw_system;
        draw_system = NULL;
        draw_area = NULL;
    }
    if (screen_saver_active)
        SystemParametersInfoW(SPI_SETSCREENSAVEACTIVE, TRUE, NULL, SPIF_SENDCHANGE);
    if (low_power_active)
        SystemParametersInfoW(SPI_SETLOWPOWERACTIVE, TRUE, NULL, SPIF_SENDCHANGE);
    if (prog_mutex != NULL) {
        CloseHandle(prog_mutex);
        prog_mutex = NULL;
    }
    if (prog_window != NULL)
        DestroyWindow(prog_window);
    char helpFile[256];
    get_string(1003, helpFile, sizeof(helpFile));
    if (helpFile[0] != '\0') {
        HWND help = FindWindowA("MS_WINHELP", helpFile);
        if (help != NULL)
            SendMessageW(help, WM_CLOSE, 0, 0);
    }
    if (debug_log != NULL) {
        delete debug_log;
        debug_log = NULL;
    }
    if (unk_0xac != NULL) {
        delete unk_0xac;
        unk_0xac = NULL;
    }
    if (shapes != NULL) {
        for (int i = 0; i < shape_num; i++) {
            if (shapes[i] != NULL)
                delete shapes[i];
        }
        free(shapes);
    }
    shutdown_steam();
    g_baseGame = NULL;
}

// 0x53e920
ObjectIdLists::~ObjectIdLists()
{
    clear();
}

// 0x53e980, 0x53eac0 (deleting)
// ProgramMode's destructor (inline in basegame.h), the copy kept out of line;
// its deleting destructor expands it.
KEPT_OUT_OF_LINE_CALLED(ProgramMode::~ProgramMode);

// 0x53eb30
void BaseGame::AddHookKeyAndCommands(IHookKeyAndCommands *hook)
{
    m_messageHandlers.push_back(hook);
}

// 0x53eb60
// The parts of the setup that need the mods' files.
Result BaseGame::GameSetupPostModManagerInit()
{
    g_log->log(__FILEW__, __LINE__, "Main", true, "  BaseGame::GameSetupPostModManagerInit() enter"); // :1156
    g_log->log(__FILEW__, __LINE__, "Main", true, "    palettes"); // :1157
    setup_base_palette();
    g_log->log(__FILEW__, __LINE__, "Main", true, "    shapes"); // :1159
    setup_shapes();
    g_log->log(__FILEW__, __LINE__, "Main", true, "    map save area"); // :1161
    setup_map_save_area();
    g_log->log(__FILEW__, __LINE__, "Main", true, "    sound system"); // :1163
    setup_sound_system();
    g_log->log(__FILEW__, __LINE__, "Main", true, "  BaseGame::GameSetupPostModManagerInit() succeeded"); // :1165
    return Result("", 0);
}

// 0x53ecd0
// 0.992 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md, Result's successes).
// The setup before the mods are known: the program mode, the random numbers,
// the options, the window, the draw system, the mouse and its cursors, the
// blank screen, the chat and the comm handler; then the window is shown.
// The comm handler's result is tested by
// Result's operator! (the executable's setne, inspected set), where the
// other checks test the failure alone.
Result BaseGame::GameSetupPreModManagerInit()
{
    g_log->log(__FILEW__, __LINE__, "Main", true, "  PreModManagerInit 1"); // :987
    setProgramMode(0);
    debug_srand(__FILE__, __LINE__, TimeSystem::GetMilliseconds()); // :999
    setup_cmd_options();
    set_interface_messages();
    {
        Result checked = check_multi_copies();
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    g_log->log(__FILEW__, __LINE__, "Main", true, "  PreModManagerInit 2"); // :1024
    SystemParametersInfoW(SPI_GETSCREENSAVEACTIVE, 0, &screen_saver_active, 0);
    if (screen_saver_active)
        SystemParametersInfoW(SPI_SETSCREENSAVEACTIVE, FALSE, NULL, SPIF_SENDCHANGE);
    SystemParametersInfoW(SPI_GETLOWPOWERACTIVE, 0, &low_power_active, 0);
    if (low_power_active)
        SystemParametersInfoW(SPI_SETLOWPOWERACTIVE, FALSE, NULL, SPIF_SENDCHANGE);
    g_log->log(__FILEW__, __LINE__, "Main", true, "  PreModManagerInit 2"); // :1040

    Result result;
    result = setup_window_class();
    if (result.failure) {
        g_log->log(__FILEW__, __LINE__, "Main", true, "...FAILED: %s ", result.description().c_str()); // :1048
        return result;
    }
    g_log->log(__FILEW__, __LINE__, "Main", true, "  About to create main window..."); // :1051
    result = setup_main_window();
    if (result.failure) {
        g_log->log(__FILEW__, __LINE__, "Main", true, "...FAILED: %s ", result.description().c_str()); // :1056
        return result;
    }
    g_log->log(__FILEW__, __LINE__, "Main", true, "  ...success! About to setup graphics..."); // :1059
    result = setup_graphics_system();
    if (result.failure) {
        g_log->log(__FILEW__, __LINE__, "Main", true, "...FAILED: %s ", result.description().c_str()); // :1064
        return result;
    }
    g_log->log(__FILEW__, __LINE__, "Main", true, "  ...success! About to setup mouse..."); // :1067
    MousePointer::create(draw_system);
    g_log->log(__FILEW__, __LINE__, "Main", true, "  ...success! About to setup cursors..."); // :1070
    result = StandardCursors::Load(draw_system, palette);
    if (result.failure) {
        g_log->log(__FILEW__, __LINE__, "Main", true, "...FAILED: %s ", result.description().c_str()); // :1078
        return result;
    }
    g_mousePointer->setCursor(StandardCursors::Get()->GetCursor(0));
    g_log->log(__FILEW__, __LINE__, "Main", true, "  ...success! About to setup blank screen..."); // :1085
    setup_blank_screen();
    g_log->log(__FILEW__, __LINE__, "Main", true, "  ...success! About to setup chat..."); // :1088
    setup_chat();
    g_log->log(__FILEW__, __LINE__, "Main", true, "  ...success! About to setup communications handler..."); // :1091
    result = setup_comm();
    if (!result) {
        g_log->log(__FILEW__, __LINE__, "Main", true, "...FAILED: %s ", result.description().c_str()); // :1095
        return result;
    }
    setup_timings();
    handle_size(prog_window, 0, 0, 0);
    prog_ready = 1;
    ShowWindow(prog_window, prog_info->show);
    SetFocus(prog_window);
    timer = SetTimer(prog_window, 1, 50, NULL);
    if (g_logFps) {
        g_fpsLog = openLogFile("logs\\fps.txt", "w");
        if (g_fpsLog == NULL)
            g_logFps = 0;
    }
    return Result("", 0);
}

// 0x53f450
BaseGameSpan *BaseGame::getSpan(unsigned int index)
{
    if (index >= spans.size())
        return NULL;
    return &spans[index];
}

// 0x53f490
int BaseGame::ageSpan(int age)
{
    switch (age) {
    case 0:
    case 2:
        return 1;
    default:
        return 5;
    case 3:
        return 2;
    case 4:
        return 3;
    case 5:
    case 6:
        return 4;
    }
}

// 0x53f4f0
// 0.932: the executable calls the world's std::operator!= with nullptr out
// of line (0x53c6f0, an instance of the template) where this build expands
// it; the rest is the same.
void BaseGame::getChecksums(int *first, int *second, int *third)
{
    int playerFirst = 0;
    *first = 0;
    *second = 0;
    *third = 0;
    int playerSecond = 0;
    int playerThird = 0;
    if (world != nullptr) {
        for (int i = 0; i < world->m_players.end() - world->m_players.begin(); i++) {
            world->m_players[i]->getChecksums(&playerFirst, &playerSecond, &playerThird);
            *first += playerFirst;
            *second += playerSecond;
            *third += playerThird;
        }
    }
}

// 0x53f5e0
// Takes the hook out of the list (it is in it: the end is not checked).
void BaseGame::OnHookKeyAndCommandsDestroyed(IHookKeyAndCommands *hook)
{
    m_messageHandlers.erase(std::find(m_messageHandlers.begin(), m_messageHandlers.end(), hook));
}

// 0x53f630
// Whether one of the hooks takes a command typed in the chat.
bool BaseGame::askHooksAboutCommand(const String &command)
{
    for (unsigned int i = 0; i < m_messageHandlers.size(); i++) {
        if (m_messageHandlers[i]->HookCommand(command))
            return true;
    }
    return false;
}

// 0x53f690
void BaseGame::timeAgeChange(int from, int to, unsigned int time)
{
    endSpan(ageSpan(from), time);
    int span = ageSpan(to);
    startSpan(span, time);
    if (span != 5)
        timed_age = to;
}

// 0x53f6e0
// The end of a span that has begun, and its length.
void BaseGame::endSpan(unsigned int index, unsigned int end)
{
    if (index < spans.size() && spans[index].start > 0) {
        spans[index].end = end;
        spans[index].length = end - spans[index].start;
    }
}

// 0x53f730
// The start of a span.
void BaseGame::startSpan(unsigned int index, unsigned int start)
{
    if (index < spans.size())
        spans[index].start = start;
    clipSpansToFirst(index);
}

// A file read whose result is returned as it is (the executable keeps a
// flag on the inlined copy's returned Result: lever p).
static __forceinline Result readFile(TFile *file, void *data, unsigned int size)
{
    return file->Read(data, size);
}

// 0x53f780
// Tells the DirectDraw compatibility layer of Windows about the executable:
// its name, the time stamp of its PE header and flags, under
// HKLM\SOFTWARE\Microsoft\DirectDraw\Compatibility\AgeOfKingsHD, and reports
// what the registry said.
// 0.838 (the two reads through readFile, lever p):
// the calls, arguments and tests are the executable's in order; the frame
// differs (the executable keeps the file's pointer and the time stamp right
// under the cookie) and it passes the registry calls' NULL from a register
// known to be zero. A one-element array for the file changed nothing (two
// attempts).
void RegisterDirectDrawCompatibility()
{
    RegistryKey *key = new RegistryKey("SOFTWARE\\Microsoft\\DirectDraw\\Compatibility\\AgeOfKingsHD");
    String path(g_fileSystem->m_executablePath);
    int flags = 0x800;
    int timeStamp = 0;
    unsigned int headerOffset = 0;
    ref_ptr<TFile> file;
    static_cast<void>(static_cast<bool>(g_fileSystem->OpenFile(&file, path.cString())));
    if (file.pointer != NULL) {
        if (file.pointer->Seek(0x3c)) {
            if (readFile(file.pointer, &headerOffset, 4)) {
                if (file.pointer->Seek(headerOffset + 8)) {
                    if (readFile(file.pointer, &timeStamp, 4)) {
                        String name = GetFileName(g_fileSystem->m_executablePath);
                        const char *previousName = key->getStringValue(false, "Name");
                        bool nameSet = key->setStringValue(false, "Name", name.cString(), name.Length() + 1);
                        bool idSet = key->setBinaryValue(false, "ID", &timeStamp, 4);
                        bool flagsSet = key->setBinaryValue(false, "Flags", &flags, 4);
                        String message("b = '%s', e='%s', s1=%d, s2=%d, s3=%d", name, previousName, (int)nameSet,
                                       (int)idSet, (int)flagsSet);
                        g_errorHandler->Report(0, message.cString(), __FILE__, __LINE__); // :356
                    }
                }
            }
        }
    }
    delete key;
}

// 0x53fb90
// When span 0 starts, spans 1 to 3 that began or ended before it are moved to
// its start.
void BaseGame::clipSpansToFirst(int index)
{
    if (index == 0 && spans[0].start > 0) {
        for (unsigned int i = 1; i < 4; i++) {
            if (spans[i].start != 0 && spans[i].start < spans[0].start)
                startSpan(i, spans[0].start);
            if (spans[i].end != 0 && spans[i].end < spans[0].start)
                endSpan(i, spans[0].start);
        }
    }
}

// 0x53fc60
// Slots 50 and 51 (inline in basegame.h): one copy, folded by the linker.
KEPT_OUT_OF_LINE(BaseGame::action_user_command);

// 0x53fc70
void ObjectIdLists::addFirst(int id)
{
    if (id <= 0)
        return;
    int count = (int)m_first.size();
    for (int i = 0; i < count; i++) {
        if (m_first[i] == id)
            return;
    }
    m_first.push_back(id);
}

// 0x53fcd0
void ObjectIdLists::addSecond(int id)
{
    if (id <= 0)
        return;
    int count = (int)m_second.size();
    for (int i = 0; i < count; i++) {
        if (m_second[i] == id)
            return;
    }
    m_second.push_back(id);
}

// 0x53fd30
void BaseGame::addTiming(int index, unsigned int time)
{
    timings[index].total += time;
    timings[index].last = time;
    if (time > timings[index].largest)
        timings[index].largest = time;
}

// The title's ten numbers, each argument made where it is passed (the
// last first).
static inline unsigned int formatTitle(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                                       FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5,
                                       FormatArgument a6, FormatArgument a7, FormatArgument a8, FormatArgument a9)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6, &a7, &a8, &a9};
    return FormatToBuffer(buffer, 0x1000, format, 10, arguments);
}

// 0x53fd60
// The title (+0xd6, with 0x1000 for its size) made of the frames of the
// last second and each timing's time per frame: the frames, the drawing,
// the view, the map, the screen, the update, the sound, the rest, the other
// and the total.
void BaseGame::updateTimingsTitle()
{
    unsigned int frames = frame_counts[0];
    if (frames == 0)
        frames = 1;
    formatTitle(window_title,
                "fps=%lu, rend=%lu, view=%lu, map=%lu, scr=%lu, upd=%lu, snd=%lu, misc=%lu, oth=%lu, tot=%lu",
                (unsigned long)frame_counts[6], (unsigned long)((unsigned int)timings[2].last_second / frames),
                (unsigned long)((unsigned int)timings[6].last_second / frames),
                (unsigned long)((unsigned int)timings[7].last_second / frames),
                (unsigned long)((unsigned int)timings[3].last_second / frames),
                (unsigned long)((unsigned int)timings[1].last_second / frames),
                (unsigned long)((unsigned int)timings[10].last_second / frames),
                (unsigned long)((unsigned int)timings[13].last_second / frames),
                (unsigned long)((unsigned int)timings[4].last_second / frames),
                (unsigned long)((unsigned int)timings[0].last_second / frames));
}

// 0x53fee0
// 0.929 with the players' count taken once for the
// objects' sums (lever eg on an index loop; the loop only reads).
// Once a second (the game's update): each timing not held (+0x10) passes
// its time and its largest of the second to +0x4 and +0x1c and starts again,
// the ones counted (+0xc) adding up; timing 0 gets the second's length (its
// time since the last, else that sum), timing 4 what the counted ones leave
// of it, timing 9 what timings 6 and 7 leave of timing 2. Then the frames
// (count 0), the second count and the third per second (counts 6 to 8,
// 1000 frames for none), the title (slot 60), and with LOGFPS in a game
// (the program mode's mode 1) a line of the frames' log; the counts of the
// second kept (3 to 5) and begun again.
// 0.902: the calls, tests and stores match in order; the executable reads
// timing 0's time and count 1 from memory at each use (its divisions by
// count 1 divide by the member), where this keeps them in registers.
void BaseGame::updateTimingsPerSecond()
{
    unsigned int counted = 0;
    BaseGameTiming *timing = timings;
    for (int i = 30; i != 0; i--, timing++) {
        if (timing->is_derived == 0) {
            timing->last_second = timing->total;
            timing->last_second_largest = timing->largest;
            timing->total = 0;
            timing->largest = 0;
            timing->second_start = TimeSystem::GetMilliseconds();
            if (timing->is_summed != 0)
                counted += timing->last_second;
        }
    }
    timings[0].last_second =
        (unsigned int)timings[0].second_start > 0 ? TimeSystem::GetMilliseconds() - timings[0].second_start : counted;
    timings[0].second_start = TimeSystem::GetMilliseconds();
    timings[4].last_second = counted < (unsigned int)timings[0].last_second ? timings[0].last_second - counted : 0;
    timings[9].last_second = (unsigned int)timings[2].last_second > (unsigned int)(timings[6].last_second + timings[7].last_second)
                             ? timings[2].last_second - timings[6].last_second - timings[7].last_second
                             : 0;
    unsigned int each;
    frame_counts[6] = timings[0].last_second != 0 && frame_counts[0] != 0 &&
                           (each = (unsigned int)timings[0].last_second / frame_counts[0]) != 0
                       ? 1000 / each
                       : 1000;
    frame_counts[8] = timings[0].last_second != 0 && frame_counts[2] != 0 &&
                           (each = (unsigned int)timings[0].last_second / frame_counts[2]) != 0
                       ? 1000 / each
                       : 0;
    frame_counts[7] = timings[0].last_second != 0 && frame_counts[1] != 0 &&
                           (each = (unsigned int)timings[0].last_second / frame_counts[1]) != 0
                       ? 1000 / each
                       : 0;
    updateTimingsTitle();
    if (g_logFps != 0 && prog_mode.pointer->m_mode == 1) {
        BaseWorld *game = world.get();
        int objects = 0;
        int sleeping = 0;
        for (int i = 1, iCount = (int)game->m_players.size(); i < iCount; i++) {
            objects += game->m_players[i]->m_objects->m_count;
            sleeping += game->m_players[i]->m_sleepingObjects->m_count;
        }
        unsigned int other, misc, sound, update, screen, mapTime, viewTime;
        if (frame_counts[1] == 0) {
            other = misc = sound = update = screen = mapTime = viewTime = 0;
        } else {
            other = (unsigned int)timings[4].last_second / (unsigned int)frame_counts[1];
            misc = (unsigned int)timings[13].last_second / (unsigned int)frame_counts[1];
            sound = (unsigned int)(timings[12].last_second + timings[10].last_second) / (unsigned int)frame_counts[1];
            update = (unsigned int)timings[1].last_second / (unsigned int)frame_counts[1];
            screen = (unsigned int)timings[3].last_second / (unsigned int)frame_counts[1];
            mapTime = (unsigned int)timings[7].last_second / (unsigned int)frame_counts[1];
            viewTime = (unsigned int)timings[6].last_second / (unsigned int)frame_counts[1];
        }
        WorldPlayer *gaia = game->m_players[0].get();
        fprintf(g_fpsLog,
                "%lu, %ld, %ld, %ld, %ld, %d, %d, %d, %d, %lu, %lu, %lu, %lu, %lu, %lu, %lu, %lu, %lu, %lu, %lu, "
                "%lu, %lu, %lu, %lu, %lu, %lu, %lu, %d, %d, %d \n",
                world->m_worldTime, DAT_00aeeff0, DAT_00aeeff4, DAT_00aeeff8, DAT_00aeeffc,
                gaia->m_objects->m_count, gaia->m_sleepingObjects->m_count, objects, sleeping, frame_counts[1],
                frame_counts[2], frame_counts[7], frame_counts[8], viewTime, timings[6].last_second_largest, mapTime,
                timings[7].last_second_largest, screen, timings[3].last_second_largest, update, timings[1].last_second_largest, sound,
                timings[12].last_second_largest + timings[10].last_second_largest, misc, timings[13].last_second_largest, other,
                timings[4].last_second_largest, 0, -1, -1);
        fflush(g_fpsLog);
    }
    frame_counts[3] = frame_counts[0];
    frame_counts[4] = frame_counts[1];
    frame_counts[5] = frame_counts[2];
    frame_counts[0] = 0;
    frame_counts[1] = 0;
    frame_counts[2] = 0;
}

// 0x540270
// Exact (the success written `Result("", 0)`: `Result()` would call the
// default constructor out of line where the executable expands the success).
Result BaseGame::check_multi_copies()
{
    prog_mutex = CreateMutexA(NULL, TRUE, prog_info->name);
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND other = FindWindowA(prog_info->name, prog_info->title);
        if (other != NULL) {
            if (s_lobby.m_set) {
                SendMessageW(other, WM_CLOSE, 0, 0);
                if (prog_mutex != NULL)
                    ReleaseMutex(prog_mutex);
                return Result("", 0);
            }
            if (IsIconic(other))
                ShowWindow(other, SW_SHOWNORMAL);
            SetForegroundWindow(other);
            BringWindowToTop(GetLastActivePopup(other));
        }
        if (prog_mutex != NULL) {
            ReleaseMutex(prog_mutex);
            CloseHandle(prog_mutex);
            prog_mutex = NULL;
        }
        return Result(0, "", 0, "Can't run multiple copies of the game");
    }
    if (prog_mutex != NULL)
        ReleaseMutex(prog_mutex);
    return Result("", 0);
}

// 0x540460
void ObjectIdLists::clear()
{
    m_first.clear();
    m_second.clear();
    m_count = 0;
}

// 0x5404e0
// The program's window is told to close.
void BaseGame::closeProgramWindow()
{
    SendMessageW(prog_window, WM_CLOSE, 0, 0);
}

// 0x5404f0
// 0.924 (+time and +value as temporaries: 0.784 otherwise): the calls,
// arguments and the draw match in order. The executable keeps time and
// value as named locals passed by address (time stored on both paths of
// the test, the draw kept in a register for the return); written so, this
// build adds a frame slot and keeps the file in a register (0.784). A
// scoped line local for the caller's line and a separate result tried
// (0.757, no change).
int debug_rand(const char *file, int line)
{
    int value;
    if (!g_syncLogger->unk_0x48) {
        const char *caller = NULL;
        g_syncLogger->FUN_0076bbb0(caller, &value);
        String message("Usage of rand() has been disabled because not considered sync safe. Permission denied "
                       "triggered by %s(%d)",
                       caller, value);
        if (g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0, message.cString()); // :3778
    }
    value = rand();
    int time = g_game != NULL && g_game->world.get() != NULL ? g_game->world.get()->m_worldTime : 0;
    if (time > 0) {
        if (g_syncLogger->FUN_0076bc60(2))
            g_syncLogger->FUN_0053d1a0(file, line, 2, "time=%d, rand=%d", +time, value);
    }
    else if (g_syncLogger->FUN_0076bc60(14))
        g_syncLogger->FUN_0053cfe0(file, line, 14, "rand=%d", +value);
    return value;
}

// 0x540680
void debug_srand(const char *file, int line, unsigned int seed)
{
    int time;
    if (!g_syncLogger->unk_0x48) {
        const char *caller = NULL;
        g_syncLogger->FUN_0076bbb0(caller, &time);
        String message("Usage of srand() has been disabled because not considered sync safe. Permission denied "
                       "triggered by %s(%d)",
                       caller, time);
        if (g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0, message.cString()); // :3809
    }
    time = g_game != NULL && g_game->world.get() != NULL ? g_game->world.get()->m_worldTime : 0;
    if (time > 0) {
        if (g_syncLogger->FUN_0076bc60(2))
            g_syncLogger->FUN_0053d370(file, line, 2, "time=%d, SEED=%d", time, seed);
    }
    else if (g_syncLogger->FUN_0076bc60(14))
        g_syncLogger->FUN_0053d540(file, line, 14, "SEED=%d", seed);
    srand(seed);
}

// 0x540420
int BaseGame::canPaint()
{
    if (!prog_ready) {
        fillWindowBlack();
        ValidateRect(prog_window, NULL);
        return 0;
    }
    if (IsIconic(prog_window)) {
        ValidateRect(prog_window, NULL);
        return 0;
    }
    return 1;
}

// 0x540480
void BaseGame::fillWindowBlack()
{
    if (prog_window != NULL) {
        HDC dc = GetDC(prog_window);
        RECT client;
        GetClientRect(prog_window, &client);
        FillRect(dc, &client, (HBRUSH)GetStockObject(BLACK_BRUSH));
        ReleaseDC(prog_window, dc);
    }
}

// 0x540810
void BaseGame::deletePanel(Panel **panel)
{
    if (*panel != NULL) {
        delete *panel;
        *panel = NULL;
    }
}

// The pair of characters of each letter of 0x540830, for 'A' to '_' (0xaad464).
// 'A' and 'Q' are given the same; the first character is the high byte.
static const int s_cheatLetters[31] = {
    0x6878, 0x2a5f, 0x3343, 0x3f3e, 0x416d, 0x4a6d, 0x315a, 0x4029, 0x234c, 0x7d7b, 0x6357, 0x2b21, 0x2563, 0x6457,
    0x255e, 0x773e, 0x6878, 0x2525, 0x3124, 0x205e, 0x5f6a, 0x2654, 0x3433, 0x2928, 0x3a3a, 0x533f, 0x264b, 0x5279,
    0x3758, 0x3b69, 0x2a26,
};

// 0x540830
// A text with each upper case letter (and [ \ ] ^ _) as its pair of characters,
// so that the cheats' strings don't show them. `size` stops it (between two
// letters, so the output can take one more and its 0).
void encodeCheatText(const char *text, char *encoded, int size)
{
    int length = 0;
    char c = *text;
    const char *next = text + 1;
    if (c == 0) {
        *encoded = 0;
        return;
    }
    do {
        if (length >= size)
            break;
        int count;
        if ((unsigned char)(c - 'A') <= 0x1e) {
            int pair = s_cheatLetters[c - 'A'];
            *encoded++ = (char)(pair >> 8);
            c = (char)pair;
            count = 2;
        } else {
            count = 1;
        }
        *encoded++ = c;
        length += count;
        c = *next++;
    } while (c != 0);
    *encoded = 0;
}

// 0x5408a0
int BaseGame::isDeveloperMode()
{
    return m_developerMode;
}

// 0x5408c0
ref_ptr<GameOptions> BaseGame::getGameOptions()
{
    ref_ptr<GameOptions> options = comm_handler->getGameOptions();
    return options;
}

// 0x5408b0
char *BaseGame::vfunc_17()
{
    s_noText = '\0';
    return &s_noText;
}

// 0x540960
void BaseGame::getCursorInWindow(POINT *point)
{
    GetCursorPos(point);
    ScreenToClient(prog_window, point);
    if (point->x > 60000)
        point->x -= 0x10000;
    if (point->y > 60000)
        point->y -= 0x10000;
    draw_system->ToScreenPoint(point);
}

// 0x5409b0
void BaseGame::getCursorInScreen(POINT *point)
{
    GetCursorPos(point);
    if (point->x > 60000)
        point->x -= 0x10000;
    if (point->y > 60000)
        point->y -= 0x10000;
}

// 0x5409f0
// The checksums of the world player a comm player (by its number) plays;
// zeros when it plays none.
// 0.883: the executable zeroes 16 bytes of locals (a word before the three
// numbers, which nothing reads) and copies the numbers out as 8 and 4 bytes.
// Order 0.779 with `third` declared before `second` (the
// executable's slots; all three are zeroed before the call either way).
SyncChecksums BaseGame::getCommPlayerChecksums(CommPlayerIndexIncludingGaia player)
{
    int first = 0;
    int third = 0;
    int second = 0;
    WorldPlayer *worldPlayer = g_commPlayers.m_players.m_items[player.m_value - 1].getWorldPlayer();
    if (worldPlayer != NULL)
        worldPlayer->getChecksums(&first, &second, &third);
    SyncChecksums checksums;
    checksums.m_playerChecksum = first;
    checksums.m_positionChecksum = second;
    checksums.m_actionChecksum = third;
    return checksums;
}

// 0x540a70
const String &BaseGame::getLeftMessage()
{
    return left_message;
}

// 0x540a80
int BaseGame::getRandomSeedGame()
{
    if (g_syncLogger->FUN_0076bc60(2))
        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 2, "getRandomSeedGame() returning %d", random_seed_game); // :3955
    return random_seed_game;
}

// 0x540ac0
int BaseGame::getRandomSeedMap()
{
    if (g_syncLogger->FUN_0076bc60(2))
        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 2, "getRandomSeedMap() returning %d", random_seed_map); // :3961
    return random_seed_map;
}

// 0x540b00
int BaseGame::getSavedRandomSeedGame()
{
    if (g_syncLogger->FUN_0076bc60(2))
        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 2, "getSavedRandomSeedGame() returning %d", saved_random_seed_game); // :3973
    return saved_random_seed_game;
}

// 0x540b80
int BaseGame::getSavedRandomSeedMap()
{
    if (g_syncLogger->FUN_0076bc60(2))
        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 2, "getSavedRandomSeedMap() returning %d", saved_random_seed_map); // :3979
    return saved_random_seed_map;
}

// 0x540bc0
// 0.840: the executable keeps the result's address and the player's in two
// saved registers across the test; the calls and the stores match.
// One exit through a named result 0.786; the player as a
// reference local the same 0.840.
WorldPlayerIndexIncludingGaia BaseGame::getWorldPlayerIndex(CommPlayerIndexIncludingGaia index)
{
    if (!g_commPlayers.m_players.m_items[index.m_value - 1].hasWorldPlace())
        return g_nullWorldPlayerIndex;
    return g_commPlayers.m_players.m_items[index.m_value - 1].getWorldPlayerIndex();
}

// 0x540c00
unsigned int BaseGame::getTimingTotal(int index)
{
    return timings[index].total;
}

// 0x540c20
void BaseGame::getCountdown(WorldPlayerIndexIncludingGaia player, int *countdown)
{
    *countdown = countdowns[player.m_value];
}

// 0x540c40
unsigned int BaseGame::getTimingLast(int index)
{
    return timings[index].last;
}

// 0x540c60
unsigned int BaseGame::getTimingLastSecond(int index)
{
    return timings[index].last_second;
}

// 0x540c80
unsigned int BaseGame::getLastSecondUpdateCount()
{
    return frame_counts[4];
}

// 0x540c90
WorldPlayer *BaseGame::getViewedPlayer()
{
    if (g_nullWorldPlayerIndex.m_value == (unsigned int)world->m_localPlayerIndex)
        return NULL;
    return world->m_players[world->m_localPlayerIndex].get();
}

// 0x540cc0
WorldPlayer *BaseGame::getPlayer(int index)
{
    BaseWorld *current = world.get();
    if (current != NULL && index >= 0 && index < (int)current->m_players.size())
        return current->m_players[index].get();
    return NULL;
}

// 0x540d00
TShape *BaseGame::get_shape(int index)
{
    if (shapes == NULL)
        return NULL;
    return shapes[index];
}

// 0x540d20
// Only the strings of type 2 come from the string table; for the others the
// buffer stays empty.
char *BaseGame::getTypedStringWithValue(int type, int id, int id2, char *buffer, int size)
{
    buffer[0] = '\0';
    switch (type) {
    case 2:
        return get_string(id, buffer, size);
    }
    buffer[size - 1] = '\0';
    return buffer;
}

// 0x540d50
const char *BaseGame::getStringText(int id)
{
    if (id == -2)
        return "";
    char key[32];
    sprintf_s(key, "%d", id);
    return getStringTextByKey(key);
}

// 0x540db0
char *BaseGame::get_string(int id, char *buffer, int size)
{
    CopyText(buffer, size, getStringText(id));
    return buffer;
}

// 0x540de0
char *BaseGame::getKeyText(const char *key, char *buffer, int size)
{
    const char *text = getStringTextByKey(key);
    if (text != NULL) {
        CopyText(buffer, size, text);
        return buffer;
    }
    buffer[0] = '\0';
    return buffer;
}

// 0x540e10
char *BaseGame::getTypedString(int type, int id, char *buffer, int size)
{
    return getTypedStringWithValue(type, id, 0, buffer, size);
}

// 0x540e30
// The text of a key of the string tables; "" for none.
const char *BaseGame::getStringTextByKey(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}

// 0x540e60 (the linker's one body with BaseWorld::getAITimeLeft, game/
// baseworld.cpp)
unsigned int BaseGame::getUpdateCount()
{
    return frame_counts[1];
}

// 0x540e70
int BaseGame::handleMouseWheel(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    return prog_ready;
}

// 0x540e80
// The program mode first; then the commands that switch the world's slot
// 14, and the game's own. Exact (the commands' tests written as the
// executable's switch, lever an).
int BaseGame::handleUserCommand(HWND window, WPARAM wParam, LPARAM lParam)
{
    if (prog_mode.pointer->handle_user_command(wParam, lParam))
        return 1;
    switch (wParam) {
    case 0x17a2:
        if (world != nullptr)
            world.get()->vfunc_14(true);
        break;
    case 0x17a3:
        if (world != nullptr)
            world.get()->vfunc_14(false);
        break;
    }
    if (action_user_command(wParam, lParam))
        return 1;
    return 0;
}

// 0x540f10
// The screen on top hears of the activation first.
int BaseGame::handle_activate(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    prog_active = wParam;
    if (wParam) {
        if (g_screenStack->getTop() != NULL)
            g_screenStack->getTop()->handle_reactivate();
        action_activate();
        return 1;
    }
    action_deactivate();
    return 1;
}

// 0x540f70
int BaseGame::handle_close(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    return action_close() != 0;
}

// 0x540f90
int BaseGame::handle_command(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    return action_command(wParam, lParam) != 0;
}

// 0x540fb0
// The window is gone: no more timer, and the main loop ends.
int BaseGame::handle_destroy(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    prog_ready = 0;
    if (timer != 0)
        KillTimer(prog_window, 1);
    prog_window = NULL;
    PostQuitMessage(0);
    return 1;
}

// 0x540ff0
int BaseGame::handle_exit_menu(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    return action_exit_menu() != 0;
}

// 0x541010
int BaseGame::handle_init_menu(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    return action_init_menu() != 0;
}

// 0x541030
// The program mode hears of the key with the modifier keys held. Alt, the
// space bar and F10 pressed with Alt on the full-screen window are not handed
// on, which keeps Windows from opening the window's menu.
int BaseGame::handle_key_down(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (prog_ready) {
        SHORT control = GetKeyState(VK_CONTROL);
        SHORT alt = GetKeyState(VK_MENU);
        SHORT shift = GetKeyState(VK_SHIFT);
        KeyPress key;
        key.key = wParam;
        key.repeat = LOWORD(lParam);
        key.control = control < 0;
        key.alt = alt < 0;
        key.shift = shift < 0;
        if (!prog_mode.pointer->handle_key(&key) && window == prog_window && message == WM_SYSKEYDOWN
            && (wParam == VK_MENU || wParam == VK_SPACE || wParam == VK_F10) && g_registryOptions->getNumberOption(1) != 0
            && !IsIconic(prog_window))
            return 0;
    }
    return 1;
}

// 0x541110
int BaseGame::handle_mouse_move(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    return 1;
}

// 0x541120
int BaseGame::handle_music_done(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    return action_music_done() != 0;
}

// 0x541140
// The program mode paints first; otherwise the window is painted when it can
// be, black unless the screen on top draws, and counted.
int BaseGame::handle_paint(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (prog_mode.pointer->handle_paint(prog_window)) {
        if (prog_active)
            return 1;
        return 0;
    }
    if (!canPaint())
        return 0;
    if (!g_panelSystem->paint())
        fillWindowBlack();
    frame_counts[0]++;
    return 1;
}

// 0x5411a0
// Maximised, the window loses its frame and covers its monitor, or all the
// monitors when shift is held (option 1 of the registry: 0 windowed, 1 full
// screen, 2 across the screens, when they are as high); restored, it gets its
// frame back. Then the draw system and the screen on top take the new size.
int BaseGame::handle_size(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (s_resizing || wParam == SIZE_MINIMIZED)
        return 1;
    if (wParam == SIZE_MAXIMIZED) {
        s_resizing = true;
        SetWindowLongW(prog_window, GWL_STYLE, GetWindowLongW(prog_window, GWL_STYLE) & ~0xcf0000);
        if (g_registryOptions->getNumberOption(1) == 0)
            g_registryOptions->setNumberOption(1, 1);
        if (GetAsyncKeyState(VK_SHIFT) < 0)
            g_registryOptions->setNumberOption(1, 2);
        if (g_registryOptions->getNumberOption(1) == 2) {
            int width = GetSystemMetrics(SM_CXVIRTUALSCREEN);
            int height = GetSystemMetrics(SM_CYVIRTUALSCREEN);
            int left = GetSystemMetrics(SM_XVIRTUALSCREEN);
            int top = GetSystemMetrics(SM_YVIRTUALSCREEN);
            bool sameHeight = true;
            MONITORINFO monitorInfo;
            monitorInfo.cbSize = sizeof(monitorInfo);
            POINT topLeft = {left, top};
            HMONITOR monitor = MonitorFromPoint(topLeft, MONITOR_DEFAULTTONEAREST);
            if (monitor == NULL
                || (GetMonitorInfoW(monitor, &monitorInfo),
                    monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top != height))
                sameHeight = false;
            POINT bottomRight = {left + width - 1, top + height - 1};
            monitor = MonitorFromPoint(bottomRight, MONITOR_DEFAULTTONEAREST);
            if (monitor != NULL
                && (GetMonitorInfoW(monitor, &monitorInfo),
                    monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top == height)
                && sameHeight) {
                SetWindowPos(prog_window, NULL, left, top, width, height - 1, SWP_FRAMECHANGED);
                SetWindowPos(prog_window, NULL, left, top, width, height, SWP_FRAMECHANGED);
            }
            else
                g_registryOptions->setNumberOption(1, 1);
        }
        if (g_registryOptions->getNumberOption(1) == 1) {
            MONITORINFO monitorInfo;
            HMONITOR monitor = MonitorFromWindow(prog_window, MONITOR_DEFAULTTONEAREST);
            monitorInfo.cbSize = sizeof(monitorInfo);
            GetMonitorInfoW(monitor, &monitorInfo);
            SetWindowPos(prog_window, NULL, monitorInfo.rcMonitor.left, monitorInfo.rcMonitor.top,
                         monitorInfo.rcMonitor.right - monitorInfo.rcMonitor.left,
                         monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top, SWP_FRAMECHANGED);
        }
        s_resizing = false;
        if (g_registryOptions->getNumberOption(4) != 0 && prog_active)
            g_mousePointer->clipCursor();
    }
    else if (wParam == SIZE_RESTORED) {
        LONG style = GetWindowLongW(prog_window, GWL_STYLE);
        if (!(style & WS_CAPTION)) {
            s_resizing = true;
            SetWindowLongW(prog_window, GWL_STYLE, style | 0xcf0000);
            SetWindowPos(prog_window, NULL, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_FRAMECHANGED);
            s_resizing = false;
            g_registryOptions->setNumberOption(1, 0);
        }
    }
    if (draw_system != NULL) {
        draw_system->HookResize(window, message, wParam, lParam);
        POINT size;
        ScreenPanel *top = g_screenStack->getTop();
        if (top == NULL || (size.x = top->m_designSize.x, size.y = top->m_designSize.y, size.x == 0 && size.y == 0)) {
            RECT client;
            GetClientRect(prog_window, &client);
            size.x = client.right - client.left;
            size.y = client.bottom - client.top;
        }
        draw_system->setSize(size);
        top = g_screenStack->getTop();
        if (top != NULL)
            top->parent_resized(ui::Rect(draw_system->getClientSize(), draw_system->getSize()));
    }
    action_size();
    return 1;
}

// 0x5414e0
ref_ptr<GameOptions> BaseGame::getGameOptionsIfAny()
{
    if (comm_handler->getState() == 0)
        return ref_ptr<GameOptions>();
    return comm_handler->getGameOptions();
}

// 0x541560
void BaseGame::countViewDraw()
{
    frame_counts[2]++;
}

// 0x541570
void BaseGame::countUpdate()
{
    frame_counts[1]++;
}

// 0x541580
void installBaseGameOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}

// 0x5415a0
// The masters TRIBE_Action_Convert's roll treats apart: a list, longer for the
// data set numbered 1 (the world's content's data set).
char BaseGame::isConversionResistant(short masterId)
{
    int dataSet = world.get()->m_dlcOptions.pointer->m_dataSet.pointer->m_id;
    if (masterId == 0x1c0)
        return 1;
    if (dataSet == 1) {
        if (masterId == 0x32e || masterId == 0x381 || masterId == 0x222 || masterId == 0x1b9 || masterId == 0x2ef ||
            masterId == 0x2f1 || masterId == 0x2f0)
            return 1;
    } else if (masterId == 0x222 || masterId == 0x1b9 || masterId == 0x2ef || masterId == 0x2f0) {
        return 1;
    }
    return 0;
}

// 0x541650
// Slot 15, empty (inline in basegame.h).
KEPT_OUT_OF_LINE(BaseGame::notify);

// 0x541670
char BaseGame::getPathSearchLevel()
{
    return path_search_level;
}

// 0x541680
// Has the window painted now, with repainting set while it is.
void BaseGame::repaint()
{
    repainting = true;
    InvalidateRect(prog_window, NULL, FALSE);
    UpdateWindow(prog_window);
    ValidateRect(prog_window, NULL);
    repainting = false;
}

// 0x5416c0
void BaseGame::resetCountdown(WorldPlayerIndexIncludingGaia player)
{
    countdowns[player.m_value] = -1;
}

// 0x5416e0
void BaseGame::resetCountdowns()
{
    memset(countdowns, 0xff, sizeof(countdowns));
}

// 0x541700
// The counts, the timings' totals and extremes, and the spans start again.
void BaseGame::resetTimings()
{
    for (int i = 0; i < 9; i++)
        frame_counts[i] = 0;
    for (int i = 0; i < 30; i++) {
        timings[i].total = 0;
        timings[i].last_second = 0;
        timings[i].second_start = 0;
        timings[i].last = 0;
        timings[i].largest = 0;
        timings[i].last_second_largest = 0;
    }
    for (unsigned int i = 0; i < spans.size(); i++) {
        spans[i].start = 0;
        spans[i].end = 0;
        spans[i].length = 0;
    }
    timed_age = 0;
}

// 0x541830
// The window procedure of the game's window class: the game handles every
// message.
LRESULT CALLBACK WndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    return g_baseGame->wnd_proc(window, message, wParam, lParam);
}

// 0x541850
void BaseGame::saveRandomSeedGame(int seed)
{
    if (g_syncLogger->FUN_0076bc60(2))
        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 2, "saveRandomSeedGame() called with value %d", seed); // :3937
    saved_random_seed_game = seed;
}

// 0x5418a0
void BaseGame::saveRandomSeedHost(int seed)
{
    if (g_syncLogger->FUN_0076bc60(2))
        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 2, "saveRandomSeedHost() called with value %d", seed); // :3931
    saved_random_seed_host = seed;
}

// 0x5418f0
void BaseGame::saveRandomSeedMap(int seed)
{
    if (g_syncLogger->FUN_0076bc60(2))
        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 2, "saveRandomSeedMap() called with value %d", seed); // :3943
    saved_random_seed_map = seed;
}

// 0x541940
void BaseGame::setDeveloperMode(bool value)
{
    m_developerMode = value;
}

// 0x541970
void BaseGame::setPathSearchLevel(char value)
{
    path_search_level = value;
}

// 0x541980
void BaseGame::setLeftMessage(String message)
{
    left_message = std::move(message);
}

// 0x541a10
void BaseGame::setProgramMode(ProgramMode *mode)
{
    if (mode != prog_mode.pointer) {
        prog_mode.pointer->exit();
        prog_mode = NULL;
        prog_mode = mode;
        mode->enter();
    }
}

// 0x541950
void BaseGame::setViewedPlayer(WorldPlayerIndexIncludingGaia player)
{
    world.get()->m_localPlayerIndex = player.m_value;
}

// 0x541a80
void BaseGame::setRandomSeedGame(int seed)
{
    if (g_syncLogger->FUN_0076bc60(2))
        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 2, "setRandomSeedGame() called with value %d", seed); // :3919
    random_seed_game = seed;
}

// 0x541ad0
void BaseGame::setRandomSeedMap(int seed)
{
    if (g_syncLogger->FUN_0076bc60(2))
        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 2, "setRandomSeedMap() called with value %d", seed); // :3925
    random_seed_map = seed;
}

// 0x541b20
void BaseGame::setCountdown(WorldPlayerIndexIncludingGaia player, int countdown)
{
    if (countdowns[player.m_value] > countdown || countdowns[player.m_value] < 0)
        countdowns[player.m_value] = countdown;
}

// 0x541b50
void BaseGame::set_game_mode(int mode, int subMode)
{
    game_mode = mode;
    sub_game_mode = subMode;
}

// 0x541b70
void BaseGame::setTimingLast(int index, unsigned int time)
{
    timings[index].last = time;
}

// 0x541b90
void BaseGame::setFogOfWar(bool on)
{
    if (world != nullptr)
        world->setFogOfWar(on);
}

// 0x541bc0
void BaseGame::setMapVisible(bool value)
{
    if (world != nullptr)
        world->setMapVisible(value);
}

// 0x541bf0
// The byte at +0xd0 (the constructor sets it and the next at once: 0xff00).
void BaseGame::setPlacedMaster(short masterId, char ignoreSelected, short frame)
{
    placed_master_id = masterId;
    placed_ignore_selected = ignoreSelected;
    placed_facing = frame;
}

// 0x541c20
// The palette of the program's description (a resource of the DRS files,
// number 50500), a copy of its colours with the alpha inverted when the
// palette asks for it, and the original for the draw system and the panels.
void BaseGame::setup_base_palette()
{
    palette_resource = PaletteResource::Load(ResourceName(50500, FilePath(StoragePoint::DRS, String(prog_info->paletteFile)),
                                                 'bina'));
    Palette *colours = new Palette(*palette_resource.pointer->m_palette.pointer);
    palette = colours;
    if (colours->m_invertAlpha) {
        colours->m_invertAlpha = 0;
        for (int i = 0; i < 256; i++) {
            unsigned int colour = colours->m_colours.entries[i];
            colours->m_colours.entries[i] = (0xff - (colour >> 24)) << 24 | colour & 0xffffff;
        }
    }
    draw_system->SetPalette(palette_resource.pointer->m_palette);
    g_panelSystem->unk_0x0 = palette_resource.pointer->m_palette.pointer;
}

// 0x541ec0
// An empty screen, shown until the first real one.
void BaseGame::setup_blank_screen()
{
    g_screenStack->push(new ScreenPanel("Blank Screen"));
}

// 0x541f50
void BaseGame::setup_chat()
{
    g_chat = new TChat(prog_window);
}

// 0x541ff0
void BaseGame::setup_cmd_options()
{
    prog_info->dpiScaling = s_dpiScaling.m_set;
    prog_info->skipIntro = s_skipIntro.m_set;
    prog_info->useSystemMemory = s_useSystemMemory.m_set;
    g_noColorFill = s_noColorFill.m_set;
    if (s_window.m_set)
        g_registryOptions->setNumberOption(1, 0);
    if (s_noVSync.m_set)
        g_registryOptions->setNumberOption(14, 0);
    g_logFps = s_logFPS.m_set;
}

// 0x542070
Result BaseGame::setup_comm()
{
    comm_handler = std::make_unique<CommHandler>(prog_window, g_chat);
    g_commHandler = comm_handler.get();
    comm_handler->FUN_0057e040(unk_0x9c);
    comm_handler->FUN_0043a3d0(unk_0xa0 != 0);
    comm_handler->setSpeedAdjustEnabled(unk_0xa4 != 0);
    if (DAT_00aef004 != 0)
        comm_handler->logSpeedSet(DAT_00aef004);
    if (DAT_00aef008 != 0)
        comm_handler->logSpeedSet(DAT_00aef008);
    return Result("", 0);
}

// 0x542220
void BaseGame::setup_debugging_log()
{
    s_logDir.copyValue(g_debuggingLogDirectory);
    s_logName.copyValue(DAT_00dda178);
    debug_log = new TDebuggingLog();
    debug_log->setLogToFile(unk_0xb0);
    debug_log->setLogToOutput(DAT_00aeefa8);
    debug_log->setTimestampMilliseconds(1);
}

// 0x5422f0
Result BaseGame::setup_graphics_system()
{
    if (g_osServices->getDisplayBitsPerPixel() < 16)
        return Result(0, "", 0, "Primary display must support at least 16 bit color");
    g_panelSystem->SaveImeUi();
    int systemMemory = prog_info->useSystemMemory;
    TShape::s_loadFiles = true;
    Result result;
    draw_system = new TDrawSystem(result);
    {
        Result checked = result;
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    draw_system->SetVSync(g_registryOptions->getNumberOption(14) != 0);
    if (!draw_system->Init(prog_info->instance, prog_window, 0, 3, 1, prog_info->screenWidth,
                                   prog_info->screenHeight, systemMemory))
        return Result(0, "", 0, "Failed to initialize draw system");
    draw_system->SetShadowAA(g_registryOptions->getNumberOption(13) != 0);
    setup_base_palette();
    draw_area = draw_system->m_uiArea.get();
    draw_area->ClearIndex(NULL, 0, false);
    g_panelSystem->RestoreImeUi();
    return Result("", 0);
}

// 0x542590
// The game's window, the size the program asked for (with its frame) or the
// screen's when that is smaller. The process is made DPI aware first, unless
// the option DPISCALING says not to.
Result BaseGame::setup_main_window()
{
    if (!prog_info->dpiScaling) {
        HMODULE user32 = LoadLibraryA("user32.dll");
        FARPROC setProcessDPIAware = GetProcAddress(user32, "SetProcessDPIAware");
        if (setProcessDPIAware != NULL)
            setProcessDPIAware();
        FreeLibrary(user32);
    }
    unsigned int screenWidth;
    unsigned int screenHeight;
    g_osServices->getDesktopSize(&screenWidth, &screenHeight);
    if (screenWidth < 960 || screenHeight < 600)
        return Result(0, "", 0, "Monitor is too small, must be at least %dx%d", 960, 600);
    RECT frame;
    frame.left = 0;
    frame.top = 0;
    frame.right = prog_info->screenWidth;
    frame.bottom = prog_info->screenHeight;
    AdjustWindowRect(&frame, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, FALSE);
    int width = frame.right - frame.left;
    int height = frame.bottom - frame.top;
    if (width >= (int)screenWidth || height >= (int)screenHeight) {
        width = Min<int>(screenWidth, width);
        height = Min<int>(screenHeight, height);
    }
    std::wstring className;
    Utf8ToWide(prog_info->name, &className);
    std::wstring title;
    Utf8ToWide(prog_info->title, &title);
    prog_window = CreateWindowExW(WS_EX_APPWINDOW, className.c_str(), title.c_str(),
                                  WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT,
                                  CW_USEDEFAULT, width, height, NULL, NULL, prog_info->instance, NULL);
    if (prog_window == NULL)
        return Result(0, "", 0, "Failed to create main window");
    g_osServices->FUN_004c8ad0(prog_window);
    RECT windowRect;
    GetWindowRect(prog_window, &windowRect);
    RECT clientRect;
    GetClientRect(prog_window, &clientRect);
    if (g_registryOptions->getNumberOption(1) != 0)
        prog_info->show = SW_MAXIMIZE;
    g_mainWindow = prog_window;
    g_panelSystem->DisableIme();
    return Result("", 0);
}

// 0x5428a0
// The area the map is saved into.
void BaseGame::setup_map_save_area()
{
    map_save_area = new TDrawArea("Diamond Map Save Area", 0);
    map_save_area->Init(draw_system, 394, 198, Surface::SystemMemory, 0);
}

// 0x542940
// The shapes of the group numbers and the waypoints.
void BaseGame::setup_shapes()
{
    shape_num = 3;
    shapes = (TShape **)calloc(shape_num, sizeof(TShape *));
    for (int i = 0; i < shape_num; i++)
        shapes[i] = NULL;
    shapes[0] = TShape::Load("groupnum.shp", 50403, StoragePoint::SLP);
    shapes[1] = TShape::Load("waypoint.shp", 50404, StoragePoint::SLP);
}

// 0x5429b0
// DirectSound at 44.1 kHz for the window, and the mixer silent with the
// option NOSOUND.
void BaseGame::setup_sound_system()
{
    static_cast<void>(static_cast<bool>(g_soundManager->setupDirectSound(prog_window, 44100)));
    bool silent = s_noSound.m_set;
    sound::Mixer::get()->setSilent(silent);
}

// 0x542a60
void BaseGame::setup_timings()
{
    timings[1].is_summed = 1;
    timings[2].is_summed = 1;
    timings[3].is_summed = 1;
    timings[10].is_summed = 1;
    timings[13].is_summed = 1;
    timings[0].is_derived = 1;
    timings[4].is_derived = 1;
}

// 0x542ab0
// The window class, unless another copy of the program registered it.
Result BaseGame::setup_window_class()
{
    if (prog_info->previousInstance != NULL)
        return Result("", 0);
    std::wstring className;
    Utf8ToWide(prog_info->name, &className);
    WNDCLASSW windowClass;
    windowClass.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    windowClass.lpszMenuName = L"";
    windowClass.hIcon = LoadIconA(prog_info->instance, prog_info->icon);
    windowClass.lpszClassName = className.c_str();
    windowClass.hbrBackground = NULL;
    windowClass.hInstance = prog_info->instance;
    windowClass.style = CS_VREDRAW | CS_HREDRAW | CS_DBLCLKS;
    windowClass.lpfnWndProc = WndProc;
    windowClass.cbWndExtra = 0;
    windowClass.cbClsExtra = 0;
    if (!RegisterClassW(&windowClass))
        return Result(0, "", 0, "Failed to register window class");
    return Result("", 0);
}

// 0x542c70
void BaseGame::show_window_title()
{
    SetWindowTextA(prog_window, window_title);
}

// 0x542c90
void ObjectIdLists::addWarshipFight(RGE_Static_Object *attacker, RGE_Static_Object *target)
{
    if (attacker != NULL && attacker->m_owner->isViewedPlayer() && attacker->m_master->m_objectClass == 0x16
        && target != NULL && target->m_master->m_objectClass == 0x16) {
        addFirst(attacker->m_id);
        addFirst(target->m_id);
        if (m_count == 0) {
            int civilization = (int)attacker->m_owner->m_civilization.pointer->m_id;
            if (civilization != 0)
                m_count = civilization;
        }
    }
}

// 0x542d00
void ObjectIdLists::addFishingShip(RGE_Static_Object *unit)
{
    if (unit != NULL && unit->m_owner->isViewedPlayer() && unit->m_master->m_objectClass == 0x15) {
        addSecond(unit->m_id);
        if (m_count == 0) {
            int civilization = (int)unit->m_owner->m_civilization.pointer->m_id;
            if (civilization != 0)
                m_count = civilization;
        }
    }
}

// 0x542d50
void BaseGame::stopSounds()
{
    if (world != nullptr)
        world.get()->stopSounds();
}

// 0x542d70
int BaseGame::shutdown_steam()
{
    SteamAPI_Shutdown();
    return 1;
}

// 0x542d80
// The work of a frame: the comm handler's, the updates', the panels'; and the
// Direct3D error dialog once, when the device was lost.
bool BaseGame::update()
{
    if (!prog_ready || prog_window == NULL)
        return false;
    comm_handler->ProcessFrame();
    UpdateManager::Instance()->update();
    g_panelSystem->update();
    if (unk_0x5c0)
        vfunc_62();
    ScreenPanel *top = g_screenStack->getTop();
    if (top != NULL && dx9_error) {
        top->popupOKDialog(getStringTextByKey("DX9_ERROR_DIALOG"), NULL, std::function<void()>());
        dx9_error = 0;
    }
    return true;
}

// 0x542e70
void BaseGame::setMaximized(int mode)
{
    if (mode == -1) {
        if (IsZoomed(prog_window)) {
            ShowWindow(prog_window, SW_RESTORE);
            if (prog_active)
                g_mousePointer->clipCursor();
        }
        else
            ShowWindow(prog_window, SW_MAXIMIZE);
    }
    else if (mode == 0) {
        if (IsZoomed(prog_window))
            ShowWindow(prog_window, SW_RESTORE);
        ShowWindow(prog_window, SW_SHOWNORMAL);
        if (g_registryOptions->getNumberOption(4) != 0 && prog_active)
            g_mousePointer->clipCursor();
    }
    else {
        if (IsZoomed(prog_window))
            ShowWindow(prog_window, SW_RESTORE);
        ShowWindow(prog_window, SW_MAXIMIZE);
    }
    g_registryOptions->setNumberOption(1, IsZoomed(prog_window) != 0);
}

// 0x542f40
// The program mode sees every message first, and the mouse's clicks; Alt and
// Enter toggles the full screen; then the screen on top. The other messages go
// to the handlers, whose 0 ends the message with what the screen returned;
// anything else goes on to Windows. The clicks the program
// mode sees are the left and right buttons' (0x201 to 0x206, as the
// executable tests), not the middle button's (a behaviour fix).
LRESULT CALLBACK BaseGame::wnd_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (g_game == NULL)
        return DefWindowProcW(window, message, wParam, lParam);
    if (prog_mode.pointer != NULL && prog_mode.pointer->handle_message(window, message, wParam, lParam))
        return 1;
    if (message - WM_LBUTTONDOWN <= WM_RBUTTONDBLCLK - WM_LBUTTONDOWN && prog_mode.pointer->handle_mouse())
        return 1;
    LRESULT handled = 0;
    if (message == WM_SYSKEYDOWN && wParam == VK_RETURN && (lParam & 0x20000000)) {
        setMaximized(-1);
        return 0;
    }
    if (g_screenStack->getTop() != NULL) {
        handled = g_screenStack->getTop()->wnd_proc(window, message, wParam, lParam);
        if (handled && message != WM_MOUSEMOVE && message != WM_TIMER)
            return handled;
    }
    switch (message) {
    case WM_DESTROY:
        if (!handle_destroy(window, message, wParam, lParam))
            return handled;
        break;
    case WM_SIZE:
        if (draw_system != NULL && draw_system->m_device->TestCooperativeLevel() == D3DERR_DEVICELOST)
            break;
        if (!handle_size(window, message, wParam, lParam))
            return handled;
        break;
    case WM_ACTIVATE:
        if (prog_ready) {
            WORD state = LOWORD(wParam);
            WORD minimized = HIWORD(wParam);
            if (state == WA_INACTIVE && IsWindow((HWND)lParam)
                && GetWindowThreadProcessId((HWND)lParam, NULL) == GetWindowThreadProcessId(prog_window, NULL))
                g_ownActivatedWindow = (HWND)lParam;
            if (window == prog_window && state != WA_INACTIVE && minimized != 0 && g_ownActivatedWindow != NULL)
                g_ownActivatedWindow = NULL;
        }
        break;
    case WM_PAINT:
        if (s_painting)
            return 0;
        if (!repainting) {
            ValidateRect(window, NULL);
            return 0;
        }
        if (!suspended) {
            RECT client;
            if (GetClientRect(window, &client) && client.right - client.left > 0) {
                s_painting = true;
                int result = handle_paint(window, message, wParam, lParam);
                s_painting = false;
                if (!result)
                    return handled;
            }
        }
        break;
    case WM_CLOSE:
        if (!handle_close(window, message, wParam, lParam))
            return handled;
        break;
    case WM_QUERYOPEN:
        if (prog_ready)
            g_panelSystem->SaveImeUi();
        break;
    case WM_ACTIVATEAPP:
        if (prog_ready && wParam == TRUE)
            g_panelSystem->RestoreImeUi();
        if (g_mousePointer != NULL && g_registryOptions->getNumberOption(4) != 0) {
            if (wParam)
                g_mousePointer->clipCursor();
            else
                g_mousePointer->unclipCursor();
        }
        if (!handle_activate(window, message, wParam, lParam))
            return handled;
        break;
    case WM_GETMINMAXINFO: {
        RECT frame;
        frame.left = 0;
        frame.top = 0;
        frame.right = min_width;
        frame.bottom = min_height;
        AdjustWindowRect(&frame, GetWindowLongW(prog_window, GWL_STYLE), FALSE);
        MINMAXINFO *limits = (MINMAXINFO *)lParam;
        limits->ptMinTrackSize.x = frame.right - frame.left;
        limits->ptMinTrackSize.y = frame.bottom - frame.top;
        return 0;
    }
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (!handle_key_down(window, message, wParam, lParam))
            return handled;
        break;
    case WM_SYSKEYUP:
        if (wParam == VK_MENU && g_screenStack->getTop() != NULL)
            g_screenStack->getTop()->handle_reactivate();
        break;
    case WM_COMMAND:
        if (!handle_command(window, WM_COMMAND, wParam, lParam))
            return handled;
        break;
    case WM_SYSCOMMAND:
        if (wParam == SC_KEYMENU && g_registryOptions->getNumberOption(1) != 0 && !IsIconic(prog_window))
            return 0;
        break;
    case WM_INITMENU:
        if (!handle_init_menu(window, WM_INITMENU, wParam, lParam))
            return handled;
        break;
    case WM_MOUSEMOVE:
        if (!handle_mouse_move(window, WM_MOUSEMOVE, wParam, lParam))
            return handled;
        break;
    case WM_MOUSEWHEEL:
        if (!handleMouseWheel(window, WM_MOUSEWHEEL, wParam, lParam))
            return handled;
        break;
    case WM_EXITMENULOOP:
        if (!handle_exit_menu(window, WM_EXITMENULOOP, wParam, lParam))
            return handled;
        break;
    case WM_POWERBROADCAST:
        if (wParam == PBT_APMSUSPEND) {
            if (!suspended) {
                suspended = 1;
                if (prog_mode.pointer->m_mode == 1 && CommHandler::get()->isSinglePlayer() && !PauseRequest::isGameHeld())
                    unk_0x1c = std::unique_ptr<PauseRequest>(new PauseRequest(1, 0));
            }
        }
        else if (wParam == PBT_APMRESUMEAUTOMATIC) {
            suspended = 0;
            unk_0x1c.reset(nullptr);
        }
        else if (wParam == PBT_APMQUERYSUSPEND)
            return BROADCAST_QUERY_DENY;
        break;
    case WM_ENTERSIZEMOVE:
        g_mousePointer->unclipCursor();
        break;
    case WM_EXITSIZEMOVE:
        if (g_registryOptions->getNumberOption(4) != 0 && prog_active)
            g_mousePointer->clipCursor();
        g_game->draw_system->UpdateRefreshRate();
        break;
    case MM_MCINOTIFY:
        if (!handle_music_done(window, MM_MCINOTIFY, wParam, lParam))
            return handled;
        break;
    case WM_USER:
        if (!handleUserCommand(window, wParam, lParam))
            return handled;
        break;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
