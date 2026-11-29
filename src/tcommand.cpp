// tcommand.cpp: TRIBE_Command (tcommand.h), the game's commands. Partly
// reconstructed: the constructor, the carrying out of a command (its
// dispatch to each kind's), the sending of a computer player's setting
// (0x8120b0) and of a tribute, and the wall's lines (0x816f40 to 0x817380).
//
// Original path: tcommand.cpp, the path its checks pass (0x814610). The file
// starts at 0x80f250, behind command.cpp, with the out-of-line constructors of
// two GameCommand<TRIBE_Command_*> (the template's, game/command/
// gamecommand.h); TRIBE_Command's constructor (0x80f390) follows. Not
// reconstructed yet: the rest of the file.

#include "tcommand.h"

#include <stdlib.h>
#include <string.h>

#include "game/basegame.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/baseworld.h"
#include "game/command/gamecommand.h"
#include "game/game.h"
#include "game/ui/gamescreen.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "game/world.h"
#include "game/ai/actions/tribeactions.h"
#include "game/world/worldplayer.h"
#include "group.h"
#include "keptoutofline.h"
#include "map.h"
#include "obstructionmanager.h"
#include "terrain.h"
#include "actn_obj.h"
#include "m_s_obj.h"
#include "obj_list.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "t_c_obj.h"
#include "techtree.h"
#include "tmasterobject.h"
#include "tvw_dmap.h"
#include "tchat.h"
#include "engine/localization/localizationmanager.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/screenstack.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/comm/providers/icomm_provider.h"
#include "game/comm/providers/icomm_stats.h"
#include "game/settings/gameoptions.h"
#include "game/settings/gameoptionsplayer.h"
#include "game/ui/statusmessage.h"
#include "networkspeeddata.h"
#include "obj_list.h"
#include "Decomp/Placeholders.h"

#include <algorithm>
#include <functional>

// 0x80f250
// The two copies of GameCommand's constructor (game/command/gamecommand.h)
// the executable keeps out of line here: explicit specialisations, so that
// TRIBE_Command's constructor calls them.
template <>
GameCommand<TRIBE_Command_Buy_Sell_Attribute>::GameCommand(unsigned char id, String name)
    : GameCommandBase(id, name)
{
}

// 0x80f2f0
template <>
GameCommand<TRIBE_Command_Repair>::GameCommand(unsigned char id, String name) : GameCommandBase(id, name)
{
}

// 0x810610 (deleting)
// The scalar deleting destructor of the compiler's destructor (tcommand.h).
KEPT_OUT_OF_LINE_CALLED(TRIBE_Command::~TRIBE_Command);

// Each kind's describe (GameCommand's slot 0): a command's record as text for
// the logs. A template's instances differ only by their text and arguments.
// Each is an inline function of the record that the slot returns (see
// command.cpp).
inline String describeRecord(const TRIBE_Command_Attack_Ground *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("AttackGround(num=%d, x=%.2f, y=%.2f )",
                  (unsigned char)*(const unsigned char *)(command + 0x1),
                  (float)*(const float *)(command + 0x4),
                  (float)*(const float *)(command + 0x8));
}

// 0x810670
template <>
String GameCommand<TRIBE_Command_Attack_Ground>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Attack_Ground *>(command));
}

inline String describeRecord(const TRIBE_Command_Build *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("Build(num=%d, x=%.2f, y=%.2f, pId=%d, oId=%d, qId=%d, frame=%d)",
                  (unsigned char)*(const unsigned char *)(command + 0x1),
                  (float)*(const float *)(command + 0x4),
                  (float)*(const float *)(command + 0x8),
                  (unsigned char)*(const unsigned char *)(command + 0x2),
                  (short)*(const short *)(command + 0xc),
                  (int)*(const int *)(command + 0x10),
                  (unsigned char)*(const unsigned char *)(command + 0x14));
}

// 0x810760
template <>
String GameCommand<TRIBE_Command_Build>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Build *>(command));
}

inline String describeRecord(const TRIBE_Command_Build_Wall *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("BuildWall(num=%d, x1=%d, y1=%d, x2=%d, y2=%d, pId=%d, oId=%d, qId=%d)",
                  (unsigned char)*(const unsigned char *)(command + 0x1),
                  (unsigned short)*(const unsigned short *)(command + 0x4),
                  (unsigned short)*(const unsigned short *)(command + 0x6),
                  (unsigned short)*(const unsigned short *)(command + 0x8),
                  (unsigned short)*(const unsigned short *)(command + 0xa),
                  (unsigned char)*(const unsigned char *)(command + 0x2),
                  (short)*(const short *)(command + 0xc),
                  (int)*(const int *)(command + 0x10));
}

// 0x8108c0
template <>
String GameCommand<TRIBE_Command_Build_Wall>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Build_Wall *>(command));
}

inline String describeRecord(const TRIBE_Command_Buy_Sell_Attribute *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("BuySellAttr(uId=%d, pId=%d, attr=%d, amt=%d)",
                  (long)*(const int *)(command + 0x4),
                  (unsigned char)*(const unsigned char *)(command + 0x1),
                  (unsigned char)*(const unsigned char *)(command + 0x2),
                  (unsigned char)*(const unsigned char *)(command + 0x3));
}

// 0x810a30
template <>
String GameCommand<TRIBE_Command_Buy_Sell_Attribute>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Buy_Sell_Attribute *>(command));
}

inline String describeRecord(const TRIBE_Command_Cancel_Build *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("CancelBuild( uId=%d, pId=%d)",
                  (int)*(const int *)(command + 0x4),
                  (int)*(const int *)(command + 0x8));
}

// 0x810b30
template <>
String GameCommand<TRIBE_Command_Cancel_Build>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Cancel_Build *>(command));
}

inline String describeRecord(const TRIBE_Command_Diplomacy *record)
{
    return String("Diplomacy(pId1, pId2, seq=%d, status=%d, declare=%d, diplo=%d, int=%d, trade=%d, demand=%d, "
                  "gold=%d, len=%d)",
                  (unsigned char)record->m_player,
                  (unsigned char)record->unk_0x2,
                  (unsigned char)record->unk_0x3,
                  (unsigned char)record->unk_0x4,
                  (unsigned char)record->unk_0x5[0],
                  (unsigned char)record->unk_0x5[2],
                  (unsigned char)record->unk_0x5[3],
                  (unsigned char)record->unk_0x5[4],
                  (short)record->unk_0xa,
                  (unsigned char)record->unk_0xc[0]);
}

// 0x810c00
// Ten values for a text whose "pId1, pId2" have no %d (as the executable's).
template <>
String GameCommand<TRIBE_Command_Diplomacy>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Diplomacy *>(command));
}

inline String describeRecord(const TRIBE_Command_Drop_Relic *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("DropRelic(uId=%d)",
                  (long)*(const int *)(command + 0x4));
}

// 0x810da0
template <>
String GameCommand<TRIBE_Command_Drop_Relic>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Drop_Relic *>(command));
}

inline String describeRecord(const TRIBE_Command_Explore *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("Explore(num=%d, x=%.2f, y=%.2f, pId=%d)",
                  (unsigned char)*(const unsigned char *)(command + 0x1),
                  (float)*(const float *)(command + 0x4),
                  (float)*(const float *)(command + 0x8),
                  (unsigned char)*(const unsigned char *)(command + 0x2));
}

// 0x810e60
template <>
String GameCommand<TRIBE_Command_Explore>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Explore *>(command));
}

inline String describeRecord(const TRIBE_Command_Game *record)
{
    return String("GameCmd[%d](%d,%d,%.2f,%d)",
                  (unsigned char)record->m_kind,
                  (short)record->m_player,
                  (short)record->m_value,
                  (float)record->m_amount,
                  (unsigned long)record->m_extra);
}

// 0x810f70
template <>
String GameCommand<TRIBE_Command_Game>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Game *>(command));
}

inline String describeRecord(const TRIBE_Command_Gate *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("Gate(uId=%d)",
                  (long)*(const int *)(command + 0x4));
}

// 0x811080
template <>
String GameCommand<TRIBE_Command_Gate>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Gate *>(command));
}

inline String describeRecord(const TRIBE_Command_Give_Attribute *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("GiveAttr(from=%d to=%d, attr=%d, amt=%.2f, cost=%.2f)",
                  (unsigned char)*(const unsigned char *)(command + 0x1),
                  (unsigned char)*(const unsigned char *)(command + 0x2),
                  (unsigned char)*(const unsigned char *)(command + 0x3),
                  (float)*(const float *)(command + 0x4),
                  (float)*(const float *)(command + 0x8));
}

// 0x811140
template <>
String GameCommand<TRIBE_Command_Give_Attribute>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Give_Attribute *>(command));
}

inline String describeRecord(const TRIBE_Command_Go_Back_To_Work *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("GoBackToWork(uId=%d)",
                  (long)*(const int *)(command + 0x4));
}

// 0x811250
template <>
String GameCommand<TRIBE_Command_Go_Back_To_Work>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Go_Back_To_Work *>(command));
}

inline String describeRecord(const TRIBE_Command_Make *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("Make(pId=%d, uId=%d, oId=%d, qId=%d)",
                  (unsigned char)*(const unsigned char *)(command + 0x8),
                  (int)*(const int *)(command + 0x4),
                  (short)*(const short *)(command + 0xa),
                  (int)*(const int *)(command + 0xc));
}

// 0x811310
template <>
String GameCommand<TRIBE_Command_Make>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Make *>(command));
}

inline String describeRecord(const TRIBE_Command_Multi_Queue *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("MultiQueue(pId=%d, bId=%d, num=%d, tId=%d, count=%d)",
                  (unsigned char)*(const unsigned char *)(command + 0x1),
                  (short)*(const short *)(command + 0x2),
                  (short)*(const short *)(command + 0x4),
                  (short)*(const short *)(command + 0x6),
                  (short)*(const short *)(command + 0x8));
}

// 0x811410
template <>
String GameCommand<TRIBE_Command_Multi_Queue>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Multi_Queue *>(command));
}

inline String describeRecord(const TRIBE_Command_Offboard_Trade *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("OffboardTrade(uId=%d, tradeRoute=%d )",
                  (long)*(const int *)(command + 0x4),
                  (long)*(const int *)(command + 0x8));
}

// 0x811520
template <>
String GameCommand<TRIBE_Command_Offboard_Trade>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Offboard_Trade *>(command));
}

inline String describeRecord(const TRIBE_Command_Queue *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("Queue(bId=%d, tId=%d, count=%d)",
                  (long)*(const int *)(command + 0x4),
                  (short)*(const short *)(command + 0x8),
                  (short)*(const short *)(command + 0xa));
}

// 0x8115f0
template <>
String GameCommand<TRIBE_Command_Queue>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Queue *>(command));
}

inline String describeRecord(const TRIBE_Command_Repair *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("Repair(num=%d, tId=%d)",
                  (unsigned char)*(const unsigned char *)(command + 0x1),
                  (long)*(const int *)(command + 0x4));
}

// 0x8116e0
template <>
String GameCommand<TRIBE_Command_Repair>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Repair *>(command));
}

inline String describeRecord(const TRIBE_Command_Research *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("Research(pId=%d, uId=%d, tId=%d, qId=%d)",
                  (unsigned char)*(const unsigned char *)(command + 0x8),
                  (int)*(const int *)(command + 0x4),
                  (short)*(const short *)(command + 0xa),
                  (int)*(const int *)(command + 0xc));
}

// 0x8117b0
template <>
String GameCommand<TRIBE_Command_Research>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Research *>(command));
}

inline String describeRecord(const TRIBE_Command_Set_Gather_Point *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("SetGatherPoint(num=%d, x=%.2f, y=%.2f, tId=%d, tmId=%d)",
                  (unsigned char)*(const unsigned char *)(command + 0x1),
                  (float)*(const float *)(command + 0xc),
                  (float)*(const float *)(command + 0x10),
                  (long)*(const int *)(command + 0x4),
                  (short)*(const short *)(command + 0x8));
}

// 0x8118b0
template <>
String GameCommand<TRIBE_Command_Set_Gather_Point>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Set_Gather_Point *>(command));
}

inline String describeRecord(const TRIBE_Command_Set_Retreat_Point *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("SetRetreatPoint(uId=%d)",
                  (long)*(const int *)(command + 0x4));
}

// 0x8119c0
template <>
String GameCommand<TRIBE_Command_Set_Retreat_Point>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Set_Retreat_Point *>(command));
}

inline String describeRecord(const TRIBE_Command_Special *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("Special(num=%d, tId=%d, action=%d)",
                  (unsigned char)*(const unsigned char *)(command + 0x1),
                  (long)*(const int *)(command + 0x4),
                  (unsigned char)*(const unsigned char *)(command + 0x8));
}

// 0x811a80
template <>
String GameCommand<TRIBE_Command_Special>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Special *>(command));
}

inline String describeRecord(const TRIBE_Command_Town_Bell *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("TownBell(uId=%d, activate=%d)",
                  (long)*(const int *)(command + 0x4),
                  (unsigned char)*(const unsigned char *)(command + 0x8));
}

// 0x811b60
template <>
String GameCommand<TRIBE_Command_Town_Bell>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Town_Bell *>(command));
}

inline String describeRecord(const TRIBE_Command_Trade_Attribute *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("TradeAttr(num=%d, attr=%d)",
                  (unsigned char)*(const unsigned char *)(command + 0x1),
                  (long)*(const int *)(command + 0x4));
}

// 0x811c30
template <>
String GameCommand<TRIBE_Command_Trade_Attribute>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Trade_Attribute *>(command));
}

inline String describeRecord(const TRIBE_Command_Unit_Order *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("UnitOrder(num=%d, x=%.2f, y=%.2f, tId=%d, qId=%d, action=%d, param=%d)",
                  (unsigned char)*(const unsigned char *)(command + 0x1),
                  (float)*(const float *)(command + 0xc),
                  (float)*(const float *)(command + 0x10),
                  (long)*(const int *)(command + 0x4),
                  (int)*(const int *)(command + 0x14),
                  (unsigned char)*(const unsigned char *)(command + 0x8),
                  (unsigned char)*(const unsigned char *)(command + 0x9));
}

// 0x811d00
template <>
String GameCommand<TRIBE_Command_Unit_Order>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Unit_Order *>(command));
}

inline String describeRecord(const TRIBE_Command_Unit_Transform *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("UnitTransform(num=%d, uId=%d, pId=%d, qId=%d)",
                  (unsigned char)*(const unsigned char *)(command + 0x1),
                  (short)*(const short *)(command + 0x4),
                  (unsigned char)*(const unsigned char *)(command + 0x2),
                  (int)*(const int *)(command + 0x8));
}

// 0x811e50
template <>
String GameCommand<TRIBE_Command_Unit_Transform>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Unit_Transform *>(command));
}

inline String describeRecord(const TRIBE_Command_Unload *record)
{
    const char *command = reinterpret_cast<const char *>(record);
    return String("Unload(num=%d, x=%.2f, y=%.2f, flag=%d, unitType=%d)",
                  (unsigned char)*(const unsigned char *)(command + 0x1),
                  (float)*(const float *)(command + 0x4),
                  (float)*(const float *)(command + 0x8),
                  (unsigned char)*(const unsigned char *)(command + 0xc),
                  (int)*(const int *)(command + 0x10));
}

// 0x811f50
template <>
String GameCommand<TRIBE_Command_Unload>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const TRIBE_Command_Unload *>(command));
}

// Set when a desync ends the game (game/basegame.cpp; Game's start clears
// it).
extern int g_endedByDesync;

// The text of a game text's number in the player's language, "" when there
// is none. Inline.
static inline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// 0x80f390
// The game's kinds of command, each made and put in the tree by its number.
TRIBE_Command::TRIBE_Command(BaseWorld *world, CommHandler *comm) : RGE_Command(world, comm)
{
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Make>(100, "TRIBE_COMMAND_MAKE"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Research>(101, "TRIBE_COMMAND_RESEARCH"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Build>(102, "TRIBE_COMMAND_BUILD"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Game>(103, "TRIBE_COMMAND_GAME"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Explore>(104, "TRIBE_COMMAND_EXPLORE"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Build_Wall>(105, "TRIBE_COMMAND_BUILD_WALL"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Cancel_Build>(106, "TRIBE_COMMAND_CANCEL_BUILD"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Attack_Ground>(107, "TRIBE_COMMAND_ATTACK_GROUND"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Give_Attribute>(108, "TRIBE_COMMAND_GIVE_ATTRIBUTE"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Trade_Attribute>(109, "TRIBE_COMMAND_TRADE_ATTRIBUTE"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Repair>(110, "TRIBE_COMMAND_REPAIR"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Unload>(111, "TRIBE_COMMAND_UNLOAD"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Gate>(114, "TRIBE_COMMAND_GATE"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Repair>(115, "TRIBE_COMMAND_FLARE"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Special>(116, "TRIBE_COMMAND_SPECIAL"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Unit_Order>(117, "TRIBE_COMMAND_UNIT_ORDER"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Diplomacy>(118, "TRIBE_COMMAND_DIPLOMACY"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Queue>(119, "TRIBE_COMMAND_QUEUE"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Set_Gather_Point>(120, "TRIBE_COMMAND_SET_GATHER_POINT"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Set_Retreat_Point>(121, "TRIBE_COMMAND_SET_RETREAT_POINT"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Offboard_Trade>(124, "TRIBE_COMMAND_OFFBOARD_TRADE"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Unit_Transform>(125, "TRIBE_COMMAND_UNIT_TRANSFORM"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Drop_Relic>(126, "TRIBE_COMMAND_DROP_RELIC"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Town_Bell>(127, "TRIBE_COMMAND_TOWN_BELL"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Go_Back_To_Work>(128, "TRIBE_COMMAND_GO_BACK_TO_WORK"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Multi_Queue>(129, "TRIBE_COMMAND_MULTI_QUEUE"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Buy_Sell_Attribute>(122, "TRIBE_COMMAND_SELL_COMMODITY"));
    m_commandTypes.Insert(new GameCommand<TRIBE_Command_Buy_Sell_Attribute>(123, "TRIBE_COMMAND_BUY_COMMODITY"));
}

// 0x812060
void TRIBE_Command::sendQueueFarms(WorldPlayerIndexIncludingGaia player, short count)
{
    TRIBE_Command_Game *command = (TRIBE_Command_Game *)calloc(1, sizeof(TRIBE_Command_Game));
    if (command == NULL)
        return;
    command->m_value = count;
    command->m_player = (short)player.m_value;
    command->m_command = 103;
    command->m_kind = 13;
    submit(command, sizeof(TRIBE_Command_Game), player);
}

// 0x8120b0
void TRIBE_Command::sendAISetting(WorldPlayerIndexIncludingGaia player, unsigned char setting, int value)
{
    TRIBE_Command_Game *command = (TRIBE_Command_Game *)calloc(1, sizeof(TRIBE_Command_Game));
    if (command == NULL)
        return;
    command->m_player = (short)player.m_value;
    command->m_extra = value;
    command->m_value = setting;
    command->m_command = 103;
    command->m_kind = 11;
    submit(command, sizeof(TRIBE_Command_Game), player);
}

// 0x812100
void TRIBE_Command::sendAlliedVictory(WorldPlayerIndexIncludingGaia player, unsigned char value)
{
    TRIBE_Command_Game *command = (TRIBE_Command_Game *)calloc(1, sizeof(TRIBE_Command_Game));
    if (command == NULL)
        return;
    command->m_player = (short)player.m_value;
    command->m_value = value;
    command->m_amount = 0.0f;
    command->m_command = 103;
    command->m_kind = 5;
    submit(command, sizeof(TRIBE_Command_Game), player);
}

// 0x812150
void TRIBE_Command::sendAttackGround(RGE_Static_Object **units, short count, float x, float y)
{
    if (units == NULL || count < 1)
        return;
    int size = count * 4 + 0xc;
    TRIBE_Command_Attack_Ground *command = (TRIBE_Command_Attack_Ground *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = units[i] != NULL ? units[i]->m_id : -1;
    command->m_x = x;
    command->m_command = 107;
    command->m_count = (unsigned char)count;
    command->m_y = y;
    submit(command, size,
           units[0] != NULL && units[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(units[0]->m_owner->m_index)
                                                         : g_nullWorldPlayerIndex);
}

// 0x812210
// The record's player is the first unit's (-1 without one); the pending
// debit is its player's.
void TRIBE_Command::sendPlaceBuilding(RGE_Static_Object **units, short count, short master, float x, float y, char unk)
{
    if (units == NULL || count < 1)
        return;
    int size = count * 4 + 0x18;
    TRIBE_Command_Build *command = (TRIBE_Command_Build *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = units[i] != NULL ? units[i]->m_id : -1;
    command->m_command = 102;
    command->m_count = (unsigned char)count;
    command->m_player = (unsigned char)(units[0] != NULL ? units[0]->m_owner->m_index : -1);
    command->m_x = x;
    command->m_master = master;
    command->m_y = y;
    command->m_uniqueBuildId = -1;
    command->m_frame = unk;
    if (submit(command, size,
               units[0] != NULL && units[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(units[0]->m_owner->m_index)
                                                             : g_nullWorldPlayerIndex)
        && units[0] != NULL)
        static_cast<WorldPlayer *>(units[0]->m_owner)->addPendingDebit(master, 0);
}

// 0x812310
void TRIBE_Command::sendBuild(WorldPlayerIndexIncludingGaia player, int *units, int count, short master, float x,
                              float y, int uniqueBuildId)
{
    if (units == NULL || count < 1)
        return;
    int size = count * 4 + 0x18;
    TRIBE_Command_Build *command = (TRIBE_Command_Build *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = units[i];
    command->m_x = x;
    command->m_count = (unsigned char)count;
    command->m_command = 102;
    command->m_master = master;
    command->m_y = y;
    command->m_uniqueBuildId = uniqueBuildId;
    command->m_player = (unsigned char)player.m_value;
    if (submit(command, size, player))
        m_world->m_players[player.m_value]->addPendingDebit(master, 0);
}

// 0x812530
void TRIBE_Command::sendBuildWall(WorldPlayerIndexIncludingGaia player, int *units, int count, short master, int x1,
                                  int y1, int x2, int y2, int unk)
{
    if (units == NULL || count <= 0)
        return;
    int size = count * 4 + 0x14;
    TRIBE_Command_Build_Wall *command = (TRIBE_Command_Build_Wall *)calloc(1, size);
    if (command == NULL)
        return;
    int *ids = command->m_units;
    for (int i = 0; i < count; i++)
        ids[i] = units[i];
    int left = x1 >= 0 ? x1 : 0;
    int top = y1 >= 0 ? y1 : 0;
    int right = x2 >= 0 ? x2 : 0;
    int bottom = y2 >= 0 ? y2 : 0;
    if (left > 480)
        left = 480;
    if (top > 480)
        top = 480;
    if (right > 480)
        right = 480;
    if (bottom > 480)
        bottom = 480;
    command->m_count = (unsigned char)count;
    command->m_command = 105;
    command->m_player = (unsigned char)player.m_value;
    command->m_y2 = (unsigned short)bottom;
    command->m_master = master;
    command->m_x2 = (unsigned short)right;
    command->m_x1 = (unsigned short)left;
    command->m_y1 = (unsigned short)top;
    command->m_uniqueBuildId = unk;
    submit(command, size, player);
}

// 0x8123e0
// The ends are kept on the map (0 to 480); the record's player is the
// first unit's (-1 without one), and the number passed on to each segment
// is -1.
void TRIBE_Command::sendPlaceWall(RGE_Static_Object **units, short count, short master, int x1, int y1, int x2,
                                 int y2)
{
    if (units == NULL || count < 1)
        return;
    int size = count * 4 + 0x14;
    TRIBE_Command_Build_Wall *command = (TRIBE_Command_Build_Wall *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = units[i] != NULL ? units[i]->m_id : -1;
    command->m_command = 105;
    int left = x1 >= 0 ? x1 : 0;
    int top = y1 >= 0 ? y1 : 0;
    int right = x2 >= 0 ? x2 : 0;
    int bottom = y2 >= 0 ? y2 : 0;
    if (left > 480)
        left = 480;
    if (top > 480)
        top = 480;
    if (right > 480)
        right = 480;
    if (bottom > 480)
        bottom = 480;
    command->m_count = (unsigned char)count;
    command->m_player = (unsigned char)(units[0] != NULL ? units[0]->m_owner->m_index : -1);
    command->m_master = master;
    command->m_x1 = (unsigned short)left;
    command->m_y2 = (unsigned short)bottom;
    command->m_y1 = (unsigned short)top;
    command->m_x2 = (unsigned short)right;
    command->m_uniqueBuildId = -1;
    submit(command, size,
           units[0] != NULL && units[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(units[0]->m_owner->m_index)
                                                         : g_nullWorldPlayerIndex);
}

// 0x812620
void TRIBE_Command::buy(WorldPlayerIndexIncludingGaia player, unsigned char attribute, unsigned char amount, int market)
{
    TRIBE_Command_Buy_Sell_Attribute *command =
        (TRIBE_Command_Buy_Sell_Attribute *)calloc(1, sizeof(TRIBE_Command_Buy_Sell_Attribute));
    if (command == NULL)
        return;
    command->m_command = 123;
    command->m_player = (unsigned char)player.m_value;
    command->m_amount = amount;
    command->m_attribute = attribute;
    command->m_market = market;
    submit(command, sizeof(TRIBE_Command_Buy_Sell_Attribute), player);
}

// 0x812670
void TRIBE_Command::cancelBuild(RGE_Static_Object *object)
{
    TRIBE_Command_Cancel_Build *command = (TRIBE_Command_Cancel_Build *)calloc(1, sizeof(TRIBE_Command_Cancel_Build));
    if (command == NULL)
        return;
    command->m_command = 106;
    command->m_building = object->m_id;
    command->m_player = object->m_owner->m_index;
    if (object->m_owner == NULL)
        submit(command, sizeof(TRIBE_Command_Cancel_Build), g_nullWorldPlayerIndex);
    else
        submit(command, sizeof(TRIBE_Command_Cancel_Build), WorldPlayerIndexIncludingGaia(object->m_owner->m_index));
}

// 0x8126e0
void TRIBE_Command::sendCheat(WorldPlayerIndexIncludingGaia player, short cheat)
{
    TRIBE_Command_Game *command = (TRIBE_Command_Game *)calloc(1, sizeof(TRIBE_Command_Game));
    if (command == NULL)
        return;
    command->m_value = cheat;
    command->m_player = (short)player.m_value;
    command->m_command = 103;
    command->m_kind = 6;
    submit(command, sizeof(TRIBE_Command_Game), player);
}

// 0x812730
// From its owner (none without one).
void TRIBE_Command::sendDropRelic(RGE_Static_Object *object)
{
    if (object == NULL)
        return;
    TRIBE_Command_Drop_Relic *command = (TRIBE_Command_Drop_Relic *)calloc(1, sizeof(TRIBE_Command_Drop_Relic));
    if (command == NULL)
        return;
    command->m_command = 126;
    command->m_unit = object->m_id;
    if (object->m_owner == NULL)
        submit(command, sizeof(TRIBE_Command_Drop_Relic), g_nullWorldPlayerIndex);
    else
        submit(command, sizeof(TRIBE_Command_Drop_Relic), WorldPlayerIndexIncludingGaia(object->m_owner->m_index));
}

// 0x8127a0
// The flare is seen by the world player of each comm player (1 to 8) the
// chat's first map sends to.
// 0.935: the nine flags cleared by a pointer loop
// ending at `!=`, which the executable expands into rep stos, and the
// players counted with an int; the calls and stores follow the
// executable's, the frame keeps `this` and the object in other slots.
void TRIBE_Command::sendFlare(WorldPlayerIndexIncludingGaia player, CommPlayerIndexIncludingGaia from, int object,
                                 float x, float y)
{
    TRIBE_Command_Flare *command = (TRIBE_Command_Flare *)calloc(1, sizeof(TRIBE_Command_Flare));
    if (command == NULL)
        return;
    command->m_x = x;
    command->m_command = 115;
    command->m_object = object;
    command->m_y = y;
    command->m_player = (unsigned char)player.m_value;
    command->m_commPlayer = (unsigned char)from.m_value;
    for (bool *seen = command->m_seenBy; seen != command->m_seenBy + 9; seen++)
        *seen = false;
    for (int i = 1; i < 9; i++) {
        if (g_chat->getDestination(CommPlayerIndexIncludingGaia(i))) {
            WorldPlayer *seer = g_commPlayers.m_players.m_items[i - 1].getWorldPlayer();
            if (seer != NULL)
                command->m_seenBy[seer->m_index] = true;
        }
    }
    RGE_Static_Object *at = m_world->getObject(object);
    submit(command, sizeof(TRIBE_Command_Flare),
           at != NULL && at->m_owner != NULL ? WorldPlayerIndexIncludingGaia(at->m_owner->m_index) : g_nullWorldPlayerIndex);
}

// 0x8128a0
// The record's player is this computer's comm player, the command's the
// player given. The comm handler is g_commHandler (0xaeefb8), as the
// executable reads it here, not the command's own (+0x28e0, the same
// object; argsrcscan.py).
void TRIBE_Command::sendGameSpeed(WorldPlayerIndexIncludingGaia player, float speed)
{
    TRIBE_Command_Game *command = (TRIBE_Command_Game *)calloc(1, sizeof(TRIBE_Command_Game));
    if (command == NULL)
        return;
    command->m_player = (short)g_commHandler->getLocalPlayerNumber().m_value;
    command->m_amount = speed;
    command->m_command = 103;
    command->m_kind = 1;
    submit(command, sizeof(TRIBE_Command_Game), player);
}

// 0x812900
// From the gate's owner (none without one or the gate).
void TRIBE_Command::sendToggleGate(int object)
{
    TRIBE_Command_Gate *command = (TRIBE_Command_Gate *)calloc(1, sizeof(TRIBE_Command_Gate));
    if (command == NULL)
        return;
    command->m_command = 114;
    command->m_gate = object;
    RGE_Static_Object *gate = m_world->getObject(object);
    if (gate != NULL && gate->m_owner != NULL)
        submit(command, sizeof(TRIBE_Command_Gate), WorldPlayerIndexIncludingGaia(gate->m_owner->m_index));
    else
        submit(command, sizeof(TRIBE_Command_Gate), g_nullWorldPlayerIndex);
}

// 0x812970
// The player is a typed index passed by value, as RGE_Command::giveAttribute
// (command.cpp).
void TRIBE_Command::giveAttribute(WorldPlayerIndexIncludingGaia player, char toPlayer, char attribute, float amount, float fee)
{
    TRIBE_Command_Give_Attribute *command =
        (TRIBE_Command_Give_Attribute *)calloc(1, sizeof(TRIBE_Command_Give_Attribute));
    command->m_command = 108;
    command->m_player = (char)player.m_value;
    command->m_toPlayer = toPlayer;
    command->m_amount = amount;
    command->m_attribute = attribute;
    command->m_fee = fee;
    submit(command, sizeof(TRIBE_Command_Give_Attribute), player);
}

// 0x8129d0
void TRIBE_Command::sendGoBackToWork(RGE_Static_Object *unit)
{
    if (unit == NULL)
        return;
    TRIBE_Command_Go_Back_To_Work *command =
        (TRIBE_Command_Go_Back_To_Work *)calloc(1, sizeof(TRIBE_Command_Go_Back_To_Work));
    if (command == NULL)
        return;
    command->m_command = 128;
    command->m_unit = unit->m_id;
    if (unit->m_owner == NULL) {
        submit(command, sizeof(TRIBE_Command_Go_Back_To_Work), g_nullWorldPlayerIndex);
        return;
    }
    submit(command, sizeof(TRIBE_Command_Go_Back_To_Work), WorldPlayerIndexIncludingGaia(unit->m_owner->m_index));
}

// 0x812a40
void TRIBE_Command::sendTrain(WorldPlayerIndexIncludingGaia player, int building, short master, int unk)
{
    if (building < 0)
        return;
    TRIBE_Command_Make *command = (TRIBE_Command_Make *)calloc(1, sizeof(TRIBE_Command_Make));
    if (command == NULL)
        return;
    command->m_building = building;
    command->m_player = (unsigned char)player.m_value;
    command->m_command = 100;
    command->m_master = master;
    command->m_uniqueId = unk;
    if (submit(command, sizeof(TRIBE_Command_Make), player))
        m_world->m_players[player.m_value]->addPendingDebit(master, 0);
}

// 0x812ab0
// The buildings by their numbers (-1 for none).
// The numbers are copied through a pointer to the record's array taken
// first, which gives the executable's loop (a pointer and a count run down).
void TRIBE_Command::sendMultiQueue(WorldPlayerIndexIncludingGaia player, RGE_Static_Object **buildings,
                                 short buildingMaster, short buildingCount, short master, short count)
{
    int buildingTotal = buildingCount;
    int size = buildingTotal * 4 + 10;
    TRIBE_Command_Multi_Queue *command = (TRIBE_Command_Multi_Queue *)calloc(1, size);
    if (command == NULL)
        return;
    command->m_command = 129;
    command->m_master = master;
    command->m_player = (unsigned char)player.m_value;
    command->m_count = count;
    command->m_buildingMaster = buildingMaster;
    command->m_buildingCount = buildingCount;
    int *ids = command->m_buildings;
    for (int i = 0; i < buildingTotal; i++)
        ids[i] = buildings[i] != NULL ? buildings[i]->m_id : -1;
    submit(command, size, player);
}

// 0x812b50
void TRIBE_Command::sendProdQueueOn(WorldPlayerIndexIncludingGaia player, unsigned char value)
{
    TRIBE_Command_Game *command = (TRIBE_Command_Game *)calloc(1, sizeof(TRIBE_Command_Game));
    if (command == NULL)
        return;
    command->m_player = (short)player.m_value;
    command->m_value = value;
    command->m_amount = 0.0f;
    command->m_extra = 0;
    command->m_command = 103;
    command->m_kind = 9;
    submit(command, sizeof(TRIBE_Command_Game), player);
}

// 0x812bb0
// A game command (103) of the kind 4: with cheats on, the game's +0x5d8
// becomes m_player, here a flag rather than a player.
void TRIBE_Command::sendGameFlag(WorldPlayerIndexIncludingGaia player, short flag)
{
    TRIBE_Command_Game *command = (TRIBE_Command_Game *)calloc(1, sizeof(TRIBE_Command_Game));
    if (command == NULL)
        return;
    command->m_player = flag;
    command->m_command = 103;
    command->m_kind = 4;
    submit(command, sizeof(TRIBE_Command_Game), player);
}

// 0x812bf0
// Not while the world's +0x8 is set.
void TRIBE_Command::sendDiplomacy(WorldPlayerIndexIncludingGaia player, short other, short stance)
{
    if (m_world->m_allianceLocked != 0)
        return;
    TRIBE_Command_Game *command = (TRIBE_Command_Game *)calloc(1, sizeof(TRIBE_Command_Game));
    if (command == NULL)
        return;
    command->m_player = (short)player.m_value;
    command->m_extra = stance;
    command->m_value = other;
    command->m_command = 103;
    command->m_amount = (float)stance;
    command->m_kind = 0;
    submit(command, sizeof(TRIBE_Command_Game), player);
}

// 0x812c60
void TRIBE_Command::sendUnqueueFarms(WorldPlayerIndexIncludingGaia player, short count)
{
    TRIBE_Command_Game *command = (TRIBE_Command_Game *)calloc(1, sizeof(TRIBE_Command_Game));
    if (command == NULL)
        return;
    command->m_value = count;
    command->m_player = (short)player.m_value;
    command->m_command = 103;
    command->m_kind = 14;
    submit(command, sizeof(TRIBE_Command_Game), player);
}

// 0x812cb0
void TRIBE_Command::sendRepair(RGE_Static_Object **units, short count, RGE_Static_Object *target)
{
    int size = count * 4 + 8;
    if (units == NULL || count < 1)
        return;
    TRIBE_Command_Repair *command = (TRIBE_Command_Repair *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = units[i] != NULL ? units[i]->m_id : -1;
    command->m_target = target->m_id;
    command->m_command = 110;
    command->m_count = (unsigned char)count;
    submit(command, size,
           units[0] != NULL && units[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(units[0]->m_owner->m_index)
                                                         : g_nullWorldPlayerIndex);
}

// 0x812d60
void TRIBE_Command::researchAt(RGE_Static_Object *building, int tech)
{
    if (building == NULL)
        return;
    TRIBE_Command_Research *command = (TRIBE_Command_Research *)calloc(1, sizeof(TRIBE_Command_Research));
    if (command == NULL)
        return;
    command->m_building = building->m_id;
    command->m_player = (unsigned char)building->m_owner->m_index;
    command->m_command = 101;
    command->m_tech = (short)tech;
    command->m_uniqueId = -1;
    if (submit(command, sizeof(TRIBE_Command_Research), WorldPlayerIndexIncludingGaia(building->m_owner->m_index)))
        static_cast<WorldPlayer *>(building->m_owner)->addPendingDebit((short)tech, 1);
}

// 0x812de0
void TRIBE_Command::sendResearch(WorldPlayerIndexIncludingGaia player, int building, short tech, int unk)
{
    if (building < 0)
        return;
    TRIBE_Command_Research *command = (TRIBE_Command_Research *)calloc(1, sizeof(TRIBE_Command_Research));
    if (command == NULL)
        return;
    command->m_building = building;
    command->m_player = (unsigned char)player.m_value;
    command->m_command = 101;
    command->m_tech = tech;
    command->m_uniqueId = unk;
    if (submit(command, sizeof(TRIBE_Command_Research), player))
        m_world->m_players[player.m_value]->addPendingDebit(tech, 1);
}

// 0x812e50
// The game command of kind 8 (out of sync), which every computer executes
// (each player's state compared with the value, the game saved and lost):
// sent by the host five seconds after the comm handler's message 0x17a7,
// with its value; the record's player is left 0.
void RGE_Command::sendOutOfSync(WorldPlayerIndexIncludingGaia player, int value)
{
    TRIBE_Command_Game *command = (TRIBE_Command_Game *)calloc(1, sizeof(TRIBE_Command_Game));
    if (command != NULL) {
        command->m_extra = value;
        command->m_command = 103;
        command->m_kind = 8;
        submit(command, sizeof(TRIBE_Command_Game), player);
    }
}

// 0x812e90
void TRIBE_Command::sell(WorldPlayerIndexIncludingGaia player, unsigned char attribute, unsigned char amount,
                         int market)
{
    TRIBE_Command_Buy_Sell_Attribute *command =
        (TRIBE_Command_Buy_Sell_Attribute *)calloc(1, sizeof(TRIBE_Command_Buy_Sell_Attribute));
    if (command == NULL)
        return;
    command->m_command = 122;
    command->m_player = (unsigned char)player.m_value;
    command->m_amount = amount;
    command->m_attribute = attribute;
    command->m_market = market;
    submit(command, sizeof(TRIBE_Command_Buy_Sell_Attribute), player);
}

// 0x812ee0
// The target's master is looked up again in the world (-1 for none); the
// record goes from the first building's player.
void TRIBE_Command::sendSetGatherPoint(RGE_Static_Object **objects, short count, int target, float x, float y)
{
    int size = count * 4 + 0x14;
    if (objects == NULL || count < 1)
        return;
    TRIBE_Command_Set_Gather_Point *command = (TRIBE_Command_Set_Gather_Point *)calloc(1, size);
    int *building = command->m_buildings;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        building[i] = objects[i] != NULL ? objects[i]->m_id : -1;
    command->m_x = x;
    command->m_command = 120;
    command->m_count = (unsigned char)count;
    command->m_target = target;
    command->m_y = y;
    RGE_Static_Object *object = m_world->getObject(target);
    command->m_targetMaster = object != NULL ? object->m_master->m_id : -1;
    submit(command, size,
           objects[0] != NULL && objects[0]->m_owner != NULL
               ? WorldPlayerIndexIncludingGaia(objects[0]->m_owner->m_index)
               : g_nullWorldPlayerIndex);
}

// 0x812fc0
void TRIBE_Command::sendSetRetreatPoint(int object)
{
    TRIBE_Command_Set_Retreat_Point *command =
        (TRIBE_Command_Set_Retreat_Point *)calloc(1, sizeof(TRIBE_Command_Set_Retreat_Point));
    if (command == NULL)
        return;
    command->m_command = 121;
    command->m_object = object;
    // The world's lookup itself, not the command's (which answers NULL for
    // -1): callscan.
    RGE_Static_Object *found = m_world->getObject(object);
    if (found != NULL && found->m_owner != NULL) {
        submit(command, sizeof(TRIBE_Command_Set_Retreat_Point), WorldPlayerIndexIncludingGaia(found->m_owner->m_index));
        return;
    }
    submit(command, sizeof(TRIBE_Command_Set_Retreat_Point), g_nullWorldPlayerIndex);
}

// 0x813030
void TRIBE_Command::sendSpecial(RGE_Static_Object **units, short count, RGE_Static_Object *target, unsigned char kind)
{
    int size = count * 4 + 0xc;
    if (units == NULL || count < 1)
        return;
    TRIBE_Command_Special *command = (TRIBE_Command_Special *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = units[i] != NULL ? units[i]->m_id : -1;
    command->m_target = target->m_id;
    command->m_command = 116;
    command->m_count = (unsigned char)count;
    command->m_kind = kind;
    submit(command, size,
           units[0] != NULL && units[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(units[0]->m_owner->m_index)
                                                         : g_nullWorldPlayerIndex);
}

// 0x8130e0
// The record's kind and number are stored as one word.
void TRIBE_Command::sendBuySpies(WorldPlayerIndexIncludingGaia player)
{
    TRIBE_Command_Game *command = (TRIBE_Command_Game *)calloc(1, sizeof(TRIBE_Command_Game));
    if (command == NULL)
        return;
    command->m_player = (short)player.m_value;
    command->m_command = 103;
    command->m_kind = 10;
    if (submit(command, sizeof(TRIBE_Command_Game), player))
        m_world->m_players[player.m_value]->addPendingDebitAmount(3, 400.0f);
}

// 0x813140
void TRIBE_Command::sendTownBell(RGE_Static_Object *building, char ring)
{
    if (building == NULL)
        return;
    TRIBE_Command_Town_Bell *command = (TRIBE_Command_Town_Bell *)calloc(1, sizeof(TRIBE_Command_Town_Bell));
    if (command == NULL)
        return;
    command->m_command = 127;
    command->m_building = building->m_id;
    command->m_ring = ring;
    if (building->m_owner == NULL) {
        submit(command, sizeof(TRIBE_Command_Town_Bell), g_nullWorldPlayerIndex);
        return;
    }
    submit(command, sizeof(TRIBE_Command_Town_Bell), WorldPlayerIndexIncludingGaia(building->m_owner->m_index));
}

// 0x8131b0
// The record is one unit long; the executable tests its unit's place too.
void TRIBE_Command::setTradeAttribute(int unit, WorldPlayerIndexIncludingGaia player, int attribute)
{
    TRIBE_Command_Trade_Attribute *command =
        (TRIBE_Command_Trade_Attribute *)calloc(1, sizeof(TRIBE_Command_Trade_Attribute));
    if (command == NULL)
        return;
    int *units = command->m_units;
    if (units == NULL)
        return;
    units[0] = unit;
    command->m_command = 109;
    command->m_count = 1;
    command->m_attribute = attribute;
    submit(command, sizeof(TRIBE_Command_Trade_Attribute), player);
}

// 0x813200
void TRIBE_Command::sendTradeAttribute(RGE_Static_Object **units, short count, int attribute)
{
    if (units == NULL || count < 1)
        return;
    int size = count * 4 + 8;
    TRIBE_Command_Trade_Attribute *command = (TRIBE_Command_Trade_Attribute *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = units[i] != NULL ? units[i]->m_id : -1;
    command->m_command = 109;
    command->m_count = (unsigned char)count;
    command->m_attribute = attribute;
    submit(command, size,
           units[0] != NULL && units[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(units[0]->m_owner->m_index)
                                                         : g_nullWorldPlayerIndex);
}

// 0x8132b0
void TRIBE_Command::sendUnitOrder(RGE_Static_Object **objects, short count, char kind, char argument,
                                 RGE_Static_Object *target, float x, float y, int uniqueId)
{
    int size = count * 4 + 0x18;
    if (objects == NULL || count < 1)
        return;
    TRIBE_Command_Unit_Order *command = (TRIBE_Command_Unit_Order *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = objects[i] != NULL ? objects[i]->m_id : -1;
    command->m_order = kind;
    command->m_command = 117;
    command->m_count = (unsigned char)count;
    command->m_target = target != NULL ? target->m_id : -1;
    command->m_x = x;
    command->m_argument = argument;
    command->m_y = y;
    command->m_uniqueId = uniqueId;
    submit(command, size,
           objects[0] != NULL && objects[0]->m_owner != NULL
               ? WorldPlayerIndexIncludingGaia(objects[0]->m_owner->m_index)
               : g_nullWorldPlayerIndex);
}

// 0x813390
// The record's player is the first object's (the default player without
// one or without an owner).
void TRIBE_Command::sendUnload(RGE_Static_Object **objects, short count, float x, float y, char which, int argument)
{
    if (objects == NULL || count < 1)
        return;
    int size = count * 4 + 0x14;
    TRIBE_Command_Unload *command = (TRIBE_Command_Unload *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = objects[i] != NULL ? objects[i]->m_id : -1;
    command->m_x = x;
    command->m_which = which;
    command->m_command = 111;
    command->m_count = (unsigned char)count;
    command->m_y = y;
    command->m_argument = argument;
    submit(command, size,
           objects[0] != NULL && objects[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(objects[0]->m_owner->m_index)
                                                             : g_nullWorldPlayerIndex);
}

// 0x813460
void TRIBE_Command::execute(void *command)
{
    unsigned char kind = *(unsigned char *)command;
    m_commandTypes.logCommand(kind, command, 6, g_commHandler->m_turn);
    switch (kind) {
    case 4:
        executeCreate((RGE_Command_Create *)command);
        return;
    default:
        RGE_Command::execute(command);
        return;
    case 100:
        executeMake((TRIBE_Command_Make *)command);
        return;
    case 101:
        executeResearch((TRIBE_Command_Research *)command);
        return;
    case 102:
        executeBuild((TRIBE_Command_Build *)command);
        return;
    case 103:
        executeGame((TRIBE_Command_Game *)command);
        return;
    case 104:
        executeExplore((TRIBE_Command_Explore *)command);
        return;
    case 105:
        executeBuildWall((TRIBE_Command_Build_Wall *)command);
        return;
    case 106:
        executeCancelBuild((TRIBE_Command_Cancel_Build *)command);
        return;
    case 107:
        executeAttackGround((TRIBE_Command_Attack_Ground *)command);
        return;
    case 108:
        executeGiveAttribute((TRIBE_Command_Give_Attribute *)command);
        return;
    case 109:
        executeTradeAttribute((TRIBE_Command_Trade_Attribute *)command);
        return;
    case 110:
        executeRepair((TRIBE_Command_Repair *)command);
        return;
    case 111:
        executeUnload((TRIBE_Command_Unload *)command);
        return;
    case 114:
        executeGate((TRIBE_Command_Gate *)command);
        return;
    case 115:
        executeFlare((TRIBE_Command_Flare *)command);
        return;
    case 116:
        executeSpecial((TRIBE_Command_Special *)command);
        return;
    case 117:
        executeUnitOrder((TRIBE_Command_Unit_Order *)command);
        return;
    case 118:
        executeDiplomacy((TRIBE_Command_Diplomacy *)command);
        return;
    case 119:
        executeQueue((TRIBE_Command_Queue *)command);
        return;
    case 120:
        executeSetGatherPoint((TRIBE_Command_Set_Gather_Point *)command);
        return;
    case 121:
        executeSetRetreatPoint((TRIBE_Command_Set_Retreat_Point *)command);
        return;
    case 122:
        executeSell((TRIBE_Command_Buy_Sell_Attribute *)command);
        return;
    case 123:
        executeBuy((TRIBE_Command_Buy_Sell_Attribute *)command);
        return;
    case 124:
        executeOffboardTrade((TRIBE_Command_Offboard_Trade *)command);
        return;
    case 125:
        executeUnitTransform((TRIBE_Command_Unit_Transform *)command);
        return;
    case 126:
        executeDropRelic((TRIBE_Command_Drop_Relic *)command);
        return;
    case 127:
        executeTownBell((TRIBE_Command_Town_Bell *)command);
        return;
    case 128:
        executeGoBackToWork((TRIBE_Command_Go_Back_To_Work *)command);
        return;
    case 129:
        executeMultiQueue((TRIBE_Command_Multi_Queue *)command);
        return;
    }
}

// 0x813770
// The units that can attack the ground (a trebuchet, class 54, when it is
// not packed, task 0x7d; and five masters) attack it at the place, at the
// land's height there.
void TRIBE_Command::executeAttackGround(TRIBE_Command_Attack_Ground *command)
{
    int *units = command->m_units;
    int count = command->m_count;
    float z = m_world->m_map->getHeight(command->m_x, command->m_y, 0);
    for (; count != 0; count--, units++) {
        RGE_Static_Object *unit = getObject(*units);
        if (unit != NULL) {
            if (unit->m_master->m_objectClass != 0x36) {
                short id = unit->m_master->m_id;
                if (id != 0x118 && id != 0x226 && id != 0x24c && id != 0x24 && id != 0xec)
                    continue;
            } else {
                short task;
                short percent;
                short itemId;
                ((TRIBE_Combat_Object *)unit)->getCurrentActivity(&task, &itemId, &percent, 0, 0);
                if (task == 0x7d)
                    continue;
            }
            unit->attackGround(command->m_x, command->m_y, z, 1);
        }
    }
}

// 0x8138a0
// A farm on a bog or a rice field's terrain is the master 0x4a3 instead. The
// player (but Gaia) counts the command. A computer player may place the
// building with no builder (-1 first); otherwise one of the units must be
// free. A building that is the head of another is that one. A town centre
// the player may not build (it has one) and a building that cannot stand
// there or that the player cannot have are told to the player (its slot
// 90, with the first unit). Otherwise the building is made, a race for a
// wonder (mode 11) takes its first town centre's master as built, and each
// free unit is sent to build it.
void TRIBE_Command::executeBuild(TRIBE_Command_Build *command)
{
    if (command->m_master == 0x32) {
        Terrain *terrain =
            g_terrains[m_world->m_map->m_tileRows[(int)command->m_y][(int)command->m_x].m_terrain].pointer;
        if (terrain->isBog() || terrain->isRiceFarm())
            command->m_master = 0x4a3;
    }
    if (command->m_player != 0)
        m_world->m_players[command->m_player]->releasePendingDebit(command->m_master, 0);
    int *units = command->m_units;
    unsigned int count = command->m_count;
    WorldPlayer *player = m_world->m_players[command->m_player].get();
    if (player == NULL || command->m_master == -1)
        return;
    TRIBE_Master_Building_Object *master =
        (TRIBE_Master_Building_Object *)player->m_masterObjects[command->m_master];
    if (master == NULL)
        return;
    if (player->isComputer() && units[0] == -1) {
        count = 0;
    } else if (count != 0) {
        int i = 0;
        const int *candidate = units;
        for (; i < (int)count; i++, candidate++) {
            RGE_Static_Object *unit = getObject(*candidate);
            if (unit != NULL && unit->isInFormation() == 0)
                break;
        }
        if (i >= (int)count)
            return;
    }
    if (master->m_headUnit != -1) {
        master = (TRIBE_Master_Building_Object *)player->m_masterObjects[master->m_headUnit];
        if (master == NULL)
            return;
    }
    if ((master->m_id == 0x26d || master->m_id == 0x6d) && !master->m_available
        && (player->m_masterCounts[0x26d] > 0 || player->m_masterCounts[0x6d] > 0)) {
        if (count != 0) {
            RGE_Static_Object *unit = getObject(units[0]);
            if (unit != NULL)
                player->buildFailed(-1, -1, command->m_master, command->m_x, command->m_y, command->m_uniqueBuildId,
                                 unit->m_id);
        }
        return;
    }
    int obstacle;
    char blocked = master->checkPlacement(player, command->m_x, command->m_y, &obstacle, 1, 1, 1, 1, 1, 1, 0, 0);
    if (blocked) {
        if (count != 0) {
            RGE_Static_Object *unit = getObject(units[0]);
            if (unit != NULL)
                player->buildFailed((unsigned char)blocked, obstacle, command->m_master, command->m_x, command->m_y,
                                 command->m_uniqueBuildId, unit->m_id);
        }
        return;
    }
    if (!player->payMasterCost(master->m_id, 1.0f, 0)) {
        if (count != 0) {
            RGE_Static_Object *unit = getObject(units[0]);
            if (unit != NULL)
                player->buildFailed(0, obstacle, command->m_master, command->m_x, command->m_y,
                                 command->m_uniqueBuildId, unit->m_id);
        }
        return;
    }
    RGE_Static_Object *building =
        master->make_new_building(player, command->m_x, command->m_y, 0.0f, command->m_uniqueBuildId);
    if (building != NULL) {
        bool wonderRace = g_game->getGameOptions().pointer->mGameMode == 11 && !player->m_suddenDeathCanBeEliminated;
        if (wonderRace && building->m_master->m_id == 0x26d)
            player->m_masterObjects[0x26d]->m_disabled = 1;
        ((TRIBE_Building_Object *)building)->unk_0x254 = command->m_frame;
        followCommandOfUnits(units, count, building->m_id, -1.0f, -1.0f);
    }
    for (; count != 0; count--, units++) {
        RGE_Static_Object *unit = getObject(*units);
        if (unit != NULL && unit->isInFormation() == 0) {
            unit->clearNumbers();
            unit->interactWith(building, command->m_x, command->m_y, 0);
        }
    }
}

// 0x813d30
// 0.817 with the builders' test `>= segmentCount`
// first (ifflip).
// The builders follow the command to the wall's first tile. A computer
// player may lay the wall with no builder (-1 first); otherwise at least
// one of the units must still be in the world. The wall is laid in one line
// (a single tile, a row, a column or a diagonal), or in two: along x or y
// first, the longer way, then to the other end. The builders are shared out
// over the segments: in turn when there are no more of them than segments
// (the first at the first end, the second at the last, the others spread
// between), else each at the segment of its turn.
// Besides: the calls, tests and their order follow the executable; neither
// has a stack cookie, but
// the executable's frame is 0x10 bytes larger, with `this`, the counts and
// the segments' count in other slots, and the line cases' blocks are laid
// out in another order.
// 0.826 with the builders' and segments' counts declared
// first (declup; constant-initialised, no earlier use of either name).
void TRIBE_Command::executeBuildWall(TRIBE_Command_Build_Wall *command)
{
    int builders = 0;
    int segmentCount = 0;
    int *units = command->m_units;
    unsigned int count = command->m_count;
    followCommandOfUnits(units, count, -1, (float)command->m_x1, (float)command->m_y1);
    WorldPlayer *player = m_world->m_players[command->m_player].get();
    if (player == NULL || command->m_master == -1)
        return;
    TRIBE_Master_Building_Object *master =
        (TRIBE_Master_Building_Object *)player->m_masterObjects[command->m_master];
    if (master == NULL)
        return;
    if (player->isComputer() && units[0] == -1)
        count = 0;
    for (unsigned int left = count, *unit = (unsigned int *)units; left != 0; left--, unit++) {
        if (getObject(*unit) != NULL)
            builders++;
    }
    if (!player->isComputer() && builders == 0)
        return;
    int width = abs(command->m_x2 - command->m_x1) + 1;
    int height = abs(command->m_y2 - command->m_y1) + 1;
    RGE_Static_Object **segments = new RGE_Static_Object *[width + height + 8];
    unsigned short fromX;
    unsigned short fromY;
    int fromStart;
    int fromEnd;
    int single;
    if (width == 1 && height == 1) {
        fromX = command->m_x1;
        fromY = command->m_y1;
        fromStart = 0;
        fromEnd = 0;
        single = 1;
    } else if (width == 1 || height == 1 || width == height) {
        fromY = command->m_y1;
        fromStart = 1;
        fromX = command->m_x1;
        fromEnd = 1;
        single = 0;
    } else if (width < height) {
        buildWallLine(player, master, command->m_uniqueBuildId, command->m_x1, command->m_y1, command->m_x1, command->m_y2,
                     segments, &segmentCount, 1, 0, 0);
        fromY = command->m_y2;
        fromStart = 0;
        fromX = command->m_x1;
        fromEnd = 1;
        single = 0;
    } else if (width > height) {
        buildWallLine(player, master, command->m_uniqueBuildId, command->m_x1, command->m_y1, command->m_x2, command->m_y1,
                     segments, &segmentCount, 1, 0, 0);
        fromY = command->m_y1;
        fromX = command->m_x2;
        fromStart = 0;
        fromEnd = 1;
        single = 0;
    } else {
        goto done;
    }
    buildWallLine(player, master, command->m_uniqueBuildId, fromX, fromY, command->m_x2, command->m_y2, segments,
                 &segmentCount, fromStart, fromEnd, single);
    if (segmentCount > 0 && builders > 0) {
        int turn = 0;
        for (; count != 0; count--, units++) {
            RGE_Static_Object *unit = getObject(*units);
            if (unit != NULL) {
                RGE_Static_Object *segment;
                if (builders >= segmentCount) {
                    segment = segments[turn % segmentCount];
                } else {
                    segment = NULL;
                    if (turn == 0)
                        segment = segments[0];
                    else if (turn == 1)
                        segment = segments[segmentCount - 1];
                    else if (turn > 1)
                        segment = segments[(int)((float)(segmentCount - 2) / (float)(builders - 1)
                                                 * (float)(turn - 1)) + 1];
                }
                unit->clearNumbers();
                unit->interactWith(segment, segment->m_x, segment->m_y, 0);
                turn++;
            }
        }
    }
done:
    if (segments != NULL)
        delete[] segments;
}

// 0x814080
// The player buys at the market.
void TRIBE_Command::executeBuy(TRIBE_Command_Buy_Sell_Attribute *command)
{
    WorldPlayer *player = m_world->m_players[command->m_player].get();
    if (player != NULL) {
        followCommand(command->m_market, -1, -1.0f, -1.0f);
        player->buyResource(command->m_attribute, command->m_amount);
    }
}

// 0x8140d0
// A building of the owner the command names, of a combat class or later
// (0x46), is cancelled through its slot 220.
void TRIBE_Command::executeCancelBuild(TRIBE_Command_Cancel_Build *command)
{
    RGE_Static_Object *building = m_world->getObject(command->m_building);
    if (building != NULL && building->m_master->m_masterType >= 0x46
        && command->m_player == building->m_owner->m_index)
        ((TRIBE_Combat_Object *)building)->removeByOwner();
}

// 0x814110
void TRIBE_Command::executeDiplomacy(TRIBE_Command_Diplomacy *command)
{
    if (command->unk_0x4 == 0)
        m_world->m_players[command->m_player]->makeOffer(command->unk_0x2, command->unk_0x3, command->unk_0x5[0],
                                                           command->unk_0x5[1], command->unk_0x5[2],
                                                           command->unk_0x5[3], command->unk_0x5[4],
                                                           command->unk_0xa, command->unk_0xe);
    else
        m_world->m_players[command->m_player]->FUN_00745e90(command->unk_0x2, command->unk_0x3, command->unk_0x4,
                                                           command->unk_0xa, command->unk_0xe);
}

// 0x814190
// A monk carrying a relic (class 43, state 2) drops it beside him: Gaia's
// relic (master 0x11d) is made at the first free place to his left, below,
// right or above (or where he stands), the monk becomes a monk again (the
// player's master 125), and in Capture the Relic (mode 10) the game hears of
// the dropped relic (0x99).
void TRIBE_Command::executeDropRelic(TRIBE_Command_Drop_Relic *command)
{
    RGE_Static_Object *monk = getObject(command->m_unit);
    if (monk == NULL || monk->m_master->m_objectClass != 0x2b || monk->m_state != 2)
        return;
    float x = monk->m_x - monk->m_master->m_radiusX - m_world->m_players[0]->m_masterObjects[0x11d]->m_radiusX - 0.01f;
    float y = monk->m_y;
    if (m_world->m_players[0]->m_masterObjects[0x11d]->checkPlacement(m_world->m_players[0].get(), x, y, NULL, 1, 0, 0, 0,
                                                               0, 1, 0, 0)) {
        x = monk->m_x;
        y = monk->m_master->m_radiusY + monk->m_y + m_world->m_players[0]->m_masterObjects[0x11d]->m_radiusY;
        if (m_world->m_players[0]->m_masterObjects[0x11d]->checkPlacement(m_world->m_players[0].get(), x, y, NULL, 1, 0, 0,
                                                                   0, 0, 1, 0, 0)) {
            x = monk->m_master->m_radiusX + monk->m_x + m_world->m_players[0]->m_masterObjects[0x11d]->m_radiusX;
            y = monk->m_y;
            if (m_world->m_players[0]->m_masterObjects[0x11d]->checkPlacement(m_world->m_players[0].get(), x, y, NULL, 1, 0,
                                                                       0, 0, 0, 1, 0, 0)) {
                x = monk->m_x;
                y = monk->m_y - monk->m_master->m_radiusY
                    - m_world->m_players[0]->m_masterObjects[0x11d]->m_radiusY - 0.01f;
                if (m_world->m_players[0]->m_masterObjects[0x11d]->checkPlacement(m_world->m_players[0].get(), x, y, NULL,
                                                                           1, 0, 0, 0, 0, 1, 0, 0)) {
                    x = monk->m_x;
                    y = monk->m_y;
                }
            }
        }
    }
    RGE_Static_Object *relic;
    if (monk->m_master->m_id == 0x11e)
        relic = m_world->m_players[0]->createObject(0x11d, x, y, monk->m_z, 0);
    else
        relic = NULL;
    monk->changeMaster(monk->m_owner->m_masterObjects[125]);
    if (relic != NULL && g_game->getGameOptions().pointer->mGameMode == 10)
        g_game->notify(0x99, monk->m_owner->m_index, relic->m_id, 0, 0);
}

// 0x814470
void TRIBE_Command::executeExplore(TRIBE_Command_Explore *command)
{
    const int *units = command->m_units;
    if (m_world->m_players[command->m_player].get() != NULL) {
        for (int i = 0; i < command->m_count; i++, units++) {
            RGE_Static_Object *unit = getObject(*units);
            if (unit != NULL) {
                unit->clearNumbers();
                unit->exploreToward((int)command->m_x, (int)command->m_y, 1);
            }
        }
    }
}

// 0x8144f0
// A flare (master 0x112) of the player, at the object or at the place: the
// sender's own view hears it (0x18); a viewed player who sees it, from a
// comm player not left out of its chat, hears it (0x11), and the flare is
// shown (its +0x54) and put on the minimap.
void TRIBE_Command::executeFlare(TRIBE_Command_Flare *command)
{
    RGE_Static_Object *object = NULL;
    if (command->m_object != -1)
        object = m_world->getObject(command->m_object);
    if (m_world->m_players[command->m_player]->isViewedPlayer())
        g_gameSoundEffectsManager->cueSound(0x18, 0, 0);
    bool seen = command->m_seenBy[m_world->m_localPlayerIndex];
    RGE_Static_Object *flare;
    if (object != NULL)
        flare = m_world->m_players[command->m_player]->createObject(0x112, object->m_x, object->m_y, object->m_z, 0);
    else
        flare = m_world->m_players[command->m_player]->createObject(0x112, command->m_x, command->m_y, 0.0f, 0);
    flare->m_workerCount = 0;
    if (seen && !g_chat->getOtherDestination(CommPlayerIndexIncludingGaia(command->m_commPlayer))) {
        flare->m_workerCount = 1;
        g_gameSoundEffectsManager->cueSound(0x11, 0, 0);
        TRIBE_Diamond_Map_View *minimap = reinterpret_cast<TRIBE_Diamond_Map_View *>(g_game->getMapView());
        if (minimap != NULL)
            minimap->markFlare(flare, 1);
    }
}

// 0x814610
// One of the game's settings (TRIBE_Command_Game's kinds):
//   0  the player's diplomacy towards another (m_value) from a stance
//      (m_amount: 0 ally, 1 neutral, 3 enemy); a change is told to the game
//      (8, with m_extra) and the world (its slot 15); the teams made anew
//   1  the game's speed (m_amount), unless a recorded game is replayed; in a
//      game with a network the chat says who changed it (the text 0xbf3)
//   2  an attribute of the player (m_value) set to m_amount
//   4  with cheats on, the game's +0x5d8 becomes the player
//   5  the player's allied victory (m_value), the teams made anew
//   6  a cheat (m_value)
//   8  a desync at a turn (m_extra), unless a recorded game is replayed: the
//      game ends, and the screen on top tells it (who is out of step when
//      it is one player)
//   9  the player's production queue on or off (m_value); its buildings
//      that told the computer player why they wait (+0x226) take it back
//   10 400 of the pending debit of resource 3, then 0x73f950
//   11 one of the player's AI settings (m_value) from m_extra
//   13 farms queued (m_value), 14 taken out of the queue again
//   15 the network's speed (m_value) in a game with a network, unless a
//      recorded game is replayed; logged and told in the chat
//
// The calls, their arguments, the tests and the stores match the
// executable's in order (same 0.977); what differs: it copies the speed as
// a float (movss) and keeps the replay's flag in a frame byte read before
// its tests. String's formatting constructors through an
// out-of-line OutOfLineText (lever bz) drop it to 0.945.
void TRIBE_Command::executeGame(TRIBE_Command_Game *command)
{
    switch (command->m_kind) {
    case 5:
        m_world->m_players[command->m_player]->setAlliedVictory((unsigned char)command->m_value);
        ((World *)m_world)->remakeTeams();
        break;
    case 0: {
        unsigned char diplomacy;
        switch ((unsigned char)command->m_amount) {
        case 0:
            diplomacy = 4;
            break;
        case 1:
            diplomacy = 3;
            break;
        case 3:
            diplomacy = 2;
            break;
        default:
            return;
        }
        WorldPlayer *player = m_world->m_players[command->m_player].get();
        if (player->m_diplomacy[command->m_value] != diplomacy) {
            player->setDiplomacy(WorldPlayerIndexIncludingGaia(command->m_value), diplomacy);
            g_game->notify(8, command->m_player, command->m_value, command->m_extra, 0);
            m_world->updatePlayerVisibility();
        }
        ((World *)m_world)->remakeTeams();
        break;
    }
    case 1:
        if (!m_world->m_comm->m_commandLog.m_replaying) {
            m_world->setSpeed(command->m_amount);
            if (g_game->getGameOptions().pointer->mMultiPlayerKind == 0)
                g_game->getGameOptions().pointer->mGameSpeed = command->m_amount;
            else {
                g_game->getGameOptions().pointer->mGameSpeed = command->m_amount;
                String text(g_game->getStringText(0xbf3),
                            g_commHandler->getPlayerName(CommPlayerIndexIncludingGaia(command->m_player))
                                .getText()
                                .cString());
                g_chat->addMessage(NULL, text.cString(), g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
            }
        }
        break;
    case 15: {
        bool networkGame = !m_world->m_comm->m_commandLog.m_replaying
                           && g_game->getGameOptions().pointer->mMultiPlayerKind == 1;
        if (networkGame) {
            // TODO(decomp): a String the code makes and lets go without
            // using it.
            String unused;
            g_networkSpeedData->setMode(command->m_value);
            String mode = g_networkSpeedData->GetModeName();
            String text(GetString("NETSPEEDCHANGED"), mode,
                        g_commHandler->getPlayerName(CommPlayerIndexIncludingGaia(command->m_player))
                            .getText()
                            .cString());
            if (g_syncLogger->FUN_0076bc60(20))
                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 20, text.cString()); // :1178
            g_chat->addMessage(NULL, text.cString(), g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
        }
        break;
    }
    case 8:
        if (!m_world->m_comm->m_commandLog.m_replaying) {
            g_endedByDesync = 1;
            StatusMessage status(localizedText(0x96b), NULL);
            int count = 0;
            CommPlayerIndexIncludingGaia desynced = g_nullCommPlayerIndexIncludingGaia;
            for (unsigned int i = 1; i < 9; i++) {
                if (g_commHandler->IsPlayerOutOfSync(CommPlayerIndexIncludingGaia(i), command->m_extra)) {
                    count++;
                    desynced = CommPlayerIndexIncludingGaia(i);
                }
            }
            g_commHandler->saveDesyncedGame();
            g_syncLogger->FUN_0076e1b0();
            (g_nullWorldPlayerIndex.m_value == m_world->m_localPlayerIndex ? NULL : m_world->m_players[m_world->m_localPlayerIndex].get())
                ->lose();
            g_game->startGameOverSequence();
            g_panelSystem->deletePanel("Temp Screen");
            g_panelSystem->deletePanel("MultiPlayer Wait Screen");
            g_panelSystem->deletePanel("Status Screen");
            g_commHandler->m_provider->m_stats->vfunc_15();
            ScreenPanel *screen = g_screenStack->getTop();
            if (screen != NULL) {
                char text[1024];
                if (g_syncLogger->unk_0x35) {
                    if (count == 1) {
                        formatMessage(text, g_game->getStringTextByKey("DESYNC_PLAYER"),
                                     g_commHandler->getPlayerName(desynced).getText().cString());
                        screen->popupYesNoDialog(text, NULL);
                    }
                    else
                        screen->popupYesNoDialog(g_game->getStringTextByKey("DESYNC_OTHER"), NULL);
                }
                else if (count == 1) {
                    formatMessage(text, g_game->getStringTextByKey("DESYNC_PLAYER_UNWANTED"),
                                 g_commHandler->getPlayerName(desynced).getText().cString());
                    screen->popupOKDialog(text, NULL, std::function<void()>());
                }
                else
                    screen->popupOKDialog(g_game->getStringTextByKey("DESYNC_OTHER_UNWANTED"), NULL, std::function<void()>());
            }
        }
        break;
    case 2:
        m_world->m_players[command->m_player]->setAttribute((unsigned short)command->m_value, command->m_amount, 0);
        break;
    case 4:
        if (g_game->getGameOptions().pointer->mCheatsEnabled)
            g_game->instant_work = command->m_player;
        break;
    case 6:
        ((World *)m_world)->doCheat(WorldPlayerIndexIncludingGaia(command->m_player), (unsigned char)command->m_value);
        break;
    case 9: {
        m_world->m_players[command->m_player]->m_prodQueueOn = (unsigned char)command->m_value;
        RGE_Player_Object_List *objects = m_world->m_players[command->m_player]->m_objects;
        for (int i = 0; i < objects->m_count; i++) {
            TRIBE_Building_Object *building = (TRIBE_Building_Object *)objects->m_list[i];
            if (building->m_master->m_masterType == 80 && building->m_queueWaitReason != -1) {
                g_game->notify(0x7d, building->m_owner->m_index, building->m_queueWaitReason, 0, 0);
                building->m_queueWaitReason = -1;
            }
        }
        break;
    }
    case 10:
        m_world->m_players[command->m_player]->reducePendingDebit(3, 400.0f);
        m_world->m_players[command->m_player]->buyTreason();
        break;
    case 11: {
        WorldPlayer *player = m_world->m_players[command->m_player].get();
        switch (command->m_value) {
        case 1:
            player->m_chanceToDodgeMissiles = (unsigned char)command->m_extra;
            break;
        case 2:
            player->m_chanceForArchersToMaintainDistance = (unsigned char)command->m_extra;
            break;
        case 3:
            player->m_easiestReactionPercentage = (unsigned char)command->m_extra;
            break;
        case 4:
            player->m_easierReactionPercentage = (unsigned char)command->m_extra;
            break;
        case 5:
            player->m_taskUngroupedSoldiersFlag = (unsigned char)command->m_extra;
            break;
        case 6:
            player->m_mayAttackWalls = command->m_extra == 1;
            break;
        case 7:
            player->m_livestockOnlyToTC = command->m_extra == 1;
            break;
        case 8:
            player->m_disableBuildHelp = (unsigned char)command->m_extra == 1;
            break;
        case 9:
            player->m_localTargetingMode = (unsigned char)command->m_extra;
            break;
        case 10:
            player->m_targetingFactorScalar = (unsigned char)command->m_extra;
            break;
        }
        break;
    }
    case 13:
        m_world->m_players[command->m_player]->queueFarms(command->m_value);
        break;
    case 14:
        m_world->m_players[command->m_player]->unqueueFarms(command->m_value);
        break;
    }
}

// 0x815110
// The gate's lock turns over; the gate sounds where it is shown (0x2b
// locked, 0x2c open), and a selected gate of the viewed player has the
// screen's panels follow.
void TRIBE_Command::executeGate(TRIBE_Command_Gate *command)
{
    RGE_Static_Object *gate = m_world->getObject(command->m_gate);
    if (gate != NULL) {
        gate->setGateLocked(gate->isGateLocked() == 0);
        int x;
        int y;
        gate->getSoundPlace(&x, &y);
        if (y > -3000) {
            if (gate->isGateLocked())
                g_gameSoundEffectsManager->cueSound(0x2b, x, y);
            else
                g_gameSoundEffectsManager->cueSound(0x2c, x, y);
        }
        if ((gate->m_selectionFlags & 1) && gate->m_owner->isViewedPlayer() && g_gameScreen != NULL)
            g_gameScreen->updateSelection();
    }
}

// 0x8151c0
// The amount (none below zero) and the market's fee on it, both cut to what
// the giver holds; the giver's and the receiver's statistics of tributes
// (attributes 0x35, 0xaf, 0xab, and 0x65 + the other player's number), the
// game's event and the receiver's notification (0x20a).
// 0.992 with the record's three bytes unsigned,
// as the executable reads them (movzx at every use): a behaviour fix for
// attributes past 127 (else sign-extended). Exact with the
// amount capped as it is read (`m > 0 ? m : 0` on the record's field: the
// executable's maxss, a NaN still giving 0).
void TRIBE_Command::executeGiveAttribute(TRIBE_Command_Give_Attribute *command)
{
    float fee = 0.0f;
    float amount = command->m_amount > 0.0f ? command->m_amount : 0.0f;
    if (amount > 0.0)
        fee = command->m_fee * amount;
    std::vector<std::shared_ptr<WorldPlayer>> &players = m_world->m_players;
    float held = players[(unsigned char)command->m_player]->m_attributes[(unsigned char)command->m_attribute];
    if (held < amount + fee) {
        fee = command->m_fee * held;
        amount = held - fee;
    }
    players[(unsigned char)command->m_toPlayer]->setAttribute(command->m_attribute, amount, 0);
    m_world->m_players[(unsigned char)command->m_player]->setAttribute(command->m_attribute, -(amount + fee), 0);
    m_world->m_players[(unsigned char)command->m_player]->setAttribute(0x35, amount, 0);
    m_world->m_players[(unsigned char)command->m_player]->setAttribute(0xaf, amount + fee, 0);
    switch (command->m_toPlayer) {
    case 1:
        m_world->m_players[(unsigned char)command->m_player]->setAttribute(0x66, amount, 0);
        break;
    case 2:
        m_world->m_players[(unsigned char)command->m_player]->setAttribute(0x67, amount, 0);
        break;
    case 3:
        m_world->m_players[(unsigned char)command->m_player]->setAttribute(0x68, amount, 0);
        break;
    case 4:
        m_world->m_players[(unsigned char)command->m_player]->setAttribute(0x69, amount, 0);
        break;
    case 5:
        m_world->m_players[(unsigned char)command->m_player]->setAttribute(0x6a, amount, 0);
        break;
    case 6:
        m_world->m_players[(unsigned char)command->m_player]->setAttribute(0x6b, amount, 0);
        break;
    case 7:
        m_world->m_players[(unsigned char)command->m_player]->setAttribute(0x6c, amount, 0);
        break;
    case 8:
        m_world->m_players[(unsigned char)command->m_player]->setAttribute(0x6d, amount, 0);
        break;
    }
    m_world->m_players[(unsigned char)command->m_toPlayer]->setAttribute(0xab, amount, 0);
    switch (command->m_player) {
    case 1:
        m_world->m_players[(unsigned char)command->m_toPlayer]->setAttribute(0x9c, amount, 0);
        break;
    case 2:
        m_world->m_players[(unsigned char)command->m_toPlayer]->setAttribute(0x9d, amount, 0);
        break;
    case 3:
        m_world->m_players[(unsigned char)command->m_toPlayer]->setAttribute(0x9e, amount, 0);
        break;
    case 4:
        m_world->m_players[(unsigned char)command->m_toPlayer]->setAttribute(0x9f, amount, 0);
        break;
    case 5:
        m_world->m_players[(unsigned char)command->m_toPlayer]->setAttribute(0xa0, amount, 0);
        break;
    case 6:
        m_world->m_players[(unsigned char)command->m_toPlayer]->setAttribute(0xa1, amount, 0);
        break;
    case 7:
        m_world->m_players[(unsigned char)command->m_toPlayer]->setAttribute(0xa2, amount, 0);
        break;
    case 8:
        m_world->m_players[(unsigned char)command->m_toPlayer]->setAttribute(0xa3, amount, 0);
        break;
    }
    g_game->notify(7, command->m_player, command->m_toPlayer, command->m_attribute, (int)amount);
    m_world->m_players[(unsigned char)command->m_toPlayer]->notify(command->m_player, (unsigned char)command->m_toPlayer,
                                                                   0x20a, command->m_attribute,
                                                                   (int)command->m_amount, 0);
}

// 0x815610
void TRIBE_Command::executeGoBackToWork(TRIBE_Command_Go_Back_To_Work *command)
{
    RGE_Static_Object *unit = getObject(command->m_unit);
    if (unit != NULL)
        ((WorldPlayer *)unit->m_owner)->releaseGarrisonedVillagers(unit);
}

// 0x815640
// One more of the master in the building's queue, when the building is a
// finished building (class 80, state 2) that trains the master, its owner
// has the master available, and it is not busy with tasks 0x67 or 0x7b to
// 0x7d: the computer player stops waiting on the building, the building's
// unit AI is set (0x26c) and its owner's AI hears of it. Otherwise the
// player is told it could not (its slot 93).
void TRIBE_Command::executeMake(TRIBE_Command_Make *command)
{
    followCommand(command->m_building, -1, -1.0f, -1.0f);
    m_world->m_players[command->m_player]->releasePendingDebit(command->m_master, 0);
    TRIBE_Building_Object *building = (TRIBE_Building_Object *)m_world->getObject(command->m_building);
    if (building != NULL) {
        TRIBE_Master_Combat_Object *trained =
            (TRIBE_Master_Combat_Object *)building->m_owner->m_masterObjects[command->m_master];
        if (building->m_master->m_masterType == 80 && building->m_state == 2 && trained != NULL
            && trained->m_available && trained->m_trainLocationId == building->m_master->m_id) {
            short task;
            short itemId;
            short percent;
            building->getCurrentActivity(&task, &itemId, &percent, 0, 0);
            if (task != 0x67 && task != 0x7b && task != 0x7c && task != 0x7d) {
                TribeMainDecisionAIModule *ai = m_world->m_players[command->m_player]->m_ai;
                if (ai != NULL) {
                    std::unordered_map<int, int>::iterator waiting = ai->m_buildAI.m_waitingBuildings.find(command->m_building);
                    if (waiting != ai->m_buildAI.m_waitingBuildings.end())
                        ai->m_buildAI.m_waitingBuildings.erase(waiting);
                }
                building->addToQueue(command->m_master, 1);
                if (building->getUnitAI() != NULL) {
                    building->getUnitAI()->setCurrentAction(0x26c);
                    building->getUnitAI()->setCurrentTarget(command->m_uniqueId, -1, -1.0f, -1.0f, -1.0f);
                }
                if (((WorldPlayer *)building->m_owner)->m_ai != NULL)
                    ((WorldPlayer *)building->m_owner)->m_ai->setLastBuilding(building);
                return;
            }
        }
    }
    WorldPlayer *player = m_world->m_players[command->m_player].get();
    if (player != NULL)
        player->trainUnitRefused(0, command->m_master, command->m_building, command->m_uniqueId);
}

// A run of bytes cleared one by one: the compiler makes the loop the
// executable's inline rep stosd, then rep stosb of the size's last two bits.
static inline void clearBytes(void *block, unsigned int size)
{
    unsigned char *byte = static_cast<unsigned char *>(block);
    for (unsigned int i = 0; i < size; i++)
        byte[i] = 0;
}

// 0x815840
// The number asked (at most the room left in the buildings of the master,
// 15 each, and fewer until the player can pay for them) is spread one at a
// time to the building with the most room, and each building's share is
// queued. The record's count is used up (-1 at the end, from the loop's
// post-decrement).
// TODO(decomp): the payment check is given the address of the room's total
// as its cost buffer (the executable's own; the total is not read again, and
// the shares that follow it on the stack are cleared after the check).
// 0.992: the shares are cleared byte by byte through a pointer taken first
// (the executable's rep stos); what is left is where `total` is reloaded.
void TRIBE_Command::executeMultiQueue(TRIBE_Command_Multi_Queue *command)
{
    WorldPlayer *player = m_world->m_players[command->m_player].get();
    if (player == NULL)
        return;
    int room[60];
    const int *buildings = command->m_buildings;
    int total = 0;
    for (int i = 0; i < command->m_buildingCount; i++) {
        TRIBE_Building_Object *building = (TRIBE_Building_Object *)getObject(buildings[i]);
        room[i] = -1;
        if (building != NULL && building->m_master->m_id == command->m_buildingMaster) {
            int left = 15 - building->m_queueCount;
            total += left;
            room[i] = left;
        }
    }
    int queued[60];
    if (total < command->m_count)
        command->m_count = (short)total;
    if (command->m_count > 0 && !player->canAfford(command->m_master, (short *)&total, (float)command->m_count, 1, 0, 0)) {
        while (true) {
            if (command->m_count <= 1)
                return;
            command->m_count = command->m_count - 1;
            if (player->canAfford(command->m_master, (short *)&total, (float)command->m_count, 1, 0, 0) == true)
                break;
        }
    }
    int count = command->m_buildingCount;
    int *shares = queued;
    clearBytes(shares, count * sizeof(int));
    while (command->m_count-- != 0) {
        int best = -1;
        for (int i = 0; i < count; i++) {
            if (room[i] > 0 && (best == -1 || room[i] > room[best]))
                best = i;
        }
        if (best == -1)
            return;
        room[best]--;
        queued[best]++;
    }
    for (int i = 0; i < command->m_buildingCount; i++) {
        if (queued[i] > 0) {
            TRIBE_Building_Object *building = (TRIBE_Building_Object *)getObject(buildings[i]);
            if (building != NULL)
                building->addToQueue(command->m_master, (short)queued[i]);
        }
    }
}

// 0x815aa0
void TRIBE_Command::executeOffboardTrade(TRIBE_Command_Offboard_Trade *command)
{
    RGE_Static_Object *unit = getObject(command->m_unit);
    if (unit != NULL)
        ((WorldPlayer *)unit->m_owner)->setOffboardRoute(command->m_tradeRoute, unit);
}

// 0x815ad0
// A finished building (state 2) that trains the master, which its owner
// has available.
void TRIBE_Command::executeQueue(TRIBE_Command_Queue *command)
{
    TRIBE_Building_Object *building = (TRIBE_Building_Object *)m_world->getObject(command->m_building);
    if (building != NULL) {
        short master = command->m_master;
        TRIBE_Master_Combat_Object *trained =
            (TRIBE_Master_Combat_Object *)building->m_owner->m_masterObjects[master];
        if (building->m_state == 2 && trained != NULL && trained->m_available
            && trained->m_trainLocationId == building->m_master->m_id) {
            short count = command->m_count;
            if (count > 0)
                building->addToQueue(master, count);
            else
                building->removeFromQueue(master, -count);
        }
    }
}

// 0x815b50
// Only when one of the units is free (not busy in its group, 0x8b5890):
// then each free one is sent.
void TRIBE_Command::executeRepair(TRIBE_Command_Repair *command)
{
    unsigned int count = command->m_count;
    const int *units = command->m_units;
    RGE_Static_Object *target = getObject(command->m_target);
    if (target != NULL) {
        const int *first = units;
        for (int i = 0; i < (int)count; i++, first++) {
            RGE_Static_Object *unit = getObject(*first);
            if (unit != NULL && unit->isInFormation() == 0) {
                for (; count != 0; count--, units++) {
                    unit = getObject(*units);
                    if (unit != NULL && unit->isInFormation() == 0)
                        ((TRIBE_Combat_Object *)unit)->startRepair(target);
                }
                return;
            }
        }
    }
}

// 0x815bf0
// The technology's research, when the building is a finished building
// (class 80, state 2) where the technology is researched, the player has it
// available, and the building is not busy with tasks 0x66, 0x67 or 0x7b to
// 0x7d: the computer player stops waiting on the building and, once the
// research starts, the building's unit AI is set (0x26c). Otherwise the
// player is told it could not (its slot 96). The research not starting ends
// it either way.
void TRIBE_Command::executeResearch(TRIBE_Command_Research *command)
{
    followCommand(command->m_building, -1, -1.0f, -1.0f);
    m_world->m_players[command->m_player]->releasePendingDebit(command->m_tech, 1);
    TRIBE_Building_Object *building = (TRIBE_Building_Object *)m_world->getObject(command->m_building);
    if (building != NULL && building->m_master->m_masterType == 80 && building->m_state == 2
        && ((WorldPlayer *)building->m_owner)->m_techTree->m_techs[command->m_tech].m_state == 1
        && ((World *)building->m_owner->m_world)->m_techTree->m_techs[command->m_tech].m_researchLocation
               == building->m_master->m_id) {
        short task;
        short itemId;
        short percent;
        building->getCurrentActivity(&task, &itemId, &percent, 0, 0);
        if (task != 0x67 && task != 0x66 && task != 0x7b && task != 0x7c && task != 0x7d) {
            TribeMainDecisionAIModule *ai = m_world->m_players[command->m_player]->m_ai;
            if (ai != NULL) {
                std::unordered_map<int, int>::iterator waiting = ai->m_buildAI.m_waitingBuildings.find(command->m_building);
                if (waiting != ai->m_buildAI.m_waitingBuildings.end())
                    ai->m_buildAI.m_waitingBuildings.erase(waiting);
            }
            if (building->startResearch(command->m_tech, command->m_uniqueId)) {
                if (building->getUnitAI() != NULL) {
                    building->getUnitAI()->setCurrentAction(0x26c);
                    building->getUnitAI()->setCurrentTarget(command->m_uniqueId, -1, -1.0f, -1.0f, -1.0f);
                }
                return;
            }
        }
    }
    WorldPlayer *player = m_world->m_players[command->m_player].get();
    if (player != NULL)
        player->researchTechRefused(command->m_tech, command->m_building, -1, command->m_uniqueId);
}

// 0x815e10
// The player sells at the market.
void TRIBE_Command::executeSell(TRIBE_Command_Buy_Sell_Attribute *command)
{
    WorldPlayer *player = m_world->m_players[command->m_player].get();
    if (player != NULL) {
        followCommand(command->m_market, -1, -1.0f, -1.0f);
        player->sellResource(command->m_attribute, command->m_amount);
    }
}

// 0x815e60
// Each building that trains a unit, or holds units (a garrison), takes the
// gather point; none (no object, at -1, -1) when it is cleared.
void TRIBE_Command::executeSetGatherPoint(TRIBE_Command_Set_Gather_Point *command)
{
    int *buildings = command->m_buildings;
    for (unsigned int count = command->m_count; count != 0; count--, buildings++) {
        TRIBE_Building_Object *building = (TRIBE_Building_Object *)getObject(*buildings);
        if (building != NULL) {
            TrainableUnit *masters = NULL;
            short trained = 0;
            int takes = 0;
            ((WorldPlayer *)building->m_owner)->getTrainableUnits(&masters, &trained, building->m_master->m_id);
            if (trained > 0
                || (building->m_master->m_garrisonCapacity > 0
                    && ((TRIBE_Master_Building_Object *)building->m_master)->m_garrisonType != 0))
                takes = 1;
            if (masters != NULL)
                free(masters);
            if (takes) {
                building->m_gatherPointX = command->m_x;
                building->m_gatherPointY = command->m_y;
                building->m_gatherPointObject = command->m_target;
                building->m_gatherPointMaster = command->m_targetMaster;
                if (command->m_target == -1 && command->m_x == -1.0f && command->m_y == -1.0f)
                    building->m_hasGatherPoint = 0;
                else
                    building->m_hasGatherPoint = 1;
            }
        }
    }
}

// 0x815f90
// The player's retreat flag (master 0xa2) goes to the object: made there the
// first time, moved after; the point is kept.
void TRIBE_Command::executeSetRetreatPoint(TRIBE_Command_Set_Retreat_Point *command)
{
    RGE_Static_Object *object = m_world->getObject(command->m_object);
    if (object != NULL) {
        WorldPlayer *player = m_world->m_players[object->m_owner->m_index].get();
        int flagId = player->m_retreatFlag;
        if (flagId == 0) {
            RGE_Static_Object *flag = player->createObject(0xa2, object->m_x, object->m_y, object->m_z, 0);
            if (flag == NULL)
                return;
            m_world->m_players[object->m_owner->m_index]->m_retreatFlag = flag->m_id;
        } else {
            RGE_Static_Object *flag = m_world->getObject(flagId);
            if (flag == NULL)
                return;
            flag->new_location(object->m_x, object->m_y, object->m_z);
        }
        m_world->m_players[object->m_owner->m_index]->m_retreatX = object->m_x;
        m_world->m_players[object->m_owner->m_index]->m_retreatY = object->m_y;
        m_world->m_players[object->m_owner->m_index]->m_retreatZ = object->m_z;
    }
}

// 0x8160d0
void TRIBE_Command::executeSpecial(TRIBE_Command_Special *command)
{
    unsigned int count = command->m_count;
    const int *units = command->m_units;
    RGE_Static_Object *target = getObject(command->m_target);
    if (target != NULL) {
        for (; count != 0; count--, units++) {
            RGE_Static_Object *unit = getObject(*units);
            if (unit != NULL)
                ((TRIBE_Combat_Object *)unit)->doSpecialOrder(target, command->m_kind);
        }
    }
}

// 0x8161d0
void TRIBE_Command::executeCreate(RGE_Command_Create *command)
{
    float z;
    if (m_world->m_players[command->m_player]->m_masterObjects[command->m_master]->m_flyMode == 1) {
        z = 9.0f;
        command->m_z = 9.0f;
    } else {
        z = command->m_z;
    }
    m_world->m_players[command->m_player]->createObject(command->m_master, command->m_x, command->m_y, z, 1);
}

// 0x816130
// The town bell rings or stops at the building; the screen's panels follow
// when it is selected.
void TRIBE_Command::executeTownBell(TRIBE_Command_Town_Bell *command)
{
    RGE_Static_Object *building = getObject(command->m_building);
    if (building != NULL) {
        if (command->m_ring)
            ((WorldPlayer *)building->m_owner)->ringTownBell(building->m_id);
        else
            ((WorldPlayer *)building->m_owner)->stopTownBell(building->m_id);
        if ((building->m_selectionFlags & 1) && g_gameScreen != NULL)
            g_gameScreen->updateSelection();
    }
}

// 0x816180
void TRIBE_Command::executeTradeAttribute(TRIBE_Command_Trade_Attribute *command)
{
    const int *units = command->m_units;
    for (unsigned int count = command->m_count; count != 0; count--, units++) {
        RGE_Static_Object *unit = getObject(*units);
        if (unit != NULL)
            unit->m_heldAttribute = command->m_attribute;
    }
}

// 0x816250
// 0.977 with the drop site's order given in each
// branch, its own kind (lever u).
// Back to work (6) needs one unit free of an order of its own. An order at
// an object (5) cuts the units into groups as for a move, each group taking
// the order (0x2713), and each unit left alone works on it (kind 3) unless
// busy. Then each unit that is in the world (state 2) is told the order: a
// building busy making or researching (its tasks 0x66, 0x67, 0x7b-0x7d)
// takes no pack or unpack; a town centre packing first lets out what it
// carries. Pack (1), unpack (2, at the place or the object, else where it
// stands) and housing (3, for a unit holding nothing or under 45) are
// actions; a building's stance (4) is set; back to work (6) sends a unit
// holding something to the nearest place that takes it.
void TRIBE_Command::executeUnitOrder(TRIBE_Command_Unit_Order *command)
{
    int *units = command->m_units;
    unsigned int count = command->m_count;
    if (command->m_order == 6) {
        int i = 0;
        const int *candidate = units;
        for (; i < (int)count; i++, candidate++) {
            RGE_Static_Object *unit = getObject(*candidate);
            if (unit != NULL && unit->isInFormation() == 0)
                break;
        }
        if (i >= (int)count)
            return;
    }
    RGE_Static_Object *target = NULL;
    if (command->m_target != -1)
        target = m_world->getObject(command->m_target);
    if (command->m_order == 5 && target != NULL) {
        g_orderGroupCount = 0;
        g_unitGrouping.groupOrderedUnits(units, count, target, target->m_x, target->m_y, 0);
        for (int i = 0; i < g_unitGrouping.m_groupCount; i++) {
            int *groupUnits = g_unitGrouping.getGroup(i);
            int groupCount = g_unitGrouping.getGroupSize(i);
            if (groupUnits != NULL && groupCount > 0) {
                int number = m_world->findCommonGroup(groupUnits, groupCount);
                int made = 0;
                BUnitGroup *group = NULL;
                if (number != -1) {
                    group = m_world->getUnitGroup(number);
                    if (group == NULL)
                        continue;
                }
                if (number == -1 || group->m_unitCount != groupCount) {
                    group = m_world->newUnitGroup(1);
                    made = 1;
                }
                if (group != NULL) {
                    if (made) {
                        group->m_owner = g_unitGrouping.m_player;
                        for (int j = 0; j < groupCount; j++)
                            group->addUnit(groupUnits[j], -1, false);
                        group->updateUnitStatistics(0);
                        group->setInitialPosition();
                    }
                    if (g_orderGroupCount < 60)
                        g_orderGroupNumbers[g_orderGroupCount++] = group->m_number;
                    group->m_differentiatorId = g_nextDifferentiatorId;
                    group->giveGroupOrder(0x2713, target, target->m_x, target->m_y, 0.0f);
                }
            }
        }
        for (int i = 0; i < g_orderGroupCount; i++) {
            BUnitGroup *group = m_world->getUnitGroup(g_orderGroupNumbers[i]);
            if (group != NULL)
                group->setMergeGroups(g_orderGroupNumbers, g_orderGroupCount);
        }
        g_nextDifferentiatorId++;
        for (int i = 0; i < g_unitGrouping.m_aloneCount; i++) {
            RGE_Static_Object *unit = m_world->getObject(g_unitGrouping.getAloneUnit(i));
            if (unit != NULL) {
                BUnitGroup *group;
                if (unit->m_unitGroupId != -1 && (group = m_world->getUnitGroup(unit->m_unitGroupId)) != NULL)
                    group->removeUnit(unit->m_id);
                if (!unit->isDead())
                    ((RGE_Action_Object *)unit)->startTaskFor(target, target->m_x, target->m_y, target->m_z, 0, 3);
            }
        }
    }
    for (; count != 0; count--, units++) {
        RGE_Static_Object *unit = getObject(*units);
        if (unit == NULL || unit->m_state != 2)
            continue;
        int busy = 0;
        if (unit->m_master->m_masterType == 80) {
            short task;
            short itemId;
            short percent;
            ((TRIBE_Combat_Object *)unit)->getCurrentActivity(&task, &itemId, &percent, 0, 0);
            if (task == 0x67 || task == 0x66 || task == 0x7b || task == 0x7c || task == 0x7d)
                busy = 1;
        }
        switch (command->m_order) {
        case 1:
            if (!busy) {
                if (unit->m_master->m_id == 0x6d) {
                    if (unit->m_carried != NULL && unit->m_carried->m_count > 0) {
                        for (int i = unit->m_carried->m_count - 1; i >= 0; i--) {
                            if (((TRIBE_Building_Object *)unit)
                                    ->ejectObject(unit->m_carried->m_objects[i], -1.0f, -1.0f) == 0)
                                break;
                        }
                    }
                    if (unit->m_carried != NULL && unit->m_carried->m_count > 0) {
                        for (int i = unit->m_carried->m_count - 1; i >= 0; i--) {
                            RGE_Static_Object *carried = unit->m_carried->m_objects[i];
                            carried->leaveCarrier();
                            carried->flagForDeletion();
                        }
                    }
                }
                RGE_Action *action = new TRIBE_Action_Pack(unit, command->m_uniqueId);
                if (action != NULL)
                    ((RGE_Action_Object *)unit)->setAction(action);
                if ((unit->m_selectionFlags & 1) && g_gameScreen != NULL)
                    g_gameScreen->updateSelection();
            }
            break;
        case 2:
            if (!busy) {
                RGE_Action *action;
                if ((command->m_x <= 0.0f || command->m_y <= 0.0f) && target == NULL)
                    action = new TRIBE_Action_Unpack(unit, target, unit->m_x, unit->m_y, command->m_uniqueId);
                else
                    action = new TRIBE_Action_Unpack(unit, target, command->m_x, command->m_y, command->m_uniqueId);
                if (action != NULL)
                    ((RGE_Action_Object *)unit)->setAction(action);
                if ((unit->m_selectionFlags & 1) && g_gameScreen != NULL)
                    g_gameScreen->updateSelection();
            }
            break;
        case 3:
            if ((!busy && unit->m_heldAttribute != 4) || unit->m_heldAmount < 45.0f) {
                RGE_Action *action = new TRIBE_Action_Housing(unit, command->m_uniqueId);
                if (action != NULL)
                    ((RGE_Action_Object *)unit)->setAction(action);
            }
            break;
        case 4:
            if (unit->m_master->m_masterType == 80)
                ((TRIBE_Building_Object *)unit)->removeQueuedUnit(command->m_argument);
            break;
        case 6:
            if (unit->isInFormation() == 0 && unit->m_heldAmount > 0.0f) {
                short held = unit->m_heldAttribute;
                if (held == 0 || held == 1 || held == 2 || held == 3 || held == 0x10 || held == 0xf || held == 0x11) {
                    int master = -1;
                    int master2 = -1;
                    if (unit->m_master->m_objectClass == 0x15) {
                        if (held == 9 || held == 0x11)
                            master = 0x2d;
                    } else {
                        switch (held) {
                        case 0:
                        case 0xf:
                        case 0x10:
                        case 0x11:
                            master2 = 0x44;
                            master = 0x6d;
                            break;
                        case 1:
                            master2 = 0x232;
                            master = 0x6d;
                            break;
                        case 2:
                        case 3:
                        case 0x38:
                            master2 = 0x248;
                            master = 0x6d;
                            break;
                        }
                    }
                    RGE_Static_Object *place = unit->m_owner->m_objects->findObject(
                        master, master2, unit->m_x, unit->m_y, 1, 2, unit->vfunc_88() == 1 ? unit : NULL);
                    if (place != NULL) {
                        if (unit->m_heldAttribute == 0xf || unit->m_heldAttribute == 1 || unit->m_heldAttribute == 0)
                            ((RGE_Action_Object *)unit)->startTaskFor(place, -1.0f, -1.0f, -1.0f, 0, 0x6e);
                        else
                            ((RGE_Action_Object *)unit)->startTaskFor(place, -1.0f, -1.0f, -1.0f, 0, 5);
                    }
                }
            }
            break;
        }
    }
}

// 0x8169f0
void TRIBE_Command::executeUnitTransform(TRIBE_Command_Unit_Transform *command)
{
    const int *units = command->m_units;
    unsigned int count = command->m_count;
    if (m_world->m_players[command->m_player].get() != NULL && command->m_master != -1) {
        for (; count != 0; count--, units++) {
            RGE_Static_Object *unit = getObject(*units);
            if (unit != NULL) {
                unit->clearNumbers();
                ((TRIBE_Combat_Object *)unit)->transformInto(command->m_master);
            }
        }
    }
}

// 0x816a60
// For each unit still standing (1 hit point or more; hit points that are
// not a number pass it over, as the executable's test does,
// 0.970): a building lets out
// the units it carries (the last first) that the record names, toward the
// place, and the screen is updated when a building was selected. Any other
// unit, told to let one unit out (3), puts that unit, if it is carried
// (state 2), at a free place next to it, or the game says it cannot (0x85).
// A ship (class 13) that is the transport 0x451 is ordered to unload there
// (800); another ship unloads its own way; any other unit leaves its group,
// stops and is ordered to unload there (0x2d1).
void TRIBE_Command::executeUnload(TRIBE_Command_Unload *command)
{
    int selected = 0;
    unsigned int count = command->m_count;
    int *units = command->m_units;
    if (count == 0)
        return;
    for (; count != 0; count--, units++) {
        RGE_Static_Object *unit = getObject(*units);
        if (unit == NULL || !(unit->m_hitPoints >= 1.0f))
            continue;
        if (unit->m_master->m_masterType == 80) {
            if (unit->m_selectionFlags & 1)
                selected = 1;
            RGE_Master_Static_Object *like = NULL;
            if (command->m_which == 4 || command->m_which == 6) {
                RGE_Static_Object *object = m_world->getObject(command->m_argument);
                if (object != NULL)
                    like = object->m_master;
            }
            if (unit->m_carried == NULL)
                continue;
            for (int i = unit->m_carried->m_count - 1; i >= 0; i--) {
                RGE_Static_Object *carried = unit->m_carried->m_objects[i];
                if (carried == NULL)
                    continue;
                bool leaves;
                char which = command->m_which;
                if (which == 0) {
                    leaves = true;
                } else if (which == 1) {
                    leaves = carried->m_owner->m_index == command->m_argument;
                } else if (which == 3) {
                    leaves = carried->m_id == command->m_argument;
                } else if (which == 5) {
                    leaves = carried->m_id != command->m_argument;
                } else if (which == 4) {
                    if (like == NULL)
                        continue;
                    if (carried->m_master->m_id == like->m_id)
                        leaves = true;
                    else if (carried->m_master->m_objectClass != 4)
                        continue;
                    else
                        leaves = like->m_objectClass == 4;
                } else if (which == 6) {
                    if (like == NULL)
                        leaves = true;
                    else if (carried->m_master->m_id == like->m_id)
                        continue;
                    else
                        leaves = carried->m_master->m_objectClass != 4 || like->m_objectClass != 4;
                } else if (which == 2) {
                    short kind = carried->m_master->m_objectClass;
                    switch (command->m_argument) {
                    case 1:
                        leaves = kind == 4 || kind == 0x13;
                        break;
                    case 2:
                        leaves = kind == 0x32 || kind == 6 || kind == 0x2d || kind == 0x2e || kind == 0x38;
                        break;
                    case 3:
                        leaves = kind == 0xc || kind == 0x2f || kind == 0x24 || kind == 0x17 || kind == 0x39;
                        break;
                    case 5:
                        leaves = kind == 0 || kind == 0x2c;
                        break;
                    case 6:
                        leaves = kind == 0x12 || kind == 0x2a || kind == 0x2b;
                        break;
                    default:
                        continue;
                    }
                } else {
                    continue;
                }
                if (leaves) {
                    ((TRIBE_Building_Object *)unit)->ejectObject(carried, command->m_x, command->m_y);
                    ((TRIBE_Combat_Object *)carried)->m_townBellLevel = 0;
                }
            }
        } else if (command->m_which == 3) {
            RGE_Static_Object *target = m_world->getObject(command->m_argument);
            if (target != NULL && target->m_state == 2) {
                float x;
                float y;
                if (unit->findPlaceNear(-1, &x, &y, target->m_master, target, unit->m_x, unit->m_y,
                                       unit->m_master->m_radiusX * 2.0f, unit->m_master->m_radiusY * 2.0f)) {
                    target->setLocation(unit->m_x, unit->m_y, unit->m_z);
                    target->leaveCarrier();
                    target->new_location(x, y, unit->m_z);
                    if (target->getUnitAI() != NULL)
                        target->getUnitAI()->setState(target->getUnitAI()->m_state);
                    ((TRIBE_Combat_Object *)target)->m_townBellLevel = 0;
                } else {
                    g_game->notify(0x85, unit->m_owner->m_index, target->m_id, 0, 0);
                }
            }
        } else if (unit->m_master->m_objectClass == 13) {
            if (unit->m_master->m_id == 0x451) {
                BUnitGroup *group;
                if (unit->m_unitGroupId != -1 && (group = m_world->getUnitGroup(unit->m_unitGroupId)) != NULL)
                    group->removeUnit(unit->m_id);
                WorldPlayerBase *owner = unit->m_owner;
                owner->aiOrder(owner->m_index, unit->m_id, 800, unit->m_id, owner->m_index, command->m_x,
                               command->m_y, 0.0f, 1.0f, 1, 0, 100);
            } else {
                ((TRIBE_Combat_Object *)unit)->unloadAllCarried();
            }
        } else {
            BUnitGroup *group;
            if (unit->m_unitGroupId != -1 && (group = m_world->getUnitGroup(unit->m_unitGroupId)) != NULL)
                group->removeUnit(unit->m_id);
            unit->clearNumbers();
            WorldPlayerBase *owner = unit->m_owner;
            owner->aiOrder(owner->m_index, unit->m_id, 0x2d1, unit->m_id, owner->m_index, command->m_x, command->m_y,
                           0.0f, 1.0f, 1, 0, 100);
        }
    }
    if (selected && g_gameScreen != NULL)
        g_gameScreen->updateSelection();
}

// 0x816f40
// 0.936: the calls, their arguments, the tests and the stores match in
// order; the compiler copies the steps into the front branch and keeps the
// counter in a register (layout only, two attempts).
bool TRIBE_Command::buildWallEnd(WorldPlayer *player, TRIBE_Master_Building_Object *master, int uniqueBuildId, int x,
                                 int y, int dx, int dy, int steps, RGE_Static_Object **segments, int *count,
                                 int atFront)
{
    int built = 0;
    if (steps < 1)
        return false;
    int tileY = y + dy;
    int tileX = x + dx;
    for (int i = 0; i < steps; i++) {
        float placeX = (float)tileX + 0.5f;
        float placeY = (float)tileY + 0.5f;
        if (master->checkPlacement(player, placeX, placeY, NULL, 1, master->m_hillMode, 0, 1, 1, 1, NULL, 0) == 0) {
            RGE_Static_Object *segment;
            if (player->payMasterCost(master->m_id, 1.0f, 0)
                && (segment = master->make_new_building(player, placeX, placeY, 0.0f, uniqueBuildId)) != NULL) {
                built++;
                if (atFront) {
                    for (int j = *count; j > 0; j--)
                        segments[j] = segments[j - 1];
                    segments[0] = segment;
                } else {
                    segments[*count] = segment;
                }
                (*count)++;
            }
            tileX += dx;
            tileY += dy;
        }
    }
    return built == steps;
}

// 0x8170a0
void TRIBE_Command::buildWallLine(WorldPlayer *player, TRIBE_Master_Building_Object *master, int uniqueBuildId,
                                  int x1, int y1, int x2, int y2, RGE_Static_Object **segments, int *count,
                                  int extendStart, int extendEnd, int joinNeighbour)
{
    char unpaid = 0;
    int stepX = x2 - x1 == 0 ? 0 : (x2 - x1 > 0) * 2 - 1;
    int stepY = y2 - y1 == 0 ? 0 : (y2 - y1 > 0) * 2 - 1;
    int x = x1;
    int y = y1;
    for (;;) {
        float placeX = (float)x + 0.5f;
        float placeY = (float)y + 0.5f;
        if (master->checkPlacement(player, placeX, placeY, NULL, 1, master->m_hillMode, 0, 1, 1, 1, NULL, 0) == 0) {
            if (!player->payMasterCost(master->m_id, 1.0f, 0)) {
                unpaid = 1;
                break;
            }
            RGE_Static_Object *segment = master->make_new_building(player, placeX, placeY, 0.0f, uniqueBuildId);
            if (segment != NULL)
                segments[(*count)++] = segment;
        }
        if (x == x2 && y == y2)
            break;
        x += stepX;
        y += stepY;
    }
    if (player->isComputer() != 0 || unpaid != 0 || *count == 0)
        return;
    int steps;
    if (extendStart && findWallEnd(player, master, x1, y1, -stepX, -stepY, &steps))
        buildWallEnd(player, master, uniqueBuildId, x1, y1, -stepX, -stepY, steps, segments, count, 1);
    if (extendEnd && findWallEnd(player, master, x2, y2, stepX, stepY, &steps))
        buildWallEnd(player, master, uniqueBuildId, x2, y2, stepX, stepY, steps, segments, count, 0);
    if (joinNeighbour) {
        int found = 0;
        int direction = -1;
        unsigned int objects;
        for (int i = 0; i < 8; i++) {
            if (m_world->findObjectOfClassAt(-1, 0x1b, x1 - DAT_00ab1b5c[i], y1 - DAT_00ab1b7c[i], &objects, 0) != -1) {
                found++;
                if (found == 2)
                    break;
                direction = i;
            }
        }
        if (found == 1 && findWallEnd(player, master, x1, y1, DAT_00ab1b5c[direction], DAT_00ab1b7c[direction], &steps))
            buildWallEnd(player, master, uniqueBuildId, x1, y1, DAT_00ab1b5c[direction], DAT_00ab1b7c[direction], steps,
                         segments, count, 0);
    }
}

// 0x817380
int TRIBE_Command::findWallEnd(WorldPlayer *player, TRIBE_Master_Building_Object *master, int x, int y, int dx,
                               int dy, int *steps)
{
    RGE_Map *map = m_world->m_map;
    int width = map->m_width;
    int height = map->m_height;
    unsigned int objects;
    *steps = 0;
    if (m_world->findObjectOfClassAt(-1, 0x1b, x, y, &objects, 0) == -1)
        return 0;
    x += dx;
    y += dy;
    int count = 0;
    for (int tries = 0; tries < 2; tries++) {
        if (master->checkPlacement(player, (float)x + 0.5f, (float)y + 0.5f, NULL, 1, master->m_hillMode, 0, 1, 1, 1, NULL, 0)
            != 0)
            return 0;
        x += dx;
        count++;
        y += dy;
        if (x == -1 || x == width || y == -1 || y == height) {
            *steps = count;
            return 1;
        }
        Terrain *terrain = getTerrainAt(x, y);
        unsigned int flags = g_obstructionManager->m_tileFlags[y][x];
        if (terrain->isWaterShallow() || m_world->findObjectOfClassAt(-1, 0x1b, x, y, &objects, 0) != -1
            || m_world->findObjectOfClassAt(-1, 0xf, x, y, &objects, 0) != -1
            || m_world->findObjectOfClassAt(-1, 0x27, x, y, &objects, 0) != -1 || (flags & 0x3f00) == 0x600) {
            *steps = count;
            return 1;
        }
    }
    return 0;
}
