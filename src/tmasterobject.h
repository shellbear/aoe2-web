// tmasterobject.h: the game's own kinds of object templates (TRIBE_Master_
// Tree_Object, TRIBE_Master_Combat_Object and TRIBE_Master_Building_Object,
// by RTTI), derived from the engine's (masterobject.h).
//
// Original paths: not known; tmastertreeobject.cpp and the others are
// provisional, one file for each class. Partly reconstructed: the
// constructors that read them from the data file, the destructors, their
// own reading, the copies and the attributes' slots 2-4 (and the
// building's slot 10), the small saves (slot 5) and the reading of a
// player's copy from a saved game; their other slots are declared and not
// reconstructed yet.

#pragma once

#include <stddef.h>

#include "masterobject.h"

// The trees (master type 15): a static object of the game's. 0xe4 bytes.
// Slots 7 and 8 are its own.
class TRIBE_Master_Tree_Object : public RGE_Master_Static_Object {
public:
    // 0x8d16d0: the static object, read by its own reading; then the
    // master type, 15.
    TRIBE_Master_Tree_Object(Result *result, Stream *stream, MasterSprites *sprites, MasterSounds *sounds,
                             int load);
    // 0x8d15d0: the static object's text form (its loadText) when `load`
    // is set, then the master type, 15.
    TRIBE_Master_Tree_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id, int load);
    // 0x8d1820: a player's copy read back from a saved game (the static
    // object's small_load), then the master type, 15.
    TRIBE_Master_Tree_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters,
                             MasterSprites *sprites, MasterSounds *sounds, int load);
    // Slot 0 (0x8d1980 deleting) is the compiler's, not declared
    // (no vtable store before the base's destructor, as the
    // executable's). The class's key function is make_new_obj.
    // 0x8d1660: a copy of another master (the player's own copy, slot 8).
    TRIBE_Master_Tree_Object(TRIBE_Master_Tree_Object *other, int copyMembers);
    // Slot 7 (0x8d1a70): a new object of the master; slot 8 (0x8d19e0): a copy
    // of the master.
    RGE_Static_Object *make_new_obj(WorldPlayerBase *owner, float x, float y, float z) override;
    RGE_Master_Static_Object *copy() override;
};

// The game's fighting objects (master type 70): units. 0x1d8 bytes.
class TRIBE_Master_Combat_Object : public RGE_Master_Combat_Object {
public:
    // 0x8ce770: the combat object's part, then its own (0x8cfce0).
    TRIBE_Master_Combat_Object(Result *result, Stream *stream, MasterSprites *sprites, MasterSounds *sounds,
                               int load);
    // 0x8ce680: read from the data's text form when `load` is set (a derived
    // class passes 0 and reads it all itself).
    TRIBE_Master_Combat_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id, int load);
    // 0x8d0dc0: the combat object's line, then the costs and the rest (fscanf); 1.
    int loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id);
    ~TRIBE_Master_Combat_Object() override;                 // slot 0, 0x8cea60 (0x8cea10)
    void upgradeTo(RGE_Master_Static_Object *newMaster) override; // slot 1, 0x8cee50
    // 0x8ce700: a copy of another master (the player's own copy, slot 8).
    TRIBE_Master_Combat_Object(TRIBE_Master_Combat_Object *other, int copyMembers);
    // Not reconstructed yet: the copy of another master's members (the
    // base's included).
    int copyFrom(TRIBE_Master_Combat_Object *other);                  // 0x8d1060
    // Slot 7 (0x8cf0c0): a new object of the master; slot 8 (0x8cf030): a copy
    // of the master.
    RGE_Static_Object *make_new_obj(WorldPlayerBase *owner, float x, float y, float z) override;
    RGE_Master_Static_Object *copy() override;
    // Slots 2-4 (0x8cf180, 0x8cf280, 0x8cf390): an attribute set, raised or
    // multiplied.
    void setAttribute(float amount, unsigned char attribute) override;
    void addAttribute(float amount, unsigned char attribute) override;
    void multiplyAttribute(float amount, unsigned char attribute) override;
    // Slot 5 (0x8d11b0): the part of a player's copy a saved game keeps.
    Result small_save(Stream *outfile) override;
    // Slot 6 (0x8cf4f0): the whole master, as load reads it (an object
    // with its own copy of its master saves that copy).
    Result save(Stream *stream) override;
    // Slot 9 (0x8cea90): the static object's tests, with its own of the
    // objects in the way (see the code); `mode` 1 ignores animals, 2
    // moving ones.
    char checkPlacement(WorldPlayerBase *player, float x, float y, int *obstacle, char checkExplored, char checkHill,
                 int unused1, char useClearance, char anyHeight, char checkObjects, RGE_Static_Object *ignore,
                 int mode) override;
    // Slot 24 (0x8cef90): a new list of the game's tasks.
    RGE_Task_List *createTaskList() override;

    Result load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds); // 0x8cfce0
    // 0x8ce8c0: a player's copy read back from a saved game, its own reading
    // (small_load) when `load` is set.
    TRIBE_Master_Combat_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                               MasterSounds *sounds, int load);
    Result small_load(Stream *stream, RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                      MasterSounds *sounds); // 0x8d0830

    // What making one costs: a resource, its amount and whether it is
    // paid (the data file's "resource costs", 6 bytes each).
    struct ResourceCost {
        short type;                             // +0x0
        short amount;                           // +0x2
        short paid;                             // +0x4
    };

    // The member names are those of the data file's fields in the
    // community's description of its format.
    ResourceCost m_resourceCosts[3];            // +0x18c
    short m_trainTime;                          // +0x19e
    short m_trainLocationId;                    // +0x1a0
    unsigned char m_buttonId;                   // +0x1a2
    short m_displayedPierceArmor;               // +0x1a4 (from version 7.01)
    float m_rearAttackModifier;                 // +0x1a8
    float m_flankAttackModifier;                // +0x1ac
    unsigned char m_creatableType;              // +0x1b0
    float m_totalProjectiles;                   // +0x1b4 (from version 9.07; else 1)
    unsigned char m_maxTotalProjectiles;        // +0x1b8 (else 10)
    float m_projectileSpawningArea[3];          // +0x1bc (else 2, 0.5, 1)
    int m_secondaryProjectileUnit;              // +0x1c8 (from version 9.08; else -1)
    int m_specialGraphic;                       // +0x1cc (from version 9.2; else -1)
    unsigned char m_specialAbility;             // +0x1d0 (else 0)
    unsigned char m_heroMode;                   // +0x1d1 (from version 10.49; else 0)
    RGE_Sprite *m_garrisonGraphic;              // +0x1d4 (from version 10.73; by number)
};

// The buildings (master type 80). 0x238 bytes. Slot 25 is its own.
class TRIBE_Master_Building_Object : public TRIBE_Master_Combat_Object {
public:
    // 0x8cb3b0: the game's combat object's part, then its own (0x8ccf60).
    TRIBE_Master_Building_Object(Result *result, Stream *stream, MasterSprites *sprites, MasterSounds *sounds,
                                 int load);
    // 0x8cb2c0: read from the data's text form when `load` is set (a derived
    // class passes 0 and reads it all itself).
    TRIBE_Master_Building_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id, int load);
    // 0x8cdee0: the game's combat object's line, then the building's (fscanf); 1.
    int loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id);
    ~TRIBE_Master_Building_Object() override;               // slot 0, 0x8cb6a0 (0x8cb650)
    void upgradeTo(RGE_Master_Static_Object *newMaster) override; // slot 1, 0x8cbfb0
    // 0x8cb340: a copy of another master (the player's own copy, slot 8).
    TRIBE_Master_Building_Object(TRIBE_Master_Building_Object *other, int copyMembers);
    // Not reconstructed yet: the copy of another master's members (the
    // base's included).
    int copyFrom(TRIBE_Master_Building_Object *other);                  // 0x8ce2c0
    // Slot 7 (0x8cc520): a new object of the master; slot 8 (0x8cc490): a copy
    // of the master.
    RGE_Static_Object *make_new_obj(WorldPlayerBase *owner, float x, float y, float z) override;
    RGE_Master_Static_Object *copy() override;
    // Slots 2-4 (0x8cc6a0, 0x8cc6e0, 0x8cc730): an attribute set, raised or
    // multiplied; slot 10 (0x8cb6d0): the place always put on the tiles.
    void setAttribute(float amount, unsigned char attribute) override;
    void addAttribute(float amount, unsigned char attribute) override;
    void multiplyAttribute(float amount, unsigned char attribute) override;
    // Slot 5 (0x8ce4c0): the part of a player's copy a saved game keeps.
    Result small_save(Stream *outfile) override;
    // Slot 6 (0x8cc770): the whole master, as load reads it.
    Result save(Stream *stream) override;
    // Slot 9 (0x8cb6e0): the game's combat object's tests, with its own of
    // the objects in the way for any building but a wall or a gate.
    char checkPlacement(WorldPlayerBase *player, float x, float y, int *obstacle, char checkExplored, char checkHill,
                 int unused1, char useClearance, char anyHeight, char checkObjects, RGE_Static_Object *ignore,
                 int mode) override;
    unsigned char adjustPlacement(float *x, float *y, BaseWorld *world, char snapToTile) override;
    // Slot 14 (0x8cc1a0): drawn at a place, with its own facet and a
    // stacked building's deltas.
    void drawPlacement(TDrawArea *area, short x, short y, RGE_Color_Table *color, int facet, int frame, int outline,
                  unsigned char flags) override;
    // Slot 25 (0x8cc5e0): a new building with its unique number.
    virtual RGE_Static_Object *make_new_building(WorldPlayerBase *owner, float x, float y, float z,
                                                 int uniqueBuildId);
    // 0x8cbc20 (TRIBE_Action_Build's setState, state 7): 6 when an object
    // other than the two given stands in the way of one of the master at a
    // place (looked for within 8 tiles of it), 0 otherwise.
    char checkObjectsInWay(WorldPlayerBase *player, float x, float y, RGE_Static_Object *ignore1,
                      RGE_Static_Object *ignore2);

    Result load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds); // 0x8ccf60
    // 0x8cb500: a player's copy read back from a saved game, its own reading
    // (small_load) when `load` is set.
    TRIBE_Master_Building_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                                 MasterSounds *sounds, int load);
    Result small_load(Stream *stream, RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                      MasterSounds *sounds); // 0x8cdac0

    RGE_Sound *m_constructionSound;             // +0x1d8 (by number)
    RGE_Sprite *m_constructionGraphic;          // +0x1dc (by number)
    RGE_Sprite *m_snowGraphic;                  // +0x1e0 (by number, from version 11.53)
    unsigned char m_adjacentMode;               // +0x1e4
    short m_graphicsAngle;                      // +0x1e6
    unsigned char m_disappearsWhenBuilt;        // +0x1e8
    short m_stackUnitId;                        // +0x1ea
    short m_foundationTerrainId;                // +0x1ec
    short m_oldOverlayId;                       // +0x1ee
    short m_researchId;                         // +0x1f0
    unsigned char m_canBurn;                    // +0x1f2
    // The four annexes: the object, and where it stands from the building.
    short m_annexUnits[4];                      // +0x1f4
    float m_annexMisplacementX[4];              // +0x1fc
    float m_annexMisplacementY[4];              // +0x20c
    short m_headUnit;                           // +0x21c (from version 9.89; else -1)
    short m_transformUnit;                      // +0x21e
    RGE_Sound *m_transformSound;                // +0x220 (by number)
    unsigned char m_garrisonType;               // +0x224
    float m_garrisonHealRate;                   // +0x228
    float m_garrisonRepairRate;                 // +0x22c
    short m_pileUnit;                           // +0x230 (from version 9.06; else -1)
    unsigned char m_lootingTable[6];            // +0x232 (from version 9.26; else zeros)
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(TRIBE_Master_Tree_Object) == 0xe4, "");
static_assert(offsetof(TRIBE_Master_Combat_Object, m_trainTime) == 0x19e, "");
static_assert(offsetof(TRIBE_Master_Combat_Object, m_displayedPierceArmor) == 0x1a4, "");
static_assert(offsetof(TRIBE_Master_Combat_Object, m_totalProjectiles) == 0x1b4, "");
static_assert(offsetof(TRIBE_Master_Combat_Object, m_heroMode) == 0x1d1, "");
static_assert(offsetof(TRIBE_Master_Combat_Object, m_garrisonGraphic) == 0x1d4, "");
static_assert(sizeof(TRIBE_Master_Combat_Object) == 0x1d8, "");
static_assert(offsetof(TRIBE_Master_Building_Object, m_adjacentMode) == 0x1e4, "");
static_assert(offsetof(TRIBE_Master_Building_Object, m_annexMisplacementY) == 0x20c, "");
static_assert(offsetof(TRIBE_Master_Building_Object, m_transformSound) == 0x220, "");
static_assert(offsetof(TRIBE_Master_Building_Object, m_pileUnit) == 0x230, "");
static_assert(sizeof(TRIBE_Master_Building_Object) == 0x238, "");
#endif
