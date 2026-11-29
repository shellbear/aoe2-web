// masterdopplegangerobject.cpp: the template of the objects left in an object's place when it dies (RGE_Master_Doppleganger_Object,
// masterobject.h). Partly reconstructed: its reading from the data file (the
// constructor and load), its copy (the copy's constructor, copyFrom, slot
// 8), the destructor, slots 1 and 24 and the saves (slots 5 and 6).
//
// Original path: not known; masterdopplegangerobject.cpp is provisional, after the class.

#include "masterobject.h"

#include "dopl_obj.h"
#include "game/baseworld.h"
#include "game/world/worldplayerbase.h"

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x893260
RGE_Master_Doppleganger_Object::RGE_Master_Doppleganger_Object(FILE *infile, MasterSprites *sprites,
                                                               MasterSounds *sounds, short id, int load)
    : RGE_Master_Animated_Object(infile, sprites, sounds, id, 0)
{
    if (load)
        loadText(infile, sprites, sounds, id);
}

// 0x8932e0
// A copy of another (copyFrom when `copyMembers`).
RGE_Master_Doppleganger_Object::RGE_Master_Doppleganger_Object(RGE_Master_Doppleganger_Object *other,
                                                               int copyMembers)
    : RGE_Master_Animated_Object(other, 0)
{
    if (copyMembers)
        copyFrom(other);
}

// 0x893350
// The base's part first, read only by this class's own reading, which reads
// the base's too: a derived class passes 0 for `load` and reads it all.
RGE_Master_Doppleganger_Object::RGE_Master_Doppleganger_Object(Result *result, Stream *stream, MasterSprites *sprites,
                                                               MasterSounds *sounds, int load)
    : RGE_Master_Animated_Object(result, stream, sprites, sounds, 0)
{
    *result = Result(*result);
    if (!result->failure && load)
        *result = this->load(stream, sprites, sounds);
}

// 0x8934a0
// Its base's part first, read only by this class's own reading of a
// player's copy (which reads the base's too).
RGE_Master_Doppleganger_Object::RGE_Master_Doppleganger_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters,
                 MasterSprites *sprites, MasterSounds *sounds, int load)
    : RGE_Master_Animated_Object(result, stream, worldMasters, sprites, sounds, 0)
{
    *result = Result(*result);
    if (!result->failure && load)
        *result = small_load(stream, worldMasters, sprites, sounds);
}

// 0x8935f0, 0x893640 (deleting)
RGE_Master_Doppleganger_Object::~RGE_Master_Doppleganger_Object()
{
}

// 0x893670
// The animated object's upgrade (a jump to it).
void RGE_Master_Doppleganger_Object::upgradeTo(RGE_Master_Static_Object *newMaster)
{
    RGE_Master_Animated_Object::upgradeTo(newMaster);
}

// 0x893680
// Slot 8: a copy of the master (each player gets its own; without this
// override a player's copy of master 243 would be an animated object's
// master, without slot 24).
RGE_Master_Static_Object *RGE_Master_Doppleganger_Object::copy()
{
    return new RGE_Master_Doppleganger_Object(this, 1);
}

// 0x893710
RGE_Static_Object *RGE_Master_Doppleganger_Object::make_new_doppleganger(WorldPlayerBase *owner, float x, float y,
                                                                         float z, RGE_Static_Object *original)
{
    if (m_recyclable != 0) {
        RGE_Static_Object *object = owner->m_world->getRecycledObject(m_masterType);
        if (object != NULL) {
            static_cast<RGE_Doppleganger_Object *>(object)->recycleAs(this, owner, x, y, z, original);
            return object;
        }
    }
    return new RGE_Doppleganger_Object(this, owner, x, y, z, 1, original);
}

// 0x893820
// The whole master written (what load, 0x893970, reads): the animated
// object's part; a doppleganger has nothing of its own.
Result RGE_Master_Doppleganger_Object::save(Stream *stream)
{
    RESULT_CHECK(RGE_Master_Animated_Object::save(stream));
    return Result();
}

// 0x893ae0
// Reads what small_save (0x893cb0) writes: the animated object's part;
// then the master type, 25, and fog visibility 3.
Result RGE_Master_Doppleganger_Object::small_load(Stream *stream, RGE_Master_Static_Object **worldMasters,
                                                  MasterSprites *sprites, MasterSounds *sounds)
{
    RESULT_CHECK(RGE_Master_Animated_Object::small_load(stream, worldMasters, sprites, sounds));
    m_masterType = 25;
    m_fogVisibility = 3;
    return Result();
}

// 0x893c60
// The animated object's line, then type 25, recyclable; 1.
int RGE_Master_Doppleganger_Object::loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id)
{
    RGE_Master_Animated_Object::loadText(infile, sprites, sounds, id);
    m_masterType = 25;
    m_recyclable = 1;
    return 1;
}

// 0x893c90
// The animated object's members, then the type 25 and the fog visibility 3.
int RGE_Master_Doppleganger_Object::copyFrom(RGE_Master_Doppleganger_Object *other)
{
    RGE_Master_Animated_Object::copyFrom(other);
    m_masterType = 25;
    m_fogVisibility = 3;
    return 1;
}

// 0x893970
// 0.91: the calls and the stores match; the executable numbers the exception
// states once more and zeroes the returned result in fewer stores.
// The animated object's part: a doppleganger has nothing of its own.
Result RGE_Master_Doppleganger_Object::load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds)
{
    RESULT_CHECK(RGE_Master_Animated_Object::load(stream, sprites, sounds));
    m_masterType = 25;
    return Result();
}

// 0x893cb0
// The animated object's part of a player's copy, nothing of its own.
Result RGE_Master_Doppleganger_Object::small_save(Stream *outfile)
{
    RESULT_CHECK(RGE_Master_Animated_Object::small_save(outfile));
    return Result();
}
