// taiuaimd.h: the game's unit AIs, one class per kind of unit, each derived
// from UnitAIModule (unitaimodule.h). TRIBE_Combat_Object's slot 227
// (0x8c6ad0) makes the one for an object by its master's class and number.
//
// Original path: game/ai/taiuaimd.cpp by the source anchors of its code
// (0x539510 and on); the header's name is assumed. The class names are from
// RTTI; their order here is their virtual tables' (0x9be520 to 0x9bf15c).
// Every class keeps, in UnitAIModule's +0x168, the classes of objects it
// deals with. Partly reconstructed: the constructors (0x5361d0 to 0x537c60,
// in the order of the classes' names), the idles (slot 56), slots 53 and
// 57, the notifications (slot 55), the monk's slots 59 and 60, the
// villager's 41 and 59, the siege weapon's 41 and 50, the slots 10, 16,
// 19, 20, 22, 48 and 49 the classes override; the slots each overrides
// are declared, each with as many arguments as its return pops.

#pragma once

#include "game/ai/unitaimodule.h"

// A hunted animal (master class 9 or 0x3b): the virtual table 0x9be520,
// 0x1b4 bytes.
class TribeHuntedAnimalUnitAIModule : public UnitAIModule {
public:
    // 0x536b10 (TRIBE_Combat_Object slot 227 makes it with room for 10).
    TribeHuntedAnimalUnitAIModule(RGE_Static_Object *object, int room);
    // The compiler's destructor, implicit: its scalar deleting destructor
    // (0x537e20) is shared by the classes of this size.
    int processNotify(UnitAINotifyEvent *notify, unsigned int time) override; // slot 55, 0x53b640
    int processIdle(int mayResumeOrder) override;                                 // slot 56, 0x5397a0

    float m_originX;                                                    // +0x1a8, the object's place when made
    float m_originY;                                                    // +0x1ac
    float m_originZ;                                                    // +0x1b0
};

// An animal that fights back (class 10, masters 0x30, 0x336, 0x3a8, 0x473):
// the virtual table 0x9be610, 0x1b4 bytes.
class TribeElephantUnitAIModule : public UnitAIModule {
public:
    // 0x536950 (TRIBE_Combat_Object slot 227 makes it with room for 10).
    TribeElephantUnitAIModule(RGE_Static_Object *object, int room);
    // The compiler's destructor, implicit: its scalar deleting destructor
    // (0x537e20) is shared by the classes of this size.
    int processNotify(UnitAINotifyEvent *notify, unsigned int time) override; // slot 55, 0x53b1c0
    int processIdle(int mayResumeOrder) override;                                 // slot 56, 0x539510

    float m_originX;                                                    // +0x1a8, the object's place when made
    float m_originY;                                                    // +0x1ac
    float m_originZ;                                                    // +0x1b0
};

// A predator (class 10, the other masters): the virtual table 0x9be700,
// 0x1ac bytes.
class TribeLionUnitAIModule : public UnitAIModule {
public:
    // 0x536d40 (TRIBE_Combat_Object slot 227 makes it with room for 10).
    TribeLionUnitAIModule(RGE_Static_Object *object, int room);
    // The compiler's destructor, implicit: its scalar deleting destructor
    // (0x537dc0) is shared by the classes of this size.
    int canAttack(RGE_Static_Object *object) override;                 // slot 19, 0x538310
    int canAttackNeutralClass(int unk1) override;                                    // slot 20, 0x538b50
    int processNotify(UnitAINotifyEvent *notify, unsigned int time) override; // slot 55, 0x53b6f0
    int processIdle(int mayResumeOrder) override;                                 // slot 56, 0x539ca0

    int unk_0x1a8;                                                      // +0x1a8, 0
};

// A villager (class 4): the virtual table 0x9be7f0, 0x1ac bytes.
class TribeCivilianUnitAIModule : public UnitAIModule {
public:
    // 0x5366c0 (TRIBE_Combat_Object slot 227 makes it with room for 10).
    TribeCivilianUnitAIModule(RGE_Static_Object *object, int room);
    // The compiler's destructor, implicit: its scalar deleting destructor
    // (0x537dc0) is shared by the classes of this size.
    int canResumeOrder(int unk1) override;                                    // slot 10, 0x53c4d0
    int canAttack(RGE_Static_Object *object) override;                 // slot 19, 0x5382e0
    int canAttackNeutralClass(int unk1) override { return 0; }                       // slot 20, 0x431a20 (folded)
    int attack(int target, int unk) override;                         // slot 22, 0x537e80
    int runAwayFromAttackers(int unk, int attacker) override;           // slot 41, 0x53c530
    int getResourceKind(int objectClass) override;                             // slot 48, 0x5392c0
    int processNotify(UnitAINotifyEvent *notify, unsigned int time) override; // slot 55, 0x53a8f0
    int processIdle(int unk1) override { return 5; } // slot 56, 0x539500 (folded)
    int maintainOrder() override;                                            // slot 57, 0x53a430
    // Slot 59: action 0x278 on an object (its number) with a flag (0
    // keeps one under way); 1 when its object took it.
    virtual int shepherd(int target, int unk);                          // slot 59, 0x53c5d0

    int m_attackTimeout;                                                      // +0x1a8, 4500
};

// A monk (classes 0x12, 0x2b, 0x35): the virtual table 0x9be8e4, 0x1a8
// bytes.
class TribePriestUnitAIModule : public UnitAIModule {
public:
    // 0x536ed0 (TRIBE_Combat_Object slot 227 makes it with room for 10).
    TribePriestUnitAIModule(RGE_Static_Object *object, int room);
    // The compiler's destructor, implicit: its scalar deleting destructor
    // (0x537d60) is shared by the classes of this size.
    int canResumeOrder(int unk1) override;                                    // slot 10, 0x53c500
    int canAttack(RGE_Static_Object *object) override;                 // slot 19, 0x538390
    int canAttackNeutralClass(int unk1) override;                                    // slot 20, 0x538bb0
    int attack(int target, int unk) override;                         // slot 22, 0x537ee0
    int canConvert(int object, int unk) override;                         // slot 49, 0x538ca0
    int processNotify(UnitAINotifyEvent *notify, unsigned int time) override; // slot 55, 0x53b7e0
    int processIdle(int mayResumeOrder) override;                                 // slot 56, 0x539e70
    int maintainOrder() override;                                            // slot 57, 0x53a4b0
    // Slot 59: a unit to heal found within a range (NULL for none: -1),
    // with a flag (0 keeps it within 5 tiles); its number, -1 for none.
    virtual int findUnitToHeal(int unk, float *range);                        // slot 59, 0x5380d0
    // Slot 60: an enemy's unit to convert, its distance into the float
    // (NULL for nowhere); its number, -1 for none.
    virtual int findUnitToConvert(float *range);                                 // slot 60, 0x537f50
};

// A trade unit (classes 2 and 0x13): the virtual table 0x9be9dc, 0x1a8
// bytes.
class TribeTradeShipUnitAIModule : public UnitAIModule {
public:
    // 0x537b20 (TRIBE_Combat_Object slot 227 makes it with room for 10).
    TribeTradeShipUnitAIModule(RGE_Static_Object *object, int room);
    // The compiler's destructor, implicit: its scalar deleting destructor
    // (0x537d60) is shared by the classes of this size.
    int processNotify(UnitAINotifyEvent *notify, unsigned int time) override; // slot 55, 0x53c050
    int processIdle(int mayResumeOrder) override;                                 // slot 56, 0x539670
};

// A transport ship (class 0x14): the virtual table 0x9beacc, 0x1a8 bytes.
class TribeTransportShipUnitAIModule : public UnitAIModule {
public:
    // 0x537c60 (TRIBE_Combat_Object slot 227 makes it with room for 10).
    TribeTransportShipUnitAIModule(RGE_Static_Object *object, int room);
    // The compiler's destructor, implicit: its scalar deleting destructor
    // (0x537d60) is shared by the classes of this size.
    int processNotify(UnitAINotifyEvent *notify, unsigned int time) override; // slot 55, 0x53c360
    int processIdle(int mayResumeOrder) override;                                 // slot 56, 0x53a3d0
};

// A fishing ship (class 0x15): the virtual table 0x9bebbc, 0x1a8 bytes.
class TribeFishingShipUnitAIModule : public UnitAIModule {
public:
    // 0x5369e0 (TRIBE_Combat_Object slot 227 makes it with room for 10).
    TribeFishingShipUnitAIModule(RGE_Static_Object *object, int room);
    // The compiler's destructor, implicit: its scalar deleting destructor
    // (0x537d60) is shared by the classes of this size.
    int vfunc_9(int objectClass) override;                              // slot 9, 0x539440
    int findResource(int kind, int target, int maxValue, int *distance) override;  // slot 16, 0x538f10
    int getResourceKind(int objectClass) override;                             // slot 48, 0x539350
    int processNotify(UnitAINotifyEvent *notify, unsigned int time) override; // slot 55, 0x53b2a0
    int processIdle(int unk1) override;                                 // slot 56, 0x539670
};

// A soldier (the classes no other module takes): the virtual table 0x9becac,
// 0x1a8 bytes.
class TribeSoldierUnitAIModule : public UnitAIModule {
public:
    // 0x537480 (TRIBE_Combat_Object slot 227 makes it with room for 10).
    TribeSoldierUnitAIModule(RGE_Static_Object *object, int room);
    // The compiler's destructor, implicit: its scalar deleting destructor
    // (0x537d60) is shared by the classes of this size.
    int canAttack(RGE_Static_Object *object) override;                 // slot 19, 0x5386c0
    int canAttackNeutralClass(int unk1) override;                                    // slot 20, 0x538c50
    int findAlertModeObject() override;                                            // slot 53, 0x539380
    int processNotify(UnitAINotifyEvent *notify, unsigned int time) override; // slot 55, 0x53bcb0
    int processIdle(int mayResumeOrder) override;                                 // slot 56, 0x53a0c0
};

// An artifact (class 1): the virtual table 0x9bed9c, 0x1a8 bytes.
class TribeArtifactUnitAIModule : public UnitAIModule {
public:
    // 0x5361d0 (TRIBE_Combat_Object slot 227 makes it with room for 5).
    TribeArtifactUnitAIModule(RGE_Static_Object *object, int room);
    // The compiler's destructor, implicit: its scalar deleting destructor
    // (0x537d60) is shared by the classes of this size.
    int processNotify(UnitAINotifyEvent *notify, unsigned int time) override; // slot 55, 0x53a4e0
    int processIdle(int mayResumeOrder) override;                                 // slot 56, 0x5394a0
    int maintainOrder() override;                                            // slot 57, 0x53a3f0
};

// A building that shoots (classes 3, 0x1b, 0x27, 0x31, 0x33, 0x34, 0x3c with
// a second projectile, or 0x34): the virtual table 0x9bee8c, 0x1a8 bytes.
class TribeTowerUnitAIModule : public UnitAIModule {
public:
    // 0x537860 (TRIBE_Combat_Object slot 227 makes it with room for 10).
    TribeTowerUnitAIModule(RGE_Static_Object *object, int room);
    // The compiler's destructor, implicit: its scalar deleting destructor
    // (0x537d60) is shared by the classes of this size.
    int canAttack(RGE_Static_Object *object) override;                 // slot 19, 0x538a70
    int canAttackNeutralClass(int unk1) override;                                    // slot 20, 0x538c50
    int processNotify(UnitAINotifyEvent *notify, unsigned int time) override; // slot 55, 0x53bfa0
};

// A siege weapon (classes 0x33, 0x36 and some masters): the virtual table
// 0x9bef7c, 0x1a8 bytes.
class TribeSiegeUnitAIModule : public UnitAIModule {
public:
    // 0x537180 (TRIBE_Combat_Object slot 227 makes it with room for 10).
    TribeSiegeUnitAIModule(RGE_Static_Object *object, int room);
    // The compiler's destructor, implicit: its scalar deleting destructor
    // (0x537d60) is shared by the classes of this size.
    int canAttack(RGE_Static_Object *object) override;                 // slot 19, 0x5383c0
    int canAttackNeutralClass(int unk1) override;                                    // slot 20, 0x538c00
    int runAwayFromAttackers(int unk, int attacker) override;           // slot 41, 0x53c540
    void setState(unsigned char state) override;                        // slot 50, 0x53c590
    int processNotify(UnitAINotifyEvent *notify, unsigned int time) override; // slot 55, 0x53ba90
};

// Another building (the classes of the towers without a second projectile):
// the virtual table 0x9bf06c, 0x1a8 bytes.
class TribeBuildingUnitAIModule : public UnitAIModule {
public:
    // 0x536420 (TRIBE_Combat_Object slot 227 makes it with room for 10).
    TribeBuildingUnitAIModule(RGE_Static_Object *object, int room);
    // The compiler's destructor, implicit: its scalar deleting destructor
    // (0x537d60) is shared by the classes of this size.
    int canAttack(RGE_Static_Object *object) override { return 0; } // slot 19, 0x431a20 (folded)
    int canAttackNeutralClass(int unk1) override { return 0; }                       // slot 20, 0x431a20 (folded)
    int processNotify(UnitAINotifyEvent *notify, unsigned int time) override; // slot 55, 0x53a680
    int processIdle(int unk1) override { return 5; } // slot 56, 0x539500 (folded)
};

// A siege tower (master 0x451): the virtual table 0x9bf15c, 0x1a8 bytes.
class TribeSiegeTowerUnitAIModule : public UnitAIModule {
public:
    // 0x5370e0 (TRIBE_Combat_Object slot 227 makes it with room for 10).
    TribeSiegeTowerUnitAIModule(RGE_Static_Object *object, int room);
    // The compiler's destructor, implicit: its scalar deleting destructor
    // (0x537d60) is shared by the classes of this size.
    int processNotify(UnitAINotifyEvent *notify, unsigned int time) override; // slot 55, 0x53b920
    int processIdle(int unk1) override { return 5; } // slot 56, 0x539500 (folded)
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(TribeHuntedAnimalUnitAIModule) == 0x1b4, "");
static_assert(sizeof(TribeElephantUnitAIModule) == 0x1b4, "");
static_assert(sizeof(TribeLionUnitAIModule) == 0x1ac, "");
static_assert(sizeof(TribeCivilianUnitAIModule) == 0x1ac, "");
static_assert(sizeof(TribePriestUnitAIModule) == 0x1a8, "");
static_assert(sizeof(TribeTradeShipUnitAIModule) == 0x1a8, "");
static_assert(sizeof(TribeTransportShipUnitAIModule) == 0x1a8, "");
static_assert(sizeof(TribeFishingShipUnitAIModule) == 0x1a8, "");
static_assert(sizeof(TribeSoldierUnitAIModule) == 0x1a8, "");
static_assert(sizeof(TribeArtifactUnitAIModule) == 0x1a8, "");
static_assert(sizeof(TribeTowerUnitAIModule) == 0x1a8, "");
static_assert(sizeof(TribeSiegeUnitAIModule) == 0x1a8, "");
static_assert(sizeof(TribeBuildingUnitAIModule) == 0x1a8, "");
static_assert(sizeof(TribeSiegeTowerUnitAIModule) == 0x1a8, "");
#endif
