// The initialised data of files that are not reconstructed yet (or that the
// browser build replaces) which reconstructed code reads: defined here by
// their placeholder names, with the contents the executable gives them, so
// that both builds start with them as the game does. Each moves to its own
// file when that file is reconstructed, and its users then take its real
// name. Folded.cpp does the same for code.
//
// The data of a file lie in the executable's .data in the order of the
// files, as their code does; what reads a global and what lies around it
// tell its file.

#include "engine/filesystem/filepath.h"

// 0xaace7c and 0xaace80: the size of the interface's buttons, 150 by 30,
// which a message box's buttons take (MessageDialog::setup) and StyledPanel's
// short creators read (0x48dd31). They lie between the design size of the
// screens (0xaace74, engine/ui/screenpanel.cpp) and StyledPanel's copy of it
// (0xaace8c), with two more numbers (24 and 24) behind them: data of one of
// the interface's files between those two, not identified yet.
int g_buttonWidth = 150;
int g_buttonHeight = 30;

// 0xaace84 and 0xaace88: the interface's check box, 24 by 24 (StyledPanel's
// short create_check_box reads them, 0x48d8a0).
int g_checkBoxWidth = 24;
int g_checkBoxHeight = 24;

// 0xaace8c: the interface's design width, 1366, the copy StyledPanel's file
// keeps of the screens' design size (0xaace74, engine/ui/screenpanel.cpp). A
// row of buttons is centred across it (0x48c650) and the main menu's screens
// scale their rectangles from it (0x6a4314, 0x6fc746).
int g_designWidth = 1366;

// 0xaae00c on: the treaty lengths the setup screen offers, in minutes, and
// 0xaae044, how many (14; the Game tab's loop reads them all). Setup
// screen's data, kept here (0x64a670 reads them).
int g_treatyLengths[14] = {0, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 90};
int g_treatyLengthCount = 14;

// At 0xaae5bc: one of the keys of the lobby's data (from "SimulationFps" at
// 0xaae5a4 to "VersionedDesyncTrackingEnabled" at 0xaae5d4, each a global
// the multiplayer code reads, not written), the countdown's skip, which the
// setup screen's tick (0x6600d0) reads too.
const char *g_skipCountdownLobbyKey = "SkipCountdown";

// 0xaf3a84: cleared when the Game tab subscribes to a mod's workshop item
// (0x64a670); zero at the start.
int DAT_00af3a84 = 0;

// 0xaacecc: white, 0x00RRGGBB, which a palette resource puts in its entry
// 255 (0x760e70; engine/render/palette.h) and the interface passes by
// address (0x71c8d0, 0x71d0e0). Probably of the drawing context's file
// (0x49e310 to 0x49eb60), whose rectangle of four -1 (0xaacebc to 0xaacec8,
// which its constructors copy) lies just in front of it.
unsigned int g_rgbWhite = 0x00ffffff;

// 0xaad400: the years of the copyright, "1997-2016", which the main menu
// shows in its rollover help (MainMenuScreen's constructor) and the about
// dialog its first copyright. The first of a table of texts of a file not
// identified yet; the second (0xaad404), "1995-2013", is the about dialog's
// second copyright.
const char *g_microsoftCopyrightYears = "1997-2016";
const char *g_ensembleCopyrightYears = "1995-2013";

// 0xab1ba0: the directory of the debugging log, "logs\" (MAX_PATH
// characters), which the option LOGDIR replaces (BaseGame::setup_debugging_log)
// and the debugging log reads (0x8194b0). Its file is the debugging log's
// (TDebuggingLog, 0x8191b0 on), which the browser build replaces
// (platform/web/subsystems.cpp).
char g_debuggingLogDirectory[260] = "logs\\";

// 0xab4cc0 to 0xab4cc5: six colours (palette entries) that lie one after the
// other, in a file of the old engine not identified yet. 0xab4cc3, entry 0x24,
// is the colour of the texts the game statistics show (Game, 0x62ea50 and
// 0x631820) and of marks drawn on the map and the objects (0x7e48a0,
// 0x7ea0b0, 0x8b33b0 and others); the selections' draw (stat_obj.cpp's
// 0x8b1a90) takes 0xab4cc0 for a selected object, 0xab4cc1 for an outline
// and 0xab4cc3 to 0xab4cc5 for the flashing ones.
unsigned char g_paletteWhite = 0xff;
unsigned char g_paletteLightGray = 0x85;
unsigned char DAT_00ab4cc2 = 0xf2;
unsigned char g_paletteRed = 0x24;
unsigned char g_paletteGreen = 0xf1;
unsigned char g_paletteYellow = 0xf3;

