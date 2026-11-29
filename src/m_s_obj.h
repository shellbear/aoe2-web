// m_s_obj.h: the master objects, the kinds of the world's objects
// (RGE_Master_Static_Object, by RTTI: the base of every master object
// class). Each player has its own copy of each master (slot 8), and a
// master makes the objects of its kind (slot 7).
//
// Original path: not known; m_s_obj.cpp is provisional (the master's code
// lies at 0x896cd0 to 0x898dc0, apart from the objects' stat_obj.cpp). The
// class name is from RTTI (the virtual table at 0x9e7d78, 24 slots); the
// other names are ours. The members are those the code written so far
// reaches and the data file's reading names. Partly reconstructed: the
// copies, the reading from the data file, the destructor, the attributes'
// setting, raising and multiplying (slots 2-4), the placing on the map
// (slots 9 and 10), the making of objects (slots 7 and 8), the saves
// (slots 5 and 6) and the reading of a player's copy from a saved game.

#pragma once

#include <stddef.h>
#include <stdio.h>

#include "engine/reflect/pending.h"
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/serialize/stream.h"
#include "engine/strings/strings.h"

class BaseWorld;
class RGE_Color_Table;
class RGE_Sound;
class TDrawArea;
class RGE_Sprite;
class RGE_Static_Object;
class WorldPlayerBase;

// The sprites and the sounds of the data file, as the world keeps them
// (BaseWorld +0x94 and +0x88): a master object's numbers index them.
typedef std::vector<ref_ptr<RGE_Sprite>> MasterSprites;
typedef std::vector<ref_ptr<RefCounted>> MasterSounds;

// A sprite drawn over an object damaged to a percent of its hit points.
// 8 bytes.
struct RGE_Damage_Sprite_Info {
    RGE_Sprite *sprite;         // +0x0
    unsigned char percent;      // +0x4
    unsigned char flag;         // +0x5, the data file's apply mode
};

// 0xe4 bytes. The members are named after the fields of the data file's
// units, as the reading (0x89a630) gives them.
class RGE_Master_Static_Object {
public:
    // 0x896cd0: a copy of another master; the copy of its members (0x89db80)
    // only when asked to.
    RGE_Master_Static_Object(RGE_Master_Static_Object *other, int copyMembers);
    // The copy of another master's members; 1.
    int copyFrom(RGE_Master_Static_Object *other);      // 0x89db80
    // 0x896d80: reads it from the data file when `load` is set (a derived
    // class reads its own part after the base's: it passes 0 and reads it
    // all itself); the result goes to `result`.
    RGE_Master_Static_Object(Result *result, Stream *stream, MasterSprites *sprites, MasterSounds *sounds,
                             int load);
    // 0x896c10: read from the data's text form when `load` is set (a
    // derived class passes 0 and reads it all itself).
    RGE_Master_Static_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id, int load);
    // 0x89d000: the static object's fields from a line of the text form
    // (fscanf), the sprites and sounds looked up in the world's; 1.
    int loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id);
    // 0x89a580 (a trigger's effect): its name replaced.
    void setName(String name);
    // 0x89a630: the static object's part of the data file, the sprites and
    // sounds it names looked up in the world's.
    Result load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds);
    // 0x896eb0: a player's copy read back from a saved game when `load`
    // is set (a derived class passes 0 and reads it all itself), the rest
    // copied from the world's master it names (the master player's list).
    RGE_Master_Static_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters,
                             MasterSprites *sprites, MasterSounds *sounds, int load);
    // 0x89c720: what small_save writes read back, the kind's byte
    // excepted (read by the player's load); the sprites and sounds are not
    // used here.
    Result small_load(Stream *stream, RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                      MasterSounds *sounds);

    virtual ~RGE_Master_Static_Object();                                // slot 0 (0x8970c0 deleting)
    // Slot 1 (0x898240): becomes the new master of an upgrade, keeping its
    // own number (a player's upgrade of one kind into another).
    virtual void upgradeTo(RGE_Master_Static_Object *newMaster);
    // Slot 2: one of its attributes (a number of the effects' commands) set
    // to an amount.
    virtual void setAttribute(float amount, unsigned char attribute);        // slot 2, 0x898af0
    // Slot 3 (0x898bb0): raised by an amount; slot 4 (0x898c90): multiplied
    // by one (a player modifying its masters' attributes).
    virtual void addAttribute(float amount, unsigned char attribute);
    virtual void multiplyAttribute(float amount, unsigned char attribute);
    // Slot 5 (0x89df10): the part of a saved game a player's copy keeps
    // (the Definitive Edition's small_save; the player's save2 writes it
    // for each master it has).
    virtual Result small_save(Stream *outfile);
    // Slot 6 (0x898dc0): the whole master, as the data file has it (a
    // missile with its own copy of its master saves it).
    virtual Result save(Stream *stream);
    // A new object of the kind for a player, at a place.
    virtual RGE_Static_Object *make_new_obj(WorldPlayerBase *owner, float x, float y, float z); // slot 7, 0x8989e0
    // A copy of the master object (a player makes its own).
    virtual RGE_Master_Static_Object *copy();                           // slot 8, 0x898950
    // Slot 9 (0x897740): whether an object of the kind cannot stand at a
    // place for a player: 0 when it can; 7 off the map; 1 not on its
    // placement terrain or not by its side terrain; 2 on a terrain its
    // restriction does not allow (0.05 or less); 3 on ground its hill mode
    // does not allow; 5 not explored by the player (checkExplored 1); 11 in
    // the area a treaty keeps for another player; 6 in the way of another
    // object (its number into `obstacle` when that is not NULL), unless it
    // is `ignore`. useClearance takes the clearance size for the radius;
    // the objects are looked at with checkObjects, and only for a kind with
    // a height (+0x3c) unless anyHeight. The two `unused` are not read.
    virtual char checkPlacement(WorldPlayerBase *player, float x, float y, int *obstacle, char checkExplored, char checkHill,
                         int unused1, char useClearance, char anyHeight, char checkObjects,
                         RGE_Static_Object *ignore, int unused2);
    // Slot 10 (0x897300): moves a place to where an object of the kind
    // stands on the world's map: inside its edges, and on the tiles when
    // `snapToTile` (the random map's groups ask it before they place one;
    // the buildings always snap). 1.
    virtual unsigned char adjustPlacement(float *x, float *y, BaseWorld *world, char snapToTile);
    // Slot 11, 0x897630: the damage an attacker's kind does to this one,
    // at least 1: here the sum of its attacks' positive amounts (the
    // combat masters' 0x8903d0 takes each less this kind's armour of its
    // class).
    virtual int attackDamage(class RGE_Master_Combat_Object *attacker);
    // Slot 12 (empty here, 0x43a3d0 folded): an order given to an object
    // of the kind by a player acknowledged (the acting objects play their
    // attack sound, RGE_Master_Action_Object's 0x88df10).
    virtual void playCommandSound(WorldPlayerBase *player) {}
    // Slot 13 (empty here, 0x43a3d0 folded): a move order acknowledged
    // (the acting objects play their move sound, 0x88df60).
    virtual void playMoveSound(WorldPlayerBase *player) {}
    // Slot 14 (0x898680): the kind drawn at a place of a drawing area in a
    // player's colours (the views' building placement shows it): its
    // standing sprite's facet and frame, and with `outline` its outline
    // (the second figure's flags `flags`).
    virtual void drawPlacement(TDrawArea *area, short x, short y, RGE_Color_Table *color, int facet, int frame,
                          int outline, unsigned char flags);
    // Slot 15 (0x4b0390 here: 0.0; the moving masters' 0x895700 their speed,
    // +0xe4): the speed of an object of the kind, the argument not read.
    virtual float getSpeed(int unk);
    // Slots 16 to 19 (0 here; the moving masters' 0x8954c0, 0x895550,
    // 0x88dbd0, 0x88dbe0): the acceleration and the deceleration of an
    // object of the kind on a terrain (the largest float and its negative
    // for a moving master), and two numbers whose ratio by the speed is its
    // turning radius (its +0x104 and +0x108); the moving objects' slots 179
    // and 180 ask them.
    virtual float getAcceleration(int terrain);                                // slot 16, 0x4b0390
    virtual float getDeceleration(int terrain);                                // slot 17, 0x4b0390
    virtual float getTurnRadius();                                           // slot 18, 0x439da0
    virtual float getTurnRadiusSpeed();                                           // slot 19, 0x439da0
    // Slot 20: sets the master's turning from its rotation speed; whether
    // it did (0 here: 0x439d50, the linker's one body for functions that
    // return 0; the moving objects' is 0x895da0).
    virtual int setTurningFromRotationSpeed();
    // Slot 21 (0 here: 0x4773c0, the linker's one body for functions of
    // two arguments that return 0): sets the turn's values (the moving
    // masters', 0x895d20); whether it did.
    virtual int setTurnRadius(float turn, float turnTime);
    // Slot 22 (0x88b330: the largest float here; the moving masters'
    // 0x88db70 their +0x10c): the most an object of the kind turns in a
    // second (radians; the moving objects' slot 177).
    virtual float getMaxYawPerSecondMoving();
    // Slot 23 (0x43a3d0, empty here): sets the turning speed (the moving
    // objects', 0x895cc0).
    virtual void setStationaryYawRevolutionTime(float turnSpeed);

    // 0x898890, 0x898920: its help text (a copy) and its hotkey's number.
    LocalizedString getHelp();
    int FUN_00898920();
    // 0x897490: the four corners of the kind's outline at a place of the
    // world's map, in the map's pixels from the tile (the views' building
    // placement); true.
    bool getOutlineCorners(BaseWorld *world, float x, float y, short *x1, short *y1, short *x2, short *y2,
                           short *x3, short *y3, short *x4, short *y4);
    // 0x898930: made available or not (+0x5a), unless it is disabled (+0x5b).
    void setAvailable(unsigned char available);

    unsigned char m_masterType;                 // +0x4, the master's class: 10 here, 25 for a doppleganger
    int m_nameStringId;                         // +0x8, -2 for none
    int m_creationStringId;                     // +0xc, -2 for none
    short m_id;                                 // +0x10
    short m_copyId;                             // +0x12
    short m_baseId;                             // +0x14
    short m_objectClass;                             // +0x16, the object's class (what a player's attribute 210 names)
    RGE_Sprite *m_standingSprite;               // +0x18
    RGE_Sprite *m_standingSprite2;              // +0x1c
    RGE_Sprite *m_dyingSprite;                  // +0x20
    RGE_Sprite *m_undeadSprite;                 // +0x24
    unsigned char m_undeadMode;                 // +0x28
    short m_hitPoints;                             // +0x2a, the hit points
    float m_lineOfSight;                        // +0x2c
    unsigned char m_garrisonCapacity;                     // +0x30, how many it can hold; cleared for ten kinds by World::new_game
    float m_radiusX;                            // +0x34
    float m_radiusY;                            // +0x38
    float m_radiusZ;                            // +0x3c
    RGE_Sound *m_selectionSound;                // +0x40
    RGE_Sound *m_trainSound;                    // +0x44
    RGE_Sound *m_dyingSound;                    // +0x48
    RGE_Sound *m_damageSound;                   // +0x4c
    short m_deadId;                             // +0x50
    unsigned char m_sortNumber;                 // +0x52
    unsigned char m_canBeBuiltOn;               // +0x53
    short m_iconId;                             // +0x54
    unsigned char m_hiddenInEditor;             // +0x56
    short m_oldPortraitId;                      // +0x58
    unsigned char m_available;                  // +0x5a
    unsigned char m_disabled;                     // +0x5b, disabled; set to make the kind available
    short m_placementSideTerrain[2];            // +0x5c
    short m_placementTerrain[2];                // +0x60
    float m_clearanceSize[2];                   // +0x64
    unsigned char m_hillMode;                   // +0x6c
    unsigned char m_fogVisibility;              // +0x6d
    short m_terrainRestriction;                 // +0x6e
    unsigned char m_flyMode;                    // +0x70
    short m_attributeTypeHeld[3];               // +0x72
    float m_attributeAmountHeld[3];             // +0x78
    short m_attributeMaxAmount;                 // +0x84
    float m_attributeRot;                       // +0x88
    float m_multipleAttributeMod;               // +0x8c
    unsigned char m_attributeFlag[3];           // +0x90
    unsigned char m_areaEffectLevel;                     // +0x93, the area-effect level
    unsigned char m_combatLevel;                     // +0x94, the combat level; a kind the lists can count by
    unsigned char m_selectLevel;                // +0x95
    unsigned char m_mapDrawLevel;               // +0x96
    unsigned char m_unitLevel;                  // +0x97
    unsigned char m_mapColor;                   // +0x98
    unsigned char m_attackReaction;             // +0x99
    unsigned char m_convertTerrain;             // +0x9a
    unsigned char m_damageSpriteCount;          // +0x9b
    RGE_Damage_Sprite_Info *m_damageSprites;    // +0x9c, calloc'd
    unsigned char m_occlusionMode;              // +0xa0, from version 9.15
    unsigned char m_obstructionType;            // +0xa1, from version 9.53
    unsigned char m_obstructionClass;           // +0xa2, from version 9.56
    unsigned int m_traits;                      // +0xa4, from version 11.55
    LocalizedString m_help;                     // +0xa8, the help's text by its number
    int m_hotkeyId;                             // +0xbc, TODO(decomp): DE saves help_page_id here, hotkey_id at +0xc0
    int unk_0xc0;                               // +0xc0
    unsigned char m_recyclable;                 // +0xc4
    unsigned char m_trackAsResource;            // +0xc5
    unsigned char m_createDopplegangerOnDeath;  // +0xc6
    unsigned char m_resourceGroup;              // +0xc7
    unsigned char m_selectionEffect;            // +0xc8 (a short before version 7.04)
    unsigned char m_editorSelectionColor;       // +0xc9
    float m_outlineRadiusX;                     // +0xcc
    float m_outlineRadiusY;                     // +0xd0
    float m_outlineRadiusZ;                     // +0xd4
    String m_name;                              // +0xd8
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Master_Static_Object, m_id) == 0x10, "");
static_assert(offsetof(RGE_Master_Static_Object, m_hitPoints) == 0x2a, "");
static_assert(offsetof(RGE_Master_Static_Object, m_selectionSound) == 0x40, "");
static_assert(offsetof(RGE_Master_Static_Object, m_attributeTypeHeld) == 0x72, "");
static_assert(offsetof(RGE_Master_Static_Object, m_areaEffectLevel) == 0x93, "");
static_assert(offsetof(RGE_Master_Static_Object, m_damageSprites) == 0x9c, "");
static_assert(offsetof(RGE_Master_Static_Object, m_traits) == 0xa4, "");
static_assert(offsetof(RGE_Master_Static_Object, m_help) == 0xa8, "");
static_assert(offsetof(RGE_Master_Static_Object, m_hotkeyId) == 0xbc, "");
static_assert(offsetof(RGE_Master_Static_Object, m_outlineRadiusX) == 0xcc, "");
static_assert(offsetof(RGE_Master_Static_Object, m_name) == 0xd8, "");
static_assert(sizeof(RGE_Master_Static_Object) == 0xe4, "");
#endif
