// masterplayer.h: the template of a player of a civilization
// (RGE_Master_Player, by RTTI; TRIBE_Master_Player, tmasterplayer.h, derives
// from it): the data file's master players, which the world keeps in its
// table at +0xb0, one for each civilization. A player copies its master
// objects and its attributes.
//
// Original path: not known; masterplayer.cpp is provisional, after the
// class. The member names are ours. Reconstructed: the reading from
// the data file (the constructor, slots 1 to 3), the destructor, the
// reading from the data's text form (slot 4) and the save (slot 5).

#pragma once

#include <stddef.h>
#include <stdio.h>

#include "engine/result.h"
#include "engine/serialize/stream.h"
#include "m_s_obj.h"

// 0x34 bytes. Six slots.
class RGE_Master_Player {
public:
    // 0x8ae300: reads the player from the data file (its name, attributes
    // and culture; its master objects are slot 1's); the first failure goes
    // to `result`.
    RGE_Master_Player(Result *result, Stream *stream);
    virtual ~RGE_Master_Player();                                       // slot 0, 0x8ae660 (0x8ae5a0)
    // Slot 1 (0x8ae6c0): the master objects: their count, a table of which
    // are there, and for each the master type (a byte) and the object, made
    // by slot 2.
    virtual Result loadObjects(Stream *stream, MasterSprites *sprites, MasterSounds *sounds);
    // Slot 2 (0x8ae990): the master object of a type at an index, read from
    // the data file (10 static, 20 animated, 25 doppleganger, 30 moving,
    // 40 action, 50 combat, 60 missile; another type is skipped).
    virtual Result createObject(Stream *stream, unsigned char type, MasterSprites *sprites, MasterSounds *sounds,
                                short index);
    // Slot 3 (0x8ae690): room for a number of master objects.
    virtual void setObjectCount(short count);
    // Slot 4 (0x8aee30): the master object of a type at an index, read from
    // the data's text form (the types of slot 2; another type is skipped).
    virtual void createObjectText(FILE *infile, unsigned char type, MasterSprites *sprites, MasterSounds *sounds,
                                  short index);
    // Slot 5 (0x8af110): the player as the data file has it (what the
    // constructor and slot 1 read), after its type's byte ("mType", +0x30):
    // each master object by its own save (slot 6), which writes its type.
    virtual Result save(Stream *stream);

    char m_name[0x14];                                  // +0x4
    short m_masterObjectCount;                          // +0x18
    RGE_Master_Static_Object **m_masterObjects;         // +0x1c, calloc'd
    short m_attributeCount;                             // +0x20
    float *m_attributes;                                // +0x24, calloc'd
    unsigned char m_culture;                            // +0x28
    short m_techTreeEffectId;                                     // +0x2a
    short m_teamBonusEffectId;                                     // +0x2c, -1 before version 10.38; the team's bonus effect
    int m_type;                                       // +0x30, 1 for the game's (TRIBE_Master_Player)
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Master_Player, m_name) == 0x4, "");
static_assert(offsetof(RGE_Master_Player, m_masterObjectCount) == 0x18, "");
static_assert(offsetof(RGE_Master_Player, m_attributes) == 0x24, "");
static_assert(offsetof(RGE_Master_Player, m_teamBonusEffectId) == 0x2c, "");
static_assert(sizeof(RGE_Master_Player) == 0x34, "");
#endif
