// t_t_obj.cpp: the trees (t_t_obj.h).

#include "t_t_obj.h"

#include <stddef.h>

#include "keptoutofline.h"
#include "tmasterobject.h"

// 0x8cb190
TRIBE_Tree_Object::TRIBE_Tree_Object(TRIBE_Master_Tree_Object *master, WorldPlayerBase *owner, float x, float y,
                                     float z, int setUp)
    : RGE_Static_Object(master, owner, x, y, z, 0)
{
    if (setUp)
        init(master, owner, x, y, z);
}

// 0x8cb250 (deleting)
// The compiler's destructor, not declared (see the header): the deleting
// one only calls the base's.
KEPT_OUT_OF_LINE_CALLED(TRIBE_Tree_Object::~TRIBE_Tree_Object);

// 0x8cb2b0
// The static object's, as it is (the executable jumps to it).
void TRIBE_Tree_Object::set_object_state(int newState)
{
    RGE_Static_Object::set_object_state(newState);
}
