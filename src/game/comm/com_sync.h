// com_sync.h: the synchronisation of the players' games over the network
// (RGE_Communications_Synchronize): the checksums of the last turns each
// computer had, compared to find where two games went out of step. Partly
// reconstructed: com_sync.cpp says what is written.
//
// Original path: game/comm/com_sync.cpp is the path its checks pass; the
// header's is not known. The class has no virtual table, so RTTI does not
// name it; RGE_Communications_Synchronize is the name of the category of
// the file's command-line options, and the categories carry their class's
// name elsewhere ("BaseGame", "ModManager", "SteamApp",
// "TComm_Matchmaking_Steam"). The other names are ours.

#pragma once

#include <stddef.h>

#include "engine/reflect/pending.h"

class CommandLine;
class CommHandler;

// A player's checksums of a turn (0xc bytes, class not known; BaseGame's
// 0x5409f0 makes them of the player's world player).
struct SyncChecksums {
    int m_playerChecksum;                // +0x0
    int m_positionChecksum;                // +0x4
    int m_actionChecksum;                // +0x8
};

class RGE_Communications_Synchronize {
public:
    // One checked turn's record of a player, 0x24 bytes: the names of the
    // checksums are the log's ("Plr: Wrldtime CommTurn Random  World
    // Plr&Objs Position Actions  OldObMap").
    struct Record {
        int m_player;           // +0x0, the comm player's number
        int m_worldTime;        // +0x4
        int m_turn;             // +0x8
        int m_worldChecksum;    // +0xc, getWorldChecksum's
        int m_playerChecksum;   // +0x10, the players' and objects' (the first of getPlayerChecksums's three)
        int m_positionChecksum; // +0x14
        int m_actionChecksum;   // +0x18
        int m_visibilityChecksum;   // +0x1c, getVisibilityChecksum's
        int m_random;           // +0x20, the turn's random number (+0x28)
    };

    // Checks every 40 turns with the option O40, else every turn.
    RGE_Communications_Synchronize(CommHandler *handler);  // 0x5ae520
    // Empties the records (a jump to ClearHistory).
    ~RGE_Communications_Synchronize();                      // 0x5ae5a0

    // Keeps a player's checksums of a turn in the next record of the ring,
    // then checks them (checkRecord's answer); 0 while the checks are off.
    int addRecord(CommPlayerIndexIncludingGaia player, int worldTime, int turn, int random, int worldChecksum,
                  int playerChecksum, int positionChecksum, int actionChecksum,
                  int visibilityChecksum);                  // 0x5ae5b0
    // Empties the records.
    void ClearHistory();                                    // 0x5ae690
    // Sets +0x10; CommHandler 0x57e040 passes BaseGame's +0x9c.
    void FUN_005aefd0(int value);                           // 0x5aefd0
    // Sets +0xc, the same value (CommHandler 0x57e040). Its code is
    // TOSServices's setter's, which the linker kept (0x4c8ad0).
    void FUN_004c8ad0(int value);
    // What the comm handler's doInGameCycle asks each turn: a player's
    // checksums (0x5af5e0, BaseGame's 0x5409f0), the world's time and
    // checksum (0x5af110), the checksum of what is seen (0x5af210, logged
    // "Visibility:": the players' sight flags, the human players' places,
    // the cheats and developer flags in the top bits, the tiles the view
    // drew while not a spectator, and the unified visible map's checksum);
    // whether a turn is checked (0x5af550: the checks on and the turn at
    // the next one), and its check kept (0x5af780: this computer's record
    // added, and sent to the others unless it watches).
    SyncChecksums getPlayerChecksums(CommPlayerIndexIncludingGaia player);
    int getWorldChecksum();
    int getVisibilityChecksum();
    // 0x5af570: the world indexes of the comm players that play a world
    // player that no computer plays, added.
    int getCombinedPlayerChecksum();
    // 0x5af610: two bits for each comm player 1 to 8 (bits 2n-2 and 2n-1)
    // with a world place no computer plays: this computer's map's fog and
    // visible flags for its own player, 2 for a player that resigned, else
    // the game's slots 18 and 19.
    int getPlayersVisibility();
    bool isTurnChecked(unsigned int turn);
    // 0x5ae6f0: whether a player is out of step at a turn: 1 when more of
    // the other players' records of the turn differ from its own than match
    // it, and they are all there (the comm handler's 0x57d930 asks it;
    // TRIBE_Command::executeGame).
    int isPlayerOutOfSync(CommPlayerIndexIncludingGaia player, int turn);
    // 0x5aea50: the log of a desync: the record that differs, every record
    // with what differs in it, the tiles drawn, the resignations, the frame
    // rate, the load time, the Windows version and the language.
    void logOutOfSync(CommPlayerIndexIncludingGaia player, int worldTime, int turn, int worldChecksum,
                      int playerChecksum, int positionChecksum, int actionChecksum, int visibilityChecksum,
                      int random);
    // 0x5aeff0: a record just added checked against the others of its
    // world time once (+0x18 set by addRecord): 1 when they agree, else the
    // log of the desync, the command 0x17a7 posted to the comm handler's
    // window and 0; the last answer (+0x1c) again when not just added.
    int checkRecord(CommPlayerIndexIncludingGaia player, int worldTime, int turn, int random,
                    int worldChecksum, int playerChecksum, int positionChecksum, int actionChecksum,
                    int visibilityChecksum);
    bool submitTurnChecksums(unsigned int turn, SyncChecksums *total, int worldChecksum, int visibilityChecksum);
    // 0x5aefe0: sets +0x28, the turn's random number (the world's turn,
    // through CommHandler 0x588a40).
    void setTurnRandomNumber(int value);

    CommHandler *m_handler;     // +0x0
    int unk_0x4;                // +0x4, 1000
    unsigned int m_nextCheckedTurn;       // +0x8, 10: the next turn checked
    int unk_0xc;                // +0xc
    int unk_0x10;               // +0x10
    int unk_0x14;               // +0x14
    int m_hasUncheckedRecord;               // +0x18, a record added and not checked yet
    int m_lastCheckResult;               // +0x1c, the last check's answer
    unsigned int m_lastRecordIndex;      // +0x20, the last record's index
    int m_checksEnabled;               // +0x24, the checks are on (1)
    int m_turnRandomNumber;               // +0x28
    int unk_0x2c;               // +0x2c
    int unk_0x30;               // +0x30
    int m_checkInterval;               // +0x34, the turns between checks (ChecksumTurnIncrement)
    Record m_records[55];       // +0x38, a ring
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RGE_Communications_Synchronize::Record) == 0x24, "");
static_assert(offsetof(RGE_Communications_Synchronize, m_checkInterval) == 0x34, "");
static_assert(offsetof(RGE_Communications_Synchronize, m_records) == 0x38, "");
static_assert(sizeof(RGE_Communications_Synchronize) == 0x7f4, "");
#endif

// Adds the category of the synchronisation's options to the command line
// (0x5af760).
void installSynchronizeOptions(CommandLine *commandLine);
