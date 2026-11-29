// command.h: RGE_Command, the commands the players give: built, sent to every
// player through the communications and carried out.
//
// Original path: command.h is assumed, after command.cpp. The class name is
// from RTTI; every other name is ours. Partly reconstructed: the constructor,
// which makes the kinds of command, two resets the world's new game calls,
// and the function that adds the class's command-line category.

#pragma once

#include <stddef.h>

#include "engine/core/intrusivetree.h"
#include "engine/reflect/pending.h"
#include "game/command/gamecommand.h"

class BaseWorld;
class WorldPlayerIndexPhantomType;
typedef TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff> WorldPlayerIndexIncludingGaia;
class CommHandler;
class CommandLine;
class RGE_Command;

// The records of the engine's commands, one for each kind (by RTTI, as the
// arguments of GameCommand<T>). Not reconstructed yet.
struct RGE_Command_About_Face_Formation;
struct RGE_Command_Add_Attribute;
struct RGE_Command_Add_Waypoint;
struct RGE_Command_Attack_Move;
struct RGE_Command_Attack_Move_Target;
struct RGE_Command_Auto_Formations;
struct RGE_Command_Break_Formation;
struct RGE_Command_Chapter;
struct RGE_Command_Follow;
struct RGE_Command_Form_Formation;
struct RGE_Command_Formation_Parameters;
struct RGE_Command_Give_Attribute;
struct RGE_Command_Guard;
struct RGE_Command_Lock_Formation;
struct RGE_Command_Multiplayer_Save;
struct RGE_Command_Patrol;
struct RGE_Command_Pause;
struct RGE_Command_Resign;
struct RGE_Command_Scout;
struct RGE_Command_Unit_AI_State;
struct RGE_Command_Wheel_Formation;

// The record of a gift of an attribute (a resource) from a player to
// another: kind 7. 8 bytes, calloc'd.
struct RGE_Command_Give_Attribute {
    unsigned char m_command;    // +0x0, 7
    unsigned char m_player;     // +0x1
    unsigned char m_toPlayer;   // +0x2
    unsigned char m_attribute;  // +0x3
    float m_amount;             // +0x4
};

// The record of an order of the computer players' units, which the engine
// gathers (up to 200, at +0x99c) and sends at the next command, one command
// for each run of the same order with the units' numbers behind it (kind 10
// is assumed; the field names are ours). 0x28 bytes and the units: +0x4 is
// the first unit, and the merged command lists them all from +0x28.
struct RGE_Command_AI_Order {
    unsigned char m_command;    // +0x0
    unsigned char m_count;      // +0x1, the units' count once merged
    char m_player;              // +0x2
    char m_issuer;               // +0x3
    int m_unit;                 // +0x4
    short m_order;              // +0x8
    char m_priority;               // +0xa
    int m_target;                // +0xc
    char m_targetPlayer;              // +0x10
    float m_x;             // +0x14
    float m_y;             // +0x18
    float m_z;             // +0x1c
    float m_range;             // +0x20
    char m_immediate;              // +0x24
    char m_front;              // +0x25
};

// The record of an order of units (kinds 0, 2 and 3: interact, work, move):
// 0x14 bytes and the units' numbers. The field names are ours.
struct RGE_Command_Order {
    unsigned char m_command;    // +0x0
    unsigned char m_player;     // +0x1
    int m_target;               // +0x4, the object's number
    unsigned char m_count;      // +0x8, the units' count (0xff for the selection)
    float m_x;                  // +0xc
    float m_y;                  // +0x10
    int m_units[1];             // +0x14, m_count of them
};

// The record of a stop of units (kind 1): packed, the units' numbers behind
// the count.
#pragma pack(push, 1)
struct RGE_Command_Stop {
    unsigned char m_command;    // +0x0
    unsigned char m_count;      // +0x1
    int m_units[1];             // +0x2, m_count of them
};
#pragma pack(pop)

// The record of an order of the computer players' units given as a group
// (kind 17): the order's fields, as the AI order's, with -1 for a place's
// coordinate that each unit's own replaces; the units' numbers behind.
struct RGE_Command_Group_AI_Order {
    unsigned char m_command;    // +0x0, 17
    unsigned char m_player;     // +0x1
    char m_issuer;               // +0x2
    unsigned char m_count;      // +0x3
    short m_order;              // +0x4
    char m_priority;               // +0x6
    int m_target;               // +0x8
    char m_targetPlayer;               // +0xc
    float m_x;                  // +0x10
    float m_y;                  // +0x14
    float m_z;                  // +0x18
    float m_range;              // +0x1c
    char m_immediate;              // +0x20
    char m_front;              // +0x21
    int m_units[1];             // +0x24, m_count of them
};

// The record of a waypoint for units (kind 16): a tile, the units' numbers
// behind.
struct RGE_Command_Group_Waypoint {
    unsigned char m_command;    // +0x0, 16
    unsigned char m_player;     // +0x1
    unsigned char m_count;      // +0x2
    unsigned short m_x;         // +0x4
    unsigned short m_y;         // +0x6
    int m_units[1];             // +0x8, m_count of them
};

// The record of several waypoints for units (kind 31), packed: the units'
// numbers, then the waypoints' tiles, their x and then their y.
#pragma pack(push, 1)
struct RGE_Command_Group_Multi_Waypoints {
    unsigned char m_command;        // +0x0, 31
    unsigned char m_count;          // +0x1
    unsigned char m_waypointCount;  // +0x2
    int m_units[1];                 // +0x3, m_count of them, then the x and the y
};
#pragma pack(pop)

// The record of a creation of an object (kind 4): 0x14 bytes. A flying
// master's object is made at a height of 9.
struct RGE_Command_Create {
    unsigned char m_command;    // +0x0, 4
    short m_master;             // +0x2
    unsigned char m_player;     // +0x4
    float m_x;                  // +0x8
    float m_y;                  // +0xc
    float m_z;                  // +0x10
};

// The record of an amount added to a player's attribute (kind 5: a cheat,
// allowed while a recorded game plays, for a computer player, or when the
// game allows cheats).
struct RGE_Command_Add_Attribute {
    unsigned char m_command;    // +0x0, 5
    unsigned char m_player;     // +0x1
    unsigned char m_attribute;  // +0x2
    float m_amount;             // +0x4
};

// The record of a player's resignation (kind 11): its world player, its comm
// player and a flag the game keeps (the BaseGame's +0x759).
struct RGE_Command_Resign {
    unsigned char m_command;    // +0x0, 11
    unsigned char m_player;     // +0x1
    unsigned char m_commPlayer; // +0x2
    unsigned char m_flag;       // +0x3
};

// The record of a chapter of a recorded game (kind 32): the player who
// marked it.
struct RGE_Command_Chapter {
    unsigned char m_command;    // +0x0, 32
    unsigned char m_player;     // +0x1
};

// The record of a save of a multiplayer game (kind 27): whether the game
// is saved for a restore, and the player who asked (a number of the comm
// players, by the type the comm handler takes).
struct RGE_Command_Multiplayer_Save {
    unsigned char m_command;    // +0x0, 27
    char m_restore;             // +0x1
    unsigned int m_player;      // +0x4
};

// The records of the formations' commands that name a group (kinds 24 to
// 26, 30): the group's number at +0x4.
struct RGE_Command_About_Face_Formation {
    unsigned char m_command;    // +0x0, 26
    unsigned char m_player;     // +0x1
    int m_group;                // +0x4
};

struct RGE_Command_Break_Formation {
    unsigned char m_command;    // +0x0, 24
    unsigned char m_player;     // +0x1
    int m_group;                // +0x4
};

struct RGE_Command_Wheel_Formation {
    unsigned char m_command;    // +0x0, 25
    unsigned char m_player;     // +0x1
    int m_group;                // +0x4
    int m_angle;                // +0x8, in degrees
};

struct RGE_Command_Lock_Formation {
    unsigned char m_command;    // +0x0, 30
    unsigned char m_player;     // +0x1
    int m_group;                // +0x4
    int m_locked;               // +0x8
};

// The record of an attack move (kind 33): up to ten waypoints, their x and
// then their y, then the units.
struct RGE_Command_Attack_Move {
    unsigned char m_command;    // +0x0, 33
    unsigned char m_count;      // +0x1
    unsigned char m_waypointCount; // +0x2
    float m_x[10];              // +0x4
    float m_y[10];              // +0x2c
    int m_units[1];             // +0x54, m_count of them
};

// The record of an attack move on an object (kind 34): the object, up to
// ten waypoints (their x, then their y), then the units.
struct RGE_Command_Attack_Move_Target {
    unsigned char m_command;    // +0x0, 34
    unsigned char m_count;      // +0x1
    int m_target;               // +0x4
    unsigned char m_waypointCount; // +0x8
    float m_x[10];              // +0xc
    float m_y[10];              // +0x34
    int m_units[1];             // +0x5c, m_count of them
};

// The record of a patrol (kind 21): as an attack move's, up to ten
// waypoints, their x and then their y, then the units.
struct RGE_Command_Patrol {
    unsigned char m_command;    // +0x0, 21
    unsigned char m_count;      // +0x1
    unsigned char m_waypointCount; // +0x2
    float m_x[10];              // +0x4
    float m_y[10];              // +0x2c
    int m_units[1];             // +0x54, m_count of them
};

// The record of a formation formed by units (kind 23): the units, then
// the formation's kind each group takes.
struct RGE_Command_Form_Formation {
    unsigned char m_command;    // +0x0, 23
    unsigned char m_count;      // +0x1
    unsigned char m_player;     // +0x2
    int m_formation;            // +0x4
    int m_units[1];             // +0x8, m_count of them
};

// The record of waypoints added to an object's way (kind 12): the
// waypoints as three shorts each (x, y, z) from +0xa.
struct RGE_Command_Add_Waypoint {
    unsigned char m_command;    // +0x0, 12
    unsigned char m_player;     // +0x1
    int m_object;               // +0x4
    unsigned char m_count;      // +0x8
    unsigned short m_waypoints[1][3]; // +0xa, m_count of them
};

// The record of a player's formations' settings (kind 29: whether they
// form on their own).
struct RGE_Command_Auto_Formations {
    unsigned char m_command;    // +0x0, 29
    unsigned char m_player;     // +0x1
    int m_autoFormations;       // +0x4
};

// The record of a player's formations' distances (kind 28), the
// WorldPlayerBase's +0x1a80 to +0x1a98.
struct RGE_Command_Formation_Parameters {
    unsigned char m_command;    // +0x0, 28
    unsigned char m_player;     // +0x1
    int m_lineRatio;            // +0x4
    int m_columnRatio;          // +0x8
    int m_minColumnDistance;    // +0xc
    int m_columnToLineDistance; // +0x10
    float m_influenceDistance;  // +0x14
    unsigned char m_breakBySpeed; // +0x18
};

// The record of units sent to follow or guard an object (kinds 20 and 19):
// the object's number and the units' numbers.
struct RGE_Command_Follow {
    unsigned char m_command;    // +0x0, 20
    unsigned char m_count;      // +0x1
    int m_target;               // +0x4
    int m_units[1];             // +0x8, m_count of them
};

struct RGE_Command_Guard {
    unsigned char m_command;    // +0x0, 19
    unsigned char m_count;      // +0x1
    int m_target;               // +0x4
    int m_units[1];             // +0x8, m_count of them
};

// The record of units sent to scout a place (kind 22).
struct RGE_Command_Scout {
    unsigned char m_command;    // +0x0, 22
    unsigned char m_count;      // +0x1
    float m_x;                  // +0x4
    float m_y;                  // +0x8
    int m_units[1];             // +0xc, m_count of them
};

// The record of units' state (kind 18: their stance), packed: the units'
// numbers behind the state.
#pragma pack(push, 1)
struct RGE_Command_Unit_AI_State {
    unsigned char m_command;    // +0x0, 18
    unsigned char m_count;      // +0x1
    unsigned char m_state;      // +0x2
    int m_units[1];             // +0x3, m_count of them
};
#pragma pack(pop)

template <typename T>
class ManagedArray;
class TribeTacticalAIModule;

// The units of an order cut into groups (class not known; the one at
// 0xaf7ae0): the units that move together as a group and the ones left
// alone. Its functions lie at 0x7d4a80 to 0x7d6fa0, around context.cpp's
// 0x7d4f30 (their file is not settled; written in group.cpp). Partly
// reconstructed: the tactical AI's grouping (0x7d5d50) and what it calls.
class UnitGrouping {
public:
    // Made and destroyed emptied (clear).
    UnitGrouping();                      // 0x7d49a0
    ~UnitGrouping();                     // 0x7d49e0

    // A group of units added (60 groups and 60 units each at most);
    // whether it was.
    int addGroup(int *units, int count);    // 0x7d4a80
    int *getGroup(int group);       // 0x7d5cd0, a group's units (NULL out of range)
    int getGroupSize(int group);        // 0x7d5d00, its count (0 out of range)
    int getAloneUnit(int index);        // 0x7d5d30, a unit left alone
    // The units of a list (60 at most; only the fast ones, the tactical
    // AI's isFastUnit, when asked) cut into groups for the tactical AI:
    // again and again the unit with the most others within a range (on
    // the ground, in its zone) leads a group of those, until no more than
    // count units are left out (or none); the player the first unit's.
    void groupUnits(ManagedArray<int> *units, int count, float range, bool fastOnly,
                    TribeTacticalAIModule *ai);    // 0x7d5d50
    // 0x7d4af0: a unit left alone (60 at most); whether it was.
    int addAlone(int unit);
    // 0x7d61e0: the units of a player's order cut into groups and units
    // alone (group.cpp), the distance to the target (or the place, -1 for
    // none) not looked at with `anyDistance`.
    void groupOrderedUnits(int *units, int count, class RGE_Static_Object *target, float x, float y,
                           int anyDistance);
    // Emptied: no player, no units alone and no groups.
    void clear();                       // 0x7d6fa0

    int m_player;                       // +0x0, -1 when empty
    int m_aloneCount;                   // +0x4
    int m_alone[60];                    // +0x8
    int m_groupCount;                   // +0xf8
    int m_groupSizes[60];               // +0xfc
    int m_groups[60][60];               // +0x1ec
    int unk_0x3a2c;                     // +0x3a2c
};
extern UnitGrouping g_unitGrouping;
// The groups an order made or reused (up to 60, by their numbers), and the
// number of the orders given to groups (each group keeps the last at +0xe0).
extern int g_orderGroupCount;
extern int g_orderGroupNumbers[60];
extern int g_nextDifferentiatorId;
// The number of the comm players' places, Gaia's included (0xaae07c, 9).
extern unsigned int DAT_00aae07c;

// 0x2904 bytes. The kinds of command it knows are in a tree by their numbers.
class RGE_Command {
public:
    // 0x8051c0: for a world and the comm handler: the engine's kinds of
    // command.
    RGE_Command(BaseWorld *world, CommHandler *comm);

    // Slot 0 (0x80aff0): carries out a creation of an object (kind 4).
    virtual void executeCreateObject(RGE_Command_Create *command);
    // Slot 1 (0x80b4e0): carries out a gift of an attribute (kind 7).
    virtual void executeGift(RGE_Command_Give_Attribute *command);
    // Slot 2: the destructor (0x8066b0; 0x806740 deletes).
    virtual ~RGE_Command();
    // Slot 3 (0x809fe0): carries out a command, by its record (its number
    // first): each kind's own function (the creation and the gift through
    // slots 0 and 1).
    virtual void execute(void *command);
    // Slot 4 (0x809470): sends a gift of an attribute from a player to
    // another (kind 7).
    virtual void giveAttribute(WorldPlayerIndexIncludingGaia player, char toPlayer, char attribute, float amount);

    // 0x808b60: whether a command repeats the last one sent, of the same
    // size and kind, within half a second.
    bool isRepeat(const void *command, int size);
    // 0x808bb0: whether a command's record is the last one's (orders and
    // stops only).
    bool isSameAsLast(const void *command);
    // 0x80da00, 0x80da80: whether an order or a stop is the last one's: the
    // same units, and for an order the same target and place (in whole
    // tiles).
    bool isSameOrder(const RGE_Command_Order *order);
    bool isSameStop(const RGE_Command_Stop *stop);
    // 0x80e0f0: an object of the world by its number (none for -1).
    class RGE_Static_Object *getObject(int id);
    // 0x80ef70: sends a command's record (calloc'd; the command keeps it as
    // its last) to the players, from a player, logging it, unless it repeats
    // the last one; whether it was sent. The computer players' gathered
    // orders go first.
    int submit(void *command, int size, WorldPlayerIndexIncludingGaia player);
    // 0x808df0, 0x809a30 (triggers' effects 30 and 19): an attack move
    // (kind 33) and a patrol (kind 21) of objects to places (a count of the
    // objects, a count of places, their xs and ys), from the first object's
    // player; nothing without places. Also the selection's, the player's
    // slots 56 and 58.
    void sendAttackMove(class RGE_Static_Object **objects, short count, unsigned char places, float *xs, float *ys);
    void sendPatrol(class RGE_Static_Object **objects, short count, unsigned char places, float *xs, float *ys);
    // 0x808f60: an attack move on an object (kind 34; the player's slot 57).
    void sendAttackMoveTarget(class RGE_Static_Object **objects, short count, class RGE_Static_Object *target,
                              unsigned char places, float *xs, float *ys);
    // A group's or a player's formation commands, from the player (slots
    // 62 to 66): about face (0x808c00, kind 26), wheel (0x809e00, 25), lock
    // (0x809780, 30), whether they form on their own (0x8090e0, 29), their
    // distances (0x809400, 28).
    void sendAboutFace(WorldPlayerIndexIncludingGaia player, int group);
    void sendWheel(WorldPlayerIndexIncludingGaia player, int group, int angle);
    void sendLockFormation(WorldPlayerIndexIncludingGaia player, int group, int locked);
    void sendAutoFormations(WorldPlayerIndexIncludingGaia player, int autoFormations);
    void sendFormationParameters(WorldPlayerIndexIncludingGaia player, int lineRatio, int columnRatio,
                                 int minColumnDistance, int columnToLineDistance, float influenceDistance,
                                 unsigned char breakBySpeed);
    // 0x808c90: waypoints of an object (kind 12; the player's slot 12), the
    // record always 0x28 bytes.
    void sendAddWaypoints(WorldPlayerIndexIncludingGaia player, int object, unsigned short (*waypoints)[3], int count);
    // 0x809220: an object of a master made at a place (kind 4; the player's
    // slot 47).
    void sendCreate(short master, WorldPlayerIndexIncludingGaia player, float x, float y, float z);
    // Of units, from the first one's player: following (0x809280, kind 20)
    // and guarding (0x8096c0, 19) an object, a formation taken (0x809340,
    // 23), scouting a place (0x809bf0, 22), a stance taken (0x809d50, 18).
    void sendFollow(class RGE_Static_Object **units, short count, class RGE_Static_Object *target);
    void sendGuard(class RGE_Static_Object **units, short count, class RGE_Static_Object *target);
    void sendFormFormation(class RGE_Static_Object **units, short count, char player, int formation);
    void sendScout(class RGE_Static_Object **units, short count, float x, float y);
    void sendStance(class RGE_Static_Object **units, short count, unsigned char stance);
    // 0x8095b0: units sent to a tile (kind 16; the player's slot 52), its
    // units left out when they are the ones sent last, as commandMove.
    void sendGroupWaypoint(class RGE_Static_Object **units, short count, int x, int y);
    // 0x808c40: sends an amount added to one of a player's attributes (kind
    // 5, the AI's cc-add-resource through the player's slot 86).
    void addAttribute(WorldPlayerIndexIncludingGaia player, unsigned char attribute, float amount);
    // 0x808d10: an order of a computer player's unit gathered for the next
    // command (kind 10, one unit; nothing past 200): the players, the unit,
    // the order's kind, its target and the target's player, a place and a
    // range (0 for the kinds 700 and 0x2d9), m_immediate, m_front, a priority.
    void queueAIOrder(int player, int issuer, int unit, int kind, int target, char targetPlayer, float x, float y,
                      float z, float range, char isImmediate, char atFront, char priority);
    // 0x809ba0: sends a player's resignation (kind 11) from a comm player,
    // with a flag.
    void sendResign(WorldPlayerIndexIncludingGaia player, CommPlayerIndexIncludingGaia commPlayer, unsigned char flag);
    // 0x8094c0 (the tactical AI's group tasks): units (numbers) sent along
    // points (kind 31), from a player.
    void sendGroupMultiWaypoints(int *units, short count, short points, short *xs, short *ys,
                                 WorldPlayerIndexIncludingGaia player);
    // 0x809cb0: a stop of units (objects; kind 1), from the first unit's
    // player (none: g_nullWorldPlayerIndex).
    void sendStop(class RGE_Static_Object **units, short count);
    // 0x809f20: an order of units on a target or a place (kind 2) sent from
    // a player. The record's player is left 0 and the target's player is
    // not read.
    void sendWorkByIds(WorldPlayerIndexIncludingGaia player, int *units, int count, int target, int targetPlayer,
                      float x, float y);
    // 0x809900: an order of units (objects) on a target at a place (kind 0,
    // interact), sent from the target's player (none: g_nullWorldPlayerIndex; the
    // players' slots 11 and 45). 0x8097d0: the same as a move (kind 3), sent
    // from the first unit's player (the players' slot 42). The units are
    // sent as the selection (count 255) when they are those sent last; the
    // comm player is this computer's, 0 for a computer's units.
    void commandInteract(class RGE_Static_Object **units, short count, class RGE_Static_Object *target, float x,
                      float y);
    void commandMove(class RGE_Static_Object **units, short count, class RGE_Static_Object *target, float x,
                     float y);
    // 0x809e50 (the tactical AI's retreatNow): units
    // (objects) sent to work on a target (none: -1) at a place (kind 2),
    // from the first unit's player (none: g_nullWorldPlayerIndex).
    void sendWork(class RGE_Static_Object **units, short count, class RGE_Static_Object *target, float x, float y);
    // 0x80f000: sends the computer players' gathered orders, each run of the
    // same order as one command, and counts them in the sync log's
    // statistics.
    void flushAIOrders();

    // What carries out each of the engine's kinds of command, in the order of
    // their addresses (and of the records' names). Those not reconstructed
    // yet are stops.
    void executeSave(RGE_Command_Multiplayer_Save *command);                // 0x809fb0
    void executeAboutFaceFormation(RGE_Command_About_Face_Formation *command); // 0x80a190
    void executeAddAttribute(RGE_Command_Add_Attribute *command);           // 0x80a1b0
    void executeAddWaypoint(RGE_Command_Add_Waypoint *command);             // 0x80a2b0
    void executeAIOrder(RGE_Command_AI_Order *command);                     // 0x80a2f0
    void executeAttackMove(RGE_Command_Attack_Move *command);               // 0x80a450
    void executeAttackMoveTarget(RGE_Command_Attack_Move_Target *command);  // 0x80a950
    void executeAutoFormations(RGE_Command_Auto_Formations *command);       // 0x80ae90
    void executeBreakFormation(RGE_Command_Break_Formation *command);       // 0x80aed0
    void executeChapter(RGE_Command_Chapter *command);                      // 0x80af20
    void executeFollow(RGE_Command_Follow *command);                        // 0x80b040
    void executeFormFormation(RGE_Command_Form_Formation *command);         // 0x80b160
    void executeFormationParameters(RGE_Command_Formation_Parameters *command); // 0x80b430
    void executeGroupAIOrder(RGE_Command_Group_AI_Order *command);          // 0x80b5c0
    void executeGroupMultiWaypoints(RGE_Command_Group_Multi_Waypoints *command); // 0x80b700
    void executeGroupWaypoint(RGE_Command_Group_Waypoint *command);         // 0x80ba00
    void executeGuard(RGE_Command_Guard *command);                          // 0x80bc90
    void executeLockFormation(RGE_Command_Lock_Formation *command);         // 0x80bd90
    void executeMove(RGE_Command_Order *command);                           // 0x80bdd0
    void executeInteract(RGE_Command_Order *command);                       // 0x80c650
    void executePatrol(RGE_Command_Patrol *command);                        // 0x80cd00
    void executeResign(RGE_Command_Resign *command);                        // 0x80d270
    void executeScout(RGE_Command_Scout *command);                          // 0x80d410
    void executeStop(RGE_Command_Stop *command);                            // 0x80d4c0
    void executeUnitAIState(RGE_Command_Unit_AI_State *command);            // 0x80d580
    void executeWheelFormation(RGE_Command_Wheel_Formation *command);       // 0x80d680
    void executeWork(RGE_Command_Order *command);                           // 0x80d6d0
    // 0x80e610: the units of a command: each one's unit AI is told
    // (0x4e3210, and 0x4e1a60 at 2000), its +0x144 kept to 2000 at most.
    void resetCommandedUnitsAI(int *units, int count);
    // 0x80eca0: a recorded game's view follows a command given to an object
    // (a target object or a place; -1 and -1 to follow the last one again).
    void followCommand(int object, int target, float x, float y);
    // 0x80ef30: the same for the first of an order's units.
    void followCommandOfUnits(int *units, int count, int target, float x, float y);
    // 0x80dad0: the units of an order (at `offset` in its record, or the
    // player's last ones for a count of 255), the count updated, logged.
    int *getCommandedUnits(WorldPlayerIndexIncludingGaia player, unsigned char *count, void *command, int offset);
    // 0x80df80: the order's target, logged.
    class RGE_Static_Object *getCommandTarget(RGE_Command_Order *command);

    // 0x80ebc0: the size of the units' numbers an order of objects sends
    // (4 each), their count into *sent: when *sent is not 0 and the first
    // unit's player is a computer, all of them; else none (count 255) when
    // they are the units sent last and those were taken (+0x2c), else all of
    // them, kept as the units sent last (not taken yet).
    int prepareOrderUnits(class RGE_Static_Object **units, short count, unsigned char *sent);
    // 0x80e6c0: clears +0x28, +0x2c and each of the nine players' records.
    void clearCommandedUnits();
    // 0x80e700: the commands' part of a saved game (the Definitive
    // Edition's save_commanded).
    Result save_commanded(Stream *outfile);
    // 0x80e130: what save_commanded wrote, read back (the world's load,
    // from 11.38).
    Result load_commanded(Stream *infile);
    // 0x80d9d0: carries out each command the comm handler has received for
    // the turn (its 0x583760), in order.
    void executeReceived();
    // 0x809120: a chapter of a recorded game asked for (command 0x20, by
    // this computer's player); in a multiplayer game not within 15 seconds
    // of the last, which the game is told instead (its slot 15, notice
    // 0x95). The world's turn asks every ten minutes with the option
    // REPLAY_AUTO_CHAPTER_SAVE.
    void commandChapter();
    // 0x80e6b0: clears +0x28dc.
    void clearAIOrders();
    // 0x812e50 (tcommand.cpp): the game command of kind 8 (out of sync, 16
    // bytes) with a value at +0xc; the game's update sends it five seconds
    // after the comm handler's message 0x17a7, when this computer hosts.
    void sendOutOfSync(WorldPlayerIndexIncludingGaia player, int value);

    BaseWorld *m_world;                         // +0x4
    void *m_lastCommand;                        // +0x8, the last record sent, freed by the next
    int m_lastCommandSize;                      // +0xc
    unsigned int m_lastCommandTime;             // +0x10, timeGetTime when it was sent
    // +0x14 to +0x20: what a recorded game's view follows (followCommand):
    // the object and the target, and when it last followed them.
    int m_followedObject;                       // +0x14, none -1
    int m_followedTarget;                       // +0x18, none -1
    unsigned int m_lastFollowAgainTime;         // +0x1c
    unsigned int m_lastFollowTime;              // +0x20
    // +0x24: when the computer players were last told of an exploration's
    // or a search's target.
    unsigned int m_lastSearchOrderTime;
    // +0x28 to +0x30: the units an order of objects sent last (their
    // count and numbers), and whether such an order was sent with them.
    short m_sentUnitCount;                      // +0x28
    int m_sentUnitsTaken;                       // +0x2c
    int m_sentUnits[60];                        // +0x30
    // +0x120 and +0x12c: each player's last commanded units (an order's
    // count of 255 takes them again), their count and their numbers.
    unsigned char m_lastUnitCount[9];           // +0x120
    int m_lastUnits[9][60];                     // +0x12c
    RGE_Command_AI_Order m_aiOrders[200];       // +0x99c
    int m_aiOrderCount;                         // +0x28dc
    // +0x28e0, the comm handler: a multiplayer game's new world takes its
    // random seed from it.
    CommHandler *m_comm;
    GameCommandTypes m_commandTypes;            // +0x28e4
};

// Adds the category "RGE_Command" to the command line (0x80e110).
void installCommandOptions(CommandLine *commandLine);

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Command, m_world) == 0x4, "");
static_assert(offsetof(RGE_Command, m_sentUnitCount) == 0x28, "");
static_assert(offsetof(RGE_Command, m_sentUnits) == 0x30, "");
static_assert(offsetof(RGE_Command, m_lastUnitCount) == 0x120, "");
static_assert(offsetof(RGE_Command, m_lastUnits) == 0x12c, "");
static_assert(offsetof(RGE_Command, m_aiOrderCount) == 0x28dc, "");
static_assert(sizeof(RGE_Command_AI_Order) == 0x28, "");
static_assert(offsetof(RGE_Command_Order, m_units) == 0x14, "");
static_assert(offsetof(RGE_Command_Stop, m_units) == 0x2, "");
static_assert(offsetof(RGE_Command, m_comm) == 0x28e0, "");
static_assert(offsetof(RGE_Command, m_commandTypes) == 0x28e4, "");
static_assert(sizeof(RGE_Command) == 0x2904, "");
#endif
