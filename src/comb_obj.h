// comb_obj.h: RGE_Combat_Object (by RTTI; 0x198 bytes, derived from
// RGE_Action_Object). Declared with every slot it overrides or adds, in
// order, with the number of their arguments from their `ret` (the virtual
// table at 0x9c44bc); its members are laid out as far as they are known.
//
// Original path: not known; comb_obj.cpp is provisional. Reconstructed: the
// constructor from a master (0x5a72d0, what the master's make_new_obj
// calls), the destructor, init, new_location (slot 14), the update
// (slot 9), the move to a place (slot 96), the notification (slot 93), the
// reload time (slot 72), the attacks' total (slot 74), the attacks
// (slots 210 and 211), the damage (slots 31 and 32), the blast (slot
// 209), the attack on a place (slot 94), the entering (slot 107) and the
// target place's y and height (slots 81 and 82).

#pragma once

#include <stddef.h>

#include "actn_obj.h"

class RGE_Master_Combat_Object;
struct UnitManagerEntry;

class RGE_Combat_Object : public RGE_Action_Object {
public:
    // 0x5a72d0: the action object's part not set up, then the whole set up
    // when asked to.
    RGE_Combat_Object(RGE_Master_Combat_Object *master, WorldPlayerBase *owner, float x, float y, float z, int setUp);
    // 0x5a7390: the action object's part made empty (its constructor from
    // a stream without the load), then the whole read (slot 143) when asked
    // to.
    RGE_Combat_Object(Result *result, Stream *stream, class BaseWorld *world, int load);
    ~RGE_Combat_Object() override;                             // slot 0 (0x5a7580 deleting)
    void recycle(RGE_Master_Static_Object *master, WorldPlayerBase *owner, float x, float y, float z) override;// slot 1, 0x5a9760
    unsigned char update() override;                                    // slot 9, 0x5aa8a0
    Result save(Stream *stream) override;                               // slot 12, 0x5a9870
    // Slot 14 (0x5aa320): the moving object's; an object that changed tiles
    // moves its entries in the players' lists of what they see.
    float new_location(float x, float y, float z) override;
    void changeMaster(RGE_Master_Static_Object *master) override;           // slot 24, 0x5aa440
    void upgradeTo(RGE_Master_Static_Object *master) override;          // slot 25, 0x5a8740
    void takeDamage(int count, RGE_Armor_Attack *attacks, float factor, WorldPlayerBase *player,
                  RGE_Static_Object *attacker, int unk) override;          // slot 31, 0x5a8860
    float calculateDamage(int count, RGE_Armor_Attack *attacks, float factor, WorldPlayerBase *player,
                   RGE_Static_Object *attacker) override;                  // slot 32, 0x5a8600
    char isReadyToAttack() override;                                           // slot 34, 0x5a8720
    void stop() override;                                           // slot 45, 0x5aa2a0
    void removeTargetingObject(RGE_Static_Object *object) override;                  // slot 53, 0x5a9820
    void enterCarrier(RGE_Static_Object *carrier, char force) override;     // slot 57, 0x5a8d10
    float getReloadTime() override;                                          // slot 72, 0x5a9750
    float getDamageFrom(RGE_Static_Object *target) override;                 // slot 73, 0x5a89c0
    float getTotalAttack() override;                                          // slot 74, 0x5a8a20
    float getMaxRange() override;                                          // slot 75, 0x5aabd0
    float getMinRange() override;                                          // slot 76, 0x5a9370
    int getActionTargetId() override;                                            // slot 79, 0x5a8780
    float getActionTargetX() override;                                          // slot 80, 0x5a87d0
    float getActionTargetY() override;                                          // slot 81, 0x5a8800
    float getActionTargetZ() override;                                          // slot 82, 0x5a8830
    void notify(int from, int to, int message, int value1, int value2, int value3) override; // slot 93, 0x5a96c0
    int attackGround(float x, float y, float z, int restart) override;      // slot 94, 0x5a83e0
    int attackObject(int target, int unk) override;                         // slot 95, 0x5a81a0
    int moveToPlace(float x, float y, float z, float range, int restart, int walk) override; // slot 96, 0x5a94d0
    int moveToObjectWithin(int target, float range, int restart) override;        // slot 97, 0x5a93a0
    int moveToObject(int target, int unk) override;                         // slot 98, 0x5a9380
    int gatherObject(int target, int unk) override;                        // slot 101, 0x5a8ef0
    int exploreToward(int x, int y, int unk) override;                      // slot 106, 0x5a8d80
    int enterObject(int target, int unk) override;                        // slot 107, 0x5a8bc0
    int unloadAt(int unk, float x, float y, float z) override;         // slot 108, 0x5aa640
    int transportOverWall(int unk, float x, float y, float z) override;         // slot 109, 0x5aa7a0
    int transportTo(float x, float y, float z, int unk) override;         // slot 110, 0x5aa4e0
    int stopAllActions() override;                                           // slot 111, 0x5aa2f0
    // Slot 112 (0x5a9730): its standing sprite taken; 1.
    int vfunc_112() override;                                           // slot 112, 0x5a9730
    // Slot 143 (0x5a9c00): the action object's load, its type (50), then
    // what slot 12 wrote: +0x195 to +0x197 (from 9.05, else 0), its time,
    // whether it is taken when seen (from 2.01), +0x188 and +0x189 (from
    // 9.09) and its attack count (from 10.02).
    Result load(Stream *stream, class BaseWorld *world) override;
    // Slot 209: the blast of an attack at a place (by an attacker, sparing
    // one object, the attack's target treated apart); 0 for a master
    // without a blast.
    virtual unsigned char blastDamage(float x, float y, float z, RGE_Static_Object *attacker,
                                      RGE_Static_Object *spared, RGE_Static_Object *target); // slot 209, 0x5a7840
    // Slots 210 and 211 (RGE_Action_Attack's attack): an attack at a
    // place or on an object, by an attacker (the attacking object itself).
    // Slot 210 (0x5a7b80): with a missile only (0 without): one made at
    // its weapon's place (its master's displacement turned by its facing)
    // and launched at the place (on the map, at the tile's height), as far
    // as its range, its radius and 2; with a range above 1 and a blast,
    // the computer players' objects round the place that the blast's level
    // reaches are told (0x20f), then itself (0x200). Slot 211 (0x5a7f50):
    // its attack count (+0x18c) up; without a missile, slot 212 at once;
    // else one made and launched at the target (0 when its master or the
    // missile is missing), itself told (0x200, not for the masters 0x49
    // and 0x22f) and, with a range above 1, the target when a computer
    // plays it (0x20f); the game's record of the attack kept (0x542c90).
    virtual unsigned char launchAttackAtPlace(float x, float y, float z, RGE_Static_Object *attacker);
    virtual unsigned char launchAttackOnObject(RGE_Static_Object *target, RGE_Static_Object *attacker);
    // Slot 212 (0x5a8a80): a hit on a target (a melee attack, or what a
    // missile does where it lands) at a place, its damage scaled by a
    // factor: the time of the attack kept (+0x58); with a blast, the
    // blast at the place (slot 209, the target treated apart); else
    // itself told (0x200, not for the masters 0x49 and 0x22f) and, when a
    // draw of 100 is within its accuracy or it shoots missiles, the
    // target's damage (slot 31) from its attacks. 0 without a target.
    virtual unsigned char hitTarget(RGE_Static_Object *target, RGE_Static_Object *attacker, float x, float y, float z,
                                    float factor);
    // Slots 213 and 214: two values of its master's into the shorts (the
    // villagers' notification compares the first with the second).
    virtual void getMeleeArmor(short *, short *);                           // slot 213, 0x5a90a0
    virtual void getAttack(short *attack, short *displayed);           // slot 214, 0x5a9210
    // Slots 215 and 216: its master's range and reload time, with the
    // ones it shows.
    virtual void getRange(float *range, float *displayed);             // slot 215, 0x5a92e0
    virtual void getDisplayedReloadTime(float *reloadTime, float *displayed);        // slot 216, 0x5a9190
    // Slot 217 (0x5a9300): whether a target is within its ranges (the
    // distance between their edges at most its greatest range, and not
    // below its least: *tooClose then).
    virtual int isInRange(RGE_Static_Object *target, int *tooClose);
    // Slot 218 (0x5a91b0): what a player sees of its tile, or, while it is
    // being followed (+0x188), fully (0xf) by its visible bits, or as explored
    // (0x80) by its explored bits.
    virtual unsigned char getTileVisibility(WorldPlayerBase *player);           // slot 218, 0x5a91b0
    virtual int init(RGE_Master_Combat_Object *master, WorldPlayerBase *owner, float x, float y, float z); // slot 219, 0x5aa1c0; 1
    // 0x5a9860 (RGE_Action_Attack calls it as an attack starts): its reload
    // time (+0x190) set to its master's (+0x160).
    void resetReloadTime();

    // +0x160: its entry in each player's lists of the objects it sees (the
    // unit manager's, map.h), NULL where it is not listed; the destructor
    // passes the array.
    UnitManagerEntry *m_seenEntries[9];
    int m_visibility;                      // +0x184
    unsigned char m_multiUnifiedPoints;            // +0x188
    unsigned char m_largeObjectRadius;            // +0x189
    int m_attackCount;                      // +0x18c, its attack count (each missile carries it)
    float m_attackTimer;                    // +0x190, a time in seconds the update counts down to 0
    // +0x194: 1 for a Gaia object the first other player to see it takes
    // over (init; the update clears it then), 0 else.
    char m_takenWhenSeen;               // +0x194
    char m_formationId;                     // +0x195
    char m_formationRow;                     // +0x196
    char m_formationColumn;                     // +0x197
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Combat_Object, m_formationColumn) == 0x197, "");
static_assert(sizeof(RGE_Combat_Object) == 0x198, "");
#endif
