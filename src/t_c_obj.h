// t_c_obj.h: TRIBE_Combat_Object (by RTTI; 0x1e0 bytes, derived from
// RGE_Combat_Object). Declared with every slot it overrides or adds, in
// order, with the number of their arguments from their `ret` (the virtual
// table at 0x9eb5d0); its members are not laid out yet.
//
// Original path: t_c_obj.cpp, which the code passes
// (analysis/source_anchors.tsv). Partly reconstructed: the constructor
// from a master (0x8c2e10, which the master's make_new_obj calls), the
// destructor and the set-up (slot 228); the members are laid out from them.
// The constructor from a stream (0x8c2c10) and the load (slot 143).

#pragma once

#include <stddef.h>

#include "comb_obj.h"

class TRIBE_Master_Combat_Object;
class RGE_Map;
class WorldPlayer;

class TRIBE_Combat_Object : public RGE_Combat_Object {
public:
    // 0x8c2e10: the combat object's part, its own members' defaults, then
    // set up (init, slot 228) when `setUp` is set.
    TRIBE_Combat_Object(TRIBE_Master_Combat_Object *master, WorldPlayerBase *owner, float x, float y, float z,
                        int setUp);
    // 0x8c2c10: the combat object's part made empty (its constructor from
    // a stream without the load), its own members' defaults, the whole read
    // (slot 143) when asked to; then a class 13 object with its own copy of
    // its master takes its speed from its owner's master.
    TRIBE_Combat_Object(Result *result, Stream *stream, class BaseWorld *world, int load);
    ~TRIBE_Combat_Object() override;                           // slot 0, 0x8c2f50 (0x8c2fc0 deleting)
    unsigned char update() override;                                    // slot 9, 0x8ca610
    Result save(Stream *stream) override;                               // slot 12, 0x8c80c0
    void new_sprite(RGE_Sprite *sprite) override;                       // slot 17, 0x8c7510
    void changeOwner(WorldPlayerBase *owner) override;              // slot 20, 0x8c47e0
    void modifyAttribute(float amount, unsigned char attribute) override;      // slot 21, 0x8c7070
    void modifyAttributeDelta(float amount, unsigned char attribute) override;   // slot 22, 0x8c70a0
    void modifyAttributePercent(float amount, unsigned char attribute) override;   // slot 23, 0x8c70e0
    void changeMaster(RGE_Master_Static_Object *master) override;           // slot 24, 0x8ca3a0
    void upgradeTo(RGE_Master_Static_Object *master) override;          // slot 25, 0x8c4d20
    void set_object_state(int) override;                                        // slot 26, 0x8c8af0
    void kill() override;                                           // slot 30, 0x8c56a0
    void takeDamage(int count, RGE_Armor_Attack *attacks, float factor, WorldPlayerBase *player,
                  RGE_Static_Object *attacker, int unk) override;          // slot 31, 0x8c4f90
    int healObject(int target, int unk) override;                         // slot 37, 0x8c6160
    unsigned char addHitPoints(float amount) override;                  // slot 38, 0x8c6090
    // Slot 39 (0x8c46d0): whether its player can pay half the share of
    // its hit points it has lost of one of its master.
    int canAffordRepair() override;
    void onRelationChanged(int player, unsigned char relation) override;         // slot 40, 0x8c7570
    char moveTo(RGE_Static_Object *target, float x, float y, float z) override; // slot 43, 0x8c74b0
    RGE_Static_Object *makeDeadObject() override;                       // slot 50, 0x8ca050
    // Slot 56 (0x8c7260): the static object's, with its own load (slot
    // 138) for the count it carries.
    bool hasRoomFor(RGE_Static_Object *object) override;
    void enterCarrier(RGE_Static_Object *carrier, char force) override;     // slot 57, 0x8c5c50
    // Slot 58 (0x8c5d90): out of its carrier (the carrier's slot 60);
    // once out, its load (slot 138) off a combat carrier's +0x1ac, a
    // building carrier told (slot 62) and +0x1a8 cleared; leaving a
    // ship with its own master, the bonus of the infantry and the like
    // taken back (0.05 speed, 10 off its attacks of class 11).
    void leaveCarrier() override;
    // Slots 59 (0x8c3250) and 60 (0x8c7a40): the static object's, with a
    // carried combat object's (type 70) share of the projectiles added
    // or taken off (at its own attack rate) and the master's garrison
    // sprite shown with the first carried and taken away with the last;
    // with none carried, the master's projectiles again.
    void addCarriedObject(RGE_Static_Object *object) override;
    void removeCarriedObject(RGE_Static_Object *object) override;
    float getAttackFactor(RGE_Static_Object *target) override;                // slot 68, 0x8c4140
    // Slot 71 (0x8c7050): none while a monk converts it.
    float getSpeed() override;
    char vfunc_86(int masterId) override;                               // slot 86, 0x8c7010
    // Slot 87 (0x8c79b0): 0 for the classes 9, 10 and 0x3a (other than
    // missiles, type 60) unless the number is 4; else 1.
    char vfunc_87(int kind) override;
    char vfunc_88() override;                                           // slot 88, 0x8caac0
    int attackObject(int target, int unk) override;                         // slot 95, 0x8c3d60
    int moveToPlace(float x, float y, float z, float range, int restart, int walk) override; // slot 96, 0x8c7390
    int moveToObject(int target, int unk) override;                         // slot 98, 0x8c72a0
    int huntObject(int target, int unk) override;                        // slot 100, 0x8c6920
    int convertObject(int target, int unk) override;                        // slot 102, 0x8c4b70
    int repairObject(int target, int unk) override;                        // slot 103, 0x8c7b50
    int buildObject(int target, int unk) override;                        // slot 104, 0x8c3f90
    int tradeWithObject(int target, int unk) override;                        // slot 105, 0x8ca1f0
    int getCarriedCount() override;                                           // slot 138, 0x8c5ed0
    int addConverter() override;                                        // slot 139, 0x8c7040
    int removeConverter() override;                                     // slot 140, 0x8ca5f0
    int converterCount() override;                                      // slot 141, 0x8bcd00
    // Slot 143 (0x8c9100): no unit AI and +0x1d8 cleared, the combat
    // object's load, its type (70) and its master's projectiles, then what
    // slot 12 wrote: its volley (from 9.07), its special graphic (from
    // 9.25), whether its master is its own copy and the copy (a kind byte:
    // 'F' a TRIBE combat master, 'P' a building's), its counters (none
    // before 9.06, five before 9.26), the attribute it shows (before 9.16
    // its owner's attribute 65 in thousandths), +0x1a8 (9.61), its
    // converters (9.65), +0x1ac (11.56), its unit AI (slot 227 makes it),
    // the town bell's (10.3, 11.71, 11.74), its heal time (10.42) and the
    // actions' counts (10.46, 11.69).
    Result load(Stream *stream, class BaseWorld *world) override;
    void startTaskFor(RGE_Static_Object *target, float x, float y, float z, int unk, short kind) override; // slot 198, 0x8cad80
    void notifyUnitAIOfAction(int actionType, RGE_Static_Object *target, float x, float y, float z) override; // slot 205, 0x8c88f0
    RGE_Action_List *createActionList() override;                              // slot 208, 0x8c4ed0
    unsigned char blastDamage(float x, float y, float z, RGE_Static_Object *attacker, RGE_Static_Object *spared,
                              RGE_Static_Object *target) override;     // slot 209, 0x8c3350
    // Slots 210 (0x8c3810) and 211 (0x8c3a20): the combat object's, with a
    // volley first for a master with a most of projectiles (+0x1b8): as
    // many as it has (+0x1cc, at most the most) less those shot already,
    // in bursts (of 1-3 with a spawning area, else 1; a ship's all at
    // once), each projectile but the combat object's own one scattered
    // over the spawning area (0x8caae0); the combat object's attack
    // follows only with the volley's first burst. Slot 211 first: the
    // masters 0x20f, 0x210, 0x450, 0x2c2 and 0x1b8 when dying (+0x4c 2)
    // only make the object 0x70 at their place and go (slot 30); a hit on
    // a player's object makes the object 0x70 at its place (its +0x48
    // doubled for class 0x36); without a projectile of any kind, the
    // combat object's (a melee hit).
    unsigned char launchAttackAtPlace(float x, float y, float z, RGE_Static_Object *attacker) override;
    unsigned char launchAttackOnObject(RGE_Static_Object *target, RGE_Static_Object *attacker) override;
    // Slot 212 (0x8c56d0): with the game's +0x5d8 set, the masters 0x7a
    // and 0x7b kill at once (the target's slot 30); a blast under 0.99 of
    // range hits round the place (slot 209, sparing the target), then the
    // target by its accuracy; else the combat object's, and a target of
    // the master 0x2a left at most 1 hit point dies (slot 36).
    unsigned char hitTarget(RGE_Static_Object *target, RGE_Static_Object *attacker, float x, float y, float z,
                            float factor) override;
    void getMeleeArmor(short *, short *) override;                          // slot 213, 0x8c5ef0
    virtual void removeByOwner();                                           // slot 220, 0x8c47b0
    // Slot 221: its pierce armour (its master's armour of class 3, else its
    // base armour) and the pierce armour it shows (its master's +0x1a4).
    virtual void getPierceArmor(short *armor, short *displayed);             // slot 221, 0x8c5f70
    virtual void setFrameFromHeldAmount();                                           // slot 222, 0x8c41d0
    // Slot 223: one tile on the way to a target (slot 224's walk): its
    // first gate or wall (class 0x22) other than `previous` whose facing's
    // side crosses the way counts it, once, up (the way's angle within one
    // of the facing's two ranges) or down; 0 when none does.
    virtual int countWallCrossing(RGE_Static_Object *target, int tileX, int tileY, float fromX, float fromY, float toX,
                          float toY, RGE_Map *map, RGE_Static_Object *previous, float *angle, int *count); // slot 223, 0x8c63d0
    // Slot 224: whether it attacks the target from above: higher than it,
    // or, on the level or lower, with more gates and walls on the way
    // counted up than down (slot 223 at each tile and its two sides).
    virtual int attacksFromAbove(RGE_Static_Object *target);                   // slot 224, 0x8c65e0
    // Slot 225: what it is doing (its task's number, and two more numbers).
    // Slot 225 (0x8cb0a0): what it is doing (the kind of its action) and
    // how far (two shorts); a byte written through the fourth for some.
    virtual int getCurrentActivity(short *task, short *itemId, short *percent, char *unk3, int unk4);
    // Slot 226 (0x8c6310): repaired by an amount of hit points (at most
    // up to its master's) paid by a player: for buildings, siege, ships
    // and the like (the classes 2, 0xd, 0x14-0x16, 0x33 and 0x35-0x37)
    // the share of half the master's cost, 2 when that cannot be paid;
    // then the static object's addHitPoints (slot 38).
    virtual unsigned char repair(float amount, WorldPlayer *payer, int unk);
    virtual void createUnitAI();                                           // slot 227, 0x8c6ad0
    // Slot 228 (0x8c9c20): sets it up as a new object of a master: the
    // combat object's set-up, then its own; returns 1. The building's slot
    // 231 does the same for a building.
    virtual int init(TRIBE_Master_Combat_Object *master, WorldPlayerBase *owner, float x, float y, float z);

    // 0x8c4510: whether a unit of a master (its number) of a player can
    // go into it (the scenario editor's placing on it; with `allowAlly`
    // an ally's, when the two are allies both ways): it must be ready
    // (state 2); a master with trait 1 takes a combat master that has a
    // garrison task for its class; else a building (its head building for
    // an annex) above a fifth of its hit points, with room, takes a combat
    // master with a garrison task for class 3 whose class its garrison type
    // allows (bit 0 for the classes 4 and 0x13, bit 1 for 0, 6, 0x2c-0x2e,
    // 0x32 and 0x38, bit 2 for 0xc, 0x17, 0x24, 0x2f and 0x39, bit 3 for
    // 0x12, 0x2a and 0x2b; none other), and has room for it (slot 56).
    int canHoldMaster(WorldPlayerBase *player, int masterId, int allowAlly);
    // 0x8c5610: an object with its own copy of its master (+0x1ca) goes back
    // to its owner's master of the same number, its hit points kept in the
    // same share of the master's (never more than the master's), and the
    // copy is deleted.
    void releaseOwnMaster();
    // 0x8c58a0 (the command Repair): the unit sent to repair an object,
    // made a repairer first (masters 0x9c and 0xde).
    void startRepair(RGE_Static_Object *target);
    // 0x8c5aa0 (the command Special): a special order on an object, by
    // kind; and, not reconstructed yet, the change into another master
    // (0x8ca3c0; the command Unit_Transform).
    void doSpecialOrder(RGE_Static_Object *target, unsigned char kind);
    void transformInto(int master);
    // 0x8ca460: what a unit of class 13 (a ship) does when told to unload:
    // what it carries put next to it.
    void unloadAllCarried();
    // 0x8c9ea0: herding (action 0x95) an object (its number), unless asked
    // to start again none new when it herds it already; 1 when taken (the
    // villagers' unit AI slot 59).
    int shepherd(int targetId, int restart);
    // 0x8c7d40: an artifact put down on land and given to Gaia (slot 26).
    void dropOnLand();
    // The bonus of the units it carries, round a change of its player's
    // attributes or masters: each carried combat object's (type 70) share
    // of its projectiles taken off (0x8c7ad0) and given again (0x8c32d0);
    // for a ship (class 13) with its own master, the master made again from
    // its owner's and the bonus of the infantry and the like it carries
    // given to it: 0.05 speed and 10 to its attacks of class 11 each
    // (0x8c7120).
    void removeCarriedBonus();
    void giveCarriedBonus();
    void giveShipCarriedBonus();
    // 0x8c3200 and 0x8c79f0: a carried unit's share of a carrier's
    // projectiles (its attack rate over the carrier's, `carrierRate`) added
    // to them and taken off, for the archers, the infantry and the like
    // (classes 0, 4, 6, 0x17, 0x24, 0x2c).
    void addProjectileShare(float *projectiles, float carrierRate);
    void removeProjectileShare(float *projectiles, float carrierRate);
    // 0x8c4220: what its attacks do a second for a carrier's projectiles:
    // for an object that shoots (a reload time and a range above 1), a
    // villager (class 4) or an infantry unit (class 6) while its owner's
    // attribute 194 is above 0. With a second projectile of its owner's
    // masters (not for those two classes) its pierce attacks (class 3), else
    // its own pierce and melee ones (3 and 4), over the reload time; 2.5
    // for the two classes; 0 for the others.
    float getAttackRate();
    // 0x8c4f60: its own copy of its master (slot 8) made, when it has none
    // yet (m_hasOwnMaster); 0 when the copy fails.
    int useOwnMaster();
    // 0x8c5f60: whether it has its own copy of its master (+0x1ca).
    int hasOwnMaster();
    // 0x8c6ff0: whether its actions hold one of type 0x85.
    char hasAction133();
    // 0x8c4720: whether its master has a special ability (3: a charge,
    // also only with no target or one at least 2 apart, edge to edge).
    char canUseAbility(unsigned char ability, RGE_Static_Object *target);
    // 0x8c7900: a charge (an action of type 0x85, TRIBE_Action_Charge) at
    // a target in place of its actions, for a master with the ability 3;
    // 0.
    char charge(RGE_Static_Object *target);
    // 0x8c4370 (bestUnitToAttack asks it): 0 when an allied object of
    // class 'F' or 'P' that is alive (state below 3) stands within the blast
    // width (and half a tile) of a target (only for the masters 0x118, 0x226
    // and 0x24c), else 1.
    char blastSparesAllies(RGE_Static_Object *target);
    // 0x8c8800: the town bell's memory of what the unit is doing, before
    // it is sent to shelter: the first ring (+0x1ad still 0) keeps its
    // target (slot 55, else the target of the order it gave itself) and
    // that target's place (else its own), its action's second target and
    // target class, and its unit AI's action, and returns 1; a later ring
    // only raises +0x1ad to the larger level and returns 0; 0x8ca060: the
    // unit sent back to it when the bell stops.
    unsigned char rememberBackToWork(unsigned char level);
    void backToWork();
    // 0x8c6030: the second target (slot 20) of the action it carries out,
    // NULL for none.
    RGE_Static_Object *getActionTarget2();
    // 0x8c6050: the target's class of the action it carries out when it
    // gathers or hunts (the types 5 and 0x6e), else -1.
    int getActionTargetType();
    // 0x8caa10: its owner's count of its kind changes by `factor` (the
    // destructor -1, init 1): attribute 40 for the classes of buildings and
    // the like, attribute 37 for the classes 2, 4 and 0x13-0x15.
    static void countObject(TRIBE_Combat_Object *object, float factor);
    // 0x8c7860: the counter (+0x198) of an attribute (food 4, wood 1,
    // stone 0, gold 3, 0x38 2), -1 for none.
    int getCounterIndex(int attribute);
    // 0x8c3f30 (the gather action's slot 10 asks it): the other way, the
    // attribute of a counter (0 stone 2, 1 wood 1, 2 0x38, 3 gold 3, 4 food
    // 0), -1 for none.
    int getCounterAttribute(int index);
    // 0x8caae0: one projectile of a volley (slots 210 and 211): made at
    // its weapon's place moved by the offsets (over the master's spawning
    // area's third, when above 0), of its secondary projectile's master
    // (no attacker given then) or else its projectile's, and launched at
    // the place moved by the offsets turned by its facing, as far as its
    // range, its radius and 6, at the target (NULL for none); itself told
    // (0x200, not for the masters 0x49 and 0x22f). 1.
    unsigned char shootVolleyProjectile(float x, float y, float z, RGE_Static_Object *attacker, float offsetX,
                                        float offsetY, float offsetZ, RGE_Static_Object *target);
    // 0x8c2ff0: what its master's tasks of actions 150 and 151 do each
    // turn while it has hit points.
    void updateTaskEffects();
    // +0x198: six counters (the constructor and init clear them as three
    // words) that a class 40 object's update lowers by one with what it
    // holds.
    union {
        float unk_0x198[3];
        short m_counters[6];
    };
    short m_decayTimer;                    // +0x1a4, the owner's attribute 65 in thousandths
    int m_raiderBuildCountdown;                      // +0x1a8
    unsigned char m_insideGarrisonCount;            // +0x1ac, added to slot 138's count
    // +0x1ad: the town bell's level (0 when it has not rung for the unit;
    // the Definitive Edition's mTownBellFlag), and from +0x1b0 what the unit
    // was doing when it rang (rememberBackToWork; the Definitive Edition's
    // mBackToWork1), -1 each.
    unsigned char m_townBellLevel;            // +0x1ad
    int m_townBellTargetId;             // +0x1b0
    int m_townBellTargetType;           // +0x1b4
    int m_townBellAction;               // +0x1b8, its unit AI's
    int m_townBellTargetId2;            // +0x1bc
    float m_townBellTargetX;                    // +0x1c0, the target's x (or its own)
    float m_townBellTargetY;                    // +0x1c4, the target's y (or its own)
    // +0x1c8: two counts the actions keep (they add and take one); the
    // second, +0x1c9, of the monks healing it (TRIBE_Action_Heal).
    union {
        short unk_0x1c8;                // +0x1c8, cleared as one word
        struct {
            unsigned char m_builderCount;
            unsigned char m_healerCount; // +0x1c9
        };
    };
    unsigned char m_hasOwnMaster;       // +0x1ca, its master is its own copy (useOwnMaster)
    float m_projectileCount;                    // +0x1cc, the master's projectiles
    // +0x1d0: the constructor and recycle clear the two bytes as one.
    union {
        short unk_0x1d0;
        struct {
            // +0x1d0: the projectiles of its volley shot so far (slots 210
            // and 211: a volley of the master's projectiles, up to its
            // most, goes out in bursts of 1-3, 0.05 s apart).
            unsigned char m_volleyShot;
            // +0x1d1: the master's special graphic (+0x1cc) is in its list
            // of sprites.
            unsigned char m_specialGraphicShown;
        };
    };
    int m_converterCount;               // +0x1d4, the monks converting it (slots 139-141)
    char m_removedByOwner;                     // +0x1d8
    float m_healTime;                   // +0x1dc, toward the next hit point it heals (heroes, berserks)
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TRIBE_Combat_Object, m_decayTimer) == 0x1a4, "");
static_assert(offsetof(TRIBE_Combat_Object, m_projectileCount) == 0x1cc, "");
static_assert(offsetof(TRIBE_Combat_Object, m_healTime) == 0x1dc, "");
static_assert(sizeof(TRIBE_Combat_Object) == 0x1e0, "");
#endif
