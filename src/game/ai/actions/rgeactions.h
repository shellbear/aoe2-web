// rgeactions.h: the engine's actions the action lists' factory makes from a
// task (RGE_Action_List's slot 2, act_list.cpp), on RGE_Action (action.h):
// RGE_Action_TransportOverWall, RGE_Action_Attack, RGE_Action_Bird,
// RGE_Action_Enter, RGE_Action_Explore, RGE_Action_Gather, RGE_Action_Guard,
// RGE_Action_Make, RGE_Action_Move_To and RGE_Action_Transport (24 slots
// each, 25 for the transports). Partly reconstructed: their constructors,
// and the destructors (or another slot) the browser's virtual tables need;
// each class's file says what.
//
// Original path: not known; one file per action under game/ai/actions/, in
// the order of their code: act_tow.cpp (0x4a5970, right after action.cpp's
// code), act_attk.cpp (0x4a6520), act_bird.cpp (0x4a8790, by its source
// anchor), act_entr.cpp (0x4a8c20), act_expl.cpp (0x4a9cc0), act_gath.cpp
// (0x4aa0d0, by its source anchor), act_guar.cpp (0x4ac710), act_make.cpp
// (0x4adab0, after act_list.cpp's code), act_move.cpp (RGE_Action_Move_To,
// 0x4af4b0, by its source anchor) and act_tran.cpp (0x4b1bf0). The names other than the anchored ones, and this
// header's, are provisional. The class names are from RTTI; the members'
// follow the Definitive Edition's where it has them, the slots' are ours
// (action.h's).

#pragma once

#include <stddef.h>

#include "game/ai/actions/action.h"

class RGE_Object_Node_List;
class RGE_Sprite;

// Climbing over a wall to a place (action 0xe, 0x40 bytes; the virtual
// table 0x9b3b78).
class RGE_Action_TransportOverWall : public RGE_Action {
public:
    // 0x4a5a00: from a saved game (the action's read, then its type (0xe)).
    RGE_Action_TransportOverWall(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4a5970: to the place, for the task.
    RGE_Action_TransportOverWall(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z);
    // The destructor is the compiler's (0x4a5a70, the 0x40-byte actions' deleting
    // destructor, folded; claimed in act_tow.cpp).
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4a5e70
    char update() override;                                           // slot 10, 0x4a6240
    int stop() override;                                            // slot 11, 0x4a6200 (folded)
    int offerTarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 12, 0x4a5eb0 (folded)
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4a63e0
    void setState(unsigned char state) override;                        // slot 23, 0x4a6060
    // Slot 24 (0x4a5f10): whether it can put down what it carries where it
    // stands: no task's terrain (-1), or a tile within 2 of its radii in
    // the zone of the place (a shore, when the place has none).
    virtual int canUnloadHere();

    // 0x4a5ad0: what it carries put down around it in the zone of the place;
    // the AI told 0x207 (none could be) or 0x206 (some are left).
    void unload();
    // 0x4a5b40: over the wall at the place, when a wall stands there and it
    // is near enough.
    void unloadOverWall();
    // 0x4a6210: the zone of the place, -1 for none.
    int getTargetZone();
};

// Attacking an object or a place (action 9, 0x68 bytes; the virtual table
// 0x9b3bf0).
class RGE_Action_Attack : public RGE_Action {
public:
    // 0x4a6800: from a saved game (the action's read, then (its result not
    // looked at) the type (9), the range, the minimum range, the missile, the
    // frame delay, the three flags, the three sprites by their numbers and,
    // from version 9.02, the target's last place).
    RGE_Action_Attack(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4a6520: at a place. The sprites, the range left none (0) are the
    // unit's master's: its running (else walking), attacking and standing
    // sprites and its range.
    RGE_Action_Attack(RGE_Static_Object *unit, float x, float y, float z, RGE_Sprite *moveSprite,
                      RGE_Sprite *attackSprite, RGE_Sprite *standSprite, float range, float minRange,
                      short missileId, short frameDelay);
    // 0x4a6660: at an object; a unit with a blast attacks a building's head
    // building, when it is an annex.
    RGE_Action_Attack(RGE_Static_Object *unit, RGE_Static_Object *target, RGE_Sprite *moveSprite,
                      RGE_Sprite *attackSprite, RGE_Sprite *standSprite, float range, float minRange,
                      short missileId, short frameDelay);
    // 0x4a6c40 (0x4a6c90 deleting): empty.
    ~RGE_Action_Attack() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4a74b0
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4a6de0
    char update() override;                                           // slot 10, 0x4a7d90
    int stop() override;                                            // slot 11, 0x4a7d80 (folded)
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4a8650
    void replaceTaskSprites(RGE_Master_Static_Object *master, RGE_Task *oldTask, RGE_Task *newTask) override; // slot 17, 0x4a6cc0
    void setTarget(RGE_Static_Object *target) override;                 // slot 21, 0x4a7d50
    void setState(unsigned char state) override;                        // slot 23, 0x4a79e0

    // 0x4a6d90: the attack made: on the target (the object's slot 211), or
    // at the place (slot 210); not to be made again (+0x58).
    void attackNow();
    // 0x4a6ed0: whether the attack can be made from where the unit stands:
    // 1 in range (the unit turned toward it and ready, its slot 34), 0 not
    // yet (the state changed to follow it, 4 or 5, or to fail, 0xd; or
    // left), 2 when its group does not let it go for the target out of
    // range. *status: 0 too close, 2 too far, 1 in range.
    int checkRange(int *status);

    RGE_Sprite *m_moveSprite;           // +0x40, shown walking into range
    RGE_Sprite *m_attackSprite;         // +0x44
    RGE_Sprite *m_standSprite;          // +0x48
    float m_range;                      // +0x4c
    float m_minRange;                   // +0x50
    short m_missileId;                  // +0x54
    short m_frameDelay;                 // +0x56
    unsigned char m_needToAttack;       // +0x58, 0
    unsigned char m_wasSameOwner;       // +0x59, the target the unit's own player's
    unsigned char m_indirectFire;       // +0x5a, 2 at a place, 0 at an object
    float m_lastTargetX;                // +0x5c, -1 with no target
    float m_lastTargetY;                // +0x60
    float m_lastTargetZ;                // +0x64
};

// A bird's flight (action 0xa, 0x40 bytes; the virtual table 0x9b3c64).
class RGE_Action_Bird : public RGE_Action {
public:
    // 0x4a8820: from a saved game (the action's read, then its type (0xa)).
    RGE_Action_Bird(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4a8790: to the place, for the task.
    RGE_Action_Bird(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z);
    // The compiler's (0x4a5a70 deleting, folded).
    ~RGE_Action_Bird() override;
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4a8890
    char update() override;                                           // slot 10, 0x4a89b0
    void setState(unsigned char state) override;                        // slot 23, 0x4a88e0
};

// Entering an object: a building to garrison, a transport (action 3, 0x44
// bytes; the virtual table 0x9b3d60).
class RGE_Action_Enter : public RGE_Action {
public:
    // 0x4a8cd0: from a saved game (the action's read; then the type (3) and
    // +0x40 (from version 9.92, else 1)).
    RGE_Action_Enter(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4a8c20: the target (an annex's head building in its place), and the
    // place to go to (0x4a8e40).
    RGE_Action_Enter(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target);
    // 0x4a8dc0 (0x4a8e10 deleting): empty.
    ~RGE_Action_Enter() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4a9460 (folded)
    // Slot 7 (0x4a9410): to state 0xd when the unit is carried, 0xb (with
    // the message) when its target will not take it, else 4.
    void onMadeFirst(unsigned char unk) override;
    char update() override;                                           // slot 10, 0x4a9a80
    void setState(unsigned char state) override;                        // slot 23, 0x4a9620

    // 0x4a8e40: the place the unit goes to to enter its target, into x
    // and y: the target's own place for one that does not take it (slot 56)
    // or does not move; for one that is idle or stopped (slot 85: 0 or 2)
    // and takes it, the free tile next to it the unit's slot 123 finds
    // (1), else, on a beach, the middle of the unit's tile while the target
    // is not moving (3, 4, 11; 1); -1, -1 for masters 0x1a6, 0x224 and
    // 0x23; a moving target's action's target place; else the target's
    // place (0).
    int findEntrance(float *x, float *y);
    // 0x4a90e0: the message that the target cannot take the unit, to its
    // owner: 0xbf9 for a building (class 'P'), 0xbfd for masters 0x23 and
    // 0x224, 0xeb1 for 0x451, else 0xbfa.
    void showCannotEnter();
    // 0x4a9180: the unit goes into its target, a villager's load dropped
    // off at a building first; 1 once in (done, 1), else 0 (failed, 0xd).
    int enter();

    int m_canRetryMove;                       // +0x40, 1: one more try after a failed move
};

// Exploring (action 4, 0x40 bytes; the virtual table 0x9b3dc8).
class RGE_Action_Explore : public RGE_Action {
public:
    // 0x4a9d50: from a saved game (the action's read, then its type (4)).
    RGE_Action_Explore(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4a9cc0: from the place, for the task.
    RGE_Action_Explore(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z);
    // The compiler's (0x4a5a70 deleting, folded).
    ~RGE_Action_Explore() override;
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4a9dc0
    char update() override;                                           // slot 10, 0x4a9fc0
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4aa080
    void setState(unsigned char state) override;                        // slot 23, 0x4a9df0
};

// Gathering a resource (action 5, 0x5c bytes; the virtual table 0x9b3e2c).
class RGE_Action_Gather : public RGE_Action {
public:
    // 0x4aa2f0: from a saved game (the action's read; then the type (5), the
    // target's class, the stops and their times and the farm tile last walked
    // to (from version 9.01), the farm's place (from 11.57, else -1); +0x52
    // set for a unit gathering (state 7 or 8)).
    RGE_Action_Gather(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4aa0d0: at a place, for the task.
    RGE_Action_Gather(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z);
    // 0x4aa190: from an object: its place, its class, and a farm's place
    // (the masters 0x32 and 0x4a3); a farm's class (0x31) is worked in four
    // stops, each a quarter of its food at the unit's work rate.
    RGE_Action_Gather(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target);
    // The destructor is the compiler's (0x4aa600; claimed in act_gath.cpp).
    Result save(Stream *stream) override;                               // slot 5, 0x4aaac0
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4aa7e0
    char update() override;                                           // slot 10, 0x4ab7b0
    int stop() override;                                            // slot 11, 0x4a6200 (folded)
    int offerTarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 12, 0x4aa9e0
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4ac4a0
    void setState(unsigned char state) override;                        // slot 23, 0x4aaea0

    // 0x4aa940 and 0x4aa980: the sprites to walk and to stand with (the
    // task's carrying one while the unit holds some of its resource).
    RGE_Sprite *getMoveSprite();
    RGE_Sprite *getIdleSprite();
    // 0x4aa660 (reached when a farm runs out): a farm (a rice farm on a
    // rice-farm or bog terrain) laid again at the farm's place from the
    // player's queue at its mills, when one can stand there, and the unit
    // sent to it (slot 41); 1 when one is.
    int reseedFarm();

    int m_targetType;                   // +0x40, the target's class, -1
    unsigned char m_numberStops;        // +0x44, 1 (4 for a farm)
    unsigned char m_currentStop;        // +0x45, 0
    float m_timePerStop;                // +0x48
    float m_timeAtCurrentStop;          // +0x4c
    unsigned char m_lastStopX;          // +0x50, the tile of a farm last walked to
    unsigned char m_lastStopY;          // +0x51
    unsigned char m_isGathering;             // +0x52
    float m_farmX;                      // +0x54, -1
    float m_farmY;                      // +0x58, -1
};

// Guarding an object (action 0xd, 0x40 bytes; the virtual table 0x9b3f30).
class RGE_Action_Guard : public RGE_Action {
public:
    // 0x4ac780: from a saved game (the action's read, then its type (0xd)).
    RGE_Action_Guard(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4ac710
    RGE_Action_Guard(RGE_Static_Object *unit, RGE_Static_Object *target);
    // The compiler's (0x4a5a70 deleting, folded).
    ~RGE_Action_Guard() override;
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4ac7f0
};

// Making (action 0x15, 0x44 bytes; the virtual table 0x9b3fb8).
class RGE_Action_Make : public RGE_Action {
public:
    // 0x4adb30: from a saved game (the action's read; then the type (0x15) and
    // +0x40 (from version 9.41, else 120)).
    RGE_Action_Make(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4adab0: 120 at +0x40.
    RGE_Action_Make(RGE_Static_Object *unit, RGE_Task *task);
    // The destructor is the compiler's (0x4adc20, the 0x44-byte actions' deleting
    // destructor, folded; claimed in act_make.cpp).
    Result save(Stream *stream) override;                               // slot 5, 0x4a9460 (folded)
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4adc80
    char update() override;                                           // slot 10, 0x4add10
    void setState(unsigned char state) override;                        // slot 23, 0x4adcc0

    float m_workTime;                     // +0x40, 120
};

// A missile's flight (action 8, 0x60 bytes; the virtual table 0x9b4020;
// its code from 0x4ade00, between act_make.cpp's and act_move.cpp's, in
// act_misl.cpp by its source anchor). Its object is the missile, its target
// what it is shot at and its second target the attacker. Partly
// reconstructed: the constructors (0x4adee0 from a saved game), the
// destructor, the save (slot 5), slots 7, 10 and 23 and the aim (0x4ae270).
class RGE_Action_Missile : public RGE_Action {
public:
    // 0x4adee0: from a saved game (the action's read; then the type (8), the
    // velocity, the arc, its master's hit mode, the distance left (from
    // version 10.29) and no overlaps).
    RGE_Action_Missile(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4ade00: the missile's, shot by an attacker at a target (NULL for
    // none) and a place; what it may hit is its master's hit mode.
    RGE_Action_Missile(RGE_Static_Object *missile, RGE_Static_Object *attacker, RGE_Static_Object *target, float x,
                       float y, float z);
    // 0x4ae170 (0x4ae1e0 deleting): the objects it overlapped let go.
    ~RGE_Action_Missile() override;
    // Slot 5 (0x4ae470): the save.
    Result save(Stream *stream) override;
    // Slot 7 (0x4ae210): made first or not: aimed (3) at a target, or at
    // a place when it has one (else done, 1); going on (4) when not first.
    void onMadeFirst(unsigned char first) override;
    // Slot 10 (0x4aec10): its flight: the targets let go once gone (the
    // missile takes the attacker's master when that dies); moved on by its
    // velocity and the arc, and turned; what it overlapped (by its hit
    // mode: only the target; any enemy it reaches with its blast level;
    // anything) hit by the attacker (slot 212) or, an ally's, the ground
    // there (slot 209), done unless it passes through; on the ground, the
    // target hit when it overlaps it, else the ground. 1 once done.
    char update() override;
    // Slot 23 (0x4ae7a0): the state; done (1) removes the missile (its
    // slot 30); aiming (3) sets the velocity toward the place to hit
    // (leading a moving target for a smart missile) and the arc, turns the
    // missile and its sprite, then goes on (4).
    void setState(unsigned char state) override;

    // 0x4ae270: the place to hit: the target place (a third of the
    // target's height up), off by a random amount up to the attacker's
    // dispersion times the distance when a draw misses its accuracy.
    void getAimPoint(float *x, float *y, float *z);

    float m_velocityX;                  // +0x40
    float m_velocityY;                  // +0x44
    float m_velocityZ;                  // +0x48
    float m_ballisticVelocity;          // +0x4c, up
    float m_ballisticAcceleration;      // +0x50
    float m_distance;                   // +0x54, left to fly
    unsigned char m_hitMode;            // +0x58, its master's (1 once it misses)
    RGE_Object_Node_List *m_overlaps;   // +0x5c, what it overlapped on its last turn
};

// Moving to an object or a place (action 1, 0x44 bytes; the virtual table
// 0x9b4130).
class RGE_Action_Move_To : public RGE_Action {
public:
    // 0x4af620: from a saved game (the action's read; then the type (1) and
    // the range).
    RGE_Action_Move_To(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4af4b0: to a place, within a range, with a sprite (the unit's
    // master's walking, else standing, sprite for none).
    RGE_Action_Move_To(RGE_Static_Object *unit, float x, float y, float z, float range, RGE_Sprite *sprite);
    // 0x4af560: to an object (its place).
    RGE_Action_Move_To(RGE_Static_Object *unit, RGE_Static_Object *target, float range, RGE_Sprite *sprite);
    // Slot 7 (0x4af860): made first or not, done (1) within 0.01 of the
    // target, 0xd for a unit that does not move (its speed 0), moving (3)
    // otherwise. Declared first: the class's virtual table is emitted with
    // it.
    void onMadeFirst(unsigned char unk) override;
    // 0x4af720 (0x4af790 deleting): the unit's slot 169 told (act_move.cpp,
    // line 0x8a).
    ~RGE_Action_Move_To() override;
    Result save(Stream *stream) override;                               // slot 5, 0x4a9460 (folded)
    char update() override;                                           // slot 10, 0x4afa30
    void replaceTaskSprites(RGE_Master_Static_Object *master, RGE_Task *oldTask, RGE_Task *newTask) override; // slot 17, 0x4af7c0
    // Slot 23 (0x4af9c0): the state; the unit's standing sprite back when
    // it stops (1, 0xd, 0xe) unless +0x3c is set; moving (4), its sprite
    // and an update at once.
    void setState(unsigned char state) override;

    // 0x4af8e0: whether the unit is within the range of its target (edge
    // to edge, squared), or of the place (its edges' gaps on each axis).
    int isInRange();

    float m_range;                      // +0x40
};

// Carrying units to a place (action 0xc, 0x40 bytes; the virtual table
// 0x9b4588).
class RGE_Action_Transport : public RGE_Action {
public:
    // 0x4b1c80: from a saved game (the action's read, then its type (0xc)).
    RGE_Action_Transport(Result *result, Stream *stream, RGE_Static_Object *unit);
    // 0x4b1bf0: to the place, for the task.
    RGE_Action_Transport(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z);
    // The compiler's (0x4a5a70 deleting, folded).
    ~RGE_Action_Transport() override;
    void onMadeFirst(unsigned char unk) override;                           // slot 7, 0x4b1cf0
    char update() override;                                           // slot 10, 0x4b1f40
    int stop() override;                                            // slot 11, 0x4a6200 (folded)
    int offerTarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 12, 0x4a5eb0 (folded)
    int retarget(RGE_Static_Object *target, float x, float y, float z) override; // slot 13, 0x4b20b0
    void setState(unsigned char state) override;                        // slot 23, 0x4b1d30
    // Slot 24: RGE_Action_TransportOverWall's body (0x4a5f10, folded).
    virtual int canUnloadHere();

    // RGE_Action_TransportOverWall's bodies (0x4a5ad0, 0x4a6210, folded).
    void unload();
    int getTargetZone();
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RGE_Action_TransportOverWall) == 0x40, "");
static_assert(offsetof(RGE_Action_Missile, m_distance) == 0x54, "");
static_assert(offsetof(RGE_Action_Missile, m_overlaps) == 0x5c, "");
static_assert(sizeof(RGE_Action_Missile) == 0x60, "");
static_assert(offsetof(RGE_Action_Attack, m_range) == 0x4c, "");
static_assert(offsetof(RGE_Action_Attack, m_frameDelay) == 0x56, "");
static_assert(offsetof(RGE_Action_Attack, m_indirectFire) == 0x5a, "");
static_assert(offsetof(RGE_Action_Attack, m_lastTargetX) == 0x5c, "");
static_assert(sizeof(RGE_Action_Attack) == 0x68, "");
static_assert(sizeof(RGE_Action_Bird) == 0x40, "");
static_assert(sizeof(RGE_Action_Enter) == 0x44, "");
static_assert(sizeof(RGE_Action_Explore) == 0x40, "");
static_assert(offsetof(RGE_Action_Gather, m_numberStops) == 0x44, "");
static_assert(offsetof(RGE_Action_Gather, m_isGathering) == 0x52, "");
static_assert(offsetof(RGE_Action_Gather, m_farmX) == 0x54, "");
static_assert(sizeof(RGE_Action_Gather) == 0x5c, "");
static_assert(sizeof(RGE_Action_Guard) == 0x40, "");
static_assert(sizeof(RGE_Action_Make) == 0x44, "");
static_assert(sizeof(RGE_Action_Transport) == 0x40, "");
static_assert(sizeof(RGE_Action_Move_To) == 0x44, "");
#endif
