// aimodule.h: the base of the computer player's AI modules (AIModule, by
// RTTI) and its identity (AIModuleID): a module's name and number, its
// player and the player's name, and the AI's history log.
//
// Original path: not known; game/ai/aimodule.h is provisional (the code,
// 0x4d7250 to 0x4d7680, lies between the main decision AI's file and the
// resource item's, in the order of the AI files' names). The class names
// are from RTTI; every other name is ours.
//
// The module's default slots are bodies the linker folded with the game's
// other trivial functions (0x43a3d0 an empty one of one argument, 0x44a090
// an empty one of none, 0x431a20 one returning 0 of one argument): they are
// defined here, in the class, but for slot 2, which the game's main decision
// AI calls (it is not inlined there: aimodule.cpp has it). Slot 5 (0x4c8f40) is an inline body too, which
// the first file that needed it (the build AI's) kept.

#pragma once

#include <stdio.h>

#include "engine/result.h"

class Stream;

// A module's name and number. 0x48 bytes.
class AIModuleID {
public:
    AIModuleID(const char *name, int id);      // 0x4d7320
    virtual ~AIModuleID();                      // slot 0, 0x4d7440 (deleting), 0x4d7400

    int m_id;                   // +0x4
    char m_name[0x40];          // +0x8
};

// 0xf0 bytes; 15 virtual slots (0x9b5c4c).
class AIModule {
public:
    // A module of a name and number, for a player. The last number is not
    // used (every module passes on its first argument there: 0 from
    // WorldPlayer).
    AIModule(const char *name, int id, int player, int unused);   // 0x4d7250
    virtual ~AIModule();                        // slot 0, 0x4d7410 (deleting), 0x4d7370
    virtual int vfunc_1();                      // slot 1, 0x4d7540: +0x98
    virtual void vfunc_2(int unk);              // slot 2, 0x43a3d0 (folded)
    virtual void vfunc_3() {}                   // slot 3, 0x44a090 (folded)
    virtual void vfunc_4(int unk) {}            // slot 4, 0x43a3d0 (folded)
    // Slot 5: whether the module logs.
    virtual int isLogging() { return m_logging; }   // slot 5, 0x4c8f40
    // Slot 6: the AI's history log ("Logs\\aoeai.txt", one file for all
    // the modules) is opened (with a line of the time) or closed.
    virtual void setLogging(int on);            // slot 6, 0x4d7560
    virtual void vfunc_7() {}                   // slot 7, 0x44a090 (folded)
    virtual int vfunc_8(int unk) { return 0; }  // slot 8, 0x431a20 (folded)
    virtual int vfunc_9(int unk) { return 0; }  // slot 9, 0x431a20 (folded)
    virtual int vfunc_10(int unk) { return 0; } // slot 10, 0x431a20 (folded)
    virtual int vfunc_11(int unk) { return 0; } // slot 11, 0x431a20 (folded)
    // Slot 12: the module's update.
    virtual int update(int unk) { return 0; } // slot 12, 0x431a20 (folded)
    virtual void vfunc_13(int unk) {}           // slot 13, 0x43a3d0 (folded)
    virtual int vfunc_14(int unk) { return 0; } // slot 14, 0x431a20 (folded)

    // A line of the AI's history: "P#<player> <module>: <text>", only for
    // the player DAT_00aad428 names (-1 every player), while the file is
    // open.
    void log(const char *format, ...);          // 0x4d7470
    int getPlayer();                            // 0x4d7550
    // The module's player and the player's name ("Unknown" without one).
    void setPlayer(int player, const char *name);   // 0x4d7610

    AIModuleID m_moduleId;      // +0x4
    int m_player;               // +0x4c
    char m_playerName[0x40];    // +0x50
    int unk_0x90;               // +0x90
    int unk_0x94;               // +0x94
    int unk_0x98;               // +0x98, slot 1's
    int m_logging;              // +0x9c
    int unk_0xa0;               // +0xa0, cleared by the destructor
    char unk_0xa4[0x40];        // +0xa4, a text (emptied)
    int unk_0xe4;               // +0xe4, 5
    int unk_0xe8;               // +0xe8, 50
    int unk_0xec;               // +0xec
};

// A marker written into a saved game between a module's parts (two bytes:
// the marker's value); the name is not read. Every AI module's save calls
// it; the executable's copy lies in the build AI's span (aibldmd.cpp's,
// the first AI file by name), which suggests an inline function of a
// header the compiler kept out of line there; it is defined in
// aimodule.cpp.
Result writeMarker(Stream *stream, const char *name, short marker);  // 0x4c91c0
// Its reader, the loads': a marker of a saved game of `sinceVersion` or
// later (the loads pass 12.34) is read and must be `marker`, a failure
// naming `name` otherwise; an older game has none to read.
Result readMarker(Stream *stream, const char *name, float sinceVersion, short marker);   // 0x4c9040

// The markers' values (the data's; the loads check the same ones): three
// for each module's file, in the files' order, "AiMarker1" to "AiMarker3"
// (a few are not written).
extern unsigned short DAT_00aad304;     // the build AI's 1
extern unsigned short DAT_00aad308;     // the build AI's 2
extern unsigned short DAT_00aad30c;     // the build AI's 3
extern unsigned short DAT_00aad310;     // the construction AI's 1
extern unsigned short DAT_00aad314;     // the construction AI's 2
extern unsigned short DAT_00aad318;     // the construction AI's 3
extern unsigned short DAT_00aad31c;     // the diplomacy AI's 2
extern unsigned short DAT_00aad320;     // the diplomacy AI's 3
extern unsigned short DAT_00aad324;     // the emotional AI's 2
extern unsigned short DAT_00aad328;     // the emotional AI's 3
extern unsigned short DAT_00aad32c;     // the main decision's 2
extern unsigned short DAT_00aad330;     // the main decision's 3
extern unsigned short DAT_00aad334;     // the trade AI's 2
extern unsigned short DAT_00aad338;     // the trade AI's 3
extern unsigned short DAT_00aad33c;     // the game's build AI's 2
extern unsigned short DAT_00aad340;     // the game's build AI's 3
extern unsigned short DAT_00aad344;     // the game's information AI's 1
extern unsigned short DAT_00aad348;     // the game's information AI's 2
extern unsigned short DAT_00aad34c;     // the game's information AI's 3
extern unsigned short DAT_00aad350;     // the game's main decision's 1
extern unsigned short DAT_00aad354;     // the game's main decision's 2
extern unsigned short DAT_00aad358;     // the game's main decision's 3
extern unsigned short DAT_00aad35c;     // the game's resource AI's 2
extern unsigned short DAT_00aad360;     // the game's resource AI's 3
extern unsigned short DAT_00aad364;     // the game's strategy AI's 1
extern unsigned short DAT_00aad368;     // the game's strategy AI's 2
extern unsigned short DAT_00aad36c;     // the game's strategy AI's 3
extern unsigned short DAT_00aad370;     // the game's tactical AI's 1
extern unsigned short DAT_00aad374;     // the game's tactical AI's 2
extern unsigned short DAT_00aad378;     // the game's tactical AI's 3

// The modules' log file (0xadaa68): open while a module logs; the destructor
// of a logging module closes it.
extern FILE *g_aiModuleLog;
// The player whose modules' lines go to the log (0xaad428), -1 for every
// player.
extern int DAT_00aad428;

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(sizeof(AIModuleID) == 0x48, "");
static_assert(offsetof(AIModule, m_player) == 0x4c, "");
static_assert(offsetof(AIModule, m_logging) == 0x9c, "");
static_assert(offsetof(AIModule, unk_0xe4) == 0xe4, "");
static_assert(sizeof(AIModule) == 0xf0, "");
#endif
