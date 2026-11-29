// tmastertreeobject.cpp: the template of the trees (TRIBE_Master_Tree_Object,
// tmasterobject.h). Partly reconstructed: the constructor that reads it from
// the data file and the destructor; its own reading and its other slots are
// declared in the header and not reconstructed yet.
//
// Original path: not known; tmastertreeobject.cpp is provisional, after the class.

#include "keptoutofline.h"
#include "tmasterobject.h"
#include "t_t_obj.h"

// 0x8d15d0
// The static object's line, then the master type: a tree's is 15.
TRIBE_Master_Tree_Object::TRIBE_Master_Tree_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds,
                                                   short id, int load)
    : RGE_Master_Static_Object(infile, sprites, sounds, id, 0)
{
    if (load) {
        RGE_Master_Static_Object::loadText(infile, sprites, sounds, id);
        m_masterType = 15;
    }
}

// 0x8d1660
// The static object's members, when asked to, then the master type, 15.
TRIBE_Master_Tree_Object::TRIBE_Master_Tree_Object(TRIBE_Master_Tree_Object *other, int copyMembers) : RGE_Master_Static_Object(other, 0)
{
    if (copyMembers) {
        RGE_Master_Static_Object::copyFrom(other);
        m_masterType = 15;
    }
}

// 0x8d16d0
// The static object's reading, then the master type: a tree's is 15.
TRIBE_Master_Tree_Object::TRIBE_Master_Tree_Object(Result *result, Stream *stream, MasterSprites *sprites,
                                                   MasterSounds *sounds, int load)
    : RGE_Master_Static_Object(result, stream, sprites, sounds, 0)
{
    *result = Result(*result);
    if (!result->failure && load) {
        *result = RGE_Master_Static_Object::load(stream, sprites, sounds);
        if (!result->failure)
            m_masterType = 15;
    }
}

// 0x8d1820
// A player's copy read back from a saved game: the static object's
// reading of it (small_load), then the master type, 15.
TRIBE_Master_Tree_Object::TRIBE_Master_Tree_Object(Result *result, Stream *stream,
                                                   RGE_Master_Static_Object **worldMasters, MasterSprites *sprites,
                                                   MasterSounds *sounds, int load)
    : RGE_Master_Static_Object(result, stream, worldMasters, sprites, sounds, 0)
{
    *result = Result(*result);
    if (!result->failure && load) {
        *result = RGE_Master_Static_Object::small_load(stream, worldMasters, sprites, sounds);
        if (!result->failure)
            m_masterType = 15;
    }
}

// 0x8d1980 (deleting)
// The compiler's destructor, not declared (see the header).
KEPT_OUT_OF_LINE_CALLED(TRIBE_Master_Tree_Object::~TRIBE_Master_Tree_Object);

// 0x8d19e0
RGE_Master_Static_Object *TRIBE_Master_Tree_Object::copy()
{
    return new TRIBE_Master_Tree_Object(this, 1);
}

// 0x8d1a70
RGE_Static_Object *TRIBE_Master_Tree_Object::make_new_obj(WorldPlayerBase *owner, float x, float y, float z)
{
    return new TRIBE_Tree_Object(this, owner, x, y, z, 1);
}
