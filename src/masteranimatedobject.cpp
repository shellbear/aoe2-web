// masteranimatedobject.cpp: the template of the objects with a sprite that moves (RGE_Master_Animated_Object,
// masterobject.h). Partly reconstructed: its reading from the data file (the
// constructor and load) and the destructor; its other slots are declared in
// the header and not reconstructed yet.
//
// Original path: not known; masteranimatedobject.cpp is provisional, after the class.

#include "masterobject.h"
#include "game/world/worldplayerbase.h"
#include "game/baseworld.h"
#include "ani_obj.h"

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x88f160
RGE_Master_Animated_Object::RGE_Master_Animated_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds,
                                                       short id, int load)
    : RGE_Master_Static_Object(infile, sprites, sounds, id, 0)
{
    if (load)
        loadText(infile, sprites, sounds, id);
}

// 0x88f1e0
// The base's members are not copied by the base: this class's own copy
// copies them all when asked to.
RGE_Master_Animated_Object::RGE_Master_Animated_Object(RGE_Master_Animated_Object *other, int copyMembers) : RGE_Master_Static_Object(other, 0)
{
    if (copyMembers)
        copyFrom(other);
}

// 0x88f250
// The base's part first, read only by this class's own reading, which reads
// the base's too: a derived class passes 0 for `load` and reads it all.
RGE_Master_Animated_Object::RGE_Master_Animated_Object(Result *result, Stream *stream, MasterSprites *sprites,
                                                       MasterSounds *sounds, int load)
    : RGE_Master_Static_Object(result, stream, sprites, sounds, 0)
{
    *result = Result(*result);
    if (!result->failure && load)
        *result = this->load(stream, sprites, sounds);
}

// 0x88f3a0
// Its base's part first, read only by this class's own reading of a
// player's copy (which reads the base's too).
RGE_Master_Animated_Object::RGE_Master_Animated_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters,
                 MasterSprites *sprites, MasterSounds *sounds, int load)
    : RGE_Master_Static_Object(result, stream, worldMasters, sprites, sounds, 0)
{
    *result = Result(*result);
    if (!result->failure && load)
        *result = small_load(stream, worldMasters, sprites, sounds);
}

// 0x88f4f0, 0x88f540 (deleting)
RGE_Master_Animated_Object::~RGE_Master_Animated_Object()
{
}

// 0x88f570
// The base's upgrade, then the speed.
void RGE_Master_Animated_Object::upgradeTo(RGE_Master_Static_Object *newMaster)
{
    RGE_Master_Static_Object::upgradeTo(newMaster);
    m_speed = ((RGE_Master_Animated_Object *)newMaster)->m_speed;
}

// 0x88f5a0
RGE_Master_Static_Object *RGE_Master_Animated_Object::copy()
{
    return new RGE_Master_Animated_Object(this, 1);
}

// 0x88f630
RGE_Static_Object *RGE_Master_Animated_Object::make_new_obj(WorldPlayerBase *owner, float x, float y, float z)
{
    if (m_recyclable != 0) {
        RGE_Static_Object *object = owner->m_world->getRecycledObject(m_masterType);
        if (object != NULL) {
            object->recycle(this, owner, x, y, z);
            return object;
        }
    }
    return new RGE_Animated_Object(this, owner, x, y, z, 1);
}

// 0x88f740
// Attribute 5, the speed; the others the static object's.
void RGE_Master_Animated_Object::setAttribute(float amount, unsigned char attribute)
{
    if (attribute != 5)
        RGE_Master_Static_Object::setAttribute(amount, attribute);
    else
        m_speed = amount;
}

// 0x88f770
void RGE_Master_Animated_Object::addAttribute(float amount, unsigned char attribute)
{
    if (attribute != 5)
        RGE_Master_Static_Object::addAttribute(amount, attribute);
    else
        m_speed += amount;
}

// 0x88f7b0
void RGE_Master_Animated_Object::multiplyAttribute(float amount, unsigned char attribute)
{
    if (attribute != 5)
        RGE_Master_Static_Object::multiplyAttribute(amount, attribute);
    else
        m_speed *= amount;
}

// 0x88f7f0
// The static object's whole master, then the speed.
Result RGE_Master_Animated_Object::save(Stream *stream)
{
    RESULT_CHECK(RGE_Master_Static_Object::save(stream));
    RESULT_CHECK(stream->Write(&m_speed, 4));
    return Result();
}

// 0x88f9b0
// The static object's part, then the speed.
Result RGE_Master_Animated_Object::load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds)
{
    RESULT_CHECK(RGE_Master_Static_Object::load(stream, sprites, sounds));
    m_masterType = 20;
    RESULT_CHECK(stream->Read(&m_speed, 4));
    return Result();
}

// 0x88fb80
// Reads what small_save (0x88fdc0) writes: the static object's part, then
// the master type, 20, and the speed.
Result RGE_Master_Animated_Object::small_load(Stream *stream, RGE_Master_Static_Object **worldMasters,
                                              MasterSprites *sprites, MasterSounds *sounds)
{
    RESULT_CHECK(RGE_Master_Static_Object::small_load(stream, worldMasters, sprites, sounds));
    m_masterType = 20;
    RESULT_CHECK(stream->Read(&m_speed, 4));
    return Result();
}

// 0x88fd50
// The static object's line, then the speed; 1.
int RGE_Master_Animated_Object::loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id)
{
    RGE_Master_Static_Object::loadText(infile, sprites, sounds, id);
    m_masterType = 20;
    fscanf(infile, "%f", &m_speed);
    return 1;
}

// 0x88fd90
int RGE_Master_Animated_Object::copyFrom(RGE_Master_Animated_Object *other)
{
    RGE_Master_Static_Object::copyFrom(other);
    m_masterType = 20;
    m_speed = other->m_speed;
    return 1;
}

// 0x88fdc0
// The static object's part of a player's copy, then the speed.
Result RGE_Master_Animated_Object::small_save(Stream *outfile)
{
    RESULT_CHECK(RGE_Master_Static_Object::small_save(outfile));
    RESULT_CHECK(outfile->Write(&m_speed, 4));
    return Result();
}
