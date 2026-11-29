// masterobject.h: the templates of the game's objects derived from
// RGE_Master_Static_Object (m_s_obj.h), by RTTI: a player of a
// civilization (masterplayer.h) has one of each kind of object, which every
// object of that kind is made from.
//
// Original paths: not known; masteranimatedobject.cpp and the others are
// provisional, one file for each class, after the class. The class names
// are from RTTI; the member names are ours, after the fields of the data
// file's units (the Definitive Edition's names where it has them).
// Partly reconstructed: each class's constructor that reads it from the
// data file, the destructors, the copies, the attributes' slots 2-4, the
// saves (slots 5 and 6) and the reading of a player's copy from a saved
// game (a constructor and small_load each). Their other virtual functions are declared in slot order
// under the address of the code and are not reconstructed yet.

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/serialize/stream.h"
#include "engine/strings/strings.h"

#include "m_s_obj.h"

class RGE_Task;
class RGE_Task_List;

// The objects with a sprite that moves (master type 20). 0xe8 bytes.
class RGE_Master_Animated_Object : public RGE_Master_Static_Object {
public:
    // 0x88f250: the base's part, then its own (0x88f9b0) when `load` is set.
    RGE_Master_Animated_Object(Result *result, Stream *stream, MasterSprites *sprites, MasterSounds *sounds,
                               int load);
    // 0x88f160: read from the data's text form when `load` is set (a derived
    // class passes 0 and reads it all itself).
    RGE_Master_Animated_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id, int load);
    // 0x88fd50: the static object's line, then the speed (fscanf); 1.
    int loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id);
    ~RGE_Master_Animated_Object() override;                 // slot 0, 0x88f540 (0x88f4f0)
    void upgradeTo(RGE_Master_Static_Object *newMaster) override; // slot 1, 0x88f570
    // 0x88f1e0: a copy of another master (the player's own copy, slot 8).
    RGE_Master_Animated_Object(RGE_Master_Animated_Object *other, int copyMembers);
    // Not reconstructed yet: the copy of another master's members (the
    // base's included).
    int copyFrom(RGE_Master_Animated_Object *other);                  // 0x88fd90
    // Slot 7 (0x88f630): a new object of the master (one of the class kept for using again when
    // the master is recyclable); slot 8 (0x88f5a0): a copy
    // of the master.
    RGE_Static_Object *make_new_obj(WorldPlayerBase *owner, float x, float y, float z) override;
    RGE_Master_Static_Object *copy() override;
    // Slots 2-4 (0x88f740, 0x88f770, 0x88f7b0): an attribute set, raised or
    // multiplied (the doppleganger's too).
    void setAttribute(float amount, unsigned char attribute) override;
    void addAttribute(float amount, unsigned char attribute) override;
    void multiplyAttribute(float amount, unsigned char attribute) override;
    // Slot 5 (0x88fdc0): the part of a player's copy a saved game keeps; slot
    // 6 (0x88f7f0): the whole master.
    Result small_save(Stream *outfile) override;
    Result save(Stream *stream) override;

    Result load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds); // 0x88f9b0
    // 0x88f3a0: a player's copy read back from a saved game, its own reading
    // (small_load) when `load` is set.
    RGE_Master_Animated_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                               MasterSounds *sounds, int load);
    Result small_load(Stream *stream, RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                      MasterSounds *sounds); // 0x88fb80

    float m_speed;                              // +0xe4
};

// The objects left in an object's place when it dies (master type 25).
// 0xe8 bytes. Slot 24 is its own.
class RGE_Master_Doppleganger_Object : public RGE_Master_Animated_Object {
public:
    // 0x893350: the animated object's part, then its own (0x893970).
    RGE_Master_Doppleganger_Object(Result *result, Stream *stream, MasterSprites *sprites, MasterSounds *sounds,
                                   int load);
    // 0x893260: read from the data's text form when `load` is set (a derived
    // class passes 0 and reads it all itself).
    RGE_Master_Doppleganger_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id, int load);
    // 0x893c60: the animated object's line, then type 25, recyclable (fscanf); 1.
    int loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id);
    // 0x8932e0: a copy of another (copyFrom when `copyMembers`).
    RGE_Master_Doppleganger_Object(RGE_Master_Doppleganger_Object *other, int copyMembers);
    ~RGE_Master_Doppleganger_Object() override;             // slot 0, 0x893640 (0x8935f0)
    void upgradeTo(RGE_Master_Static_Object *newMaster) override; // slot 1, 0x893670
    // Slot 5 (0x893cb0): the part of a player's copy a saved game keeps.
    Result small_save(Stream *outfile) override;
    // Slot 6 (0x893820): the whole master, the animated object's part.
    Result save(Stream *stream) override;
    // Slot 8 (0x893680): a copy of the master.
    RGE_Master_Static_Object *copy() override;
    // Slot 24 (0x893710): a doppleganger of an object, of the class kept for
    // using again when the master is recyclable, else a new one.
    virtual RGE_Static_Object *make_new_doppleganger(WorldPlayerBase *owner, float x, float y, float z,
                                                     RGE_Static_Object *original);

    // 0x893c90: the animated object's members copied, then type 25 and
    // fog visibility 3; 1.
    int copyFrom(RGE_Master_Doppleganger_Object *other);
    Result load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds); // 0x893970
    // 0x8934a0: a player's copy read back from a saved game, its own reading
    // (small_load) when `load` is set.
    RGE_Master_Doppleganger_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                                   MasterSounds *sounds, int load);
    Result small_load(Stream *stream, RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                      MasterSounds *sounds); // 0x893ae0
};

// The objects that move (master type 30). 0x118 bytes.
class RGE_Master_Moving_Object : public RGE_Master_Animated_Object {
public:
    // 0x895140: the animated object's part; five members set to their
    // defaults; then its own part (0x895e40).
    RGE_Master_Moving_Object(Result *result, Stream *stream, MasterSprites *sprites, MasterSounds *sounds,
                             int load);
    // 0x894ff0: read from the data's text form when `load` is set (a derived
    // class passes 0 and reads it all itself).
    RGE_Master_Moving_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id, int load);
    // 0x896770: the animated object's line, then the sprites, the rotation and the tracking (fscanf); 1.
    int loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id);
    ~RGE_Master_Moving_Object() override;                   // slot 0, 0x895490 (0x895440)
    void upgradeTo(RGE_Master_Static_Object *newMaster) override; // slot 1, 0x8954d0
    // 0x8950a0: a copy of another master (the player's own copy, slot 8).
    RGE_Master_Moving_Object(RGE_Master_Moving_Object *other, int copyMembers);
    // Not reconstructed yet: the copy of another master's members (the
    // base's included).
    int copyFrom(RGE_Master_Moving_Object *other);                  // 0x896990
    // Slot 7 (0x8955f0): a new object of the master (one of the class kept for using again when
    // the master is recyclable); slot 8 (0x895560): a copy
    // of the master.
    RGE_Static_Object *make_new_obj(WorldPlayerBase *owner, float x, float y, float z) override;
    RGE_Master_Static_Object *copy() override;
    // Slots 2-4 (0x895710, 0x895740, 0x895780): an attribute set, raised or
    // multiplied.
    void setAttribute(float amount, unsigned char attribute) override;
    void addAttribute(float amount, unsigned char attribute) override;
    void multiplyAttribute(float amount, unsigned char attribute) override;
    // Slot 5 (0x896a50): the part of a player's copy a saved game keeps; slot
    // 6 (0x8957c0): the whole master.
    Result small_save(Stream *outfile) override;
    Result save(Stream *stream) override;
    // Slot 20 (0x895da0): the turning from the rotation speed, by the
    // walking sprite's angles; slot 23 (0x895cc0): the turning speed and
    // the time of a whole turn.
    int setTurningFromRotationSpeed() override;
    // Slot 21 (0x895d20): the turn's values and the yaw's limit set.
    int setTurnRadius(float turn, float turnTime) override;
    void setStationaryYawRevolutionTime(float turnSpeed) override;
    // Slot 15 (0x895700): its speed (+0xe4), the argument not read.
    float getSpeed(int unk) override;
    // Slots 16 to 19 and 22 (0x8954c0, 0x895550, 0x88dbd0, 0x88dbe0,
    // 0x88db70): the largest float and its negative for the acceleration
    // and the deceleration, the turn's +0x104 and +0x108, the yaw's
    // limit +0x10c.
    float getAcceleration(int terrain) override;
    float getDeceleration(int terrain) override;
    float getTurnRadius() override;
    float getTurnRadiusSpeed() override;
    float getMaxYawPerSecondMoving() override;

    Result load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds); // 0x895e40
    // 0x8952c0: a player's copy read back from a saved game, its own reading
    // (small_load) when `load` is set.
    RGE_Master_Moving_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                             MasterSounds *sounds, int load);
    Result small_load(Stream *stream, RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                      MasterSounds *sounds); // 0x8964f0

    RGE_Sprite *m_walkingSprite;                // +0xe8
    RGE_Sprite *m_runningSprite;                // +0xec
    float m_rotationSpeed;                      // +0xf0
    unsigned char m_sizeClass;                     // +0xf4
    short m_trackingObjectId;                   // +0xf6
    unsigned char m_trackingMode;               // +0xf8
    float m_trackingDensity;                    // +0xfc
    unsigned char m_moveAlgorithm;                    // +0x100
    // From version 10.28 (the defaults before): the turn's radius and
    // speed, and the yaw's limits.
    float m_turnRadius;                            // +0x104, 0
    float m_turnRadiusSpeed;                            // +0x108, FLT_MAX
    float m_maxYawPerSecondMoving;                            // +0x10c, FLT_MAX
    float m_stationaryYawRevolutionTime;                            // +0x110, 0
    float m_maxYawPerSecondStationary;                            // +0x114, FLT_MAX
};

// The objects that act: work, gather, build (master type 40). 0x13c bytes.
// Slot 24 is its own.
class RGE_Master_Action_Object : public RGE_Master_Moving_Object {
public:
    // 0x88d6f0: the moving object's part, then its own (0x88e3b0).
    RGE_Master_Action_Object(Result *result, Stream *stream, MasterSprites *sprites, MasterSounds *sounds,
                             int load);
    // 0x88d600: read from the data's text form when `load` is set (a derived
    // class passes 0 and reads it all itself).
    RGE_Master_Action_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id, int load);
    // 0x88ec60: the moving object's line, then its own, its tasks the world's list (fscanf); 1.
    int loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id);
    ~RGE_Master_Action_Object() override;                   // slot 0, 0x88d9e0 (0x88d990)
    void upgradeTo(RGE_Master_Static_Object *newMaster) override; // slot 1, 0x88da60
    // 0x88d680: a copy of another master (the player's own copy, slot 8).
    RGE_Master_Action_Object(RGE_Master_Action_Object *other, int copyMembers);
    // Not reconstructed yet: the copy of another master's members (the
    // base's included).
    int copyFrom(RGE_Master_Action_Object *other);                  // 0x88eea0
    // Slot 7 (0x88dcb0): a new object of the master (one of the class kept for using again when
    // the master is recyclable); slot 8 (0x88dc20): a copy
    // of the master.
    RGE_Static_Object *make_new_obj(WorldPlayerBase *owner, float x, float y, float z) override;
    RGE_Master_Static_Object *copy() override;
    // Slots 2-4 (0x88ddc0, 0x88de10, 0x88de90): an attribute set, raised or
    // multiplied.
    void setAttribute(float amount, unsigned char attribute) override;
    void addAttribute(float amount, unsigned char attribute) override;
    void multiplyAttribute(float amount, unsigned char attribute) override;
    // Slot 5 (0x88ef40): the part of a player's copy a saved game keeps; slot
    // 6 (0x88dfb0): the whole master.
    Result small_save(Stream *outfile) override;
    Result save(Stream *stream) override;
    // Slot 12 (0x88df10): its attack sound played (mode 1) for the player's
    // civilization and culture (-1 and -1 for none), when it has one.
    void playCommandSound(WorldPlayerBase *player) override;
    // Slot 13 (0x88df60): its move sound, the same way.
    void playMoveSound(WorldPlayerBase *player) override;
    // Slot 24: a new list of tasks of the class's.
    virtual RGE_Task_List *createTaskList();

    Result load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds); // 0x88e3b0
    // 0x88d840: a player's copy read back from a saved game, its own reading
    // (small_load) when `load` is set.
    RGE_Master_Action_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                             MasterSounds *sounds, int load);
    Result small_load(Stream *stream, RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                      MasterSounds *sounds); // 0x88e960
    // 0x88da10: the work value of its task of action 150.
    void setTaskWorkValue(float value);
    // 0x88db80: its first task of an action type, NULL for none (or -1).
    RGE_Task *getTaskByAction(int action);
    // 0x88dbf0: its task of a number, NULL out of range.
    RGE_Task *getTask(short id);

    RGE_Task_List *m_tasks;                     // +0x118, the world's list of the kind's number
    short m_defaultTaskId;                      // +0x11c
    float m_searchRadius;                       // +0x120
    float m_workRate;                           // +0x124
    short m_dropSite[2];                        // +0x128
    unsigned char m_taskSwapGroup;              // +0x12c
    RGE_Sound *m_attackSound;                   // +0x130
    RGE_Sound *m_moveSound;                     // +0x134
    unsigned char m_runPattern;                 // +0x138
};

// An attack or an armor of a class: its amount. 4 bytes.
struct RGE_Armor_Attack {
    short type;     // +0x0, the class
    short amount;   // +0x2
};

// The objects that fight (master type 50). 0x18c bytes.
class RGE_Master_Combat_Object : public RGE_Master_Action_Object {
public:
    // 0x890070: the action object's part, then its own (0x891640).
    RGE_Master_Combat_Object(Result *result, Stream *stream, MasterSprites *sprites, MasterSounds *sounds,
                             int load);
    // 0x88ff80: read from the data's text form when `load` is set (a derived
    // class passes 0 and reads it all itself).
    RGE_Master_Combat_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id, int load);
    // 0x8927e0: the acting object's line, the armors and attacks, what the interface shows (fscanf); 1.
    int loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id);
    ~RGE_Master_Combat_Object() override;                   // slot 0, 0x8903a0 (0x890310)
    void upgradeTo(RGE_Master_Static_Object *newMaster) override; // slot 1, 0x8904b0
    // 0x890000: a copy of another master (the player's own copy, slot 8).
    RGE_Master_Combat_Object(RGE_Master_Combat_Object *other, int copyMembers);
    // Not reconstructed yet: the copy of another master's members (the
    // base's included).
    int copyFrom(RGE_Master_Combat_Object *other);                  // 0x892b80
    // Slot 7 (0x890740): a new object of the master (one of the class kept for using again when
    // the master is recyclable); slot 8 (0x8906b0): a copy
    // of the master.
    RGE_Static_Object *make_new_obj(WorldPlayerBase *owner, float x, float y, float z) override;
    RGE_Master_Static_Object *copy() override;
    // Slots 2-4 (0x890850, 0x8909b0, 0x890bb0): an attribute set, raised or
    // multiplied.
    void setAttribute(float amount, unsigned char attribute) override;
    void addAttribute(float amount, unsigned char attribute) override;
    void multiplyAttribute(float amount, unsigned char attribute) override;
    // Slot 5 (0x892d60): the part of a player's copy a saved game keeps; slot
    // 6 (0x890e50): the whole master.
    Result small_save(Stream *outfile) override;
    Result save(Stream *stream) override;
    // Slot 11, 0x8903d0: each of the attacker's attacks less this kind's
    // armour of the attack's class (its base armour without one), the
    // positive ones summed; at least 1.
    int attackDamage(RGE_Master_Combat_Object *attacker) override;

    Result load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds); // 0x891640
    // 0x8901c0: a player's copy read back from a saved game, its own reading
    // (small_load) when `load` is set.
    RGE_Master_Combat_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                             MasterSounds *sounds, int load);
    Result small_load(Stream *stream, RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                      MasterSounds *sounds); // 0x892120

    RGE_Sprite *m_attackSprite;                 // +0x13c
    short m_baseArmor;                          // +0x140 (a byte before version 11.52)
    short m_armorCount;                         // +0x142
    RGE_Armor_Attack *m_armors;                 // +0x144, calloc'd
    short m_attackCount;                        // +0x148
    RGE_Armor_Attack *m_attacks;                // +0x14c, calloc'd
    short m_defenseTerrainBonus;                // +0x150
    float m_maxRange;                           // +0x154
    float m_blastWidth;                         // +0x158
    unsigned char m_blastAttackLevel;           // +0x15c
    float m_reloadTime;                         // +0x160
    short m_projectileId;                       // +0x164
    short m_accuracyPercent;                    // +0x166
    unsigned char m_breakOffCombat;             // +0x168
    short m_frameDelay;                         // +0x16a
    float m_graphicDisplacement[3];             // +0x16c
    float m_minRange;                           // +0x178
    // What the interface shows: computed from the fields above before
    // version 7.01, read after.
    short m_displayedArmor;                     // +0x17c
    short m_displayedAttack;                    // +0x17e
    float m_displayedRange;                     // +0x180
    float m_displayedReloadTime;                // +0x184
    float m_accuracyDispersion;                 // +0x188 (from version 10.36)
};

// The projectiles (master type 60). 0x198 bytes.
class RGE_Master_Missile_Object : public RGE_Master_Combat_Object {
public:
    // 0x893ef0: the combat object's part, then its own (0x8947c0).
    RGE_Master_Missile_Object(Result *result, Stream *stream, MasterSprites *sprites, MasterSounds *sounds,
                              int load);
    // 0x893e00: read from the data's text form when `load` is set (a derived
    // class passes 0 and reads it all itself).
    RGE_Master_Missile_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id, int load);
    // 0x894d10: the combat object's line, recyclable, then the projectile's (fscanf); 1.
    int loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id);
    ~RGE_Master_Missile_Object() override;                  // slot 0, 0x8941e0 (0x894190)
    void upgradeTo(RGE_Master_Static_Object *newMaster) override; // slot 1, 0x894210
    // 0x893e80: a copy of another master (the player's own copy, slot 8).
    RGE_Master_Missile_Object(RGE_Master_Missile_Object *other, int copyMembers);
    // Not reconstructed yet: the copy of another master's members (the
    // base's included).
    int copyFrom(RGE_Master_Missile_Object *other);                  // 0x894dc0
    // Slot 7 (0x894310): a new object of the master (one of the class kept for using again when
    // the master is recyclable); slot 8 (0x894280): a copy
    // of the master.
    RGE_Static_Object *make_new_obj(WorldPlayerBase *owner, float x, float y, float z) override;
    RGE_Master_Static_Object *copy() override;
    // Slots 2-4 (0x894420, 0x894450, 0x894480): an attribute set, raised or
    // multiplied.
    void setAttribute(float amount, unsigned char attribute) override;
    void addAttribute(float amount, unsigned char attribute) override;
    void multiplyAttribute(float amount, unsigned char attribute) override;
    // Slot 5 (0x894e30): the part of a player's copy a saved game keeps; slot
    // 6 (0x8944b0): the whole master.
    Result small_save(Stream *outfile) override;
    Result save(Stream *stream) override;

    Result load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds); // 0x8947c0
    // 0x894040: a player's copy read back from a saved game, its own reading
    // (small_load) when `load` is set.
    RGE_Master_Missile_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                              MasterSounds *sounds, int load);
    Result small_load(Stream *stream, RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                      MasterSounds *sounds); // 0x894ae0

    unsigned char m_projectileType;             // +0x18c
    unsigned char m_smartMode;                  // +0x18d
    unsigned char m_hitMode;                    // +0x18e
    unsigned char m_vanishMode;                 // +0x18f
    unsigned char m_areaEffectSpecials;         // +0x190
    float m_projectileArc;                      // +0x194
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RGE_Master_Animated_Object) == 0xe8, "");
static_assert(sizeof(RGE_Master_Doppleganger_Object) == 0xe8, "");
static_assert(offsetof(RGE_Master_Moving_Object, m_rotationSpeed) == 0xf0, "");
static_assert(offsetof(RGE_Master_Moving_Object, m_moveAlgorithm) == 0x100, "");
static_assert(offsetof(RGE_Master_Moving_Object, m_turnRadius) == 0x104, "");
static_assert(sizeof(RGE_Master_Moving_Object) == 0x118, "");
static_assert(offsetof(RGE_Master_Action_Object, m_tasks) == 0x118, "");
static_assert(offsetof(RGE_Master_Action_Object, m_attackSound) == 0x130, "");
static_assert(sizeof(RGE_Master_Action_Object) == 0x13c, "");
static_assert(offsetof(RGE_Master_Combat_Object, m_armors) == 0x144, "");
static_assert(offsetof(RGE_Master_Combat_Object, m_attacks) == 0x14c, "");
static_assert(offsetof(RGE_Master_Combat_Object, m_blastAttackLevel) == 0x15c, "");
static_assert(offsetof(RGE_Master_Combat_Object, m_displayedArmor) == 0x17c, "");
static_assert(offsetof(RGE_Master_Combat_Object, m_accuracyDispersion) == 0x188, "");
static_assert(sizeof(RGE_Master_Combat_Object) == 0x18c, "");
static_assert(sizeof(RGE_Master_Missile_Object) == 0x198, "");
#endif
