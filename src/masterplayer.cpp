// masterplayer.cpp: the template of a player of a civilization
// (masterplayer.h).

#include "masterplayer.h"

#include <stdlib.h>

#include "engine/serialize/streamserializer.h"
#include "game/baseworld.h"
#include "masterobject.h"

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x8ae300
// The name (20 bytes), the attributes' count, +0x2a, +0x2c (from version
// 10.38), the attributes and the culture.
// Exact: the version test in the executable's sense
// (lever bk: a NaN version takes the default) and the attributes read on
// the `> 0` branch first.
RGE_Master_Player::RGE_Master_Player(Result *result, Stream *stream)
{
    *result = stream->Read(m_name, 0x14);
    if (result->failure)
        return;
    *result = stream->Read(&m_attributeCount, 2);
    if (result->failure)
        return;
    *result = stream->Read(&m_techTreeEffectId, 2);
    if (result->failure)
        return;
    if (g_readVersion >= 10.38f) {
        *result = stream->Read(&m_teamBonusEffectId, 2);
        if (result->failure)
            return;
    } else {
        m_teamBonusEffectId = -1;
    }
    if (m_attributeCount > 0) {
        m_attributes = (float *)calloc(m_attributeCount, 4);
        *result = stream->Read(m_attributes, m_attributeCount << 2);
        if (result->failure)
            return;
    } else {
        m_attributes = NULL;
    }
    *result = stream->Read(&m_culture, 1);
}

// 0x8ae5a0, 0x8ae660 (deleting)
RGE_Master_Player::~RGE_Master_Player()
{
    if (m_attributeCount > 0 && m_attributes != NULL) {
        free(m_attributes);
        m_attributes = NULL;
        m_attributeCount = 0;
    }
    if (m_masterObjectCount > 0 && m_masterObjects != NULL) {
        for (short i = 0; i < m_masterObjectCount; i++) {
            if (m_masterObjects[i] != NULL) {
                delete m_masterObjects[i];
                m_masterObjects[i] = NULL;
            }
        }
        free(m_masterObjects);
        m_masterObjects = NULL;
        m_masterObjectCount = 0;
    }
}

// 0x8ae690
void RGE_Master_Player::setObjectCount(short count)
{
    m_masterObjectCount = count;
    if (count > 0)
        m_masterObjects = (RGE_Master_Static_Object **)calloc(count, 4);
}

// 0x8ae6c0
// 0.981: the objects read on the `> 0` branch first (the
// executable's block order); the rest is register choice (layout only).
Result RGE_Master_Player::loadObjects(Stream *stream, MasterSprites *sprites, MasterSounds *sounds)
{
    RESULT_CHECK(stream->Read(&m_masterObjectCount, 2));
    if (m_masterObjectCount > 0) {
        m_masterObjects = (RGE_Master_Static_Object **)calloc(m_masterObjectCount, 4);
        RESULT_CHECK(stream->Read(m_masterObjects, m_masterObjectCount << 2));
        for (short i = 0; i < m_masterObjectCount; i++) {
            if (m_masterObjects[i] != NULL) {
                unsigned char type;
                RESULT_CHECK(stream->Read(&type, 1));
                RESULT_CHECK(createObject(stream, type, sprites, sounds, i));
            }
        }
    } else {
        m_masterObjects = NULL;
    }
    return Result("", 0);
}

// 0x8ae990
Result RGE_Master_Player::createObject(Stream *stream, unsigned char type, MasterSprites *sprites,
                                       MasterSounds *sounds, short index)
{
    Result result;
    switch (type) {
    case 10:
        m_masterObjects[index] = new RGE_Master_Static_Object(&result, stream, sprites, sounds, 1);
        break;
    case 20:
        m_masterObjects[index] = new RGE_Master_Animated_Object(&result, stream, sprites, sounds, 1);
        break;
    case 25:
        m_masterObjects[index] = new RGE_Master_Doppleganger_Object(&result, stream, sprites, sounds, 1);
        break;
    case 30:
        m_masterObjects[index] = new RGE_Master_Moving_Object(&result, stream, sprites, sounds, 1);
        break;
    case 40:
        m_masterObjects[index] = new RGE_Master_Action_Object(&result, stream, sprites, sounds, 1);
        break;
    case 50:
        m_masterObjects[index] = new RGE_Master_Combat_Object(&result, stream, sprites, sounds, 1);
        break;
    case 60:
        m_masterObjects[index] = new RGE_Master_Missile_Object(&result, stream, sprites, sounds, 1);
        break;
    }
    RESULT_CHECK(result);
    return Result("", 0);
}

// 0x8aee30
void RGE_Master_Player::createObjectText(FILE *infile, unsigned char type, MasterSprites *sprites,
                                         MasterSounds *sounds, short index)
{
    switch (type) {
    case 10:
        m_masterObjects[index] = new RGE_Master_Static_Object(infile, sprites, sounds, index, 1);
        break;
    case 20:
        m_masterObjects[index] = new RGE_Master_Animated_Object(infile, sprites, sounds, index, 1);
        break;
    case 25:
        m_masterObjects[index] = new RGE_Master_Doppleganger_Object(infile, sprites, sounds, index, 1);
        break;
    case 30:
        m_masterObjects[index] = new RGE_Master_Moving_Object(infile, sprites, sounds, index, 1);
        break;
    case 40:
        m_masterObjects[index] = new RGE_Master_Action_Object(infile, sprites, sounds, index, 1);
        break;
    case 50:
        m_masterObjects[index] = new RGE_Master_Combat_Object(infile, sprites, sounds, index, 1);
        break;
    case 60:
        m_masterObjects[index] = new RGE_Master_Missile_Object(infile, sprites, sounds, index, 1);
        break;
    }
}

// 0x8af110
// The type's byte (+0x30's first, through the signed byte's writer,
// 0x604c90), then the
// fields in the constructor's order (+0x2c whatever the version), the
// master objects' count, the table of which are there, and each one there.
Result RGE_Master_Player::save(Stream *stream)
{
    RESULT_CHECK(SWrite("", 0, "mType", stream, reinterpret_cast<signed char *>(&m_type)));
    RESULT_CHECK(stream->Write(m_name, 0x14));
    RESULT_CHECK(stream->Write(&m_attributeCount, 2));
    RESULT_CHECK(stream->Write(&m_techTreeEffectId, 2));
    RESULT_CHECK(stream->Write(&m_teamBonusEffectId, 2));
    if (m_attributeCount > 0)
        RESULT_CHECK(stream->Write(m_attributes, m_attributeCount << 2));
    RESULT_CHECK(stream->Write(&m_culture, 1));
    RESULT_CHECK(stream->Write(&m_masterObjectCount, 2));
    if (m_masterObjectCount > 0) {
        RESULT_CHECK(stream->Write(m_masterObjects, m_masterObjectCount << 2));
        for (short i = 0; i < m_masterObjectCount; i++) {
            if (m_masterObjects[i] != NULL)
                RESULT_CHECK(m_masterObjects[i]->save(stream));
        }
    }
    return Result("", 0);
}
