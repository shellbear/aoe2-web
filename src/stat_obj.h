// stat_obj.h: the objects of the world (RGE_Static_Object, by RTTI: the
// base of every object class, 0xc0 bytes; RGE_Animated_Object and the
// others derive from it). An object has a master (its kind), an owner (a
// player), a place, hit points and a state (0 to 2 while it is there).
//
// Original path: stat_obj.cpp, which the code from 0x8b2590 passes (and
// 0x8b8580's log). The class name is from RTTI (the virtual table at
// 0x9eab30, 195 slots, every one declared here with the number of its
// arguments from its `ret`); the other names are ours unless a log text
// gives them. Partly reconstructed: the constructor from a master, the
// destructor, the set-up, the object's turn and state (slots 9 and 26), its
// letting go (slot 2), damage (31, 32) and its death's other slots, its
// draw (slot 3), its selection's draw (0x8b1a90) and the views' picks, the
// distance to another object and to a place, its search radius (slot 89),
// the linker's shared bodies of slots 64, 68 and 170, and slots 13, 15,
// 18, 19, 63 and 67, the draws of slots 4 to 8 and the selection frames.
// The reading back from a saved game: the constructor from a stream
// (0x8b12b0), the load (slot 143) and the rehook after it (slot 11).

#pragma once

#include <stddef.h>

#include "engine/reflect/pending.h"
#include "game/ai/unitaimodule.h"

class WorldPlayerIndexPhantomType;
typedef TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff> WorldPlayerIndexIncludingGaia;
struct RGE_Armor_Attack;
struct Vector3;

// A tile and a height (12 bytes, -1 for no height): slot 114 takes one by
// value.
struct TilePoint {
    int m_x;
    int m_y;
    int m_z;
};

class ObjectArray;
template <typename T> class ManagedArray;
class RGE_Master_Static_Object;
class RGE_Active_Sprite_List;
class RGE_Sprite;
struct RGE_Tile;
class Stream;
class WorldPlayer;
class WorldPlayerBase;

// A flag no code sets (0xde21d1, stat_obj.cpp's data beside 0xde21d0): set,
// a wall or gate building would mark what its owner sees with the last
// argument 0 (TRIBE_Building_Object's slots 61 and 62).
extern char g_noEvenWallSight;

// A list of objects, each with three values (nodes of 0x14 bytes,
// calloc'd, the newest first; class not known, the names are ours): what a
// flying missile overlapped (RGE_Missile_Object's 0x89e9f0), which its
// action keeps. 4 bytes. The destructor (0x8b13f0, each node freed) and
// the insertion at the front (0x8b1710) lie in stat_obj.cpp's code.
struct RGE_Object_Node {
    RGE_Static_Object *object;          // +0x0
    float unk_0x4;                      // +0x4
    float unk_0x8;                      // +0x8
    unsigned char unk_0xc;              // +0xc
    RGE_Object_Node *next;              // +0x10
};
class RGE_Object_Node_List {
public:
    // Inline (the copy 0x4515e0 is the linker's one body of such).
    RGE_Object_Node_List() : m_first(NULL) {}
    ~RGE_Object_Node_List();
    void add(RGE_Static_Object *object, float unk1, float unk2, unsigned char unk3);

    RGE_Object_Node *m_first;           // +0x0
};


// Packed to 4: the double at +0x90 would otherwise move the members behind
// the virtual table's pointer to +0x8 (this compiler aligns the pointer to
// the class's largest member), which the executable's offsets rule out.
#pragma pack(push, 4)
class RGE_Static_Object {
public:
    // 0x8b1200: an object of a master for an owner at a place, set up at
    // once (init, slot 144) when asked to; otherwise its members are made
    // empty for a reading to fill.
    RGE_Static_Object(RGE_Master_Static_Object *master, WorldPlayerBase *owner, float x, float y, float z,
                      int setUp);
    // 0x8b12b0: an object read from a saved game (slot 143) when asked
    // to, the reading's result into `result`; otherwise its members are
    // made empty for a reading to fill.
    RGE_Static_Object(Result *result, Stream *stream, class BaseWorld *world, int load);

    virtual ~RGE_Static_Object();                                       // slot 0, 0x8b1450 (0x8b1640 deleting)
    // Sets a recycled object up again as a new one of a master.
    virtual void recycle(RGE_Master_Static_Object *master, WorldPlayerBase *owner, float x, float y, float z); // slot 1, 0x8b5fd0
    // Slot 2 (0x8b61f0): the object let go when its turn says it goes:
    // kept by the world to be used again (taken out of everything, its
    // master dropped) or deleted.
    virtual void destroy();
    // Slot 3 (0x8b30a0): the object drawn at a place of a view's area (its
    // tile's pixel), in a colour table: its sprites, or its sprite, at its
    // offsets from the tile (or along its move while one is drawn, from the
    // main view's corner), its selection first when it is selected (and in
    // the editor for a master that shows it). The records keep its frames
    // in order for a master flagged so (+0xa0), with its number.
    virtual void draw(class TDrawArea *area, short x, short y, class RGE_Color_Table *colorTable);
    // Slot 4 (0x8b88c0): the parts of its sprites below the layer 20 (but
    // a layer to leave out) drawn at its shadow's place (+0x30), in its
    // owner's colour: its sprites' slot 5, or its sprite's 0x45ca20. Only
    // on the map and in a state below 7. The names of slots 4 to 8 are Age
    // of Empires' (the frames' texts, "stat_obj::draw_frame_3d_...", fit).
    virtual void shadow_draw(class TDrawArea *area, short x, short y, unsigned char skipLayer);
    // Slot 5 (0x8b5ed0): the parts on the layer 20 drawn at its place
    // (+0x2c), between its selection frame's back (slot 7) and front (slot
    // 6) while it is selected or the game's mode 3 shows frames.
    virtual void normal_draw(class TDrawArea *area, short x, short y);
    // Slots 6 (0x8b4c00) and 7 (0x8b3380): the selection frame's front and
    // back, by the game's mode: a cube in the game mode 1 (and the front's
    // mode 1, the back's mode 1), a square in the modes 2 and 3; the
    // front's mode 0 is slot 8's box.
    virtual void draw_front_frame(class TDrawArea *area, short x, short y);
    virtual void draw_back_frame(class TDrawArea *area, short x, short y);
    // Slot 8 (0x8b33b0): a box round its drawing's bounds and, alive, the
    // bar of its hit points above it.
    virtual void draw_frame(class TDrawArea *area, short x, short y);
    // Slot 9 (0x8b96b0): the object's turn: what follows from its state (a
    // dying one rots, a dead one goes); non-zero when it is to go from the
    // world (2 for a master that can be recycled), which its owner's list
    // asks of each object every turn.
    virtual unsigned char update();
    // Slot 10: its hit points held to its master's, and its damage sprites
    // changed when its share of damage (+0x38) passes their levels.
    virtual void updateDamageSprites();                                 // slot 10, 0x8b2590
    // Slot 11 (0x8b64b0): after a saved game's objects are all read: put
    // at its place again (slot 14), and into its carrier (slot 57), which
    // the load kept as its number plus 1 (rehook in the Definitive
    // Edition).
    virtual Result rehook();
    // Slot 12 (0x8b6820): what a saved game keeps of it, the first failure
    // of the stream the result (save in the Definitive Edition).
    virtual Result save(Stream *stream);
    // Slot 13 (0x8b93d0): taken off the map, when it is on a tile: its
    // obstruction (for a master with a height) and its records given back,
    // off its tile, its sight taken away (slot 62), its place -1 and its
    // drawn move cleared, its owner told (0x755540) and slot 193 with 0.
    virtual void takeOffMap();
    // Puts the object at a place; returns a float the callers here drop.
    virtual float new_location(float x, float y, float z);              // slot 14, 0x8b8a30
    // Slot 15 (0x8b9340): put at a place (slot 14) without drawing a move
    // to it; the height slot 14 gives.
    virtual float placeAt(float x, float y, float z);
    // Slot 16 (0x8b5710): its height set, unless its master keeps it on the
    // ground (+0x70 above 1) or only lets it rise (+0x70 1); the height it
    // has afterwards.
    virtual float setZ(float z);
    // Gives the object a sprite (its master's standing one for NULL).
    virtual void new_sprite(RGE_Sprite *sprite);                        // slot 17, 0x8b5e40
    // Slots 18 (0x8b1790) and 19 (0x8b6600): a sprite added to its list of
    // sprites in an order (at its frame), or taken out of it; nothing for
    // an object without a list.
    virtual void addOverlaySprite(RGE_Sprite *sprite, unsigned char order);
    virtual void removeOverlaySprite(RGE_Sprite *sprite);
    // Slot 20: taken over by another player (its counts and lists moved).
    virtual void changeOwner(WorldPlayerBase *owner);                   // slot 20, 0x8b23f0
    // Slot 21: an attribute of the object's own (by its master's numbering)
    // changed by an amount, as the player's ModifyOwnMasterObjects passes
    // it.
    virtual void modifyAttribute(float amount, unsigned char attribute);       // slot 21, 0x8b5bf0
    virtual void modifyAttributeDelta(float amount, unsigned char attribute);       // slot 22, 0x8b5cd0: raised by (the player's ...Delta)
    virtual void modifyAttributePercent(float amount, unsigned char attribute);       // slot 23, 0x8b5d70: multiplied by (...Percent)
    // Slot 24 (0x8b94a0): becomes an object of another master (a monk with
    // a relic goes back to a monk), while alive: its held attributes taken
    // back and given again for the new master, its hit points kept in the
    // same share, its owner's counts, the players' sight of it and its
    // obstruction moved over, its standing sprite set.
    virtual void changeMaster(RGE_Master_Static_Object *master);
    // Slot 25 (0x8b2850): an upgrade (research) makes it an object of
    // another master: what a player sees of it changed to the new line of
    // sight, its hit points kept in the same share, its standing, dying or
    // undead sprite swapped for the new master's, its damage sprites anew.
    virtual void upgradeTo(RGE_Master_Static_Object *master);
    // Slot 26 (0x8b7570): the object's state set (the original's
    // set_object_state; the name is kept until the overrides in other
    // files follow): to a later state, or to 0. Going past alive (3 and on)
    // the attributes it holds are taken back (and slot 28 for a master
    // that leaves a doppleganger of the kind 2), past 6 from up to 3 the
    // players' sight of it (slot 27); leaving
    // alive the player's sight of it taken away (slots 62 and 61, its line
    // of sight given back to it for a master that sees), as when it goes
    // to 7; an object with hit points but in states 2 and 6 counted as
    // without (setAlive).
    virtual void set_object_state(int state);
    // Slot 27 (0x8b66a0): as it goes, each player that has explored its
    // tile drops it from the resources it sees, and one that does not see
    // it now keeps a doppleganger of it, as its master asks.
    virtual void removeFromPlayersSight();
    // Slot 28 (0x8b2930): for a master that leaves a doppleganger of the
    // kind 2 (a building), one left with each player that has explored its
    // tile and does not see it, and the object added to its owner's
    // buildings (as it goes past alive: slot 26).
    virtual void leaveBuildingDopplegangers();
    // Slot 29 (0x8b2c90): the object flagged for deletion (logged with its
    // owner's name): let go by its carrier (slot 58), out of the selection,
    // no hit points, state 7. Nothing past 6.
    virtual void flagForDeletion();
    // Slot 30 (0x8b2e10): out of the selection, counted as without hit
    // points, then none.
    virtual void kill();
    // Slot 31 (0x8b2bd0): damaged by a list of attacks with a factor (by a
    // player's attacker): its hit points less slot 32's damage (none below
    // 1), and its master's damage sound played from its place.
    virtual void takeDamage(int count, RGE_Armor_Attack *attacks, float factor, WorldPlayerBase *player,
                          RGE_Static_Object *attacker, int unk);
    // Slot 32 (0x8b1960): the damage of a list of attacks with a factor.
    virtual float calculateDamage(int count, RGE_Armor_Attack *attacks, float factor, WorldPlayerBase *player,
                           RGE_Static_Object *attacker);
    // Slot 33 (0x8b67f0): turned by a number of facets (setFrame), within
    // its sprite's facets.
    virtual void turnByFacets(int steps);
    // Slot 34 (0x428c50, 0 here): whether it is ready to attack (the
    // combat objects': their reload time, +0x190, run out).
    virtual char isReadyToAttack();
    // Slot 35 (0x8b7470): the attribute it holds and its amount set.
    virtual void setHeldAttributeAndAmount(short attribute, float amount);
    // Slot 36: the amount of the attribute it holds set (or added to), held
    // to its master's most when asked.
    virtual void setHeldAmount(float amount, char add, char clamp);          // slot 36, 0x8b7490
    // Slot 37: an action on an object (its number) with a flag; 1 when
    // taken (the unit AI's slot 27, action 0x25b).
    virtual int healObject(int target, int unk);                          // slot 37, 0x4773c0
    // Slot 38: hit points added (a loss stops at 1); 1 when it is then at
    // its master's, which it is held to.
    virtual unsigned char addHitPoints(float amount);                   // slot 38, 0x8b5750
    // Slot 39: whether it can be repaired (0 here; a combat object asks
    // whether its player can pay half the share of its hit points lost).
    virtual int canAffordRepair();                                             // slot 39, 0x439d50
    // Slot 40: told of its owner's new relation with a player.
    virtual void onRelationChanged(int player, unsigned char relation);          // slot 40, 0x43c7b0
    // Slot 41: the object is told to act on a target (or at a place).
    virtual void interactWith(RGE_Static_Object *target, float x, float y, float z); // slot 41, 0x73e3a0
    // Slot 42 (0x88b2d0: -1 and a range of 0 here): the kind of action its
    // task for a target (an object, not itself, and a place) is, -1 for
    // none, with the task's range (an action object: its master's task, or
    // one of a master of the same kind).
    virtual int getActionTypeFor(RGE_Static_Object *target, float x, float y, float z, float *range);
    // Slot 43: the object is told to move to a target or a place; whether
    // it took the order.
    virtual char moveTo(RGE_Static_Object *target, float x, float y, float z); // slot 43, 0x541660
    // Slot 44: the object is told to work on a target (or at a place).
    virtual void workOn(RGE_Static_Object *target, float x, float y, float z); // slot 44, 0x73e3a0
    virtual void stop();                                            // slot 45, 0x44a090
    virtual void vfunc_46(int);                                         // slot 46, 0x43a3d0
    virtual void playCommandSound();                                            // slot 47, 0x44a090
    virtual void playMoveSound();                                            // slot 48, 0x44a090
    // Slot 49: the way it faces set (a moving object's, its frame with it).
    virtual void setFacing(float facing);                               // slot 49, 0x43a3d0
    // Slot 50: its master's dead object made where it is (its owner's
    // master of the master's dead number), none without one.
    virtual RGE_Static_Object *makeDeadObject();                        // slot 50, 0x8b8960
    // Slot 51: the master of the kind that would carry out an order on a
    // target at a place (its own here, 0x88b360; an acting object's that
    // has a task for it, 0x4b05d0); its slot 12 acknowledges the order.
    virtual RGE_Master_Static_Object *getMasterForOrder(RGE_Static_Object *target, float x, float y, float z);
    // Slots 52 and 53: an object's action (of a type) takes the object as
    // its target, and lets it go (RGE_Action's setTarget and setTarget2).
    virtual void addTargetingObject(RGE_Static_Object *object, unsigned short actionType, int unk); // slot 52, 0x8b74e0
    virtual void removeTargetingObject(RGE_Static_Object *object);                   // slot 53, 0x8b6590
    // Slot 54 (0x428c50 here, false): whether it has a speed (the moving
    // objects' +0xc0 above 0).
    virtual bool hasSpeed();
    // Slot 55: the target of the action it carries out (NULL here).
    virtual RGE_Static_Object *getActionTarget();                              // slot 55, 0x439d50
    // Slot 56: whether it has room to carry an object (its load, +0x28's
    // count, with the object's own load and the object, within its
    // master's +0x30; the tactical AI's transports ask it of themselves).
    virtual bool hasRoomFor(RGE_Static_Object *object);                   // slot 56, 0x8b5df0
    // Slot 57: it goes into a carrier (unless `force` is 0 and the
    // carrier has no room): off the map and out of its group, then the
    // carrier's slot 59.
    virtual void enterCarrier(RGE_Static_Object *carrier, char force);      // slot 57, 0x8b4e20
    // Slot 58: it leaves its carrier (the carrier's slot 60).
    virtual void leaveCarrier();                                            // slot 58, 0x8b4f00
    // Slots 59 and 60: an object taken into what it carries (+0x28, made
    // by slot 145 when missing; the object's carrier and place set to it)
    // and taken out (its carrier cleared).
    virtual void addCarriedObject(RGE_Static_Object *object);                   // slot 59, 0x8b1750
    virtual void removeCarriedObject(RGE_Static_Object *object);                   // slot 60, 0x8b65e0
    // Slot 61 (0x8b4f20): what a player sees of the map told of the
    // object's sight (its line of sight for a radius of -1; its size's
    // rectangle when `bySize`); World::new_game passes (player, 0, -1, 0).
    virtual int exploreTerrain(WorldPlayerBase *player, unsigned char bySize, int radius, int unk);
    virtual void unexploreTerrain(WorldPlayerBase *player, int unk1, int unk2, int unk3); // slot 62, 0x8b95d0
    // Slot 63 (0x8b55d0): the shape of its sight (its master's line of
    // sight, about a tile) its owner's map of what it sees gives; NULL
    // without an owner.
    virtual struct TileSpan *getSightShape();
    // Slot 64 (0x4b0760): how a player sees the object's tile (its visible
    // map's get_visible: 0xf, 0x80 or 0).
    virtual unsigned char get_visible(WorldPlayerBase *player);
    // Slot 65 (0x431a20, 0 for every class): no caller found.
    virtual int vfunc_65(int);
    // Slot 66 (0x8b95c0): its +0x82 (the tactical AI keeps an object of
    // its list only while this is not 0).
    virtual unsigned char isUnderAttack();
    // Slot 67 (0x8b7440): its +0x82 set (slot 66 reads it).
    virtual void setUnderAttack(unsigned char value);
    // Slot 68: the factor of its attacks on a target (1 here; the units'
    // is their height over it).
    virtual float getAttackFactor(RGE_Static_Object *target);                  // slot 68, 0x4b0270
    // Slot 69: its current speed (0 here; the animated objects'
    // m_currentSpeed, +0xc0, which the sprites play at).
    virtual float getCurrentSpeed();                                           // slot 69, 0x439da0
    // Slot 70: the way it faces (0 here; the moving objects' +0xd8).
    virtual float getFacing();                                           // slot 70, 0x439da0
    // Slot 71 (0x439da0, the linker's one body for functions that return
    // 0.0f): its speed.
    virtual float getSpeed();
    virtual float getReloadTime();                                           // slot 72, 0x439da0
    // Slot 73: the damage the target's attacks do to it (0 here).
    virtual float getDamageFrom(RGE_Static_Object *target);                  // slot 73, 0x4b0390
    virtual float getTotalAttack();                                           // slot 74, 0x439da0
    virtual float getMaxRange();                                           // slot 75, 0x439da0
    // Slot 76: the least distance of its attack (0 here; the units'
    // master's +0x178).
    virtual float getMinRange();                                           // slot 76, 0x439da0
    // Slot 77 (0 here, 0x4773a0): whether it could stand at a place (x,
    // y): on the map, on ground it may cross, and nothing found in the way
    // there but the objects of the ids given (itself for none); the group
    // asks it of the places it sends a unit to.
    virtual int canStandAt(float x, float y, int *ignored, int ignoredCount);
    // Slot 78 (0 here, 0x4773c0): whether it accepts a place (1).
    virtual int vfunc_78(float x, float y);                             // slot 78, 0x4773c0
    // Slot 79: the number of its action's target (-1 here).
    virtual int getActionTargetId();                                             // slot 79, 0x4b0370
    virtual float getActionTargetX();                                           // slot 80, 0x4b0380 (-1 here)
    // Slots 81 and 82: floats of its action (-1 here and for none).
    virtual float getActionTargetY();                                           // slot 81, 0x4b0380
    virtual float getActionTargetZ();                                           // slot 82, 0x4b0380
    virtual void vfunc_83(char flag);                                   // slot 83, 0x43a3d0
    // Slot 84 (0 here, 0x428c50): the moving object's +0xf4 unless its
    // action's state is 6 or 7 (the pathing system's search lets such
    // objects of its list through, 1).
    virtual char vfunc_84();                                            // slot 84, 0x428c50
    // Slot 85: the state of the action it carries out (0 here; the unit AI
    // tells 6 and 7 apart).
    virtual unsigned char getActionState();                                   // slot 85, 0x428c50
    // Slot 86 (0 here, 0x453b60): whether the unit works an object of a
    // master again (the combat objects: farms 0x32, 0x4a3 and 0x2d).
    virtual char vfunc_86(int masterId);                                // slot 86, 0x453b60
    // Slot 87: a yes/no about a number (1 here).
    virtual char vfunc_87(int);                                         // slot 87, 0x4b0ab0
    // Slot 88: 1 when the object may work where it stands alone.
    virtual char vfunc_88();                                            // slot 88, 0x49b080
    // Slot 89: how far it searches (its master's line of sight here).
    virtual float getSearchRadius();                                           // slot 89, 0x8b7200
    // Slot 90: a flag (0 here; an action object reads its unit group's;
    // GameScreen::canStopSelection tests it).
    virtual char isIdle();                                            // slot 90, 0x428c50
    // Slot 91 (0x8b59d0, __cdecl: it takes a format and its arguments): a
    // line of the units' debugging log (logs\aoeunit.txt) when it is on.
    virtual void logDebug(const char *format, ...);
    // Slot 92 (0x44a090, folded; __cdecl: the unit AI's log passes the line
    // it formatted): nothing in this build.
    virtual void logUnitAIDebug(const char *text, ...) {}
    virtual void notify(int, int, int, int, int, int);                // slot 93, 0x4b0a30
    // Slot 94: attacks the ground at a place (0 here); 1 when it does.
    virtual int attackGround(float x, float y, float z, int restart);       // slot 94, 0x4773a0
    // Slot 95: attack an object (its number) and a flag (1 for an attack move).
    virtual int attackObject(int target, int unk);                          // slot 95, 0x4773c0
    // Slot 96: move to a place (x, y, z) within a range, with two flags
    // (0, 0, 0 for an attack move's last waypoint); 1 when it moves.
    virtual int moveToPlace(float x, float y, float z, float range, int, int); // slot 96, 0x4b0870
    // Slot 97: a move to an object (its number) within a range, with a
    // flag; 1 when it moves.
    virtual int moveToObjectWithin(int target, float range, int unk);             // slot 97, 0x4773b0
    virtual int moveToObject(int target, int unk);                          // slot 98, 0x4773c0
    virtual void vfunc_99(int, int);                                    // slot 99, 0x4773c0
    // Slots 100 to 107: the unit AI's actions on an object (its number)
    // with a flag, 1 when taken (its slots 24, 25, 26, 28, 29, 30, 32: the
    // actions 0x265, 0x261, 0x25c, 0x26a, 0x25a, 0x267, 0x269), and at a
    // tile (106, x and y: its slots 31 and 46, 0x25d and 0x26f).
    virtual int huntObject(int target, int unk);                         // slot 100, 0x4773c0
    virtual int gatherObject(int target, int unk);                         // slot 101, 0x4773c0
    virtual int convertObject(int target, int unk);                         // slot 102, 0x4773c0
    virtual int repairObject(int target, int unk);                         // slot 103, 0x4773c0
    virtual int buildObject(int target, int unk);                         // slot 104, 0x4773c0
    virtual int tradeWithObject(int target, int unk);                         // slot 105, 0x4773c0
    virtual int exploreToward(int x, int y, int unk);                       // slot 106, 0x4773b0
    virtual int enterObject(int target, int unk);                         // slot 107, 0x4773c0
    // Slots 108 and 109 (a flag, a place: the unit AI's slots 33 and 34,
    // 0x26d and 700) and 110 (a place and a flag: its slot 35, 0x266).
    virtual int unloadAt(int unk, float x, float y, float z);          // slot 108, 0x4773a0
    virtual int transportOverWall(int unk, float x, float y, float z);          // slot 109, 0x4773a0
    virtual int transportTo(float x, float y, float z, int unk);          // slot 110, 0x4773a0
    // Slot 111 (0 here): its actions stopped and its sprite set back;
    // 1 when it did (a combat object, 0x5aa2f0).
    virtual int stopAllActions();
    virtual int vfunc_112();                                           // slot 112, 0x439d50
    // Slot 113: whether it can reach an object (its number) within a
    // range (0 here), the way's length into the pointer when one is given;
    // the unit AI passes NULL, -1, -1, 0 after them.
    virtual int canReachObject(int target, float range, float *length, int, int, int); // slot 113, 0x4b0870
    // Slot 114: whether it can reach a tile within a range (0 here), of an
    // object (its number, -1 for none), the way's length into the pointer;
    // the unit AI passes -1, NULL, -1, -1, 0 after them.
    virtual int canReachTile(TilePoint tile, float range, int target, float *length, int, int, int); // slot 114, 0x88b310
    // Slot 115: whether it can reach an object (its number) within a
    // range by the short pather, the way's length into the pointer when
    // there is one (0 here); bestUnitToAttack asks it.
    virtual int canShortPathToObject(int target, float range, float *length);      // slot 115, 0x4773b0
    // Slot 116 (0 here): whether the grid search reaches an object (its
    // number) within a range, with the objects of a player next to the way
    // into an array when `avoid` is not -1 (the information AI passes 27
    // for the walls around a target).
    virtual int canGridPathToObject(int target, float range, float *length, int player, int avoid,
                          ManagedArray<int> *found);              // slot 116, 0x4b0870
    // Slot 117: whether it can reach a tile (within a range, of an object,
    // its number) by the grid into a path; the tactical AI's relic group
    // passes 0, -1, -1 after the target.
    virtual int canGridPathToTile(TilePoint tile, float range, int target, float *length, int player, int avoid,
                          class UnitPath *path);                     // slot 117, 0x88b310
    // Slot 118 (0 here): a place along a path (x, y), as slot 119 (the
    // information AI asks it of a path by water); 1 when there is one.
    virtual int findWaterPointOnPath(float *x, float *y, class UnitPath *path);  // slot 118, 0x4773b0
    // Slot 119: a place along a path (x, y) where it may go ashore (the
    // relic group's); 1 when there is one.
    virtual int findBeachPointOnPath(float *x, float *y, class UnitPath *path);  // slot 119, 0x4773b0
    // Slot 120 (0 here): slot 121's walk along a straight line from a tile
    // to another (an x and a y each), without the tile it stops at.
    virtual int vfunc_120(int fromX, int fromY, int toX, int toY, float within); // slot 120, 0x4773d0
    // Slot 121 (0 here): whether it reaches, in a straight line from a
    // tile to another (each an x and a y), within a distance of the second
    // (slot 78 along the line); the first tile it cannot stand on into the
    // last (and 0).
    virtual int vfunc_121(int *from, int *to, float within, int *blocked);  // slot 121, 0x4773a0
    // Slots 122 and 123 (0 here): the first tile of a straight line from a
    // tile to another (each an x and a y) on water (122) or on a beach
    // (123) where it could stand (slot 78; only when `check` is 1) into
    // `found`; 1 when there is one.
    virtual int findWaterTileOnLine(int *from, int *to, int *found, int check);   // slot 122, 0x4773a0
    virtual int findBeachTileOnLine(int *from, int *to, int *found, int check);   // slot 123, 0x4773a0
    // Slot 124 (0 here): whether it has an action of its own (its action
    // lists not empty); the unit AI's turn reads it.
    virtual bool hasAction();                                           // slot 124, 0x428c50
    // Slot 125: the type of the action it carries out (-1 here and for
    // none: 0x4b0370).
    virtual int getActionType();
    // Slot 126: one of the waypoints it was given (NULL here: 0x431a20).
    virtual Vector3 *getWaypoint(int index);
    // Slot 127: a waypoint added to its way (x, y, z).
    virtual int addWaypoint(float x, float y, float z);                   // slot 127, 0x4773b0
    virtual void clearWaypoints();                                           // slot 128, 0x44a090
    virtual void freeWaypoints();                                           // slot 129, 0x44a090
    // Slot 130 (0 here): the count of its waypoints' block (a moving
    // object's +0xfc).
    virtual int getWaypointCount();                                            // slot 130, 0x439d50
    // Slot 131: a copy of its patrol path (NULL here), its waypoint into
    // the pointer.
    virtual class UnitPath *copyPatrolPath(int *waypoint);                // slot 131, 0x431a20
    // Slot 132: the distance from a place to its patrol path (the largest
    // float here: 0x88b320).
    virtual float distanceToPatrolPath(Vector3 position);                          // slot 132, 0x88b320
    // Slot 133: a distance along its path (the largest float here).
    virtual float vfunc_133();                                          // slot 133, 0x88b330
    // Slot 134 (NULL here): a path found to a tile (an x and a y) within a
    // range of it (and of a target, its number, -1 for none).
    virtual class UnitPath *findPathToTile(int *tile, float range, int targetId); // slot 134, 0x4773b0
    // Slot 135: a checksum of what it does (the world player's checksums:
    // RGE_Action_Object's, its action's type and state).
    virtual int getActionChecksum();                                            // slot 135, 0x439d50
    // Slot 136: its paths described into a text (for the sync log), and a
    // checksum of them (0 here: 0x431a20).
    virtual int describePath(class String &text);
    virtual void vfunc_137(int);                                        // slot 137, 0x43a3d0
    virtual int getCarriedCount();                                            // slot 138, 0x8b5300
    // Slots 139-141: a monk more converting it (1 when counted), one fewer
    // (0 when none did), and their count; 0 here (0x439d50).
    virtual int addConverter();
    virtual int removeConverter();
    virtual int converterCount();
    // Slot 142: a value of a place to it (0 here; a building's: the
    // information AI's 0x5095b0 asks a trade place's).
    virtual float getTravelCost(float x, float y, float unk1, float unk2);  // slot 142, 0x4b0580
    // Slot 143 (0x8b76e0): read back from a saved game what slot 12
    // wrote, in its order (the type is the caller's; the owner, master,
    // sprite and carrier by their numbers), with the fields of the older
    // versions (g_readVersion) read and dropped; then into its owner's
    // lists. The first failure of the stream the result (setup from a
    // stream in the Definitive Edition).
    virtual Result load(Stream *stream, class BaseWorld *world);
    // Sets a new object up: its master, its owner and its place. The
    // constructor calls it when asked to.
    virtual int init(RGE_Master_Static_Object *master, WorldPlayerBase *owner, float x, float y, float z); // slot 144, 0x8b8580; 1
    // Slot 145: a new array for what it carries (room for 8, by 8).
    virtual ObjectArray *makeCarriedArray();                            // slot 145, 0x8b2a30
    // Makes the object kept at +0x1c (an animated object asks for it).
    virtual RGE_Active_Sprite_List *makeSpriteList();                        // slot 146, 0x8b2ac0
    // Slot 147: the same body as slot 148 in the executable.
    virtual Vector3 vfunc_147();                                        // slot 147, 0x8b5fa0
    // Slot 148: its place as a vector: x, then the height, then y (0x8b5fa0).
    virtual Vector3 getPositionVector();                                // slot 148, 0x8b5fa0
    // Slot 149 (NULL here): its path (a moving object's +0x128); the
    // group's code asks it (0x7e494c).
    virtual class PathData *getCurrentPath();                             // slot 149, 0x439d50
    virtual int getActionTypeIfAny();                                            // slot 150, 0x4b0370 (-1 here)
    // Slot 151: 0 here; the unit AI asks it with 9 before it looks for a
    // better target.
    virtual int hasActionOfType(int);                                         // slot 151, 0x431a20
    virtual void vfunc_152(int, int, int, int, int);                    // slot 152, 0x4773d0
    // Slot 153 (0 here): a path of the world followed now, within a range
    // of a target (its number), at a waypoint level (0: as a high-level
    // path); the moving object's "AddCurrentPath".
    virtual int addCurrentPath(class UnitPath *path, int targetId, float range, int level); // slot 153, 0x4773a0
    // Slot 154: a copy of a group's way to follow (a path of the world)
    // within a range of a target (an object's number, -1 for none); the
    // group's sendUnits passes 2 last. Nothing here (0).
    virtual int setGroupPath(class UnitPath *path, int targetId, float range, int state); // slot 154, 0x4773a0
    virtual void stopAndResetPath();                                           // slot 155, 0x44a090
    // Slot 156 (0x8b7210): faces along a way: the frame of its sprite
    // for the way's angle on the ground (from (1, 0, 1)); `up` not read
    // here (the moving object keeps it).
    virtual void faceAlong(Vector3 *forward, Vector3 *up);
    // Slots 157 and 159: its velocity and its acceleration (the moving
    // object's +0x130; none here, 0x88b340).
    virtual Vector3 getVelocity();                                      // slot 157, 0x88b340
    // Slots 158 and 160 (nothing here): its velocity and its acceleration
    // set (the moving object's +0x130), with the caller's file and line.
    virtual void setVelocityVector(const Vector3 &velocity, const char *file, int line); // slot 158, 0x43c7a0
    virtual Vector3 getAcceleration();                                  // slot 159, 0x88b340
    virtual void setAccelerationVector(const Vector3 &acceleration, const char *file, int line); // slot 160, 0x43c7a0
    // Slots 161 and 163 (0 here): the third part of its velocity and of
    // its acceleration (the moving object's +0x130), the ones slots 162
    // and 164 set.
    virtual float getVelocityZ();                                          // slot 161, 0x439da0
    virtual void setVelocityZ(float, const char *file, int line); // slot 162, 0x43c7a0
    virtual float getAccelerationZ();                                          // slot 163, 0x439da0
    virtual void setAccelerationZ(float, const char *file, int line); // slot 164, 0x43c7a0
    // Slot 165: moved on by a distance along its facing (nothing here).
    virtual void moveForward(float distance);                             // slot 165, 0x43a3d0
    virtual void setPositionVector(float *position);                            // slot 166, 0x43a3d0
    // Slot 167: turned by a yaw (radians; the path search's step).
    virtual void turnByYaw(float yaw);                                  // slot 167, 0x43a3d0
    // Slot 168: 1 while it moves (the moving object: its velocity's length
    // above 0).
    virtual int isMoving();                                             // slot 168, 0x439d50
    // Slot 169 (0x43c7b0, nothing here): stops moving, with the source file
    // and line that asked (the moving object's 0x8ad160: its slots 162 and
    // 164 told, then slot 83, and its numbers cleared).
    virtual void stopMoving(const char *file, int line);
    // Slot 170: its speed after a time step from a speed and an
    // acceleration at a place (0 here).
    virtual float calcFutureVel(float speed, float acceleration, float seconds, const Vector3 &position); // slot 170, 0x4b0580
    // Slot 171: the world's time it last moved (0 here); slot 172: a pause
    // of some seconds in its path (nothing here); slot 173: its priority
    // when two units are in each other's way (the largest int here).
    virtual unsigned int getLastMoveTime();                                   // slot 171, 0x439d50
    virtual void pausePath(float seconds);                              // slot 172, 0x43a3d0
    virtual int getMovePriority();                                            // slot 173, 0x88b370
    // Slot 174 (0x4b0370: -1 here): a moving object's step along its path;
    // the move-to action reads 1 as stuck and 2 as arrived.
    virtual int updateMovement();
    virtual float getSpeedOnTerrain(int terrain);                               // slot 175, 0x4b0390
    // Slots 176 to 181, the path search's step (0 or nothing here): the
    // way to face from a place to a waypoint (176); the yaw from one way to
    // another in a time step, whether it was held to its limit into the
    // int (177); whether the new place reaches the waypoint (178: 2 now, 1
    // next time; -1 here); the move to a waypoint, the last of the path or
    // not (180); the new place after a time step facing a way (181).
    virtual int calculateOrientation(Vector3 *position, Vector3 *waypoint, Vector3 *orientation); // slot 176, 0x4773b0
    virtual float calculateYawAngle(Vector3 *orientation, Vector3 *newOrientation, float seconds, int *limitedYawAngle,
                            const char *file, int line);                // slot 177, 0x88b300
    virtual int checkWaypointReached(Vector3 *waypoint, Vector3 *position, Vector3 *newPosition); // slot 178, 0x88b2f0
    virtual float getTurnRadius();                                          // slot 179, 0x439da0
    virtual void checkAcceleration(Vector3 *waypoint, int last, int limitedYawAngle, const char *file, int line); // slot 180, 0x4773d0
    virtual Vector3 calculateNewPosition(Vector3 *orientation, float seconds);     // slot 181, 0x88b7f0
    // Slot 182: whether its patrol path has the flag 1 (0 here).
    virtual int isPatrolling();                                            // slot 182, 0x439d50
    // Slot 183 (0x88b340: none here): the way it faces (a moving object's
    // +0x110); the group's BUnitGroup::faceMeanHeading averages its units'.
    virtual Vector3 getHeading();
    // Slots 184 and 185 (0 here): its master's running (184) or walking
    // (185) sprite shown; 1 when the master has one.
    virtual int setRunningSprite();                                            // slot 184, 0x439d50
    virtual int setWalkingSprite();                                            // slot 185, 0x439d50
    virtual int setStandingSprite();                                            // slot 186, 0x439d50
    // Slots 187 and 188: a gate's lock (whether locked; locked or not).
    virtual int isGateLocked();                                            // slot 187, 0x439d50
    virtual void setGateLocked(int);                                        // slot 188, 0x43a3d0
    // Slot 189: whether it lets the units of a player through (a gate of
    // the player or an ally's; the obstruction manager's search leaves such
    // objects out). 0 here.
    virtual int passableFor(WorldPlayerIndexIncludingGaia player);     // slot 189, 0x431a20
    // Slot 190 (0x4b0440 here: -1): the id of one of its annexes (0 to 3),
    // -1 for none.
    virtual int getAnnexId(int index);
    // Slots 191 and 192: a number from its flags (0 here) and its flags
    // (the action object's +0x158; 0 here), which the selection compares.
    virtual int getNextGroup(int unk);                                     // slot 191, 0x431a20
    virtual unsigned int getGroups();                                   // slot 192, 0x439d50
    virtual void vfunc_193(int);                                        // slot 193, 0x43a3d0
    // Slot 194: how many groups it is in (the bits of slot 192; 0 here,
    // 0x439d50).
    virtual int countGroups();

    // 0x8b5640: the attribute it holds itself, from its master's.
    void setHeldAttribute();
    // Inline: its number (path.cpp's log takes it as a value).
    int getId() const { return m_id; }
    // 0x8b56b0: its master's attributes that its owner gets with it.
    void giveHeldAttributes();
    // 0x8b89b0: what the destructor does first for an object still there
    // (state below 3): the attributes its master holds with flag 2 are
    // taken back from its owner.
    void takeBackHeldAttributes();
    // 0x8b6440: the attributes its master holds with flag 2 given to its
    // owner (as takeBackHeldAttributes takes them back; slot 24).
    void addHeldAttributes();
    // 0x8b5890: whether the object's unit group (+0x84) is there and in
    // formation (its +0xf4 set; a unit that is busy so is not sent to
    // repair).
    int isInFormation();
    // 0x8b5940: one of the path search's checks on the object: 1, it has a
    // size (its master's three radii above 0); 2, it stands still (its
    // speed, slot 71, is 0); 3 and 4 always pass; others never.
    int passesMoveCheck(int check);
    // 0x8b5370: the pan and the volume of a sound from the object, by its
    // place from the viewed player's view (as the world's sprite particles,
    // worldevents.cpp); whether it is heard (above -5000). Nothing (0 and
    // -5000) on a tile the viewed player does not see (one explored only
    // when the map has no fog, an unexplored one only when it is all
    // visible).
    bool getSoundPlace(int *pan, int *volume);
    // 0x8b2e40: the distance between the edges of the object and another
    // (their masters' radii taken off each way, none below 0), from its own
    // place; 0x8b2e70 from a place (x, y) instead; the largest float for
    // none.
    float distance_to(RGE_Static_Object *other);
    float distance_to_at(RGE_Static_Object *other, float x, float y);
    // 0x8b2f30: the square of the same distance (the tactical AI compares
    // it with a range squared); 0x8b2f60 from a place.
    float distance_squared_to(RGE_Static_Object *other);
    float distance_squared_to_at(RGE_Static_Object *other, float x, float y);
    // 0x4db460 (in the unit AI's code): the square of the distance from its
    // edges (its master's radii) to a place (the height is not read).
    float distance_squared_to_place(float x, float y, float z);
    // 0x8b3000: the distance from its edges (its master's radii) to a place
    // (the height is not read), 0 within them.
    float distance_to_place(float x, float y, float z);
    // 0x8b7670: whether it has hit points (an animated object's init
    // passes 0). An object its owner's lists hold under the other value
    // (+0x4f clear) is taken out of its owner's lists and added again as
    // without.
    void setAlive(char alive);
    // 0x8b6620: tells the map's view to redraw the tiles under it.
    void redrawTiles();
    // 0x8b5540: the frame its sprite shows in its list of sprites (slot 1),
    // 0 with no sprite or no list; 0x8b7450: the same set (the list's slot
    // 7). A doppleganger takes its original's.
    unsigned short getSpriteFrame();
    void setSpriteFrame(int value);
    // What an object the world puts another over in its table while +0xd4
    // is set is asked (0x8b2530; BaseWorld::addObject): a new number, out
    // of its owner's lists (slot 68) and into them again (slot 67).
    void assignNewId();
    // 0x8b5600 (the actions' sprites): the world's sprite of a number, NULL
    // for none.
    RGE_Sprite *getWorldSprite(short index);
    // 0x8b55f0: the world's object of a number (BaseWorld::getObject).
    RGE_Static_Object *getObject(int id);
    // 0x8b65d0: no numbers in the array at +0x68.
    void clearNumbers();
    // 0x4cc250: the object's unit AI (+0x78). The executable calls it: the
    // linker's one copy of identical getters (BaseWorld's slot 12 is too).
    UnitAIModule *getUnitAI();
    // 0x8b1670 (the commands give each unit of an order the others'
    // numbers): a number put after the others in the array at +0x68,
    // which grows (24 first, then twice the count; the rest -1).
    void addToPathingGroup(int id);
    // 0x8b1a40: the object's selection drawn at a place of the screen
    // (draw_selection_frame), only while the frames go to the renderer, outside
    // the game mode 1, in the states 2 and 3 (+0x64). Slot 3 asks it, and a
    // view's objects in the fog (map.cpp's 0x836260).
    void draw_selection(class TDrawArea *area, short x, short y);
    // 0x8b1a90 (functions.tsv merges it into 0x8b1a40): the selection drawn:
    // its outline in the colours of the selection, its groups' numbers, the
    // hit points' bar and its unit group's number.
    void draw_selection_frame(class TDrawArea *area, short x, short y);
    // The selection frame drawn with the screen's device context (the area
    // unlocked for it, locked again after), only while the game's slot 12
    // gives non-zero: lines of a cube round the master's outline radii,
    // the back's (0x8b3520) and the front's (0x8b3a20, 16 pixels higher),
    // or of a square, the back's (0x8b46d0) and the front's (0x8b4900, with
    // the hit points' bar at the square's height, +0x3c).
    void draw_frame_3d_cube_back(class TDrawArea *area, short x, short y);
    void draw_frame_3d_cube_front(class TDrawArea *area, short x, short y);
    void draw_frame_3d_square_back(class TDrawArea *area, short x, short y);
    void draw_frame_3d_square_front(class TDrawArea *area, short x, short y);
    // The views' picks (view.cpp's 0x87c910), for the object drawn at its
    // tile's place of the screen: whether its drawing's bounds meet the box
    // of two points (0x8b17c0: a corner of either inside the other, or the
    // box across it), or a pixel of its sprite lies under a point or within
    // `margin` of it (0x8b57b0); the bounds of its drawing about its place
    // (0x8b5560: its sprites' at its frame, or its sprite's; 0 for none).
    bool inBox(short screenX, short screenY, short x1, short y1, short x2, short y2);
    bool isUnderPoint(short screenX, short screenY, short x, short y, short margin);
    int getDrawBounds(short *left, short *top, short *right, short *bottom);
    // 0x8b5090: a place for an object of a master next to a place (on one
    // of its four sides, beyond the master's radius plus a hundredth plus
    // the range, at random along that side within the range), on the map,
    // in the zone (-1 any, else the same zone or one the object's terrain
    // reaches from it), where the master may stand and the object accepts
    // (its slot 78); fifty tries. Non-zero when one is found.
    char findPlaceNear(int zone, float *x, float *y, RGE_Master_Static_Object *master, RGE_Static_Object *object,
                       float fromX, float fromY, float rangeX, float rangeY);
    // 0x8b5310: where it is drawn to from the corner of the view the game
    // shows (the obstruction manager's circles, 0x841ef0).
    void getScreenPlace(short *x, short *y);
    // 0x8b55b0, a static: the flag a number from slot 191 stands for (1
    // shifted by the number, from 1 to 10; else none).
    static unsigned int getSelectFlags(int number);
    // 0x8b59b0: whether it is past alive (its state above 2, but 6).
    char isDead();
    // 0x8b99b0: whether two zones of its terrain restriction's zone map
    // touch (0 without the map).
    char zonesTouch(unsigned char zone, unsigned char other);
    // 0x8b9920: whether a tile of a zone of its terrain restriction's zone
    // map lies within a range of its tile (0 without the map).
    int zoneWithinRange(unsigned char zone, float range);
    // 0x8b58c0: whether the gap between its outline and another object's
    // (each one's radii off the distance on each axis) is shorter than a
    // range.
    bool withinRangeOf(RGE_Static_Object *other, float range);
    // 0x8b4c50 (the actions' unloads): the objects it carries put down
    // round it in a zone (findPlaceNear), each out of it (slot 58) and at
    // its place (slot 15, its unit AI's place with it); how many were.
    char unloadCarried(int zone);
    // 0x8b7500: the frame its sprite starts on (+0x39).
    void setFrame(unsigned char frame);
    // 0x8b7540: its place set (nothing else is told).
    void setLocation(float x, float y, float z);

    // 0x8b5010: the tile nearest a tile within a radius whose zone, on the
    // zone map of its terrain restriction, is one of two; into the point
    // (x, y). 0 for none.
    int findZoneTileNear(int x, int y, int *point, unsigned int zone, unsigned int otherZone, int radius);
    // 0x8b5af0: the zone of a tile for the object's terrain restriction
    // (the lists compare an object's with a place's), 0 outside the map.
    short getZone(int x, int y);
    // 0x8b2b50: the zone of its own tile, as getZone has it (no test of
    // the place).
    short getOwnZone();
    // 0x8b5b70: a second copy of getZone's code, its zone widened to an
    // int (it calls the zone map's where getZone jumps to it; the
    // information AI's findGatherTarget calls it).
    int getZoneCopy(int x, int y);

    int unk_0x4;                        // +0x4
    int m_id;                           // +0x8, the world's number of the object
    RGE_Master_Static_Object *m_master; // +0xc
    WorldPlayerBase *m_owner;           // +0x10
    RGE_Sprite *m_sprite;               // +0x14
    RGE_Sprite *m_previousSprite;       // +0x18, the sprite it had before its present one
    RGE_Active_Sprite_List *m_spriteList; // +0x1c, deleted with the object (NULL for a static one)
    RGE_Tile *m_tile;                   // +0x20, where it is on the map
    RGE_Static_Object *m_carrier;       // +0x24, the object carrying it
    ObjectArray *m_carried;             // +0x28, the objects it carries
    // +0x2c-+0x32: where it is drawn on the map's tile, in pixels: its
    // offsets x and y from the tile and the same again (new_location).
    short m_drawX;                      // +0x2c
    short m_drawY;                      // +0x2e
    short m_drawX2;                     // +0x30
    short m_drawY2;                     // +0x32
    float m_hitPoints;                  // +0x34
    unsigned char m_damagePercent;      // +0x38, its share of damage (100 less its hit points' percent)
    unsigned char m_frame;              // +0x39, the frame its sprite starts on
    char m_selectionFlags;                      // +0x3a, bit 0: selected
    char unk_0x3b;
    float m_x;                          // +0x3c
    float m_y;                          // +0x40
    float m_z;                          // +0x44
    float m_heldAmount;                 // +0x48, of the attribute it holds
    unsigned char m_state;              // +0x4c
    bool m_alive;                       // +0x4d, it has hit points; TODO(decomp): DE has sleep_flag here: check the name
    bool m_doppleganger;                // +0x4e
    char m_gotoSleepFlag;                      // +0x4f
    short m_heldAttribute;              // +0x50, -1 for none
    unsigned char m_type;               // +0x52, 10 for a static object
    char unk_0x53;
    int m_workerCount;                       // +0x54
    int m_lastAttackOrDamageTime;                       // +0x58
    struct ObstructionRecord *m_obstruction;  // +0x5c, the obstruction manager's record of it
    // +0x60: more records of the obstruction manager's for it, linked by
    // their m_next (given back with the object).
    struct ObstructionRecord *m_obstructionList;  // +0x60
    RGE_Static_Object **m_listEntry;    // +0x64, its place in its owner's list
    int *m_pathingGroup;                      // +0x68, a growing array of numbers
    int m_pathingGroupSize;                       // +0x6c, their count
    int m_pathingGroupCapacity;                       // +0x70, the room for them
    char m_damagedLatelyTimer;                      // +0x74
    char unk_0x75[0x3];
    UnitAIModule *m_unitAI;             // +0x78, its unit AI, deleted with the object
    int m_zoneMapIndex;                 // +0x7c, in the map's zone maps, -1 until asked for
    // +0x80: the constructor clears the four bytes as one; recycle clears
    // +0x82 and +0x83 alone.
    union {
        int unk_0x80;
        struct {
            short unk_0x80_low;
            unsigned char m_underAttackValue;     // +0x82
            unsigned char m_isObstructionRemoved;     // +0x83
        };
    };
    int m_unitGroupId;                       // +0x84, -1 for none
    // +0x88-+0xbc: the drawing of its moves between two places (new_location
    // sets them when it moves): +0x88 set while it moves, +0x90 the time it
    // started (the time system's counter by its scale), +0x98 how long a
    // move takes, +0x9c-+0xa4 where it is drawn from, +0xa8-+0xb0 the move,
    // +0xb4-+0xbc where it is drawn to.
    int m_isDrawnMoving;                       // +0x88
    int unk_0x8c;                       // +0x8c
    double m_moveStartTime;             // +0x90
    float m_moveDuration;               // +0x98
    float m_drawFrom[3];                // +0x9c
    float m_drawMove[3];                // +0xa8
    float m_drawTo[3];                  // +0xb4
};
#pragma pack(pop)

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Static_Object, m_master) == 0xc, "");
static_assert(offsetof(RGE_Static_Object, m_hitPoints) == 0x34, "");
static_assert(offsetof(RGE_Static_Object, m_x) == 0x3c, "");
static_assert(offsetof(RGE_Static_Object, m_state) == 0x4c, "");
static_assert(offsetof(RGE_Static_Object, m_type) == 0x52, "");
static_assert(offsetof(RGE_Static_Object, m_listEntry) == 0x64, "");
static_assert(offsetof(RGE_Static_Object, m_unitGroupId) == 0x84, "");
static_assert(sizeof(RGE_Static_Object) == 0xc0, "");
#endif
