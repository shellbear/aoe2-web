// com_sync.cpp: the synchronisation of the players' games over the network
// (com_sync.h): each checked turn's checksums of this computer kept in a
// ring of records with the others' and compared, the desync's log, and the
// file's command-line options: the category "RGE_Communications_Synchronize",
// its one option and the function that adds the category, which
// Engine::create calls eleventh. Every function of the file but the log
// template's instances is written.
//
// Original path: game/comm/com_sync.cpp, the path its checks pass (at
// the addresses 0x5ae6f0, 0x5aea50, 0x5af110 and 0x5af210). The file runs
// from 0x5ac7f0 to 0x5af820:
// - in front of it lies the provider's speed control (game/comm/
//   com_speed.cpp, from 0x5abad0; its reset, 0x5ac670, is its last
//   function). From 0x5ac7f0 on, fourteen functions with exception frames
//   that call 0x76bc60 and that this file's methods and many later files
//   call are instances of SyncLogger's log template, which sort first in a
//   file.
// - 0x5ae520 is the synchroniser's constructor (the communications
//   handler's 0x57dbc0 creates the 0x7f4 bytes with it) and 0x5ae5a0 its destructor
//   (a jump to 0x5ae690); its methods follow to the end.
// - at 0x5af820 the order starts over with the template instances of
//   game/comm/commpacket.cpp.
// Its static initialisers are 280 and 281 (0x418800, 0x4188c0); its data
// holds the category (0xaf1e40) and the option (0xaf1e80 to 0xaf1ef0).
//
// The adder lies between two methods of the synchroniser, 0x5af610 (a mask
// of two bits for each of the nine players) and 0x5af780 (which the
// communications handler, 0x57f070, calls). The names of the methods are not
// known. The adder's name is ours, of the form all the adders take: in
// BaseWorld's and World's files the adder sorts between the methods
// init_sprites and loadDatFile (game/baseworld.cpp). ClearHistory is ours,
// chosen to sort where it lies; the methods the comm handler calls whose
// meaning was not settled when it was written keep their placeholder names.
// The setter of +0xc has no code of its own: the linker kept TOSServices's
// identical one (0x4c8ad0).
//
// Not written here: the instances of SyncLogger's log template from 0x5ac7f0
// to 0x5ae520 (the lists of arguments the file logs). SyncLogger is replaced
// in the browser (decomp/replaced.tsv: its category test, 0x76bc60, says no
// category logs), and the template's body is the class's own: its log's
// mode (+0x28), the categories' table (0xaae410), the record of the turn
// (+0xa0) and the log's files. They are declared with SyncLogger in
// Decomp/Placeholders.h.

#include "game/comm/com_sync.h"

#include <string.h>
#include <windows.h>

#include "engine/core/commandline.h"
#include "engine/localization/localizationmanager.h"
#include "Decomp/Placeholders.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/comm/providers/icomm_matchmaking.h"
#include "game/comm/providers/icomm_provider.h"
#include "game/settings/gameoptions.h"
#include "game/world/worldplayer.h"
#include "fpscontrol.h"
#include "map.h"

// The tiles the view drew last unseen and fogged (view.cpp), and those the
// map drew fogged (dmap.cpp).
extern int g_viewNotVisibleTiles;
extern int g_viewNotFogTiles;
extern int g_mapNotFogTiles;

// 0x418800 (static initialiser 280)
// The options. The synchroniser's constructor reads the handler's m_set
// (+0x40). The names sort as the addresses of their static
// initialisers do: the compiler emits a file's initialisers (??__E<name>) in
// the order of their decorated names.
static CommandLineCategory s_commandLineOptions("RGE_Communications_Synchronize");   // 0xaf1e40
// 0x4188c0 (static initialiser 281)
static FlagCommandLineHandler s_o40(&s_commandLineOptions, "O40", "Set ChecksumTurnIncrement to 40");   // 0xaf1e80

// 0x5ae520
RGE_Communications_Synchronize::RGE_Communications_Synchronize(CommHandler *handler)
{
    m_handler = handler;
    unk_0x4 = 1000;
    m_nextCheckedTurn = 10;
    unk_0xc = 1;
    m_hasUncheckedRecord = 0;
    m_checksEnabled = 1;
    m_lastCheckResult = 1;
    m_lastRecordIndex = 0;
    m_turnRandomNumber = 0;
    unk_0x2c = 0;
    unk_0x14 = 0;
    unk_0x10 = 0;
    ClearHistory();
    m_checkInterval = s_o40.m_set ? 40 : 1;
}

// 0x5ae5a0
RGE_Communications_Synchronize::~RGE_Communications_Synchronize()
{
    ClearHistory();
}

// 0x5ae5b0
// The ring wraps at 54 records: the 55th (54) is never written.
int RGE_Communications_Synchronize::addRecord(CommPlayerIndexIncludingGaia player, int worldTime, int turn,
                                              int random, int worldChecksum, int playerChecksum,
                                              int positionChecksum, int actionChecksum, int visibilityChecksum)
{
    if (m_checksEnabled == 0)
        return 0;
    if (++m_lastRecordIndex >= 54)
        m_lastRecordIndex = 0;
    m_records[m_lastRecordIndex].m_worldTime = worldTime;
    m_records[m_lastRecordIndex].m_turn = turn;
    m_records[m_lastRecordIndex].m_worldChecksum = worldChecksum;
    m_records[m_lastRecordIndex].m_playerChecksum = playerChecksum;
    m_records[m_lastRecordIndex].m_positionChecksum = positionChecksum;
    m_records[m_lastRecordIndex].m_actionChecksum = actionChecksum;
    m_records[m_lastRecordIndex].m_visibilityChecksum = visibilityChecksum;
    m_records[m_lastRecordIndex].m_random = random;
    m_records[m_lastRecordIndex].m_player = player.m_value;
    m_hasUncheckedRecord = 1;
    return checkRecord(player, worldTime, turn, random, worldChecksum, playerChecksum, positionChecksum,
                       actionChecksum, visibilityChecksum);
}

// 0x5ae690
void RGE_Communications_Synchronize::ClearHistory()
{
    for (int i = 0; i < 55; i++) {
        m_records[i].m_worldTime = 0;
        m_records[i].m_turn = 0;
        m_records[i].m_worldChecksum = 0;
        m_records[i].m_playerChecksum = 0;
        m_records[i].m_positionChecksum = 0;
        m_records[i].m_actionChecksum = 0;
        m_records[i].m_visibilityChecksum = 0;
        m_records[i].m_random = 0;
        m_records[i].m_player = 0;
    }
}

// 0x5ae6f0
// The records searched are 1 to 54 (the ring's 0 is not).
// 0.904 (the comparisons written with the record's
// fields second, as the executable's operands are; the logged values
// passed as temporaries, +x):
// frame slots and registers only (two attempts): the calls, their
// arguments, the tests and the counts match in order. The executable keeps
// the count of differing records in a register and logs a copy of it, and
// has no stack cookie although the logged locals' addresses are taken (as
// getWorldChecksum and getVisibilityChecksum: the log template's arguments):
// safebuffers keeps this build's off.
__declspec(safebuffers) int RGE_Communications_Synchronize::isPlayerOutOfSync(CommPlayerIndexIncludingGaia player, int turn)
{
    int same = 0;
    int diff = 0;
    int worldTime = 0;
    int worldChecksum = 0;
    int playerChecksum = 0;
    int positionChecksum = 0;
    int actionChecksum = 0;
    int visibilityChecksum = 0;
    int random = 0;
    bool found = false;
    for (unsigned int i = 1; i <= 54; i++) {
        if (m_records[i].m_player == (int)player.m_value && m_records[i].m_turn == turn) {
            worldTime = m_records[i].m_worldTime;
            worldChecksum = m_records[i].m_worldChecksum;
            playerChecksum = m_records[i].m_playerChecksum;
            positionChecksum = m_records[i].m_positionChecksum;
            actionChecksum = m_records[i].m_actionChecksum;
            visibilityChecksum = m_records[i].m_visibilityChecksum;
            random = m_records[i].m_random;
            found = true;
            break;
        }
    }
    if (!found && g_syncLogger->FUN_0076bc60(0))
        g_syncLogger->FUN_0053ce20(__FILE__, 502, 0, "OUTOFSYNC: DIDN'T FIND MY VALUES");
    if (g_syncLogger->FUN_0076bc60(0))
        g_syncLogger->FUN_005ad4b0(__FILE__, 505, 0, "OUTOFSYNC: my values: %d %d %d %d %d %d", worldTime,
                                   worldChecksum, playerChecksum, positionChecksum, actionChecksum,
                                   visibilityChecksum);
    for (unsigned int i = 1; i <= 54; i++) {
        Record &record = m_records[i];
        if (record.m_player == (int)player.m_value || record.m_turn != turn)
            continue;
        if (worldTime != record.m_worldTime || worldChecksum != record.m_worldChecksum
            || playerChecksum != record.m_playerChecksum || positionChecksum != record.m_positionChecksum
            || actionChecksum != record.m_actionChecksum || visibilityChecksum != record.m_visibilityChecksum
            || random != record.m_random) {
            diff++;
            if (g_syncLogger->FUN_0076bc60(0))
                g_syncLogger->FUN_005accd0(__FILE__, 525, 0, "OUTOFSYNC: %d diff: %d %d %d %d %d %d", i,
                                           worldTime, worldChecksum, playerChecksum, positionChecksum,
                                           actionChecksum, visibilityChecksum);
        } else {
            same++;
            if (g_syncLogger->FUN_0076bc60(0))
                g_syncLogger->FUN_005accd0(__FILE__, 532, 0, "OUTOFSYNC: %d same: %d %d %d %d %d %d", i,
                                           +worldTime, worldChecksum, playerChecksum, positionChecksum,
                                           actionChecksum, visibilityChecksum);
        }
    }
    int players = 0;
    for (int i = 0; i < 8; i++) {
        if (g_commPlayers.m_players.m_items[i].m_channel.pointer != NULL)
            players++;
    }
    if (g_syncLogger->FUN_0076bc60(0))
        g_syncLogger->FUN_005ac7f0(__FILE__, 549, 0, "OUTOFSYNC: numplayers=%d, diff=%d, same=%d", players, diff,
                                   +same);
    if (same + diff < players - 1) {
        if (g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_0053ce20(__FILE__, 555, 0, "OUTOFSYNC: return not out");
        return 0;
    }
    if (diff > same) {
        if (g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_0053ce20(__FILE__, 564, 0, "OUTOFSYNC: return out");
        return 1;
    }
    if (g_syncLogger->FUN_0076bc60(0))
        g_syncLogger->FUN_0053ce20(__FILE__, 569, 0, "OUTOFSYNC: return not out 2");
    return 0;
}

// The executable clears with an inline rep stos where this build's memset is
// a call: a byte loop.
static inline void clearBytes(void *block, unsigned int size)
{
    unsigned char *byte = static_cast<unsigned char *>(block);
    for (unsigned int i = 0; i < size; i++)
        byte[i] = 0;
}

// 0x5aea50
// The records listed are 1 to 53.
// 0.910 (the comparisons written with the record's
// fields second; the logged values passed as
// temporaries, +x):
// frame slots and registers only (the version's structure is
// cleared by a byte loop, the executable's rep stosd). The calls,
// their arguments and the tests match in order.
void RGE_Communications_Synchronize::logOutOfSync(CommPlayerIndexIncludingGaia player, int worldTime, int turn,
                                                  int worldChecksum, int playerChecksum, int positionChecksum,
                                                  int actionChecksum, int visibilityChecksum, int random)
{
    if (g_syncLogger->FUN_0076bc60(0)) {
        unsigned long long gameId = m_handler->m_provider->m_matchmaking->getLobbyId();
        g_syncLogger->FUN_005ae360(__FILE__, 325, 0, "Game ID: %u", +gameId);
    }
    if (g_syncLogger->FUN_0076bc60(0))
        g_syncLogger->FUN_005adb40(__FILE__, 327, 0,
                                   "Adding:  P#%d  WTime=%d  Turn=%d Cs1=%d  Cs2=%d  Cs3=%d  Cs4=%d  Cs5=%d  Rand=%d",
                                   player.raw(), worldTime, turn, worldChecksum, playerChecksum, positionChecksum,
                                   actionChecksum, +visibilityChecksum, +random);
    if (g_syncLogger->FUN_0076bc60(0))
        g_syncLogger->FUN_0053ce20(__FILE__, 333, 0,
                                   "Plr: Wrldtime CommTurn Random  World   Plr&Objs Position Actions  OldObMap");
    for (int i = 1; i < 54; i++) {
        Record &record = m_records[i];
        if (record.m_turn == 0)
            continue;
        if (g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_005aca00(__FILE__, 351, 0, " %.2d: %.8d %.8d %.6d %.8d %.8X %.8d %.8d %.8d ",
                                       record.m_player, record.m_worldTime, record.m_turn, record.m_random,
                                       record.m_worldChecksum, (unsigned int)record.m_playerChecksum,
                                       record.m_positionChecksum, record.m_actionChecksum,
                                       record.m_visibilityChecksum);
        if (turn == record.m_turn && record.m_worldTime != worldTime && g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_005ad720(__FILE__, 359, 0, "=====>  WORLD TIME IS OUT OF SYNC  (%d should be %d at turn %d)",
                                       worldTime, record.m_worldTime, turn);
        if (worldTime != record.m_worldTime)
            continue;
        if (record.m_random != random && g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_005ad2e0(__FILE__, 369, 0, "=====>  MISMATCHED RANDOM ( %d should be %d)", random,
                                       record.m_random);
        if (worldChecksum != record.m_worldChecksum && g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_0053ce20(__FILE__, 375, 0, "=====>  MISMATCHED World Checksum");
        if (playerChecksum != record.m_playerChecksum && g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_0053ce20(__FILE__, 381, 0, "=====>  MISMATCHED Player and Objects Checksum");
        if (positionChecksum != record.m_positionChecksum && g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_0053ce20(__FILE__, 386, 0, "=====>  MISMATCHED Position");
        if (actionChecksum != record.m_actionChecksum && g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_0053ce20(__FILE__, 394, 0, "=====>  MISMATCHED Action");
        if (record.m_visibilityChecksum != visibilityChecksum && g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_0053ce20(__FILE__, 403, 0, "=====>  MISMATCHED Visible/Fog");
    }
    if (g_syncLogger->FUN_0076bc60(0))
        g_syncLogger->FUN_005ac7f0(__FILE__, 410, 0, "\nVNVT=%d, VNFT=%d, MNFT=%d", g_viewNotVisibleTiles, g_viewNotFogTiles,
                                   g_mapNotFogTiles);
    // TODO(decomp): the executable tests the ring's last record (54, which
    // addRecord never writes), not one of the loop's.
    if (m_records[54].m_visibilityChecksum != visibilityChecksum) {
        if (g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_0053ce20(__FILE__, 415, 0, "Resigned info:");
        for (unsigned int i = 1; i < 9; i++) {
            if (g_syncLogger->FUN_0076bc60(0)) {
                char resigned = g_game->player_resigned[i];
                g_syncLogger->FUN_005ade10(__FILE__, 419, 0, "   P#%d: resigned=%d", +i, resigned);
            }
        }
    }
    if (g_syncLogger->FUN_0076bc60(0)) {
        double framesPerSecond = g_fpsControl->m_framesPerSecond;
        g_syncLogger->FUN_005adfe0(__FILE__, 424, 0, "Average FPS: %f", framesPerSecond);
    }
    if (g_syncLogger->FUN_0076bc60(0)) {
        double loadTime = g_fpsControl->m_firstGameFrameTime;
        g_syncLogger->FUN_005adfe0(__FILE__, 425, 0, "Game load time: %f", loadTime);
    }
    OSVERSIONINFOW version;
    clearBytes(&version, sizeof(version));
    version.dwOSVersionInfoSize = sizeof(version);
    // Deprecated since Windows 8.1, which /sdl makes an error.
#pragma warning(push)
#pragma warning(disable : 4996)
    GetVersionExW(&version);
#pragma warning(pop)
    if (g_syncLogger->FUN_0076bc60(0))
        g_syncLogger->FUN_005ad930(__FILE__, 432, 0, "Windows version: %d.%d.%d", version.dwMajorVersion,
                                   version.dwMinorVersion, version.dwBuildNumber);
    if (g_syncLogger->FUN_0076bc60(0)) {
        const char *language = g_localization->GetCurrentLanguage();
        g_syncLogger->FUN_005ae1a0(__FILE__, 435, 0, "local language: %s", language);
    }
    if (g_syncLogger->FUN_0076bc60(0))
        g_syncLogger->FUN_0053ce20(__FILE__, 439, 0, "...end of log");
}

// 0x5aefd0
void RGE_Communications_Synchronize::FUN_005aefd0(int value)
{
    unk_0x10 = value;
}

// 0x5aefe0
void RGE_Communications_Synchronize::setTurnRandomNumber(int value)
{
    m_turnRandomNumber = value;
}

// 0x4c8ad0 (the linker kept TOSServices's identical setter)
void RGE_Communications_Synchronize::FUN_004c8ad0(int value)
{
    unk_0xc = value;
}

// 0x5aeff0
// The records checked are 1 to 54; a spectator's visibility checksum is not
// compared. Every record of the turn must have the same world time.
int RGE_Communications_Synchronize::checkRecord(CommPlayerIndexIncludingGaia player, int worldTime, int turn,
                                                int random, int worldChecksum, int playerChecksum,
                                                int positionChecksum, int actionChecksum, int visibilityChecksum)
{
    if (m_hasUncheckedRecord == 0)
        return m_lastCheckResult;
    m_hasUncheckedRecord = 0;
    m_lastCheckResult = 0;
    int spectator = g_commPlayers.getLocalPlayer()->isSpectator();
    int outOfSync = 0;
    for (unsigned int i = 1; i <= 54; i++) {
        Record &record = m_records[i];
        if (record.m_turn == turn && record.m_worldTime != worldTime)
            outOfSync = 1;
        if (record.m_worldTime == worldTime
            && (record.m_worldChecksum != worldChecksum || record.m_playerChecksum != playerChecksum
                || record.m_positionChecksum != positionChecksum || record.m_actionChecksum != actionChecksum
                || (!spectator && record.m_visibilityChecksum != visibilityChecksum) || record.m_random != random))
            outOfSync = 1;
        if (outOfSync) {
            if (g_syncLogger->m_firstOutOfSyncTurn == 0)
                g_syncLogger->m_firstOutOfSyncTurn = turn;
            logOutOfSync(player, worldTime, turn, worldChecksum, playerChecksum, positionChecksum, actionChecksum,
                         visibilityChecksum, random);
            m_handler->PostWindowMessage(0x17a7, turn);
            m_lastCheckResult = 0;
            return 0;
        }
    }
    m_lastCheckResult = 1;
    return 1;
}

// 0x5af110
// The world's part of the turn's checksum, logged: its time and the AI
// expert's checksum (the world's +0x4), added.
// Each logged value is converted to the log's type (int to unsigned and
// back), so the log takes a temporary: the executable's one word of the
// frame for the three, without a cookie (exact).
int RGE_Communications_Synchronize::getWorldChecksum()
{
    if (g_syncLogger->FUN_0076bc60(5))
        g_syncLogger->FUN_0053ce20(__FILE__, 215, 5, "Ai:");
    int worldTime = g_game->world.get()->m_worldTime;
    if (g_syncLogger->FUN_0076bc60(5))
        g_syncLogger->FUN_0053d540(__FILE__, 217, 5, "  worldtime=%u", worldTime);
    unsigned int aiExpert = g_game->world.get()->m_aiExpertCrc;
    if (g_syncLogger->FUN_0076bc60(5))
        g_syncLogger->FUN_0053cfe0(__FILE__, 219, 5, "  aiExpert=%u", aiExpert);
    unsigned int checksum = worldTime + aiExpert;
    if (g_syncLogger->FUN_0076bc60(5))
        g_syncLogger->FUN_005acf60(__FILE__, 221, 5, "  finalCrc=%u", checksum);
    return checksum;
}

// 0x5af210
// The values logged are unsigned, so each log of the int's form takes a
// temporary: the executable's one word of the frame for each (0.904
// to 0.993).
int RGE_Communications_Synchronize::getVisibilityChecksum()
{
    if (g_syncLogger->FUN_0076bc60(4))
        g_syncLogger->FUN_0053ce20(__FILE__, 240, 4, "Visibility:");
    bool spectator = g_commPlayers.getLocalPlayer()->isSpectator();
    if (g_syncLogger->FUN_0076bc60(4))
        g_syncLogger->FUN_0053ce20(__FILE__, 243, 4, spectator ? "  Spectator" : "  Not Spectator");
    unsigned int visibility = getPlayersVisibility();
    if (g_syncLogger->FUN_0076bc60(4))
        g_syncLogger->FUN_005acf60(__FILE__, 246, 4, "  VisChecksum=%d", visibility);
    unsigned int players = getCombinedPlayerChecksum();
    if (g_syncLogger->FUN_0076bc60(4))
        g_syncLogger->FUN_005acf60(__FILE__, 249, 4, "  CombinedPlayerChecksum=%d", players);
    unsigned int checksum = players << 16 | visibility;
    int cheats = g_game->getGameOptions().pointer->mCheatsEnabled;
    if (g_syncLogger->FUN_0076bc60(4))
        g_syncLogger->FUN_0053ce20(__FILE__, 253, 4, cheats ? "  Cheats Enabled" : "  Cheats Not Enabled");
    checksum |= cheats << 31;
    int developer = g_game->isDeveloperMode();
    if (g_syncLogger->FUN_0076bc60(4))
        g_syncLogger->FUN_0053ce20(__FILE__, 256, 4,
                                   developer ? "  Developer Mode Enabled" : "  Developer Mode Not Enabled");
    checksum |= developer << 30;
    if (g_syncLogger->FUN_0076bc60(4))
        g_syncLogger->FUN_0053cfe0(__FILE__, 258, 4, "  View Not Vis Tiles=%d", g_viewNotVisibleTiles);
    if (g_syncLogger->FUN_0076bc60(4))
        g_syncLogger->FUN_0053cfe0(__FILE__, 259, 4, "  View Not Fog Tiles=%d", g_viewNotFogTiles);
    if (g_syncLogger->FUN_0076bc60(4))
        g_syncLogger->FUN_0053cfe0(__FILE__, 260, 4, "  Map Not Fog Tiles=%d", g_mapNotFogTiles);
    if (!g_commPlayers.getLocalPlayer()->hasResigned() && !spectator)
        checksum += g_mapNotFogTiles + g_viewNotFogTiles + g_viewNotVisibleTiles;
    unsigned int unified = g_game->world.get()->m_map->m_unifiedVisMap->checksum();
    if (g_syncLogger->FUN_0076bc60(4))
        g_syncLogger->FUN_005ad120(__FILE__, 270, 4, "  Unified Vis Map Crc=%d", unified);
    checksum ^= unified;
    if (g_syncLogger->FUN_0076bc60(4))
        g_syncLogger->FUN_005acf60(__FILE__, 272, 4, "  Final crc=%d", checksum);
    return checksum;
}

// 0x5af550
bool RGE_Communications_Synchronize::isTurnChecked(unsigned int turn)
{
    return m_checksEnabled != 0 && turn >= m_nextCheckedTurn;
}

// 0x5af570
int RGE_Communications_Synchronize::getCombinedPlayerChecksum()
{
    int combined = 0;
    CommPlayerIndexExcludingGaia count = g_commPlayers.getPlayerCount();
    for (unsigned int i = 0; i < count.m_value; i++) {
        CommPlayer *player = &g_commPlayers.m_players.m_items[i];
        WorldPlayer *worldPlayer = player->getWorldPlayer();
        if (worldPlayer != NULL && !worldPlayer->isComputer())
            combined += player->getWorldPlayerIndex().m_value;
    }
    return combined;
}

// 0x5af5e0
SyncChecksums RGE_Communications_Synchronize::getPlayerChecksums(CommPlayerIndexIncludingGaia player)
{
    return g_game->getCommPlayerChecksums(player);
}

// 0x5af610
// 0.913: registers and frame slots only (the executable keeps the mask and
// the shift in its frame); the calls, the tests and the bits match in order.
int RGE_Communications_Synchronize::getPlayersVisibility()
{
    int visibility = 0;
    int shift = 0;
    for (unsigned int i = 1; i < 9; i++, shift += 2) {
        WorldPlayerIndexIncludingGaia worldIndex = g_game->getWorldPlayerIndex(CommPlayerIndexIncludingGaia(i));
        int index = worldIndex.m_value;
        if (index == 0)
            continue;
        if (index > 0) {
            BaseWorld *world = g_game->world.get();
            if (index < (int)world->m_players.size() && world->m_players[index]->isComputer())
                continue;
        }
        if (m_handler->getLocalPlayerNumber().m_value == i) {
            BaseWorld *world = g_game->world.get();
            visibility |= (world->getMapVisible() * 2 | world->getFogOfWar()) << shift;
        } else if (g_game->player_resigned[i] != 0) {
            visibility |= 2 << shift;
        } else {
            bool first = g_game->vfunc_18();
            visibility |= (first * 2 | g_game->vfunc_19()) << shift;
        }
    }
    return visibility;
}

// 0x5af760
void installSynchronizeOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}

// 0x5af780
// What is sent leaves the turn out (the world's time stands for it).
bool RGE_Communications_Synchronize::submitTurnChecksums(unsigned int turn, SyncChecksums *total, int worldChecksum,
                                                  int visibilityChecksum)
{
    if (!isTurnChecked(turn))
        return false;
    unsigned int worldTime = g_game->world.get()->m_worldTime;
    m_nextCheckedTurn += m_checkInterval;
    addRecord(m_handler->getLocalPlayerNumber(), worldTime, turn, m_turnRandomNumber, worldChecksum, total->m_playerChecksum,
              total->m_positionChecksum, total->m_actionChecksum, visibilityChecksum);
    if (!g_commPlayers.getLocalPlayer()->isSpectator())
        m_handler->sendChecksums(worldTime, m_turnRandomNumber, worldChecksum, total->m_playerChecksum, total->m_positionChecksum, total->m_actionChecksum,
                                visibilityChecksum);
    return true;
}
