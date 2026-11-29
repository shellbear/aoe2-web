// t_b_obj.h: TRIBE_Building_Object (by RTTI; 0x290 bytes, derived from
// TRIBE_Combat_Object). Declared with every slot it overrides or adds, in
// order, with the number of their arguments from their `ret` (the virtual
// table at 0x9eb090), and its members as its constructors, init and
// destructor show them.
//
// Original path: t_b_obj.cpp, which the code passes
// (analysis/source_anchors.tsv). Reconstructed: the two constructors from a
// master (0x8b9d80, and 0x8ba040 with the building's unique number), the
// destructor and init (slot 231), the state change (slot 26), new_location,
// new_sprite, slots 61, 62 and 230, the work of building it and its
// foundation made solid or not, the update (slot 9), the change of owner
// (slot 20) and the damage (slot 31). Every other slot is not
// reconstructed yet.

#pragma once

#include <stddef.h>

#include <memory>

#include "t_c_obj.h"

class TRIBE_Master_Building_Object;
struct ObjectListNode;

// The 0x14 bytes the building owns at +0x1f8 between its load and its
// rehook: the numbers of the building it is an annex of and of its four
// annexes (-1 for none), turned back into the objects by the rehook.
struct BuildingLinkIds {
    int m_headId;                       // +0x0
    int m_annexIds[4];                  // +0x4
};

// An entry of a building's queue of training: a master and how many.
struct TrainingQueueEntry {
    short m_master;                     // +0x0
    short m_count;                      // +0x2
};

class TRIBE_Building_Object : public TRIBE_Combat_Object {
public:
    // 0x8b9d80: the combat object's part not set up, the building's members
    // cleared, then the whole set up (init) when asked to; a building of
    // master 0x114 (the monastery's relic cart?) gets the master's +0x11c by
    // slot 199, and one that is not a wall (classes 0x33, 0x36), not +0x255
    // and not an annex (or of class 0x27) is marked in its owner's visible
    // map at its tile.
    TRIBE_Building_Object(TRIBE_Master_Building_Object *master, WorldPlayerBase *owner, float x, float y, float z,
                          int setUp);
    // 0x8b9a60: the combat object's part made empty (its constructor from
    // a stream without the load), the building's members cleared, the whole
    // read (slot 143) when asked to; then marked in its owner's visible map
    // as the first constructor does.
    TRIBE_Building_Object(Result *result, Stream *stream, class BaseWorld *world, int load);
    // 0x8ba040: the same with the building's unique number (+0x280), as the
    // master's slot 25 makes one; it marks the visible map whatever the
    // building's class when it is no annex.
    TRIBE_Building_Object(TRIBE_Master_Building_Object *master, WorldPlayerBase *owner, float x, float y, float z,
                          int uniqueBuildId, int setUp);
    // 0x8ba2f0: unmarked from its owner's visible map and +0x30's list, the
    // annexes and the head building let go of each other, the three action
    // lists and the +0x214 block freed, the world's +0x2ac list left, a farm's
    // terrain made again, the tiles under it freed, the snow sprite taken off.
    ~TRIBE_Building_Object() override;                         // slot 0 (0x8ba610 deleting)
    // 0x8ba960: the building (and its annexes) built by an amount of work
    // (WorldPlayer::createObject gives 10000), as far as its master's
    // train time goes, with the hit points that come with it; a foundation
    // not solid yet made solid first. Finished, it goes to the state 2
    // (slot 26). Whether it is finished (or was not being built).
    bool addBuildWork(float work);
    void destroy() override;                                            // slot 2, 0x8be400
    void draw(class TDrawArea *area, short x, short y, class RGE_Color_Table *colorTable) override; // slot 3, 0x8bc3c0
    void shadow_draw(class TDrawArea *area, short x, short y, unsigned char skipLayer) override; // slot 4, 0x8c1770
    void normal_draw(class TDrawArea *area, short x, short y) override;  // slot 5, 0x8be120
    unsigned char update() override;                                    // slot 9, 0x8c2060
    // Slot 11 (0x8be610): after every object is read, the action
    // object's rehook, the building it is an annex of and its annexes from
    // their numbers (a failure for a missing one; an annex but of a master
    // of class 0x27 leaves its owner's building tiles), then the three
    // action lists'.
    Result rehook() override;
    // 0x8b9a30: the world's building of a number (NULL for none or for
    // another kind of object).
    TRIBE_Building_Object *getBuilding(int id);
    Result save(Stream *stream) override;                               // slot 12, 0x8bee70
    float new_location(float x, float y, float z) override;            // slot 14, 0x8c1b20
    void new_sprite(RGE_Sprite *sprite) override;                       // slot 17, 0x8be110
    void changeOwner(WorldPlayerBase *owner) override;              // slot 20, 0x8bae50
    void modifyAttribute(float amount, unsigned char attribute) override;      // slot 21, 0x8be0e0
    void changeMaster(RGE_Master_Static_Object *master) override;           // slot 24, 0x8c1cc0
    void upgradeTo(RGE_Master_Static_Object *master) override;          // slot 25, 0x8bb570
    void set_object_state(int) override;                                        // slot 26, 0x8bfa40
    void flagForDeletion() override;                                           // slot 29, 0x8bc370
    void takeDamage(int count, RGE_Armor_Attack *attacks, float factor, WorldPlayerBase *player,
                  RGE_Static_Object *attacker, int unk) override;          // slot 31, 0x8bb650
    void turnByFacets(int steps) override;                                  // slot 33, 0x8bee10
    unsigned char addHitPoints(float amount) override;                  // slot 38, 0x8bdea0
    void onRelationChanged(int player, unsigned char relation) override;         // slot 40, 0x8be190
    void stop() override;                                           // slot 45, 0x8c19f0
    RGE_Static_Object *makeDeadObject() override;                       // slot 50, 0x8c1890
    void addTargetingObject(RGE_Static_Object *object, unsigned short actionType, int unk) override; // slot 52, 0x8bfa10
    void addCarriedObject(RGE_Static_Object *object) override;                  // slot 59, 0x8ba640
    void removeCarriedObject(RGE_Static_Object *object) override;                  // slot 60, 0x8becf0
    int exploreTerrain(WorldPlayerBase *player, unsigned char bySize, int radius, int unk) override; // slot 61, 0x8bc540
    void unexploreTerrain(WorldPlayerBase *player, int bySize, int radius, int even) override; // slot 62, 0x8c1cd0
    // Slot 64 (0x8bdda0): in sight also while
    // a player sees by one of the players whose bits its +0x184 holds
    // (once +0x188 is set; masters from class 50 on).
    unsigned char get_visible(WorldPlayerBase *player) override;
    float getAttackFactor(RGE_Static_Object *target) override;                // slot 68, 0x8baa90
    bool hasAction() override;                                          // slot 124, 0x8bde70
    int getCarriedCount() override;                                           // slot 138, 0x8bcb80
    float getTravelCost(float x, float y, float workRate, float speed) override; // slot 142, 0x8bcbd0
    Result load(Stream *stream, class BaseWorld *world) override;       // slot 143, 0x8c04c0
    int isGateLocked() override;                                           // slot 187, 0x8bcb90
    void setGateLocked(int) override;                                       // slot 188, 0x8bf9d0
    int passableFor(WorldPlayerIndexIncludingGaia player) override;    // slot 189, 0x8be070
    int getAnnexId(int index) override;                                  // slot 190, 0x8bcba0
    void removeByOwner() override;                                          // slot 220, 0x8bae30
    void setFrameFromHeldAmount() override;                                          // slot 222, 0x8bab30
    int getCurrentActivity(short *task, short *itemId, short *percent, char *unk3, int unk4) override; // slot 225, 0x8c2b60
    unsigned char repair(float amount, WorldPlayer *payer, int unk) override; // slot 226, 0x8bdf40
    // Slot 229 (0x8c1a60): the attributes slot 230 gives taken back, and
    // what it holds of the attribute 4.
    virtual void takeBackFinishedAttributes();
    // Slot 230 (0x8bde00): its master's attributes it holds that are given
    // when it is finished (their flag above 3) added to its owner's.
    virtual void giveHeldAttributes();
    // Slot 231 (0x8c13b0): the building set up. A farm (master 0x32) on
    // terrains 0x20-0x22 or 0x24 gets +0x256 = 2; a wall or gate (classes
    // 0x33, 0x36) +0x285. The combat object's init, then the type 80, the
    // owner's count of the master raised, a building that takes time to
    // make gets its construction sprite and no hit points (1), then the
    // annexes made around it, the three action lists, the world's +0x2ac
    // list for master 0x114. It hides the combat object's init (slot 228).
    virtual int init(TRIBE_Master_Building_Object *master, WorldPlayerBase *owner, float x, float y, float z);

    // 0x8bb260: the objects of its kind of its owner on the eight tiles
    // around it (t_b_obj.cpp gives the order), their count; 0x8bb490: a
    // wall's frame from them (and theirs, with `neighboursToo`); 0x8bfa00:
    // its frame from its facing, but for a wall (class 0x1b).
    int getWallNeighbours(RGE_Static_Object **neighbours);
    void updateWallFrame(int neighboursToo);
    void setFrameUnlessWall();
    // 0x8bb170: its tiles given a terrain, at once or hidden from a viewed
    // player who does not see them (t_b_obj.cpp).
    void setTerrain(unsigned char terrain);
    // 0x8bb470: the terrain kept hidden (+0x27c) laid at once (draw).
    void layHiddenTerrain();
    // 0x8c02a0: the terrain laid under it, at once (1) or hidden (0).
    void layTerrain(unsigned char terrain, int now);
    // 0x8bc2e0: a building nothing is built of yet becomes a foundation
    // that is not solid (+0x255): out of the obstructions, with its own copy
    // of its master (+0x1ca) of no height and area-effect level, off its
    // owner's building tiles.
    void makeNotSolid();
    // 0x8ba8a0: the queue's first entry one unit shorter once it is out.
    void removeTrainedUnit();
    // 0x8bc440: its training queue given up: the costs and the population
    // given back, the queue and its actions emptied (the destructor's).
    void cancelTrainingQueue();
    // 0x8c2790: a gate's turn: opened for allies in its way, closed half a
    // second after its way is clear.
    void updateGate();
    // 0x8c28f0: the update's last: the first unit of the queue started
    // (a TRIBE_Action_Make_Obj) when the population allows it, or the
    // warning that it does not (notice 0x7c: 0x20 housing, 4 food...)
    // for a human; and the queue's first entry shortened once its action
    // is over.
    void updateTraining();
    // 0x8c17e0: a foundation that is not solid made solid again: its own
    // copy of its master deleted for its owner's master, marked in its
    // owner's visible map unless a wall (or an annex not of class 0x27),
    // back among the obstructions (the Definitive Edition's FUN_1034c89c4).
    void makeSolid();
    // 0x8bac90 (the Definitive Edition's FUN_1034cda74): the foundations
    // not solid in its way removed.
    void removeOverlappingFoundations();
    // 0x8bab40: taken away (no hit points, out of the selection and of its
    // owner's followed buildings): a foundation not solid with hit points
    // gives back all its costs, one under construction its share not built
    // yet; one not finished is flagged for deletion (slot 29); its owner is
    // told of a build that could not be carried out (slot 90, reason 6).
    void removeWithRefund();
    // Not reconstructed yet: adds units of a master to the building's queue
    // of training (0x8ba6b0), and takes them off (0x8bea00); the commands
    // Make and Queue call them.
    void addToQueue(short master, short count);
    // 0x8bed60: a technology's research (TRIBE_Action_Make_Tech) put in
    // its research list (+0x1f0), emptied first; whether it was made.
    bool startResearch(int tech, int unk);
    void removeFromQueue(short master, short count);
    // 0x8c1d20 (the selected object's panel calls it): the master of the
    // unit at a place of its queue of training (from 0), counting each
    // entry's units; -1 past the end.
    short getQueuedMaster(int index);
    // 0x8bc730: what is in a gate's way, into `found`.
    void findGateBlockers(int *found, int *count, int capacity, int *allies);
    // 0x8c1d90: lets out an object it carries at a place by it (toward
    // the place given; 0 when there is none), then sends it on: to the
    // place given, else to its gather point (its object when there is one:
    // a task there, or a move), else back to what its AI did.
    int ejectObject(RGE_Static_Object *object, float x, float y);
    // 0x8beb80: takes the unit at a place of its queue of training (from
    // 0) out of it: its cost given back, the population it was to take
    // (attribute 80) released, the queue's entry emptied and closed up; the
    // first (the one being made) also tells the game and stops its action.
    void removeQueuedUnit(int index);
    // 0x8bc910: whether an object of a master can stand at a place (its
    // slot 9 for the owner); the place into `outX`, `outY` when it can.
    bool tryExitAt(RGE_Master_Static_Object *master, float x, float y, float *outX, float *outY);
    // 0x8bc980: as 0x8bcac0, the building itself not in the way; failing
    // the four, the place's tile when it holds fewer objects than `best`
    // (which then takes its count; 0 when a place was free).
    bool tryExitNear(RGE_Master_Static_Object *master, float x, float y, float stepX, float stepY,
                     unsigned int *best, float *outX, float *outY);
    // 0x8bcac0: the place, then a step down, a step right and a step back
    // up (the steps are cumulative): the first where an object of a master
    // can stand into `outX`, `outY`.
    bool tryExitAround(RGE_Master_Static_Object *master, float x, float y, float stepX, float stepY, float *outX,
                       float *outY);
    // 0x8bccc0: how much of it is built, in percent (100 once made, or
    // with no time to build).
    short getBuiltPercent();
    // 0x8bcd10: where an object of a master leaves it, toward a place
    // (`x`, `y` in; -1 for none: then its gather point, unless that is the
    // building itself); false when there is no room at all. The sides are
    // tried in steps of the object's size, those toward the place first
    // (then all of them), a corner closed by walls (class 0x1b) skipped;
    // then the tiles just around it, then the ones just inside its edge,
    // the least crowded of those last.
    bool findExit(RGE_Master_Static_Object *master, float *x, float *y);
    // 0x8c0250: in (1) or out of (0) its owner's buildings whose
    // visibility to the others is followed (+0x27d), with setAlive told
    // the same; nothing when it already is.
    void setVisibilityFollowed(char followed);
    // 0x8be320: the sound of letting one out (the world's sound 407).
    void playEjectSound();
    // 0x8be380: the unit its training makes and how much of it is made,
    // in percent (-1 and 0 for none; non-zero when there is one).
    int getTrainingProgress(short *unit, short *percent);
    // 0x8bc710 (the panel of the selected object): the arrows it shoots
    // past the first (its projectiles, at most its master's most, less
    // one; none below 1).
    int getExtraArrowCount();

    char m_isBurning;                                 // +0x1e0
    int m_lastBurnTime;                                  // +0x1e4
    // +0x1e8: zeroed as a short; +0x1e9 takes +0x1ec's updateAll result.
    // TODO(decomp): DE saves captured_unit_count there: settle which.
    union {
        short unk_0x1e8;
        struct {
            unsigned char m_removedDamagePercent;
            unsigned char m_actionCount;
        };
    };
    RGE_Action_List *m_extraActions;                     // +0x1ec, an action list (slot 208)
    RGE_Action_List *m_researchActions;                     // +0x1f0, an action list (slot 208)
    int m_garrisonedVillagerCount;                                  // +0x1f4
    std::unique_ptr<BuildingLinkIds> m_linkedObjectIds;        // +0x1f8
    TRIBE_Building_Object *m_headBuilding;          // +0x1fc, the building this one is an annex of
    TRIBE_Building_Object *m_annexes[4];            // +0x200
    int m_lastGarrisonTime;                                  // +0x210
    // +0x214: its queue of training, calloc'd: a master and its count
    // each (freed with free()).
    TrainingQueueEntry *m_trainingQueue;
    // +0x218: the queue's room and entries, which the constructors zero as
    // one word.
    union {
        int unk_0x218;
        struct {
            short m_queueCapacity;                  // +0x218
            short m_queueEntryCount;                // +0x21a
        };
    };
    short m_queueCount;                             // +0x21c, the units in its queue (15 at most)
    char m_queueEnabled;                                 // +0x21e, 1
    RGE_Action_List *m_queueActions;                     // +0x220, an action list (slot 208)
    // +0x224: the constructors zero it as a short; removeQueuedUnit counts
    // its low byte up.
    union {
        short unk_0x224;
        struct {
            unsigned char m_unqueuedCount;          // +0x224
            // +0x225: set while what the building is told to do (slot 225)
            // holds its training back (updateTraining).
            unsigned char m_trainingHeld;
        };
    };
    short m_queueWaitReason;                                // +0x226, -1
    int m_relicCount;                                  // +0x228
    int m_specificRelicCount;                                  // +0x22c
    int unk_0x230;                                  // +0x230
    // +0x234 to +0x248: its gather point: whether it has one, the place, and
    // the object and its master (-1 for none).
    int m_hasGatherPoint;                           // +0x234
    float m_gatherPointX;                           // +0x238
    float m_gatherPointY;                           // +0x23c
    int m_gatherPointZ;                                  // +0x240
    int m_gatherPointObject;                        // +0x244, -1
    short m_gatherPointMaster;                      // +0x248, -1
    ObjectListNode *unk_0x24c;                      // +0x24c, in the world's +0x2ac list (master 0x114)
    float m_buildPoints;                                // +0x250, the time it takes to make, 0 once made
    char unk_0x254;                                 // +0x254
    char m_isNotSolid;                                 // +0x255
    char m_snowState;                                 // +0x256, 1 while the snow sprite is on, 2 for a farm on a farm terrain
    // +0x258, +0x264: a gate's two end annexes' places (two Vector3);
    // +0x270 (the last): whether the gate is locked
    int unk_0x258[7];                               // +0x258
    int m_isFirstUpdate;                                  // +0x274, 1
    int m_gateCloseTimer;                                  // +0x278, a gate's time to closing (a float)
    unsigned char m_hiddenTerrain;                        // +0x27c, 0xff
    unsigned char m_isVisibilityFollowed;                        // +0x27d, in its owner's +0x30 list
    int m_uniqueBuildId;                            // +0x280, -1 for none
    unsigned char m_culture;                        // +0x284, its owner's culture
    unsigned char m_isBuilt;                        // +0x285, set once it is finished (DE's built); slot 61 takes the foundation's path while 0
    int unk_0x288;                                  // +0x288, its mark in its owner's visible map
    int unk_0x28c;                                  // +0x28c, not set by the constructors
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TRIBE_Building_Object, m_linkedObjectIds) == 0x1f8, "");
static_assert(offsetof(TRIBE_Building_Object, m_trainingQueue) == 0x214, "");
static_assert(offsetof(TRIBE_Building_Object, unk_0x24c) == 0x24c, "");
static_assert(offsetof(TRIBE_Building_Object, unk_0x258) == 0x258, "");
static_assert(offsetof(TRIBE_Building_Object, m_uniqueBuildId) == 0x280, "");
static_assert(offsetof(TRIBE_Building_Object, unk_0x288) == 0x288, "");
static_assert(sizeof(TRIBE_Building_Object) == 0x290, "");
#endif
