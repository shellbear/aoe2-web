// unitaimodule.h: UnitAIModule, the AI of a unit: what an object does on its
// own and with the orders it is given. Every object that acts has one (the
// object's +0x78).
//
// Original path: game/ai/aiuaimod.cpp by the constructor's source anchor
// (its random draws pass that path); this file's name is provisional. The
// class name is from RTTI (the virtual table 0x9b5dd8, 0x1a8 bytes; the
// game's units derive their own: taiuaimd.h). The member names follow the
// Definitive Edition's where its layout matches; every other name is ours.
// Partly reconstructed: the constructor and the destructor, the unit's turn
// (update), the slots 3 to 9, 11 to 15, 17, 21 to 47, 50, 51, 54 to 58,
// helpers (bestUnitToAttack, askForHelp, moveAwayFromTarget) and the order
// history and the log (slot 18), the save (slot 1); not yet:
// the load (slot 2);
// the slots are declared, each
// with as many arguments as its return pops; the ones the commands, the turn
// and those slots call are typed.

#pragma once

#include "game/ai/managedarray.h"
#include "engine/result.h"

struct Vector3;
class RGE_Static_Object;
class UnitPath;

// 0xadaa6c to 0xadaa78 (unitaimodule.cpp): cleared at the start of each
// unit's turn; the game's unit AIs read 0xadaa78.
extern int DAT_00adaa6c;
extern int g_searchedThisUpdate;
extern int g_searchFoundCount;
extern int g_playersSeenCount;

// An order waiting in the queue (0x24 bytes): slot 4's arguments (the
// Definitive Edition's OrderEvent, without its last fields).
struct UnitAIOrderEvent {
    int m_player;                                                       // +0x0, the player that gave it
    int m_kind;                                                         // +0x4
    int m_priority;                                                     // +0x8
    int m_target;                                                       // +0xc, -1 for none
    int m_targetPlayer;                                                 // +0x10
    float m_x;                                                          // +0x14
    float m_y;                                                          // +0x18
    float m_z;                                                          // +0x1c
    float m_range;                                                      // +0x20
};

// A notification waiting in the queue (0x18 bytes): the arguments of the
// notification in order (the Definitive Edition's NotifyEvent).
struct UnitAINotifyEvent {
    int m_from;                                                         // +0x0, the object it is from
    int m_to;                                                        // +0x4
    int m_type;                                                         // +0x8, 0x1fa: an action is over
    int m_param1;                                                       // +0xc, for 0x1fa the action
    int m_param2;                                                       // +0x10, for damage the hit points left
    int m_param3;                                                       // +0x14
};

// A place the unit went to explore (0x10 bytes; the last two words not
// identified): 0x4d8f40 writes the places in turn into a ring of 8.
struct UnitAIRecentPlace {
    float m_x;
    float m_y;
    int unk_0x8;
    int unk_0xc;
};

// A target the unit gave up, and until when (8 bytes).
struct UnitAIRetargetEntry {
    int m_targetId;
    unsigned int m_timeout;
};

// An order remembered (0x34 bytes): the list's head links to itself when it
// is empty; the newest entry follows the head, the oldest precedes it, 8 at
// most (UnitAIModule::addOrderHistory).
struct UnitAIOrderHistoryEntry {
    // Inline, defined in unitaimodule.cpp under its out-of-line copy's
    // address (0x4d8660, which the `new`s call; lever ca).
    inline UnitAIOrderHistoryEntry();
    // 0x4dfb60: back to the constructor's values, linked to itself.
    void reset();

    int m_order;                                                        // +0x0
    int m_action;                                                       // +0x4
    unsigned int m_time;                                                // +0x8
    float m_x;                                                          // +0xc
    float m_y;                                                          // +0x10
    float m_z;                                                          // +0x14
    int m_targetId;                                                     // +0x18
    int m_targetCategory;                                               // +0x1c
    float m_targetX;                                                    // +0x20
    float m_targetY;                                                    // +0x24
    float m_targetZ;                                                    // +0x28
    UnitAIOrderHistoryEntry *m_next;                                    // +0x2c
    UnitAIOrderHistoryEntry *m_previous;                                // +0x30
};

class UnitAIModule {
public:
    // 0x4d8350: the queues made for that many orders and notifications; the
    // timeouts drawn at random.
    UnitAIModule(RGE_Static_Object *object, int room);

    // 0x4d86c0 (0x4d8800 deleting): the queues, the classes, the patrol
    // path and the order history let go.
    virtual ~UnitAIModule();                                             // slot 0
    // Slot 1 (0x4e0380): what a saved game keeps of it (the TRIBE combat
    // object's save calls it).
    virtual Result save(class Stream *stream);                          // slot 1, 0x4e0380
    // Slot 2 (0x4dc150): read back from a saved game what slot 1 wrote
    // (the TRIBE combat object's load
    // calls it).
    virtual Result load(class Stream *stream);                          // slot 2, 0x4dc150
    // Slot 3 (0x4dddc0): the player of its object.
    virtual class WorldPlayerBase *getPlayer();
    // Slot 4: an order: the giving player, the order's kind, the target and
    // its player, a place, a range, two flags and a priority; whether it
    // was queued.
    virtual int order(int player, int kind, int target, int targetPlayer, float x, float y, float z,
                      float range, int isImmediate, int atFront, int priority);   // slot 4, 0x4ddc60
    // Slot 5: a notification queued (from, to, its kind and three values)
    // for a unit alive (state 2): 699 only from one of its attackers, 0x1fb
    // only for its current action; an action over (0x1fa) of a move
    // (0x262) while it does neither a move nor 0x268 is taken (1) but not
    // queued. Whether it was taken.
    virtual int queueNotify(int from, int to, int type, int param1, int param2, int param3);   // slot 5, 0x4ddb00
    // Slot 6: a notification (from, to, its kind and three values) passed
    // to its object's player (WorldPlayerBase slot 70); 1. Slot 7 the same
    // from a queued one.
    virtual int notifyPlayer(int from, int to, int type, int param1, int param2, int param3);  // slot 6, 0x4ddbb0
    virtual void notifyPlayerOfEvent(UnitAINotifyEvent *notify);                    // slot 7, 0x4ddbe0
    // Slot 8 ("ai::search"): the objects of its classes the unit's player
    // sees found around a place (around the target it defends, by that
    // target's sight, for a defend order), once a turn; enemies among them
    // put it in alert mode, and with `notifySighting` its player is told
    // (0x210) when none were seen for 10 seconds. `log` writes it all to
    // the log (lookAround passes 1 and 0).
    virtual void search(float x, float y, char notifySighting, char log); // slot 8, 0x4e16a0
    // Slot 9: whether an object class is one it looks for (7 to 10, 15,
    // 32; the fishing ships' 5 and 31).
    virtual int vfunc_9(int objectClass);                               // slot 9, 0x4dbd00
    virtual int canResumeOrder(int unk1) { return 0; }                        // slot 10, 0x431a20 (folded)
    // Slot 11: 1 for an action that needs its target alive (600, 0x259,
    // 0x25b, 0x25c, 0x264, 0x26a), and for any while +0x170 is 1.
    virtual int needsLiveTarget(int action);                                   // slot 11, 0x4d8830
    // Slots 12 and 13: after a search at its place, of the enemies about
    // it (the unit manager's list 4) the one whose attacks hurt it most
    // (its slot 32 with slot 68's factor) or the one with the fewest hit
    // points; its number (-1 for none), the damage or the hit points into
    // the float when one is given (0 for none).
    virtual int findMostDangerousEnemy(float *damage);                                // slot 12, 0x4dd800
    virtual int findWeakestEnemy(float *hitPoints);                             // slot 13, 0x4e3160
    // Slot 14: the closest of the unit's attackers (a defender asks the one
    // it defends), its distance into the float when there is one; -1 for
    // none.
    virtual int findClosestAttacker(float *distance);                              // slot 14, 0x4da770
    // Slots 15 and 16: an object to gather found, of a class (four more
    // tests, -1 for none, and where its distance goes, NULL for nowhere:
    // the villagers compare the buildings' below 9999) or of a kind of
    // resource (slot 48's) near a value; its number, -1 for none.
    // (0x4da840: of the objects the unit manager's five lists hold after
    // slot 8's search around the unit, the nearest by the lists' distance
    // that passes: the lists by `relation` (0: 1 or 2, 1: 3, 2: 4, 3: 1,
    // any for another), its class, master (`type`), state (0 leaves out
    // masters 50 and 0x4a3 with +0x54 above 0) and +0x54 below a value
    // (each -1 for any); class 0x3a only of its own player or not alive,
    // not with slot 80 set and slot 150 at 0x6b, and one its object may
    // act on (slot 113); a predator (class 10) leaves out masters 0x2ef,
    // 0x2f0 and 0x1b8. 0xadaa78 counts the players 1 to 8 met in the
    // lists.)
    virtual int findNearestObject(int objectClass, int relation, int state, int type, int maxUnk0x54, int *distance);  // slot 15, 0x4da840
    // (0x4dab80: by the player's resource lists (0x8815e0, the nearest of
    // a group not seen yet, 100 at most): around the target given (its
    // number) when it is in the unit's zone, then around the unit; within
    // the target's sight and 10 or the unit's and 5; for a unit alive,
    // below `maxValue` of +0x54 (-1 for any) in the first pass round each,
    // and one its object may act on (slot 113, the obstruction manager's
    // search reset after each that fails); its distance into the int.)
    virtual int findResource(int kind, int target, int maxValue, int *distance);  // slot 16, 0x4dab80
    // Slot 17 (the Definitive Edition's name): the closest tile not
    // explored, into x and y, within its line of sight and 3 (7 of its
    // target for order 0x2da; none for order 0x2c1 with a target place):
    // in its zone, one its object accepts (slot 78), with `notRecent` not
    // one of its places explored; nearest it and its target place, by
    // squares, a random 0 to 2 (one draw) in favour of the first found.
    // Whether its object reaches it (slot 114 within its sight less 1).
    virtual int closestUndiscoveredTile(int *x, int *y, int notRecent);  // slot 17, 0x4dae70
    // Slot 18 (0x4dd4f0, __cdecl: a format and its arguments): a line of
    // the unit AI's log, handed to its object's slot 92.
    virtual void logDebug(const char *format, ...);
    // Slot 19: whether it may attack an object (1 here; bestUnitToAttack
    // asks it of each candidate).
    virtual int canAttack(RGE_Static_Object *object) { return 1; }       // slot 19, 0x4da6c0 (folded)
    virtual int canAttackNeutralClass(int unk1) { return 1; }                        // slot 20, 0x4da6c0 (folded)
    // Slot 21: the unit stopped (its object's slot 111), its action
    // forgotten (the last kept) and with it, for 0 or when the order is
    // that action's or a patrol, its order (its place kept, but for a
    // monk's); 1.
    virtual int stopActing(int keepOrder);                                // slot 21, 0x4e2130
    // Slot 22: an attack on an object (its number) with a flag; 1 when
    // the unit took it.
    virtual int attack(int target, int unk);                          // slot 22, 0x4d9250
    virtual int vfunc_23(int target);                                   // slot 23, 0x4d92f0
    virtual int hunt(int target, int unk);                          // slot 24, 0x4dbc10
    // Slot 25: gather from an object (its number) with a flag; 1 when the
    // unit took it.
    virtual int gather(int target, int unk);                          // slot 25, 0x4dba40
    virtual int convert(int target, int unk);                          // slot 26, 0x4db280
    virtual int heal(int target, int unk);                          // slot 27, 0x4dbb60
    virtual int repair(int target, int unk);                          // slot 28, 0x4dfa30
    virtual int build(int target, int unk);                          // slot 29, 0x4da200
    virtual int trade(int target, int unk);                          // slot 30, 0x4e21b0
    // Slot 31: explore towards a tile (x, y) with a flag; 0 when it
    // cannot.
    virtual int explore(int x, int y, int unk);                        // slot 31, 0x4db830
    virtual int enter(int target, int unk);                          // slot 32, 0x4db4e0
    virtual int unload(int unk, float x, float y);                    // slot 33, 0x4e24f0
    virtual int unloadOverWall(int unk, float x, float y);                    // slot 34, 0x4e25b0
    virtual int transport(float x, float y, float z, int unk);           // slot 35, 0x4e2260
    // Slot 36: a move to a place within a range, with two flags: when the
    // first is set or it has no action, its object's slot 96, and it then
    // moves (action 0x262) to the place with no target; 0 when it cannot.
    virtual int moveToPlace(float x, float y, float z, float range, int restart, int walk);  // slot 36, 0x4dda50
    // Slot 37: a move to an object (its number) within a range, with a
    // flag.
    virtual int moveToObjectInRange(int target, float range, int unk);             // slot 37, 0x4dd9a0
    // Slot 38: a move to an object (its number) with a flag: when the flag
    // is set or it has no action, its object's slot 98, and it then moves
    // (action 0x262) after it; 0 when it cannot.
    virtual int moveToObject(int target, int unk);                          // slot 38, 0x4dd900
    // Slot 39: a move to a place (kept on the map) with a flag; 1 when it
    // moves.
    virtual int evasiveMoveTo(float x, float y, float z, int unk);           // slot 39, 0x4db550
    // Slot 40: a move to a place (x, y, z, kept on the map) with two flags
    // (the soldiers' dodge passes 1, 1): when the second is set or it has
    // no action, to the place's tile or, when its object cannot reach it
    // (slot 114), to the first of the tiles 2 away around it it reaches
    // (with the first flag clear, none nearer the unit than the place);
    // then it moves (action 0x262) there, the place kept as its target; 1
    // when it moves.
    virtual int vfunc_40(float x, float y, float z, int anyTile, int unk);  // slot 40, 0x4dbda0
    // Slot 41 (the Definitive Edition's name): away from the attackers
    // (their offsets summed; with none, from the one given) by twice its
    // speed, a defensive unit kept within 5 tiles of its place (slot 39);
    // `evenIfBusy` lets a unit with an action run; 1 when it moves. A
    // computer's unit attacked by class 0x16 with no attacker given has
    // the idle units of its player's list run as well.
    virtual int runAwayFromAttackers(int evenIfBusy, int attacker);     // slot 41, 0x4dfe30
    virtual int follow(int target, float range, int unk);             // slot 42, 0x4db980
    virtual int defendObject(int target, float range, int unk);             // slot 43, 0x4db360
    virtual int defendPlace(float x, float y, float range, int unk);       // slot 44, 0x4db3f0
    virtual int vfunc_45(int target, int x, int y, int unk);            // slot 45, 0x4e19e0
    virtual int vfunc_46(int x, int y, int unk);                        // slot 46, 0x4db8b0
    // Slot 47: whether an object class is one of its classes (+0x168).
    virtual int isTargetClass(int objectClass);                              // slot 47, 0x4dbcc0
    // Slot 48: the kind of resource of an object class, -1 for none.
    virtual int getResourceKind(int objectClass) { return -1; }                // slot 48, 0x4b0440 (folded)
    // Slot 49: asked of a unit's AI with another unit's number and 1 (not
    // 0 when it acts on that unit: an attacker's damage counts more).
    virtual int canConvert(int object, int unk);                          // slot 49, 0x4773c0
    // Slot 50: the unit's state (its stance: aggressive, defensive...),
    // its place kept (+0x174); to 3 (no attack) during an attack (order
    // 700 or action 600) it stops (slot 21) and forgets its target.
    virtual void setState(unsigned char state);                           // slot 50, 0x4e1c10
    // Slot 51: a state's name ("Aggressive", "Defend", "StandGround",
    // "NoAttack", else "Unknown").
    virtual const char *getStateName(int state);                            // slot 51, 0x4e20e0
    // Slot 52: whether it may move (after a target, its number; -1 for
    // none): bestUnitToAttack keeps the targets out of its range without.
    virtual int canPursue(int target);                                   // slot 52, 0x4da6d0
    // Slot 53: an object it keeps an eye on in alert mode (the soldiers'
    // closest enemy); -1 here.
    virtual int findAlertModeObject() { return -1; }                               // slot 53, 0x4b0370 (folded)
    // Slots 54 to 56 (the Definitive Edition's names): an order of the
    // queue and its index (1 ends the queue's turn); a notification and the
    // time (3 or 13 end the turn, 4 when the unit died); the unit idle, its
    // flag 1 from the turn (5 when nothing was found to do).
    // (0x4df310: each kind of order handed to its slot; once one is under
    // way it becomes the unit's order with its priority, and it leaves the
    // queue either way.)
    virtual int processOrder(UnitAIOrderEvent *order, int index);       // slot 54, 0x4df310
    virtual int processNotify(UnitAINotifyEvent *notify, unsigned int time);  // slot 55, 0x4de730
    // (0x4dddd0: 6 when slot 58 gives 8 for a call from the turn, or when
    // it attacks the best unit to attack from its place; state 3 has it
    // look around with slot 8 instead.)
    virtual int processIdle(int mayResumeOrder);                                  // slot 56, 0x4dddd0
    // Slot 57 (0x4dde90), after the orders of each turn: a defender or a
    // follower kept near its target (it gives up, 9, when the target is
    // gone, unseen or no longer an ally's), a unit of stance 1 or 2 sent
    // back when it strays from its patrol path or its place, a unit of a
    // group that holds it stopped, and now and then (the retarget timer)
    // a better target looked for; 10 when it was given something to do.
    virtual int maintainOrder();                                             // slot 57, 0x4dde90
    // Slot 58: the last order taken up again when slot 10 says so: a new
    // object of the last target's class for 0x2c5 (slot 25) or 0x2c9
    // (slot 24); 8 when it took it, 7 when not.
    virtual int resumeLastOrder();                                             // slot 58, 0x4df750

    // 0x4d89c0: a target given up until a time (the room doubled, 10 at
    // least, when it is full; the new entries after the old room's end are
    // not set up); 0 when there is no memory for it.
    int addRetargetEntry(int target, unsigned int timeout);
    // 0x4d8ad0: an order remembered put in as the oldest (at the end of
    // the list; a saved game's, in their order); true.
    bool appendOrderHistory(UnitAIOrderHistoryEntry *entry);
    // 0x4d8c50: a notification of a saved game queued (addNotify of its
    // fields).
    int addNotify(const UnitAINotifyEvent &event);
    // 0x4d8f10: an order of a saved game queued (addOrder of its fields).
    int addOrder(const UnitAIOrderEvent &event, int atFront);
    // 0x4d8b30: a notification put at the end of the queue (its room
    // doubled when it is full, the entries copied); 0 when there is no
    // memory for it.
    int addNotify(int from, int to, int type, int param1, int param2, int param3);
    // 0x4d8c70: an order queued (its room doubled when it is full, the
    // entries copied), at the end or, with `atFront` and a queue not
    // empty, at the front; 0 when there is no memory for it.
    int addOrder(int from, int kind, int target, int targetPlayer, float x, float y, float z, float range,
                 int atFront, int priority);
    // 0x4d8f40: a place explored kept (8 at most, the oldest replaced); 1.
    int addRecentPlace(int x, int y);
    // 0x4dbd40: whether a place explored is one of those kept (as many as
    // the next index to write counts).
    int isRecentPlace(int x, int y);
    // 0x4d8fd0 (the Definitive Edition's log: "Asking for help"): its own
    // and its allies' units within 3 tiles (the unit manager's lists 1 and
    // 2), with no action, order or target, that may attack the attacker
    // and reach it, sent after it (slot 22); not buildings, walls, boats
    // and a few more classes, nor class 4 against another player than
    // Gaia. The unit searches around itself first.
    void askForHelp(int attacker);
    // 0x4d93c0: the unit steps back (slot 40) from a target in range of
    // its attack (tooClose 0: closer than 0.9 of the range; 1: always) and
    // from its other attackers, by what the range leaves of the distance
    // (1.5 at least), its attack move (700) on the target queued; not a
    // unit that cannot move, an ally's target or in state 2. 1 when it
    // moves (the queued order taken back when not).
    int moveAwayFromTarget(int target, float range, int tooClose);
    // 0x4ddd80: an order waiting (its index), NULL for none.
    UnitAIOrderEvent *getQueuedOrder(int index);
    // 0x4dddb0: the orders waiting.
    int getOrderQueueSize();
    // 0x4d6180 (the linker's one body with AIFact's destructor): the
    // orders waiting dropped (their count 0); TRIBE combat
    // objects' slot 43 calls it.
    void clearOrderQueue();
    // 0x4d9620 (the Definitive Edition's name): the best unit to attack
    // from a place (searched first) within a range (0 for any), with a
    // list of candidates besides the ones its player sees; -1 for none.
    // `idleCheck` leaves the current target's kind of attack free;
    // `checkPathing` asks the object whether it reaches the best ones (each
    // one it does not given up for 5 or 10 seconds); without `structures`
    // the buildings are left out; with `attackWorkState` the current
    // target is kept when it ranks first.
    int bestUnitToAttack(Vector3 from, float range, char idleCheck, char checkPathing, int *candidates, int count,
                         char structures, char attackWorkState);
    // 0x4da2b0: how far bestUnitToAttack looks: twice the line of sight,
    // for a computer player of difficulty 3 or more that share of it (75
    // or 50, or in the scenario modes its player's reaction percentages
    // to 100 at most), 1 at least.
    float getAttackSearchRange();
    // 0x4db170: the kind of attack of an object by its master's number and
    // class (0 for buildings, 3 or 4 for infantry...), -1 for none.
    static int getAttackCategory(int masterId, int objectClass);
    // 0x4ddc00: the unit's group told of damage (500 or 0x20f) and from
    // whom.
    void notifyGroupOfDamage(UnitAINotifyEvent *notify);
    // 0x4dd600: what the unit sees told to its player (notification 0x20d
    // for each object of the unit manager's first list that is not of class
    // 0xf, and of its lists 4 down to 3, to 2 for a computer, that is
    // alive); the look-around timer cleared and its timeout drawn again
    // (4000 to 4999). Slot 8 at the unit's place first.
    void lookAround();
    // 0x4dd7d0: the object of a number in the unit's world, NULL without one.
    RGE_Static_Object *getObject(int id);
    // 0x4df7c0: the notifications forgotten (the time they were handed out
    // kept); one that an action is over (0x1fa) for the action it carries
    // out, with no order, stops it first.
    void clearNotifies(unsigned int time);
    // 0x4e3210: the patrol path let go and its waypoint cleared (RGE_Command
    // 0x80e610 calls it, and setAdjustedIdleTimeout, on the units of each
    // command).
    void clearPatrolPath();
    // 0x4e1670: the object's patrol path kept (its slot 131, with the
    // waypoint); whether it has one.
    int savePatrolPath();
    // 0x4dbb10: whether an order of a kind waits in the queue.
    int hasQueuedOrder(int kind);
    // 0x4dbb50: whether it keeps a patrol path.
    int hasPatrolPath();
    // 0x4e22f0: the objects about the unit (its search, slot 8, at its
    // place) added to a list of ids not holding them already (`count` of
    // them, `room` at most; none when it is full or NULL): for a player of
    // 0, those of the unit manager's first list of the class 10; else
    // those of its lists 4, 3 and 2 of the player (by its index; -1 any),
    // of the list 3 only those of a class slot 20 takes; none dead (state
    // above 2). The group's update passes -1 and its +0x3b8 list (70).
    void findNearbyObjects(int player, int *ids, int *count, int room);
    // 0x4dbaf0: whether its patrol path has the flag 2 (+0x14); the
    // move-to action passes it as the move's "linear".
    int isPatrolPathLinear();
    // 0x4dfbc0: the unit sent back along its patrol path (its object's
    // waypoints cleared, each point of the path one, and it moves to the
    // last), patrolling again (0x2dd and 0x279 with the path's flag 0x20,
    // else 0x2c7 and 0x263); 0 without a path.
    int returnToPatrolPath();
    // 0x4dfd30: the unit sent back to its place (+0x174) when it is more
    // than a tile from its edges (action 0x262); 1 when it moves.
    int returnToPlace();
    // 0x4e3110: how the unit's player sees a tile: 0xf when one of the
    // players it sees by sees it, 0x80 when one explored it, else 0 (the
    // map's tile words, g_unifiedVisMapRows; `visible` is not used).
    unsigned char getTileVisibility(class RGE_Visible_Map *visible, int x, int y);
    // 0x4df970: the order of an index taken out of the queue, those after
    // it moved down; 0 for none.
    int removeOrder(int index);
    // 0x4df8b0: every order remembered deleted.
    void clearOrderHistory();
    // 0x4e1a60: +0x13c drawn at random from 3/4 to 5/4 of the idle timeout.
    void setAdjustedIdleTimeout();
    // 0x4e1bc0: the retarget timer drawn at random from 3/4 to 5/4 of a
    // time (1000 at least).
    void setRandomizedRetargetTimer(unsigned int time);
    // 0x4e1aa0, 0x4e1b20, 0x4e1b60: what a unit told to move remembers:
    // the action it carries out (the last kept), and where it goes (the
    // target's number and class, or -1, and the place; -1 for none), the
    // last target kept; 0x4e1b60 finds the target's class itself (kept as
    // it was without the object).
    void setCurrentAction(int action);
    // 0x4e1ac0: the order it carries out, the last kept when `keepLast`
    // (leaving 0x2c7 asks for the idle timeout again and caps +0x144 at
    // 2000).
    void setOrder(int order, int keepLast);
    void setCurrentTarget(int target, int targetClass, float x, float y, float z);
    void setCurrentTargetAt(int target, float x, float y, float z);
    // 0x4e29f0: its turn of the given time (the combat object's update calls
    // it on its player's AI turn): the targets given up that are due
    // forgotten, its target and attackers checked, the notifications and
    // then the orders handed out, the unit made idle when it has been so
    // long enough, a computer's unit looking around; 0 when it is dead.
    int update(unsigned int time);
    // 0x4d8fa0: 1 in alert mode with no attackers and no action (a combat
    // object shows its special graphic then).
    int isAlertIdle();
    // 0x4db330: the order it carries out (0x2bd guarding, 0x2c8 following).
    int getOrder();
    // The action it carries out (0x46af60, the linker's one copy of
    // identical getters: Sound's getUnk0x30), its target's number
    // (0x4db340) and its target's class (0x4db350) (unitaimodule.cpp).
    int getCurrentAction();
    // 0x4db930: the target of the first queued order with a target that its
    // own object gave (the order's player its object's number), -1 for none
    // (TRIBE_Combat_Object's town bell).
    int getOwnQueuedTarget();
    int getCurrentTarget();
    // The priority of the order it carries out (0x42c680, the linker's one
    // copy of identical getters: Log's getSessionName; unitaimodule.cpp).
    int getOrderPriority();
    int getCurrentTargetType();
    // 0x4dc140, a getter of +0x5c: the class of the
    // last target it had (TRIBE_Action_Hunt asks when it has none now).
    int getLastTargetType();
    // 0x4d8880: an order on an object remembered with the unit's place and
    // the target's (an attack move on an object: 0x2bc, 600), the time and
    // the target's kind of attack; past 8 the oldest entry is used again.
    // False for no target (negative or gone).
    bool addOrderHistory(int order, int action, Vector3 from, int target, Vector3 to);
    // 0x4d8b00: an entry linked in as the newest (true).
    bool insertOrderHistory(UnitAIOrderHistoryEntry *entry);
    // 0x4df930: the oldest entry unlinked (linked to itself), NULL for none.
    UnitAIOrderHistoryEntry *takeOldestOrderHistory();
    // 0x4e1c60: the notifications forgotten after an order (clearNotifies
    // of time 0).
    void clearNotifiesAfterOrder();
    // 0x4df8f0: its target forgotten (kept as the last one).
    void clearTarget();
    // 0x4e3090: the targets given up whose time is past forgotten.
    void expireRetargetEntries();

    RGE_Static_Object *m_object;                                        // +0x4, the object it is the AI of
    int m_mood;                                                         // +0x8, -1
    int m_objectClass;                                                  // +0xc, its master's class
    int m_orderQueueSize;                                               // +0x10
    int m_orderQueueRoom;                                               // +0x14, the constructor's room
    UnitAIOrderEvent *m_orderQueue;                                     // +0x18, new[] of the room
    int m_notifyQueueSize;                                              // +0x1c
    int m_notifyQueueRoom;                                              // +0x20, the constructor's room
    UnitAINotifyEvent *m_notifyQueue;                                   // +0x24, new[] of the room
    int m_order;                                                        // +0x28, the last at +0x50
    int m_orderPriority;                                                       // +0x2c, the order's priority
    // What it does now (0x4e1aa0 sets it, the last kept at +0x54), and its
    // target (0x4e1b20 sets them, the last kept at +0x58 and +0x5c): the
    // target's number and class, and the place.
    int m_currentAction;                                                // +0x30
    int m_currentTarget;                                                // +0x34
    int m_currentTargetType;                                            // +0x38
    float m_targetX;                                                    // +0x3c
    float m_targetY;                                                    // +0x40
    float m_targetZ;                                                    // +0x44
    float m_desiredTargetDistance;                                      // +0x48, 2
    int m_defendTarget;                                                 // +0x4c
    int m_lastOrder;                                                    // +0x50
    int m_lastAction;                                                   // +0x54
    int m_lastTarget;                                                   // +0x58
    int m_lastTargetType;                                               // +0x5c
    UnitAIOrderHistoryEntry m_orderHistory;                             // +0x60, the list's head
    int m_orderHistorySize;                                             // +0x94
    unsigned int m_lastRetargetTime;                                    // +0x98, a random 0 to 499
    // +0x9c: the objects attacking it (their numbers); one gone, dead or
    // after another target is taken out at its turn.
    ManagedArray<int> m_attackers;                                      // +0x9c, growing by 10
    UnitAIRecentPlace m_recentPlaces[8];                                // +0xb0
    int m_recentPlaceIndex;                                             // +0x130, the next to write
    unsigned int m_lastUpdateTime;                                      // +0x134
    int m_idleTimer;                                                      // +0x138, the idle timer: 0 when told to patrol
    // +0x13c: the idle timeout made random (0x4e1a60: from 3/4 to 5/4 of
    // +0x140); 2000 asks for it again after a command.
    unsigned int m_adjustedIdleTimeout;                                             // +0x13c
    unsigned int m_idleTimeout;                                         // +0x140, 3000
    unsigned int m_secondaryTimer;                                             // +0x144, 2000, at most 2000 after a command
    unsigned int m_lookAroundTimer;                                     // +0x148
    unsigned int m_lookAroundTimeout;                                   // +0x14c, 1000
    unsigned int m_timeSinceLastSearch;                                 // +0x150
    float m_lastWorldX;                                                 // +0x154, -1
    float m_lastWorldY;                                                 // +0x158, -1
    float m_lastWorldZ;                                                 // +0x15c, -1
    int unk_0x160;                                                      // +0x160
    float m_defenseBuffer;                                              // +0x164, its master's line of sight
    // The classes of objects it deals with (the game's unit AIs set them).
    int *m_targetClasses;                                               // +0x168, new[]
    int m_targetClassCount;                                             // +0x16c
    unsigned char m_stopAfterTargetKilled;                              // +0x170
    unsigned char m_state;                                            // +0x171, the state it goes back to: 3
    float m_stateX;                                                     // +0x174, the object's place
    float m_stateY;                                                     // +0x178
    float m_timeSinceEnemySighting;                                     // +0x17c, the world's steps in seconds
    unsigned char m_alertMode;                                          // +0x180
    int m_alertModeObject;                                              // +0x184, -1
    UnitPath *m_patrolPath;                                          // +0x188, owned
    int m_patrolWaypoint;                                               // +0x18c
    unsigned int m_randomizedRetargetTimer;                             // +0x190 (0x4e1bc0)
    int m_bestUnitToAttack;                                             // +0x194, -1
    char m_formationType;                                                     // +0x198, 2 once given a command
    char m_isAutoAttack;                                                     // +0x199, 0 after an attack move on an object
    int m_retargetEntryCount;                                           // +0x19c
    int m_retargetEntryRoom;                                            // +0x1a0
    UnitAIRetargetEntry *m_retargetEntries;                             // +0x1a4, new[]
};

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(offsetof(UnitAIModule, m_order) == 0x28, "");
static_assert(offsetof(UnitAIModule, m_targetZ) == 0x44, "");
static_assert(offsetof(UnitAIModule, m_idleTimer) == 0x138, "");
static_assert(offsetof(UnitAIModule, m_formationType) == 0x198, "");
static_assert(offsetof(UnitAIModule, m_orderHistory) == 0x60, "");
static_assert(offsetof(UnitAIModule, m_attackers) == 0x9c, "");
static_assert(offsetof(UnitAIModule, m_recentPlaceIndex) == 0x130, "");
static_assert(offsetof(UnitAIModule, m_defenseBuffer) == 0x164, "");
static_assert(offsetof(UnitAIModule, m_state) == 0x171, "");
static_assert(offsetof(UnitAIModule, m_patrolPath) == 0x188, "");
static_assert(offsetof(UnitAIModule, m_retargetEntries) == 0x1a4, "");
static_assert(sizeof(UnitAIModule) == 0x1a8, "");
static_assert(sizeof(UnitAIOrderHistoryEntry) == 0x34, "");
#endif
