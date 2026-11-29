// t_t_obj.h: TRIBE_Tree_Object (by RTTI; 0xc0 bytes, derived from
// RGE_Static_Object). Declared with every slot it overrides or adds, in
// order, with the number of their arguments from their `ret` (the virtual
// table at 0x9eba44); its members are not laid out yet.
//
// Original path: not known; t_t_obj.cpp is provisional. Not reconstructed
// yet: everything; the constructor from a master (0x8cb190) is what the
// master's make_new_obj calls.

#pragma once

#include <stddef.h>

#include "stat_obj.h"

class TRIBE_Master_Tree_Object;

class TRIBE_Tree_Object : public RGE_Static_Object {
public:
    // 0x8cb190: the static object's part not set up, then set up when
    // asked to.
    TRIBE_Tree_Object(TRIBE_Master_Tree_Object *master, WorldPlayerBase *owner, float x, float y, float z, int setUp);
    // Slot 0 (0x8cb250 deleting): the compiler's, not declared (so
    // no vtable store before the base's destructor, as the executable's).
    // The class's key function is set_object_state.
    void set_object_state(int) override;                                        // slot 26, 0x8cb2b0
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(TRIBE_Tree_Object) == 0xc0, "");
#endif
