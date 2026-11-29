// taitacmd.h: the game's tactical AI (TribeTacticalAIModule, by RTTI), its
// groups of units (TacticalAIGroup, by RTTI) and the targets it keeps.
//
// Original path: game/ai/taitacmd.h is provisional; the code (0x51c5d0 to
// 0x5361d0) is game/ai/taitacmd.cpp and taitacmd2.cpp (source anchors). The
// class names are from RTTI; every other name is ours. The module's load
// constructor and its save are written.

#pragma once

#include "game/ai/aitacmd.h"
#include "game/ai/managedarray.h"
#include "game/baseworld.h"

class RGE_Static_Object;
class TribeMainDecisionAIModule;

// A target of the tactical AI ("No Target" when empty): no virtual
// function, so no name from RTTI. A list of them is a ring through m_next
// and m_previous, around the module's own one. 0x124 bytes.
class TacticalAITarget {
public:
    TacticalAITarget();                         // 0x51c5d0

    int unk_0x0;                                // +0x0
    int unk_0x4;                                // +0x4, -1
    int unk_0x8;                                // +0x8
    int unk_0xc;                                // +0xc
    int unk_0x10;                               // +0x10
    int unk_0x14;                               // +0x14, -1
    char m_name[0x100];                         // +0x18
    int unk_0x118;                              // +0x118
    TacticalAITarget *m_next;                   // +0x11c
    TacticalAITarget *m_previous;               // +0x120
};

// A group of the tactical AI's units. 0x2fc bytes; one slot (0x9be278). The
// groups are a ring through m_next and m_previous, around the module's own
// one.
class TribeTacticalAIModule;

class TacticalAIGroup {
public:
    TacticalAIGroup();                          // 0x51c640
    // noexcept: its list's destructor is not (baseworld.h).
    virtual ~TacticalAIGroup() noexcept;        // slot 0, 0x5210b0 (deleting), 0x520ec0
    // The group's update (each pass of the module's maintain): its members
    // gone, dead or of another player taken out and the others' middle
    // kept (+0x1e4); whether it is idle (bit 0 of +0x1f0, the time it was
    // last busy in +0x180); a group in state 2 with no more members than
    // +0x2f8 sent back to the town (0); the free members of an attack group
    // (100, 102), idle for 3 seconds, sent (0x533ae0, priority 100) against
    // the last target of the others they may attack and reach; its targets
    // (+0x18c) gone, allied or of a player who lost taken out, the task
    // then given up (0x5278d0) and the group put in state 2. 1.
    int update(TribeTacticalAIModule *tacticalAI);  // 0x529590
    // Its member of an index taken out, the rest moved down: 1, or 0 for an
    // index of 60 or more.
    int removeMemberAt(unsigned int index);     // 0x524730
    // The group's part of a saved game (the module's save writes each
    // group in turn): its numbers, members and places, its path last.
    Result save(Stream *stream);                // 0x524820
    // That part read back (the module's load reads each group in turn).
    Result load(Stream *stream);                // 0x5232d0
    // A target (its id) taken out of its targets (+0x18c, +0x188 of them).
    void removeTarget(int id);                  // 0x524490
    // Its task given up: waiting (state 1, +0x44 clear), no target, no
    // places (+0x154), no targets (+0x188); its place (+0x164) set at its
    // members' middle (+0x1e4) when asked (1).
    void resetTask(char keepPlace);             // 0x5278d0
    // Whether an object (its id) is among its members (+0x50, +0x140 of
    // them): 1 or 0.
    int hasMember(int id);                      // 0x521d50
    // An object taken out of its members, the rest moved down and the last
    // place set to -1: 1, or 0 when it was not one.
    int removeMember(int id);                   // 0x5246c0
    // An object (its id) added to its members unless it has 60, the
    // world's time kept (+0x1e0): whether it was.
    int addMember(int id);                      // 0x5214f0
    // Its member of an index, counting only the places that hold one; -1
    // for none.
    int getMember(int index);                   // 0x5231a0
    // A target (its id) added to its targets (+0x18c) unless it holds 19:
    // whether it was.
    int addTarget(int id);                      // 0x5214c0
    // Its target of an index (+0x18c), -1 past the 20th.
    int getTarget(unsigned int index);          // 0x523100
    // Its kind's name (+0x48: 100 LandAttack to 109 LandTrade; "Unknown").
    const char *getTypeName();                  // 0x523120
    // Whether every member is within the strategic number 41 (23 for a
    // group of 108) of its place (+0x164; from its edges, less 1); a
    // transport (104) always is.
    int isAtPlace(TribeTacticalAIModule *tacticalAI, TribeMainDecisionAIModule *mainAI);  // 0x523200
    // The group given a task (+0x184, the turns it waited, cleared but for
    // 7 and 12): 0 and 1 stop its members; 2 attacks its target (+0x14c;
    // its patrol path first, of 256 points at most), 19 too without the
    // path; 6 sends its free members to explore, 8 to their target; 7 and
    // 12 bring them to its place (within the strategic number 41, or 1),
    // members on the way left alone unless forced; 9 gives them an order on
    // the target; 16 a target order through the player (slot 45) to those
    // not attacking; 18 sends them near +0x2e4 (20 tiles each way, at
    // random). Others log that there is nothing to do and give 0; 1.
    int task(TribeTacticalAIModule *tacticalAI, TribeMainDecisionAIModule *mainAI, int taskType,
             int force);                        // 0x527970
    // Whether a bit of its flags (+0x1f0 on) is set.
    bool testFlag(int bit);                     // 0x522f40
    // 0x522b60 (strategic number 240 above 0): its free infantry (22
    // masters, 60 at most) sent into its rams (35, 422 and 548, 10 at
    // most; 6 into a siege ram, 4 into the others) that hold none yet, in
    // turn until none is left; the number sent.
    int loadIntoRams(TribeTacticalAIModule *tacticalAI, TribeMainDecisionAIModule *mainAI);
    // 0x524500: what a boarding group does when its carrier has no room
    // for its leader: its members not aboard anything (+0x24) taken out;
    // with three or more of them they are stopped (100) and make a new
    // numbered group of the same kind and flags, waiting (state 1, no
    // target), sized to them (the new group let go when none was added).
    // 0 without the tactical AI, else 1.
    int splitOffUnboarded(TribeTacticalAIModule *tacticalAI);

    UnitPath m_path;                        // +0x4
    TacticalAIGroup *m_next;                    // +0x38
    TacticalAIGroup *m_previous;                // +0x3c
    int m_id;                               // +0x40, -1
    int m_isUnderWay;                               // +0x44
    int m_type;                               // +0x48, -1
    int unk_0x4c;                               // +0x4c, -1
    int m_members[60];                           // +0x50, -1 each
    int m_memberCount;                              // +0x140
    int m_wantedMemberCount;                              // +0x144
    int m_state;                              // +0x148
    int m_targetId;                              // +0x14c, -1
    int m_targetMasterId;                              // +0x150, -1
    float m_targetX;                            // +0x154, -1
    float m_targetY;                            // +0x158, -1
    float m_targetZ;                            // +0x15c, -1
    int unk_0x160;                              // +0x160
    float m_placeX;                            // +0x164, -1
    float m_placeY;                            // +0x168, -1
    float m_placeZ;                            // +0x16c, -1
    int unk_0x170;                              // +0x170
    int unk_0x174;                              // +0x174
    int m_transportGroupId;                              // +0x178, -1
    int m_transportGroupType;                              // +0x17c, -1
    int m_lastBusyTime;                              // +0x180
    unsigned char m_waitTurns;                    // +0x184, the turns it waited for its members (task 7)
    int m_targetCount;                              // +0x188
    int m_targets[20];                          // +0x18c, -1 each
    int unk_0x1dc;                              // +0x1dc, -1
    int m_lastMemberAddTime;                              // +0x1e0
    float m_middleX;                            // +0x1e4, a place (x; runTownDefence)
    float m_middleZ;                            // +0x1e8
    float m_middleY;                            // +0x1ec, its y
    int m_flags;                              // +0x1f0, 32
    int m_memberBusyTimes[60];                          // +0x1f4
    float m_wanderX;                            // +0x2e4, a place (x; task 18)
    int m_wanderZ;                              // +0x2e8
    float m_wanderY;                            // +0x2ec, its y
    int m_wanderStartTime;                              // +0x2f0
    int m_targetSearchIndex;                              // +0x2f4
    int m_retreatMemberCount;                              // +0x2f8, -1
};

// A target the tactical AI's gatherers were sent to, and how many (8
// bytes; both words compared).
struct TacticalAITargetCount {
    int m_id;                                   // +0x0
    int m_count;                                // +0x4

    bool operator==(const TacticalAITargetCount &other) const
    {
        return m_id == other.m_id && m_count == other.m_count;
    }
};

// What the tactical AI holds at +0x2180 (class not known: its constructor
// and destructor are inline, in exception states of their own: its
// targets' array in state 0x12, the whole in 0x13 of the module's load).
// 0x44 bytes: the module's words from +0x21c4 on are its own members, which
// its constructors' initialisers set after this one is made.
class TacticalAIList {
public:
    // The count of a target (by its id), NULL for none (the array's
    // operator[] expanded).
    TacticalAITargetCount *findTarget(int id);  // 0x522af0
    // The count of a target (by its id), 0 for none (the information AI's
    // findGatherTarget adds it to an object's gatherers).
    int targetCount(int id);                    // 0x524300
    // A target counted once more, or added with a count of 1.
    void countTarget(int id);                   // 0x521540

    // The targets the gatherers were sent to this turn (ManagedArray's
    // resize of these is 0x524790, written once in the template).
    ManagedArray<TacticalAITargetCount> m_targets;  // +0x0
    // +0x14: the four resources (0 to 3) in the order of the gatherers they
    // want, the most first; +0x24 the villagers gathering each, +0x34 how
    // many each wants (0x535b20).
    int m_resourceOrder[4];                     // +0x14, 0 to 3
    int m_gatherers[4];                         // +0x24
    int m_wantedGatherers[4];                   // +0x34

    // The targets' count cleared (0x4c87e0: the linker's one copy of it and
    // AIAction's destructor, which also clear a word at +0x4).
    void clear();
};

// An entry of the tactical AI's table at +0x684 (0x18 bytes).
struct TacticalAIEntry {
    int m_id;                                // +0x0, -1
    int m_resource;                                // +0x4, -1
    int m_quota;                                // +0x8, -1
    int m_gatheredAmount;                                // +0xc, -1
    int m_targetId;                               // +0x10, -1
    int m_taskTime;                               // +0x14
};

// 0x2570 bytes; 17 slots (0x9be28c).
class TribeTacticalAIModule : public TacticalAIModule {
public:
    // A saved game's: what save writes read back (the result tells of a
    // failure).
    TribeTacticalAIModule(int player, Result *result, Stream *stream);    // 0x51c830
    TribeTacticalAIModule(int unused, int player);  // 0x5205f0
    virtual ~TribeTacticalAIModule();           // slot 0, 0x5210e0 (deleting), 0x520f10
    // Slot 12, the update of its player's turn: the attack groups' sizes
    // grown every number 99 of minutes; with the number 239 the town put
    // about the middle of the map; an attack asked once the number 104 of
    // seconds is past; the enemy (+0x211c, or the number 249's player) and
    // the players to spare (+0x2130: itself and the friend) chosen by the
    // diplomacy AI, which is asked for the relations; then 0x521d90.
    int update(int unk) override;             // slot 12, 0x529c00
    virtual Result save(Stream *stream);        // slot 15 (the save), 0x5251d0
    // Slot 16, a notification of its player (WorldPlayer's gatherObject): of
    // an object (id) and another (otherId); the last two are not read.
    // 0x68 clears a building's place (clearBuildingPlace), 0x6c lets the
    // information AI see the other object, 0x6d/0x6e and 0x72/0x73 set
    // its flags of a player (the id) on and off, 0x88 cancels what the
    // other (a unit of its own) works on. 0x201, an object of its own
    // attacked: once each until maintain lets it go (not for a projectile
    // nor by itself; not for a boats' or explorers' group, nor an attack
    // group under way with the number 231 set), an attack asked, the
    // diplomacy AI told, the attack recorded, a villager defended
    // (defendVillager), a fishing boat stopped; then a ready attack group
    // sent against the attacker, or free units (see the function).
    virtual void notify(int id, int unk2, int message, int otherId, int unk5, int unk6);  // slot 16, 0x52ff40

    void setMainAI(TribeMainDecisionAIModule *mainAI);  // 0x527960
    // An object of its player made (the main AI's addObject): a villager's
    // id kept in +0xf8, a soldier's in +0x120, a boat's in +0x148 (and by
    // its class in +0x15c to +0x198), a 19's in +0x1c0; the town centre
    // (or, unless the strategic number 239 is set, a building within the
    // strategic number 74 of it) gives the place of the town (+0x253c).
    void addObject(RGE_Static_Object *object);  // 0x521110
    // An object of its player that goes (by its id; the main AI's
    // removeObject): first 0x531c70; then taken out of the first of the
    // villagers', soldiers' and 19s' arrays that holds it, else out of the
    // boats' (+0x148) and the first of their classes' (+0x15c to +0x198);
    // then 0x531c20. The plan of +0x21f4 is cleared when its item (+0x2318)
    // was for the object, or for a building of its unique number.
    void removeObject(int id);                  // 0x524320
    // Told of a building the build AI's item was for once it is finished:
    // nothing (0x43a3d0, the linker's one empty body of one argument).
    void buildingFinished(RGE_Static_Object *building);
    // What removeObject does first: the object out of +0x10c and of the
    // gatherers' table (removeGatherer); then, for a villager gathering or
    // carrying (0x261, 0x265), its entry's resource counted one gatherer
    // less (+0x2180's m_gatherers): the entry is already gone by then, so
    // only a second entry of the id would be found.
    void removeWorker(int id);                  // 0x531c70
    // What it does last: the object out of the group that holds it, the
    // group let go once it has no members; whether it was one.
    int removeFromGroup(int id);                // 0x531c20
    // The gatherers' table's entry of an object (+0x684, 250), NULL for
    // none.
    TacticalAIEntry *getGatherer(int id);       // 0x52e160
    // The group (of the ring at +0x1dfc) an object is a member of, NULL for
    // none.
    TacticalAIGroup *getGroupOf(int id);        // 0x52e300
    // Whether an object is a member of a group.
    int hasGroupOf(int id);                     // 0x52f160
    // Whether a monks' group (108) has an object (its id) for its target.
    bool isRelicTargeted(int id);               // 0x52e350
    // The group of a number (+0x40) taken out of the ring and deleted: 1,
    // or 0 for none.
    int removeGroup(int groupId);               // 0x531df0
    // What the AI's facts and fact values ask: the boats (+0x148's count;
    // 0x52e190), the members of its groups of kind 0x66 (0x52e1a0), the
    // soldiers (+0x120's count; 0x52e1d0), the members of its groups of
    // kind 0x64 (0x52e1e0), the warships (+0x15c's count; 0x52e210).
    int getBoatCount();                         // 0x52e190
    int getGroupKind102MemberCount();                         // 0x52e1a0
    int getSoldierCount();                         // 0x52e1d0
    // What WorldPlayer's AI log (slot 73) prints: the civilians (+0xf8's
    // count; the linker's body at 0x4b0a40), the explorers (+0x10c's count,
    // 0x530ba0, and its +0x8, 0x52d3b0), and +0x1df4 (0x530bb0) and +0x1df8
    // (0x52d3c0).
    int getCivilianCount();
    int getExplorerCount();
    int getWantedExplorerCount();
    int getGathererCount();
    int getWantedGathererCount();
    int getGroupKind100MemberCount();                         // 0x52e1e0
    int getWarshipCount();                      // 0x52e210
    // hold-koh-ruin: the player or an ally (both ways) holds a ruin; and
    // hold-relics: they hold every relic of the world (taitacmd.cpp).
    int isHoldingRuins();                       // 0x522f70
    int isHoldingAllRelics();                   // 0x523020
    // The AI's attack-now (and its main AI's message 8): the free soldiers
    // (then the free warships), as many as the strategic number 227 (228)
    // is a percentage of, cut into groups (within the strategic number
    // 230), each an attack group of its own (100, the boats' 102; its
    // flag 8 set), its members told to stop; on the two easiest levels
    // half of each group may come back (+0x2f8).
    void attackNow();                           // 0x52b300
    // The AI's up-request-hunters (0x531e60): the first food gatherer
    // (+0x684, its resource 0) of its player's objects, alive with a unit
    // AI, hunting (0x265, 0x261 or 0x278) a boar (0x30, 0x336, 0x3a8,
    // 0x473), gets a number of helpers (sendHelpers).
    void requestHunters(int count);                 // 0x531e60
    // The AI's up-retask-gatherers (0x531ff0): up to a number of the
    // gatherers of a resource (5: the food's hunters of a boar) alive with
    // a unit AI and not attacking, building or repairing (600, 0x25a,
    // 0x26a) sent back to work (resendGatherer, the world's time).
    void retaskGatherers(int resource, int count);  // 0x531ff0
    // The AI's up-retreat-now (0x532160): its soldiers (+0x120, +0x134;
    // not those of class 43) sent to work on its town centre (109) and its
    // warships (+0x15c) on its dock (45), each at the place of the town
    // when there is none (RGE_Command's sendWork).
    void retreatNow();
    // The AI's up-send-scout (0x534c40): a unit counted among the ones sent
    // (+0x2158) and sent to explore (sendToExplore, made an explorer when
    // it is one of the villagers) the tile findExploreTile finds for it,
    // else the place given.
    int sendScout(int unit, float x, float y);
    // A strategic number set (taitacmd2.cpp): some numbers are scaled by
    // the game's difficulty first (unless the number 229 is 1), some kept
    // in their bounds, some passed on to the information AI.
    void setStrategicNumber(int number, int value); // 0x5328c0
    // A strategic number, -1 for one out of range.
    int getStrategicNumber(int number);             // 0x533ac0
    // What the main AI's update runs every pass: every 10 seconds the
    // objects of the +0x2510 list that are gone (or whose slot 66 is 0)
    // taken out, and +0x2538 set when one is within the strategic number
    // 74 (plus 4) of the player's town centre; then each group that its
    // update (0x529590) ends is let go.
    void maintain();                        // 0x522900
    // An attack of a kind asked (+0x21c4), unless one is, when the
    // strategic number 134 allows the kind (0 any) (taitacmd2.cpp).
    void requestAttack(int kind);               // 0x52d410
    // What the update runs last: the steps of its turn (+0x21c8,
    // 0 to 19) run one after the other while the world's time left for the
    // computer players lasts (a step that is not over is run again), each
    // step's time kept (+0x23dc, the mean of 20 in +0x23e0); the last step
    // starts again from 0 and passes the turn on (the world's 0x7379b0).
    // The time taken is spent from the world's. Step 11 repairs a building
    // of its own, 12 a damaged one, 13 and 14 build, 18 runs the
    // information AI's 0x510020. 1, or the last step's.
    int runSteps();                             // 0x521d90
    // Step 0: the groups without members let go (gathered first); each
    // free trade cart (class 19) made a trade group (109, wanting 1) at its
    // place; then the explorers' groups (101) made (waiting in state 1,
    // wanting the strategic number 43) or let go (those in state 0, then
    // 1) to one for each number 43 of soldiers (+0x120), the number 42 at
    // most; and the attack groups (100) to one for each number 16 of the
    // soldiers left, the number 36 at most (each wanting the number 16 and
    // a random part of the number 98 more, the number 26 at most; one with
    // the bit 3 of +0x1f0 set stops their letting go).
    void planGroups();                          // 0x5335b0
    // The trade carts (+0x1c0) in no group kept in +0x2144: how many (one
    // kept already counts too).
    int collectFreeTradeCarts();                // 0x5311d0
    // The boats', +0x170 (fishing, class 21), +0x184 (trade, 2), +0x198
    // (transports, 20) and +0x15c (warships, 22 and 53), in no group kept
    // in +0x2144: how many (one kept already counts too).
    int collectFreeFishingBoats();              // 0x530e40
    int collectFreeTradeBoats();                // 0x5310e0
    int collectFreeTransports();                // 0x5312c0
    int collectFreeWarships();                  // 0x5313b0
    // Step 3, as step 0 for the boats: the boats' attack and explore groups
    // (102, 103) without members let go; each free fishing boat, trade boat
    // and transport made a group of its own (105, 106, 104; a transport's
    // wanting the strategic number 66 and one) at its place; then the
    // attack groups made (waiting in state 1, wanting the number 59) or let
    // go (those in state 0, then 1, unless the bit 3 of +0x1f0 is set) to
    // one for each number 59 of warships, the number 58 at most; and the
    // explore groups to one for each number 62 of the warships left, the
    // number 61 at most.
    void planBoatGroups();                      // 0x532ea0
    // Step 4, as step 6 for the boats: the boats' attack and explore groups
    // (102, 103) not under way set at their first member's place; then each
    // group of 102, 103 and 104 that wants more members given the free
    // warships: all of them when they are not more than it wants, else the
    // nearest to its place one by one; one with the bit 3 of +0x1f0 set
    // wants what it has.
    void fillBoatGroups();                      // 0x52d950
    // The boats' groups (102 to 106) in state 6 counted (step 5 asks).
    // A unit of its player in the way of a building (the build AI's
    // buildFailed): when it does nothing (isDoingAction -1), the corners
    // and the middles of the sides of a rectangle (2 tiles outside it)
    // tried in turn, and the unit sent (range 1, priority 100) to the
    // nearest it can stand on. Whether it was sent.
    int moveAside(int id, float left, float top, float right, float bottom);   // 0x521b30
    // Whether the object of a number has a unit AI carrying out an action
    // (getCurrentAction; -1 for none).
    int isDoingAction(int id, int action);      // 0x52b930
    int countBoatGroupsExploring();             // 0x531980
    // An ally's call to attack a player at a place (its main AI's message
    // 2 or 3, which taitacmd2.cpp's 0x52bc70 sends): while an attack is
    // asked (+0x21c4), the player disliked fully (100) and each attack
    // group (100, 102) that waits for more members (+0x144 above +0x140)
    // made to wait for no more. Whether an attack was asked.
    int helpAttack(int from, int player, int x, int y);  // 0x5319d0
    // The steps of runSteps (in their order) named FUN_.
    void planVillagers();
    int taskVillagers(unsigned int start, unsigned int budget);
    // Step 5: first each group of the other kinds (not 100 to 103) in
    // its first states (0, 1): one with all its members, at its place (or
    // with one member) and idle (bit 0 of +0x1f0) is set to its work (a
    // fishing group, 105, state 8; a trade group, 106, 9; a transport,
    // 104, 1); one not at its place is brought there (task 7). Then each
    // of these groups (not 109) past its first states: waiting (+0x44
    // clear), a fishing group is given the fish its leader can reach
    // (findGatherTarget, five tried) and a trade group its trade place
    // (slot 114), each else made to explore (state 6, task 6); then the
    // task of its state. Exploring (6), a trade group with a trade place,
    // or a fishing group with fish while others explore, comes back
    // (state 1, at its leader's place, task 1); a fishing group alone
    // without one explores while its leader is not told to explore
    // (0x2c1). Fishing (8) or trading (9), a group whose target went or
    // whose leader is free waits again (state 1) -- TODO(decomp): the
    // executable then goes on with the group after it, which is passed
    // over; a trade group whose leader has an action (slot 124) is sent
    // to a better trade place when there is one it can reach.
    void runBoatGroups();                       // 0x533da0
    // Step 6: the groups of kinds 100 and 101 set at their first member's
    // place (when +0x148 is 0 or 1); then the groups of 101, then of 100,
    // that want more members (+0x140 below +0x144) given them from the free
    // soldiers (collectFreeSoldiers): a group with the bit 3 of +0x1f0 set
    // takes what it has; one at +0x44 = 1 is passed over; a group of 101
    // that wants one takes a scout (448, 546, 441, 751, 752) first; the
    // rest are chosen by g_unitGrouping (0x7d5d50, within the strategic
    // number 230), the group then wanting what it got.
    void fillGroups();                          // 0x52dbe0
    // The soldiers (+0x120) in no group kept in +0x2144 (not of the class
    // 43, nor 18 at a level that does not allow the behaviour 0): how many.
    int collectFreeSoldiers();                  // 0x530f30
    // A group's place (+0x164) set at its first member's: whether it has
    // one.
    int placeGroupAtLeader(TacticalAIGroup *group);  // 0x532510
    // Its groups' targets and the objects of +0x134 marked on a placement
    // map (the information AI's, for a building): each place itself 255,
    // the tiles around it lowered by 10.
    void markOnPlacementMap(class InfluenceMap *map);  // 0x532570
    // Step 7: from the group +0x2360 names (or the first), each group but
    // the boats' that fish, trade or carry, in its first states (0, 1):
    // one with all its members (a leader that cannot reach the town centre
    // in its zone makes it take those it has) and at its place (or that waited
    // more than 10 turns) has them stopped and its next state set (an
    // explorer 6, a trader 9, an attack 2, a boat attack 6 when there is
    // no enemy to attack, a group of 108 21); the others are brought to
    // their place (task 7). The next group kept in +0x2360 while the
    // budget lasts, -1 once all are done.
    void startGroups(unsigned int start, unsigned int budget);  // 0x529320
    // The information AI's count of the objects of the first player of
    // +0x211c (0 for none).
    int countTargetObjects();                   // 0x530c10
    // A new group put last in the ring (+0x1dfc), numbered (+0x40, from
    // +0x20f8, +0x20fc counted) when asked; NULL when none can be made.
    TacticalAIGroup *newGroup(int numbered);    // 0x52d2a0
    // The first group of a number, a kind, a state and a target (each -1
    // for any), NULL for none.
    TacticalAIGroup *findGroup(int id, int kind, int state, int target);  // 0x52e220
    // The groups of a kind and a state (each -1 for any) counted.
    int countGroups(int kind, int state);       // 0x530bc0
    // The priority of an order to come along a distance: the strategic
    // number 34 over the distance, 99 at most.
    int priorityFor(float distance);            // 0x52b980
    // A unit given the player's order 0x2d4 (to go to a place within a
    // range, of a priority; a target or -1): 1.
    int moveUnit(int id, int target, float x, float y, float z, float range, int priority);  // 0x52e290
    // A unit (task 8) ordered to a target at a place through the player
    // (slot 100, the target's player 0), kept in +0x2158; 0 for no unit.
    int sendUnitToTarget(int id, int target, float x, float y);    // 0x5357f0
    // 0x535860: an amount of a resource one of its gatherers dropped off
    // added to its entry's count (+0xc) when it gathers that resource (+0x4).
    // WorldPlayer's slot 17 calls it.
    void addDroppedOff(int id, int resource, int amount);
    // The tactical AI's log of the groups' tasks, empty in this build (the
    // linker's one copy of empty functions, 0x44a090).
    void logTask(int group, const char *format, ...) {}
    // Step 8: from the group +0x2364 names (or the first, its bit 6 of
    // +0x1f0 cleared), each group but the boats' that fish, trade or carry,
    // past its first states (0, 1), run by its kind while it waits (+0x44
    // 0: 100 and 102 attack, 101 and 103 explore, 108, 109) or by its
    // state once under way (2, 6, 9, 11, 13, 14, 16 (over after 2 seconds:
    // back to 1), 18, 19, 20). It stops when the group went (its previous
    // one no more leads to it) or set the bit 6 of +0x1f0 (not done); the
    // next group kept in +0x2364 while the budget lasts, -1 once all are
    // done.
    void updateGroups(unsigned int start, unsigned int budget);  // 0x528b20
    // An attack group's (100, 102) run, while an attack is asked (+0x21c4)
    // or its bit 3 is set: with the strategic number 240 its transports
    // loaded first (state 16 when any were); else the information AI's
    // target of the first enemy (findGroupTarget, told whether a transport group
    // waits). Its bit 6 set keeps it in +0x2364 for the next turn. With no
    // target: waiting (state 1), or after 5 seconds idle sent to wander
    // (state 18, task 18) about its middle (into +0x2e4 with its bit 5);
    // with one, bit 5 set and sent: a land attack (100) that must go by
    // water to the transport (task 12, state 11), else to attack (state
    // 2, task 2).
    void runAttackGroup(TacticalAIGroup *group, unsigned int start);    // 0x528230
    // An explore group's (101, 103) run: made to explore (state 6, no
    // target, no places, under way) and given the task 6 (forced); the
    // turn's start is not read.
    void runExploreGroup(TacticalAIGroup *group, unsigned int start);  // 0x5285e0
    // A relic group's (108) run: its relic (the information AI's for its
    // leader, kept in +0x14c; the group let go without one or once it is
    // gone); waiting (state 1) without a monastery near the leader. A
    // relic it can reach by land is gone for (state 19, task 19); one
    // across water by a transport (task 12, state 11) when the leader has
    // a path to it and a place ashore along it; else it waits (state 1,
    // the world's time in +0x180). The turn's start is not read.
    void runRelicHuntGroup(TacticalAIGroup *group, unsigned int start);    // 0x528650
    // A trade group's (109, 106; and state 9) run: its leader, when the
    // group has no target yet, is free or in the action state 101, given
    // the information AI's trade place for it when it can reach it by land
    // (the target and its place kept, task 9, under way).
    void runTradeGroup(TacticalAIGroup *group);         // 0x528990
    // State 2 (attacking): a target still there (state 2 at most, hit
    // points above 0, not an ally's), seen by the leader's player (or a
    // master of class 80) and reachable by land is attacked again (task 2)
    // once the group is idle (bit 0); otherwise the task is given up
    // (resetTask, its place kept); a target gone also stops the members
    // (task 1), the group staying in state 2 while it has targets left.
    void runAttackingGroup(TacticalAIGroup *group);     // 0x52a090
    // State 14 (carried to the target): with its transport group and its
    // carrier (the transport's leader, a unit of its own player), each
    // member ashore makes an attack group (100) with a target still there
    // attack it (task, 100) when it is not its target already and it is
    // within its range (slot 113 with slot 75), or else is stopped (100)
    // unless stopped already (0x2c6). While all are aboard, or some are,
    // the carrier, idle or with an action in the state 2, is sent again to
    // unload at the transport's place (state 10). Once all are ashore the
    // transport waits (state 1, no target) and its carrier goes to the
    // town centre (109, within 1, priority 50); the group drops it and its
    // path: an attack group that can reach its target attacks (state 2,
    // task 2), one that cannot waits with no target; another waits (state
    // 1, task 1) at its place. With no transport or carrier the group
    // waits (state 1, no target).
    void runLandingGroup(TacticalAIGroup *group);       // 0x52a250
    // State 13 (loading): with its transport group and its carrier (the
    // transport's leader; a carrier without room for the leader runs the
    // group's 0x524500 first), each member not aboard is told to board
    // (unless it boards or is ordered 700 already) while the carrier has
    // room for it, a member aboard another carrier or without room is
    // dropped, one aboard with an action stopped. Once all are aboard the
    // carrier is sent (0x535710) to a landing place by the target (the
    // information AI's 0x502c50 within 30, else the group's place), the
    // transport in state 10 with the leader's zone of that place; the
    // group in state 14 (task 15). With no transport or carrier the group
    // waits (state 1, no target).
    void runLoadingGroup(TacticalAIGroup *group);       // 0x52a720
    // State 6 (exploring): an idle group (bit 0 of +0x1f0) busy last
    // longer ago than the strategic number 76 (in seconds) is given the
    // task 6 again (forced).
    void runExploringGroup(TacticalAIGroup *group);     // 0x52aa40
    // State 19 (a monks' group carrying a relic): one with a member of
    // the class 43 (a monk with a relic) goes on to state 20; else the
    // group is let go when its target went or is carried, or, idle for 3
    // seconds, given the task 19 again (forced).
    void runRelicGroup(TacticalAIGroup *group);         // 0x52aab0
    // State 18: back to waiting (state 1, task 1 forced, bit 5 of +0x1f0
    // cleared) once idle half a second after +0x2f0, or 15 seconds after
    // it whatever.
    void runWanderingGroup(TacticalAIGroup *group);     // 0x52abb0
    // State 20 (a monk with a relic): the group is let go when its leader
    // is no more of the class 43; else, the leader free, sent to the
    // nearest monastery (the task 16 on it, forced).
    void runRelicCarrierGroup(TacticalAIGroup *group);  // 0x52ac20
    // State 11 (boarding): its transport group (104, waiting or idle,
    // nearest the leader) taken first (the two linked by +0x178, the
    // transport's state 10, under way), or found again by its number;
    // none forgets it. While its leader has room to carry (slot 56), its
    // members not aboard and with no action are told to board it (the
    // order 0x2cd); once none is, state 13.
    void runBoardingGroup(TacticalAIGroup *group);      // 0x52acf0
    // Step 9, while the information AI knows of intruding buildings (its
    // +0x38c8): first (startTownDefence, with a town centre) its villagers
    // that attack (700, a priority of 50 at most) a villager farther than
    // the strategic number 74 from the town centre stopped; then, with
    // fewer than two soldiers, each intruding civilian it sees (its master's
    // fog visibility for 0x80) building (0x25a) within the number 74 of the
    // town centre and attacked by no soldier of its own is attacked by its
    // free villagers within 10 (two less those that attack it already, so
    // none for one; the number 257, or all, attacking at most).
    void startTownDefence();                    // 0x52f260
    // Then, a part per turn while the budget lasts (+0x2548, the place in
    // the list +0x254c; false when the budget ran out first): 1, its free
    // soldiers in no group sent against the buildings (sendAgainstIntruderBuilding, +0x2550
    // counted); 2, the attack groups (100) near the town (within 1.2 times
    // the number 74 of +0x1e4) not under way (0, 1, 2, 18) given a better
    // building (findIntruderBuildingTarget for its leader, of more value than its target and
    // than a 70's) they can reach to attack (task 2); 3, without soldiers
    // sent, its villagers (the number 257 of them at most, or all).
    bool runTownDefence(unsigned int start, unsigned int budget);  // 0x52f690
    // The soldiers (+0x120) and the villagers (+0xf8) attacking (600) an
    // object (its id).
    int countSoldiersAttacking(int id);         // 0x52d140
    int countVillagersAttacking(int id);        // 0x52d1f0
    // The value of a master (its id) as a building to attack (20000 for
    // 276, a wonder; 10000 for 82; -1 for one not of the list).
    int buildingTargetValue(short master);      // 0x52b700
    // 0x533ae0 (step 9): a unit (with a unit AI) sent against a target:
    // the points of a path first (four floats each, x and y read) added to
    // its way; with no target sent to the place (sendToPlace, range 1, the
    // priority of its distance); a target it attacks already gives 1 at
    // once; else, unless it patrols (0x2dd, not a civilian), the player's
    // attack order (700: a siege weapon, classes 51 and 54, always; others
    // not attacking with `keepTarget`, nor ordered 0x2db, when the
    // strategic number 247 is 0 or they are civilians) or attack move
    // (0x2dd) on the target, in its range. Counted among the ones sent
    // (+0x2158); 0 without the unit or the target. The target's player and
    // `unk` are not read.
    int sendToAttack(int id, float x, float y, int target, int targetPlayer, float *path, int pathCount, int unk,
                     int keepTarget, int priority);
    // 0x52b2a0: a waypoint (a tile, height 1) added to a unit's way through
    // its player (slot 12).
    void addWaypoint(int id, int x, int y);
    // A soldier or villager sent against an intruding building (the
    // information AI's findIntruderBuildingTarget): not one that builds or
    // repairs (actions 0x7d, 0x7c), one doing something else than attack
    // (600), nothing or 0x262 (a villager whatever it does, unless it is
    // stopped, 0x2c6, or attacks, 700), one sent this turn (+0x2158), nor
    // one that attacks something else than a building. One that attacks
    // (or, a class 51 or 54, is to attack: its first order waiting 700)
    // a building of a value (buildingTargetValue) at least the new one's
    // keeps it (true); else it is sent (sendToAttack, priority 50) when the
    // building is in its range (slot 113 with slot 75). Whether it attacks.
    bool sendAgainstIntruderBuilding(RGE_Static_Object *object);  // 0x5352c0
    // Step 10: while the forward builders' groups (107) have fewer members
    // than the strategic number 226, a new one (numbered, waiting in state
    // 1) given that many more of its villagers (taken off the explorers,
    // +0x10c), wanting what it got. Then, when a transport group (104) in
    // state 1 or 0 is (findNearestGroup about 1, 1), each forward builders'
    // group: in state 0 or 1, unless its leader is in another zone than the
    // town centre, given the information AI's target of the first enemy
    // (findGroupTarget) and sent (task 12, state 11, under way); in state 11, 13
    // or 14 run (runBoardingGroup, runLoadingGroup, runLandingGroup).
    void runForwardBuilders();                  // 0x5215b0
    // The nearest group of a kind and a state (-1 any) to a place (its
    // +0x164), within a range (-1 any: then the last group found), its
    // leader of a zone (-1 any); a transport (104) only when no group
    // carries it (+0x178). NULL for none.
    TacticalAIGroup *findNearestGroup(int kind, int state, int range, struct TribeInformationPoint *place,
                                      unsigned int zone);           // 0x52b5a0
    // Whether the map is explored enough for the repairs and the building
    // to start before 90 seconds: the share of the map its player explored
    // (in hundredths) not below the strategic number 167 (when above 0).
    int exploredEnough();                       // 0x52f0e0
    // The number of its villagers building or repairing (0x25a) a target
    // of a master (-1 any), and walls (class 27) among their targets.
    int countBuilders(int *walls, int master);  // 0x52d040
    // Its villager nearest a place, not sent this turn (+0x2158), not of
    // the masters 259 and 214, holding 7 at most, not given the orders
    // 0x2be, 0x2ce, 700 and 0x2cd, nor hunting (0x2c9) a boar that attacks
    // it; -1 for none.
    int findRepairer(struct TribeInformationPoint *place);  // 0x52c390
    // A villager (its id) sent to repair a building (0x2be) it can reach
    // (canReach), counted among the ones sent this turn, unless it attacks
    // (600) or hunts an animal that is dying (0x265, state 2): 1 when it is.
    // One it cannot reach is told to the player's AI (0x52d370) unless it
    // is a wonder (276) or a wall (27).
    int sendRepairer(int id, RGE_Static_Object *building);   // 0x5348b0
    // A villager (its id) sent to a building (0x2ce, its own player) it can
    // reach (slot 113), counted among the ones sent: 1 when it is.
    int sendToBuilding(int id, RGE_Static_Object *building); // 0x535570
    // A unit (its number; not -1) told to board a carrier (the order
    // 0x2cd, priority 100), kept in +0x2158; 1.
    int loadInto(int unit, int carrier);        // 0x535660
    // 0x535710: a carrier (its number; not -1) sent to a place (x, y) to
    // unload (0x2ca, range 1), with the priority of its distance to the
    // place, counted among the ones sent (+0x2158); 1, 0 without it.
    int sendToUnload(int carrier, float x, float y);
    // 0x52d370: a building its villagers cannot reach deleted by the main
    // AI's second player (deleteObject): 1 when it was.
    int deleteUnreachable(int id);
    // A villager (-1: the one findRepairer finds about the place) sent to
    // build an item of the build list (NULL: the build AI's next) at a
    // place (NULL: the construction AI's for the plan +0x21f4, the turn's
    // start), the place deleted after: when it can reach it, the item made
    // pending and not built, the villager taken off the explorers and
    // counted as sent, a wonder (276) noted (+0x21ec), and the
    // player's second given the build command (slot 88): 1. Else the
    // information AI told the place is not one to stand on (2): 0.
    int buildWith(int villager, class BuildItem *item, class BaseItem *placement, unsigned int start);  // 0x534640
    // Step 15 first: each of its villagers not sent this turn that stands
    // still holding something, idle (slot 84 clear, slot 85 at 2 at most)
    // is sent to drop it at the nearest drop site (the player's slot 11)
    // and counted as sent, or stopped without one; one attacking (700) a
    // target gone or dying is stopped. Then the villagers, soldiers and
    // boats gone, below one hit point or without a unit AI are removed
    // (removeObject; the count read again, the one after each skipped).
    // Then each transport group (104) in state 10: the group it carries
    // (+0x178) gone makes it wait again (state 1, no target, no places);
    // else a carried group waiting to board (14) is under way (13) once the
    // transport's leader, at its action's state 2, carries something.
    void checkUnits();                          // 0x52d440
    // Step 15 then: each of its boats of the third class (+0x184) whose
    // resource held (+0x50) its player has less of than the strategic
    // number 216 is given the first resource from 2 down to 0 it has that
    // much of (the player's second, 0x73f310).
    void switchBoatResources();                 // 0x52c290
    // Step 15 last: each of its buildings (the information AI's +0xab0)
    // standing with objects inside (slot 66 clear) lets them out (one by
    // one, those of its own player not of the class 59 and, while boars
    // intrude, with half their hit points) when no intruding unit (a town
    // centre's test; another's is the information AI's 0x505ec0 instead)
    // nor civilian it sees is within its range (slot 75, its line of sight
    // below 1).
    void releaseGarrisons();                    // 0x52bec0
    // Step 16: the first of its monks (class 18, not the master 775) free
    // and in no group made a monks' group (108, wanting 1, waiting in
    // state 1) to fetch the relic the information AI finds for it
    // (0x50a110); then the first of its monks with a relic (class 43)
    // free and in no group made one too, under way in state 19. Each
    // makes one group at most (none when it cannot).
    void startRelicGroup();                     // 0x521930
    void startRelicCarrierGroup();              // 0x521a40
    // Step 17 (the strategic number 232 at 1), once a minute (+0x2554, the
    // world's time) while no building intrudes (+0x2538) and the town has a
    // place: each free soldier in no group at least 7 (1 with the strategic
    // number 239) from the town and of its zone is sent back to it within
    // that range; with the number 239, each boat of +0x15c at least 4 from
    // it too, within 4.
    void recallToTown();                        // 0x52de90
    // A unit ordered by its player to a place (0x2c6), within a range, of
    // a priority; with the strategic number 247 at 1, one not a villager
    // is given 0x2dd instead unless the place is within 3 of the middle of
    // the map in the game mode 6. 1.
    int sendToPlace(int id, float x, float y, float range, int priority);  // 0x52fde0
    // 0x52bb40 (a computer player's notification): an object of the player
    // standing on terrain 2 (a beach) unloads where it stands, and the
    // soldiers (+0x120) and villagers (+0xf8) about it make way; once
    // every 3 seconds at most (+0x255c, the world's time of the last).
    void clearLanding(int id);
    // 0x52baa0 (the notification 0x68): once every 3 seconds at most
    // (+0x2560), the idle units about an object sent 3 farther from it:
    // the warships (+0x15c, within 8) for a dock (master 45), else the
    // soldiers (+0x120, within 4).
    void clearBuildingPlace(int id);
    // 0x52bc70 (an attack near the town): with the strategic number 196 at
    // 1, at most once every number 197 of seconds (+0x2380), the allied
    // computer players that are allied back told (their slot 14, kind 2:
    // the attacker's player and the place). The world keeps the one that
    // answers first (World +0x226: the only computer player, else one at
    // random); each tells those after it and that one, and that one tells
    // all.
    void askAlliesForHelp(int player, int x, int y);
    // 0x530c70: the soldiers (+0x120) not sent already (+0x2158), with a
    // unit AI, kept in +0x2144 (emptied first when asked, 1): the idle
    // ones, and with `finishedAttacks` those attacking a target gone or a
    // wall; the others by the priority of their order: below `priority`
    // (compare < 0), equal (0), above (> 0). How many.
    int collectSoldiersByPriority(int priority, int compare, int clear, int finishedAttacks);
    // 0x5314e0: the same, +0x2144 emptied first, for the warships
    // (+0x15c) and then the soldiers of the classes 18, 13 and 54.
    int collectWarshipsAndSiege(int priority, int compare, int finishedAttacks);
    // 0x531a50: the nearest group of a kind (-1 any) with all its members,
    // at its place and idle (bit 0 of +0x1f0), its place within `range`
    // of a place (the first one found within range, then any nearer);
    // NULL for none.
    TacticalAIGroup *findReadyGroupNear(int kind, int range, struct TribeInformationPoint *place);
    // 0x535e30: the object, or the nearest town centre, castle or tower of
    // its owner within 15 of it, when that one has more than a fifth of
    // its hit points and the attacker is within its range (less 0.5): the
    // villagers within 8 of it (20 at most, as many as it has room for)
    // garrisoned into it (TRIBE_Command's 0x8132b0, kind 5).
    void garrisonVillagers(RGE_Static_Object *object, RGE_Static_Object *attacker);
    // 0x52c640 (notify, a villager attacked): its side (the villager, the
    // free soldiers about it and the villagers within 5) weighed against
    // the attacker's (it and its player's objects about the villager:
    // GroupAttackPlanner's 0x7d6cb0); against a stronger few, or seven kinds of
    // attacker, its side attacks; else the resources there are avoided,
    // its villagers flee (to the town centre or ordered 0x2c3) and the
    // others attack.
    void defendVillager(int villagerId, int attackerId);
    // 0x52fc70: the units of a list (their numbers) alive, idle (no action)
    // and within `range` of an object (the squared distance between their
    // edges) sent `distance` farther from it (sendToPlace, priority 50);
    // none without the object.
    void moveAwayFrom(RGE_Static_Object *from, ManagedArray<int> *units, float range, float distance);
    // 0x52d3d0 (a computer player's notification): a unit no more given
    // work (removeWorker) and stopped (stopUnit, 100); -1 logs an error.
    void detask(int id);
    // Empty (the linker's one copy of empty functions, 0x44a090): what step
    // 1 calls before 0x535b20.
    void FUN_0044a090();
    // What step 1 does once the villagers' shares are set (0x535b20); a count 0x530c60 takes of 0x5314a0 for 0x65 (the
    // villagers otherwise busy?).
    void updateGathererShares();
    int countLandExploreMembers();
    int countGroupMembers(int kind);            // 0x5314a0, -1 any kind
    // What step 2 calls: a villager to explore about a place (0x52ed90)
    // or anywhere (0x52eae0), -1 for none; a gatherer taken off its work to
    // explore (removeGatherer); an explorer let go (stopUnit, 100); a
    // villager made a gatherer (addGatherer, NULL when it is not); a
    // villager told to explore (0x52e390, 1) or to gather (0x52e4f0, the
    // turn's start; 0 when it cannot).
    // 0x52ed90: a villager (+0xf8) free to be given work, not one sent to
    // explore: first one that is neither a gatherer nor an explorer; then,
    // by the kind (as findIdleVillager), the nearest to a place (nearest
    // 1) or the farthest (0; any other: the first) by its edges; -1 for
    // none.
    int findVillagerNear(int kind, struct TribeInformationPoint *place, int nearest);
    // 0x52eae0: a villager (+0xf8) free to be given work, not one sent to
    // explore: first one that is neither a gatherer nor an explorer, then
    // by the kind (0 and 3: any; 1: not a gatherer; 2: neither); -1 for
    // none.
    int findIdleVillager(int kind);
    // 0x52f130: whether an object has an entry of the gatherers' table.
    int isGatherer(int id);
    // 0x52f1a0: whether a unit is free: its action state 0 to 3, 13 or 14,
    // no action (a trader with no target in state 2 counts), and no group
    // holding it.
    bool isFreeVillager(int id);
    // An object's entry of the gatherers' table cleared (its first five
    // words; -1 for none logs an error and gives 0), the entries after it
    // moved up one until an empty one, +0x1df4 counted down: 1, or 0 when
    // it had none.
    int removeGatherer(int id);                 // 0x531d00
    // 0x533a60: a unit told by its player to stop (0x2c2) with a
    // priority; 1.
    int stopUnit(int id, int priority);
    // 0x52b180: whether a unit is fast enough to keep up with a group (not
    // a hero, a speed of 0.81 or more; the group code's groupUnits asks).
    bool isFastUnit(RGE_Static_Object *object);
    // 0x52b1c0: an object's entry of the gatherers' table, made in the
    // first empty one (its time set when it acts now, +0x1df4 counted up)
    // when it has none; -1 logs an error and gives NULL, as a full table
    // does.
    TacticalAIEntry *addGatherer(int id);
    // 0x52e390: a villager told to explore (sendExplorer) unless it is busy
    // (1 for an attack, gathering, building, repairing or exploring under
    // way; 0 for one sent already, carrying, taking resources with the
    // priority 100, guarding or with a stop waiting).
    int tellToExplore(int id, int unk);
    // 0x534b80: a villager counted among the ones sent to explore
    // (+0x2158) and sent (sendToExplore) to the tile findExploreTile finds
    // for it, or to (-1, -1) without one; what sendToExplore gives.
    int sendExplorer(int id, int unk);
    // 0x535890: the tile for a villager to explore: of the eight tiles
    // about the town centre (109) at 10, 15 and 20 tiles (from the
    // north-west round), the nearest to it on the map, not explored and of
    // its own zone (the information AI told of it); else the information
    // AI's 0x50fa40; 0 for none (or no villager), else 1.
    int findExploreTile(int id, struct TribeInformationPoint *tile);
    // 0x52fb80: a villager counted among the ones sent (+0x2158), made an
    // explorer (+0x10c; no more a gatherer) when asked (1), and ordered by
    // its player to explore (0x2c1) a place; 1.
    int sendToExplore(int id, float x, float y, int makeExplorer);
    // 0x52e4f0: a villager of the gatherers' table given its work (the
    // turn's start, passed on): 0 for one with no entry, gone or without a
    // unit AI; else 1. One attacking, building or repairing (600, 0x25a,
    // 0x26a) is left to it; one carrying something goes back to its
    // resource when idle (resendGatherer); one taking resources with the
    // priority 100 or told to guard is left to it. Else it is sent to hunt
    // (sendHunter) the nearest food of the kind the strategic number 244
    // names, when fewer hunt than the number 245, it does not hunt a deer
    // (65) or a boar already, that food lies nearer than the number 235 and
    // has 25 hit points or more; else, idle, back to its resource when that
    // has no more gatherers than it wants, or to the same again while its
    // quota (+0x8) is not met (or it hunts); else to the resource whose
    // gatherers fall shortest of the ones it wants (the shares, the most
    // first; one it already gathers from is left to it), else to any
    // (sendGatherer with the resources tried).
    int taskGatherer(int id, unsigned int start);
    // 0x531fa0: a gatherer sent back to its resource (tried, sendGatherer);
    // its resource, quota and count cleared (-1) when it could not be:
    // whether it was.
    bool resendGatherer(TacticalAIEntry *entry, int *tried, unsigned int start);
    // 0x531f90: the quota of a resource for a gatherer: the strategic
    // number 148 whatever the resource.
    int getGatherQuota(int resource);
    // 0x534d30: a villager sent to gather a resource (-1 any: the resources
    // in the order of +0x2180's, the ones tried left out), or the one it
    // has while its quota is not met: the information AI's resource object
    // for it that it can reach (one it cannot is passed over for some turns:
    // 2 food, 15 or 5 others; of a resource given, five tried at most). It
    // becomes a gatherer of the resource (not an explorer, one more of the
    // resource's gatherers, among the ones sent this turn, a hunter of a
    // deer or a boar), its quota set (10 now; with the strategic number 203
    // at 1, 50 a farm, the food held on a berry bush or other food, 75
    // wood, 50 stone and gold; else the number 148 kept between itself and
    // the number 149; 20 with +0x2384 set), its player ordered to it, the
    // target counted; a boar's hunt gets the number 204 less one more
    // hunters (sendHelpers), a farm is noted in the information AI's
    // +0xf0. 1 when it is sent, else 0 (the turn's start is not used).
    int sendGatherer(int id, int resource, int now, unsigned int start, int *tried);
    // 0x5351f0: a villager ordered to hunt an animal, counted among the
    // ones sent this turn (+0x2158) and the hunters (+0x216c); 1.
    int sendHunter(int id, RGE_Static_Object *prey);
    // 0x534a80: up to a number of the gatherers that may help (canHelp)
    // ordered to hunt an animal too, counted as sent and as hunters.
    void sendHelpers(int id, int count, int targetId);
    // 0x52b9b0: whether the gatherer of an entry may help with a target:
    // one with no resource or food (0, -1), that has a unit AI, does not
    // hunt a boar that is dying (state 2) already, was not sent this turn
    // and lies within the strategic number 235 of the target.
    int canHelp(int index, RGE_Static_Object *target);
    // The groups of a kind (+0x48; -1 every group) taken out of the ring
    // and deleted, each counted off (+0x20fc). 1 (the destructor's).
    int removeGroups(int kind);                 // 0x531ba0
    // Every target of the ring (+0x23ec) taken out and deleted (the
    // destructor's).
    void clearTargets();                        // 0x531b40

    int unk_0xf0;                               // +0xf0
    TribeMainDecisionAIModule *m_mainAI;        // +0xf4
    ManagedArray<int> m_villagers;                 // +0xf8
    ManagedArray<int> m_explorers;                // +0x10c
    ManagedArray<int> m_soldiers;                // +0x120
    ManagedArray<int> unk_0x134;                // +0x134
    ManagedArray<int> m_boats;                // +0x148
    ManagedArray<int> m_warships;                // +0x15c
    ManagedArray<int> m_fishingBoats;                // +0x170
    ManagedArray<int> m_tradeBoats;                // +0x184
    ManagedArray<int> m_transports;                // +0x198
    ManagedArray<int> unk_0x1ac;                // +0x1ac
    ManagedArray<int> m_tradeCarts;                // +0x1c0
    // Its strategic numbers (the scripts' sn-*; -1 by default, the 259th
    // 100, the 256th from the scenario's rules).
    int m_strategicNumbers[300];                // +0x1d4
    TacticalAIEntry m_gathererEntries[250];             // +0x684
    int m_gathererCount;                             // +0x1df4
    int m_wantedGathererCount;                             // +0x1df8
    TacticalAIGroup m_groups;                   // +0x1dfc, the ring's own group
    int m_nextGroupId;                             // +0x20f8
    int m_groupCount;                             // +0x20fc
    int unk_0x2100;                             // +0x2100
    int unk_0x2104;                             // +0x2104
    int unk_0x2108;                             // +0x2108
    int unk_0x210c;                             // +0x210c
    int m_lastAttackGrowthTime;                             // +0x2110
    int unk_0x2114;                             // +0x2114
    int unk_0x2118;                             // +0x2118
    ManagedArray<int> m_targetPlayers;               // +0x211c
    ManagedArray<int> m_sparedPlayers;               // +0x2130
    ManagedArray<int> m_freeUnits;               // +0x2144
    ManagedArray<int> m_sentUnits;               // +0x2158
    ManagedArray<int> m_sentHunters;               // +0x216c
    TacticalAIList m_gatherPlan;                  // +0x2180
    int m_attackRequested;                             // +0x21c4
    int m_step;                             // +0x21c8
    int unk_0x21cc[4];                          // +0x21cc
    int unk_0x21dc[4];                          // +0x21dc
    int m_hasStartedWonder;                             // +0x21ec
    int m_hasWonder;                             // +0x21f0
    int m_placementSearch[0x5a];                       // +0x21f4
    int m_nextVillagerToTask;                             // +0x235c, -1
    int m_nextGroupToStart;                             // +0x2360, -1
    int m_nextGroupToUpdate;                             // +0x2364, -1
    int unk_0x2368;                             // +0x2368
    int unk_0x236c;                             // +0x236c
    int m_lastBuildTime;                             // +0x2370
    int unk_0x2374;                             // +0x2374
    int unk_0x2378;                             // +0x2378
    int unk_0x237c;                             // +0x237c
    int m_lastHelpRequestTime;                             // +0x2380
    int unk_0x2384;                             // +0x2384
    int unk_0x2388;                             // +0x2388
    int unk_0x238c[10];                         // +0x238c (the save writes 44 bytes from here, through +0x23b4)
    int unk_0x23b4;                             // +0x23b4
    int m_attacksBy[9];                         // +0x23b8, the attacks on it by each player (notify)
    int m_lastStepTime;                             // +0x23dc, -1
    int m_meanStepTime;                             // +0x23e0, -1
    int m_stepTimeCount;                             // +0x23e4
    int m_stepTimeSum;                             // +0x23e8
    TacticalAITarget m_targets;                 // +0x23ec, the ring's own target
    ManagedArray<int> m_attackedObjects;               // +0x2510
    ManagedArray<int> m_attackedThisTurn;               // +0x2524
    int m_townUnderAttack;                      // +0x2538, an object of +0x2510 near the town centre (maintain; town-under-attack)
    Vector3 m_town;                             // +0x253c, the place of the town (addObject)
    int m_townDefencePart;                             // +0x2548
    int m_townDefenceIndex;                             // +0x254c
    int m_townDefenceSentCount;                             // +0x2550
    int m_lastRecallTime;                             // +0x2554
    int m_lastMaintainTime;                             // +0x2558
    int m_lastClearLandingTime;                             // +0x255c
    int m_lastClearBuildingPlaceTime;                             // +0x2560
    int m_placementPlayer;                             // +0x2564, 1
    int m_placementObject;                             // +0x2568, -1
    int m_placementDistance;                             // +0x256c
};

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(sizeof(TacticalAITarget) == 0x124, "");
static_assert(offsetof(TacticalAIGroup, m_next) == 0x38, "");
static_assert(offsetof(TacticalAIGroup, m_targets) == 0x18c, "");
static_assert(offsetof(TacticalAIGroup, m_memberBusyTimes) == 0x1f4, "");
static_assert(sizeof(TacticalAIGroup) == 0x2fc, "");
static_assert(sizeof(TacticalAIList) == 0x44, "");
static_assert(offsetof(TribeTacticalAIModule, m_mainAI) == 0xf4, "");
static_assert(offsetof(TribeTacticalAIModule, m_strategicNumbers) == 0x1d4, "");
static_assert(offsetof(TribeTacticalAIModule, m_gathererEntries) == 0x684, "");
static_assert(offsetof(TribeTacticalAIModule, m_groups) == 0x1dfc, "");
static_assert(offsetof(TribeTacticalAIModule, m_gatherPlan) == 0x2180, "");
static_assert(offsetof(TribeTacticalAIModule, unk_0x23b4) == 0x23b4, "");
static_assert(offsetof(TribeTacticalAIModule, m_targets) == 0x23ec, "");
static_assert(offsetof(TribeTacticalAIModule, m_townUnderAttack) == 0x2538, "");
static_assert(sizeof(TribeTacticalAIModule) == 0x2570, "");
#endif
