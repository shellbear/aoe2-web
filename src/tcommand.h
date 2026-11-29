// tcommand.h: TRIBE_Command, the game's commands: the engine's (command.h)
// and the game's own kinds.
//
// Original path: tcommand.h is assumed, after tcommand.cpp (the path its
// checks pass, 0x814610). The class name is from RTTI; every other name is
// ours. Partly reconstructed: the constructor.

#pragma once

#include "command.h"

class TRIBE_Command;
class RGE_Static_Object;
class TRIBE_Master_Building_Object;
class WorldPlayer;

// The records of the game's commands, one for each kind (by RTTI, as the
// arguments of GameCommand<T>). Not reconstructed yet.
struct TRIBE_Command_Build_Wall;
struct TRIBE_Command_Flare;
struct TRIBE_Command_Give_Attribute;
struct TRIBE_Command_Unit_Order;
struct TRIBE_Command_Unload;

// The record of one of the game's settings changed (kind 103): which
// (m_kind) and for which player; what the other members say depends on the
// kind (TRIBE_Command::executeGame). 0x10 bytes.
struct TRIBE_Command_Game {
    unsigned char m_command;    // +0x0, 103
    unsigned char m_kind;       // +0x1
    short m_player;             // +0x2, a world player's index (a comm player's for kinds 1 and 15)
    short m_value;              // +0x4
    float m_amount;             // +0x8
    int m_extra;                // +0xc
};

// The record of a unit trained at a building (kind 100): one more of a
// master in the building's queue. 0x10 bytes.
struct TRIBE_Command_Make {
    unsigned char m_command;    // +0x0, 100
    int m_building;             // +0x4
    unsigned char m_player;     // +0x8
    short m_master;             // +0xa
    int m_uniqueId;                // +0xc, the unit AI's target for the building
};

// The record of a building placed (kind 102): the place, the master, its
// unique number and the units sent to build it. 0x18 bytes and the units.
struct TRIBE_Command_Build {
    unsigned char m_command;    // +0x0, 102
    unsigned char m_count;      // +0x1
    unsigned char m_player;     // +0x2
    float m_x;                  // +0x4
    float m_y;                  // +0x8
    short m_master;             // +0xc
    int m_uniqueBuildId;        // +0x10
    char m_frame;              // +0x14, the building's +0x254
    int m_units[1];             // +0x18, m_count of them
};

// The record of a wall built (kind 105): its two ends' tiles, the wall's
// master, a number passed on to each segment, and the builders.
struct TRIBE_Command_Build_Wall {
    unsigned char m_command;    // +0x0, 105
    unsigned char m_count;      // +0x1
    unsigned char m_player;     // +0x2
    unsigned short m_x1;        // +0x4
    unsigned short m_y1;        // +0x6
    unsigned short m_x2;        // +0x8
    unsigned short m_y2;        // +0xa
    short m_master;             // +0xc
    int m_uniqueBuildId;               // +0x10
    int m_units[1];             // +0x14, m_count of them
};

// The record of units unloaded (kind 111): the place they go to, which of
// the carried units leave (0 all, 1 a player's, 2 a kind of unit, 3 one
// unit, 4 and 6 those like or unlike a unit, 5 all but one unit) and its
// argument, then the units carrying them.
struct TRIBE_Command_Unload {
    unsigned char m_command;    // +0x0, 111
    unsigned char m_count;      // +0x1
    float m_x;                  // +0x4
    float m_y;                  // +0x8
    char m_which;               // +0xc
    int m_argument;             // +0x10
    int m_units[1];             // +0x14, m_count of them
};

// The record of an order to units (kind 117): an object or -1, the order
// (1 pack, 2 unpack, 3 housing, 4 a building's stance, 5 at the object, 6
// back to work), its argument, a place, a number, then the units.
struct TRIBE_Command_Unit_Order {
    unsigned char m_command;    // +0x0, 117
    unsigned char m_count;      // +0x1
    int m_target;               // +0x4
    unsigned char m_order;      // +0x8
    unsigned char m_argument;   // +0x9
    float m_x;                  // +0xc
    float m_y;                  // +0x10
    int m_uniqueId;               // +0x14
    int m_units[1];             // +0x18, m_count of them
};

// The record of a resource bought or sold at a market (kinds 123 and 122):
// the attribute and the amount in hundreds.
struct TRIBE_Command_Buy_Sell_Attribute {
    unsigned char m_command;    // +0x0, 123 or 122
    unsigned char m_player;     // +0x1
    unsigned char m_attribute;  // +0x2
    unsigned char m_amount;     // +0x3
    int m_market;               // +0x4
};

// The record of a gate locked or unlocked (kind 114).
struct TRIBE_Command_Gate {
    unsigned char m_command;    // +0x0, 114
    int m_gate;                 // +0x4
};

// The record of the town bell rung or stopped at a building (kind 127).
struct TRIBE_Command_Town_Bell {
    unsigned char m_command;    // +0x0, 127
    int m_building;             // +0x4
    char m_ring;                // +0x8
};

// The record of a gather point set for buildings (kind 120): an object
// there (and its master) or -1, the place, and the buildings.
struct TRIBE_Command_Set_Gather_Point {
    unsigned char m_command;    // +0x0, 120
    unsigned char m_count;      // +0x1
    int m_target;               // +0x4, -1 for none
    short m_targetMaster;       // +0x8
    float m_x;                  // +0xc
    float m_y;                  // +0x10
    int m_buildings[1];         // +0x14, m_count of them
};

// The record of a retreat point set at an object (kind 121).
struct TRIBE_Command_Set_Retreat_Point {
    unsigned char m_command;    // +0x0, 121
    int m_object;               // +0x4
};

// The record of a flare (kind 115): at an object (or -1) or a place, seen by
// the players whose flag is set, from a player and its comm player.
struct TRIBE_Command_Flare {
    unsigned char m_command;    // +0x0, 115
    int m_object;               // +0x4, -1 for a place
    bool m_seenBy[9];           // +0x8, by the world's players
    float m_x;                  // +0x14
    float m_y;                  // +0x18
    unsigned char m_player;     // +0x1c
    unsigned char m_commPlayer; // +0x1d
};

// The record of units sent to attack the ground at a place (kind 107).
struct TRIBE_Command_Attack_Ground {
    unsigned char m_command;    // +0x0, 107
    unsigned char m_count;      // +0x1
    float m_x;                  // +0x4
    float m_y;                  // +0x8
    int m_units[1];             // +0xc, m_count of them
};

// The record of units trained at several buildings of a master (kind 129):
// a number of a master spread over the buildings' queues. Packed: the
// buildings' numbers follow the count at +0xa.
#pragma pack(push, 1)
struct TRIBE_Command_Multi_Queue {
    unsigned char m_command;    // +0x0, 129
    unsigned char m_player;     // +0x1
    short m_buildingMaster;     // +0x2
    short m_buildingCount;      // +0x4
    short m_master;             // +0x6
    short m_count;              // +0x8
    int m_buildings[1];         // +0xa, m_buildingCount of them (60 at most)
};
#pragma pack(pop)

// The record of a relic dropped by the monk carrying it (kind 126).
struct TRIBE_Command_Drop_Relic {
    unsigned char m_command;    // +0x0, 126
    int m_unit;                 // +0x4
};

// The record of a technology researched at a building (kind 101): the same
// shape as a training's.
struct TRIBE_Command_Research {
    unsigned char m_command;    // +0x0, 101
    int m_building;             // +0x4
    unsigned char m_player;     // +0x8
    short m_tech;               // +0xa
    int m_uniqueId;                // +0xc
};

// The record of a change of a building's queue of training (kind 119): a
// count of units of a master added, or taken off when negative. 0xc bytes.
struct TRIBE_Command_Queue {
    unsigned char m_command;    // +0x0, 119
    int m_building;             // +0x4
    short m_master;             // +0x8
    short m_count;              // +0xa
};

// The record of a cancelled building (kind 106): the building and its
// owner's index.
struct TRIBE_Command_Cancel_Build {
    unsigned char m_command;    // +0x0, 106
    int m_building;             // +0x4
    int m_player;               // +0x8
};

// The record of a unit sent back to its work (kind 128).
struct TRIBE_Command_Go_Back_To_Work {
    unsigned char m_command;    // +0x0, 128
    int m_unit;                 // +0x4
};

// The record of a repair, or of a flare (kinds 110 and 115): the units'
// numbers behind the count.
struct TRIBE_Command_Repair {
    unsigned char m_command;    // +0x0
    unsigned char m_count;      // +0x1
    int m_target;               // +0x4
    int m_units[1];             // +0x8, m_count of them
};

// The record of a change of diplomacy or of the team's settings (kind 118):
// the fields' meanings are not known; +0x4 chooses between the two
// players' methods it calls.
struct TRIBE_Command_Diplomacy {
    unsigned char m_command;    // +0x0, 118
    unsigned char m_player;     // +0x1
    unsigned char unk_0x2;      // +0x2
    unsigned char unk_0x3;      // +0x3
    char unk_0x4;               // +0x4
    unsigned char unk_0x5[5];   // +0x5
    unsigned short unk_0xa;     // +0xa
    char unk_0xc[2];            // +0xc
    char unk_0xe[1];            // +0xe, data passed on
};

// The record of the resource units are set to carry and trade (kind 109).
struct TRIBE_Command_Trade_Attribute {
    unsigned char m_command;    // +0x0, 109
    unsigned char m_count;      // +0x1
    int m_attribute;            // +0x4
    int m_units[1];             // +0x8, m_count of them
};

// The record of a trade with the outside (kind 124): a unit and a number
// its owner is given with it.
struct TRIBE_Command_Offboard_Trade {
    unsigned char m_command;    // +0x0, 124
    int m_unit;                 // +0x4
    int m_tradeRoute;                // +0x8
};

// The record of a special order of units on an object (kind 116).
struct TRIBE_Command_Special {
    unsigned char m_command;    // +0x0, 116
    unsigned char m_count;      // +0x1
    int m_target;               // +0x4
    unsigned char m_kind;       // +0x8
    int m_units[1];             // +0xc, m_count of them
};

// The record of units sent to explore towards a place (kind 104).
struct TRIBE_Command_Explore {
    unsigned char m_command;    // +0x0, 104
    unsigned char m_count;      // +0x1
    unsigned char m_player;     // +0x2
    float m_x;                  // +0x4
    float m_y;                  // +0x8
    int m_units[1];             // +0xc, m_count of them
};

// The record of units changed into another master's (kind 125).
struct TRIBE_Command_Unit_Transform {
    unsigned char m_command;    // +0x0, 125
    unsigned char m_count;      // +0x1
    unsigned char m_player;     // +0x2
    short m_master;             // +0x4, -1 for none
    char unk_0x6[6];            // +0x6
    int m_units[1];             // +0xc, m_count of them
};

// The record of a gift of an attribute (a resource) from a player to another
// with its fee, the tribute: kind 108. 0xc bytes, calloc'd.
struct TRIBE_Command_Give_Attribute {
    unsigned char m_command;    // +0x0, 108
    unsigned char m_player;     // +0x1 (the executable reads the three bytes unsigned)
    unsigned char m_toPlayer;   // +0x2
    unsigned char m_attribute;  // +0x3
    float m_amount;             // +0x4
    float m_fee;                // +0x8, the share of the amount the market takes
};

// The same size as RGE_Command (0x2904 bytes): it adds slots, no members.
// Its destructor is the compiler's (0x810610 deletes).
class TRIBE_Command : public RGE_Command {
public:
    // 0x80f390: the engine's kinds of command, then the game's.
    TRIBE_Command(BaseWorld *world, CommHandler *comm);

    // Slot 3 (0x813460): carries out a command: the game's own kinds here,
    // the engine's through RGE_Command's (the creation of an object is the
    // game's too). The command is logged first (channel 6).
    void execute(void *command) override;
    // Slot 5 (0x8151c0): carries out a tribute.
    virtual void executeGiveAttribute(TRIBE_Command_Give_Attribute *command);
    // Slot 6 (0x812970): sends a tribute (kind 108).
    virtual void giveAttribute(WorldPlayerIndexIncludingGaia player, char toPlayer, char attribute, float amount, float fee);
    // 0x8120b0: sends a game command (103) of the
    // kind 11, one of a computer player's settings (its +0x4) and value (its
    // +0xc): the AI's set-strategic-number and set-difficulty-parameter.
    void sendAISetting(WorldPlayerIndexIncludingGaia player, unsigned char setting, int value);
    // 0x812bf0: sends a game command (103) of the kind 0: a player's stance
    // toward another (the player's slot 5, the AI's set-stance).
    void sendDiplomacy(WorldPlayerIndexIncludingGaia player, short other, short stance);
    // 0x812620, 0x812e90: a resource bought (kind 123) or sold (122) in
    // hundreds at a market (its number), from a player.
    void buy(WorldPlayerIndexIncludingGaia player, unsigned char attribute, unsigned char amount, int market);
    void sell(WorldPlayerIndexIncludingGaia player, unsigned char attribute, unsigned char amount, int market);
    // 0x8131b0: a unit set to carry and trade a resource (kind 109, one
    // unit), from a player.
    void setTradeAttribute(int unit, WorldPlayerIndexIncludingGaia player, int attribute);
    // 0x812670: sends the cancel of an object (kind 106; a building's
    // construction, or the object deleted), from its owner (none without
    // one).
    void cancelBuild(class RGE_Static_Object *object);
    // 0x813390: an unload of objects (buildings or transports) at a place
    // (-1, -1 where they stand), of a kind (3: one object, by its number),
    // sent from their player; the tactical AI's step 15 lets its garrisons
    // out with it.
    void sendUnload(class RGE_Static_Object **objects, short count, float x, float y, char kind, int target);
    // 0x812060, a game command (103) of the kind
    // 0xd, farms queued at a player's mills (the game screen's commands
    // 0xad, 0xae); 0x812fc0, the command 0x79 of an object's number (the
    // game screen's command 0x34), from its owner.
    void sendQueueFarms(WorldPlayerIndexIncludingGaia player, short count);
    void sendSetRetreatPoint(int object);
    // 0x8128a0: a game command (103) of the kind 1,
    // the game's speed (the game screen's speed keys).
    void sendGameSpeed(WorldPlayerIndexIncludingGaia player, float speed);
    // 0x812b50: a game command (103) of the kind 9 for a player with a
    // byte (the game screen's commands 0x9b and 0x9c, with 0 and 1);
    // 0x812900: a gate's lock toggled (kind 114, the object's number; its
    // owner's command).
    void sendProdQueueOn(WorldPlayerIndexIncludingGaia player, unsigned char value);
    // 0x812100: a game command (103) of the kind 5 of a
    // player and a byte: the diplomacy dialog's allied victory box (and
    // the computer player's main AI when it allies with a player, 0x515fe0).
    void sendAlliedVictory(WorldPlayerIndexIncludingGaia player, unsigned char value);
    // 0x8126e0: a game command (103) of the kind 6: a cheat of a player.
    void sendCheat(WorldPlayerIndexIncludingGaia player, short cheat);
    // 0x812bb0: a game command (103) of the kind 4 with a value, from a
    // player: the game's +0x5d8 set (AEGIS, the cheat's instant building).
    void sendGameFlag(WorldPlayerIndexIncludingGaia player, short flag);
    // 0x812730: a relic dropped by the object carrying it (kind 126), from
    // its owner (none without one).
    void sendDropRelic(class RGE_Static_Object *object);
    void sendToggleGate(int object);
    // 0x812d60: a technology researched at a building (kind 101, no
    // flag: -1), from the building's player, whose pending debits take the
    // technology's cost once it is sent; nothing for no building.
    void researchAt(class RGE_Static_Object *building, int tech);
    // 0x812ab0: units of a master trained at several
    // buildings of a master (kind 129; the game screen's train button with
    // every building of the kind selected).
    void sendMultiQueue(WorldPlayerIndexIncludingGaia player, class RGE_Static_Object **buildings, short buildingMaster,
                      short buildingCount, short master, short count);
    // 0x8132b0: a unit order (kind 117) of objects of an order kind, on a
    // target (-1 for none) and a place, sent from the first object's player
    // (the main view's game modes 7/0x65 and 0x70: kind 2, at a place).
    void sendUnitOrder(class RGE_Static_Object **objects, short count, char kind, char argument,
                      class RGE_Static_Object *target, float x, float y, int uniqueId);
    // 0x812210: a building of a master sent to be built at a place by
    // units (kind 102, the unique number -1, a byte for the building's
    // +0x254), from the first unit's player, whose pending debits take the
    // master's cost once sent (the human player's placing of a building).
    void sendPlaceBuilding(class RGE_Static_Object **units, short count, short master, float x, float y, char unk);
    // 0x8123e0: a line of wall of a master between two tiles sent to be
    // built by units (kind 105), from the first unit's player.
    void sendPlaceWall(class RGE_Static_Object **units, short count, short master, int x1, int y1, int x2, int y2);
    // 0x812ee0: the gather point of buildings set (an object's number, -1
    // for a place), sent as a command (kind 120).
    void sendSetGatherPoint(class RGE_Static_Object **objects, short count, int target, float x, float y);
    // 0x8127a0: a flare (kind 0x73) of a player
    // from this computer's comm player at a place, sent to every player
    // (the main view's game mode 0x88: a flare).
    void sendFlare(WorldPlayerIndexIncludingGaia player, CommPlayerIndexIncludingGaia from, int unk, float x,
                      float y);
    // 0x812c60 (the panel of the selected object's
    // mill button): a game command (103) of the kind 14 for a player with a
    // count.
    void sendUnqueueFarms(WorldPlayerIndexIncludingGaia player, short count);
    // Of units, from the first one's player: attacking the ground at a place
    // (0x812150, kind 107), a repair of a target (0x812cb0, 110), a special
    // order on a target (0x813030, 116), a resource to trade for (0x813200,
    // 109).
    void sendAttackGround(class RGE_Static_Object **units, short count, float x, float y);
    void sendRepair(class RGE_Static_Object **units, short count, class RGE_Static_Object *target);
    void sendSpecial(class RGE_Static_Object **units, short count, class RGE_Static_Object *target,
                     unsigned char kind);
    void sendTradeAttribute(class RGE_Static_Object **units, short count, int attribute);
    // 0x8129d0: a unit back to its work (kind 128); 0x813140: the town bell
    // rung or stopped at a building (kind 127): from the object's owner.
    void sendGoBackToWork(class RGE_Static_Object *unit);
    void sendTownBell(class RGE_Static_Object *building, char ring);
    // 0x812310: sends a build command (kind 102) of a master at a place,
    // built by units, with the build list's unique number; once sent, the
    // master's cost is a pending debit of the player.
    void sendBuild(WorldPlayerIndexIncludingGaia player, int *units, int count, short master, float x, float y,
                   int uniqueBuildId);
    // 0x812530: sends a line of wall (kind 105) of a master from one tile
    // to another (each end kept within 0 to 480), built by units.
    void sendBuildWall(WorldPlayerIndexIncludingGaia player, int *units, int count, short master, int x1, int y1,
                       int x2, int y2, int unk);
    // 0x812a40: sends a train command (kind 100) of a master at a building
    // (none for a building below 0); once sent, the master's cost is
    // added to the player's pending debits.
    void sendTrain(WorldPlayerIndexIncludingGaia player, int building, short master, int unk);
    // 0x812de0: sends a research (kind 101) of a technology at a building
    // (none for a building below 0); once sent, the technology's cost is
    // added to the player's pending debits.
    void sendResearch(WorldPlayerIndexIncludingGaia player, int building, short tech, int unk);
    // 0x8130e0: sends the spies bought (a game command, 103, of the kind
    // 10); once sent, 400 gold is added to the player's pending debits.
    void sendBuySpies(WorldPlayerIndexIncludingGaia player);

    // What carries out each of the game's kinds of command. Not
    // reconstructed yet.
    void executeBuild(TRIBE_Command_Build *command);                    // 0x8138a0
    void executeAttackGround(TRIBE_Command_Attack_Ground *command);     // 0x813770
    void executeBuildWall(TRIBE_Command_Build_Wall *command);           // 0x813d30
    void executeBuy(TRIBE_Command_Buy_Sell_Attribute *command);         // 0x814080
    void executeCancelBuild(TRIBE_Command_Cancel_Build *command);       // 0x8140d0
    void executeDiplomacy(TRIBE_Command_Diplomacy *command);            // 0x814110
    void executeDropRelic(TRIBE_Command_Drop_Relic *command);           // 0x814190
    void executeExplore(TRIBE_Command_Explore *command);                // 0x814470
    void executeFlare(TRIBE_Command_Flare *command);                    // 0x8144f0
    void executeGame(TRIBE_Command_Game *command);                      // 0x814610
    void executeGate(TRIBE_Command_Gate *command);                      // 0x815110
    void executeGoBackToWork(TRIBE_Command_Go_Back_To_Work *command);   // 0x815610
    void executeMake(TRIBE_Command_Make *command);                      // 0x815640
    void executeMultiQueue(TRIBE_Command_Multi_Queue *command);         // 0x815840
    void executeOffboardTrade(TRIBE_Command_Offboard_Trade *command);   // 0x815aa0
    void executeQueue(TRIBE_Command_Queue *command);                    // 0x815ad0
    void executeRepair(TRIBE_Command_Repair *command);                  // 0x815b50
    void executeResearch(TRIBE_Command_Research *command);              // 0x815bf0
    void executeSell(TRIBE_Command_Buy_Sell_Attribute *command);        // 0x815e10
    void executeSetGatherPoint(TRIBE_Command_Set_Gather_Point *command); // 0x815e60
    void executeSetRetreatPoint(TRIBE_Command_Set_Retreat_Point *command); // 0x815f90
    void executeSpecial(TRIBE_Command_Special *command);                // 0x8160d0
    void executeTownBell(TRIBE_Command_Town_Bell *command);             // 0x816130
    void executeTradeAttribute(TRIBE_Command_Trade_Attribute *command); // 0x816180
    void executeCreate(RGE_Command_Create *command);                    // 0x8161d0
    void executeUnitOrder(TRIBE_Command_Unit_Order *command);           // 0x816250
    void executeUnitTransform(TRIBE_Command_Unit_Transform *command);   // 0x8169f0
    void executeUnload(TRIBE_Command_Unload *command);                  // 0x816a60
    // 0x816f40: a wall's end carried on from a tile by a number of steps
    // in a direction: a segment paid for and made on each free tile (a tile
    // in the way is tried again, not stepped over), put at the front of the
    // list or added at its end. Whether every step made one.
    bool buildWallEnd(WorldPlayer *player, TRIBE_Master_Building_Object *master, int uniqueBuildId, int x, int y,
                      int dx, int dy, int steps, RGE_Static_Object **segments, int *count, int atFront);
    // 0x8170a0: a line of a wall from one tile to another (straight or
    // diagonal), a segment paid for and made on each free tile and added to
    // the list (the count after it), until one cannot be paid. For a human
    // player whose line made one and paid for all: its ends carried on to
    // a wall within two tiles behind its start (extendStart) and past its
    // end (extendEnd), and, with joinNeighbour, toward the one wall next to
    // its start.
    void buildWallLine(WorldPlayer *player, TRIBE_Master_Building_Object *master, int uniqueBuildId, int x1, int y1,
                       int x2, int y2, RGE_Static_Object **segments, int *count, int extendStart, int extendEnd,
                       int joinNeighbour);
    // 0x817380: from a tile with a wall (class 0x1b), whether a line in a
    // direction reaches, within two free tiles, the map's edge, shallow
    // water, a wall, a gate (0x27), an object of class 0xf or a tile whose
    // flags say 0x600; the free tiles before it into `steps`.
    int findWallEnd(WorldPlayer *player, TRIBE_Master_Building_Object *master, int x, int y, int dx, int dy,
                    int *steps);
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(TRIBE_Command) == 0x2904, "");
#endif
