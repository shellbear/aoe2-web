// command.cpp: RGE_Command (command.h), the commands the players give: built,
// sent to every player through the communications and carried out. Partly
// reconstructed: the constructor (which makes the engine's kinds of command),
// two resets, and its command-line options: the category "RGE_Command", its
// one option and the function that adds the category, which Engine::create
// calls fourteenth.
//
// Original path: command.cpp, the path its checks pass (0x80dad0, 0x80df80).
// The file runs from 0x804c40 to 0x80f250. In front of it lies
// RGE_TimeSinceLastCall's file (timesincelastcall.cpp), which ends with its
// adder; at 0x80f250 tcommand.cpp starts with the constructors of two
// GameCommand<TRIBE_Command_*> and of TRIBE_Command (0x80f390), which sort
// first there. In between the functions follow the order of their decorated
// names: instances of templates from 0x804c40, RGE_Command's destructor
// (0x8066b0) and deleting destructor (0x806740, slot 2), then from 0x806a90
// the first slot of each GameCommand<RGE_Command_*> (which describes the
// command in a String), sorted by the commands' names (AI_Order to
// Wheel_Formation), then from 0x808b60 RGE_Command's methods. Its static
// initialisers are 527 and 528 (0x4260a0, 0x425f40), and its data includes
// the bytes from 0xdda0c0 to 0xdda174.
//
// The adder's name is ours. It lies among RGE_Command's methods, after
// 0x80e0f0 (which only forwards to 0x733bf0) and in front of 0x80e130 (which
// reads the commands' part of a saved game), with ten of the file's functions after it;
// none of their names is known.
// The name takes the form all the adders take: in BaseWorld's and World's
// files the adder sorts between the methods init_sprites and loadDatFile
// (game/baseworld.cpp), where no name starting "add" can.
//
// Not reconstructed yet: everything else from 0x804c40 to 0x80f250.

#include "command.h"

#include <stdlib.h>

#include "Decomp/Placeholders.h"
#include "engine/core/commandline.h"
#include "engine/core/timesystem.h"
#include "game/baseworld.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/command/gamecommand.h"
#include "game/game.h"
#include "game/ui/gamescreen.h"
#include "game/world/worldplayer.h"
#include "group.h"
#include "m_s_obj.h"
#include "map.h"
#include "masterobject.h"
#include "stat_obj.h"
#include "vw_main.h"
#include "engine/serialize/stream.h"

// 0x805120
// GameCommand<RGE_Command_Order>'s constructor, the one copy of the
// template's (game/command/gamecommand.h) the executable keeps out of line:
// an explicit specialisation, so that the constructor below calls it.
template <>
GameCommand<RGE_Command_Order>::GameCommand(unsigned char id, String name) : GameCommandBase(id, name)
{
}

// Each kind's describe (GameCommand's slot 0): a command's record as text for
// the logs. A template's instances differ only by their text and arguments.
//
// Each slot returns what an inline function of the record makes (here
// describeRecord, one overload a kind; the original's name is not known):
// the executable keeps, around the call, the flags of a returned String passed
// on from an inlined function (2 set and cleared, then 1), which a slot that
// makes the String itself does not have (exact with the passed-on String).
// The values are passed as they are; String's constructor makes each
// FormatArgument in place (engine/strings/strings.h).

inline String describeRecord(const RGE_Command_AI_Order *record)
{
    return String("AIOrder(num=%d, pId=%d, issuer=%d, recipient=%d, order=%d, pri=%d, tId=%d, tOwner=%d, "
                  "tPos=%.10f,%.10f,%.10f, range=%.10f, immediate=%d, front=%d)",
                  (unsigned char)record->m_count,
                  (unsigned char)record->m_player,
                  (unsigned char)record->m_issuer,
                  (int)record->m_unit,
                  (short)record->m_order,
                  (unsigned char)record->m_priority,
                  (int)record->m_target,
                  (unsigned char)record->m_targetPlayer,
                  (float)record->m_x,
                  (float)record->m_y,
                  (float)record->m_z,
                  (float)record->m_range,
                  (unsigned char)record->m_immediate,
                  (unsigned char)record->m_front);
}

// 0x806a90
template <>
String GameCommand<RGE_Command_AI_Order>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_AI_Order *>(command));
}

inline String describeRecord(const RGE_Command_About_Face_Formation *record)
{
    return String("AboutFaceFormation( pId=%d, formId=%d)",
                  (unsigned char)record->m_player,
                  (int)record->m_group);
}

// 0x806cc0
template <>
String GameCommand<RGE_Command_About_Face_Formation>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_About_Face_Formation *>(command));
}

inline String describeRecord(const RGE_Command_Add_Attribute *record)
{
    return String("AddAttr(pId=%d, attrId=%d, amt=%.10f)",
                  (unsigned char)record->m_player,
                  (unsigned char)record->m_attribute,
                  (float)record->m_amount);
}

// 0x806d90
template <>
String GameCommand<RGE_Command_Add_Attribute>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Add_Attribute *>(command));
}

inline String describeRecord(const RGE_Command_Add_Waypoint *record)
{
    String waypoints;
    for (int i = 0; i < record->m_count; i++)
        waypoints += String("%s%d,%d,%d", i != 0 ? " , " : "",
                            (unsigned short)record->m_waypoints[i][0],
                            (unsigned short)record->m_waypoints[i][1],
                            (unsigned short)record->m_waypoints[i][2]);
    return String("AddWaypoint(player_id=%d, recipient=%d, waypoints[%d]={%s})",
                  (unsigned char)record->m_player,
                  (int)record->m_object,
                  (unsigned char)record->m_count,
                  waypoints);
}

// 0x806e80
// Each waypoint as "x,y,z", after the first behind " , ".
template <>
String GameCommand<RGE_Command_Add_Waypoint>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Add_Waypoint *>(command));
}

inline String describeRecord(const RGE_Command_Attack_Move *record)
{
    String waypoints;
    for (int i = 0; i < record->m_waypointCount; i++)
        waypoints += String("%s%.10f,%.10f", i != 0 ? " , " : "",
                            (float)record->m_x[i],
                            (float)record->m_y[i]);
    return String("AttackMove(num=%d, waypoints[%d]={%s})",
                  (unsigned char)record->m_count,
                  (unsigned char)record->m_waypointCount,
                  waypoints);
}

// 0x8070c0
// Each waypoint as "x,y", after the first behind " , ".
template <>
String GameCommand<RGE_Command_Attack_Move>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Attack_Move *>(command));
}

inline String describeRecord(const RGE_Command_Attack_Move_Target *record)
{
    String waypoints;
    for (int i = 0; i < record->m_waypointCount; i++)
        waypoints += String("%s%.10f,%.10f", i != 0 ? " , " : "",
                            (float)record->m_x[i],
                            (float)record->m_y[i]);
    return String("AttackMove(num=%d, tId=%d, waypoints[%d]={%s})",
                  (unsigned char)record->m_count,
                  (long)record->m_target,
                  (unsigned char)record->m_waypointCount,
                  waypoints);
}

// 0x8072c0
// As Attack_Move's, with the target (the text is the same kind's).
template <>
String GameCommand<RGE_Command_Attack_Move_Target>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Attack_Move_Target *>(command));
}

inline String describeRecord(const RGE_Command_Auto_Formations *record)
{
    return String("AutoFormation( pId=%d, on=%d)",
                  (unsigned char)record->m_player,
                  (int)record->m_autoFormations);
}

// 0x8074e0
template <>
String GameCommand<RGE_Command_Auto_Formations>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Auto_Formations *>(command));
}

inline String describeRecord(const RGE_Command_Break_Formation *record)
{
    return String("BreakFormation(pId=%d, formId=%d)",
                  (unsigned char)record->m_player,
                  (int)record->m_group);
}

// 0x8075b0
template <>
String GameCommand<RGE_Command_Break_Formation>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Break_Formation *>(command));
}

inline String describeRecord(const RGE_Command_Chapter *record)
{
    return String("SaveChapter(commId=%d)",
                  (unsigned char)record->m_player);
}

// 0x807680
template <>
String GameCommand<RGE_Command_Chapter>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Chapter *>(command));
}

inline String describeRecord(const RGE_Command_Create *record)
{
    return String("Create( obj_cat=%d, pId=%d, loc=%.10f,%.10f,%.10f )",
                  (short)record->m_master,
                  (unsigned char)record->m_player,
                  (float)record->m_x,
                  (float)record->m_y,
                  (float)record->m_z);
}

// 0x807740
template <>
String GameCommand<RGE_Command_Create>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Create *>(command));
}

inline String describeRecord(const RGE_Command_Follow *record)
{
    return String("Follow(num=%d, target=%d)",
                  (unsigned char)record->m_count,
                  (long)record->m_target);
}

// 0x807860
template <>
String GameCommand<RGE_Command_Follow>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Follow *>(command));
}

inline String describeRecord(const RGE_Command_Form_Formation *record)
{
    return String("FormFormation(num=%d, pId=%d, formation=%d)",
                  (unsigned char)record->m_count,
                  (unsigned char)record->m_player,
                  (int)record->m_formation);
}

// 0x807930
template <>
String GameCommand<RGE_Command_Form_Formation>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Form_Formation *>(command));
}

inline String describeRecord(const RGE_Command_Formation_Parameters *record)
{
    return String("FormationParams(pId=%d, lineRatio=%d, colRatio=%d, minColDist=%d, colToLineDist=%d, "
                  "formInfluenceDist=%.10f, breakAutoFormationsBySpeed=%d)",
                  (unsigned char)record->m_player,
                  (int)record->m_lineRatio,
                  (int)record->m_columnRatio,
                  (int)record->m_minColumnDistance,
                  (int)record->m_columnToLineDistance,
                  (float)record->m_influenceDistance,
                  (unsigned char)record->m_breakBySpeed);
}

// 0x807a10
template <>
String GameCommand<RGE_Command_Formation_Parameters>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Formation_Parameters *>(command));
}

inline String describeRecord(const RGE_Command_Give_Attribute *record)
{
    return String("GiveAttr(from=%d, to=%d, attr=%d, amount=%d)",
                  (unsigned char)record->m_player,
                  (unsigned char)record->m_toPlayer,
                  (unsigned char)record->m_attribute,
                  (float)record->m_amount);
}

// 0x807b60
template <>
String GameCommand<RGE_Command_Give_Attribute>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Give_Attribute *>(command));
}

inline String describeRecord(const RGE_Command_Group_AI_Order *record)
{
    return String("GroupAIOrder(pId=%d, issuer=%d, recipientCount=%d, order=%d, pri=%d, tId=%d, tOwner, "
                  "tPos=%.10f,%.10f,%.10f, range=%.10f, immediate=%d, front=%d)",
                  (unsigned char)record->m_player,
                  (unsigned char)record->m_issuer,
                  (unsigned char)record->m_count,
                  (short)record->m_order,
                  (unsigned char)record->m_priority,
                  (int)record->m_target,
                  (unsigned char)record->m_targetPlayer,
                  (float)record->m_x,
                  (float)record->m_y,
                  (float)record->m_z,
                  (float)record->m_range,
                  (unsigned char)record->m_immediate,
                  (unsigned char)record->m_front);
}

// 0x807c60
// Thirteen values for a text whose "tOwner" has no %d (as the executable's).
template <>
String GameCommand<RGE_Command_Group_AI_Order>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Group_AI_Order *>(command));
}

inline String describeRecord(const RGE_Command_Group_Multi_Waypoints *record)
{
    return String("GroupMultWaypoints(num=%d, waypoints=%d)",
                  (unsigned char)record->m_count,
                  (unsigned char)record->m_waypointCount);
}

// 0x807e70
template <>
String GameCommand<RGE_Command_Group_Multi_Waypoints>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Group_Multi_Waypoints *>(command));
}

inline String describeRecord(const RGE_Command_Group_Waypoint *record)
{
    return String("GroupWaypoint(num=%d, commId=%d, x=%d, y=%d )",
                  (unsigned char)record->m_count,
                  (unsigned char)record->m_player,
                  (unsigned short)record->m_x,
                  (unsigned short)record->m_y);
}

// 0x807f40
template <>
String GameCommand<RGE_Command_Group_Waypoint>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Group_Waypoint *>(command));
}

inline String describeRecord(const RGE_Command_Guard *record)
{
    return String("Guard(num=%d, target=%d)",
                  (unsigned char)record->m_count,
                  (long)record->m_target);
}

// 0x808040
template <>
String GameCommand<RGE_Command_Guard>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Guard *>(command));
}

inline String describeRecord(const RGE_Command_Lock_Formation *record)
{
    return String("LockFormation(pId=%d, formId=%d, formType=%d)",
                  (unsigned char)record->m_player,
                  (int)record->m_group,
                  (int)record->m_locked);
}

// 0x808110
template <>
String GameCommand<RGE_Command_Lock_Formation>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Lock_Formation *>(command));
}

inline String describeRecord(const RGE_Command_Multiplayer_Save *record)
{
    return String("MpSave(ExitAfterSave=%d, CommId=%d)",
                  (unsigned char)record->m_restore,
                  (unsigned int)record->m_player);
}

// 0x8081f0
template <>
String GameCommand<RGE_Command_Multiplayer_Save>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Multiplayer_Save *>(command));
}

inline String describeRecord(const RGE_Command_Order *record)
{
    String name;
    switch (record->m_command) {
    case 0:
        name = "Interact";
        break;
    case 2:
        name = "Work";
        break;
    case 3:
        name = "Move";
        break;
    }
    return String("Order(command=%s, num=%d, x=%.10f, y=%.10f, tId=%d, commId=%d )",
                  name,
                  (unsigned char)record->m_count,
                  (float)record->m_x,
                  (float)record->m_y,
                  (long)record->m_target,
                  (unsigned char)record->m_player);
}

// 0x8082c0
// The kind of order named (0 interact, 2 work, 3 move; others none).
template <>
String GameCommand<RGE_Command_Order>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Order *>(command));
}

inline String describeRecord(const RGE_Command_Patrol *record)
{
    String waypoints;
    for (int i = 0; i < record->m_waypointCount; i++)
        waypoints += String("%s%.10f,%.10f", i != 0 ? " , " : "",
                            (float)record->m_x[i],
                            (float)record->m_y[i]);
    return String("Patrol(num=%d, waypoints[%d]={%s})",
                  (unsigned char)record->m_count,
                  (unsigned char)record->m_waypointCount,
                  waypoints);
}

// 0x808460
// As Attack_Move's.
template <>
String GameCommand<RGE_Command_Patrol>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Patrol *>(command));
}

// 0x808660
// The text returned through a lambda called in place (lever
// cn: the executable keeps a flag word for the returned String),
// 1.000 since compare.py scores this instance itself.
template <>
String GameCommand<RGE_Command_Pause>::describe(const char *command)
{
    return [&]() {
        return String("Pause(num=%d)", (unsigned char)*(const unsigned char *)(command + 0x1));
    }();
}

inline String describeRecord(const RGE_Command_Resign *record)
{
    return String("Resign(pId=%d, commId=%d, dropped=%d)",
                  (unsigned char)record->m_player,
                  (unsigned char)record->m_commPlayer,
                  (unsigned char)record->m_flag);
}

// 0x808720
template <>
String GameCommand<RGE_Command_Resign>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Resign *>(command));
}

inline String describeRecord(const RGE_Command_Scout *record)
{
    return String("Scout(num=%d, x=%.10f, y=%.10f)",
                  (unsigned char)record->m_count,
                  (float)record->m_x,
                  (float)record->m_y);
}

// 0x808800
template <>
String GameCommand<RGE_Command_Scout>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Scout *>(command));
}

inline String describeRecord(const RGE_Command_Stop *record)
{
    return String("Stop(num=%d)",
                  (unsigned char)record->m_count);
}

// 0x8088f0
template <>
String GameCommand<RGE_Command_Stop>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Stop *>(command));
}

inline String describeRecord(const RGE_Command_Unit_AI_State *record)
{
    return String("UnitAiState(num=%d, state=%d)",
                  (unsigned char)record->m_count,
                  (unsigned char)record->m_state);
}

// 0x8089b0
template <>
String GameCommand<RGE_Command_Unit_AI_State>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Unit_AI_State *>(command));
}

inline String describeRecord(const RGE_Command_Wheel_Formation *record)
{
    return String("WheelFormation(pId, formId=%d, angle=%d)",
                  (unsigned char)record->m_player,
                  (int)record->m_group,
                  (int)record->m_angle);
}

// 0x808a80
template <>
String GameCommand<RGE_Command_Wheel_Formation>::describe(const char *command)
{
    return describeRecord(reinterpret_cast<const RGE_Command_Wheel_Formation *>(command));
}

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// A formation is wheeled by an angle in degrees, turned into radians.
static const float PI = 3.1415927f;

// The option AH119. Nothing in this build reads it: only its static
// initialiser writes its m_set. The names are ours; they sort as the static
// initialisers' addresses do (the compiler emits a file's initialisers,
// ??__E<name>, in the order of their names): the option's initialiser
// (0x425f40) lies in front of the category's (0x4260a0).
// The time of the last chapter asked for in a multiplayer game (0xdda0c0).
static unsigned int s_lastChapterTime;
// 0x4260a0 (static initialiser 527)
static CommandLineCategory s_commandLineOptions("RGE_Command");   // 0xdda0c4
// 0x425f40 (static initialiser 528)
static FlagCommandLineHandler s_ah119(&s_commandLineOptions, "AH119", "???");   // 0xdda100

// 0x8051c0
// The kinds of command, each made and put in the tree by its number. 0.954:
// only the exception states' numbers differ (the executable counts one more
// state before the tree's); the calls, the stores and their order match.
RGE_Command::RGE_Command(BaseWorld *world, CommHandler *comm) : m_world(world), m_comm(comm)
{
    m_lastCommand = NULL;
    m_lastCommandSize = 0;
    clearCommandedUnits();
    clearAIOrders();
    m_followedObject = -1;
    m_followedTarget = -1;
    m_lastFollowAgainTime = 0;
    m_lastFollowTime = 0;
    m_lastSearchOrderTime = 0;
    m_commandTypes.Insert(new GameCommand<RGE_Command_Order>(0, "RGE_COMMAND_INTERACT"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Order>(2, "RGE_COMMAND_WORK"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Order>(3, "RGE_COMMAND_MOVE"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Stop>(1, "RGE_COMMAND_STOP"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Create>(4, "RGE_COMMAND_CREATE"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Add_Attribute>(5, "RGE_COMMAND_ADD_ATTRIBUTE"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Give_Attribute>(7, "RGE_COMMAND_GIVE_ATTRIBUTE"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_AI_Order>(10, "RGE_COMMAND_AI_ORDER"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Resign>(11, "RGE_COMMAND_RESIGN"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Add_Waypoint>(12, "RGE_COMMAND_ADD_WAYPOINT"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Pause>(13, "RGE_COMMAND_PAUSE"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Group_Waypoint>(16, "RGE_COMMAND_GROUP_WAYPOINT"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Group_AI_Order>(17, "RGE_COMMAND_GROUP_AI_ORDER"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Unit_AI_State>(18, "RGE_COMMAND_UNIT_AI_STATE"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Guard>(19, "RGE_COMMAND_GUARD"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Follow>(20, "RGE_COMMAND_FOLLOW"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Patrol>(21, "RGE_COMMAND_PATROL"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Scout>(22, "RGE_COMMAND_SCOUT"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Form_Formation>(23, "RGE_COMMAND_FORM_FORMATION"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Break_Formation>(24, "RGE_COMMAND_BREAK_FORMATION"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Wheel_Formation>(25, "RGE_COMMAND_WHEEL_FORMATION"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_About_Face_Formation>(26, "RGE_COMMAND_ABOUT_FACE_FORMATION"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Multiplayer_Save>(27, "RGE_COMMAND_SAVE"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Formation_Parameters>(28, "RGE_COMMAND_FORMATION_PARAMETERS"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Auto_Formations>(29, "RGE_COMMAND_AUTO_FORMATIONS"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Lock_Formation>(30, "RGE_COMMAND_LOCK_FORMATION"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Group_Multi_Waypoints>(31, "RGE_COMMAND_GROUP_MULTI_WAYPOINTS"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Chapter>(32, "RGE_COMMAND_CHAPTER"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Attack_Move>(33, "RGE_COMMAND_ATTACK_MOVE"));
    m_commandTypes.Insert(new GameCommand<RGE_Command_Attack_Move_Target>(34, "RGE_COMMAND_ATTACK_MOVE_TARGET"));
}

// 0x8066b0, 0x806740 (deleting)
RGE_Command::~RGE_Command()
{
    m_world = NULL;
    m_comm = NULL;
    if (m_lastCommand != NULL)
        free(m_lastCommand);
}

// 0x808b60
bool RGE_Command::isRepeat(const void *command, int size)
{
    if (m_lastCommand != NULL && m_lastCommandSize == size && *(const char *)m_lastCommand == *(const char *)command
        && (int)(TimeSystem::GetMilliseconds() - m_lastCommandTime) < 500)
        return isSameAsLast(command);
    return false;
}

// 0x808bb0
bool RGE_Command::isSameAsLast(const void *command)
{
    switch (*(const unsigned char *)command) {
    case 0:
    case 2:
    case 3:
        if (isSameOrder((const RGE_Command_Order *)command))
            return true;
        break;
    case 1:
        if (isSameStop((const RGE_Command_Stop *)command))
            return true;
        break;
    }
    return false;
}

// 0x808c00
void RGE_Command::sendAboutFace(WorldPlayerIndexIncludingGaia player, int group)
{
    RGE_Command_About_Face_Formation *command =
        (RGE_Command_About_Face_Formation *)calloc(1, sizeof(RGE_Command_About_Face_Formation));
    if (command == NULL)
        return;
    command->m_command = 26;
    command->m_player = (unsigned char)player.m_value;
    command->m_group = group;
    submit(command, sizeof(RGE_Command_About_Face_Formation), player);
}

// 0x808c40
void RGE_Command::addAttribute(WorldPlayerIndexIncludingGaia player, unsigned char attribute, float amount)
{
    RGE_Command_Add_Attribute *command = (RGE_Command_Add_Attribute *)calloc(1, sizeof(RGE_Command_Add_Attribute));
    command->m_command = 5;
    command->m_attribute = attribute;
    command->m_player = (unsigned char)player.m_value;
    command->m_amount = amount;
    submit(command, sizeof(RGE_Command_Add_Attribute), player);
}

// 0x808c90
void RGE_Command::sendAddWaypoints(WorldPlayerIndexIncludingGaia player, int object, unsigned short (*waypoints)[3],
                                   int count)
{
    RGE_Command_Add_Waypoint *command = (RGE_Command_Add_Waypoint *)calloc(1, 0x28);
    command->m_command = 12;
    command->m_player = (unsigned char)player.m_value;
    command->m_object = object;
    command->m_count = (unsigned char)count;
    for (int i = 0; i < count; i++) {
        command->m_waypoints[i][0] = waypoints[i][0];
        command->m_waypoints[i][1] = waypoints[i][1];
        command->m_waypoints[i][2] = waypoints[i][2];
    }
    submit(command, 0x28, player);
}

// 0x808d10
void RGE_Command::queueAIOrder(int player, int issuer, int unit, int kind, int target, char targetPlayer, float x,
                               float y, float z, float range, char isImmediate, char atFront, char priority)
{
    if (m_aiOrderCount == 200)
        return;
    RGE_Command_AI_Order *order = &m_aiOrders[m_aiOrderCount];
    order->m_player = (char)player;
    order->m_issuer = (char)issuer;
    order->m_unit = unit;
    order->m_priority = priority;
    order->m_target = target;
    order->m_x = x;
    order->m_targetPlayer = targetPlayer;
    order->m_y = y;
    order->m_z = z;
    order->m_immediate = isImmediate;
    order->m_command = 10;
    order->m_count = 1;
    order->m_order = (short)kind;
    order->m_range = range;
    order->m_front = atFront;
    if (kind == 700 || kind == 0x2d9)
        order->m_range = 0;
    m_aiOrderCount++;
}

// 0x808df0
void RGE_Command::sendAttackMove(RGE_Static_Object **objects, short count, unsigned char places, float *xs, float *ys)
{
    if (objects == NULL || count < 1 || places == 0)
        return;
    int size = count * 4 + 0x54;
    RGE_Command_Attack_Move *command = (RGE_Command_Attack_Move *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = objects[i] != NULL ? objects[i]->m_id : -1;
    command->m_count = (unsigned char)count;
    command->m_waypointCount = places;
    command->m_command = 33;
    for (int i = 0; i < places; i++) {
        command->m_x[i] = xs[i];
        command->m_y[i] = ys[i];
    }
    submit(command, size,
           objects[0] != NULL && objects[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(objects[0]->m_owner->m_index)
                                                             : g_nullWorldPlayerIndex);
}

// 0x808f60
void RGE_Command::sendAttackMoveTarget(RGE_Static_Object **objects, short count, RGE_Static_Object *target,
                                       unsigned char places, float *xs, float *ys)
{
    if (objects == NULL || count < 1 || target == NULL)
        return;
    int size = count * 4 + 0x5c;
    RGE_Command_Attack_Move_Target *command = (RGE_Command_Attack_Move_Target *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = objects[i] != NULL ? objects[i]->m_id : -1;
    command->m_count = (unsigned char)count;
    command->m_command = 34;
    command->m_target = target->m_id;
    command->m_waypointCount = places;
    for (int i = 0; i < places; i++) {
        command->m_x[i] = xs[i];
        command->m_y[i] = ys[i];
    }
    submit(command, size,
           objects[0] != NULL && objects[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(objects[0]->m_owner->m_index)
                                                             : g_nullWorldPlayerIndex);
}

// 0x8090e0
void RGE_Command::sendAutoFormations(WorldPlayerIndexIncludingGaia player, int autoFormations)
{
    RGE_Command_Auto_Formations *command =
        (RGE_Command_Auto_Formations *)calloc(1, sizeof(RGE_Command_Auto_Formations));
    if (command == NULL)
        return;
    command->m_command = 29;
    command->m_player = (unsigned char)player.m_value;
    command->m_autoFormations = autoFormations;
    submit(command, sizeof(RGE_Command_Auto_Formations), player);
}

// 0x809120
// The comm player's number is passed as the world player's index the
// command is given for: 0.
void RGE_Command::commandChapter()
{
    if (g_game->getGameOptions().pointer->mMultiPlayerKind == 1) {
        int sinceLast = TimeSystem::GetMilliseconds() - s_lastChapterTime;
        if (s_lastChapterTime != 0 && sinceLast < 15000) {
            g_game->notify(0x95, 0, 0, 0, 0);
            return;
        }
        s_lastChapterTime = TimeSystem::GetMilliseconds();
    }
    RGE_Command_Chapter *command = (RGE_Command_Chapter *)calloc(1, sizeof(RGE_Command_Chapter));
    if (command != NULL) {
        command->m_command = 0x20;
        command->m_player = (unsigned char)m_comm->getLocalPlayerNumber().m_value;
        submit(command, sizeof(RGE_Command_Chapter), WorldPlayerIndexIncludingGaia(0));
    }
}

// 0x809220
void RGE_Command::sendCreate(short master, WorldPlayerIndexIncludingGaia player, float x, float y, float z)
{
    RGE_Command_Create *command = (RGE_Command_Create *)calloc(1, sizeof(RGE_Command_Create));
    command->m_master = master;
    command->m_command = 4;
    command->m_x = x;
    command->m_y = y;
    command->m_player = (unsigned char)player.m_value;
    command->m_z = z;
    submit(command, sizeof(RGE_Command_Create), player);
}

// 0x809280
void RGE_Command::sendFollow(RGE_Static_Object **units, short count, RGE_Static_Object *target)
{
    if (units == NULL || count < 1 || target == NULL)
        return;
    int size = count * 4 + 8;
    RGE_Command_Follow *command = (RGE_Command_Follow *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = units[i] != NULL ? units[i]->m_id : -1;
    command->m_command = 20;
    command->m_count = (unsigned char)count;
    command->m_target = target->m_id;
    submit(command, size,
           units[0] != NULL && units[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(units[0]->m_owner->m_index)
                                                         : g_nullWorldPlayerIndex);
}

// 0x809340
void RGE_Command::sendFormFormation(RGE_Static_Object **units, short count, char player, int formation)
{
    if (units == NULL || count < 1)
        return;
    int size = count * 4 + 8;
    RGE_Command_Form_Formation *command = (RGE_Command_Form_Formation *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = units[i] != NULL ? units[i]->m_id : -1;
    command->m_player = player;
    command->m_command = 23;
    command->m_count = (unsigned char)count;
    command->m_formation = formation;
    submit(command, size,
           units[0] != NULL && units[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(units[0]->m_owner->m_index)
                                                         : g_nullWorldPlayerIndex);
}

// 0x809400
void RGE_Command::sendFormationParameters(WorldPlayerIndexIncludingGaia player, int lineRatio, int columnRatio,
                                          int minColumnDistance, int columnToLineDistance, float influenceDistance,
                                          unsigned char breakBySpeed)
{
    RGE_Command_Formation_Parameters *command =
        (RGE_Command_Formation_Parameters *)calloc(1, sizeof(RGE_Command_Formation_Parameters));
    if (command == NULL)
        return;
    command->m_command = 28;
    command->m_player = (unsigned char)player.m_value;
    command->m_lineRatio = lineRatio;
    command->m_minColumnDistance = minColumnDistance;
    command->m_columnToLineDistance = columnToLineDistance;
    command->m_columnRatio = columnRatio;
    command->m_influenceDistance = influenceDistance;
    command->m_breakBySpeed = breakBySpeed;
    submit(command, sizeof(RGE_Command_Formation_Parameters), player);
}

// 0x809470
// The player is a typed index passed by value (the executable copies it
// into place for the call to submit).
void RGE_Command::giveAttribute(WorldPlayerIndexIncludingGaia player, char toPlayer, char attribute, float amount)
{
    RGE_Command_Give_Attribute *command = (RGE_Command_Give_Attribute *)calloc(1, sizeof(RGE_Command_Give_Attribute));
    command->m_command = 7;
    command->m_player = (char)player.m_value;
    command->m_toPlayer = toPlayer;
    command->m_attribute = attribute;
    command->m_amount = amount;
    submit(command, sizeof(RGE_Command_Give_Attribute), player);
}

// 0x8094c0
// 0.923 (indexed loops through a pointer to the record's array
// taken first): the record's size, the calls, the copies and
// the stores are the executable's in order; it works out the x's and y's
// places in another order and keeps them in other frame slots (layout).
void RGE_Command::sendGroupMultiWaypoints(int *units, short count, short points, short *xs, short *ys,
                                          WorldPlayerIndexIncludingGaia player)
{
    int size = (count + points) * 4 + 3;
    if (units == NULL || count < 1)
        return;
    RGE_Command_Group_Multi_Waypoints *command = (RGE_Command_Group_Multi_Waypoints *)calloc(1, size);
    short *x = (short *)&command->m_units[count];
    short *y = x + points;
    if (command == NULL)
        return;
    int *ids = command->m_units;
    for (int i = 0; i < count; i++)
        ids[i] = units[i];
    for (int i = 0; i < points; i++) {
        x[i] = xs[i];
        y[i] = ys[i];
    }
    command->m_count = (unsigned char)count;
    command->m_command = 31;
    command->m_waypointCount = (unsigned char)points;
    submit(command, size, player);
}

// 0x8095b0
// As commandMove (0x8097d0), for a whole tile.
void RGE_Command::sendGroupWaypoint(RGE_Static_Object **units, short count, int x, int y)
{
    unsigned char sent = (unsigned char)count;
    int size = prepareOrderUnits(units, count, &sent);
    int total = size + 8;
    if (units == NULL || count < 1)
        return;
    RGE_Command_Group_Waypoint *command = (RGE_Command_Group_Waypoint *)calloc(1, total);
    if (command == NULL)
        return;
    if (size > 0) {
        int *ids = command->m_units;
        for (int i = 0; i < count; i++)
            ids[i] = units[i] != NULL ? units[i]->m_id : -1;
    }
    command->m_command = 16;
    command->m_player = (unsigned char)m_comm->getLocalPlayerNumber().m_value;
    if (sent > 0 && units[0] != NULL && units[0]->m_owner->isComputer())
        command->m_player = 0;
    command->m_x = (unsigned short)x;
    command->m_y = (unsigned short)y;
    command->m_count = sent;
    if (submit(command, total,
               units[0] != NULL && units[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(units[0]->m_owner->m_index)
                                                             : g_nullWorldPlayerIndex))
        m_sentUnitsTaken = 1;
}

// 0x8096c0
void RGE_Command::sendGuard(RGE_Static_Object **units, short count, RGE_Static_Object *target)
{
    if (units == NULL || count < 1 || target == NULL)
        return;
    int size = count * 4 + 8;
    RGE_Command_Guard *command = (RGE_Command_Guard *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = units[i] != NULL ? units[i]->m_id : -1;
    command->m_command = 19;
    command->m_count = (unsigned char)count;
    command->m_target = target->m_id;
    submit(command, size,
           units[0] != NULL && units[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(units[0]->m_owner->m_index)
                                                         : g_nullWorldPlayerIndex);
}

// 0x809780
void RGE_Command::sendLockFormation(WorldPlayerIndexIncludingGaia player, int group, int locked)
{
    RGE_Command_Lock_Formation *command = (RGE_Command_Lock_Formation *)calloc(1, sizeof(RGE_Command_Lock_Formation));
    if (command == NULL)
        return;
    command->m_command = 30;
    command->m_group = group;
    command->m_locked = locked;
    command->m_player = (unsigned char)player.m_value;
    submit(command, sizeof(RGE_Command_Lock_Formation), player);
}

// 0x8097d0
// The units' numbers are copied through a pointer to the record's array
// taken first (that local is what gives the executable's loop,
// which runs a second counter down; exact here, as for 0x8095b0
// and 0x809900).
void RGE_Command::commandMove(RGE_Static_Object **units, short count, RGE_Static_Object *target, float x, float y)
{
    if (units == NULL || count < 1)
        return;
    unsigned char sent = (unsigned char)count;
    int size = prepareOrderUnits(units, count, &sent);
    int total = size + 0x14;
    RGE_Command_Order *command = (RGE_Command_Order *)calloc(1, total);
    if (command == NULL)
        return;
    if (size > 0) {
        int *ids = command->m_units;
        for (int i = 0; i < count; i++)
            ids[i] = units[i] != NULL ? units[i]->m_id : -1;
    }
    command->m_target = target != NULL ? target->m_id : -1;
    command->m_command = 3;
    command->m_player = (unsigned char)m_comm->getLocalPlayerNumber().m_value;
    if (sent > 0 && units[0] != NULL && units[0]->m_owner->isComputer())
        command->m_player = 0;
    command->m_x = x;
    command->m_count = sent;
    command->m_y = y;
    if (submit(command, total,
               units[0] != NULL && units[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(units[0]->m_owner->m_index)
                                                             : g_nullWorldPlayerIndex))
        m_sentUnitsTaken = 1;
}

// 0x809900
void RGE_Command::commandInteract(RGE_Static_Object **units, short count, RGE_Static_Object *target, float x, float y)
{
    unsigned char sent = (unsigned char)count;
    int size = prepareOrderUnits(units, count, &sent);
    int total = size + 0x14;
    if (units == NULL || count < 1)
        return;
    RGE_Command_Order *command = (RGE_Command_Order *)calloc(1, total);
    if (command == NULL)
        return;
    if (size > 0) {
        int *ids = command->m_units;
        for (int i = 0; i < count; i++)
            ids[i] = units[i] != NULL ? units[i]->m_id : -1;
    }
    command->m_target = target != NULL ? target->m_id : -1;
    command->m_command = 0;
    command->m_player = (unsigned char)m_comm->getLocalPlayerNumber().m_value;
    if (sent > 0 && units[0] != NULL && units[0]->m_owner->isComputer())
        command->m_player = 0;
    command->m_x = x;
    command->m_count = sent;
    command->m_y = y;
    if (submit(command, total,
               target != NULL ? WorldPlayerIndexIncludingGaia(target->m_owner->m_index) : g_nullWorldPlayerIndex))
        m_sentUnitsTaken = 1;
}

// 0x809a30
void RGE_Command::sendPatrol(RGE_Static_Object **objects, short count, unsigned char places, float *xs, float *ys)
{
    if (objects == NULL || count < 1 || places == 0)
        return;
    int size = count * 4 + 0x54;
    RGE_Command_Patrol *command = (RGE_Command_Patrol *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = objects[i] != NULL ? objects[i]->m_id : -1;
    command->m_count = (unsigned char)count;
    command->m_waypointCount = places;
    command->m_command = 21;
    for (int i = 0; i < places; i++) {
        command->m_x[i] = xs[i];
        command->m_y[i] = ys[i];
    }
    submit(command, size,
           objects[0] != NULL && objects[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(objects[0]->m_owner->m_index)
                                                             : g_nullWorldPlayerIndex);
}

// 0x809ba0
void RGE_Command::sendResign(WorldPlayerIndexIncludingGaia player, CommPlayerIndexIncludingGaia commPlayer,
                             unsigned char flag)
{
    RGE_Command_Resign *command = (RGE_Command_Resign *)calloc(1, sizeof(RGE_Command_Resign));
    command->m_command = 11;
    command->m_player = (unsigned char)player.m_value;
    command->m_commPlayer = (unsigned char)commPlayer.m_value;
    command->m_flag = flag;
    submit(command, sizeof(RGE_Command_Resign), player);
}

// 0x809bf0
void RGE_Command::sendScout(RGE_Static_Object **units, short count, float x, float y)
{
    if (units == NULL || count < 1)
        return;
    int size = count * 4 + 0xc;
    RGE_Command_Scout *command = (RGE_Command_Scout *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = units[i] != NULL ? units[i]->m_id : -1;
    command->m_x = x;
    command->m_command = 22;
    command->m_count = (unsigned char)count;
    command->m_y = y;
    submit(command, size,
           units[0] != NULL && units[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(units[0]->m_owner->m_index)
                                                         : g_nullWorldPlayerIndex);
}

// 0x809cb0
void RGE_Command::sendStop(RGE_Static_Object **units, short count)
{
    int size = count * 4 + 2;
    if (units == NULL || count < 1)
        return;
    RGE_Command_Stop *command = (RGE_Command_Stop *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = units[i] != NULL ? units[i]->m_id : -1;
    command->m_command = 1;
    command->m_count = (unsigned char)count;
    submit(command, size,
           units[0] != NULL && units[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(units[0]->m_owner->m_index)
                                                         : g_nullWorldPlayerIndex);
}

// 0x809d50
void RGE_Command::sendStance(RGE_Static_Object **units, short count, unsigned char stance)
{
    if (units == NULL || count < 1)
        return;
    int size = count * 4 + 3;
    RGE_Command_Unit_AI_State *command = (RGE_Command_Unit_AI_State *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = units[i] != NULL ? units[i]->m_id : -1;
    command->m_state = stance;
    command->m_command = 18;
    command->m_count = (unsigned char)count;
    submit(command, size,
           units[0] != NULL && units[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(units[0]->m_owner->m_index)
                                                         : g_nullWorldPlayerIndex);
}

// 0x809e00
void RGE_Command::sendWheel(WorldPlayerIndexIncludingGaia player, int group, int angle)
{
    RGE_Command_Wheel_Formation *command = (RGE_Command_Wheel_Formation *)calloc(1, sizeof(RGE_Command_Wheel_Formation));
    if (command == NULL)
        return;
    command->m_command = 25;
    command->m_group = group;
    command->m_angle = angle;
    command->m_player = (unsigned char)player.m_value;
    submit(command, sizeof(RGE_Command_Wheel_Formation), player);
}

// 0x809e50
void RGE_Command::sendWork(RGE_Static_Object **units, short count, RGE_Static_Object *target, float x, float y)
{
    int size = count * 4 + 0x14;
    if (units == NULL || count < 1)
        return;
    RGE_Command_Order *command = (RGE_Command_Order *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = units[i] != NULL ? units[i]->m_id : -1;
    command->m_target = target != NULL ? target->m_id : -1;
    command->m_x = x;
    command->m_command = 2;
    command->m_count = (unsigned char)count;
    command->m_y = y;
    submit(command, size,
           units[0] != NULL && units[0]->m_owner != NULL ? WorldPlayerIndexIncludingGaia(units[0]->m_owner->m_index)
                                                         : g_nullWorldPlayerIndex);
}

// 0x809f20
void RGE_Command::sendWorkByIds(WorldPlayerIndexIncludingGaia player, int *units, int count, int target,
                               int targetPlayer, float x, float y)
{
    if (units == NULL || count < 1)
        return;
    int size = count * 4 + 0x14;
    RGE_Command_Order *command = (RGE_Command_Order *)calloc(1, size);
    int *unit = command->m_units;
    if (command == NULL)
        return;
    for (int i = 0; i < count; i++)
        unit[i] = units[i];
    command->m_x = x;
    command->m_target = target;
    command->m_command = 2;
    command->m_count = (unsigned char)count;
    command->m_y = y;
    submit(command, size, player);
}

// 0x809fb0
void RGE_Command::executeSave(RGE_Command_Multiplayer_Save *command)
{
    m_comm->executeSaveCommand(command->m_restore != 0, CommPlayerIndexIncludingGaia(command->m_player));
}

// 0x809fe0
void RGE_Command::execute(void *command)
{
    switch (*(unsigned char *)command) {
    case 0:
        executeInteract((RGE_Command_Order *)command);
        return;
    case 1:
        executeStop((RGE_Command_Stop *)command);
        return;
    case 2:
        executeWork((RGE_Command_Order *)command);
        return;
    case 3:
        executeMove((RGE_Command_Order *)command);
        return;
    case 4:
        executeCreateObject((RGE_Command_Create *)command);
        return;
    case 5:
        executeAddAttribute((RGE_Command_Add_Attribute *)command);
        return;
    case 7:
        executeGift((RGE_Command_Give_Attribute *)command);
        return;
    case 10:
        executeAIOrder((RGE_Command_AI_Order *)command);
        return;
    case 11:
        executeResign((RGE_Command_Resign *)command);
        return;
    case 12:
        executeAddWaypoint((RGE_Command_Add_Waypoint *)command);
        return;
    case 16:
        executeGroupWaypoint((RGE_Command_Group_Waypoint *)command);
        return;
    case 17:
        executeGroupAIOrder((RGE_Command_Group_AI_Order *)command);
        return;
    case 18:
        executeUnitAIState((RGE_Command_Unit_AI_State *)command);
        return;
    case 19:
        executeGuard((RGE_Command_Guard *)command);
        return;
    case 20:
        executeFollow((RGE_Command_Follow *)command);
        return;
    case 21:
        executePatrol((RGE_Command_Patrol *)command);
        return;
    case 22:
        executeScout((RGE_Command_Scout *)command);
        return;
    case 23:
        executeFormFormation((RGE_Command_Form_Formation *)command);
        return;
    case 24:
        executeBreakFormation((RGE_Command_Break_Formation *)command);
        return;
    case 25:
        executeWheelFormation((RGE_Command_Wheel_Formation *)command);
        return;
    case 26:
        executeAboutFaceFormation((RGE_Command_About_Face_Formation *)command);
        return;
    case 27:
        executeSave((RGE_Command_Multiplayer_Save *)command);
        return;
    case 28:
        executeFormationParameters((RGE_Command_Formation_Parameters *)command);
        return;
    case 29:
        executeAutoFormations((RGE_Command_Auto_Formations *)command);
        return;
    case 30:
        executeLockFormation((RGE_Command_Lock_Formation *)command);
        return;
    case 31:
        executeGroupMultiWaypoints((RGE_Command_Group_Multi_Waypoints *)command);
        return;
    case 32:
        executeChapter((RGE_Command_Chapter *)command);
        return;
    case 33:
        executeAttackMove((RGE_Command_Attack_Move *)command);
        return;
    case 34:
        executeAttackMoveTarget((RGE_Command_Attack_Move_Target *)command);
        return;
    }
}

// 0x80a190
void RGE_Command::executeAboutFaceFormation(RGE_Command_About_Face_Formation *command)
{
    BUnitGroup *group = m_world->getUnitGroup(command->m_group);
    if (group != NULL)
        group->turnAbout();
}

// 0x80a1b0
void RGE_Command::executeAddAttribute(RGE_Command_Add_Attribute *command)
{
    if (m_comm->m_commandLog.m_replaying || m_world->m_players[command->m_player]->isComputer()
        || g_game->getGameOptions().pointer->mCheatsEnabled || g_game->isDeveloperMode())
        m_world->m_players[command->m_player]->setAttribute(command->m_attribute, command->m_amount, 0);
}

// 0x80a2b0
// The object must still be there; the waypoints go to its owner's slot 13.
void RGE_Command::executeAddWaypoint(RGE_Command_Add_Waypoint *command)
{
    if (m_world->getObject(command->m_object) != NULL)
        m_world->m_players[command->m_player]->addWaypoints(command->m_object, command->m_waypoints,
                                                            command->m_count);
}

// 0x80a2f0
// Each unit of the order (the one at +0x4, or the list behind the record)
// still in the world: its target is told to the computer players (an
// exploration's or a search's, 0x2c1 and 0x2c2, at most once a minute), its
// numbers are cleared and its player's AI gives it the order. An attack
// (700, 0x2d9) takes the unit's own range.
void RGE_Command::executeAIOrder(RGE_Command_AI_Order *command)
{
    int count = command->m_count;
    int *units = count > 1 ? (int *)(command + 1) : NULL;
    for (int i = 0; i < count; i++) {
        int id = count == 1 ? command->m_unit : units[i];
        RGE_Static_Object *unit = m_world->getObject(id);
        if (unit != NULL) {
            if (command->m_order == 700 || command->m_order == 0x2d9)
                command->m_range = unit->getMaxRange();
            if (command->m_order == 0x2c1 || command->m_order == 0x2c2) {
                unsigned int now = TimeSystem::GetMilliseconds();
                if (now - m_lastSearchOrderTime > 60000) {
                    followCommand(id, command->m_target, -1.0f, -1.0f);
                    m_lastSearchOrderTime = now;
                }
            } else {
                followCommand(id, command->m_target, -1.0f, -1.0f);
            }
            unit->clearNumbers();
            m_world->m_players[(unsigned char)command->m_player]->aiOrder(
                (unsigned char)command->m_issuer, id, command->m_order, command->m_target,
                (unsigned char)command->m_targetPlayer, command->m_x, command->m_y, command->m_z,
                command->m_range, (unsigned char)command->m_immediate, (unsigned char)command->m_front,
                (unsigned char)command->m_priority);
        }
    }
}

// 0x80a450
// The units are cut into groups as for a move, toward the last waypoint.
// Each group takes the waypoints a tile or more from the one before
// (starting from where it is), the last as where it goes. Each unit left
// alone leaves its group, stops, is told the others went with it, and takes
// the same waypoints itself (slot 127, the last through slot 96); its AI
// remembers an attack move (0x2dd, 600) toward the record's waypoint after
// the last.
void RGE_Command::executeAttackMove(RGE_Command_Attack_Move *command)
{
    unsigned int count = command->m_count;
    resetCommandedUnitsAI(command->m_units, count);
    g_orderGroupCount = 0;
    g_unitGrouping.groupOrderedUnits(command->m_units, count, NULL, command->m_x[command->m_waypointCount - 1],
                              command->m_y[command->m_waypointCount - 1], 1);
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
                if (group != NULL) {
                    if (g_orderGroupCount < 60)
                        g_orderGroupNumbers[g_orderGroupCount++] = group->m_number;
                    group->m_differentiatorId = g_nextDifferentiatorId;
                    int kept = 0;
                    float xs[10];
                    float ys[10];
                    float lastX = group->getPosition()[0];
                    float lastY = group->getPosition()[2];
                    unsigned int waypoints = command->m_waypointCount;
                    if (waypoints != 0) {
                        for (unsigned int w = 0; w < waypoints; w++) {
                            float x = command->m_x[w];
                            float y = command->m_y[w];
                            float dx = x - lastX;
                            float dy = y - lastY;
                            if (dx >= 1.0f || dx <= -1.0f || dy >= 1.0f || dy <= -1.0f) {
                                xs[kept] = x;
                                ys[kept] = y;
                                kept++;
                                lastY = y;
                                lastX = x;
                            }
                        }
                        if (kept > 0) {
                            for (int j = 0; j < kept - 1; j++)
                                group->addWaypoint(xs[j], ys[j]);
                            group->moveToPlace(NULL, xs[kept - 1], ys[kept - 1], 0.0f, 1, 1, 1);
                        }
                    }
                }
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
            unit->clearWaypoints();
            unit->clearNumbers();
            unit->vfunc_83(1);
            for (int j = 0; j < g_unitGrouping.m_aloneCount; j++) {
                if (j != i)
                    unit->addToPathingGroup(g_unitGrouping.getAloneUnit(j));
            }
            int kept = 0;
            float xs[10];
            float ys[10];
            float lastX = unit->m_x;
            float lastY = unit->m_y;
            unsigned int waypoints = command->m_waypointCount;
            if (waypoints != 0) {
                for (unsigned int w = 0; w < waypoints; w++) {
                    float x = command->m_x[w];
                    float y = command->m_y[w];
                    float dx = x - lastX;
                    float dy = y - lastY;
                    if (dx >= 1.0f || dx <= -1.0f || dy >= 1.0f || dy <= -1.0f) {
                        xs[kept] = x;
                        ys[kept] = y;
                        kept++;
                        lastX = x;
                        lastY = y;
                    }
                }
                if (kept != 0) {
                    for (int j = 0; j < kept - 1; j++)
                        unit->addWaypoint(xs[j], ys[j], unit->m_z);
                    unit->moveToPlace(xs[kept - 1], ys[kept - 1], unit->m_z, 0, 0, 0);
                    if (unit->getUnitAI() != NULL) {
                        unit->getUnitAI()->setOrder(0x2dd, 1);
                        unit->getUnitAI()->setCurrentAction(600);
                        // TODO(decomp): the executable reads the waypoint after
                        // the last one (index m_waypointCount), past the
                        // record's waypoints.
                        unit->getUnitAI()->setCurrentTarget(-1, -1, command->m_x[command->m_waypointCount],
                                                        command->m_y[command->m_waypointCount], unit->m_z);
                    }
                }
            }
        }
    }
}

// 0x80a950
// As an attack move, toward an object (when it is still in the world): each
// group takes the waypoints a tile or more apart, then the object as its
// last. Each unit left alone stops, takes the waypoints, attacks the object
// (slot 95), and its AI remembers an attack move on it (0x2bc, 600) from its
// place to the object's.
void RGE_Command::executeAttackMoveTarget(RGE_Command_Attack_Move_Target *command)
{
    RGE_Static_Object *target = g_game->world->getObject(command->m_target);
    if (target == NULL)
        return;
    unsigned int count = command->m_count;
    resetCommandedUnitsAI(command->m_units, count);
    g_orderGroupCount = 0;
    g_unitGrouping.groupOrderedUnits(command->m_units, count, NULL, -1.0f, -1.0f, 0);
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
                if (group != NULL) {
                    if (g_orderGroupCount < 60)
                        g_orderGroupNumbers[g_orderGroupCount++] = group->m_number;
                    group->m_differentiatorId = g_nextDifferentiatorId;
                    int kept = 0;
                    float xs[10];
                    float ys[10];
                    float lastX = group->getPosition()[0];
                    float lastY = group->getPosition()[2];
                    for (unsigned int w = 0; w < command->m_waypointCount; w++) {
                        float x = command->m_x[w];
                        float y = command->m_y[w];
                        float dx = x - lastX;
                        float dy = y - lastY;
                        if (dx >= 1.0f || dx <= -1.0f || dy >= 1.0f || dy <= -1.0f) {
                            xs[kept] = x;
                            ys[kept] = y;
                            kept++;
                            lastY = y;
                            lastX = x;
                        }
                    }
                    for (int j = 0; j < kept; j++)
                        group->addWaypoint(xs[j], ys[j]);
                    group->attackObject(target, target->getPositionVector().x, target->getPositionVector().z);
                }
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
            unit->clearWaypoints();
            unit->clearNumbers();
            unit->vfunc_83(1);
            for (int j = 0; j < g_unitGrouping.m_aloneCount; j++) {
                if (j != i)
                    unit->addToPathingGroup(g_unitGrouping.getAloneUnit(j));
            }
            int kept = 0;
            float xs[10];
            float ys[10];
            float lastX = unit->m_x;
            float lastY = unit->m_y;
            for (unsigned int w = 0; w < command->m_waypointCount; w++) {
                float x = command->m_x[w];
                float y = command->m_y[w];
                float dx = x - lastX;
                float dy = y - lastY;
                if (dx >= 1.0f || dx <= -1.0f || dy >= 1.0f || dy <= -1.0f) {
                    xs[kept] = x;
                    ys[kept] = y;
                    kept++;
                    lastX = x;
                    lastY = y;
                }
            }
            for (int j = 0; j < kept; j++)
                unit->addWaypoint(xs[j], ys[j], unit->m_z);
            unit->attackObject(command->m_target, 1);
            if (unit->getUnitAI() != NULL) {
                unit->getUnitAI()->setOrder(0x2bc, 1);
                unit->getUnitAI()->setCurrentAction(600);
                unit->getUnitAI()->setCurrentTarget(command->m_target, target->m_master->m_objectClass, target->m_x,
                                                target->m_y, target->m_z);
                unit->getUnitAI()->addOrderHistory(0x2bc, 600, unit->getPositionVector(), command->m_target,
                                                target->getPositionVector());
                unit->getUnitAI()->m_isAutoAttack = 0;
                unit->getUnitAI()->clearNotifiesAfterOrder();
            }
        }
    }
}

// 0x80ae90
void RGE_Command::executeAutoFormations(RGE_Command_Auto_Formations *command)
{
    if ((int)command->m_player < (int)m_world->m_players.size())
        m_world->m_players[command->m_player]->m_autoFormations = command->m_autoFormations;
}

// 0x80aed0
// The group is taken apart; the screen's panels follow when it is the viewed
// player's.
void RGE_Command::executeBreakFormation(RGE_Command_Break_Formation *command)
{
    m_world->deleteUnitGroup(command->m_group);
    if (m_world->m_players[command->m_player]->isViewedPlayer() && g_gameScreen != NULL)
        g_gameScreen->updateSelection();
}

// 0x80af20
// A chapter of a recorded game: the game's screen tells of it, naming the
// player who marked it, and the game repaints. The world then asks to be
// written (0xaf4724) either way. 0.911 (the flag
// read into a local first, as the executable tests it in a register); the
// calls and their order match, the executable's frame is 4 bytes larger
// (its top word unused; tried: the flag or the screen as a one-element
// array, lever s, 0.883 and 0.911).
void RGE_Command::executeChapter(RGE_Command_Chapter *command)
{
    bool recording = m_comm->m_commandLog.m_recording;
    if (recording) {
        GameScreen *screen = g_gameScreen;
        if (screen != NULL)
            screen->showSaveProgress(
                1, m_comm->getPlayerName(CommPlayerIndexIncludingGaia(command->m_player)).m_name.cString(), 1);
        g_game->repaint();
    }
    g_chapterPending = 1;
}

// 0x80aff0
// A flying master's object is made at the record's height.
void RGE_Command::executeCreateObject(RGE_Command_Create *command)
{
    m_world->m_players[command->m_player]->createObject(command->m_master, command->m_x, command->m_y, command->m_z, 1);
}

// 0x80b040
// Each unit leaves its group and is told to follow the object (order 0x2c8)
// within half its line of sight.
void RGE_Command::executeFollow(RGE_Command_Follow *command)
{
    RGE_Static_Object *target = m_world->getObject(command->m_target);
    unsigned int count = command->m_count;
    int *units = command->m_units;
    resetCommandedUnitsAI(units, count);
    for (; count != 0; count--) {
        RGE_Static_Object *unit = getObject(*units);
        if (unit != NULL) {
            m_world->deleteUnitGroup(unit->m_unitGroupId);
            if (unit->getUnitAI() != NULL)
                unit->getUnitAI()->m_formationType = 2;
            if (unit->getUnitAI() != NULL)
                unit->getUnitAI()->order(unit->m_owner->m_index, 0x2c8, command->m_target, target->m_owner->m_index,
                                         target->m_x, target->m_y, target->m_z,
                                         unit->m_master->m_lineOfSight / 2.0f, 1, 0, 100);
        }
        units++;
    }
}

// 0x80b160
// Each unit guarding or following (orders 0x2bd, 0x2c8) stops it first. The
// units are then cut into groups as for a move: each group (reused when it
// is exactly those units) takes the formation; a group made anew checks its
// units again. The game's screen is updated when the player is the one the
// world is seen from.
void RGE_Command::executeFormFormation(RGE_Command_Form_Formation *command)
{
    int count = command->m_count;
    int *units = command->m_units;
    if (units == NULL || count == 0)
        return;
    for (unsigned int left = count; left != 0; left--, units++) {
        RGE_Static_Object *unit = getObject(*units);
        if (unit != NULL && unit->getUnitAI() != NULL) {
            int order = unit->getUnitAI()->getOrder();
            if (order == 0x2bd || order == 0x2c8) {
                unit->clearNumbers();
                unit->stop();
                unit->stopAndResetPath();
            }
        }
    }
    g_orderGroupCount = 0;
    g_unitGrouping.groupOrderedUnits(command->m_units, count, NULL, -1.0f, -1.0f, 1);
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
                    for (int j = 0; j < groupCount; j++) {
                        group->addUnit(groupUnits[j], -1, false);
                        // TODO(decomp): the executable looks up the unit at
                        // the group's index (i), not at the unit's (j).
                        RGE_Static_Object *unit = m_world->getObject(groupUnits[i]);
                        if (unit != NULL && unit->getUnitAI() != NULL) {
                            int order = unit->getUnitAI()->getOrder();
                            if (order == 0x2bd || order == 0x2c8) {
                                unit->clearNumbers();
                                unit->stop();
                                unit->stopAndResetPath();
                            }
                        }
                    }
                    group->updateUnitStatistics(0);
                    group->setInitialPosition();
                }
                if (g_orderGroupCount < 60)
                    g_orderGroupNumbers[g_orderGroupCount++] = group->m_number;
                group->m_differentiatorId = g_nextDifferentiatorId;
                group->setFormation(command->m_formation);
            }
        }
    }
    for (int i = 0; i < g_orderGroupCount; i++) {
        BUnitGroup *group = m_world->getUnitGroup(g_orderGroupNumbers[i]);
        if (group != NULL)
            group->setMergeGroups(g_orderGroupNumbers, g_orderGroupCount);
    }
    g_nextDifferentiatorId++;
    if (m_world->m_players[command->m_player]->isViewedPlayer() && g_gameScreen != NULL)
        g_gameScreen->updateSelection();
}

// 0x80b430
// The player's formations' distances, the screen's panels following when it
// is the viewed player's.
void RGE_Command::executeFormationParameters(RGE_Command_Formation_Parameters *command)
{
    if ((int)command->m_player < (int)m_world->m_players.size()) {
        m_world->m_players[command->m_player]->setFormationParameters(
            command->m_lineRatio, command->m_columnRatio, command->m_minColumnDistance,
            command->m_columnToLineDistance, command->m_influenceDistance, command->m_breakBySpeed);
        if (m_world->m_players[command->m_player]->isViewedPlayer() && g_gameScreen != NULL)
            g_gameScreen->updateSelection();
    }
}

// 0x80b4e0
// A gift the giver can afford: the amount goes from the giver's attribute
// to the receiver's, the game is told (7) and the receiver hears of it (its
// slot 70, message 0x20a).
void RGE_Command::executeGift(RGE_Command_Give_Attribute *command)
{
    WorldPlayer *giver = m_world->m_players[command->m_player].get();
    if (command->m_amount <= giver->m_attributes[command->m_attribute]) {
        giver->setAttribute(command->m_attribute, -command->m_amount, 0);
        m_world->m_players[command->m_toPlayer]->setAttribute(command->m_attribute, command->m_amount, 0);
        g_game->notify(7, command->m_player, command->m_toPlayer, command->m_attribute, (int)command->m_amount);
        m_world->m_players[command->m_toPlayer]->notify(
            command->m_player, command->m_toPlayer, 0x20a, command->m_attribute, (int)command->m_amount, 0);
    }
}

// 0x80b5c0
// Each unit still in the world gets the order from its player's AI, at the
// order's place (a -1 coordinate is the unit's own).
void RGE_Command::executeGroupAIOrder(RGE_Command_Group_AI_Order *command)
{
    unsigned int count = command->m_count;
    int *units = command->m_units;
    followCommandOfUnits(units, count, command->m_target, -1.0f, -1.0f);
    for (; count != 0; count--, units++) {
        RGE_Static_Object *unit = getObject(*units);
        if (unit != NULL) {
            float x = command->m_x;
            if (x == -1.0f)
                x = unit->m_x;
            float y = command->m_y;
            if (y == -1.0f)
                y = unit->m_y;
            float z = command->m_z;
            if (z == -1.0f)
                z = unit->m_z;
            unit->clearNumbers();
            m_world->m_players[command->m_player]->aiOrder((unsigned char)command->m_issuer, unit->m_id, command->m_order,
                                                           command->m_target, (unsigned char)command->m_targetPlayer, x, y,
                                                           z, command->m_range, (unsigned char)command->m_immediate,
                                                           (unsigned char)command->m_front,
                                                           (unsigned char)command->m_priority);
        }
    }
}

// 0x80b700
// As a group waypoint, with several: each group takes them all, at the
// tiles' centres, and each lone unit that moves takes them one at a time
// through its player. Its speed is tested in single precision and in the
// executable's sense (a speed that is not a number moves; 0.977;
// `0.0 < speed` would compare doubles).
void RGE_Command::executeGroupMultiWaypoints(RGE_Command_Group_Multi_Waypoints *command)
{
    unsigned int count = command->m_count;
    unsigned int waypoints = command->m_waypointCount;
    unsigned short *xs = (unsigned short *)((char *)command + 3 + count * 4);
    unsigned short *ys = (unsigned short *)((char *)command + 3 + (waypoints + count * 2) * 2);
    g_orderGroupCount = 0;
    g_unitGrouping.groupOrderedUnits(command->m_units, count, NULL, -1.0f, -1.0f, 0);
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
                for (unsigned int j = 0; j < waypoints; j++)
                    group->addWaypoint((float)xs[j] + 0.5f, (float)ys[j] + 0.5f);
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
            if (unit->m_master->m_masterType >= 30 && !(0.0f >= ((RGE_Master_Moving_Object *)unit->m_master)->m_speed)
                && waypoints != 0) {
                for (unsigned int j = 0; j < waypoints; j++) {
                    unsigned short waypoint[1][3];
                    waypoint[0][0] = xs[j];
                    waypoint[0][1] = ys[j];
                    waypoint[0][2] = 0;
                    unit->m_owner->addWaypoints(unit->m_id, waypoint, 1);
                }
            }
        }
    }
}

// 0x80ba00
// The units are cut into groups as for a move: each group (reused when it
// is exactly those units) takes the waypoint at the tile's centre. Each unit
// left alone leaves its group, and one that moves (class 30 or more, with a
// speed) takes the waypoint through its player (slot 13).
// The speed's test single and in the executable's sense, as
// executeGroupMultiWaypoints' (0.990).
void RGE_Command::executeGroupWaypoint(RGE_Command_Group_Waypoint *command)
{
    int *units = getCommandedUnits(WorldPlayerIndexIncludingGaia(command->m_player), &command->m_count, command, 8);
    g_orderGroupCount = 0;
    g_unitGrouping.groupOrderedUnits(units, command->m_count, NULL, -1.0f, -1.0f, 0);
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
                group->addWaypoint((float)command->m_x + 0.5f, (float)command->m_y + 0.5f);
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
            if (unit->m_master->m_masterType >= 30
                && !(0.0f >= ((RGE_Master_Moving_Object *)unit->m_master)->m_speed)) {
                unsigned short waypoint[1][3];
                waypoint[0][0] = command->m_x;
                waypoint[0][1] = command->m_y;
                waypoint[0][2] = 0;
                unit->m_owner->addWaypoints(unit->m_id, waypoint, 1);
            }
        }
    }
}

// 0x80bc90
// Each unit leaves its group and is told to guard the object (order 0x2bd)
// within 2.5 tiles.
void RGE_Command::executeGuard(RGE_Command_Guard *command)
{
    RGE_Static_Object *target = m_world->getObject(command->m_target);
    unsigned int count = command->m_count;
    int *units = command->m_units;
    resetCommandedUnitsAI(units, count);
    for (; count != 0; count--) {
        RGE_Static_Object *unit = getObject(*units);
        if (unit != NULL) {
            m_world->deleteUnitGroup(unit->m_unitGroupId);
            if (unit->getUnitAI() != NULL)
                unit->getUnitAI()->m_formationType = 2;
            if (unit->getUnitAI() != NULL)
                unit->getUnitAI()->order(unit->m_owner->m_index, 0x2bd, command->m_target, target->m_owner->m_index,
                                         target->m_x, target->m_y, target->m_z, 2.5f, 1, 0, 100);
        }
        units++;
    }
}

// 0x80bd90
// Only the group's own player locks it.
void RGE_Command::executeLockFormation(RGE_Command_Lock_Formation *command)
{
    BUnitGroup *group = m_world->getUnitGroup(command->m_group);
    if (group != NULL && group->m_owner == command->m_player)
        group->setFormation(command->m_locked);
}

// 0x80bdd0
// The units the player has are cut into groups that move together and units
// left alone. Each group (reused when it is exactly those units) moves to the
// target or the place, and the groups are told of each other. Lone units
// that move (a master of class 30 or more with a speed) and stand within 8
// tiles of each other keep their places around their centre, inside the map;
// otherwise each goes to the place itself. A replayed game tells the first
// unit's move to the computer players (with no place when it is far). 0.992
// with the two distances taken first, the speeds tested as
// floats and the map's edges as doubles, the made flag an int, and each
// branch making its own call with its target (lever n); what is left is
// the order of a few loads.
void RGE_Command::executeMove(RGE_Command_Order *command)
{
    int *units = getCommandedUnits(WorldPlayerIndexIncludingGaia(command->m_player), &command->m_count, command, 0x14);
    int count = command->m_count;
    RGE_Static_Object *target = getCommandTarget(command);
    resetCommandedUnitsAI(units, count);
    if (count != 0 && m_comm->m_commandLog.m_replaying) {
        RGE_Static_Object *first = getObject(units[0]);
        if (first != NULL) {
            float x = command->m_x;
            float y = command->m_y;
            int dx = abs((int)(first->m_x - x));
            int dy = abs((int)(first->m_y - y));
            if (dx >= 9 || dy >= 9) {
                x = -1.0f;
                y = -1.0f;
            }
            followCommand(first->m_id, -1, x, y);
        }
    }
    g_orderGroupCount = 0;
    g_unitGrouping.groupOrderedUnits(units, count, target, command->m_x, command->m_y, 1);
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
                made = true;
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
                group->moveToPlace(target, command->m_x, command->m_y, 0.0f, 0, 1, 0);
            }
        }
    }
    for (int i = 0; i < g_orderGroupCount; i++) {
        BUnitGroup *group = m_world->getUnitGroup(g_orderGroupNumbers[i]);
        if (group != NULL)
            group->setMergeGroups(g_orderGroupNumbers, g_orderGroupCount);
    }
    g_nextDifferentiatorId++;
    if (g_unitGrouping.m_aloneCount > 1) {
        float minX = 10000.0f;
        float maxX = 0.0f;
        float minY = 10000.0f;
        float maxY = 0.0f;
        float centreX = 0.0f;
        float centreY = 0.0f;
        int moving = 0;
        for (int i = 0; i < g_unitGrouping.m_aloneCount; i++) {
            RGE_Static_Object *unit = m_world->getObject(g_unitGrouping.getAloneUnit(i));
            if (unit != NULL) {
                BUnitGroup *group;
                if (unit->m_unitGroupId != -1 && (group = m_world->getUnitGroup(unit->m_unitGroupId)) != NULL)
                    group->removeUnit(unit->m_id);
                if (unit->m_master->m_masterType >= 30
                    && !(((RGE_Master_Moving_Object *)unit->m_master)->m_speed <= 0.0f)) {
                    float x = unit->m_x;
                    moving++;
                    if (x < minX)
                        minX = x;
                    else if (x > maxX)
                        maxX = x;
                    float y = unit->m_y;
                    if (y < minY)
                        minY = y;
                    else if (y > maxY)
                        maxY = y;
                    centreX = x + centreX;
                    centreY = y + centreY;
                }
            }
        }
        if (maxX - minX <= 8.0f && maxY - minY <= 8.0f) {
            if (moving > 0) {
                centreX = centreX / (float)moving;
                centreY = centreY / (float)moving;
            }
            for (int i = 0; i < g_unitGrouping.m_aloneCount; i++) {
                RGE_Static_Object *unit = m_world->getObject(g_unitGrouping.getAloneUnit(i));
                if (unit == NULL)
                    continue;
                BUnitGroup *group;
                if (unit->m_unitGroupId != -1 && (group = m_world->getUnitGroup(unit->m_unitGroupId)) != NULL)
                    group->removeUnit(unit->m_id);
                if (unit->m_master->m_masterType < 30
                    || ((RGE_Master_Moving_Object *)unit->m_master)->m_speed <= 0.0f)
                    continue;
                unit->clearNumbers();
                unit->vfunc_83(1);
                for (int j = 0; j < g_unitGrouping.m_aloneCount; j++) {
                    if (j != i)
                        unit->addToPathingGroup(g_unitGrouping.getAloneUnit(j));
                }
                float x = (unit->m_x - centreX) + command->m_x;
                float y = (unit->m_y - centreY) + command->m_y;
                if (x < 0.0)
                    x = 1.0f;
                else if (x >= (float)unit->m_owner->m_world->m_map->m_width)
                    x = (float)unit->m_owner->m_world->m_map->m_width - 1.0f;
                if (y < 0.0)
                    y = 1.0f;
                else if (y >= (float)unit->m_owner->m_world->m_map->m_height)
                    y = (float)unit->m_owner->m_world->m_map->m_height - 1.0f;
                if (target != NULL && (target->m_master->m_radiusX > 0.0 || target->m_master->m_radiusY > 0.0))
                    unit->moveTo(target, x, y, 0);
                else
                    unit->moveTo(NULL, x, y, 0);
                if (unit->getUnitAI() != NULL) {
                    unit->getUnitAI()->setOrder(0x2c6, 1);
                    unit->getUnitAI()->setCurrentAction(0x262);
                    if (target != NULL
                        && (target->m_master->m_radiusX > 0.0 || target->m_master->m_radiusY > 0.0))
                        unit->getUnitAI()->setCurrentTarget(target->m_id, target->m_master->m_objectClass, x, y, 0);
                    else
                        unit->getUnitAI()->setCurrentTarget(-1, -1, x, y, 0);
                }
            }
            return;
        }
    }
    for (int i = 0; i < g_unitGrouping.m_aloneCount; i++) {
        RGE_Static_Object *unit = m_world->getObject(g_unitGrouping.getAloneUnit(i));
        if (unit == NULL)
            continue;
        BUnitGroup *group;
        if (unit->m_unitGroupId != -1 && (group = m_world->getUnitGroup(unit->m_unitGroupId)) != NULL)
            group->removeUnit(unit->m_id);
        if (unit->m_master->m_masterType < 30 || ((RGE_Master_Moving_Object *)unit->m_master)->m_speed <= 0.0f)
            continue;
        unit->clearNumbers();
        unit->vfunc_83(1);
        for (int j = 0; j < g_unitGrouping.m_aloneCount; j++) {
            if (j != i)
                unit->addToPathingGroup(g_unitGrouping.getAloneUnit(j));
        }
        char moved = unit->moveTo(target, command->m_x, command->m_y, 0);
        if (unit->getUnitAI() != NULL) {
            if (!moved) {
                unit->getUnitAI()->setOrder(0x2c6, 1);
                unit->getUnitAI()->setCurrentAction(0x262);
            }
            if (target != NULL && (target->m_master->m_radiusX > 0.0 || target->m_master->m_radiusY > 0.0))
                unit->getUnitAI()->setCurrentTarget(target->m_id, target->m_master->m_objectClass, command->m_x, command->m_y, 0);
            else
                unit->getUnitAI()->setCurrentTarget(-1, -1, command->m_x, command->m_y, 0);
        }
    }
}

// 0x80c650
// The units the player has act on the target: an order of one unit no longer
// there does nothing. They are cut into groups and lone units as for a move;
// each group works on the target. Lone units that do not move (a master
// below class 30, or without speed) act at once; those that move keep their
// places around their centre when within 8 tiles of each other, inside the
// map, otherwise each goes to the place itself. 0.981 with
// the made flag cleared once before the tests and the speeds tested as
// floats; what is left is the order of a few loads and frame slots.
// The executable tests the lone units' places against 0 in
// double (cvtps2pd, comisd: the same result, NaN included); written so here,
// the double zero takes a register and the rest moves (0.963), so the tests
// stay single.
void RGE_Command::executeInteract(RGE_Command_Order *command)
{
    int *units = getCommandedUnits(WorldPlayerIndexIncludingGaia(command->m_player), &command->m_count, command, 0x14);
    int count = command->m_count;
    RGE_Static_Object *target = getCommandTarget(command);
    if (count == 0 || (count == 1 && getObject(units[0]) == NULL))
        return;
    resetCommandedUnitsAI(units, count);
    followCommandOfUnits(units, count, command->m_target, -1.0f, -1.0f);
    g_orderGroupCount = 0;
    g_unitGrouping.groupOrderedUnits(units, count, target, command->m_x, command->m_y, 0);
    for (int i = 0; i < g_unitGrouping.m_groupCount; i++) {
        int *groupUnits = g_unitGrouping.getGroup(i);
        int groupCount = g_unitGrouping.getGroupSize(i);
        if (groupUnits != NULL && groupCount > 0) {
            int number = m_world->findCommonGroup(groupUnits, groupCount);
            bool made = false;
            BUnitGroup *group;
            if (number == -1) {
                group = m_world->newUnitGroup(1);
                made = true;
            } else {
                group = m_world->getUnitGroup(number);
                if (group == NULL)
                    continue;
                if (group->m_unitCount != groupCount) {
                    group = m_world->newUnitGroup(1);
                    made = true;
                }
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
                group->workOnTarget(target, command->m_x, command->m_y);
            }
        }
    }
    for (int i = 0; i < g_orderGroupCount; i++) {
        BUnitGroup *group = m_world->getUnitGroup(g_orderGroupNumbers[i]);
        if (group != NULL)
            group->setMergeGroups(g_orderGroupNumbers, g_orderGroupCount);
    }
    g_nextDifferentiatorId++;
    if (g_unitGrouping.m_aloneCount > 1) {
        float minX = 10000.0f;
        float maxX = 0.0f;
        float minY = 10000.0f;
        float maxY = 0.0f;
        float centreX = 0.0f;
        float centreY = 0.0f;
        int moving = 0;
        for (int i = 0; i < g_unitGrouping.m_aloneCount; i++) {
            RGE_Static_Object *unit = m_world->getObject(g_unitGrouping.getAloneUnit(i));
            if (unit != NULL) {
                BUnitGroup *group;
                if (unit->m_unitGroupId != -1 && (group = m_world->getUnitGroup(unit->m_unitGroupId)) != NULL)
                    group->removeUnit(unit->m_id);
                if (unit->m_master->m_masterType >= 30
                    && !(((RGE_Master_Moving_Object *)unit->m_master)->m_speed <= 0.0f)) {
                    float x = unit->m_x;
                    moving++;
                    if (x < minX)
                        minX = x;
                    else if (x > maxX)
                        maxX = x;
                    float y = unit->m_y;
                    if (y < minY)
                        minY = y;
                    else if (y > maxY)
                        maxY = y;
                    centreX = x + centreX;
                    centreY = y + centreY;
                }
            }
        }
        if (maxX - minX <= 8.0f && maxY - minY <= 8.0f) {
            if (moving > 0) {
                centreX = centreX / (float)moving;
                centreY = centreY / (float)moving;
            }
            for (int i = 0; i < g_unitGrouping.m_aloneCount; i++) {
                RGE_Static_Object *unit = m_world->getObject(g_unitGrouping.getAloneUnit(i));
                if (unit == NULL)
                    continue;
                BUnitGroup *group;
                if (unit->m_unitGroupId != -1 && (group = m_world->getUnitGroup(unit->m_unitGroupId)) != NULL)
                    group->removeUnit(unit->m_id);
                if (unit->m_master->m_masterType < 30
                    || ((RGE_Master_Moving_Object *)unit->m_master)->m_speed <= 0.0f) {
                    unit->interactWith(target, command->m_x, command->m_y, 0);
                } else {
                    unit->clearNumbers();
                    unit->vfunc_83(1);
                    for (int j = 0; j < g_unitGrouping.m_aloneCount; j++) {
                        if (j != i)
                            unit->addToPathingGroup(g_unitGrouping.getAloneUnit(j));
                    }
                    float x = (unit->m_x - centreX) + command->m_x;
                    float y = (unit->m_y - centreY) + command->m_y;
                    if (x < 0.0f)
                        x = 1.0f;
                    else if (x >= (float)unit->m_owner->m_world->m_map->m_width)
                        x = (float)unit->m_owner->m_world->m_map->m_width - 1.0f;
                    if (y < 0.0f)
                        y = 1.0f;
                    else if (y >= (float)unit->m_owner->m_world->m_map->m_height)
                        y = (float)unit->m_owner->m_world->m_map->m_height - 1.0f;
                    unit->interactWith(target, x, y, 0);
                }
            }
            return;
        }
    }
    for (int i = 0; i < g_unitGrouping.m_aloneCount; i++) {
        RGE_Static_Object *unit = m_world->getObject(g_unitGrouping.getAloneUnit(i));
        if (unit == NULL)
            continue;
        BUnitGroup *group;
        if (unit->m_unitGroupId != -1 && (group = m_world->getUnitGroup(unit->m_unitGroupId)) != NULL)
            group->removeUnit(unit->m_id);
        if (unit->m_master->m_masterType < 30 || ((RGE_Master_Moving_Object *)unit->m_master)->m_speed <= 0.0f) {
            unit->interactWith(target, command->m_x, command->m_y, 0);
        } else {
            unit->clearNumbers();
            unit->vfunc_83(1);
            for (int j = 0; j < g_unitGrouping.m_aloneCount; j++) {
                if (j != i)
                    unit->addToPathingGroup(g_unitGrouping.getAloneUnit(j));
            }
            unit->interactWith(target, command->m_x, command->m_y, 0);
        }
    }
}

// 0x80cd00
// As an attack move, but each unit's AI is first readied (2000, 2000, 0 and
// 0x4e3210), a group's last waypoint is taken with other flags (1, 1, 0),
// and each unit left alone remembers a patrol (0x2c7, 0x262).
void RGE_Command::executePatrol(RGE_Command_Patrol *command)
{
    unsigned int count = command->m_count;
    int *units = command->m_units;
    for (int i = 0; i < (int)count; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(units[i]);
        if (unit != NULL && unit->getUnitAI() != NULL) {
            unit->getUnitAI()->m_adjustedIdleTimeout = 2000;
            unit->getUnitAI()->m_secondaryTimer = 2000;
            unit->getUnitAI()->m_idleTimer = 0;
            unit->getUnitAI()->clearPatrolPath();
        }
    }
    g_orderGroupCount = 0;
    g_unitGrouping.groupOrderedUnits(units, count, NULL, command->m_x[command->m_waypointCount - 1],
                              command->m_y[command->m_waypointCount - 1], 1);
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
                if (group != NULL) {
                    if (g_orderGroupCount < 60)
                        g_orderGroupNumbers[g_orderGroupCount++] = group->m_number;
                    group->m_differentiatorId = g_nextDifferentiatorId;
                    int kept = 0;
                    float xs[10];
                    float ys[10];
                    float lastX = group->getPosition()[0];
                    float lastY = group->getPosition()[2];
                    unsigned int waypoints = command->m_waypointCount;
                    if (waypoints != 0) {
                        for (unsigned int w = 0; w < waypoints; w++) {
                            float x = command->m_x[w];
                            float y = command->m_y[w];
                            float dx = x - lastX;
                            float dy = y - lastY;
                            if (dx >= 1.0f || dx <= -1.0f || dy >= 1.0f || dy <= -1.0f) {
                                xs[kept] = x;
                                ys[kept] = y;
                                kept++;
                                lastY = y;
                                lastX = x;
                            }
                        }
                        if (kept > 0) {
                            for (int j = 0; j < kept - 1; j++)
                                group->addWaypoint(xs[j], ys[j]);
                            group->moveToPlace(NULL, xs[kept - 1], ys[kept - 1], 0.0f, 1, 1, 0);
                        }
                    }
                }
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
            unit->clearWaypoints();
            unit->clearNumbers();
            unit->vfunc_83(1);
            for (int j = 0; j < g_unitGrouping.m_aloneCount; j++) {
                if (j != i)
                    unit->addToPathingGroup(g_unitGrouping.getAloneUnit(j));
            }
            int kept = 0;
            float xs[10];
            float ys[10];
            float lastX = unit->m_x;
            float lastY = unit->m_y;
            unsigned int waypoints = command->m_waypointCount;
            if (waypoints != 0) {
                for (unsigned int w = 0; w < waypoints; w++) {
                    float x = command->m_x[w];
                    float y = command->m_y[w];
                    float dx = x - lastX;
                    float dy = y - lastY;
                    if (dx >= 1.0f || dx <= -1.0f || dy >= 1.0f || dy <= -1.0f) {
                        xs[kept] = x;
                        ys[kept] = y;
                        kept++;
                        lastX = x;
                        lastY = y;
                    }
                }
                if (kept != 0) {
                    for (int j = 0; j < kept - 1; j++)
                        unit->addWaypoint(xs[j], ys[j], unit->m_z);
                    unit->moveToPlace(xs[kept - 1], ys[kept - 1], unit->m_z, 0, 1, 0);
                    if (unit->getUnitAI() != NULL) {
                        unit->getUnitAI()->setOrder(0x2c7, 1);
                        unit->getUnitAI()->setCurrentAction(0x262);
                        // TODO(decomp): as the attack move, the waypoint after
                        // the last one (index m_waypointCount).
                        unit->getUnitAI()->setCurrentTarget(-1, -1, command->m_x[command->m_waypointCount],
                                                        command->m_y[command->m_waypointCount], unit->m_z);
                    }
                }
            }
        }
    }
}

// 0x80d270
// The comm player is marked resigned. The fog of war is lifted for this
// computer's own player in a multiplayer game. While another comm player of
// the same world player has not resigned the game is only told (9);
// otherwise the world player resigns. 0.898 (the world
// player's index a named local, which brings the executable's stack
// cookie; the comm player compared first): the calls, the tests and the
// stores follow the executable's; its frame lays the locals out in another
// order.
// 0.929 with the players' count declared first (declup;
// constant-initialised, no earlier use of the name): the frame's order.
void RGE_Command::executeResign(RGE_Command_Resign *command)
{
    int players = 0;
    g_game->player_resigned[command->m_commPlayer] = 1;
    g_game->player_dropped[command->m_commPlayer] = command->m_flag != 0;
    bool local = g_game->getGameOptions().pointer->mMultiPlayerKind == 1
                 && command->m_commPlayer == g_commHandler->getLocalPlayerNumber().m_value;
    if (local) {
        g_game->setMapVisible(true);
        g_game->setFogOfWar(false);
    }
    int resigned = 0;
    for (unsigned int i = 1; i < DAT_00aae07c; i++) {
        unsigned int player = command->m_player;
        WorldPlayerIndexIncludingGaia index = g_game->getWorldPlayerIndex(CommPlayerIndexIncludingGaia(i));
        if (index.m_value == player) {
            players++;
            if (g_game->player_resigned[i] != 0)
                resigned++;
        }
    }
    if (players != resigned)
        g_game->notify(9, command->m_player, command->m_flag, command->m_commPlayer, 0);
    else
        m_world->m_players[command->m_player]->resign(command->m_flag);
}

// 0x80d410
// Each unit is told to scout the place (order 0x2da) within 7 tiles.
void RGE_Command::executeScout(RGE_Command_Scout *command)
{
    int *units = command->m_units;
    for (unsigned int count = command->m_count; count != 0; count--) {
        RGE_Static_Object *unit = getObject(*units);
        if (unit != NULL && unit->getUnitAI() != NULL)
            unit->getUnitAI()->order(unit->m_owner->m_index, 0x2da, -1, -1, command->m_x, command->m_y, unit->m_z,
                                     7.0f, 1, 0, 100);
        units++;
    }
}

// 0x80d4c0
// A whole group stops as a group; otherwise each unit leaves its group, its
// numbers are cleared and it stops (slots 45 and 155).
void RGE_Command::executeStop(RGE_Command_Stop *command)
{
    unsigned int count = command->m_count;
    int *units = command->m_units;
    resetCommandedUnitsAI(units, count);
    if (count > 1) {
        BUnitGroup *group = m_world->getUnitGroup(m_world->findCommonGroup(units, count));
        if (group != NULL && group->m_unitCount == count) {
            group->stopUnits();
            return;
        }
    }
    for (; count != 0; count--) {
        RGE_Static_Object *unit = getObject(*units);
        if (unit != NULL) {
            BUnitGroup *group;
            if (unit->m_unitGroupId != -1 && (group = m_world->getUnitGroup(unit->m_unitGroupId)) != NULL)
                group->removeUnit(unit->m_id);
            unit->clearNumbers();
            unit->stop();
            unit->stopAndResetPath();
        }
        units++;
    }
}

// 0x80d580
// A group of units in a formation takes the state as a group; each unit takes
// it too, but a wall or a gate (classes 0x36, 0x33) is never made aggressive
// or defensive (1, 2). The screen's panels follow when a selected unit of the
// viewed player changed.
void RGE_Command::executeUnitAIState(RGE_Command_Unit_AI_State *command)
{
    unsigned int count = command->m_count;
    int *units = command->m_units;
    if (count > 1) {
        BUnitGroup *group = m_world->getUnitGroup(m_world->findCommonGroup(units, count));
        if (group != NULL && group->m_isInFormation == 1)
            group->setStance(command->m_state);
    }
    bool refresh = false;
    if (count != 0) {
        do {
            RGE_Static_Object *unit = getObject(*units);
            if (unit != NULL && unit->getUnitAI() != NULL
                && ((command->m_state != 2 && command->m_state != 1)
                    || (unit->m_master->m_objectClass != 0x36 && unit->m_master->m_objectClass != 0x33))) {
                unit->getUnitAI()->setState(command->m_state);
                if (unit->m_owner->isViewedPlayer() && unit->m_selectionFlags != 0)
                    refresh = true;
            }
            units++;
        } while (--count != 0);
        if (refresh && g_gameScreen != NULL)
            g_gameScreen->updateSelection();
    }
}

// 0x80d680
void RGE_Command::executeWheelFormation(RGE_Command_Wheel_Formation *command)
{
    BUnitGroup *group = m_world->getUnitGroup(command->m_group);
    if (group != NULL)
        group->rotateFormation((float)command->m_angle / 360.0f * (2.0f * PI));
}

// 0x80d6d0
// The units the player has are cut into groups that work together and units
// left alone. A group of exactly those units is reused, otherwise a new one
// is made of them; each is sent to work on the target. The groups are told
// of each other. Each unit left alone leaves its group, is told of the other
// lone units and works on the target itself. 0.879: the calls, their
// arguments and the tests follow the executable's; this build adds a stack
// cookie (for the count, whose address is passed), and the executable keeps the
// "made" flag in the count's own slot.
void RGE_Command::executeWork(RGE_Command_Order *command)
{
    unsigned char count = command->m_count;
    int *units = getCommandedUnits(WorldPlayerIndexIncludingGaia(command->m_player), &count, command, 0x14);
    RGE_Static_Object *target = getCommandTarget(command);
    followCommandOfUnits(units, count, command->m_target, -1.0f, -1.0f);
    g_orderGroupCount = 0;
    g_unitGrouping.groupOrderedUnits(units, count, target, command->m_x, command->m_y, 0);
    for (int i = 0; i < g_unitGrouping.m_groupCount; i++) {
        int *groupUnits = g_unitGrouping.getGroup(i);
        int groupCount = g_unitGrouping.getGroupSize(i);
        if (groupUnits != NULL && groupCount > 0) {
            int number = m_world->findCommonGroup(groupUnits, groupCount);
            bool made = false;
            BUnitGroup *group;
            if (number == -1) {
                group = m_world->newUnitGroup(1);
                made = true;
            } else {
                group = m_world->getUnitGroup(number);
                if (group == NULL)
                    continue;
                if (group->m_unitCount != groupCount) {
                    group = m_world->newUnitGroup(1);
                    made = true;
                }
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
                group->workOnTarget(target, command->m_x, command->m_y);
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
            unit->clearNumbers();
            unit->vfunc_83(1);
            for (int j = 0; j < g_unitGrouping.m_aloneCount; j++) {
                if (j != i)
                    unit->addToPathingGroup(g_unitGrouping.getAloneUnit(j));
            }
            unit->workOn(target, command->m_x, command->m_y, 0);
        }
    }
}

// 0x80d9d0
void RGE_Command::executeReceived()
{
    if (m_comm == NULL)
        return;
    void *command;
    while ((command = m_comm->getNextCommand()) != NULL)
        execute(command);
}

// 0x80da00
bool RGE_Command::isSameOrder(const RGE_Command_Order *order)
{
    const RGE_Command_Order *last = (const RGE_Command_Order *)m_lastCommand;
    int count = order->m_count;
    if (count == last->m_count && (short)last->m_x == (short)order->m_x && (short)last->m_y == (short)order->m_y
        && last->m_target == order->m_target) {
        if (count != 0xff) {
            for (int i = 0; i < count; i++) {
                if (order->m_units[i] != last->m_units[i])
                    return false;
            }
        }
        return true;
    }
    return false;
}

// 0x80da80
// 0.955 with the count widened to an int, as for
// isSameOrder): the tests match; the registers and the place of the units'
// address differ (layout only).
bool RGE_Command::isSameStop(const RGE_Command_Stop *stop)
{
    const RGE_Command_Stop *last = (const RGE_Command_Stop *)m_lastCommand;
    int count = stop->m_count;
    if (count == last->m_count) {
        for (int i = 0; i < count; i++) {
            if (stop->m_units[i] != last->m_units[i])
                return false;
        }
        return true;
    }
    return false;
}

// 0x80dad0
// 0.964 with the logged values passed as temporaries (`+i`, `+id`): a
// named local's address given to the log makes this build add a frame cookie
// or slot the executable does not have.
// The units of an order. For a player of the game (1 to 8) they are the
// record's, kept as the player's last commanded units, or for a count of 255
// those last ones again; for any other player the record's own. The first
// unit's owner and each unit are logged. 0.877: the stores, calls and tests
// match; the frame's slots and the order of two loads differ.
int *RGE_Command::getCommandedUnits(WorldPlayerIndexIncludingGaia player, unsigned char *count, void *command,
                                    int offset)
{
    String how;
    int *units;
    if (player.m_value == 0 || (unsigned int)player.m_value >= DAT_00aae07c) {
        how = String("Units defined inside command with offset %d", offset);
        units = (int *)((char *)command + offset);
    } else if (*count == 0xff) {
        *count = m_lastUnitCount[player.m_value];
        how = String("unit_num is UNIT_NUM_USE_LAST(255), returning cached last_commanded_units[] with %d units",
                     *count);
        units = m_lastUnits[player.m_value];
    } else {
        units = (int *)((char *)command + offset);
        m_lastUnitCount[player.m_value] = *count;
        int *last = m_lastUnits[player.m_value];
        for (int i = 0; i < *count; i++)
            last[i] = units[i];
        how = String("Using first %d(unit_num) elements from order", *count);
    }
    for (int i = 0; i < *count; i++) {
        int id = units[i];
        RGE_Static_Object *unit = getObject(id);
        if (i == 0) {
            String owner("null");
            if (unit != NULL && unit->m_owner != NULL) {
                // TODO(decomp): the owner's name is made into a String of
                // the block's own, which the log never sees: the log says
                // "null" whatever the owner (the executable's).
                String owner("%s WPI-%d", unit->m_owner->getName(1), (unsigned int)unit->m_owner->m_index);
            }
            String message(" -> getSelectedUnitsForPlayer(%s): %s", owner, how);
            if (g_syncLogger->FUN_0076bc60(6))
                g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 6, message.cString()); // :369
        }
        if (unit != NULL) {
            if (g_syncLogger->FUN_0076bc60(6))
                g_syncLogger->FUN_00804c40(__FILE__, __LINE__, 6, "    %d: %s(id=%d) at %.10f, %.10f, %.10f", +i, // :373
                                           unit->m_master->m_name, +id, unit->m_x, unit->m_y, unit->m_z);
        } else if (g_syncLogger->FUN_0076bc60(6)) {
            g_syncLogger->FUN_0053d1a0(__FILE__, __LINE__, 6, "    %d: NULL(id=%d)", +i, id); // :377
        }
    }
    return units;
}

// 0x80df80
// The target of an order, logged with its master's name, its number, its
// owner and its place.
RGE_Static_Object *RGE_Command::getCommandTarget(RGE_Command_Order *command)
{
    RGE_Static_Object *target = getObject(command->m_target);
    if (target != NULL) {
        String owner("%s WPI-%d", target->m_owner->getName(1), (unsigned int)target->m_owner->m_index);
        if (g_syncLogger->FUN_0076bc60(6))
            g_syncLogger->FUN_00804eb0(__FILE__, __LINE__, 6, "    Target: %s(%d) owned by %s at %.10f, %.10f, %.10f", // :414
                                       target->m_master->m_name, target->m_id, owner, target->m_x, target->m_y,
                                       target->m_z);
    } else if (g_syncLogger->FUN_0076bc60(6)) {
        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 6, "    Target: NULL"); // :418
    }
    return target;
}

// 0x80e0f0
RGE_Static_Object *RGE_Command::getObject(int id)
{
    if (id == -1)
        return NULL;
    return m_world->getObject(id);
}

// 0x80e110
void installCommandOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}

// 0x80e130
// What save_commanded wrote, read back: the count of the units sent last,
// whether they were taken (from 11.39), the size of the lists (from 11.91;
// 40 before), the units sent last, then each player's count and last
// commanded units. A game that restores a saved game (the host state's
// file has a name) clears them all again (0x80e6c0).
Result RGE_Command::load_commanded(Stream *infile)
{
    RESULT_CHECK(infile->Read(&m_sentUnitCount, 2));
    if (g_readVersion >= 11.39f)
        RESULT_CHECK(infile->Read(&m_sentUnitsTaken, 4));
    int size = 40;
    if (g_readVersion >= 11.91f)
        RESULT_CHECK(infile->Read(&size, 4));
    for (int i = 0; i < size; i++)
        RESULT_CHECK(infile->Read(&m_sentUnits[i], 4));
    for (unsigned int player = 0; player < 9; player++) {
        RESULT_CHECK(infile->Read(&m_lastUnitCount[player], 1));
        for (int i = 0; i < size; i++)
            RESULT_CHECK(infile->Read(&m_lastUnits[player][i], 4));
    }
    if (m_comm->m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.m_Length != 0)
        clearCommandedUnits();
    return Result();
}

// 0x80e610
void RGE_Command::resetCommandedUnitsAI(int *units, int count)
{
    for (int i = 0; i < count; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(units[i]);
        if (unit != NULL && unit->getUnitAI() != NULL) {
            unit->getUnitAI()->clearPatrolPath();
            if (unit->getUnitAI()->m_adjustedIdleTimeout == 2000)
                unit->getUnitAI()->setAdjustedIdleTimeout();
            if (unit->getUnitAI()->m_secondaryTimer > 2000)
                unit->getUnitAI()->m_secondaryTimer = 2000;
        }
    }
}

// 0x80e6b0
void RGE_Command::clearAIOrders()
{
    m_aiOrderCount = 0;
}

// 0x80e6c0
void RGE_Command::clearCommandedUnits()
{
    m_sentUnitCount = 0;
    m_sentUnitsTaken = 0;
    for (unsigned int i = 0; i < 9; i++) {
        m_lastUnitCount[i] = 0;
        for (int j = 0; j < 60; j++)
            m_lastUnits[i][j] = 0;
    }
}

// 0x80e700
// The commands' part of a saved game (the Definitive Edition's
// save_commanded): the units an order sent last, their count and whether
// they were taken, the size of the lists (60), then each player's last
// commanded units with their count.
Result RGE_Command::save_commanded(Stream *outfile)
{
    RESULT_CHECK(outfile->Write(&m_sentUnitCount, 2));
    RESULT_CHECK(outfile->Write(&m_sentUnitsTaken, 4));
    int size = 60;
    RESULT_CHECK(outfile->Write(&size, 4));
    for (int i = 0; i < size; i++)
        RESULT_CHECK(outfile->Write(&m_sentUnits[i], 4));
    for (unsigned int player = 0; player < 9; player++) {
        RESULT_CHECK(outfile->Write(&m_lastUnitCount[player], 1));
        for (int i = 0; i < size; i++)
            RESULT_CHECK(outfile->Write(&m_lastUnits[player][i], 4));
    }
    return Result();
}

// 0x80ebc0
int RGE_Command::prepareOrderUnits(RGE_Static_Object **units, short count, unsigned char *sent)
{
    if (*sent > 0 && units[0] != NULL && units[0]->m_owner->isComputer()) {
        *sent = (unsigned char)count;
        return count * 4;
    }
    if (m_sentUnitCount > 0 && m_sentUnitsTaken != 0 && count == m_sentUnitCount) {
        for (int i = 0; i < count; i++) {
            int id = -1;
            if (units[i] != NULL)
                id = units[i]->m_id;
            if (id != m_sentUnits[i])
                goto differ;
        }
        *sent = 0xff;
        return 0;
    }
differ:
    m_sentUnitCount = count;
    m_sentUnitsTaken = 0;
    for (int i = 0; i < count; i++) {
        int id = -1;
        if (units[i] != NULL)
            id = units[i]->m_id;
        m_sentUnits[i] = id;
    }
    *sent = (unsigned char)count;
    return count * 4;
}

// 0x80eca0
// While a recorded game plays and its view follows the commands (the comm
// log's +0x30), the viewed player's selection and view follow the object a
// command was given (or, for -1 and -1, the last one again, at most every
// 2.5 seconds): the object is selected, its target or the command's place
// (x, y; negative for none) is marked in the main view, and the view moves
// there when it is the viewed player's command or the world says so (a short
// step within 15 tiles, a jump otherwise). An object of another viewed
// player waits 0.4 seconds for its turn.
// 0.979 with the executable's bound `<= 14` (lever am),
// the object's test in its sense and the viewed player's compare in its
// operand order (lever ll).
void RGE_Command::followCommand(int object, int target, float x, float y)
{
    if (!m_world->isWatching())
        return;
    if (m_comm->m_commandLog.m_viewLock == 0)
        return;
    int changed;
    if (object == -1 && target == -1) {
        object = m_followedObject;
        if (object == -1)
            return;
        if (m_followedTarget != -1) {
            m_followedTarget = -1;
            changed = 1;
        } else {
            changed = 0;
        }
        if (TimeSystem::GetMilliseconds() - m_lastFollowAgainTime < 2500)
            return;
        m_lastFollowAgainTime = TimeSystem::GetMilliseconds();
    } else {
        if (object != m_followedObject && TimeSystem::GetMilliseconds() - m_lastFollowTime < 400
            && m_world->m_localPlayerIndex != m_comm->m_commandLog.m_recordedPlayerIndex)
            return;
        m_lastFollowTime = TimeSystem::GetMilliseconds();
        if (object != -1) {
            changed = object != m_followedObject;
            m_followedObject = object;
        } else {
            changed = 0;
        }
        m_followedTarget = target;
    }
    if (object < 0)
        return;
    RGE_Static_Object *followed = m_world->getObject(object);
    if (followed == NULL || !followed->m_owner->isViewedPlayer())
        return;
    WorldPlayer *viewer = g_nullWorldPlayerIndex.m_value == m_world->m_localPlayerIndex ? NULL
                                                                    : m_world->m_players[m_world->m_localPlayerIndex].get();
    viewer->deselectAll();
    viewer->selectObject(followed, changed);
    if (x < 0.0f || y < 0.0f) {
        if (target > -1) {
            RGE_Main_View *view = reinterpret_cast<RGE_Main_View *>(g_game->getMainView());
            if (view != NULL)
                view->flashObject(target, 1500, 2, 2);
        }
    } else {
        RGE_Main_View *view = reinterpret_cast<RGE_Main_View *>(g_game->getMainView());
        if (view != NULL)
            view->addMarker(0xb91, x, y, 0, -1, 1);
    }
    if (m_world->m_localPlayerIndex != m_comm->m_commandLog.m_recordedPlayerIndex || m_world->isLocalPlayerSpectator()) {
        if (x < 0.0f || y < 0.0f) {
            if (target > -1 && m_world->getObject(target) != NULL)
                followed = m_world->getObject(target);
            x = followed->m_x;
            y = followed->m_y;
        }
        int dx = abs((int)(viewer->m_viewX - x));
        int dy = abs((int)(viewer->m_viewY - y));
        if (dx <= 14 && dy <= 14) {
            if (dx > 2 || dy > 2)
                viewer->scrollViewTo(x, y);
        } else {
            viewer->setViewPosition(x, y, 1);
        }
    }
}

// 0x80ef30
// The first of an order's units, as followCommand.
void RGE_Command::followCommandOfUnits(int *units, int count, int target, float x, float y)
{
    if (count > 0)
        followCommand(units[0], target, x, y);
}

// 0x80ef70
int RGE_Command::submit(void *command, int size, WorldPlayerIndexIncludingGaia player)
{
    flushAIOrders();
    int sent = !isRepeat(command, size);
    if (sent) {
        m_comm->addCommand(command, size, 0, player, false);
        m_commandTypes.logCommand(*(unsigned char *)command, command, 11, g_commHandler->m_turn);
    }
    if (m_lastCommand != NULL)
        free(m_lastCommand);
    m_lastCommand = command;
    m_lastCommandSize = size;
    m_lastCommandTime = TimeSystem::GetMilliseconds();
    return sent;
}

// Whether the gathered orders are being sent (0xdda170): sending one sends
// the others first, which must not start again.
static int s_flushingAIOrders;

// 0x80f000
// Two gathered orders in a row that are the same but for their units are
// merged: their units go into one record.
// 0.929 (the comparison written in place, not through an
// out-of-line helper, and the tests and the copy the
// executable's way): the stores, the tests (in the records' field order)
// and the calls match; the executable walks the orders with one pointer
// into the next record (at +0x2b) and keeps its counters in other slots
// (layout only).
// 0.951 with the merged count declared just above the
// loop that first uses it (declup4, declared at first use; constant-initialised).
void RGE_Command::flushAIOrders()
{
    CommSpectatorCommandsAllowed cleared;
    SyncLogger *log = g_syncLogger;
    int count = m_aiOrderCount;
    if (count != 0 && s_flushingAIOrders == 0) {
        int units[200];
        s_flushingAIOrders = 1;
        unsigned int turn = g_commHandler->m_turn;
        unsigned int thisTurn;
        if (log->m_aiOrdersTurn != turn) {
            log->m_aiOrdersThisTurn = 0;
            thisTurn = 0;
            log->m_aiOrdersTurn = turn;
        } else {
            thisTurn = log->m_aiOrdersThisTurn;
        }
        thisTurn += count;
        log->m_aiOrdersThisTurn = thisTurn;
        if (thisTurn > log->m_aiOrdersMost) {
            log->m_aiOrdersMost = thisTurn;
            log->m_aiOrdersMostTurn = turn;
        }
        log->m_aiOrdersTotal += count;
        int merged = 0;
        for (int i = 0; i < m_aiOrderCount; i++) {
            units[merged++] = m_aiOrders[i].m_unit;
            if (i >= count - 1 || m_aiOrders[i].m_issuer != m_aiOrders[i + 1].m_issuer
                || m_aiOrders[i].m_order != m_aiOrders[i + 1].m_order || m_aiOrders[i].m_priority != m_aiOrders[i + 1].m_priority
                || m_aiOrders[i].m_target != m_aiOrders[i + 1].m_target
                || m_aiOrders[i].m_targetPlayer != m_aiOrders[i + 1].m_targetPlayer
                || m_aiOrders[i].m_x != m_aiOrders[i + 1].m_x
                || m_aiOrders[i].m_y != m_aiOrders[i + 1].m_y
                || m_aiOrders[i].m_z != m_aiOrders[i + 1].m_z
                || m_aiOrders[i].m_range != m_aiOrders[i + 1].m_range
                || m_aiOrders[i].m_immediate != m_aiOrders[i + 1].m_immediate
                || m_aiOrders[i].m_front != m_aiOrders[i + 1].m_front) {
                int size = sizeof(RGE_Command_AI_Order);
                if (merged > 1)
                    size = merged * 4 + sizeof(RGE_Command_AI_Order);
                int n = merged;
                char *command = (char *)calloc(1, size);
                char *to = command;
                const char *from = (const char *)&m_aiOrders[i];
                for (int k = sizeof(RGE_Command_AI_Order); k != 0; k--)
                    *to++ = *from++;
                command[1] = (char)n;
                if (n > 1) {
                    for (int k = 0; k < n; k++)
                        ((int *)(command + sizeof(RGE_Command_AI_Order)))[k] = units[k];
                }
                submit(command, size, WorldPlayerIndexIncludingGaia((unsigned char)command[2]));
                merged = 0;
            }
            count = m_aiOrderCount;
        }
        m_aiOrderCount = 0;
        s_flushingAIOrders = 0;
    }
}
