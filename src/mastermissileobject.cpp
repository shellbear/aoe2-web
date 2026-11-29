// mastermissileobject.cpp: the template of the projectiles (RGE_Master_Missile_Object,
// masterobject.h). Partly reconstructed: its reading from the data file (the
// constructor and load) and the destructor; its other slots are declared in
// the header and not reconstructed yet.
//
// Original path: not known; mastermissileobject.cpp is provisional, after the class.

#include "masterobject.h"
#include "game/world/worldplayerbase.h"
#include "game/baseworld.h"
#include "miss_obj.h"

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x893e00
RGE_Master_Missile_Object::RGE_Master_Missile_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds,
                                                     short id, int load)
    : RGE_Master_Combat_Object(infile, sprites, sounds, id, 0)
{
    if (load)
        loadText(infile, sprites, sounds, id);
}

// 0x893e80
// The base's members are not copied by the base: this class's own copy
// copies them all when asked to.
RGE_Master_Missile_Object::RGE_Master_Missile_Object(RGE_Master_Missile_Object *other, int copyMembers) : RGE_Master_Combat_Object(other, 0)
{
    if (copyMembers)
        copyFrom(other);
}

// 0x893ef0
// The base's part first, read only by this class's own reading, which reads
// the base's too: a derived class passes 0 for `load` and reads it all.
RGE_Master_Missile_Object::RGE_Master_Missile_Object(Result *result, Stream *stream, MasterSprites *sprites,
                                                     MasterSounds *sounds, int load)
    : RGE_Master_Combat_Object(result, stream, sprites, sounds, 0)
{
    *result = Result(*result);
    if (!result->failure && load)
        *result = this->load(stream, sprites, sounds);
}

// 0x894040
// Its base's part first, read only by this class's own reading of a
// player's copy (which reads the base's too).
RGE_Master_Missile_Object::RGE_Master_Missile_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters,
                 MasterSprites *sprites, MasterSounds *sounds, int load)
    : RGE_Master_Combat_Object(result, stream, worldMasters, sprites, sounds, 0)
{
    *result = Result(*result);
    if (!result->failure && load)
        *result = small_load(stream, worldMasters, sprites, sounds);
}

// 0x894190, 0x8941e0 (deleting)
RGE_Master_Missile_Object::~RGE_Master_Missile_Object()
{
}

// 0x894210
// The combat object's upgrade, then the projectile's members.
void RGE_Master_Missile_Object::upgradeTo(RGE_Master_Static_Object *newMaster)
{
    RGE_Master_Combat_Object::upgradeTo(newMaster);
    RGE_Master_Missile_Object *other = (RGE_Master_Missile_Object *)newMaster;
    m_projectileType = other->m_projectileType;
    m_smartMode = other->m_smartMode;
    m_hitMode = other->m_hitMode;
    m_vanishMode = other->m_vanishMode;
    m_areaEffectSpecials = other->m_areaEffectSpecials;
    m_projectileArc = other->m_projectileArc;
}

// 0x894280
RGE_Master_Static_Object *RGE_Master_Missile_Object::copy()
{
    return new RGE_Master_Missile_Object(this, 1);
}

// 0x894310
RGE_Static_Object *RGE_Master_Missile_Object::make_new_obj(WorldPlayerBase *owner, float x, float y, float z)
{
    if (m_recyclable != 0) {
        RGE_Static_Object *object = owner->m_world->getRecycledObject(m_masterType);
        if (object != NULL) {
            object->recycle(this, owner, x, y, z);
            return object;
        }
    }
    return new RGE_Missile_Object(this, owner, x, y, z, 1);
}

// 0x894420
// Attribute 19 sets the smart mode (whichever of the three slots), then the
// combat object's own handling of it too.
void RGE_Master_Missile_Object::setAttribute(float amount, unsigned char attribute)
{
    if (attribute == 19)
        m_smartMode = (unsigned char)amount;
    RGE_Master_Combat_Object::setAttribute(amount, attribute);
}

// 0x894450
void RGE_Master_Missile_Object::addAttribute(float amount, unsigned char attribute)
{
    if (attribute == 19)
        m_smartMode = (unsigned char)amount;
    RGE_Master_Combat_Object::addAttribute(amount, attribute);
}

// 0x894480
void RGE_Master_Missile_Object::multiplyAttribute(float amount, unsigned char attribute)
{
    if (attribute == 19)
        m_smartMode = (unsigned char)amount;
    RGE_Master_Combat_Object::multiplyAttribute(amount, attribute);
}

// 0x8944b0
// The combat object's whole master, then the projectile's type, its
// smart, hit and vanish modes, its area effect and its arc.
Result RGE_Master_Missile_Object::save(Stream *stream)
{
    RESULT_CHECK(RGE_Master_Combat_Object::save(stream));
    RESULT_CHECK(stream->Write(&m_projectileType, 1));
    RESULT_CHECK(stream->Write(&m_smartMode, 1));
    RESULT_CHECK(stream->Write(&m_hitMode, 1));
    RESULT_CHECK(stream->Write(&m_vanishMode, 1));
    RESULT_CHECK(stream->Write(&m_areaEffectSpecials, 1));
    RESULT_CHECK(stream->Write(&m_projectileArc, 4));
    return Result("", 0);
}

// 0x8947c0
// The combat object's part, then the projectile's kind, its modes and its
// arc.
Result RGE_Master_Missile_Object::load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds)
{
    RESULT_CHECK(RGE_Master_Combat_Object::load(stream, sprites, sounds));
    m_masterType = 60;
    RESULT_CHECK(stream->Read(&m_projectileType, 1));
    RESULT_CHECK(stream->Read(&m_smartMode, 1));
    RESULT_CHECK(stream->Read(&m_hitMode, 1));
    RESULT_CHECK(stream->Read(&m_vanishMode, 1));
    RESULT_CHECK(stream->Read(&m_areaEffectSpecials, 1));
    RESULT_CHECK(stream->Read(&m_projectileArc, 4));
    return Result("", 0);
}

// 0x894ae0
// Reads what small_save (0x894e30) writes: the combat object's part, then
// the master type, 60, the members it does not write copied from the
// world's master of its copy's number, and the smart mode.
Result RGE_Master_Missile_Object::small_load(Stream *stream, RGE_Master_Static_Object **worldMasters,
                                             MasterSprites *sprites, MasterSounds *sounds)
{
    RESULT_CHECK(RGE_Master_Combat_Object::small_load(stream, worldMasters, sprites, sounds));
    RGE_Master_Missile_Object *other = static_cast<RGE_Master_Missile_Object *>(worldMasters[m_copyId]);
    m_masterType = 60;
    if (other != NULL) {
        m_projectileType = other->m_projectileType;
        m_smartMode = other->m_smartMode;
        m_hitMode = other->m_hitMode;
        m_vanishMode = other->m_vanishMode;
        m_areaEffectSpecials = other->m_areaEffectSpecials;
        m_projectileArc = other->m_projectileArc;
    }
    RESULT_CHECK(stream->Read(&m_smartMode, 1));
    return Result();
}

// 0x894d10
// The combat object's line, recyclable, then the projectile's type, its
// modes and its arc; 1.
int RGE_Master_Missile_Object::loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id)
{
    short projectileType;
    short smartMode;
    short hitMode;
    short vanishMode;
    short areaEffectSpecials;

    RGE_Master_Combat_Object::loadText(infile, sprites, sounds, id);
    m_recyclable = 1;
    m_masterType = 60;
    fscanf(infile, "%hd %hd %hd %hd %hd %f", &projectileType, &smartMode, &hitMode, &vanishMode, &areaEffectSpecials,
           &m_projectileArc);
    m_smartMode = static_cast<unsigned char>(smartMode);
    m_hitMode = static_cast<unsigned char>(hitMode);
    m_vanishMode = static_cast<unsigned char>(vanishMode);
    m_areaEffectSpecials = static_cast<unsigned char>(areaEffectSpecials);
    m_projectileType = static_cast<unsigned char>(projectileType);
    return 1;
}

// 0x894dc0
int RGE_Master_Missile_Object::copyFrom(RGE_Master_Missile_Object *other)
{
    RGE_Master_Combat_Object::copyFrom(other);
    m_masterType = 60;
    m_projectileType = other->m_projectileType;
    m_smartMode = other->m_smartMode;
    m_hitMode = other->m_hitMode;
    m_vanishMode = other->m_vanishMode;
    m_areaEffectSpecials = other->m_areaEffectSpecials;
    m_projectileArc = other->m_projectileArc;
    return 1;
}

// 0x894e30
// The combat object's part of a player's copy, then the smart mode.
Result RGE_Master_Missile_Object::small_save(Stream *outfile)
{
    RESULT_CHECK(RGE_Master_Combat_Object::small_save(outfile));
    RESULT_CHECK(outfile->Write(&m_smartMode, 1));
    return Result();
}
